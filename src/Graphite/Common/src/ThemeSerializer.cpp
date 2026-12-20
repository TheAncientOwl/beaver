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

#include <fstream>
#include <imgui.h>
#include <nlohmann/json.hpp>

#include "Graphite/Common/Utility/ThemeSerializer.hpp"

namespace Graphite::Common::Utility::Theme {

void SaveThemeToJson(std::filesystem::path const& path, std::string_view name)
{
    ImGuiStyle& style = ImGui::GetStyle();
    nlohmann::json j;

    std::ifstream existing_file(path);
    if (existing_file.is_open())
    {
        try
        {
            existing_file >> j;
        }
        catch (nlohmann::json::exception const&)
        {
            j = nlohmann::json{};
        }
    }

    if (!name.empty())
    {
        j["name"] = name;
    }

    for (int i = 0; i < ImGuiCol_COUNT; ++i)
    {
        const char* color_name = ImGui::GetStyleColorName(i);
        const ImVec4& c = style.Colors[i];
        j["colors"][color_name] = {c.x, c.y, c.z, c.w};
    }

    std::ofstream file(path);
    if (file.is_open())
    {
        file << j.dump(4);
    }
}

bool LoadThemeFromJson(std::filesystem::path const& path)
{
    std::ifstream file(path);
    if (!file.is_open())
        return false;

    try
    {
        nlohmann::json j;
        file >> j;
        if (!j.contains("colors"))
            return false;

        ImGuiStyle& style = ImGui::GetStyle();

        for (int i = 0; i < ImGuiCol_COUNT; ++i)
        {
            const char* name = ImGui::GetStyleColorName(i);
            if (j["colors"].contains(name))
            {
                auto& col = j["colors"][name];
                style.Colors[i] = ImVec4(
                    col[0].get<float>(), col[1].get<float>(), col[2].get<float>(), col[3].get<float>());
            }
        }
        return true;
    }
    catch (nlohmann::json::exception const&)
    {
        return false;
    }
}

std::optional<std::string> LoadThemeNameFromJson(std::filesystem::path const& path)
{
    std::ifstream file(path);
    if (!file.is_open())
        return std::nullopt;

    try
    {
        nlohmann::json j;
        file >> j;
        if (!j.contains("name") || !j["name"].is_string())
            return std::nullopt;
        return j["name"].get<std::string>();
    }
    catch (nlohmann::json::exception const&)
    {
        return std::nullopt;
    }
}

} // namespace Graphite::Common::Utility::Theme
