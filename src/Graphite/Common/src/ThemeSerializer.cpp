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

#include <fstream>
#include <imgui.h>
#include <nlohmann/json.hpp>

#include "Graphite/Common/Utility/ThemeSerializer.hpp"

namespace Graphite::Common::Utility::Theme {

namespace {

void SaveStyle(nlohmann::json& j, ImGuiStyle const& style)
{
    j["style"] = {
        {"WindowPadding", {style.WindowPadding.x, style.WindowPadding.y}},
        {"FramePadding", {style.FramePadding.x, style.FramePadding.y}},
        {"ItemSpacing", {style.ItemSpacing.x, style.ItemSpacing.y}},
        {"ItemInnerSpacing", {style.ItemInnerSpacing.x, style.ItemInnerSpacing.y}},
        {"WindowRounding", style.WindowRounding},
        {"FrameRounding", style.FrameRounding},
        {"ScrollbarSize", style.ScrollbarSize},
        {"FontSizeBase", style.FontSizeBase},
        {"FontScaleMain", style.FontScaleMain},
        {"FontScaleDpi", style.FontScaleDpi},
        {"Alpha", style.Alpha},
        {"DisabledAlpha", style.DisabledAlpha},
        {"AntiAliasedLines", style.AntiAliasedLines},
        {"AntiAliasedLinesUseTex", style.AntiAliasedLinesUseTex},
        {"AntiAliasedFill", style.AntiAliasedFill}};
}

void LoadVec2(nlohmann::json const& j, char const* key, ImVec2& value)
{
    if (j.contains(key))
    {
        value.x = j[key][0].get<float>();
        value.y = j[key][1].get<float>();
    }
}

void LoadStyle(nlohmann::json const& j, ImGuiStyle& style)
{
    if (!j.contains("style"))
        return;
    auto const& saved = j["style"];
    LoadVec2(saved, "WindowPadding", style.WindowPadding);
    LoadVec2(saved, "FramePadding", style.FramePadding);
    LoadVec2(saved, "ItemSpacing", style.ItemSpacing);
    LoadVec2(saved, "ItemInnerSpacing", style.ItemInnerSpacing);
    if (saved.contains("WindowRounding")) style.WindowRounding = saved["WindowRounding"].get<float>();
    if (saved.contains("FrameRounding")) style.FrameRounding = saved["FrameRounding"].get<float>();
    if (saved.contains("ScrollbarSize")) style.ScrollbarSize = saved["ScrollbarSize"].get<float>();
    if (saved.contains("FontSizeBase")) style.FontSizeBase = saved["FontSizeBase"].get<float>();
    if (saved.contains("FontScaleMain")) style.FontScaleMain = saved["FontScaleMain"].get<float>();
    if (saved.contains("FontScaleDpi")) style.FontScaleDpi = saved["FontScaleDpi"].get<float>();
    if (saved.contains("Alpha")) style.Alpha = saved["Alpha"].get<float>();
    if (saved.contains("DisabledAlpha")) style.DisabledAlpha = saved["DisabledAlpha"].get<float>();
    if (saved.contains("AntiAliasedLines")) style.AntiAliasedLines = saved["AntiAliasedLines"].get<bool>();
    if (saved.contains("AntiAliasedLinesUseTex")) style.AntiAliasedLinesUseTex = saved["AntiAliasedLinesUseTex"].get<bool>();
    if (saved.contains("AntiAliasedFill")) style.AntiAliasedFill = saved["AntiAliasedFill"].get<bool>();
}

} // namespace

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
    SaveStyle(j, style);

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
        LoadStyle(j, style);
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

void SaveThemeCollection(std::filesystem::path const& path, std::vector<ThemeDefinition> const& themes)
{
    nlohmann::json j = nlohmann::json::array();
    for (auto const& theme : themes)
    {
        nlohmann::json colors = nlohmann::json::object();
        for (int i = 0; i < ImGuiCol_COUNT; ++i)
        {
            auto const& color = theme.colors[static_cast<std::size_t>(i)];
            colors[ImGui::GetStyleColorName(i)] = {color.x, color.y, color.z, color.w};
        }
        nlohmann::json theme_json = {{"name", theme.name}, {"colors", std::move(colors)}};
        SaveStyle(theme_json, theme.style);
        j.push_back(std::move(theme_json));
    }

    std::ofstream file(path);
    if (file.is_open())
    {
        file << j.dump(4);
    }
}

std::vector<ThemeDefinition> LoadThemeCollection(std::filesystem::path const& path)
{
    std::vector<ThemeDefinition> themes;
    std::ifstream file(path);
    if (!file.is_open())
        return themes;

    try
    {
        nlohmann::json j;
        file >> j;
        if (!j.is_array())
            return themes;

        for (auto const& theme_json : j)
        {
            if (!theme_json.contains("name") || !theme_json["name"].is_string() ||
                !theme_json.contains("colors"))
                continue;

            ThemeDefinition theme{};
            theme.name = theme_json["name"].get<std::string>();
            theme.style = ImGui::GetStyle();
            LoadStyle(theme_json, theme.style);
            for (int i = 0; i < ImGuiCol_COUNT; ++i)
            {
                auto const name = ImGui::GetStyleColorName(i);
                if (!theme_json["colors"].contains(name))
                    continue;
                auto const& color = theme_json["colors"][name];
                theme.colors[static_cast<std::size_t>(i)] = ImVec4(
                    color[0].get<float>(),
                    color[1].get<float>(),
                    color[2].get<float>(),
                    color[3].get<float>());
            }
            themes.push_back(std::move(theme));
        }
    }
    catch (nlohmann::json::exception const&)
    {
    }
    return themes;
}

} // namespace Graphite::Common::Utility::Theme
