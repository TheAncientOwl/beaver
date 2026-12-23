/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file Beaver.cpp
/// @author Alexandru Delegeanu
/// @version 0.33
/// @brief Implementation of @see Beaver.hpp.
///
/// --------------------------------------------------------------------------

#include <filesystem>
#include <format>
#include <fstream>
#include <thread>
#include <unordered_map>

#include <nlohmann/json.hpp>

#include "IconsCodicons.h"
#include "imgui.h"

#include "Beaver.hpp"
#include "Beaver/SentinelPlugins/Logs/SentinelLogsPlugin.hpp"
#include "Graphite/Common/Plugin/DynamicLibrary.hpp"
#include "Graphite/Common/Utility/ThemeSerializer.hpp"
#include "Graphite/Logger.hpp"
#include "Views/About/AboutView.hpp"
#include "Views/BaseView.hpp"
#include "Views/Dev/DevView.hpp"
#include "Views/Filters/FiltersView.hpp"
#include "Views/Filters/FiltersViewActions.hpp"
#include "Views/LogsTable/AllLogsView.hpp"
#include "Views/LogsTable/LogsTableView.hpp"
#include "Views/MainMenuView.hpp"
#include "Views/Settings/Modules/Theme.hpp"
#include "Views/Settings/SettingsView.hpp"
#include "Views/Storage/StorageView.hpp"

// --------------------------------------------------------------------------

DEFINE_LOG_SCOPE(Beaver::Application::BeaverApplication);

USE_LOG_SCOPE(Beaver::Application::BeaverApplication);

// ImVec4 serialization

inline void to_json(nlohmann::json& j, ImVec4 const& v)
{
    j = nlohmann::json{{"x", v.x}, {"y", v.y}, {"z", v.z}, {"w", v.w}};
}

inline void from_json(nlohmann::json const& j, ImVec4& v)
{
    j.at("x").get_to(v.x);
    j.at("y").get_to(v.y);
    j.at("z").get_to(v.z);
    j.at("w").get_to(v.w);
}

// Highlight serialization

namespace Beaver::API::LogsPlugin::Private::ABI::Unsafe {

inline void to_json(nlohmann::json& j, Highlight const& h)
{
    j = nlohmann::json{{"foreground", h.foreground}, {"background", h.background}};
}

inline void from_json(nlohmann::json const& j, Highlight& h)
{
    j.at("foreground").get_to(h.foreground);
    j.at("background").get_to(h.background);
}

} // namespace Beaver::API::LogsPlugin::Private::ABI::Unsafe

namespace Beaver::Application {

struct TextLogsExportWriter
{
    std::ofstream* file{};
    std::optional<std::size_t> raw_log_column{};
    std::size_t written_rows{};
};

BeaverApplication::BeaverApplication(
    Graphite::Application::WindowConfiguration window_configuration,
    AppState initial_state)
    : TGraphiteApplication{std::move(window_configuration), std::move(initial_state)}
{
    LOG_SCOPE("::BeaverApplication");
}

BeaverApplication::~BeaverApplication()
{
    LOG_SCOPE("::~BeaverApplication()");
}

std::filesystem::path BeaverApplication::GetHomePath() const
{
    auto resolve_home = []() -> std::filesystem::path {
        const char* home_env = std::getenv("HOME");
        if (home_env != nullptr && home_env[0] != '\0')
        {
            return std::filesystem::path(home_env);
        }

        home_env = std::getenv("USERPROFILE");
        if (home_env != nullptr && home_env[0] != '\0')
        {
            return std::filesystem::path(home_env);
        }

        const char* home_drive = std::getenv("HOMEDRIVE");
        const char* home_path = std::getenv("HOMEPATH");

        if (home_drive != nullptr && home_drive[0] != '\0' && home_path != nullptr &&
            home_path[0] != '\0')
        {
            return std::filesystem::path(home_drive) / home_path;
        }

        return std::filesystem::current_path();
    };

    auto path = resolve_home() / ".beaver";

    std::error_code ec;
    std::filesystem::create_directories(path, ec);

    if (ec)
    {
        LOG_ERROR("::GetHomePath(): failed to create {}: {}", path.string(), ec.message());
    }

    return path;
}

void BeaverApplication::OnInit()
{
    LOG_SCOPE("::AppInit()");

    if (ImGui::GetCurrentContext() == nullptr)
    {
        ImGui::CreateContext();
    }

    ImGuiIO& io = ImGui::GetIO();

    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

    LoadAppOptionsFromDisk();
    LoadFiltersSwatchesFromDisk();
    LoadFiltersFromDisk();
    LoadImportedLogsFromDisk();

    SetupFonts();

    Beaver::Application::Views::Modules::SettingsView::LoadSelectedTheme(
        GetHomePath() / "theme.json");

    // Load previously used plugin path from configuration

    LoadPluginPathFromDisk();

    // Try to load the saved plugin, fall back to DummyPlugin if not available

    bool const plugin_loaded = !m_app_state.selected_logs_plugin_path.empty() &&
                               LoadLogsPlugin(m_app_state.selected_logs_plugin_path);

    if (!plugin_loaded)
    {
        UseSentinelLogsPlugin();
    }

    AddView<Views::BaseView>(shared_from_this(), 0);

    AddView<Views::DevView>(
        shared_from_this(),
        (std::numeric_limits<Graphite::Application::Views::RenderPriority>::max)());

    AddView<Views::MainMenuView>(shared_from_this(), 1);

    AddView<Views::SettingsView>(shared_from_this(), 2);

    AddView<Views::AboutView>(shared_from_this(), 5);

    AddView<Views::StorageView>(shared_from_this(), 6);

    AddView<Views::LogsTableView>(shared_from_this(), 10);
    AddView<Views::AllLogsView>(shared_from_this(), 11);

    AddView<Views::FiltersView>(shared_from_this(), 20);
}

void BeaverApplication::OnShutdown()
{
    LOG_SCOPE("::OnShutDown():");

    SavePluginPathToDisk();
    SaveFiltersSwatchesToDisk();
    SaveFiltersToDisk();
    SaveImportedLogsToDisk();

    // Destroy plugin BEFORE unloading its library.

    m_app_state.logs_plugin.OnDisable({});

    m_app_state.loaded_plugin_library.reset();

    Graphite::Common::Utility::Theme::SaveThemeToJson(GetHomePath() / "theme.json");
}

void BeaverApplication::LoadAppOptionsFromDisk()
{
    LOG_SCOPE("::LoadAppOptions()");

    Graphite::Settings::PersistentSettings options{GetHomePath(), "options"};

    auto& app_options{m_app_state.app_options};

    {
        auto opt{options.get<bool>("show-logs-table-idx")};

        if (static_cast<bool>(opt))
        {
            app_options.show_logs_table_idx = *opt;
        }
        else
        {
            options.set("show-logs-table-idx", true);
        }
    }

    options.Save();
}

void BeaverApplication::LoadImportedLogsFromDisk()
{
    LOG_SCOPE("::LoadImportedLogsFromDisk()");

    Graphite::Settings::PersistentSettings settings{GetHomePath(), "imported-logs"};
    auto const logs_json = settings.GetJsonValue("logs");
    if (!logs_json || !logs_json->is_array())
    {
        return;
    }

    std::lock_guard lock{m_imported_logs_mutex};
    m_app_state.logs.imported.clear();
    try
    {
        for (auto const& item : *logs_json)
        {
            m_app_state.logs.imported.push_back(
                Data::Logs::ImportedLog{
                    .path = item.at("path").get<std::string>(),
                    .plugin_path = item.value("plugin_path", ""),
                    .storage_path = item.value("storage_path", ""),
                    .plugin_display_name = item.value("plugin_display_name", "Unknown plugin"),
                    .plugin_directory_name = item.value("plugin_directory_name", ""),
                    .plugin_configuration = item.value("plugin_configuration", ""),
                    .source_size = item.value("source_size", std::uintmax_t{0}),
                    .source_last_write_time = item.value("source_last_write_time", std::int64_t{0})});
        }
    }
    catch (std::exception const& e)
    {
        LOG_ERROR("::LoadImportedLogsFromDisk(): invalid history: {}", e.what());
        m_app_state.logs.imported.clear();
    }
}

void BeaverApplication::SaveImportedLogsToDisk() const
{
    LOG_SCOPE("::SaveImportedLogsToDisk()");

    nlohmann::json logs_json = nlohmann::json::array();
    {
        std::lock_guard lock{m_imported_logs_mutex};
        for (auto const& log : m_app_state.logs.imported)
        {
            logs_json.push_back(
                nlohmann::json{
                    {"path", log.path.string()},
                    {"plugin_path", log.plugin_path.string()},
                    {"storage_path", log.storage_path.string()},
                    {"plugin_display_name", log.plugin_display_name},
                    {"plugin_directory_name", log.plugin_directory_name},
                    {"plugin_configuration", log.plugin_configuration},
                    {"source_size", log.source_size},
                    {"source_last_write_time", log.source_last_write_time}});
        }
    }

    Graphite::Settings::PersistentSettings settings{GetHomePath(), "imported-logs"};
    settings.SetJsonValue("logs", logs_json);
    settings.Save();
}

void BeaverApplication::SetupFonts()
{
    LOG_SCOPE("::SetupFonts()");

    auto& io = ImGui::GetIO();

    io.Fonts->AddFontFromFileTTF("assets/fonts/JetBrainsMono-Medium.ttf", 15.5f);

    ImFontConfig config;

    config.MergeMode = true;
    config.PixelSnapH = true;
    config.GlyphOffset.y = 2.5f;

    ImWchar const codicon_ranges[] = {ICON_MIN_CI, ICON_MAX_16_CI, 0};

    io.Fonts->AddFontFromFileTTF("assets/fonts/codicon.ttf", 15.5f, &config, codicon_ranges);
}

void BeaverApplication::OnProcessAction(Graphite::Common::Utility::TAppAction<EBeaverAction> const& action)
{
    LOG_SCOPE("::OnProcessAction()");

    switch (action.type)
    {
    case EBeaverAction::None: {
        break;
    }

    case Beaver::Application::EBeaverAction::FilterAction: {
        Views::Actions::FiltersView::HandleFiltersViewAction(
            m_app_state,
            std::any_cast<Views::Actions::FiltersView::FilterActionPayload>(action.payload));

        break;
    }

    case Beaver::Application::EBeaverAction::LogsTableViewAction: {
        Views::Actions::LogsTableView::HandleLogsTableViewsViewAction(
            m_app_state,
            std::any_cast<Views::Actions::LogsTableView::LogsTableViewActionPayload>(action.payload));

        break;
    }

    default: {
        GRAPHITE_ASSERT(
            false,
            std::string{"Not handled beaver action type "} +
                std::to_string(static_cast<std::uint32_t>(action.type)));
    }
    }
}

void BeaverApplication::ResetImportedLogsData()
{
    LOG_SCOPE("::ResetImportedLogsData()");

    m_app_state.logs_progress.operation = Beaver::Application::ELogsOperation::None;

    m_app_state.logs.searched_log.UpdateBackBufferCopyLocking(
        [](Beaver::Application::Data::Logs::SearchedLog& searched_log) {
            searched_log.index = std::nullopt;
        });
    m_app_state.logs.located_log.UpdateBackBufferCopyLocking(
        [](Beaver::Application::Data::Logs::LocatedLog& located_log) {
            located_log.index = std::nullopt;
            ++located_log.request_id;
        });

    /// @note we have to <clear, swap & clear again> to get rid of front artifacts
    /// that are being swapped on back the first time

    m_app_state.logs.visible.UpdateBackBufferSwap(
        [](auto&) {}, [](Beaver::Application::Data::Logs::VisibleLogs& back) { back.logs.clear(); });
    m_app_state.logs.all_visible.UpdateBackBufferSwap(
        [](auto&) {}, [](Beaver::Application::Data::Logs::VisibleLogs& back) { back.logs.clear(); });

    m_app_state.logs.visible.SyncFrontBufferSwap();
    m_app_state.logs.all_visible.SyncFrontBufferSwap();

    m_app_state.logs.visible.UpdateBackBufferSwap(
        [](auto&) {}, [](Beaver::Application::Data::Logs::VisibleLogs& back) { back.logs.clear(); });
    m_app_state.logs.all_visible.UpdateBackBufferSwap(
        [](auto&) {}, [](Beaver::Application::Data::Logs::VisibleLogs& back) { back.logs.clear(); });
}

bool BeaverApplication::LoadLogsPlugin(std::filesystem::path const& plugin_path)
{
    LOG_SCOPE("::LoadLogsPlugin()");

    if (plugin_path.empty() || !std::filesystem::is_regular_file(plugin_path))
    {
        PushNotification(std::format("Logs plugin is no longer available: {}", plugin_path.string()));
        return false;
    }

    if (m_app_state.loaded_plugin_library && m_app_state.selected_logs_plugin_path == plugin_path)
    {
        return true;
    }

    try
    {
        auto plugin_library = std::make_unique<Graphite::Common::Plugin::DynamicLibrary>(plugin_path);
        if (!plugin_library->isLoaded())
        {
            PushNotification(std::format("Failed to load logs plugin: {}", plugin_path.string()));
            return false;
        }

        using CreateFunc = void (*)(Beaver::API::LogsPlugin::Private::LogsPluginAPI*);
        auto const factory{
            reinterpret_cast<CreateFunc>(plugin_library->getSymbol("CreateBeaverLogsPluginAPI"))};
        if (factory == nullptr)
        {
            PushNotification(
                std::format("Logs plugin has no compatible API: {}", plugin_path.string()));
            return false;
        }

        Beaver::API::LogsPlugin::Private::LogsPluginAPI plugin_api{};
        factory(&plugin_api);

        if (plugin_api.instance == nullptr || plugin_api.Destroy == nullptr)
        {
            PushNotification(std::format("Logs plugin could not be created: {}", plugin_path.string()));
            return false;
        }

        Beaver::API::LogsPlugin::Private::LogsPluginAdapter plugin{plugin_api};
        Beaver::API::LogsPlugin::OnEnableData enable_data{
            .plugin_home_path = GetHomePath() / std::string(plugin.GetDirectoryName())};
        std::filesystem::create_directories(enable_data.plugin_home_path);
        plugin.OnEnable(enable_data);

        ResetImportedLogsData();
        if (m_app_state.loaded_plugin_library)
        {
            m_app_state.logs_plugin.OnDisable({});
        }
        m_app_state.logs_plugin = std::move(plugin);
        m_app_state.loaded_plugin_library = std::move(plugin_library);
        m_app_state.selected_logs_plugin_path = plugin_path;

        auto const table_header{m_app_state.logs_plugin.GetTableHeader()};
        m_app_state.logs.table_header.assign(table_header.begin(), table_header.end());

        SavePluginPathToDisk();
        return true;
    }
    catch (std::exception const& e)
    {
        LOG_ERROR("::LoadLogsPlugin(): failed to load '{}': {}", plugin_path, e.what());
        PushNotification(std::format("Failed to load logs plugin: {}", e.what()));
        return false;
    }
}

void BeaverApplication::UnloadLogsPlugin()
{
    LOG_SCOPE("::UnloadLogsPlugin()");
    if (m_app_state.selected_logs_plugin_path.empty())
        return;

    LOG_INFO("::UnloadLogsPlugin(): Unloading {}", m_app_state.selected_logs_plugin_path);
    ResetImportedLogsData();
    UseSentinelLogsPlugin();
    SavePluginPathToDisk();
}

bool BeaverApplication::RequestLogsImport(
    std::filesystem::path const& log_path,
    std::filesystem::path const& plugin_path,
    bool const load_parsed,
    std::string plugin_configuration)
{
    LOG_SCOPE("::RequestLogsImport()");

    if (m_app_state.logs_progress.operation != ELogsOperation::None)
    {
        PushNotification("Another logs operation is already in progress.");
        return false;
    }

    StorageRetry failed_retry{
        .operation = EStorageRetryOperation::Load,
        .log =
            Data::Logs::ImportedLog{
                .path = log_path, .plugin_path = plugin_path, .plugin_configuration = plugin_configuration},
        .load_parsed = load_parsed};

    if (!plugin_path.empty() && !std::filesystem::is_regular_file(plugin_path))
    {
        SetStorageRetry(failed_retry);
        PushNotification(std::format("Logs plugin is no longer available: {}", plugin_path.string()));
        return false;
    }

    if (!load_parsed && !std::filesystem::is_regular_file(log_path))
    {
        SetStorageRetry(failed_retry);
        PushNotification(std::format("Log file is no longer available: {}", log_path.string()));
        return false;
    }

    if (!plugin_path.empty() && !LoadLogsPlugin(plugin_path))
    {
        SetStorageRetry(failed_retry);
        return false;
    }

    Data::Logs::ImportedLog history_entry{
        .path = log_path,
        .plugin_path = m_app_state.selected_logs_plugin_path,
        .storage_path = m_app_state.logs_plugin.GetLogsStoragePath(log_path),
        .plugin_display_name = std::string{m_app_state.logs_plugin.GetDisplayName()},
        .plugin_directory_name = std::string{m_app_state.logs_plugin.GetDirectoryName()},
        .plugin_configuration = load_parsed ? std::move(plugin_configuration)
                                            : m_app_state.logs_plugin.GetConfiguration()};
    Data::Logs::CaptureSourceFileMetadata(history_entry);
    failed_retry.log = history_entry;
    failed_retry.load_parsed = load_parsed;

    ResetImportedLogsData();
    m_app_state.logs_plugin.ResetOperationCancellation();
    m_app_state.logs_progress.operation = ELogsOperation::Import;
    m_app_state.logs_progress.start_time = std::chrono::steady_clock::now();
    m_app_state.logs_progress.end_time = std::nullopt;
    m_app_state.filters.metadata.UpdateBackBufferCopyLocking(
        [](Data::Filters::FiltersGeneralMetadata& metadata) {
            metadata[Data::Filters::EFiltersMetadataFlag::Applied] = false;
        });

    std::thread{[this,
                 log_path,
                 history_entry = std::move(history_entry),
                 load_parsed,
                 failed_retry = std::move(failed_retry)]() mutable {
        RunLogsImport(
            std::move(log_path),
            std::move(history_entry),
            load_parsed,
            std::move(failed_retry.log),
            failed_retry.load_parsed);
    }}.detach();

    return true;
}

bool BeaverApplication::RequestLogsExport(std::filesystem::path const& path)
{
    LOG_SCOPE("::RequestLogsExport()");

    if (m_app_state.logs_progress.operation != ELogsOperation::None)
    {
        PushNotification("Another logs operation is already in progress.");
        return false;
    }
    if (m_app_state.logs.table_header.empty())
    {
        PushNotification("Load logs before exporting.");
        return false;
    }

    m_app_state.logs_progress.operation = ELogsOperation::Export;
    m_app_state.logs_progress.start_time = std::chrono::steady_clock::now();
    m_app_state.logs_progress.end_time = std::nullopt;

    std::thread{[this, path]() mutable { RunLogsExport(std::move(path)); }}.detach();
    return true;
}

bool BeaverApplication::CancelLogsOperation()
{
    auto const operation = m_app_state.logs_progress.operation;
    if (operation == ELogsOperation::None)
    {
        return false;
    }
    if (operation != ELogsOperation::Import && operation != ELogsOperation::Filter &&
        operation != ELogsOperation::Search && operation != ELogsOperation::DisableFilter)
    {
        return false;
    }

    m_app_state.logs_plugin.RequestOperationCancellation();
    PushNotification("Cancellation requested.");
    return true;
}

void BeaverApplication::RunLogsExport(std::filesystem::path path)
{
    LOG_SCOPE("::RunLogsExport()");

    try
    {
        std::ofstream file{path, std::ios::binary | std::ios::trunc};
        if (!file.is_open())
        {
            throw std::runtime_error(std::format("Cannot open '{}'", path.string()));
        }

        std::optional<std::size_t> raw_log_column{};
        for (std::size_t index = 0; index < m_app_state.logs.table_header.size(); ++index)
        {
            if (m_app_state.logs.table_header[index].display_name.starts_with("Raw Log"))
            {
                raw_log_column = index;
                break;
            }
        }

        auto const total_rows = m_app_state.logs_plugin.GetTotalLogs();
        TextLogsExportWriter writer{.file = &file, .raw_log_column = raw_log_column};
        static constexpr std::size_t chunk_size{10'000};

        for (std::size_t begin = 0; begin < total_rows; begin += chunk_size)
        {
            auto const end = std::min(begin + chunk_size, total_rows);
            auto const range = Beaver::API::LogsPlugin::Range{.begin = begin, .end = end};
            m_app_state.logs_plugin.GetLogs(
                std::span{&range, 1},
                +[](void* user_data,
                    std::size_t const,
                    Beaver::API::LogsPlugin::Private::ABI::Safe::LogRowData const* data) {
                    auto& writer = *static_cast<TextLogsExportWriter*>(user_data);
                    auto const values = std::span{data->data, data->size};
                    Data::Logs::WriteTextExportRow(*writer.file, values, writer.raw_log_column);
                    ++writer.written_rows;
                },
                +[](void*, std::size_t, Beaver::API::LogsPlugin::LogRowMetadata const*) {},
                &writer);
        }

        if (!file)
        {
            throw std::runtime_error(std::format("Cannot write '{}'", path.string()));
        }

        PushNotification(std::format("Exported {} logs to {}", writer.written_rows, path.string()));
    }
    catch (std::exception const& error)
    {
        LOG_ERROR("::RunLogsExport(): {}", error.what());
        PushNotification(std::format("Failed to export logs: {}", error.what()));
    }

    m_app_state.logs_progress.operation = ELogsOperation::None;
    m_app_state.logs_progress.end_time = std::chrono::steady_clock::now();
}

void BeaverApplication::RunLogsImport(
    std::filesystem::path log_path,
    Data::Logs::ImportedLog history_entry,
    bool const load_parsed,
    Data::Logs::ImportedLog failed_retry_log,
    bool const failed_retry_load_parsed)
{
    LOG_SCOPE("::RunLogsImport()");
    LOG_INFO("Importing log file: \"{}\"", log_path);

    try
    {
        auto& app_state{m_app_state};
        std::string saved_configuration{};
        if (load_parsed)
        {
            saved_configuration = app_state.logs_plugin.GetConfiguration();
            bool const configuration_applied =
                history_entry.plugin_configuration.empty() ||
                app_state.logs_plugin.SetConfiguration(history_entry.plugin_configuration);
            bool const loaded = configuration_applied && app_state.logs_plugin.LoadLogs(log_path);

            if (!saved_configuration.empty())
            {
                if (!app_state.logs_plugin.SetConfiguration(saved_configuration))
                {
                    PushNotification("Failed to restore the current logs plugin configuration.");
                }
            }

            if (!loaded)
            {
                throw std::runtime_error("Parsed storage is unavailable or incompatible");
            }
        }
        else
        {
            app_state.logs_plugin.ImportLogs(log_path);
        }
        if (app_state.logs_plugin.IsOperationCancellationRequested())
        {
            app_state.logs.table_header.clear();
            PushNotification(std::format("Cancelled importing: {}", log_path.string()));
            ClearStorageRetry();
            m_app_state.logs_progress.operation = ELogsOperation::None;
            m_app_state.logs_progress.end_time = std::chrono::steady_clock::now();
            return;
        }
        auto const table_header = app_state.logs_plugin.GetTableHeader();
        app_state.logs.table_header.assign(table_header.begin(), table_header.end());

        RecordImportedLog(std::move(history_entry));
        ClearStorageRetry();

        app_state.logs.visible.UpdateBackBufferSwap(
            [row_size = app_state.logs.table_header.size()](Data::Logs::VisibleLogs& visible) {
                for (auto& id_to_row : visible.logs)
                {
                    id_to_row.second.data.resize(row_size);
                }
            },
            [](Data::Logs::VisibleLogs&) {});

        std::unordered_map<std::string_view, Graphite::Common::Utility::UniqueID> column_lookup{};
        column_lookup.reserve(table_header.size());
        for (auto const& column : table_header)
        {
            column_lookup.emplace(column.display_name, column.id);
        }

        static auto const s_default_id = Graphite::Common::Utility::UniqueID::GetDefault();
        bool any_condition_changed{false};
        app_state.filters.tabs.UpdateBackBufferCopy([&column_lookup, &any_condition_changed](
                                                        std::vector<Data::Filters::Tab::Ptr>& tabs) {
            for (auto& tab : tabs)
            {
                tab->filters.UpdateBackBufferCopy(
                    [&column_lookup,
                     &any_condition_changed](std::vector<Data::Filters::Filter::Ptr>& filters) {
                        for (auto& filter : filters)
                        {
                            filter->conditions.UpdateBackBufferCopy(
                                [&column_lookup, &any_condition_changed](
                                    std::vector<Data::Filters::Condition::Ptr>& conditions) {
                                    for (auto& condition : conditions)
                                    {
                                        if (!condition)
                                            continue;

                                        auto new_condition =
                                            std::make_shared<Data::Filters::Condition>(*condition);
                                        if (auto const it = column_lookup.find(
                                                new_condition->over_column_display_name);
                                            it != column_lookup.end())
                                        {
                                            if (new_condition->over_column_id != it->second)
                                            {
                                                any_condition_changed = true;
                                                new_condition->over_column_id = it->second;
                                            }
                                        }
                                        else
                                        {
                                            any_condition_changed = true;
                                            new_condition->over_column_id = s_default_id;
                                            new_condition->over_column_display_name = "None";
                                        }

                                        condition = std::move(new_condition);
                                    }
                                });
                        }
                    });
            }
        });

        if (any_condition_changed)
        {
            app_state.filters.metadata.UpdateBackBufferCopyLocking(
                [](Data::Filters::FiltersGeneralMetadata& metadata) {
                    metadata[Data::Filters::EFiltersMetadataFlag::SavedToDisk] = false;
                });
        }

        PushNotification(
            std::format("{} logs: {}", load_parsed ? "Loaded parsed" : "Imported", log_path.string()));
        LOG_INFO("{} finished.", load_parsed ? "Parsed load" : "Import");
    }
    catch (std::exception const& e)
    {
        SetStorageRetry(
            StorageRetry{
                .operation = EStorageRetryOperation::Load,
                .log = std::move(failed_retry_log),
                .load_parsed = failed_retry_load_parsed});
        LOG_ERROR("::RunLogsImport(): failed to import '{}': {}", log_path, e.what());
        PushNotification(std::format("Failed to import logs: {}", e.what()));
    }

    m_app_state.logs_progress.operation = ELogsOperation::None;
    m_app_state.logs_progress.end_time = std::chrono::steady_clock::now();
}

void BeaverApplication::UseSentinelLogsPlugin()
{
    LOG_SCOPE("::UseSentinelLogsPlugin()");

    if (m_app_state.loaded_plugin_library)
    {
        m_app_state.logs_plugin.OnDisable({});
    }
    m_app_state.logs_plugin =
        Beaver::API::LogsPlugin::Private::LogsPluginAdapter{Beaver::SentinelLogsPlugin::Create()};
    m_app_state.selected_logs_plugin_path.clear();
    m_app_state.loaded_plugin_library.reset();

    Beaver::API::LogsPlugin::OnEnableData enable_data{
        .plugin_home_path = GetHomePath() / std::string(m_app_state.logs_plugin.GetDirectoryName())};
    std::filesystem::create_directories(enable_data.plugin_home_path);
    m_app_state.logs_plugin.OnEnable(enable_data);

    m_app_state.logs.table_header.clear();
}

std::vector<Data::Logs::ImportedLog> BeaverApplication::GetImportedLogs() const
{
    std::lock_guard lock{m_imported_logs_mutex};
    return m_app_state.logs.imported;
}

bool BeaverApplication::RemoveImportedLog(Data::Logs::ImportedLog const& log)
{
    if (!log.plugin_path.empty() && !LoadLogsPlugin(log.plugin_path))
    {
        SetStorageRetry(StorageRetry{.operation = EStorageRetryOperation::Delete, .log = log});
        return false;
    }
    if (!m_app_state.logs_plugin.DeleteLogs(log.path))
    {
        SetStorageRetry(StorageRetry{.operation = EStorageRetryOperation::Delete, .log = log});
        PushNotification("Failed to delete parsed logs storage.");
        return false;
    }

    bool removed{false};
    {
        std::lock_guard lock{m_imported_logs_mutex};
        removed = Data::Logs::RemoveImportedLog(m_app_state.logs.imported, log.path);
    }

    if (removed)
    {
        SaveImportedLogsToDisk();
        ClearStorageRetry();
    }
    return removed;
}

bool BeaverApplication::RetryFailedStorageOperation()
{
    StorageRetry retry{};
    {
        std::lock_guard lock{m_storage_retry_mutex};
        retry = m_storage_retry;
    }

    if (retry.operation == EStorageRetryOperation::Load)
    {
        return RequestLogsImport(
            retry.log.path, retry.log.plugin_path, retry.load_parsed, retry.log.plugin_configuration);
    }
    if (retry.operation == EStorageRetryOperation::Delete)
    {
        return RemoveImportedLog(retry.log);
    }
    return false;
}

std::string BeaverApplication::GetFailedStorageOperationMessage() const
{
    std::lock_guard lock{m_storage_retry_mutex};
    switch (m_storage_retry.operation)
    {
    case EStorageRetryOperation::Load:
        return "Last storage load failed.";
    case EStorageRetryOperation::Delete:
        return "Last storage delete failed.";
    default:
        return {};
    }
}

void BeaverApplication::SetStorageRetry(StorageRetry retry)
{
    std::lock_guard lock{m_storage_retry_mutex};
    m_storage_retry = std::move(retry);
}

void BeaverApplication::ClearStorageRetry()
{
    std::lock_guard lock{m_storage_retry_mutex};
    m_storage_retry = {};
}

std::uintmax_t BeaverApplication::GetImportedLogsStorageSize(Data::Logs::ImportedLog const& log)
{
    std::filesystem::path const storage_path =
        !log.storage_path.empty()
            ? log.storage_path
            : GetHomePath() / log.plugin_directory_name / (log.path.filename().string() + ".db");

    std::error_code error{};
    if (!std::filesystem::is_directory(storage_path, error) || error)
    {
        return 0;
    }

    std::uintmax_t size{0};
    for (auto const& entry : std::filesystem::recursive_directory_iterator(
             storage_path, std::filesystem::directory_options::skip_permission_denied, error))
    {
        std::error_code file_error{};
        if (entry.is_regular_file(file_error) && !file_error)
        {
            size += entry.file_size(file_error);
        }
    }
    return error ? 0 : size;
}

void BeaverApplication::RecordImportedLog(Data::Logs::ImportedLog log)
{
    {
        std::lock_guard lock{m_imported_logs_mutex};
        Data::Logs::UpsertImportedLog(m_app_state.logs.imported, std::move(log));
    }
    SaveImportedLogsToDisk();
}

void BeaverApplication::PushNotification(std::string message, std::string title)
{
    std::lock_guard lock{m_notifications_mutex};
    m_notifications.push_back(Notification{.message = std::move(message), .title = std::move(title)});
}

std::vector<BeaverApplication::Notification> BeaverApplication::TakeNotifications()
{
    std::lock_guard lock{m_notifications_mutex};
    auto notifications = std::move(m_notifications);
    m_notifications.clear();
    return notifications;
}

void BeaverApplication::SaveFiltersSwatchesToDisk() const
{
    LOG_SCOPE("::SaveFiltersSwatches()");

    Graphite::Settings::PersistentSettings settings{GetHomePath(), "swatches"};

    settings.SetJsonValue("swatches", m_app_state.filters.colors_swatches);

    settings.Save();
}

void BeaverApplication::LoadFiltersSwatchesFromDisk()
{
    LOG_SCOPE("::LoadFiltersSwatches()");

    Graphite::Settings::PersistentSettings settings{GetHomePath(), "swatches"};

    auto& swatches{m_app_state.filters.colors_swatches};

    if (auto const json_val = settings.GetJsonValue("swatches"))
    {
        swatches =
            json_val->get<std::vector<Beaver::API::LogsPlugin::Private::ABI::Unsafe::Highlight>>();
    }
    else
    {
        // clang-format off

        swatches = {

            // --- Standard Severity ---

            {ImVec4(1.00f, 0.35f, 0.35f, 1.0f), ImVec4(0.45f, 0.05f, 0.05f, 0.35f)}, // Soft Red (Error / Critical)
            {ImVec4(1.00f, 0.75f, 0.20f, 1.0f), ImVec4(0.45f, 0.25f, 0.00f, 0.35f)}, // Warm Amber (Warning)
            {ImVec4(0.30f, 0.80f, 1.00f, 1.0f), ImVec4(0.05f, 0.25f, 0.45f, 0.35f)}, // Cyan (Info)
            {ImVec4(0.35f, 0.90f, 0.45f, 1.0f), ImVec4(0.05f, 0.35f, 0.10f, 0.35f)}, // Mint Green (Success / OK)
            {ImVec4(0.70f, 0.70f, 0.70f, 1.0f), ImVec4(0.20f, 0.20f, 0.20f, 0.30f)}, // Neutral Gray (Muted / Verbose)

            // --- Extended Spectrum ---

            {ImVec4(1.00f, 0.90f, 0.20f, 1.0f), ImVec4(0.40f, 0.35f, 0.00f, 0.35f)}, // Bright Gold (Search Matches / Focus)
            {ImVec4(0.20f, 0.90f, 0.85f, 1.0f), ImVec4(0.00f, 0.30f, 0.30f, 0.35f)}, // Teal / Turquoise (Network / IO)
            {ImVec4(0.40f, 0.60f, 1.00f, 1.0f), ImVec4(0.10f, 0.15f, 0.45f, 0.35f)}, // Electric Blue (System / Core)
            {ImVec4(0.75f, 0.50f, 1.00f, 1.0f), ImVec4(0.25f, 0.10f, 0.35f, 0.35f)}, // Lavender (Special / Highlight)
            {ImVec4(1.00f, 0.40f, 0.75f, 1.0f), ImVec4(0.40f, 0.05f, 0.25f, 0.35f)}, // Hot Pink (Fatal / Assertion)
            {ImVec4(0.70f, 0.95f, 0.20f, 1.0f), ImVec4(0.25f, 0.35f, 0.00f, 0.35f)}, // Lime Green (Performance / Metrics)
            {ImVec4(1.00f, 0.55f, 0.40f, 1.0f), ImVec4(0.45f, 0.15f, 0.10f, 0.35f)}, // Coral / Salmon (Memory / Resources)
            {ImVec4(1.00f, 0.80f, 0.65f, 1.0f), ImVec4(0.35f, 0.20f, 0.15f, 0.35f)}, // Peach / Cream (User Interaction)
            {ImVec4(0.95f, 0.30f, 0.50f, 1.0f), ImVec4(0.35f, 0.05f, 0.15f, 0.35f)}  // Deep Rose (Security / Audit)

        };

        // clang-format on

        SaveFiltersSwatchesToDisk();
    }
}

void BeaverApplication::SaveFiltersToDisk() const
{
    LOG_SCOPE("::SaveFiltersToFile()");

    try
    {
        const char* home = std::getenv("HOME");

        if (!home)
            home = ".";

        std::filesystem::path config_dir = std::filesystem::path(home) / ".beaver";

        // Build JSON structure

        auto const& tabs = m_app_state.filters.tabs.GetFront();

        nlohmann::json tabs_json = nlohmann::json::array();

        for (auto const& tab : tabs)
        {
            nlohmann::json tab_json;

            tab_json["name"] = tab->name;

            tab_json["is_active"] = static_cast<bool>(
                tab->operator[](Beaver::Application::Data::Filters::ETabFlag::IsActive));

            nlohmann::json filters_json = nlohmann::json::array();

            for (auto const& filter : tab->filters.GetFront())
            {
                nlohmann::json filter_json;

                filter_json["name"] = filter->name;
                filter_json["priority"] = filter->priority;

                filter_json["is_active"] = static_cast<bool>(
                    filter->operator[](Beaver::Application::Data::Filters::EFilterFlag::IsActive));

                filter_json["is_highlight_only"] = static_cast<bool>(filter->operator[](
                    Beaver::Application::Data::Filters::EFilterFlag::IsHighlightOnly));

                filter_json["is_collapsed"] = static_cast<bool>(
                    filter->operator[](Beaver::Application::Data::Filters::EFilterFlag::IsCollapsed));

                // Colors

                nlohmann::json foreground_json;

                foreground_json["x"] = filter->colors.foreground.x;
                foreground_json["y"] = filter->colors.foreground.y;
                foreground_json["z"] = filter->colors.foreground.z;
                foreground_json["w"] = filter->colors.foreground.w;

                filter_json["foreground"] = foreground_json;

                nlohmann::json background_json;

                background_json["x"] = filter->colors.background.x;
                background_json["y"] = filter->colors.background.y;
                background_json["z"] = filter->colors.background.z;
                background_json["w"] = filter->colors.background.w;

                filter_json["background"] = background_json;

                // Conditions

                nlohmann::json conditions_json = nlohmann::json::array();

                for (auto const& condition : filter->conditions.GetFront())
                {
                    nlohmann::json condition_json;

                    condition_json["over_column_id"] = condition->over_column_id.ToString();

                    condition_json["over_column_display_name"] = condition->over_column_display_name;

                    condition_json["over_column_display_name"] = condition->over_column_display_name;

                    condition_json["data"] = condition->data;

                    condition_json["is_regex"] = static_cast<bool>(condition->operator[](
                        Beaver::Application::Data::Filters::EConditionFlag::IsRegex));

                    condition_json["is_equals"] = static_cast<bool>(condition->operator[](
                        Beaver::Application::Data::Filters::EConditionFlag::IsEquals));

                    condition_json["is_case_sensitive"] = static_cast<bool>(condition->operator[](
                        Beaver::Application::Data::Filters::EConditionFlag::IsCaseSensitive));

                    conditions_json.push_back(condition_json);
                }

                filter_json["conditions"] = conditions_json;

                filters_json.push_back(filter_json);
            }

            tab_json["filters"] = filters_json;

            tabs_json.push_back(tab_json);
        }

        // Save using PersistentSettings

        Graphite::Settings::PersistentSettings settings(config_dir, "filters");

        settings.SetJsonValue("tabs", tabs_json);

        settings.Save();

        LOG_INFO(
            "::SaveFiltersToFile(): Successfully saved filters to {}/filters.json",
            config_dir.string());

        // Mark as saved

        const_cast<AppState&>(m_app_state)
            .filters.metadata.UpdateBackBufferCopyLocking(
                [](Beaver::Application::Data::Filters::FiltersGeneralMetadata& metadata) {
                    metadata[Beaver::Application::Data::Filters::EFiltersMetadataFlag::SavedToDisk] =
                        true;
                });
    }
    catch (std::exception const& e)
    {
        LOG_ERROR("::SaveFiltersToFile(): Failed to save filters: {}", e.what());
    }
}

void BeaverApplication::LoadFiltersFromDisk()
{
    LOG_SCOPE("::LoadFiltersFromFile()");

    try
    {
        const char* home = std::getenv("HOME");

        if (!home)
            home = ".";

        std::filesystem::path config_dir = std::filesystem::path(home) / ".beaver";

        // Create PersistentSettings for filters

        Graphite::Settings::PersistentSettings settings(config_dir, "filters");

        // Get the JSON data

        auto tabs_json_opt = settings.GetJsonValue("tabs");

        if (!tabs_json_opt)
        {
            LOG_INFO("::LoadFiltersFromFile(): No saved filters found, using defaults");

            return;
        }

        auto const& tabs_json = *tabs_json_opt;

        if (!tabs_json.is_array() || tabs_json.empty())
        {
            LOG_WARN("::LoadFiltersFromFile(): Invalid or empty filters file format");

            return;
        }

        std::vector<Beaver::Application::Data::Filters::Tab::Ptr> loaded_tabs;

        for (auto const& tab_json : tabs_json)
        {
            auto tab_ptr = std::make_shared<Beaver::Application::Data::Filters::Tab>();

            tab_ptr->id = Graphite::Common::Utility::UniqueID::Generate();

            tab_ptr->name = tab_json.at("name").get<std::string>();

            (*tab_ptr)[Beaver::Application::Data::Filters::ETabFlag::IsActive] =
                tab_json.at("is_active").get<bool>();

            std::vector<Beaver::Application::Data::Filters::Filter::Ptr> loaded_filters;

            auto const& filters_json = tab_json.at("filters");

            for (auto const& filter_json : filters_json)
            {
                auto filter_ptr = std::make_shared<Beaver::Application::Data::Filters::Filter>();

                filter_ptr->id = Graphite::Common::Utility::UniqueID::Generate();

                filter_ptr->name = filter_json.at("name").get<std::string>();

                filter_ptr->priority =
                    static_cast<std::uint8_t>(filter_json.at("priority").get<int>());

                (*filter_ptr)[Beaver::Application::Data::Filters::EFilterFlag::IsActive] =
                    filter_json.at("is_active").get<bool>();

                (*filter_ptr)[Beaver::Application::Data::Filters::EFilterFlag::IsHighlightOnly] =
                    filter_json.at("is_highlight_only").get<bool>();

                (*filter_ptr)[Beaver::Application::Data::Filters::EFilterFlag::IsCollapsed] =
                    filter_json.at("is_collapsed").get<bool>();

                // Load colors

                auto const& fg = filter_json.at("foreground");

                filter_ptr->colors.foreground.x = fg.at("x").get<float>();

                filter_ptr->colors.foreground.y = fg.at("y").get<float>();

                filter_ptr->colors.foreground.z = fg.at("z").get<float>();

                filter_ptr->colors.foreground.w = fg.at("w").get<float>();

                auto const& bg = filter_json.at("background");

                filter_ptr->colors.background.x = bg.at("x").get<float>();

                filter_ptr->colors.background.y = bg.at("y").get<float>();

                filter_ptr->colors.background.z = bg.at("z").get<float>();

                filter_ptr->colors.background.w = bg.at("w").get<float>();

                m_app_state.filters.id_to_metadata.emplace(
                    filter_ptr->id,
                    Data::Logs::SharedFilterMetadata{
                        .colors = {
                            .foreground{filter_ptr->colors.foreground},
                            .background = {filter_ptr->colors.background}}});

                // Load conditions

                std::vector<Beaver::Application::Data::Filters::Condition::Ptr> loaded_conditions;

                auto const& conditions_json = filter_json.at("conditions");

                for (auto const& condition_json : conditions_json)
                {
                    auto condition_ptr =
                        std::make_shared<Beaver::Application::Data::Filters::Condition>();

                    condition_ptr->id = Graphite::Common::Utility::UniqueID::Generate();

                    condition_ptr->over_column_id = Graphite::Common::Utility::UniqueID{
                        condition_json.at("over_column_id").get<std::string>()};

                    condition_ptr->over_column_display_name =
                        condition_json.at("over_column_display_name").get<std::string>();

                    condition_ptr->data = condition_json.at("data").get<std::string>();

                    (*condition_ptr)[Beaver::Application::Data::Filters::EConditionFlag::IsRegex] =
                        condition_json.at("is_regex").get<bool>();

                    (*condition_ptr)[Beaver::Application::Data::Filters::EConditionFlag::IsEquals] =
                        condition_json.at("is_equals").get<bool>();

                    (*condition_ptr)[Beaver::Application::Data::Filters::EConditionFlag::IsCaseSensitive] =
                        condition_json.at("is_case_sensitive").get<bool>();

                    loaded_conditions.push_back(std::move(condition_ptr));
                }

                filter_ptr->conditions.Init(
                    std::vector(loaded_conditions), std::move(loaded_conditions));

                loaded_filters.push_back(std::move(filter_ptr));
            }

            tab_ptr->filters.Init(std::vector(loaded_filters), std::move(loaded_filters));

            tab_ptr->UpdateImGuiID();

            loaded_tabs.push_back(std::move(tab_ptr));
        }

        if (loaded_tabs.empty())
        {
            LOG_WARN("::LoadFiltersFromFile(): Loaded filters file is empty, using defaults");

            return;
        }

        m_app_state.filters.tabs.UpdateBackBufferCopy([&](auto& tabs_back) {
            tabs_back = std::move(loaded_tabs);
            tabs_back.shrink_to_fit();
        });

        LOG_INFO("::LoadFiltersFromFile(): Successfully loaded {} tabs from disk", tabs_json.size());

        m_app_state.filters.metadata.UpdateBackBufferCopyLocking(
            [](Beaver::Application::Data::Filters::FiltersGeneralMetadata& metadata) {
                metadata[Beaver::Application::Data::Filters::EFiltersMetadataFlag::SavedToDisk] = true;
            });
    }
    catch (std::exception const& e)
    {
        LOG_ERROR("::LoadFiltersFromFile(): Failed to load filters: {}", e.what());
    }
}

void BeaverApplication::SavePluginPathToDisk() const
{
    LOG_SCOPE("::SavePluginPathToFile()");

    try
    {
        const char* home = std::getenv("HOME");

        if (!home)
            home = ".";

        std::filesystem::path config_dir = std::filesystem::path(home) / ".beaver";

        // Create PersistentSettings for plugin config

        Graphite::Settings::PersistentSettings settings(config_dir, "plugin_config");

        // Save plugin path

        settings.set<std::string>("plugin_path", m_app_state.selected_logs_plugin_path.string());

        settings.Save();

        LOG_INFO(
            "::SavePluginPathToFile(): Successfully saved plugin path to {}/plugin_config.json",
            config_dir.string());
    }
    catch (std::exception const& e)
    {
        LOG_ERROR("::SavePluginPathToFile(): Failed to save plugin path: {}", e.what());
    }
}

void BeaverApplication::LoadPluginPathFromDisk()
{
    LOG_SCOPE("::LoadPluginPathFromFile()");

    try
    {
        const char* home = std::getenv("HOME");

        if (!home)
            home = ".";

        std::filesystem::path config_dir = std::filesystem::path(home) / ".beaver";

        // Create PersistentSettings for plugin config

        Graphite::Settings::PersistentSettings settings(config_dir, "plugin_config");

        // Load plugin path

        if (auto plugin_path_opt = settings.get<std::string>("plugin_path"))
        {
            std::filesystem::path plugin_path(*plugin_path_opt);

            // Validate that the plugin file still exists

            if (!plugin_path.empty() && std::filesystem::exists(plugin_path))
            {
                m_app_state.selected_logs_plugin_path = plugin_path;

                LOG_INFO("::LoadPluginPathFromFile(): Loaded plugin path: {}", *plugin_path_opt);
            }
            else if (!plugin_path.empty())
            {
                LOG_WARN(
                    "::LoadPluginPathFromFile(): Saved plugin path no longer exists: {}",
                    *plugin_path_opt);
            }
        }
        else
        {
            LOG_ERROR("::LoadPluginPathFromFile(): No saved plugin configuration found");
        }
    }
    catch (std::exception const& e)
    {
        LOG_ERROR("::LoadPluginPathFromFile(): Failed to load plugin path: {}", e.what());
    }
}

} // namespace Beaver::Application
