/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file Theme.cpp
/// @author Alexandru Delegeanu
/// @version 0.4
/// @brief Dev version of app theme.
///

#include <filesystem>

namespace Beaver::Application::Views::Modules::SettingsView {

void RenderTheme(std::filesystem::path const& theme_path);

void SetupImGuiDarkStyle();

} // namespace Beaver::Application::Views::Modules::SettingsView
