/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file LogsPlugin.hpp
/// @author Alexandru Delegeanu
/// @version 0.3
/// @brief Logs plugin selector + menu.
///

#include <filesystem>
#include <vector>

#include "Beaver.hpp"
#include "Graphite/Common/UI/FileDialog.hpp"

namespace Beaver::Application::Views::Modules::SettingsView {

class LogsPluginRenderer
{
public:
    void Render();
    void OnAdd(Beaver::Application::BeaverApplication::Ptr app);

private:
    void RenderPluginSelection();
    void RenderMenu();
    void ScanAvailablePlugins();
    void RenderImportPlugins();

private:
    std::vector<std::filesystem::path> m_available_plugins;
    int m_selected_plugin_index{-1};
    Beaver::Application::BeaverApplication::Ptr m_application{nullptr};
    Graphite::Common::UI::FileDialog m_file_dialog{};
};

} // namespace Beaver::Application::Views::Modules::SettingsView
