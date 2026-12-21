/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file Beaver.hpp
/// @author Alexandru Delegeanu
/// @version 0.11
/// @brief Beaver business logic entry point.
///

#pragma once

#include <mutex>
#include <string>
#include <vector>

#include "Beaver/Data/AppState.hpp"
#include "Graphite/Application/TGraphiteApplication.hpp"

namespace Beaver::Application {

class BeaverApplication : public Graphite::Application::TGraphiteApplication<AppState, EBeaverAction>
{
public:
    using Ptr = Graphite::Application::TGraphiteApplication<AppState, EBeaverAction>::Ptr;

    struct Notification
    {
        std::string message{};
        std::string title{};
    };

    ~BeaverApplication();

public:
    /**
     * @brief Used to reset every data log related.
     * @note Generally whenever logs plugin requests for import/filter are invoked.
     */
    void ResetImportedLogsData();

    std::filesystem::path GetHomePath() const;

    bool LoadLogsPlugin(std::filesystem::path const& plugin_path);
    bool RequestLogsImport(
        std::filesystem::path const& log_path,
        std::filesystem::path const& plugin_path = {},
        bool const load_parsed = false,
        std::string plugin_configuration = {});
    bool RequestLogsExport(std::filesystem::path const& path);

    std::vector<Data::Logs::ImportedLog> GetImportedLogs() const;
    bool RemoveImportedLog(Data::Logs::ImportedLog const& log);
    std::uintmax_t GetImportedLogsStorageSize(Data::Logs::ImportedLog const& log);

    void PushNotification(std::string message, std::string title = {});
    std::vector<Notification> TakeNotifications();

private:
    friend class Graphite::Application::TGraphiteApplication<AppState, EBeaverAction>;
    BeaverApplication(Graphite::Application::WindowConfiguration window_configuration, AppState initial_state);

    void SetupFonts();

public: // Persistence
    void LoadFiltersFromDisk();
    void SaveFiltersToDisk() const;

    void LoadAppOptionsFromDisk();

    void LoadFiltersSwatchesFromDisk();
    void SaveFiltersSwatchesToDisk() const;

    void SavePluginPathToDisk() const;
    void LoadPluginPathFromDisk();

    void LoadImportedLogsFromDisk();
    void SaveImportedLogsToDisk() const;

private:
    void UseSentinelLogsPlugin();
    void RecordImportedLog(Data::Logs::ImportedLog log);
    void RunLogsImport(std::filesystem::path log_path, Data::Logs::ImportedLog history_entry, bool load_parsed);
    void RunLogsExport(std::filesystem::path path);

    void OnInit() override;
    void OnShutdown() override;
    void OnProcessAction(Graphite::Common::Utility::TAppAction<EBeaverAction> const& action) override;

    mutable std::mutex m_imported_logs_mutex{};
    mutable std::mutex m_notifications_mutex{};
    std::vector<Notification> m_notifications{};
};

} // namespace Beaver::Application
