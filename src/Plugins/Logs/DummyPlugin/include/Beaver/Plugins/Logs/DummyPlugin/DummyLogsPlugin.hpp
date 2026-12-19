/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file DummyLogsPlugin.hpp
/// @author Alexandru Delegeanu
/// @version 0.11
/// @brief Dummy implementation of a LogsPlugin
///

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

    std::optional<std::size_t> GetNextLog(
        Beaver::API::LogsPlugin::UniqueID const& filter_id,
        std::size_t const current_index = 0) override;
    std::optional<std::size_t> GetPrevLog(
        Beaver::API::LogsPlugin::UniqueID const& filter_id,
        std::size_t const current_index = 0) override;

    void ApplyFilters(
        std::span<Beaver::API::LogsPlugin::Filter const> const filters,
        std::span<Beaver::API::LogsPlugin::Filter const> const highlight_only) override;
    void DisableFilters() override;

    std::span<Beaver::API::LogsPlugin::ColumnDetails const> GetTableHeader() const override;

    std::size_t GetTotalLogs() const override;

    void GetLogs(
        std::span<Beaver::API::LogsPlugin::Range const> const ranges,
        Beaver::API::LogsPlugin::WriteLogRowDataFn write_data,
        Beaver::API::LogsPlugin::WriteLogRowMetadataFn write_metadata,
        void* user_data) override;

    std::size_t GetLogsOperationTarget() const override;
    std::size_t GetLogsOperationProgress() const override;
    Beaver::API::LogsPlugin::ELogsOperationUnit GetLogsOperationUnit() const override;

private:
    std::vector<std::vector<std::string>> m_logs;
    std::vector<Beaver::API::LogsPlugin::OwningLogRow> m_filtered_logs;
};

} // namespace Beaver::LogsPlugin::DummyLogsPlugin
