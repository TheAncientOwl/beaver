/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file ApplicationTest.cpp
/// @author Alexandru Delegeanu
/// @version 1.1
/// @brief Unit tests
///

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <random>
#include <sstream>

#include "Beaver/API/LogsPlugin/Private/ABI/Adapter.hpp"
#include "Beaver/Common/Utility/Math.hpp"
#include "Beaver/Data/AppState.hpp"
#include "Beaver/Data/FiltersSerialization.hpp"
#include "Beaver/SentinelPlugins/Logs/SentinelLogsPlugin.hpp"
#include "FiltersViewActions.hpp"
#include "Graphite/Common/UI/ImGuiHelpers.hpp"
#include "Graphite/Logger.hpp"
#include "LogsTableViewActions.hpp"
#include "Views/Settings/Modules/Theme.hpp"

namespace {

struct LoggerAutoShutdown
{
    ~LoggerAutoShutdown() { Graphite::Logger::GetLogger().Shutdown(); }
};

struct ImGuiContextScope
{
    ImGuiContextScope() : previous{ImGui::GetCurrentContext()}, current{ImGui::CreateContext()} {}

    ~ImGuiContextScope()
    {
        ImGui::DestroyContext(current);
        ImGui::SetCurrentContext(previous);
    }

    ImGuiContext* previous;
    ImGuiContext* current;
};

static LoggerAutoShutdown logger_auto_shutdown;

void SyncApplicationFilters(Beaver::Application::AppState& state)
{
    state.filters.tabs.SyncFrontBufferCopy();
}

Beaver::Application::Data::Filters::Tab::Ptr FirstTab(Beaver::Application::AppState& state)
{
    state.filters.tabs.SyncFrontBufferCopy();
    return state.filters.tabs.GetFront().front();
}

} // namespace

TEST(BeaverApplicationMathTest, CalculatesPercentage)
{
    EXPECT_FLOAT_EQ(Beaver::Common::Utility::Math::Percentage(1, 4), 25.0f);
    EXPECT_FLOAT_EQ(Beaver::Common::Utility::Math::Percentage(3, 2), 150.0f);
}

TEST(BeaverApplicationMathTest, ZeroTotalReturnsZero)
{
    EXPECT_FLOAT_EQ(Beaver::Common::Utility::Math::Percentage(10, 0), 0.0f);
}

TEST(BeaverApplicationUiTest, DarkensUnreadableHighlightTextOnLightTheme)
{
    ImGuiContextScope context;
    ImGui::StyleColorsLight();

    auto const adjusted = Graphite::Common::UI::GetReadableTextColor(
        ImVec4{1.0f, 1.0f, 1.0f, 1.0f}, ImVec4{0.5f, 0.0f, 0.5f, 0.25f});

    EXPECT_LT(adjusted.x, 0.5f);
    EXPECT_LT(adjusted.y, 0.5f);
    EXPECT_LT(adjusted.z, 0.5f);
}

TEST(BeaverApplicationUiTest, PreservesHighlightTextOnDarkTheme)
{
    ImGuiContextScope context;
    ImGui::StyleColorsDark();
    ImVec4 const requested{1.0f, 0.2f, 0.8f, 1.0f};

    auto const adjusted =
        Graphite::Common::UI::GetReadableTextColor(requested, ImVec4{0.5f, 0.0f, 0.5f, 0.25f});

    EXPECT_FLOAT_EQ(adjusted.x, requested.x);
    EXPECT_FLOAT_EQ(adjusted.y, requested.y);
    EXPECT_FLOAT_EQ(adjusted.z, requested.z);
    EXPECT_FLOAT_EQ(adjusted.w, requested.w);
}

TEST(BeaverApplicationUiTest, ReloadsSavedBuiltinFromCurrentDefinition)
{
    ImGuiContextScope context;
    auto const path = std::filesystem::path(testing::TempDir()) / "beaver_saved_builtin_theme.json";
    {
        std::ofstream file(path);
        ASSERT_TRUE(file.is_open());
        file << R"({"name":"Light","colors":{"Text":[1.0,1.0,1.0,1.0]}})";
    }

    Beaver::Application::Views::Modules::SettingsView::LoadSelectedTheme(path);

    auto const& style = ImGui::GetStyle();
    EXPECT_GT(style.Colors[ImGuiCol_WindowBg].x, 0.9f);
    EXPECT_LT(style.Colors[ImGuiCol_Text].x, 0.2f);
    std::filesystem::remove(path);
}

TEST(BeaverApplicationDefaultStateTest, CreatesDefaultTabAndFilter)
{
    auto const state = Beaver::Application::DefaultState::Make();
    auto const& front_tabs = state.filters.tabs.GetFront();
    auto const& back_tabs = state.filters.tabs.GetBack();

    ASSERT_EQ(front_tabs.size(), 1);
    ASSERT_EQ(back_tabs.size(), 1);
    ASSERT_EQ(front_tabs.front(), back_tabs.front());

    auto const& tab = *front_tabs.front();
    EXPECT_EQ(tab.name, "Tab1");
    EXPECT_TRUE(tab[Beaver::Application::Data::Filters::ETabFlag::IsActive]);

    auto const& filters = tab.filters.GetBack();
    ASSERT_EQ(filters.size(), 1);
    EXPECT_EQ(filters.front()->name, "Filter1");
    EXPECT_TRUE((*filters.front())[Beaver::Application::Data::Filters::EFilterFlag::IsActive]);

    auto const& conditions = filters.front()->conditions.GetBack();
    ASSERT_EQ(conditions.size(), 1);
    EXPECT_EQ(conditions.front()->over_column_display_name, "None");
}

TEST(BeaverApplicationDefaultStateTest, HasIndependentFrontAndBackDefaultBuffers)
{
    auto state = Beaver::Application::DefaultState::Make();

    auto& front_tabs = state.filters.tabs.GetFront();
    auto& back_tabs = state.filters.tabs.GetBack();
    EXPECT_NE(&front_tabs, &back_tabs);

    state.filters.tabs.Init(
        std::vector<Beaver::Application::Data::Filters::Tab::Ptr>{},
        std::vector<Beaver::Application::Data::Filters::Tab::Ptr>{});
    EXPECT_TRUE(state.filters.tabs.GetFront().empty());
    EXPECT_TRUE(state.filters.tabs.GetBack().empty());
}

TEST(BeaverApplicationDataTest, TabImGuiIDUsesNameAndUniqueID)
{
    Beaver::Application::Data::Filters::Tab tab{};
    tab.name = "Logs";
    tab.UpdateImGuiID();

    EXPECT_TRUE(tab.imgui_id.starts_with("Logs###"));
    EXPECT_NE(tab.imgui_id, "Logs###");
}

TEST(BeaverApplicationDataTest, FlagsCanBeSetClearedAndCombined)
{
    using Beaver::Application::Data::Filters::EFilterFlag;
    Beaver::Application::Data::Filters::Filter filter{};

    EXPECT_FALSE(filter[EFilterFlag::IsActive]);
    filter[EFilterFlag::IsActive] = true;
    filter[EFilterFlag::IsHighlightOnly] = true;
    EXPECT_TRUE(filter[EFilterFlag::IsActive]);
    EXPECT_TRUE(filter[EFilterFlag::IsHighlightOnly]);

    filter[EFilterFlag::IsActive] = false;
    EXPECT_FALSE(filter[EFilterFlag::IsActive]);
    EXPECT_TRUE(filter[EFilterFlag::IsHighlightOnly]);

    filter.ClearFlags();
    EXPECT_FALSE(filter[EFilterFlag::IsHighlightOnly]);
}

TEST(BeaverApplicationFilterSerializationTest, RoundTripsTabWithNewIDs)
{
    auto state = Beaver::Application::DefaultState::Make();
    auto original = state.filters.tabs.GetFront().front();
    original->name = "Exported Tab";
    auto filter = original->filters.GetFront().front();
    filter->name = "Errors";
    filter->priority = 42;
    filter->colors.foreground = {0.1f, 0.2f, 0.3f, 0.4f};
    filter->colors.background = {0.5f, 0.6f, 0.7f, 0.8f};
    auto condition = filter->conditions.GetFront().front();
    condition->data = "error.*";
    condition->over_column_display_name = "Payload";
    (*condition)[Beaver::Application::Data::Filters::EConditionFlag::IsRegex] = true;

    auto const json = Beaver::Application::Data::Filters::SerializeTab(*original);
    auto imported = Beaver::Application::Data::Filters::DeserializeTab(json);

    EXPECT_NE(imported->id, original->id);
    EXPECT_EQ(imported->name, original->name);
    ASSERT_EQ(imported->filters.GetFront().size(), 1);
    auto imported_filter = imported->filters.GetFront().front();
    EXPECT_NE(imported_filter->id, filter->id);
    EXPECT_EQ(imported_filter->name, filter->name);
    EXPECT_EQ(imported_filter->priority, filter->priority);
    EXPECT_FLOAT_EQ(imported_filter->colors.foreground.x, 0.1f);
    EXPECT_FLOAT_EQ(imported_filter->colors.background.w, 0.8f);
    ASSERT_EQ(imported_filter->conditions.GetFront().size(), 1);
    auto imported_condition = imported_filter->conditions.GetFront().front();
    EXPECT_NE(imported_condition->id, condition->id);
    EXPECT_EQ(imported_condition->data, condition->data);
    EXPECT_TRUE((*imported_condition)[Beaver::Application::Data::Filters::EConditionFlag::IsRegex]);
}

TEST(BeaverApplicationFilterSerializationTest, RejectsInvalidTab)
{
    EXPECT_THROW(
        Beaver::Application::Data::Filters::DeserializeTab(nlohmann::json{{"name", "Invalid"}}),
        nlohmann::json::exception);
}

TEST(BeaverApplicationStateTest, AppStateStartsWithExpectedDefaults)
{
    Beaver::Application::AppState state{};

    EXPECT_EQ(state.filters.tabs.GetFront().size(), 0);
    EXPECT_EQ(state.views_active.logs_view, true);
    EXPECT_EQ(state.views_active.all_logs_view, true);
    EXPECT_EQ(state.views_active.debug, true);
    EXPECT_EQ(state.views_active.filters, true);
    EXPECT_EQ(state.views_active.settings, true);
    EXPECT_EQ(state.views_active.about, true);
    EXPECT_EQ(state.views_active.storage, true);
    EXPECT_EQ(state.app_options.show_logs_table_idx, true);
    EXPECT_EQ(state.logs_progress.operation, Beaver::Application::ELogsOperation::None);
}

TEST(BeaverLogsActionsTest, DoesNotLocateWhenAllLogsViewIsClosed)
{
    Beaver::Application::AppState state{};
    state.views_active.all_logs_view = false;

    Beaver::Application::Views::Actions::LogsTableView::HandleLogsTableViewsViewAction(
        state,
        Beaver::Application::Views::Actions::LogsTableView::LogsTableViewActionPayload{
            .type = Beaver::Application::Views::Actions::LogsTableView::ELogsViewActionViewType::LocateAllLog,
            .source_index = 42});

    state.logs.located_log.SyncFrontBufferCopy();
    EXPECT_FALSE(state.logs.located_log.GetFront().index);
    EXPECT_EQ(state.logs.located_log.GetFront().request_id, 0);
}

TEST(BeaverApplicationDataTest, UpsertsImportedLogsByPath)
{
    std::vector<Beaver::Application::Data::Logs::ImportedLog> logs{};

    Beaver::Application::Data::Logs::UpsertImportedLog(
        logs,
        {.path = "/tmp/example.log",
         .plugin_path = "/tmp/old-plugin.dylib",
         .plugin_display_name = "OldPlugin"});
    Beaver::Application::Data::Logs::UpsertImportedLog(
        logs,
        {.path = "/tmp/example.log",
         .plugin_path = "/tmp/new-plugin.dylib",
         .plugin_display_name = "NewPlugin"});

    ASSERT_EQ(logs.size(), 1);
    EXPECT_EQ(logs.front().plugin_path, "/tmp/new-plugin.dylib");
    EXPECT_EQ(logs.front().plugin_display_name, "NewPlugin");
}

TEST(BeaverApplicationDataTest, RemovesOnlyMatchingImportedLog)
{
    std::vector<Beaver::Application::Data::Logs::ImportedLog> logs{
        {.path = "/tmp/first.log"}, {.path = "/tmp/second.log"}};

    EXPECT_TRUE(Beaver::Application::Data::Logs::RemoveImportedLog(logs, "/tmp/first.log"));
    ASSERT_EQ(logs.size(), 1);
    EXPECT_EQ(logs.front().path, "/tmp/second.log");
    EXPECT_FALSE(Beaver::Application::Data::Logs::RemoveImportedLog(logs, "/tmp/missing.log"));
}

TEST(BeaverApplicationDataTest, JoinsLogRowFieldsWithSpaces)
{
    std::vector<std::string> fields{"1000000", "Channel3", "debug", "payload"};

    EXPECT_EQ(
        Beaver::Application::Data::Logs::JoinLogRow(12, fields, true),
        "12 1000000 Channel3 debug payload");
    EXPECT_EQ(
        Beaver::Application::Data::Logs::JoinLogRow(12, fields, false),
        "1000000 Channel3 debug payload");
}

TEST(BeaverApplicationDataTest, WritesRawLogForTextExport)
{
    std::string_view const timestamp{"2026-01-01 12:00:00"};
    std::string_view const raw{"2026-01-01 12:00:00 ERROR failed"};
    std::vector values{
        Beaver::API::LogsPlugin::Private::ABI::Safe::StringView{
            .data = timestamp.data(), .size = timestamp.size()},
        Beaver::API::LogsPlugin::Private::ABI::Safe::StringView{
            .data = raw.data(), .size = raw.size()}};
    std::ostringstream output{};

    Beaver::Application::Data::Logs::WriteTextExportRow(output, values, 1);

    EXPECT_EQ(output.str(), "2026-01-01 12:00:00 ERROR failed\n");
}

TEST(BeaverApplicationDataTest, WritesParsedColumnsForTextExport)
{
    std::string_view const level{"ERROR"};
    std::string_view const payload{"failed"};
    std::vector values{
        Beaver::API::LogsPlugin::Private::ABI::Safe::StringView{
            .data = level.data(), .size = level.size()},
        Beaver::API::LogsPlugin::Private::ABI::Safe::StringView{
            .data = payload.data(), .size = payload.size()}};
    std::ostringstream output{};

    Beaver::Application::Data::Logs::WriteTextExportRow(output, values, std::nullopt);

    EXPECT_EQ(output.str(), "ERROR\tfailed\n");
}

TEST(BeaverApplicationDataTest, DetectsMissingAndChangedSourceFiles)
{
    auto const path = std::filesystem::temp_directory_path() /
                      ("beaver_source_status_" + std::to_string(std::random_device{}()));
    {
        std::ofstream file{path, std::ios::binary};
        file << "first";
    }

    Beaver::Application::Data::Logs::ImportedLog log{.path = path};
    Beaver::Application::Data::Logs::CaptureSourceFileMetadata(log);
    EXPECT_EQ(
        Beaver::Application::Data::Logs::GetSourceFileStatus(log),
        Beaver::Application::Data::Logs::ESourceFileStatus::Available);

    {
        std::ofstream file{path, std::ios::binary | std::ios::trunc};
        file << "changed content";
    }
    EXPECT_EQ(
        Beaver::Application::Data::Logs::GetSourceFileStatus(log),
        Beaver::Application::Data::Logs::ESourceFileStatus::Changed);

    std::filesystem::remove(path);
    EXPECT_EQ(
        Beaver::Application::Data::Logs::GetSourceFileStatus(log),
        Beaver::Application::Data::Logs::ESourceFileStatus::Missing);
}

TEST(BeaverSentinelPluginTest, ReportsSentinelIdentityAndEmptyData)
{
    Beaver::SentinelLogsPlugin::SentinelLogsPlugin plugin{};

    EXPECT_EQ(plugin.GetDisplayName(), "SentinelLogsPlugin");
    EXPECT_EQ(plugin.GetDirectoryName(), "SentinelLogsPlugin");
    EXPECT_EQ(plugin.GetTotalLogs(), 0);
    EXPECT_TRUE(plugin.GetTableHeader().empty());
    EXPECT_EQ(plugin.GetLogsOperationTarget(), 0);
    EXPECT_EQ(plugin.GetLogsOperationProgress(), 0);
    EXPECT_EQ(
        plugin.GetLogsOperationUnit(),
        Beaver::API::LogsPlugin::Private::ABI::Safe::ELogsOperationUnit::Logs);
}

TEST(BeaverSentinelPluginTest, NavigationAndImportDoNotProduceLogs)
{
    Beaver::SentinelLogsPlugin::SentinelLogsPlugin plugin{};
    plugin.ImportLogs("/tmp/beaver-sentinel-import.log");

    EXPECT_FALSE(plugin.GetNextLog(Graphite::Common::Utility::UniqueID::GetDefault(), 0).has_value());
    EXPECT_FALSE(plugin.GetPrevLog(Graphite::Common::Utility::UniqueID::GetDefault(), 0).has_value());
    EXPECT_FALSE(
        plugin.SearchNextLog(Graphite::Common::Utility::UniqueID::GetDefault(), "anything", 0).has_value());
    EXPECT_FALSE(
        plugin.SearchPrevLog(Graphite::Common::Utility::UniqueID::GetDefault(), "anything", 0).has_value());
}

TEST(BeaverAbiAdapterTest, ConvertsSafeStringViewToNativeStringView)
{
    char const text[] = "beaver";
    Beaver::API::LogsPlugin::Private::ABI::Safe::StringView safe{
        .data = text, .size = sizeof(text) - 1};

    EXPECT_EQ(Beaver::API::LogsPlugin::Private::ABI::Adapter::ToNative(safe), "beaver");
}

TEST(BeaverAbiAdapterTest, UniqueIDRoundTripsThroughSafeRepresentation)
{
    auto const native = Graphite::Common::Utility::UniqueID::Generate();
    auto const safe = Beaver::API::LogsPlugin::Private::ABI::Adapter::ToSafe(native);
    auto const round_trip = Beaver::API::LogsPlugin::Private::ABI::Adapter::ToNative(safe);

    EXPECT_EQ(native.ToString(), round_trip.ToString());
}

TEST(BeaverAbiAdapterTest, ConvertsColumnDetails)
{
    char const name[] = "Payload";
    Beaver::API::LogsPlugin::Private::ABI::Safe::ColumnDetails safe{
        .id = Beaver::API::LogsPlugin::Private::ABI::Adapter::ToSafe(
            Graphite::Common::Utility::UniqueID::Generate()),
        .display_name = {.data = name, .size = sizeof(name) - 1}};

    auto const native = Beaver::API::LogsPlugin::Private::ABI::Adapter::ToNative(safe);
    EXPECT_EQ(native.display_name, "Payload");
}

TEST(BeaverAbiAdapterTest, ConvertsConditionFlagsAndData)
{
    char const data[] = "error";
    Beaver::API::LogsPlugin::Private::ABI::Safe::Condition safe{
        .column_index = 3,
        .data = {.data = data, .size = sizeof(data) - 1},
        .flags = static_cast<std::uint8_t>(
                     Beaver::API::LogsPlugin::Private::ABI::Safe::EConditionFlag::IsRegex) |
                 static_cast<std::uint8_t>(
                     Beaver::API::LogsPlugin::Private::ABI::Safe::EConditionFlag::IsCaseSensitive)};

    auto const native = Beaver::API::LogsPlugin::Private::ABI::Adapter::ToNative(safe);
    EXPECT_EQ(native.column_index, 3);
    EXPECT_EQ(native.data, "error");
    EXPECT_TRUE(native[Beaver::API::LogsPlugin::Private::ABI::Safe::EConditionFlag::IsRegex]);
    EXPECT_TRUE(native[Beaver::API::LogsPlugin::Private::ABI::Safe::EConditionFlag::IsCaseSensitive]);
}

TEST(BeaverFilterActionRegressionTest, AddTabCreatesActiveTabFilterAndCondition)
{
    auto state = Beaver::Application::DefaultState::Make();

    Beaver::Application::Views::Actions::FiltersView::FilterActionPayload action{
        .type = Beaver::Application::Views::Actions::FiltersView::EFilterActionType::AddTab,
        .data = Beaver::Application::Views::Actions::FiltersView::Payloads::FiltersDataModify{}};
    Beaver::Application::Views::Actions::FiltersView::HandleFiltersViewAction(state, action);
    SyncApplicationFilters(state);

    auto const& tabs = state.filters.tabs.GetFront();
    ASSERT_EQ(tabs.size(), 2);
    auto const& tab = *tabs.back();
    EXPECT_EQ(tab.name, "New Tab");
    EXPECT_TRUE(tab[Beaver::Application::Data::Filters::ETabFlag::IsActive]);

    auto const filters = tab.filters.GetBack();
    ASSERT_EQ(filters.size(), 1);
    EXPECT_EQ(filters.front()->name, "New Filter");
    EXPECT_TRUE((*filters.front())[Beaver::Application::Data::Filters::EFilterFlag::IsActive]);

    auto const conditions = filters.front()->conditions.GetBack();
    ASSERT_EQ(conditions.size(), 1);
    EXPECT_TRUE((*conditions.front())[Beaver::Application::Data::Filters::EConditionFlag::IsEquals]);
}

TEST(BeaverFilterActionRegressionTest, RemoveLastTabCreatesReplacement)
{
    auto state = Beaver::Application::DefaultState::Make();
    auto tab = FirstTab(state);

    Beaver::Application::Views::Actions::FiltersView::FilterActionPayload action{
        .type = Beaver::Application::Views::Actions::FiltersView::EFilterActionType::RemoveTab,
        .data = Beaver::Application::Views::Actions::FiltersView::Payloads::FiltersDataModify{
            .tab_id = tab->id}};
    Beaver::Application::Views::Actions::FiltersView::HandleFiltersViewAction(state, action);
    SyncApplicationFilters(state);

    auto const& tabs = state.filters.tabs.GetFront();
    ASSERT_EQ(tabs.size(), 1);
    EXPECT_EQ(tabs.front()->name, "Tab1");
    EXPECT_EQ(tabs.front()->filters.GetBack().size(), 1);

    auto const filter = tabs.front()->filters.GetBack().front();
    EXPECT_EQ(filter->name, "Filter1");
    EXPECT_FLOAT_EQ(filter->colors.background.w, 0.2f);

    auto const condition = filter->conditions.GetBack().front();
    EXPECT_EQ(condition->over_column_display_name, "None");
    EXPECT_TRUE(condition->data.empty());
}

TEST(BeaverFilterActionRegressionTest, DuplicateTabCopiesChildrenWithNewIDs)
{
    auto state = Beaver::Application::DefaultState::Make();
    auto tab = FirstTab(state);

    Beaver::Application::Views::Actions::FiltersView::FilterActionPayload action{
        .type = Beaver::Application::Views::Actions::FiltersView::EFilterActionType::DuplicateTab,
        .data = Beaver::Application::Views::Actions::FiltersView::Payloads::FiltersDataModify{
            .tab_id = tab->id}};
    Beaver::Application::Views::Actions::FiltersView::HandleFiltersViewAction(state, action);
    SyncApplicationFilters(state);

    auto const& tabs = state.filters.tabs.GetFront();
    ASSERT_EQ(tabs.size(), 2);
    EXPECT_NE(tabs[0]->id.ToString(), tabs[1]->id.ToString());
    EXPECT_EQ(tabs[1]->name, "Tab1*");
    ASSERT_EQ(tabs[1]->filters.GetBack().size(), 1);
    ASSERT_EQ(tabs[1]->filters.GetBack().front()->conditions.GetBack().size(), 1);
}

TEST(BeaverFilterActionRegressionTest, AddFilterCreatesDefaultFilterAndCondition)
{
    auto state = Beaver::Application::DefaultState::Make();
    auto tab = FirstTab(state);

    Beaver::Application::Views::Actions::FiltersView::FilterActionPayload action{
        .type = Beaver::Application::Views::Actions::FiltersView::EFilterActionType::AddFilter,
        .data = Beaver::Application::Views::Actions::FiltersView::Payloads::FiltersDataModify{
            .tab_id = tab->id}};
    Beaver::Application::Views::Actions::FiltersView::HandleFiltersViewAction(state, action);
    SyncApplicationFilters(state);

    auto const& tabs = state.filters.tabs.GetFront();
    ASSERT_EQ(tabs.size(), 1);
    auto const filters = tabs.front()->filters.GetBack();
    ASSERT_EQ(filters.size(), 2);
    EXPECT_EQ(filters.back()->name, "New Filter");
    EXPECT_EQ(filters.back()->conditions.GetBack().size(), 1);
}

TEST(BeaverFilterActionRegressionTest, NoneActionDoesNotModifyState)
{
    auto state = Beaver::Application::DefaultState::Make();
    auto const before = state.filters.tabs.GetBack().size();

    Beaver::Application::Views::Actions::FiltersView::FilterActionPayload action{
        .type = Beaver::Application::Views::Actions::FiltersView::EFilterActionType::None};
    Beaver::Application::Views::Actions::FiltersView::HandleFiltersViewAction(state, action);

    EXPECT_EQ(state.filters.tabs.GetBack().size(), before);
}

TEST(BeaverFilterActionRegressionTest, AddTabMarksFiltersUnsavedAndUnapplied)
{
    auto state = Beaver::Application::DefaultState::Make();
    state.filters.metadata.UpdateBackBufferCopyLocking([](auto& metadata) {
        metadata[Beaver::Application::Data::Filters::EFiltersMetadataFlag::Applied] = true;
        metadata[Beaver::Application::Data::Filters::EFiltersMetadataFlag::SavedToDisk] = true;
    });

    Beaver::Application::Views::Actions::FiltersView::FilterActionPayload action{
        .type = Beaver::Application::Views::Actions::FiltersView::EFilterActionType::AddTab,
        .data = Beaver::Application::Views::Actions::FiltersView::Payloads::FiltersDataModify{}};
    Beaver::Application::Views::Actions::FiltersView::HandleFiltersViewAction(state, action);

    state.filters.metadata.SyncFrontBufferCopy();
    auto const& metadata = state.filters.metadata.GetFront();
    EXPECT_FALSE(metadata[Beaver::Application::Data::Filters::EFiltersMetadataFlag::Applied]);
    EXPECT_FALSE(metadata[Beaver::Application::Data::Filters::EFiltersMetadataFlag::SavedToDisk]);
}

TEST(BeaverLogsTableActionTest, MergeRangesOrdersOverlapsAndAdjacentRanges)
{
    std::vector<Beaver::API::LogsPlugin::Range> ranges{
        {.begin = 8, .end = 10}, {.begin = 1, .end = 3}, {.begin = 3, .end = 5}, {.begin = 4, .end = 7}};

    auto const merged =
        Beaver::Application::Views::Actions::LogsTableView::Utility::MergeRanges(ranges);

    ASSERT_EQ(merged.size(), 2);
    EXPECT_EQ(merged[0].begin, 1);
    EXPECT_EQ(merged[0].end, 7);
    EXPECT_EQ(merged[1].begin, 8);
    EXPECT_EQ(merged[1].end, 10);
}

TEST(BeaverLogsTableActionTest, MergeRangesHandlesEmptyInput)
{
    std::vector<Beaver::API::LogsPlugin::Range> ranges{};
    EXPECT_TRUE(
        Beaver::Application::Views::Actions::LogsTableView::Utility::MergeRanges(ranges).empty());
}

TEST(BeaverLogsTableActionTest, MergeRangesHandlesNestedRanges)
{
    std::vector<Beaver::API::LogsPlugin::Range> ranges{
        {.begin = 2, .end = 8}, {.begin = 3, .end = 4}, {.begin = 1, .end = 2}};

    auto const merged =
        Beaver::Application::Views::Actions::LogsTableView::Utility::MergeRanges(ranges);

    ASSERT_EQ(merged.size(), 1);
    EXPECT_EQ(merged[0].begin, 1);
    EXPECT_EQ(merged[0].end, 8);
}
