/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file ThemeSerializer.hpp
/// @author Alexandru Delegeanu
/// @version 0.2
/// @brief ImGui theme serializer helpers
///

#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

namespace Graphite::Common::Utility::Theme {

void SaveThemeToJson(std::filesystem::path const& path, std::string_view name = {});

bool LoadThemeFromJson(std::filesystem::path const& path);
std::optional<std::string> LoadThemeNameFromJson(std::filesystem::path const& path);

} // namespace Graphite::Common::Utility::Theme
