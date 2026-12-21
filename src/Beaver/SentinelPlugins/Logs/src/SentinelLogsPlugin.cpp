/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file SentinelLogsPlugin.cpp
/// @author Alexandru Delegeanu
/// @version 0.12
/// @brief Do nothing...
///

#include "Beaver/SentinelPlugins/Logs/SentinelLogsPlugin.hpp"
#include "Beaver/API/LogsPlugin/Private/ABI/Adapter.hpp"
#include "Beaver/API/LogsPlugin/Private/ABI/Safe.hpp"
#include "Graphite/Common/UI/ImGuiHelpers.hpp"
#include "Graphite/Logger.hpp"

DEFINE_LOG_SCOPE(Beaver::SentinelLogsPlugin);
USE_LOG_SCOPE(Beaver::SentinelLogsPlugin);

namespace Beaver::SentinelLogsPlugin {

namespace ABI = Beaver::API::LogsPlugin::Private::ABI;

SentinelLogsPlugin::SentinelLogsPlugin()
{
    LOG_INFO("::SentinelLogsPlugin()");
}

void SentinelLogsPlugin::OnEnable(Beaver::API::LogsPlugin::OnEnableData const& /*data*/)
{
    LOG_INFO("::OnEnable()");
}

void SentinelLogsPlugin::OnDisable(Beaver::API::LogsPlugin::OnDisableData const& /*data*/)
{
    LOG_INFO("::OnDisable()");
}

std::string_view SentinelLogsPlugin::GetDisplayName() const
{
    return "SentinelLogsPlugin";
}

std::string_view SentinelLogsPlugin::GetDirectoryName() const
{
    return "SentinelLogsPlugin";
}

void SentinelLogsPlugin::RenderMenu()
{
    LOG_INFO("::RenderMenu()");
}

void SentinelLogsPlugin::ImportLogs(std::filesystem::path const& /*path*/)
{
    LOG_INFO("::ImportLogs()");
}

bool SentinelLogsPlugin::LoadLogs(std::filesystem::path const& /*path*/)
{
    return false;
}

bool SentinelLogsPlugin::DeleteLogs(std::filesystem::path const& /*path*/)
{
    return false;
}

std::uintmax_t SentinelLogsPlugin::GetLogsStorageSize(std::filesystem::path const& /*path*/) const
{
    return 0;
}

std::filesystem::path SentinelLogsPlugin::GetLogsStoragePath(std::filesystem::path const& path) const
{
    return path;
}

std::string SentinelLogsPlugin::GetConfiguration() const
{
    return {};
}

bool SentinelLogsPlugin::SetConfiguration(std::string_view const /*configuration*/)
{
    return false;
}

void SentinelLogsPlugin::ResetOperationCancellation()
{
}

void SentinelLogsPlugin::RequestOperationCancellation()
{
}

bool SentinelLogsPlugin::IsOperationCancellationRequested() const
{
    return false;
}

void SentinelLogsPlugin::ApplyFilters(
    std::span<ABI::Unsafe::Filter const> const /*_filters*/,
    std::span<ABI::Unsafe::Filter const> const /*_highlight_only*/)
{
    LOG_SCOPE("::ApplyFilters()");
}

void SentinelLogsPlugin::DisableFilters()
{
    LOG_SCOPE("::DisableFilters()");
}

std::size_t SentinelLogsPlugin::GetFilterMatchCount(
    Graphite::Common::Utility::UniqueID const& /*filter_id*/) const
{
    return 0;
}

std::span<Beaver::API::LogsPlugin::ColumnDetails const> SentinelLogsPlugin::GetTableHeader() const
{
    LOG_SCOPE("::GetTableHeader()");
    return {};
}

std::size_t SentinelLogsPlugin::GetTotalLogs(Beaver::API::LogsPlugin::ELogsScope const /*scope*/) const
{
    LOG_SCOPE("::GetTotalLogs()");
    return 0;
}

void SentinelLogsPlugin::GetLogs(
    std::span<ABI::Safe::Range const> const /* ranges */,
    Beaver::API::LogsPlugin::WriteLogRowDataFn /* write_data */,
    Beaver::API::LogsPlugin::WriteLogRowMetadataFn /* write_metadata */,
    void* /* user_data */,
    Beaver::API::LogsPlugin::ELogsScope const /*scope*/)
{
    LOG_SCOPE("::GetLogs()");
}

std::optional<std::size_t> SentinelLogsPlugin::GetNextLog(
    Graphite::Common::Utility::UniqueID const& /*filter_id*/,
    std::size_t const /*current_index*/)
{
    LOG_SCOPE("::GetNextLog()");
    return std::nullopt;
}

std::optional<std::size_t> SentinelLogsPlugin::GetPrevLog(
    Graphite::Common::Utility::UniqueID const& /*filter_id*/,
    std::size_t const /*current_index*/)
{
    LOG_SCOPE("::GetPrevLog()");
    return std::nullopt;
}

std::optional<std::size_t> SentinelLogsPlugin::SearchNextLog(
    Graphite::Common::Utility::UniqueID const& /*column_id*/,
    std::string_view const /*text*/,
    std::size_t const /*current_index*/,
    bool const /*ignore_case*/,
    bool const /*regex*/,
    bool const /*invert*/)
{
    LOG_SCOPE("::SearchNextLog()");
    return std::nullopt;
}

std::optional<std::size_t> SentinelLogsPlugin::SearchPrevLog(
    Graphite::Common::Utility::UniqueID const& /*column_id*/,
    std::string_view const /*text*/,
    std::size_t const /*current_index*/,
    bool const /*ignore_case*/,
    bool const /*regex*/,
    bool const /*invert*/)
{
    LOG_SCOPE("::SearchPrevLog()");
    return std::nullopt;
}

std::size_t SentinelLogsPlugin::GetLogsOperationTarget() const
{
    return 0;
}

std::size_t SentinelLogsPlugin::GetLogsOperationProgress() const
{
    return 0;
}

ABI::Safe::ELogsOperationUnit SentinelLogsPlugin::GetLogsOperationUnit() const
{
    return ABI::Safe::ELogsOperationUnit::Logs;
}

Beaver::API::LogsPlugin::Private::LogsPluginAPI Create()
{
    using Plugin = Beaver::SentinelLogsPlugin::SentinelLogsPlugin;
    using API = Beaver::API::LogsPlugin::Private::LogsPluginAPI;
    namespace Safe = Beaver::API::LogsPlugin::Private::ABI::Safe;
    namespace Adapter = Beaver::API::LogsPlugin::Private::ABI::Adapter;

    auto* plugin = new Plugin{};

    return API{
        .instance = plugin,

        .Destroy = +[](void* instance) { delete static_cast<Plugin*>(instance); },

        .GetDisplayName =
            +[](void const* instance) {
                auto const* plugin = static_cast<Plugin const*>(instance);
                return Adapter::ToSafe(plugin->GetDisplayName());
            },

        .GetDirectoryName =
            +[](void const* instance) {
                auto const* plugin = static_cast<Plugin const*>(instance);
                return Adapter::ToSafe(plugin->GetDirectoryName());
            },

        .OnEnable =
            +[](void* instance, Safe::OnEnableData const data) {
                auto* plugin = static_cast<Plugin*>(instance);
                plugin->OnEnable(Adapter::ToNative(data));
            },

        .OnDisable =
            +[](void* instance, Safe::OnDisableData const data) {
                auto* plugin = static_cast<Plugin*>(instance);
                plugin->OnDisable(Adapter::ToNative(data));
            },

        .RenderMenu = +[](void* instance) { static_cast<Plugin*>(instance)->RenderMenu(); },

        .ImportLogs =
            +[](void* instance, Safe::StringView const path) {
                auto* plugin = static_cast<Plugin*>(instance);
                plugin->ImportLogs(std::filesystem::path{Adapter::ToNative(path)});
            },

        .GetNextLog =
            +[](void* instance,
                Safe::UniqueID const filter_id,
                std::size_t const current_index,
                std::size_t* const out_index) {
                auto* plugin = static_cast<Plugin*>(instance);

                auto const result = plugin->GetNextLog(Adapter::ToNative(filter_id), current_index);

                if (!result)
                    return false;

                *out_index = *result;
                return true;
            },

        .GetPrevLog =
            +[](void* instance,
                Safe::UniqueID const filter_id,
                std::size_t const current_index,
                std::size_t* const out_index) {
                auto* plugin = static_cast<Plugin*>(instance);

                auto const result = plugin->GetPrevLog(Adapter::ToNative(filter_id), current_index);

                if (!result)
                    return false;

                *out_index = *result;
                return true;
            },

        .SearchNextLog =
            +[](void* instance,
                Safe::UniqueID const column_id,
                Safe::StringView const text,
                std::size_t const current_index,
                std::uint8_t const ignore_case,
                std::uint8_t const regex,
                std::uint8_t const invert,
                std::size_t* const out_index) {
                auto* plugin = static_cast<Plugin*>(instance);
                auto const result = plugin->SearchNextLog(
                    Adapter::ToNative(column_id),
                    Adapter::ToNative(text),
                    current_index,
                    ignore_case != 0,
                    regex != 0,
                    invert != 0);

                if (!result)
                    return false;

                *out_index = *result;
                return true;
            },

        .SearchPrevLog =
            +[](void* instance,
                Safe::UniqueID const column_id,
                Safe::StringView const text,
                std::size_t const current_index,
                std::uint8_t const ignore_case,
                std::uint8_t const regex,
                std::uint8_t const invert,
                std::size_t* const out_index) {
                auto* plugin = static_cast<Plugin*>(instance);
                auto const result = plugin->SearchPrevLog(
                    Adapter::ToNative(column_id),
                    Adapter::ToNative(text),
                    current_index,
                    ignore_case != 0,
                    regex != 0,
                    invert != 0);
                if (!result)
                    return false;
                *out_index = *result;
                return true;
            },

        .ApplyFilters =
            +[](void* instance, Safe::FiltersSpan const filters, Safe::FiltersSpan const highlight_only) {
                auto* plugin = static_cast<Plugin*>(instance);

                auto const native_filters_view = Adapter::ToNative(filters);
                auto const native_highlight_only_view = Adapter::ToNative(highlight_only);

                std::vector<ABI::Unsafe::Filter> native_filters;
                native_filters.reserve(native_filters_view.size());

                for (auto const& filter : native_filters_view)
                    native_filters.emplace_back(Adapter::ToNative(filter));

                std::vector<ABI::Unsafe::Filter> native_highlight_only;
                native_highlight_only.reserve(native_highlight_only_view.size());

                for (auto const& filter : native_highlight_only_view)
                    native_highlight_only.emplace_back(Adapter::ToNative(filter));

                plugin->ApplyFilters(native_filters, native_highlight_only);
            },

        .DisableFilters = +[](void* instance) { static_cast<Plugin*>(instance)->DisableFilters(); },

        .GetFilterMatchCount =
            +[](void const* instance, Safe::UniqueID const filter_id) {
                return static_cast<Plugin const*>(instance)->GetFilterMatchCount(
                    Adapter::ToNative(filter_id));
            },

        .GetTableHeader =
            +[](void const* instance) {
                auto const* plugin = static_cast<Plugin const*>(instance);
                auto const columns = plugin->GetTableHeader();

                static thread_local std::vector<Safe::ColumnDetails> safe_columns{};

                safe_columns.clear();
                safe_columns.reserve(columns.size());

                for (auto const& column : columns)
                    safe_columns.emplace_back(Adapter::ToSafe(column));

                return Safe::ColumnsDetailsSpan{
                    .data = safe_columns.data(), .size = safe_columns.size()};
            },

        .GetTotalLogs =
            +[](void const* instance, Safe::ELogsScope const scope) {
                return static_cast<Plugin const*>(instance)->GetTotalLogs(scope);
            },

        .GetLogs =
            +[](void* instance,
                Safe::RangesSpan const ranges,
                Safe::LogRowWriter writer,
                Safe::ELogsScope const scope) {
                auto* plugin = static_cast<Plugin*>(instance);

                plugin->GetLogs(
                    Adapter::ToNative(ranges),
                    writer.write_data,
                    writer.write_metadata,
                    writer.user_data,
                    scope);
            },

        .GetLogsOperationTarget =
            +[](void const* instance) {
                return static_cast<Plugin const*>(instance)->GetLogsOperationTarget();
            },

        .GetLogsOperationUnit =
            +[](void const* instance) {
                return static_cast<Plugin const*>(instance)->GetLogsOperationUnit();
            },

        .GetLogsOperationProgress =
            +[](void const* instance) {
                return static_cast<Plugin const*>(instance)->GetLogsOperationProgress();
            },

        .LoadLogs =
            +[](void* instance, Safe::StringView const path) {
                return static_cast<Plugin*>(instance)->LoadLogs(
                    std::filesystem::path{Adapter::ToNative(path)});
            },
        .GetConfiguration =
            +[](void const* instance) {
                static thread_local std::string configuration{};
                configuration = static_cast<Plugin const*>(instance)->GetConfiguration();
                return Adapter::ToSafe(std::string_view{configuration});
            },
        .SetConfiguration =
            +[](void* instance, Safe::StringView const configuration) {
                return static_cast<Plugin*>(instance)->SetConfiguration(
                    Adapter::ToNative(configuration));
            },
        .ResetOperationCancellation =
            +[](void* instance) { static_cast<Plugin*>(instance)->ResetOperationCancellation(); },
        .RequestOperationCancellation =
            +[](void* instance) { static_cast<Plugin*>(instance)->RequestOperationCancellation(); },
        .IsOperationCancellationRequested =
            +[](void const* instance) {
                return static_cast<std::uint8_t>(
                    static_cast<Plugin const*>(instance)->IsOperationCancellationRequested());
            },
        .DeleteLogs =
            +[](void* instance, Safe::StringView const path) {
                return static_cast<Plugin*>(instance)->DeleteLogs(
                    std::filesystem::path{Adapter::ToNative(path)});
            },
        .GetLogsStorageSize =
            +[](void const* instance, Safe::StringView const path) {
                return static_cast<Plugin const*>(instance)->GetLogsStorageSize(
                    std::filesystem::path{Adapter::ToNative(path)});
            },
        .GetLogsStoragePath =
            +[](void const* instance, Safe::StringView const path) {
                static thread_local std::string storage_path{};
                storage_path = static_cast<Plugin const*>(instance)
                                   ->GetLogsStoragePath(std::filesystem::path{Adapter::ToNative(path)})
                                   .string();
                return Adapter::ToSafe(std::string_view{storage_path});
            },
    };
}

} // namespace Beaver::SentinelLogsPlugin
