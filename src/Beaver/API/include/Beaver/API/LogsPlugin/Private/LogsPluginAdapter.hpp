/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file BeaverLogsPlugin.hpp
/// @author Alexandru Delegeanu
/// @version 1.7
/// @brief Host implementation of @see IBeaverLogsPlugin.hpp
///

#pragma once

#include <vector>

#include "Beaver/API/LogsPlugin/IBeaverLogsPlugin.hpp"
#include "Beaver/API/LogsPlugin/Private/LogsPluginAPI.hpp"

namespace Beaver::API::LogsPlugin::Private {

class LogsPluginAdapter final : public IBeaverLogsPlugin
{
public:
    LogsPluginAdapter() = default;
    explicit LogsPluginAdapter(LogsPluginAPI api);

    ~LogsPluginAdapter() override;

    LogsPluginAdapter(LogsPluginAdapter const&) = delete;
    LogsPluginAdapter& operator=(LogsPluginAdapter const&) = delete;

    LogsPluginAdapter(LogsPluginAdapter&& other) noexcept;
    LogsPluginAdapter& operator=(LogsPluginAdapter&& other) noexcept;

    std::string_view GetDisplayName() const override;
    std::string_view GetDirectoryName() const override;

    void OnEnable(OnEnableData const& data) override;
    void OnDisable(OnDisableData const& data) override;

    void RenderMenu() override;

    void ImportLogs(std::filesystem::path const& path) override;
    bool LoadLogs(std::filesystem::path const& path) override;
    bool DeleteLogs(std::filesystem::path const& path) override;
    std::uintmax_t GetLogsStorageSize(std::filesystem::path const& path) const override;
    std::filesystem::path GetLogsStoragePath(std::filesystem::path const& path) const override;
    std::string GetConfiguration() const override;
    bool SetConfiguration(std::string_view configuration) override;
    void ResetOperationCancellation() override;
    void RequestOperationCancellation() override;
    bool IsOperationCancellationRequested() const override;

    std::optional<std::size_t> GetNextLog(
        UniqueID const& filter_id,
        std::size_t const current_index = 0) override;

    std::optional<std::size_t> GetPrevLog(
        UniqueID const& filter_id,
        std::size_t const current_index = 0) override;

    std::optional<std::size_t> SearchNextLog(
        UniqueID const& column_id,
        std::string_view const text,
        std::size_t const current_index = 0,
        bool const ignore_case = true,
        bool const regex = true,
        bool const invert = false) override;

    std::optional<std::size_t> SearchPrevLog(
        UniqueID const& column_id,
        std::string_view const text,
        std::size_t const current_index = 0,
        bool const ignore_case = true,
        bool const regex = true,
        bool const invert = false) override;

    void ApplyFilters(
        std::span<Filter const> const filters,
        std::span<Filter const> const highlight_only) override;

    void DisableFilters() override;

    std::size_t GetFilterMatchCount(UniqueID const& filter_id) const override;

    std::span<ColumnDetails const> GetTableHeader() const override;

    std::size_t GetTotalLogs(ELogsScope const scope = ELogsScope::Filtered) const override;

    void GetLogs(
        std::span<ABI::Safe::Range const> const ranges,
        Beaver::API::LogsPlugin::WriteLogRowDataFn write_data,
        Beaver::API::LogsPlugin::WriteLogRowMetadataFn write_metadata,
        void* user_data,
        ELogsScope const scope = ELogsScope::Filtered) override;

    std::size_t GetLogsOperationTarget() const override;

    ABI::Safe::ELogsOperationUnit GetLogsOperationUnit() const override;

    std::size_t GetLogsOperationProgress() const override;

private:
    LogsPluginAPI m_api{};
    mutable std::vector<ColumnDetails> m_table_header{};
};

} // namespace Beaver::API::LogsPlugin::Private
