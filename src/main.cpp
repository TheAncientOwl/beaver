/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file main.cpp
/// @author Alexandru Delegeanu
/// @version 0.14
/// @brief ImGui entry point.
///

#include <cerrno>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <optional>
#include <print>
#include <stdlib.h>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>

#include "Beaver/Beaver.hpp"
#include "Graphite/Logger.hpp"

#ifdef BEAVER_ENABLE_IMGUI_TEST_ENGINE
#include "Beaver/test/UITests.hpp"
#endif

DEFINE_LOG_SCOPE(Beaver::Main);

#ifdef BEAVER_ENABLE_IMGUI_TEST_ENGINE
namespace {

std::filesystem::path CreateTemporaryUiTestHome()
{
    auto const base_path = std::filesystem::temp_directory_path();
    auto const timestamp = std::chrono::steady_clock::now().time_since_epoch().count();
    for (std::uint64_t attempt = 0; attempt < 100; ++attempt)
    {
        auto const path = base_path /
                          ("beaver-ui-test-" + std::to_string(timestamp) + "-" +
                           std::to_string(attempt));
        std::error_code error;
        if (std::filesystem::create_directory(path, error))
            return path;
        if (error && error != std::errc::file_exists)
            throw std::filesystem::filesystem_error("create UI test home", path, error);
    }
    throw std::runtime_error("Unable to create a unique UI test home");
}

void SetHomeEnvironment(std::filesystem::path const& home)
{
    auto const value = home.string();
#ifdef _WIN32
    if (_putenv_s("HOME", value.c_str()) != 0 ||
        _putenv_s("USERPROFILE", value.c_str()) != 0)
    {
        throw std::runtime_error("Unable to set the UI test home environment");
    }
#else
    if (setenv("HOME", value.c_str(), 1) != 0)
        throw std::system_error(errno, std::generic_category(), "set UI test HOME");
#endif
}

void StageDummyLogsPlugin(std::filesystem::path const& home)
{
    std::filesystem::path const plugin_path{BEAVER_UI_TEST_DUMMY_PLUGIN_PATH};
    if (!std::filesystem::is_regular_file(plugin_path))
        throw std::runtime_error("The Dummy logs plugin required for UI tests was not built");

    auto const plugin_directory = home / ".beaver" / "plugins" / "logs";
    std::filesystem::create_directories(plugin_directory);
    std::filesystem::copy_file(plugin_path, plugin_directory / plugin_path.filename());
}

} // namespace
#endif

int main(int argc, char** argv)
{
    USE_LOG_SCOPE(Beaver::Main);
    LOG_SCOPE("");

    Graphite::Application::WindowConfiguration window_configuration{};
    window_configuration.width = 950;
    window_configuration.height = 750;
    window_configuration.title = "» Beaver 🦫";

#ifdef BEAVER_ENABLE_IMGUI_TEST_ENGINE
    std::optional<std::filesystem::path> ui_test_home_argument;
    for (int index = 1; index < argc; ++index)
    {
        std::string_view argument{argv[index]};
        if (argument == "--ui-test-engine")
        {
            window_configuration.imgui_test_engine.enabled = true;
            window_configuration.imgui_test_engine.show_windows = true;
            window_configuration.imgui_test_engine.register_tests =
                Beaver::Application::RegisterImGuiTests;
        }
        else if (argument == "--ui-tests" || argument.starts_with("--ui-tests="))
        {
            window_configuration.imgui_test_engine.enabled = true;
            window_configuration.imgui_test_engine.exit_when_finished = true;
            window_configuration.imgui_test_engine.register_tests =
                Beaver::Application::RegisterImGuiTests;

            if (argument.starts_with("--ui-tests="))
            {
                window_configuration.imgui_test_engine.filter =
                    argument.substr(std::string_view{"--ui-tests="}.size());
            }
            else if (index + 1 < argc && std::string_view{argv[index + 1]}.find("--") != 0)
            {
                window_configuration.imgui_test_engine.filter = argv[++index];
            }
        }
        else if (argument == "--ui-test-home")
        {
            if (index + 1 >= argc)
            {
                std::println(stderr, "--ui-test-home requires a path");
                return EXIT_FAILURE;
            }
            ui_test_home_argument = std::filesystem::path{argv[++index]};
        }
    }
    if (ui_test_home_argument && !window_configuration.imgui_test_engine.enabled)
    {
        std::println(stderr, "--ui-test-home requires --ui-test-engine or --ui-tests");
        return EXIT_FAILURE;
    }
#else
    for (int index = 1; index < argc; ++index)
    {
        std::string_view argument{argv[index]};
        if (argument == "--ui-test-engine" || argument == "--ui-tests" ||
            argument == "--ui-test-home" || argument.starts_with("--ui-tests="))
        {
            std::println(stderr, "UI tests require -DBEAVER_ENABLE_IMGUI_TEST_ENGINE=ON");
            return EXIT_FAILURE;
        }
    }
#endif

    int exit_code = EXIT_SUCCESS;
#ifdef BEAVER_ENABLE_IMGUI_TEST_ENGINE
    std::optional<std::filesystem::path> temporary_ui_test_home;
#endif
    try
    {
#ifdef BEAVER_ENABLE_IMGUI_TEST_ENGINE
        if (window_configuration.imgui_test_engine.enabled)
        {
            if (ui_test_home_argument)
            {
                std::filesystem::create_directories(*ui_test_home_argument);
                SetHomeEnvironment(*ui_test_home_argument);
            }
            else
            {
                temporary_ui_test_home = CreateTemporaryUiTestHome();
                SetHomeEnvironment(*temporary_ui_test_home);
                StageDummyLogsPlugin(*temporary_ui_test_home);
            }
        }
#endif
        Graphite::Logger::GetLogger().LoadConfig();

        auto app =
            Graphite::Application::TGraphiteApplication<Beaver::Application::AppState, Beaver::Application::EBeaverAction>::
                CreateApplication<Beaver::Application::BeaverApplication>(
                    std::move(window_configuration), Beaver::Application::DefaultState::Make());

        exit_code = app->Run();
    }
    catch (std::exception& e)
    {
        std::println("Runtime exception: {}", e.what());
        exit_code = EXIT_FAILURE;
    }

    Graphite::Logger::GetLogger().SaveConfig();

#ifdef BEAVER_ENABLE_IMGUI_TEST_ENGINE
    if (temporary_ui_test_home)
    {
        std::error_code error;
        std::filesystem::remove_all(*temporary_ui_test_home, error);
        if (error)
            std::println(stderr, "Unable to remove temporary UI test home: {}", error.message());
    }
#endif

    return exit_code;
}
