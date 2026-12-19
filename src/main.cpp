/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file main.cpp
/// @author Alexandru Delegeanu
/// @version 0.11
/// @brief ImGui entry point.
///

#include <exception>
#include <print>
#include <stdlib.h>

#include "Beaver/Beaver.hpp"
#include "Graphite/Logger.hpp"

DEFINE_LOG_SCOPE(Beaver::Main);

int main()
{
    USE_LOG_SCOPE(Beaver::Main);
    Graphite::Logger::GetLogger().LoadConfig();

    LOG_SCOPE("");

    Graphite::Application::WindowConfiguration window_configuration{};
    window_configuration.width = 950;
    window_configuration.height = 750;
    window_configuration.title = "» Beaver 🦫";

    try
    {
        auto app =
            Graphite::Application::TGraphiteApplication<Beaver::Application::AppState, Beaver::Application::EBeaverAction>::
                CreateApplication<Beaver::Application::BeaverApplication>(
                    std::move(window_configuration), Beaver::Application::DefaultState::Make());

        app->Run();
    }
    catch (std::exception& e)
    {
        std::println("Runtime exception: {}", e.what());
    }

    Graphite::Logger::GetLogger().SaveConfig();

    return EXIT_SUCCESS;
}
