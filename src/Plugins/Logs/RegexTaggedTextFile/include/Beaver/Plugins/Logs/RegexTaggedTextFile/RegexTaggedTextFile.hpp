/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file RegexTaggedTextFile.hpp
/// @author Alexandru Delegeanu
/// @version 9.7
/// @brief Use regex to split log txt line to columns. Store data to flat files
///

#pragma once

#include <atomic>
#include <memory>
#include <unordered_map>
#include <vector>

#include "Beaver/API/LogsPlugin/IBeaverLogsPlugin.hpp"

#include "Graphite/Common/DataStructures/TDoubleBuffer.hpp"
#include "Graphite/Common/Plugin/GraphiteExport.hpp"
#include "Graphite/Common/UI/FileDialog.hpp"
#include "Graphite/Settings/PersistentSettings.hpp"
#include "SQLite/SQLiteStorage.hpp"

#include "Data.hpp"

namespace Beaver::Plugins::Logs::RegexTaggedTextFile {

class GRAPHITE_EXPORT RegexTaggedTextFile final : public Beaver::API::LogsPlugin::IBeaverLogsPlugin
{
public:
    RegexTaggedTextFile();
    ~RegexTaggedTextFile() override;

    std::string_view GetDisplayName() const override final;
    std::string_view GetDirectoryName() const override final;

    void OnEnable(Beaver::API::LogsPlugin::OnEnableData const& data) override;
    void OnDisable(Beaver::API::LogsPlugin::OnDisableData const& data) override;

    void RenderMenu() override final;

    void ImportLogs(std::filesystem::path const& path) override final;
    bool LoadLogs(std::filesystem::path const& path) override final;
    bool DeleteLogs(std::filesystem::path const& path) override final;
    std::uintmax_t GetLogsStorageSize(std::filesystem::path const& path) const override final;
    std::filesystem::path GetLogsStoragePath(std::filesystem::path const& path) const override final;
    std::string GetConfiguration() const override final;
    bool SetConfiguration(std::string_view configuration) override final;
    void ResetOperationCancellation() override final;
    void RequestOperationCancellation() override final;
    bool IsOperationCancellationRequested() const override final;
    bool ImportConfiguration(std::filesystem::path const& path);
    bool ExportConfiguration(std::filesystem::path const& path);

    std::optional<std::size_t> GetNextLog(
        Beaver::API::LogsPlugin::UniqueID const& filter_id,
        std::size_t const current_index) override final;
    std::optional<std::size_t> GetPrevLog(
        Beaver::API::LogsPlugin::UniqueID const& filter_id,
        std::size_t const current_index) override final;
    std::optional<std::size_t> SearchNextLog(
        Beaver::API::LogsPlugin::UniqueID const& column_id,
        std::string_view const text,
        std::size_t const current_index,
        bool const ignore_case,
        bool const regex,
        bool const invert) override final;
    std::optional<std::size_t> SearchPrevLog(
        Beaver::API::LogsPlugin::UniqueID const& column_id,
        std::string_view const text,
        std::size_t const current_index,
        bool const ignore_case,
        bool const regex,
        bool const invert) override final;

    void ApplyFilters(
        std::span<Beaver::API::LogsPlugin::Filter const> const filters,
        std::span<Beaver::API::LogsPlugin::Filter const> const highlight_only) override;
    void DisableFilters() override final;
    std::size_t GetFilterMatchCount(Beaver::API::LogsPlugin::UniqueID const& filter_id) const override final;

    std::span<Beaver::API::LogsPlugin::ColumnDetails const> GetTableHeader() const override;

    std::size_t GetTotalLogs(
        Beaver::API::LogsPlugin::ELogsScope const scope =
            Beaver::API::LogsPlugin::ELogsScope::Filtered) const override final;

    void GetLogs(
        std::span<Beaver::API::LogsPlugin::Range const> const ranges,
        Beaver::API::LogsPlugin::WriteLogRowDataFn write_data,
        Beaver::API::LogsPlugin::WriteLogRowMetadataFn write_metadata,
        void* user_data,
        Beaver::API::LogsPlugin::ELogsScope const scope =
            Beaver::API::LogsPlugin::ELogsScope::Filtered) override;

    std::size_t GetLogsOperationTarget() const override final;
    std::size_t GetLogsOperationProgress() const override final;
    Beaver::API::LogsPlugin::ELogsOperationUnit GetLogsOperationUnit() const override;

private:
    std::filesystem::path MakeDatabasePath(std::filesystem::path const& raw_logs_path) const;
    void SaveLogsStorageMetadata(std::filesystem::path const& database_path) const;
    Graphite::Settings::PersistentSettings GetConfig() const;
    std::optional<std::size_t> SearchLog(
        Beaver::API::LogsPlugin::UniqueID const& column_id,
        std::string_view const text,
        std::size_t const current_index,
        bool const forward,
        bool const ignore_case,
        bool const regex,
        bool const invert);

    void SaveRegexTags(std::vector<std::shared_ptr<Data::RegexTag>> const& tags) const;
    std::vector<std::shared_ptr<Data::RegexTag>> LoadRegexTags() const;
    void UpdateImportedLogsHeader(std::vector<std::shared_ptr<Data::RegexTag>> const& tags);

    void LoadSettings();
    void SaveSettings() const;

private:
    Graphite::Common::DataStructures::TCopyDoubleBuffer<std::vector<std::shared_ptr<Data::RegexTag>>>
        m_regex_tags{};

    std::filesystem::path m_home_path{};
    std::optional<std::filesystem::path> m_last_imported_logs_path{};
    std::vector<Beaver::API::LogsPlugin::ColumnDetails> m_imported_logs_header{};
    std::atomic<std::size_t> m_logs_operation_progress{0};
    std::atomic<bool> m_operation_cancelled{false};
    std::size_t m_logs_operation_target{0};
    Beaver::API::LogsPlugin::ELogsOperationUnit m_logs_operation_unit{
        Beaver::API::LogsPlugin::ELogsOperationUnit::Logs};

    std::vector<std::unique_ptr<SQLiteStorage>> m_sqlite_storages{};
    std::vector<Data::FilteredLog> m_filtered_logs{};
    std::unordered_map<std::size_t, Beaver::API::LogsPlugin::UniqueID> m_highlight_only_by_log_id{};
    std::unordered_map<Beaver::API::LogsPlugin::UniqueID, std::size_t> m_filter_match_counts{};
    std::size_t m_total_logs_imported{0};

    Data::Settings m_settings{};

    Graphite::Common::UI::FileDialog m_import_configuration_dialog{};
    Graphite::Common::UI::FileDialog m_export_configuration_dialog{};
    std::string m_configuration_io_message{};
    bool m_configuration_io_succeeded{false};
};

} // namespace Beaver::Plugins::Logs::RegexTaggedTextFile

extern "C" GRAPHITE_EXPORT Beaver::API::LogsPlugin::IBeaverLogsPlugin* CreateBeaverLogsPlugin();
typedef Beaver::API::LogsPlugin::IBeaverLogsPlugin* (*CreateBeaverLogsPluginFactory)();
