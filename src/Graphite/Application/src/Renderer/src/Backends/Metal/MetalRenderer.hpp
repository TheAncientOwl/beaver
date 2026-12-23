/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file MetalRenderer.hpp
/// @author Alexandru Delegeanu
/// @version 1.1
/// @brief Metal implementation of @see Graphite/Renderer.hpp.
/// Adaptation of @see external/imgui/examples/example_glfw_Metal/main.mm
///

#pragma once

#include <memory>

#include "Graphite/Renderer/Renderer.hpp"

#ifdef BEAVER_ENABLE_IMGUI_TEST_ENGINE
#include "ImGuiTestEngineIntegration.hpp"
#endif

namespace Graphite::Application::Renderer::Backends::Metal {

class MetalRenderer : public IRenderer
{
public:
    MetalRenderer();
    ~MetalRenderer() override;

    void Init(Graphite::Application::WindowConfiguration const& window_configuration) override;
    void Render(std::shared_ptr<IRenderable> user_interface) override;
    void Cleanup() override;
    int GetExitCode() const override;

private:
    struct State;
    std::unique_ptr<State> m_state{nullptr};
    bool m_cleaned_up{false};
#ifdef BEAVER_ENABLE_IMGUI_TEST_ENGINE
    ImGuiTestEngineIntegration m_imgui_test_engine{};
#endif
};

} // namespace Graphite::Application::Renderer::Backends::Metal
