/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file WindowConfiguration.hpp
/// @author Alexandru Delegeanu
/// @version 1.1
/// @brief Configuration of graphite app window.
///

#pragma once

#include <cstdint>
#include <string>

namespace Graphite::Application {

struct WindowConfiguration
{
    struct ImGuiTestEngineConfiguration
    {
        bool enabled{false};
        bool show_windows{false};
        bool exit_when_finished{false};
        std::string filter{"*"};
        void (*register_tests)(void* engine){nullptr};
    };

    std::uint32_t width{0};
    std::uint32_t height{0};
    std::string title{};
    ImGuiTestEngineConfiguration imgui_test_engine{};
};

} // namespace Graphite::Application
