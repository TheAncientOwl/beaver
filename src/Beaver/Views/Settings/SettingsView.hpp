/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file SettingsView.hpp
/// @author Alexandru Delegeanu
/// @version 0.3
/// @brief Settings UI view for application configuration.
///

#pragma once

#include "Beaver.hpp"
#include "Beaver/Data/AppState.hpp"
#include "Graphite/Application/Views/TSoftCloseableView.hpp"
#include "Modules/LogsPlugin.hpp"

namespace Beaver::Application::Views {

class SettingsView : public Graphite::Application::Views::TSoftCloseableView<AppState, EBeaverAction>
{
public:
    static std::string_view GetViewName() noexcept;
    std::string_view GetName() const noexcept override;
    std::string_view GetDisplayName() const noexcept override;

    SettingsView(
        Beaver::Application::BeaverApplication::Ptr application,
        Graphite::Application::Views::RenderPriority const render_priority);

    bool IsActive() const noexcept override;
    void SetIsActive(bool active) noexcept override;

    void OnAdd() override;
    void OnIterate() override;
    void OnRender() override;
    void OnRemove() override;

private:
    Modules::SettingsView::LogsPluginRenderer m_logs_plugin_renderer{};
};

} // namespace Beaver::Application::Views
