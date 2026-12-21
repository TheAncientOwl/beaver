/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file IBeaverLogsPlugin.hpp
/// @author Alexandru Delegeanu
/// @version 1.9
/// @brief Plugin interface of Beaver logs logic (parse/select/filter/...).
///

#pragma once

#include <filesystem>
#include <optional>
#include <span>

#include "Beaver/API/LogsPlugin/IBeaverLogsPlugin.hpp" // IWYU pragma: keep for register plugin macro
#include "Beaver/API/LogsPlugin/Private/ABI/Adapter.hpp" // IWYU pragma: keep for register plugin macro
#include "Beaver/API/LogsPlugin/Private/ABI/Safe.hpp"
#include "Beaver/API/LogsPlugin/Private/ABI/Unsafe.hpp"
#include "Beaver/API/LogsPlugin/Private/LogsPluginAPI.hpp" // IWYU pragma: keep for register plugin macro
#include "Graphite/Common/Plugin/GraphiteExport.hpp" // IWYU pragma: keep for register plugin macro

namespace Beaver::API::LogsPlugin {

using UniqueID = Graphite::Common::Utility::UniqueID;

using OnEnableData = Private::ABI::Unsafe::OnEnableData;
using OnDisableData = Private::ABI::Unsafe::OnDisableData;

using Range = Private::ABI::Safe::Range;
using Filter = Private::ABI::Unsafe::Filter;
using ColumnDetails = Private::ABI::Unsafe::ColumnDetails;
using EConditionFlag = Private::ABI::Safe::EConditionFlag;

using LogRowData = Private::ABI::Safe::LogRowData;
using LogRowItem = Private::ABI::Safe::StringView;
using LogRowMetadata = Private::ABI::Safe::LogRowMetadata;
using OwningLogRow = Private::ABI::Unsafe::LogRow;
using OwningLogRowMetadata = Private::ABI::Unsafe::LogRowMetadata;
using ELogsOperationUnit = Private::ABI::Safe::ELogsOperationUnit;
using ELogsScope = Private::ABI::Safe::ELogsScope;
using WriteLogRowDataFn = Private::ABI::Safe::WriteLogRowDataFn;
using WriteLogRowMetadataFn = Private::ABI::Safe::WriteLogRowMetadataFn;

namespace Adapter {

LogRowMetadata MakeMetadata(
    UniqueID const filter_id,
    UniqueID const highlight_filter_id,
    std::size_t const source_index = 0) noexcept;

} // namespace Adapter

///
/// @brief Logic responsible with logs I/O, filtering, search, etc...
///
class IBeaverLogsPlugin
{
public:
    virtual ~IBeaverLogsPlugin() = default;

    virtual std::string_view GetDisplayName() const = 0;
    virtual std::string_view GetDirectoryName() const = 0;

    virtual void OnEnable(OnEnableData const& data) = 0;
    virtual void OnDisable(OnDisableData const& data) = 0;

    virtual void RenderMenu() = 0;

    virtual void ImportLogs(std::filesystem::path const& path) = 0;
    virtual bool LoadLogs(std::filesystem::path const& path) = 0;
    virtual bool DeleteLogs(std::filesystem::path const& path) = 0;
    virtual std::uintmax_t GetLogsStorageSize(std::filesystem::path const& path) const = 0;
    virtual std::filesystem::path GetLogsStoragePath(std::filesystem::path const& path) const = 0;
    virtual std::string GetConfiguration() const = 0;
    virtual bool SetConfiguration(std::string_view configuration) = 0;
    virtual void ResetOperationCancellation() = 0;
    virtual void RequestOperationCancellation() = 0;
    virtual bool IsOperationCancellationRequested() const = 0;

    ///
    /// @brief Get the next log index relative to current item.
    ///
    /// @param filter_id the filter to search within.
    /// @param current_index current selected log index (0 if no item selected).
    ///
    virtual std::optional<std::size_t> GetNextLog(
        UniqueID const& filter_id,
        std::size_t const current_index = 0) = 0;

    ///
    /// @brief Get the previous log index relative to current item.
    ///
    /// @param filter_id the filter to search within.
    /// @param current_index current selected log index (0 if no item selected).
    ///
    virtual std::optional<std::size_t> GetPrevLog(
        UniqueID const& filter_id,
        std::size_t const current_index = 0) = 0;

    ///
    /// @brief Find the next row matching text or a regex in a parsed column.
    ///
    /// @param column_id identifier of the parsed column to search.
    /// @param text RE2-compatible regex to find.
    /// @param current_index current selected row index.
    ///
    virtual std::optional<std::size_t> SearchNextLog(
        UniqueID const& column_id,
        std::string_view const text,
        std::size_t const current_index = 0,
        bool const ignore_case = true,
        bool const regex = true,
        bool const invert = false) = 0;

    virtual std::optional<std::size_t> SearchPrevLog(
        UniqueID const& column_id,
        std::string_view const text,
        std::size_t const current_index = 0,
        bool const ignore_case = true,
        bool const regex = true,
        bool const invert = false) = 0;

    ///
    /// @brief Apply given filters.
    ///
    /// @param filters what logs are shown.
    /// @param highlight_only override of @param filters for the colors.
    ///
    virtual void ApplyFilters(
        std::span<Filter const> const filters,
        std::span<Filter const> const highlight_only) = 0;

    ///
    /// @brief This should mark the filters as disabled.
    ///
    virtual void DisableFilters() = 0;

    ///
    /// @brief Get the number of rows matched by a filter during the last ApplyFilters call.
    ///
    virtual std::size_t GetFilterMatchCount(UniqueID const& filter_id) const = 0;

    ///
    /// @brief Get the Table Header.
    ///
    virtual std::span<ColumnDetails const> GetTableHeader() const = 0;

    ///
    /// @brief Get the total logs in the requested scope.
    ///
    virtual std::size_t GetTotalLogs(ELogsScope const scope = ELogsScope::Filtered) const = 0;

    ///
    /// @brief Request logs.
    ///
    /// @param ranges list of reequested chunks {begin inclusive, end exclusive}.
    /// @param out_logs map<index, row> to be updated.
    ///
    ///
    virtual void GetLogs(
        std::span<Range const> const ranges,
        Beaver::API::LogsPlugin::WriteLogRowDataFn write_data,
        Beaver::API::LogsPlugin::WriteLogRowMetadataFn write_metadata,
        void* user_data,
        ELogsScope const scope = ELogsScope::Filtered) = 0;

    ///
    /// @brief Helper function to tell the total of logs in import file
    /// @note Should be thread safe
    ///
    virtual std::size_t GetLogsOperationTarget() const = 0;

    ///
    /// @brief Helper function to tell the unit in wwhich logs operation progress is measured
    /// @note Should be thread safe
    ///
    virtual ELogsOperationUnit GetLogsOperationUnit() const = 0;

    ///
    /// @brief Helper function to track how many logs were processed at call time
    /// @note Should be thread safe
    ///
    virtual std::size_t GetLogsOperationProgress() const = 0;
};

} // namespace Beaver::API::LogsPlugin

#define BEAVER_REGISTER_LOGS_PLUGIN(PluginClass)                                                           \
    namespace {                                                                                            \
    inline Beaver::API::LogsPlugin::Private::ABI::Safe::ColumnsDetailsSpan ConvertTableHeaderToSafeBuffer( \
        PluginClass const* plugin)                                                                         \
    {                                                                                                      \
        using namespace Beaver::API::LogsPlugin::Private;                                                  \
        thread_local std::vector<ABI::Safe::ColumnDetails> safe_columns{};                                 \
        auto const columns = plugin->GetTableHeader();                                                     \
        safe_columns.clear();                                                                              \
        safe_columns.reserve(columns.size());                                                              \
        for (auto const& column : columns)                                                                 \
        {                                                                                                  \
            safe_columns.emplace_back(ABI::Adapter::ToSafe(column));                                       \
        }                                                                                                  \
        return ABI::Safe::ColumnsDetailsSpan{                                                              \
            .data = safe_columns.data(), .size = safe_columns.size()};                                     \
    }                                                                                                      \
    inline void PopulateBeaverLogsPluginAPI(Beaver::API::LogsPlugin::Private::LogsPluginAPI* out_api)      \
    {                                                                                                      \
        using Plugin = PluginClass;                                                                        \
        using API = Beaver::API::LogsPlugin::Private::LogsPluginAPI;                                       \
        namespace ABI = Beaver::API::LogsPlugin::Private::ABI;                                             \
        namespace Safe = Beaver::API::LogsPlugin::Private::ABI::Safe;                                      \
        namespace Adapter = Beaver::API::LogsPlugin::Private::ABI::Adapter;                                \
                                                                                                           \
        auto* plugin = new Plugin{};                                                                       \
                                                                                                           \
        *out_api = API{                                                                                    \
            .instance = plugin,                                                                            \
                                                                                                           \
            .Destroy = +[](void* instance) { delete static_cast<Plugin*>(instance); },                     \
                                                                                                           \
            .GetDisplayName =                                                                              \
                +[](void const* instance) {                                                                \
                    auto const* plugin = static_cast<Plugin const*>(instance);                             \
                    return Adapter::ToSafe(plugin->GetDisplayName());                                      \
                },                                                                                         \
                                                                                                           \
            .GetDirectoryName =                                                                            \
                +[](void const* instance) {                                                                \
                    auto const* plugin = static_cast<Plugin const*>(instance);                             \
                    return Adapter::ToSafe(plugin->GetDirectoryName());                                    \
                },                                                                                         \
                                                                                                           \
            .OnEnable =                                                                                    \
                +[](void* instance, Safe::OnEnableData const data) {                                       \
                    auto* plugin = static_cast<Plugin*>(instance);                                         \
                    auto const native_data = Adapter::ToNative(data);                                      \
                    plugin->OnEnable(native_data);                                                         \
                },                                                                                         \
                                                                                                           \
            .OnDisable =                                                                                   \
                +[](void* instance, Safe::OnDisableData const data) {                                      \
                    auto* plugin = static_cast<Plugin*>(instance);                                         \
                    auto const native_data = Adapter::ToNative(data);                                      \
                    plugin->OnDisable(native_data);                                                        \
                },                                                                                         \
                                                                                                           \
            .RenderMenu = +[](void* instance) { static_cast<Plugin*>(instance)->RenderMenu(); },           \
                                                                                                           \
            .ImportLogs =                                                                                  \
                +[](void* instance, Safe::StringView const path) {                                         \
                    auto* plugin = static_cast<Plugin*>(instance);                                         \
                    plugin->ImportLogs(std::filesystem::path{Adapter::ToNative(path)});                    \
                },                                                                                         \
                                                                                                           \
            .GetNextLog =                                                                                  \
                +[](void* instance,                                                                        \
                    Safe::UniqueID const filter_id,                                                        \
                    std::size_t const current_index,                                                       \
                    std::size_t* const out_index) {                                                        \
                    auto* plugin = static_cast<Plugin*>(instance);                                         \
                    auto const result =                                                                    \
                        plugin->GetNextLog(Adapter::ToNative(filter_id), current_index);                   \
                    if (!result)                                                                           \
                        return false;                                                                      \
                    *out_index = *result;                                                                  \
                    return true;                                                                           \
                },                                                                                         \
                                                                                                           \
            .GetPrevLog =                                                                                  \
                +[](void* instance,                                                                        \
                    Safe::UniqueID const filter_id,                                                        \
                    std::size_t const current_index,                                                       \
                    std::size_t* const out_index) {                                                        \
                    auto* plugin = static_cast<Plugin*>(instance);                                         \
                    auto const result =                                                                    \
                        plugin->GetPrevLog(Adapter::ToNative(filter_id), current_index);                   \
                    if (!result)                                                                           \
                        return false;                                                                      \
                    *out_index = *result;                                                                  \
                    return true;                                                                           \
                },                                                                                         \
                                                                                                           \
            .SearchNextLog =                                                                               \
                +[](void* instance,                                                                        \
                    Safe::UniqueID const column_id,                                                        \
                    Safe::StringView const text,                                                           \
                    std::size_t const current_index,                                                       \
                    std::uint8_t const ignore_case,                                                        \
                    std::uint8_t const regex,                                                              \
                    std::uint8_t const invert,                                                             \
                    std::size_t* const out_index) {                                                        \
                    auto* plugin = static_cast<Plugin*>(instance);                                         \
                    auto const result = plugin->SearchNextLog(                                             \
                        Adapter::ToNative(column_id),                                                      \
                        Adapter::ToNative(text),                                                           \
                        current_index,                                                                     \
                        ignore_case != 0,                                                                  \
                        regex != 0,                                                                        \
                        invert != 0);                                                                      \
                    if (!result)                                                                           \
                        return false;                                                                      \
                    *out_index = *result;                                                                  \
                    return true;                                                                           \
                },                                                                                         \
                                                                                                           \
            .SearchPrevLog =                                                                               \
                +[](void* instance,                                                                        \
                    Safe::UniqueID const column_id,                                                        \
                    Safe::StringView const text,                                                           \
                    std::size_t const current_index,                                                       \
                    std::uint8_t const ignore_case,                                                        \
                    std::uint8_t const regex,                                                              \
                    std::uint8_t const invert,                                                             \
                    std::size_t* const out_index) {                                                        \
                    auto* plugin = static_cast<Plugin*>(instance);                                         \
                    auto const result = plugin->SearchPrevLog(                                             \
                        Adapter::ToNative(column_id),                                                      \
                        Adapter::ToNative(text),                                                           \
                        current_index,                                                                     \
                        ignore_case != 0,                                                                  \
                        regex != 0,                                                                        \
                        invert != 0);                                                                      \
                    if (!result)                                                                           \
                        return false;                                                                      \
                    *out_index = *result;                                                                  \
                    return true;                                                                           \
                },                                                                                         \
                                                                                                           \
            .ApplyFilters =                                                                                \
                +[](void* instance,                                                                        \
                    Safe::FiltersSpan const filters,                                                       \
                    Safe::FiltersSpan const highlight_only) {                                              \
                    auto* plugin = static_cast<Plugin*>(instance);                                         \
                    auto const native_filters_view = Adapter::ToNative(filters);                           \
                    auto const native_highlight_only_view = Adapter::ToNative(highlight_only);             \
                                                                                                           \
                    std::vector<ABI::Unsafe::Filter> native_filters;                                       \
                    native_filters.reserve(native_filters_view.size());                                    \
                    for (auto const& filter : native_filters_view)                                         \
                    {                                                                                      \
                        native_filters.emplace_back(Adapter::ToNative(filter));                            \
                    }                                                                                      \
                                                                                                           \
                    std::vector<ABI::Unsafe::Filter> native_highlight_only;                                \
                    native_highlight_only.reserve(native_highlight_only_view.size());                      \
                    for (auto const& filter : native_highlight_only_view)                                  \
                    {                                                                                      \
                        native_highlight_only.emplace_back(Adapter::ToNative(filter));                     \
                    }                                                                                      \
                                                                                                           \
                    plugin->ApplyFilters(native_filters, native_highlight_only);                           \
                },                                                                                         \
                                                                                                           \
            .DisableFilters =                                                                              \
                +[](void* instance) { static_cast<Plugin*>(instance)->DisableFilters(); },                 \
                                                                                                           \
            .GetFilterMatchCount =                                                                         \
                +[](void const* instance, Safe::UniqueID const filter_id) {                                \
                    return static_cast<Plugin const*>(instance)->GetFilterMatchCount(                      \
                        Adapter::ToNative(filter_id));                                                     \
                },                                                                                         \
                                                                                                           \
            .GetTableHeader =                                                                              \
                +[](void const* instance) {                                                                \
                    auto const* plugin = static_cast<Plugin const*>(instance);                             \
                    return ConvertTableHeaderToSafeBuffer(plugin);                                         \
                },                                                                                         \
                                                                                                           \
            .GetTotalLogs =                                                                                \
                +[](void const* instance, Safe::ELogsScope const scope) {                                  \
                    return static_cast<Plugin const*>(instance)->GetTotalLogs(scope);                      \
                },                                                                                         \
                                                                                                           \
            .GetLogs =                                                                                     \
                +[](void* instance,                                                                        \
                    Safe::RangesSpan const ranges,                                                         \
                    Safe::LogRowWriter writer,                                                             \
                    Safe::ELogsScope const scope) {                                                        \
                    auto* plugin = static_cast<Plugin*>(instance);                                         \
                    plugin->GetLogs(                                                                       \
                        Adapter::ToNative(ranges),                                                         \
                        writer.write_data,                                                                 \
                        writer.write_metadata,                                                             \
                        writer.user_data,                                                                  \
                        scope);                                                                            \
                },                                                                                         \
                                                                                                           \
            .GetLogsOperationTarget =                                                                      \
                +[](void const* instance) {                                                                \
                    return static_cast<Plugin const*>(instance)->GetLogsOperationTarget();                 \
                },                                                                                         \
                                                                                                           \
            .GetLogsOperationUnit =                                                                        \
                +[](void const* instance) {                                                                \
                    return static_cast<Plugin const*>(instance)->GetLogsOperationUnit();                   \
                },                                                                                         \
                                                                                                           \
            .GetLogsOperationProgress =                                                                    \
                +[](void const* instance) {                                                                \
                    return static_cast<Plugin const*>(instance)->GetLogsOperationProgress();               \
                },                                                                                         \
                                                                                                           \
            .LoadLogs =                                                                                    \
                +[](void* instance, Safe::StringView const path) {                                         \
                    auto* plugin = static_cast<Plugin*>(instance);                                         \
                    return plugin->LoadLogs(std::filesystem::path{Adapter::ToNative(path)});               \
                },                                                                                         \
                                                                                                           \
            .GetConfiguration =                                                                            \
                +[](void const* instance) {                                                                \
                    static thread_local std::string configuration{};                                       \
                    auto const* plugin = static_cast<Plugin const*>(instance);                             \
                    configuration = plugin->GetConfiguration();                                            \
                    return Adapter::ToSafe(std::string_view{configuration});                               \
                },                                                                                         \
                                                                                                           \
            .SetConfiguration =                                                                            \
                +[](void* instance, Safe::StringView const configuration) {                                \
                    auto* plugin = static_cast<Plugin*>(instance);                                         \
                    return plugin->SetConfiguration(Adapter::ToNative(configuration));                     \
                },                                                                                         \
                                                                                                           \
            .ResetOperationCancellation =                                                                  \
                +[](void* instance) { static_cast<Plugin*>(instance)->ResetOperationCancellation(); },     \
                                                                                                           \
            .RequestOperationCancellation =                                                                \
                +[](void* instance) {                                                                      \
                    static_cast<Plugin*>(instance)->RequestOperationCancellation();                        \
                },                                                                                         \
                                                                                                           \
            .IsOperationCancellationRequested =                                                            \
                +[](void const* instance) {                                                                \
                    return static_cast<std::uint8_t>(                                                      \
                        static_cast<Plugin const*>(instance)->IsOperationCancellationRequested());         \
                },                                                                                         \
                                                                                                           \
            .DeleteLogs =                                                                                  \
                +[](void* instance, Safe::StringView const path) {                                         \
                    auto* plugin = static_cast<Plugin*>(instance);                                         \
                    return plugin->DeleteLogs(std::filesystem::path{Adapter::ToNative(path)});             \
                },                                                                                         \
                                                                                                           \
            .GetLogsStorageSize =                                                                          \
                +[](void const* instance, Safe::StringView const path) {                                   \
                    auto const* plugin = static_cast<Plugin const*>(instance);                             \
                    return plugin->GetLogsStorageSize(std::filesystem::path{Adapter::ToNative(path)});     \
                },                                                                                         \
                                                                                                           \
            .GetLogsStoragePath =                                                                          \
                +[](void const* instance, Safe::StringView const path) {                                   \
                    static thread_local std::string storage_path{};                                        \
                    auto const* plugin = static_cast<Plugin const*>(instance);                             \
                    storage_path =                                                                         \
                        plugin->GetLogsStoragePath(std::filesystem::path{Adapter::ToNative(path)})         \
                            .string();                                                                     \
                    return Adapter::ToSafe(std::string_view{storage_path});                                \
                },                                                                                         \
        };                                                                                                 \
    }                                                                                                      \
    }                                                                                                      \
                                                                                                           \
    extern "C" GRAPHITE_EXPORT void CreateBeaverLogsPluginAPI(                                             \
        Beaver::API::LogsPlugin::Private::LogsPluginAPI* out_api)                                          \
    {                                                                                                      \
        PopulateBeaverLogsPluginAPI(out_api);                                                              \
    }
