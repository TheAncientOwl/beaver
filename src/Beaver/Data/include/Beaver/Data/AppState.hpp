/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file AppState.hpp
/// @author Alexandru Delegeanu
/// @version 0.26
/// @brief Application state.
///

#pragma once

#include <chrono>
#include <filesystem>
#include <memory>
#include <unordered_map>

#include "Beaver/API/LogsPlugin/Private/LogsPluginAdapter.hpp"
#include "Beaver/Data/Data.hpp"
#include "Graphite/Common/DataStructures/TDoubleBuffer.hpp"
#include "Graphite/Common/Plugin/DynamicLibrary.hpp"

namespace Beaver::Application {

enum class EBeaverAction : std::uint8_t
{
    None = 0,
    FilterAction = 1,
    LogsTableViewAction = 2
};

enum class ELogsOperation : std::uint8_t
{
    None = 0,
    Import = 1,
    Filter = 2,
    DisableFilter = 3,
    Search = 4,
    Export = 5
};

struct AppState
{
    std::unique_ptr<Graphite::Common::Plugin::DynamicLibrary> loaded_plugin_library{nullptr};
    Beaver::API::LogsPlugin::Private::LogsPluginAdapter logs_plugin{};
    std::filesystem::path selected_logs_plugin_path{};

    using IdToMetadataMap =
        std::unordered_map<Graphite::Common::Utility::UniqueID, Data::Logs::SharedFilterMetadata>;
    using IdToMetadataMapUpdates =
        std::vector<std::pair<Graphite::Common::Utility::UniqueID, Data::Logs::SharedFilterMetadata>>;
    struct
    {
        Graphite::Common::DataStructures::TCopyDoubleBuffer<std::vector<Data::Filters::Tab::Ptr>> tabs{};
        Graphite::Common::DataStructures::TCopyLockingDoubleBuffer<Data::Filters::FiltersGeneralMetadata> metadata;

        Graphite::Common::DataStructures::TSwapDoubleBuffer<IdToMetadataMapUpdates> id_to_metadata_updates{};
        IdToMetadataMap id_to_metadata{};

        std::vector<Beaver::API::LogsPlugin::Private::ABI::Unsafe::Highlight> colors_swatches{};
    } filters{};

    struct
    {
        bool logs_view{true};
        bool all_logs_view{true};
        bool debug{true};
        bool filters{true};
        bool settings{true};
        bool about{true};
        bool storage{true};
    } views_active{};

    struct
    {
        std::vector<Data::Logs::ImportedLog> imported{};
        Graphite::Common::DataStructures::TSwapDoubleBuffer<Data::Logs::VisibleLogs> visible{};
        Graphite::Common::DataStructures::TSwapDoubleBuffer<Data::Logs::VisibleLogs> all_visible{};
        std::vector<Beaver::API::LogsPlugin::ColumnDetails> table_header{};

        Graphite::Common::DataStructures::TCopyLockingDoubleBuffer<Data::Logs::SearchedLog> searched_log{};
        Graphite::Common::DataStructures::TCopyLockingDoubleBuffer<Data::Logs::LocatedLog> located_log{};
    } logs{};

    struct
    {
        ELogsOperation operation{ELogsOperation::None};
        std::optional<std::chrono::steady_clock::time_point> start_time{};
        std::optional<std::chrono::steady_clock::time_point> end_time{};
    } logs_progress{};

    struct AppOptions
    {
        bool show_logs_table_idx{true};
    };
    AppOptions app_options{};
};

namespace DefaultState {

AppState Make();

std::vector<Beaver::Application::Data::Filters::Tab::Ptr> MakeDefaultTabs();

} // namespace DefaultState

} // namespace Beaver::Application
