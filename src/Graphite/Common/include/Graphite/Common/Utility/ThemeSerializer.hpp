/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file ThemeSerializer.hpp
/// @author Alexandru Delegeanu
/// @version 0.3
/// @brief ImGui theme serializer helpers
///

#pragma once

#include <array>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <imgui.h>

namespace Graphite::Common::Utility::Theme {

struct ThemeDefinition
{
    std::string name;
    std::array<ImVec4, ImGuiCol_COUNT> colors;
    ImGuiStyle style;
};

void SaveThemeToJson(std::filesystem::path const& path, std::string_view name = {});

bool LoadThemeFromJson(std::filesystem::path const& path);
std::optional<std::string> LoadThemeNameFromJson(std::filesystem::path const& path);
void SaveThemeCollection(std::filesystem::path const& path, std::vector<ThemeDefinition> const& themes);
std::vector<ThemeDefinition> LoadThemeCollection(std::filesystem::path const& path);

} // namespace Graphite::Common::Utility::Theme
