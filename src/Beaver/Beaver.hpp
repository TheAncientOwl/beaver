/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file Beaver.hpp
/// @author Alexandru Delegeanu
/// @version 0.8
/// @brief Beaver business logic entry point.
///

#pragma once

#include "Beaver/Data/AppState.hpp"
#include "Graphite/Application/TGraphiteApplication.hpp"

namespace Beaver::Application {

class BeaverApplication : public Graphite::Application::TGraphiteApplication<AppState, EBeaverAction>
{
public:
    using Ptr = Graphite::Application::TGraphiteApplication<AppState, EBeaverAction>::Ptr;

    ~BeaverApplication();

public:
    /**
     * @brief Used to reset every data log related.
     * @note Generally whenever logs plugin requests for import/filter are invoked.
     */
    void ResetImportedLogsData();

    std::filesystem::path GetHomePath() const;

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

private:
    void OnInit() override;
    void OnShutdown() override;
    void OnProcessAction(Graphite::Common::Utility::TAppAction<EBeaverAction> const& action) override;
};

} // namespace Beaver::Application
