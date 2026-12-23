/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file ImGuiTestEngineIntegration.hpp
/// @author Alexandru Delegeanu
/// @version 0.1
/// @brief Dear ImGui Test Engine renderer lifecycle integration.
///

#pragma once

#include "Graphite/Application/WindowConfiguration.hpp"

struct ImGuiTestEngine;

namespace Graphite::Application::Renderer {

class ImGuiTestEngineIntegration
{
public:
    ~ImGuiTestEngineIntegration();

    void Init(WindowConfiguration::ImGuiTestEngineConfiguration const& configuration);
    void RenderWindows();
    void PostSwap();
    bool ShouldExit();
    void Stop();
    void Destroy();
    int GetExitCode() const;

private:
    ImGuiTestEngine* m_engine{nullptr};
    bool m_exit_when_finished{false};
    bool m_completed{false};
    bool m_show_windows{false};
    int m_exit_code{0};
};

} // namespace Graphite::Application::Renderer
