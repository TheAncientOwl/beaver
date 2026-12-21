/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file DummyLogsPlugin.hpp
/// @author Alexandru Delegeanu
/// @version 0.17
/// @brief Dummy implementation of a LogsPlugin
///

#include <atomic>
#include <unordered_map>
#include <vector>

#include "Beaver/API/LogsPlugin/IBeaverLogsPlugin.hpp"

namespace Beaver::LogsPlugin::DummyLogsPlugin {

class DummyLogsPlugin final : public Beaver::API::LogsPlugin::IBeaverLogsPlugin
{
public:
    DummyLogsPlugin();

public:
    std::string_view GetDisplayName() const override;
    std::string_view GetDirectoryName() const override;

    void OnEnable(Beaver::API::LogsPlugin::OnEnableData const& data) override;
    void OnDisable(Beaver::API::LogsPlugin::OnDisableData const& data) override;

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
        Beaver::API::LogsPlugin::UniqueID const& filter_id,
        std::size_t const current_index = 0) override;
    std::optional<std::size_t> GetPrevLog(
        Beaver::API::LogsPlugin::UniqueID const& filter_id,
        std::size_t const current_index = 0) override;
    std::optional<std::size_t> SearchNextLog(
        Beaver::API::LogsPlugin::UniqueID const& column_id,
        std::string_view const text,
        std::size_t const current_index = 0,
        bool const ignore_case = true,
        bool const regex = true,
        bool const invert = false) override;
    std::optional<std::size_t> SearchPrevLog(
        Beaver::API::LogsPlugin::UniqueID const& column_id,
        std::string_view const text,
        std::size_t const current_index = 0,
        bool const ignore_case = true,
        bool const regex = true,
        bool const invert = false) override;

    void ApplyFilters(
        std::span<Beaver::API::LogsPlugin::Filter const> const filters,
        std::span<Beaver::API::LogsPlugin::Filter const> const highlight_only) override;
    void DisableFilters() override;

    std::size_t GetFilterMatchCount(Beaver::API::LogsPlugin::UniqueID const& filter_id) const override;

    std::span<Beaver::API::LogsPlugin::ColumnDetails const> GetTableHeader() const override;

    std::size_t GetTotalLogs(
        Beaver::API::LogsPlugin::ELogsScope const scope =
            Beaver::API::LogsPlugin::ELogsScope::Filtered) const override;

    void GetLogs(
        std::span<Beaver::API::LogsPlugin::Range const> const ranges,
        Beaver::API::LogsPlugin::WriteLogRowDataFn write_data,
        Beaver::API::LogsPlugin::WriteLogRowMetadataFn write_metadata,
        void* user_data,
        Beaver::API::LogsPlugin::ELogsScope const scope =
            Beaver::API::LogsPlugin::ELogsScope::Filtered) override;

    std::size_t GetLogsOperationTarget() const override;
    std::size_t GetLogsOperationProgress() const override;
    Beaver::API::LogsPlugin::ELogsOperationUnit GetLogsOperationUnit() const override;

private:
    std::vector<std::vector<std::string>> m_logs;
    std::vector<Beaver::API::LogsPlugin::OwningLogRow> m_filtered_logs;
    std::vector<Beaver::API::LogsPlugin::OwningLogRowMetadata> m_all_logs_metadata;
    std::unordered_map<Beaver::API::LogsPlugin::UniqueID, std::size_t> m_filter_match_counts{};
    std::atomic<bool> m_operation_cancelled{false};
};

} // namespace Beaver::LogsPlugin::DummyLogsPlugin
