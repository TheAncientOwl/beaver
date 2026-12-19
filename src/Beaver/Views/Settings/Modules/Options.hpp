/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file Options.cpp
/// @author Alexandru Delegeanu
/// @version 0.1
/// @brief App options menu
///

#pragma once

#include "Beaver/Data/AppState.hpp"

namespace Beaver::Application::Views::Modules::SettingsView {

void RenderOptions(
    Beaver::Application::AppState::AppOptions& app_options,
    std::filesystem::path const& home_path,
    std::string_view const options_file_name);

} // namespace Beaver::Application::Views::Modules::SettingsView
