/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file SentinelLogsPlugin.hpp
/// @author Alexandru Delegeanu
/// @version 0.12
/// @brief Do nothing...
///

#include "Beaver/API/LogsPlugin/IBeaverLogsPlugin.hpp"
#include "Beaver/API/LogsPlugin/Private/LogsPluginAPI.hpp"

namespace Beaver::SentinelLogsPlugin {

class SentinelLogsPlugin final : public Beaver::API::LogsPlugin::IBeaverLogsPlugin
{
public:
    SentinelLogsPlugin();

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
        Graphite::Common::Utility::UniqueID const& filter_id,
        std::size_t const current_index = 0) override;
    std::optional<std::size_t> GetPrevLog(
        Graphite::Common::Utility::UniqueID const& filter_id,
        std::size_t const current_index = 0) override;
    std::optional<std::size_t> SearchNextLog(
        Graphite::Common::Utility::UniqueID const& column_id,
        std::string_view const text,
        std::size_t const current_index = 0,
        bool const ignore_case = true,
        bool const regex = true,
        bool const invert = false) override;
    std::optional<std::size_t> SearchPrevLog(
        Graphite::Common::Utility::UniqueID const& column_id,
        std::string_view const text,
        std::size_t const current_index = 0,
        bool const ignore_case = true,
        bool const regex = true,
        bool const invert = false) override;

    void ApplyFilters(
        std::span<Beaver::API::LogsPlugin::Filter const> const filters,
        std::span<Beaver::API::LogsPlugin::Filter const> const highlight_only) override;
    void DisableFilters() override;

    std::size_t GetFilterMatchCount(Graphite::Common::Utility::UniqueID const& filter_id) const override;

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
    std::vector<Beaver::API::LogsPlugin::Private::ABI::Unsafe::LogRow> m_filtered_logs;

    std::unordered_map<Graphite::Common::Utility::UniqueID, std::optional<std::size_t>>
        m_filter_to_search_log_index{};
};

Beaver::API::LogsPlugin::Private::LogsPluginAPI Create();

} // namespace Beaver::SentinelLogsPlugin
