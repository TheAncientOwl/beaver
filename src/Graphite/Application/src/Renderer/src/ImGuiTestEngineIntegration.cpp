/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file ImGuiTestEngineIntegration.cpp
/// @author Alexandru Delegeanu
/// @version 0.3
/// @brief Dear ImGui Test Engine renderer lifecycle integration.
///

#include "ImGuiTestEngineIntegration.hpp"

#include <cfloat>

#include "imgui.h"
#include "imgui_te_engine.h"
#include "imgui_te_ui.h"

namespace Graphite::Application::Renderer {

ImGuiTestEngineIntegration::~ImGuiTestEngineIntegration()
{
    Destroy();
}

void ImGuiTestEngineIntegration::Init(
    WindowConfiguration::ImGuiTestEngineConfiguration const& configuration)
{
    if (!configuration.enabled || m_engine != nullptr)
        return;

    m_exit_when_finished = configuration.exit_when_finished;
    m_show_windows = configuration.show_windows;

    m_engine = ImGuiTestEngine_CreateContext();
    ImGuiTestEngineIO& io = ImGuiTestEngine_GetIO(m_engine);
    io.ConfigSavedSettings = false;
    io.ConfigRunSpeed = ImGuiTestRunSpeed_Fast;
    io.ConfigLogToTTY = configuration.exit_when_finished;
    io.ConfigVerboseLevel = ImGuiTestVerboseLevel_Info;
    io.ConfigWatchdogKillApp = configuration.exit_when_finished ? 300.0f : FLT_MAX;

    ImGuiTestEngine_Start(m_engine, ImGui::GetCurrentContext());
    ImGuiTestEngine_InstallDefaultCrashHandler();

    if (configuration.register_tests != nullptr)
        configuration.register_tests(m_engine);

    if (configuration.exit_when_finished)
        ImGuiTestEngine_QueueTests(
            m_engine,
            ImGuiTestGroup_Tests,
            configuration.filter.c_str(),
            ImGuiTestRunFlags_RunFromCommandLine);
}

void ImGuiTestEngineIntegration::RenderWindows()
{
    if (m_engine != nullptr && m_show_windows &&
        !ImGuiTestEngine_GetIO(m_engine).IsRunningTests)
        ImGuiTestEngine_ShowTestEngineWindows(m_engine, nullptr);
}

void ImGuiTestEngineIntegration::PostSwap()
{
    if (m_engine != nullptr)
        ImGuiTestEngine_PostSwap(m_engine);
}

bool ImGuiTestEngineIntegration::ShouldExit()
{
    if (m_engine == nullptr || !m_exit_when_finished || m_completed)
        return m_completed;

    ImGuiTestEngineIO& io = ImGuiTestEngine_GetIO(m_engine);
    if (!ImGuiTestEngine_IsTestQueueEmpty(m_engine) || io.IsRunningTests)
        return false;

    ImGuiTestEngineResultSummary summary{};
    ImGuiTestEngine_GetResultSummary(m_engine, &summary);
    m_completed = true;
    m_exit_code = summary.CountTested > 0 && summary.CountTested == summary.CountSuccess ? 0 : 1;
    return true;
}

void ImGuiTestEngineIntegration::Stop()
{
    if (m_engine == nullptr)
        return;

    ImGuiTestEngine_Stop(m_engine);
}

void ImGuiTestEngineIntegration::Destroy()
{
    if (m_engine == nullptr)
        return;

    ImGuiTestEngine_DestroyContext(m_engine);
    m_engine = nullptr;
}

int ImGuiTestEngineIntegration::GetExitCode() const
{
    return m_exit_code;
}

} // namespace Graphite::Application::Renderer
