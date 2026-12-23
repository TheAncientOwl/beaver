/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file LogsPlugin.cpp
/// @author Alexandru Delegeanu
/// @version 0.12
/// @brief Logs plugin selector + menu.
///
/// --------------------------------------------------------------------------

#include "LogsPlugin.hpp"

#include "Beaver/SentinelPlugins/Logs/SentinelLogsPlugin.hpp"
#include "Graphite/Common/UI/ImGuiHelpers.hpp"
#include "Graphite/Logger.hpp"
#include "IconsCodicons.h"

DEFINE_LOG_SCOPE(Beaver::Application::Views::Modules::SettingsView::LogsPlugin);

USE_LOG_SCOPE(Beaver::Application::Views::Modules::SettingsView::LogsPlugin);

namespace Beaver::Application::Views::Modules::SettingsView {

void LogsPluginRenderer::Render()
{
    LOG_SCOPE("::Render()");

    ImGui::BeginDisabled(
        m_application->GetApplicationState().logs_progress.operation !=
        Beaver::Application::ELogsOperation::None);

    // Render the Import button first, then place the combo box on the same line

    RenderImportPlugins();

    ImGui::SameLine();

    RenderPluginSelection();

    ImGui::EndDisabled();

    RenderMenu();
}

void LogsPluginRenderer::OnAdd(Beaver::Application::BeaverApplication::Ptr app)
{
    LOG_SCOPE("::OnAdd()");

    m_application = std::move(app);
}

void LogsPluginRenderer::RenderPluginSelection()
{
    LOG_SCOPE("::RenderPluginSelection()");

    auto& app_state{m_application->GetApplicationState()};

    std::string const current_display_name =
        app_state.selected_logs_plugin_path.empty()
            ? "Select Logs Plugin :D"
            : app_state.selected_logs_plugin_path.filename().string();

    ScanAvailablePlugins();

    // The combo box automatically fills the remaining width on the line

    if (ImGui::BeginCombo("##plugin-selection", current_display_name.c_str()))
    {
        bool const no_plugin_selected = app_state.selected_logs_plugin_path.empty();
        if (ImGui::Selectable("No plugin", no_plugin_selected) && !no_plugin_selected)
        {
            m_application->As<BeaverApplication>()->UnloadLogsPlugin();
            m_selected_plugin_index = -1;
        }

        if (!m_available_plugins.empty())
            ImGui::Separator();

        for (int i = 0; i < static_cast<int>(m_available_plugins.size()); ++i)
        {
            auto const& plugin_path = m_available_plugins[static_cast<std::size_t>(i)];

            std::string const display_name = plugin_path.filename().string();

            bool const is_selected{m_selected_plugin_index == i};

            ImGui::PushID(i);

            if (ImGui::Selectable(display_name.c_str(), is_selected))
            {
                LOG_INFO("::RenderPluginSelection(): Selected plugin: {}", plugin_path);

                m_selected_plugin_index = i;

                if (plugin_path != app_state.selected_logs_plugin_path)
                {
                    LOG_INFO(
                        "::RenderPluginSelection(): Selected plugin changed from {} to {}",
                        app_state.selected_logs_plugin_path,
                        plugin_path);
                    m_application->As<BeaverApplication>()->LoadLogsPlugin(plugin_path);
                }
            }

            if (is_selected)
            {
                ImGui::SetItemDefaultFocus();
            }

            ImGui::PopID();
        }

        ImGui::EndCombo();
    }

    if (m_available_plugins.empty())
    {
        ImGui::Spacing();

        ImGui::TextDisabled("No plugins found in ~/.beaver/plugins/logs");
    }
}

void LogsPluginRenderer::RenderMenu()
{
    LOG_SCOPE("::RenderMenu()");

    auto& app_state{m_application->GetApplicationState()};

    ImGui::SetWindowFontScale(1.35f);

    ImGui::TextUnformatted(app_state.logs_plugin.GetDisplayName().data());

    ImGui::SetWindowFontScale(1.0f);

    ImGui::Separator();

    app_state.logs_plugin.RenderMenu();

    ImGui::Spacing();
}

void LogsPluginRenderer::ScanAvailablePlugins()
{
    LOG_SCOPE("::ScanAvailablePlugins()");

    auto& app_state{m_application->GetApplicationState()};

    m_available_plugins.clear();
    m_selected_plugin_index = -1;

    auto const plugins_dir =
        m_application->As<BeaverApplication>()->GetHomePath() / "plugins" / "logs";

    try
    {
        if (!std::filesystem::exists(plugins_dir))
        {
            LOG_INFO("Plugins directory does not exist: {}", plugins_dir.string());

            return;
        }

        for (const auto& entry : std::filesystem::directory_iterator(plugins_dir))
        {
            if (entry.is_regular_file())
            {
                const auto& path = entry.path();

                // Check if this is the currently selected plugin

                if (app_state.selected_logs_plugin_path == path)
                {
                    m_selected_plugin_index = static_cast<int>(m_available_plugins.size());
                }

                m_available_plugins.push_back(path);
            }
        }

        LOG_INFO("Found {} plugins in {}", m_available_plugins.size(), plugins_dir.string());
    }
    catch (const std::exception& e)
    {
        LOG_ERROR("Failed to scan plugins directory: {}", e.what());
    }
}

void LogsPluginRenderer::RenderImportPlugins()
{
    LOG_SCOPE("::RenderImportPlugins()");

    auto const home_path{m_application->As<BeaverApplication>()->GetHomePath()};

    if (Graphite::Common::UI::IconButton(ICON_CI_EXTENSIONS, "Import Plugins", []() {}))
    {
        LOG_INFO("::RenderImportPlugins(): Opening file dialog for importing plugins");

        auto const plugins_dir = home_path / "plugins" / "logs";

        m_file_dialog.Open(
            "Import Log Plugins",
            Graphite::Common::UI::EFileDialogMode::OpenMultiple,
            home_path,
            plugins_dir,
            {{"Plugin Libraries", {".dylib", ".so", ".dll"}}});
    }

    // Render the file dialog if it is open

    if (m_file_dialog.IsOpen())
    {
        // Render() returns true while the dialog remains open, and false when closed

        if (!m_file_dialog.Render())
        {
            auto const& selected_paths = m_file_dialog.GetSelectedPaths();

            if (!selected_paths.empty())
            {
                auto const plugins_dir = home_path / "plugins" / "logs";

                try
                {
                    std::filesystem::create_directories(plugins_dir);

                    for (auto const& src_path : selected_paths)
                    {
                        if (std::filesystem::exists(src_path) &&
                            std::filesystem::is_regular_file(src_path))
                        {
                            std::filesystem::path dest_path = plugins_dir / src_path.filename();

                            LOG_INFO(
                                "::RenderImportPlugins(): Copying plugin from {} to {}",
                                src_path,
                                dest_path);

                            std::filesystem::copy_file(
                                src_path, dest_path, std::filesystem::copy_options::overwrite_existing);
                        }
                    }
                }
                catch (const std::exception& e)
                {
                    LOG_ERROR("::RenderImportPlugins(): Failed to import plugins: {}", e.what());
                }
            }
        }
    }
}

} // namespace Beaver::Application::Views::Modules::SettingsView
