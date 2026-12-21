/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file Theme.cpp
/// @author Alexandru Delegeanu
/// @version 1.0
/// @brief Implementation of @see Theme.hpp.
///

#include "Graphite/Common/Utility/ThemeSerializer.hpp"
#include "Graphite/Logger.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <limits>
#include <string>
#include <vector>

DEFINE_LOG_SCOPE(Beaver::Application::Views::Modules::SettingsView::Themes);
USE_LOG_SCOPE(Beaver::Application::Views::Modules::SettingsView::Themes);

namespace Beaver::Application::Views::Modules::SettingsView {

#include <imgui.h>

// Shared compact metrics helper for consistent, space-efficient sizing across themes
static void ApplyCompactModernSizing(ImGuiStyle& style, float rounding = 4.0f, bool hasFrameBorder = false)
{
    // Padding & Spacing
    style.WindowPadding = ImVec2(8.0f, 8.0f);
    style.FramePadding = ImVec2(5.0f, 3.0f);
    style.ItemSpacing = ImVec2(6.0f, 4.0f);
    style.ItemInnerSpacing = ImVec2(4.0f, 4.0f);
    style.TouchExtraPadding = ImVec2(0.0f, 0.0f);
    style.IndentSpacing = 16.0f;
    style.ScrollbarSize = 12.0f;
    style.GrabMinSize = 10.0f;

    // Borders & Rounding
    style.WindowRounding = rounding;
    style.ChildRounding = rounding;
    style.FrameRounding = rounding * 0.75f;
    style.PopupRounding = rounding * 0.75f;
    style.ScrollbarRounding = 9.0f;
    style.GrabRounding = rounding * 0.75f;
    style.TabRounding = rounding * 0.75f;

    style.WindowBorderSize = 1.0f;
    style.FrameBorderSize = hasFrameBorder ? 1.0f : 0.0f;
    style.PopupBorderSize = 1.0f;
}

static float RelativeLuminance(ImVec4 const& color)
{
    auto const linearize = [](float component) {
        return component <= 0.04045f ? component / 12.92f
                                     : std::pow((component + 0.055f) / 1.055f, 2.4f);
    };
    return 0.2126f * linearize(color.x) + 0.7152f * linearize(color.y) + 0.0722f * linearize(color.z);
}

static float ContrastRatio(ImVec4 const& first, ImVec4 const& second)
{
    auto const first_luminance = RelativeLuminance(first);
    auto const second_luminance = RelativeLuminance(second);
    return (std::max(first_luminance, second_luminance) + 0.05f) /
           (std::min(first_luminance, second_luminance) + 0.05f);
}

static ImVec4 BlendOver(ImVec4 const& foreground, ImVec4 const& background)
{
    return {
        foreground.x * foreground.w + background.x * (1.0f - foreground.w),
        foreground.y * foreground.w + background.y * (1.0f - foreground.w),
        foreground.z * foreground.w + background.z * (1.0f - foreground.w),
        1.0f};
}

static void EnsureReadableTextBackground(ImGuiStyle& style, ImGuiCol color_index)
{
    auto const text = style.Colors[ImGuiCol_Text];
    auto const surface = style.Colors[ImGuiCol_WindowBg];
    auto background = style.Colors[color_index];
    static constexpr float target_contrast = 4.5f;

    if (ContrastRatio(text, BlendOver(background, surface)) >= target_contrast)
        return;

    bool const darken = RelativeLuminance(text) > RelativeLuminance(surface);
    for (int step = 1; step <= 20; ++step)
    {
        auto const amount = static_cast<float>(step) / 20.0f;
        auto adjusted = background;
        adjusted.x += (darken ? -background.x : 1.0f - background.x) * amount;
        adjusted.y += (darken ? -background.y : 1.0f - background.y) * amount;
        adjusted.z += (darken ? -background.z : 1.0f - background.z) * amount;

        if (ContrastRatio(text, BlendOver(adjusted, surface)) >= target_contrast)
        {
            style.Colors[color_index] = adjusted;
            return;
        }
    }

    style.Colors[color_index] =
        ImVec4(darken ? 0.0f : 1.0f, darken ? 0.0f : 1.0f, darken ? 0.0f : 1.0f, background.w);
}

static void ImproveThemeVisibility()
{
    auto& style = ImGui::GetStyle();
    auto constexpr text_backgrounds = std::array{
        ImGuiCol_FrameBg,
        ImGuiCol_FrameBgHovered,
        ImGuiCol_FrameBgActive,
        ImGuiCol_Button,
        ImGuiCol_ButtonHovered,
        ImGuiCol_ButtonActive,
        ImGuiCol_Header,
        ImGuiCol_HeaderHovered,
        ImGuiCol_HeaderActive,
        ImGuiCol_Tab,
        ImGuiCol_TabHovered,
        ImGuiCol_TabActive,
        ImGuiCol_TabUnfocusedActive,
        ImGuiCol_TextSelectedBg};

    for (auto const color : text_backgrounds)
        EnsureReadableTextBackground(style, color);

    auto& disabled = style.Colors[ImGuiCol_TextDisabled];
    disabled.w = 1.0f;
}

// -----------------------------------------------------------------------------
// 1. Dark (Modern Neutral Zinc/Slate)
// -----------------------------------------------------------------------------
void SetupImGuiDarkStyle()
{
    LOG_SCOPE("::SetupImGuiDarkStyle()");
    LOG_INFO("::SetupImGuiDarkStyle(): setting theme");
    ImGuiStyle& style = ImGui::GetStyle();

    ApplyCompactModernSizing(style, 4.0f, true);

    ImGui::StyleColorsDark();
    ImproveThemeVisibility();
}

// -----------------------------------------------------------------------------
// 2. Light (Neutral Light)
// -----------------------------------------------------------------------------
void SetupImGuiLightStyle()
{
    LOG_SCOPE("::SetupImGuiLightStyle()");
    LOG_INFO("::SetupImGuiLightStyle(): setting theme");
    ImGuiStyle& style = ImGui::GetStyle();

    ApplyCompactModernSizing(style, 4.0f, true);

    ImGui::StyleColorsLight();
    ImVec4* colors = style.Colors;
    colors[ImGuiCol_Text] = ImVec4(0.08f, 0.10f, 0.13f, 1.00f);
    colors[ImGuiCol_TextDisabled] = ImVec4(0.38f, 0.42f, 0.46f, 1.00f);
    colors[ImGuiCol_WindowBg] = ImVec4(0.96f, 0.97f, 0.98f, 1.00f);
    colors[ImGuiCol_ChildBg] = ImVec4(0.98f, 0.985f, 0.99f, 1.00f);
    colors[ImGuiCol_PopupBg] = ImVec4(0.99f, 0.99f, 0.995f, 0.98f);
    colors[ImGuiCol_Border] = ImVec4(0.48f, 0.52f, 0.57f, 0.70f);
    colors[ImGuiCol_FrameBg] = ImVec4(0.88f, 0.90f, 0.92f, 1.00f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.79f, 0.83f, 0.88f, 1.00f);
    colors[ImGuiCol_FrameBgActive] = ImVec4(0.72f, 0.78f, 0.85f, 1.00f);
    colors[ImGuiCol_TitleBg] = ImVec4(0.90f, 0.92f, 0.94f, 1.00f);
    colors[ImGuiCol_TitleBgActive] = ImVec4(0.84f, 0.87f, 0.91f, 1.00f);
    colors[ImGuiCol_MenuBarBg] = ImVec4(0.93f, 0.94f, 0.96f, 1.00f);
    colors[ImGuiCol_CheckMark] = ImVec4(0.12f, 0.38f, 0.72f, 1.00f);
    colors[ImGuiCol_SliderGrab] = ImVec4(0.18f, 0.48f, 0.82f, 1.00f);
    colors[ImGuiCol_Button] = ImVec4(0.84f, 0.87f, 0.91f, 1.00f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.70f, 0.79f, 0.92f, 1.00f);
    colors[ImGuiCol_ButtonActive] = ImVec4(0.57f, 0.69f, 0.86f, 1.00f);
    colors[ImGuiCol_Header] = ImVec4(0.84f, 0.88f, 0.93f, 1.00f);
    colors[ImGuiCol_HeaderHovered] = ImVec4(0.70f, 0.79f, 0.92f, 1.00f);
    colors[ImGuiCol_HeaderActive] = ImVec4(0.60f, 0.72f, 0.88f, 1.00f);
    colors[ImGuiCol_Tab] = ImVec4(0.89f, 0.91f, 0.94f, 1.00f);
    colors[ImGuiCol_TabHovered] = ImVec4(0.70f, 0.79f, 0.92f, 1.00f);
    colors[ImGuiCol_TabActive] = ImVec4(0.82f, 0.87f, 0.94f, 1.00f);
    colors[ImGuiCol_TableHeaderBg] = ImVec4(0.85f, 0.88f, 0.92f, 1.00f);
    colors[ImGuiCol_TableBorderStrong] = ImVec4(0.51f, 0.56f, 0.63f, 1.00f);
    colors[ImGuiCol_TableBorderLight] = ImVec4(0.70f, 0.73f, 0.78f, 1.00f);
    colors[ImGuiCol_TextSelectedBg] = ImVec4(0.21f, 0.49f, 0.80f, 0.34f);
    colors[ImGuiCol_NavHighlight] = ImVec4(0.12f, 0.38f, 0.72f, 1.00f);
    ImproveThemeVisibility();
}

void SetupImGuiWarmPaperStyle()
{
    LOG_SCOPE("::SetupImGuiWarmPaperStyle()");
    LOG_INFO("::SetupImGuiWarmPaperStyle(): setting theme");
    ImGuiStyle& style = ImGui::GetStyle();
    ImVec4* colors = style.Colors;
    ImGui::StyleColorsLight();
    ApplyCompactModernSizing(style, 5.0f, true);

    colors[ImGuiCol_Text] = ImVec4(0.16f, 0.12f, 0.08f, 1.00f);
    colors[ImGuiCol_TextDisabled] = ImVec4(0.42f, 0.36f, 0.30f, 1.00f);
    colors[ImGuiCol_WindowBg] = ImVec4(0.965f, 0.945f, 0.895f, 1.00f);
    colors[ImGuiCol_ChildBg] = ImVec4(0.99f, 0.975f, 0.94f, 1.00f);
    colors[ImGuiCol_PopupBg] = ImVec4(0.98f, 0.965f, 0.93f, 0.98f);
    colors[ImGuiCol_Border] = ImVec4(0.55f, 0.47f, 0.36f, 0.75f);
    colors[ImGuiCol_FrameBg] = ImVec4(0.88f, 0.84f, 0.76f, 1.00f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.79f, 0.73f, 0.63f, 1.00f);
    colors[ImGuiCol_FrameBgActive] = ImVec4(0.72f, 0.64f, 0.52f, 1.00f);
    colors[ImGuiCol_TitleBg] = ImVec4(0.88f, 0.83f, 0.74f, 1.00f);
    colors[ImGuiCol_TitleBgActive] = ImVec4(0.82f, 0.74f, 0.63f, 1.00f);
    colors[ImGuiCol_MenuBarBg] = ImVec4(0.91f, 0.87f, 0.80f, 1.00f);
    colors[ImGuiCol_CheckMark] = ImVec4(0.48f, 0.27f, 0.08f, 1.00f);
    colors[ImGuiCol_SliderGrab] = ImVec4(0.66f, 0.39f, 0.12f, 1.00f);
    colors[ImGuiCol_SliderGrabActive] = ImVec4(0.50f, 0.28f, 0.07f, 1.00f);
    colors[ImGuiCol_Button] = ImVec4(0.86f, 0.80f, 0.69f, 1.00f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.77f, 0.63f, 0.44f, 1.00f);
    colors[ImGuiCol_ButtonActive] = ImVec4(0.67f, 0.51f, 0.29f, 1.00f);
    colors[ImGuiCol_Header] = ImVec4(0.88f, 0.83f, 0.73f, 1.00f);
    colors[ImGuiCol_HeaderHovered] = ImVec4(0.78f, 0.66f, 0.48f, 1.00f);
    colors[ImGuiCol_HeaderActive] = ImVec4(0.70f, 0.56f, 0.36f, 1.00f);
    colors[ImGuiCol_Tab] = ImVec4(0.91f, 0.87f, 0.79f, 1.00f);
    colors[ImGuiCol_TabHovered] = ImVec4(0.77f, 0.63f, 0.44f, 1.00f);
    colors[ImGuiCol_TabActive] = ImVec4(0.86f, 0.78f, 0.64f, 1.00f);
    colors[ImGuiCol_TableHeaderBg] = ImVec4(0.84f, 0.78f, 0.67f, 1.00f);
    colors[ImGuiCol_TableBorderStrong] = ImVec4(0.50f, 0.42f, 0.31f, 1.00f);
    colors[ImGuiCol_TableBorderLight] = ImVec4(0.70f, 0.63f, 0.52f, 1.00f);
    colors[ImGuiCol_TextSelectedBg] = ImVec4(0.62f, 0.39f, 0.16f, 0.35f);
    colors[ImGuiCol_NavHighlight] = ImVec4(0.48f, 0.27f, 0.08f, 1.00f);
    ImproveThemeVisibility();
}

void SetupImGuiCatppuccinLatteStyle()
{
    LOG_SCOPE("::SetupImGuiCatppuccinLatteStyle()");
    LOG_INFO("::SetupImGuiCatppuccinLatteStyle(): setting theme");
    ImGuiStyle& style = ImGui::GetStyle();
    ImVec4* colors = style.Colors;
    ImGui::StyleColorsLight();
    ApplyCompactModernSizing(style, 6.0f, false);

    colors[ImGuiCol_Text] = ImVec4(0.30f, 0.31f, 0.39f, 1.00f);
    colors[ImGuiCol_TextDisabled] = ImVec4(0.49f, 0.51f, 0.59f, 1.00f);
    colors[ImGuiCol_WindowBg] = ImVec4(0.94f, 0.95f, 0.98f, 1.00f);
    colors[ImGuiCol_ChildBg] = ImVec4(0.90f, 0.91f, 0.95f, 1.00f);
    colors[ImGuiCol_PopupBg] = ImVec4(0.93f, 0.94f, 0.97f, 0.98f);
    colors[ImGuiCol_Border] = ImVec4(0.67f, 0.69f, 0.77f, 0.85f);
    colors[ImGuiCol_FrameBg] = ImVec4(0.87f, 0.88f, 0.93f, 1.00f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.79f, 0.81f, 0.89f, 1.00f);
    colors[ImGuiCol_FrameBgActive] = ImVec4(0.74f, 0.77f, 0.86f, 1.00f);
    colors[ImGuiCol_TitleBg] = ImVec4(0.86f, 0.87f, 0.92f, 1.00f);
    colors[ImGuiCol_TitleBgActive] = ImVec4(0.81f, 0.82f, 0.89f, 1.00f);
    colors[ImGuiCol_MenuBarBg] = ImVec4(0.90f, 0.91f, 0.95f, 1.00f);
    colors[ImGuiCol_CheckMark] = ImVec4(0.12f, 0.42f, 0.91f, 1.00f);
    colors[ImGuiCol_SliderGrab] = ImVec4(0.12f, 0.42f, 0.91f, 1.00f);
    colors[ImGuiCol_SliderGrabActive] = ImVec4(0.45f, 0.35f, 0.68f, 1.00f);
    colors[ImGuiCol_Button] = ImVec4(0.84f, 0.85f, 0.91f, 1.00f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.72f, 0.67f, 0.88f, 1.00f);
    colors[ImGuiCol_ButtonActive] = ImVec4(0.63f, 0.56f, 0.82f, 1.00f);
    colors[ImGuiCol_Header] = ImVec4(0.86f, 0.87f, 0.92f, 1.00f);
    colors[ImGuiCol_HeaderHovered] = ImVec4(0.73f, 0.70f, 0.88f, 1.00f);
    colors[ImGuiCol_HeaderActive] = ImVec4(0.65f, 0.60f, 0.84f, 1.00f);
    colors[ImGuiCol_Tab] = ImVec4(0.87f, 0.88f, 0.93f, 1.00f);
    colors[ImGuiCol_TabHovered] = ImVec4(0.76f, 0.71f, 0.90f, 1.00f);
    colors[ImGuiCol_TabActive] = ImVec4(0.82f, 0.79f, 0.91f, 1.00f);
    colors[ImGuiCol_TableHeaderBg] = ImVec4(0.83f, 0.84f, 0.90f, 1.00f);
    colors[ImGuiCol_TableBorderStrong] = ImVec4(0.63f, 0.65f, 0.74f, 1.00f);
    colors[ImGuiCol_TableBorderLight] = ImVec4(0.76f, 0.78f, 0.84f, 1.00f);
    colors[ImGuiCol_TextSelectedBg] = ImVec4(0.45f, 0.35f, 0.68f, 0.30f);
    colors[ImGuiCol_NavHighlight] = ImVec4(0.12f, 0.42f, 0.91f, 1.00f);
    ImproveThemeVisibility();
}

void SetupImGuiGruvboxLightStyle()
{
    LOG_SCOPE("::SetupImGuiGruvboxLightStyle()");
    LOG_INFO("::SetupImGuiGruvboxLightStyle(): setting theme");
    ImGuiStyle& style = ImGui::GetStyle();
    ImVec4* colors = style.Colors;
    ImGui::StyleColorsLight();
    ApplyCompactModernSizing(style, 2.0f, true);

    colors[ImGuiCol_Text] = ImVec4(0.24f, 0.22f, 0.21f, 1.00f);
    colors[ImGuiCol_TextDisabled] = ImVec4(0.49f, 0.44f, 0.39f, 1.00f);
    colors[ImGuiCol_WindowBg] = ImVec4(0.98f, 0.94f, 0.81f, 1.00f);
    colors[ImGuiCol_ChildBg] = ImVec4(0.96f, 0.90f, 0.73f, 1.00f);
    colors[ImGuiCol_PopupBg] = ImVec4(0.98f, 0.94f, 0.82f, 0.98f);
    colors[ImGuiCol_Border] = ImVec4(0.55f, 0.45f, 0.35f, 0.85f);
    colors[ImGuiCol_FrameBg] = ImVec4(0.88f, 0.80f, 0.63f, 1.00f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.82f, 0.72f, 0.52f, 1.00f);
    colors[ImGuiCol_FrameBgActive] = ImVec4(0.75f, 0.64f, 0.43f, 1.00f);
    colors[ImGuiCol_TitleBg] = ImVec4(0.85f, 0.77f, 0.60f, 1.00f);
    colors[ImGuiCol_TitleBgActive] = ImVec4(0.78f, 0.68f, 0.49f, 1.00f);
    colors[ImGuiCol_MenuBarBg] = ImVec4(0.91f, 0.84f, 0.68f, 1.00f);
    colors[ImGuiCol_CheckMark] = ImVec4(0.51f, 0.43f, 0.08f, 1.00f);
    colors[ImGuiCol_SliderGrab] = ImVec4(0.18f, 0.47f, 0.48f, 1.00f);
    colors[ImGuiCol_SliderGrabActive] = ImVec4(0.10f, 0.40f, 0.41f, 1.00f);
    colors[ImGuiCol_Button] = ImVec4(0.88f, 0.80f, 0.63f, 1.00f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.80f, 0.59f, 0.15f, 1.00f);
    colors[ImGuiCol_ButtonActive] = ImVec4(0.67f, 0.48f, 0.10f, 1.00f);
    colors[ImGuiCol_Header] = ImVec4(0.88f, 0.80f, 0.63f, 1.00f);
    colors[ImGuiCol_HeaderHovered] = ImVec4(0.80f, 0.59f, 0.15f, 1.00f);
    colors[ImGuiCol_HeaderActive] = ImVec4(0.67f, 0.48f, 0.10f, 1.00f);
    colors[ImGuiCol_Tab] = ImVec4(0.91f, 0.84f, 0.68f, 1.00f);
    colors[ImGuiCol_TabHovered] = ImVec4(0.80f, 0.68f, 0.47f, 1.00f);
    colors[ImGuiCol_TabActive] = ImVec4(0.88f, 0.79f, 0.61f, 1.00f);
    colors[ImGuiCol_TableHeaderBg] = ImVec4(0.84f, 0.76f, 0.59f, 1.00f);
    colors[ImGuiCol_TableBorderStrong] = ImVec4(0.55f, 0.45f, 0.35f, 1.00f);
    colors[ImGuiCol_TableBorderLight] = ImVec4(0.74f, 0.65f, 0.50f, 1.00f);
    colors[ImGuiCol_TextSelectedBg] = ImVec4(0.62f, 0.35f, 0.05f, 0.32f);
    colors[ImGuiCol_NavHighlight] = ImVec4(0.57f, 0.13f, 0.10f, 1.00f);
    ImproveThemeVisibility();
}

// -----------------------------------------------------------------------------
// 3. Forest Green (Deep Pines & Emerald Accent)
// -----------------------------------------------------------------------------
void SetupForestGreenStyle()
{
    LOG_SCOPE("::SetupForestGreenStyle()");
    LOG_INFO("::SetupForestGreenStyle(): setting theme");
    ImGuiStyle& style = ImGui::GetStyle();
    ImVec4* colors = style.Colors;
    ImGui::StyleColorsDark();

    ApplyCompactModernSizing(style, 4.0f, false);

    colors[ImGuiCol_Text] = ImVec4(0.90f, 0.94f, 0.91f, 1.00f);
    colors[ImGuiCol_TextDisabled] = ImVec4(0.42f, 0.50f, 0.44f, 1.00f);
    colors[ImGuiCol_WindowBg] = ImVec4(0.08f, 0.12f, 0.09f, 1.00f);
    colors[ImGuiCol_ChildBg] = ImVec4(0.06f, 0.09f, 0.07f, 1.00f);
    colors[ImGuiCol_PopupBg] = ImVec4(0.09f, 0.14f, 0.10f, 0.96f);
    colors[ImGuiCol_Border] = ImVec4(0.15f, 0.24f, 0.17f, 1.00f);
    colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    colors[ImGuiCol_FrameBg] = ImVec4(0.13f, 0.20f, 0.15f, 1.00f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.18f, 0.28f, 0.20f, 1.00f);
    colors[ImGuiCol_FrameBgActive] = ImVec4(0.22f, 0.35f, 0.25f, 1.00f);
    colors[ImGuiCol_TitleBg] = ImVec4(0.06f, 0.09f, 0.07f, 1.00f);
    colors[ImGuiCol_TitleBgActive] = ImVec4(0.08f, 0.12f, 0.09f, 1.00f);
    colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.06f, 0.09f, 0.07f, 1.00f);
    colors[ImGuiCol_MenuBarBg] = ImVec4(0.07f, 0.10f, 0.08f, 1.00f);
    colors[ImGuiCol_ScrollbarBg] = ImVec4(0.06f, 0.09f, 0.07f, 1.00f);
    colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.15f, 0.24f, 0.17f, 1.00f);
    colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.22f, 0.35f, 0.25f, 1.00f);
    colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.28f, 0.44f, 0.31f, 1.00f);
    colors[ImGuiCol_CheckMark] = ImVec4(0.31f, 0.85f, 0.48f, 1.00f);
    colors[ImGuiCol_SliderGrab] = ImVec4(0.31f, 0.85f, 0.48f, 1.00f);
    colors[ImGuiCol_SliderGrabActive] = ImVec4(0.42f, 0.95f, 0.59f, 1.00f);
    colors[ImGuiCol_Button] = ImVec4(0.13f, 0.20f, 0.15f, 1.00f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.20f, 0.45f, 0.27f, 1.00f);
    colors[ImGuiCol_ButtonActive] = ImVec4(0.16f, 0.38f, 0.22f, 1.00f);
    colors[ImGuiCol_Header] = ImVec4(0.13f, 0.20f, 0.15f, 1.00f);
    colors[ImGuiCol_HeaderHovered] = ImVec4(0.18f, 0.28f, 0.20f, 1.00f);
    colors[ImGuiCol_HeaderActive] = ImVec4(0.22f, 0.35f, 0.25f, 1.00f);
    colors[ImGuiCol_Tab] = ImVec4(0.08f, 0.12f, 0.09f, 1.00f);
    colors[ImGuiCol_TabHovered] = ImVec4(0.18f, 0.28f, 0.20f, 1.00f);
    colors[ImGuiCol_TabActive] = ImVec4(0.13f, 0.20f, 0.15f, 1.00f);
    colors[ImGuiCol_TableHeaderBg] = ImVec4(0.11f, 0.17f, 0.12f, 1.00f);
    colors[ImGuiCol_TableBorderStrong] = ImVec4(0.15f, 0.24f, 0.17f, 1.00f);
    colors[ImGuiCol_TableBorderLight] = ImVec4(0.12f, 0.18f, 0.13f, 1.00f);
    colors[ImGuiCol_TabUnfocused] = ImVec4(0.03f, 0.03f, 0.05f, 1.00f);
    colors[ImGuiCol_TabUnfocusedActive] = ImVec4(0.08f, 0.09f, 0.14f, 1.00f);
    colors[ImGuiCol_PlotLines] = ImVec4(0.31f, 0.85f, 0.48f, 1.00f);
    colors[ImGuiCol_TextSelectedBg] = ImVec4(0.20f, 0.45f, 0.27f, 0.50f);
    colors[ImGuiCol_NavHighlight] = ImVec4(0.31f, 0.85f, 0.48f, 1.00f);
#ifdef IMGUI_HAS_DOCK
    colors[ImGuiCol_DockingPreview] = ImVec4(0.31f, 0.85f, 0.48f, 0.40f);
    colors[ImGuiCol_DockingEmptyBg] = ImVec4(0.06f, 0.09f, 0.07f, 1.00f);
#endif
}

// -----------------------------------------------------------------------------
// 3. Amethyst (Deep Violet & Royal Purple)
// -----------------------------------------------------------------------------
void SetupImGuiAmethystStyle()
{
    LOG_SCOPE("::SetupImGuiAmethystStyle()");
    LOG_INFO("::SetupImGuiAmethystStyle(): setting theme");
    ImGuiStyle& style = ImGui::GetStyle();
    ImVec4* colors = style.Colors;
    ImGui::StyleColorsDark();

    ApplyCompactModernSizing(style, 5.0f, false);

    colors[ImGuiCol_Text] = ImVec4(0.93f, 0.91f, 0.98f, 1.00f);
    colors[ImGuiCol_TextDisabled] = ImVec4(0.48f, 0.43f, 0.58f, 1.00f);
    colors[ImGuiCol_WindowBg] = ImVec4(0.10f, 0.08f, 0.14f, 1.00f);
    colors[ImGuiCol_ChildBg] = ImVec4(0.08f, 0.06f, 0.11f, 1.00f);
    colors[ImGuiCol_PopupBg] = ImVec4(0.12f, 0.09f, 0.17f, 0.96f);
    colors[ImGuiCol_Border] = ImVec4(0.22f, 0.17f, 0.31f, 1.00f);
    colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    colors[ImGuiCol_FrameBg] = ImVec4(0.18f, 0.14f, 0.26f, 1.00f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.25f, 0.19f, 0.37f, 1.00f);
    colors[ImGuiCol_FrameBgActive] = ImVec4(0.32f, 0.24f, 0.47f, 1.00f);
    colors[ImGuiCol_TitleBg] = ImVec4(0.08f, 0.06f, 0.11f, 1.00f);
    colors[ImGuiCol_TitleBgActive] = ImVec4(0.10f, 0.08f, 0.14f, 1.00f);
    colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.08f, 0.06f, 0.11f, 1.00f);
    colors[ImGuiCol_MenuBarBg] = ImVec4(0.09f, 0.07f, 0.13f, 1.00f);
    colors[ImGuiCol_ScrollbarBg] = ImVec4(0.08f, 0.06f, 0.11f, 1.00f);
    colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.22f, 0.17f, 0.31f, 1.00f);
    colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.32f, 0.24f, 0.47f, 1.00f);
    colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.41f, 0.30f, 0.60f, 1.00f);
    colors[ImGuiCol_CheckMark] = ImVec4(0.67f, 0.44f, 0.98f, 1.00f);
    colors[ImGuiCol_SliderGrab] = ImVec4(0.67f, 0.44f, 0.98f, 1.00f);
    colors[ImGuiCol_SliderGrabActive] = ImVec4(0.77f, 0.58f, 1.00f, 1.00f);
    colors[ImGuiCol_Button] = ImVec4(0.18f, 0.14f, 0.26f, 1.00f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.46f, 0.23f, 0.76f, 1.00f);
    colors[ImGuiCol_ButtonActive] = ImVec4(0.38f, 0.18f, 0.64f, 1.00f);
    colors[ImGuiCol_Header] = ImVec4(0.18f, 0.14f, 0.26f, 1.00f);
    colors[ImGuiCol_HeaderHovered] = ImVec4(0.25f, 0.19f, 0.37f, 1.00f);
    colors[ImGuiCol_HeaderActive] = ImVec4(0.32f, 0.24f, 0.47f, 1.00f);
    colors[ImGuiCol_Tab] = ImVec4(0.10f, 0.08f, 0.14f, 1.00f);
    colors[ImGuiCol_TabHovered] = ImVec4(0.25f, 0.19f, 0.37f, 1.00f);
    colors[ImGuiCol_TabActive] = ImVec4(0.18f, 0.14f, 0.26f, 1.00f);
    colors[ImGuiCol_TableHeaderBg] = ImVec4(0.14f, 0.11f, 0.20f, 1.00f);
    colors[ImGuiCol_TableBorderStrong] = ImVec4(0.22f, 0.17f, 0.31f, 1.00f);
    colors[ImGuiCol_TableBorderLight] = ImVec4(0.17f, 0.13f, 0.24f, 1.00f);
    colors[ImGuiCol_TabUnfocused] = ImVec4(0.03f, 0.03f, 0.05f, 1.00f);
    colors[ImGuiCol_TabUnfocusedActive] = ImVec4(0.08f, 0.09f, 0.14f, 1.00f);
    colors[ImGuiCol_PlotLines] = ImVec4(0.67f, 0.44f, 0.98f, 1.00f);
    colors[ImGuiCol_TextSelectedBg] = ImVec4(0.46f, 0.23f, 0.76f, 0.50f);
    colors[ImGuiCol_NavHighlight] = ImVec4(0.67f, 0.44f, 0.98f, 1.00f);
#ifdef IMGUI_HAS_DOCK
    colors[ImGuiCol_DockingPreview] = ImVec4(0.67f, 0.44f, 0.98f, 0.40f);
    colors[ImGuiCol_DockingEmptyBg] = ImVec4(0.08f, 0.06f, 0.11f, 1.00f);
#endif
}

// -----------------------------------------------------------------------------
// 4. Sapphire (Midnight Navy & Electric Blue)
// -----------------------------------------------------------------------------
void SetupImGuiSapphireStyle()
{
    LOG_SCOPE("::SetupImGuiSapphireStyle()");
    LOG_INFO("::SetupImGuiSapphireStyle(): setting theme");
    ImGuiStyle& style = ImGui::GetStyle();
    ImVec4* colors = style.Colors;
    ImGui::StyleColorsDark();

    ApplyCompactModernSizing(style, 4.0f, false);

    colors[ImGuiCol_Text] = ImVec4(0.90f, 0.93f, 0.98f, 1.00f);
    colors[ImGuiCol_TextDisabled] = ImVec4(0.42f, 0.48f, 0.58f, 1.00f);
    colors[ImGuiCol_WindowBg] = ImVec4(0.07f, 0.10f, 0.15f, 1.00f);
    colors[ImGuiCol_ChildBg] = ImVec4(0.05f, 0.07f, 0.11f, 1.00f);
    colors[ImGuiCol_PopupBg] = ImVec4(0.08f, 0.12f, 0.18f, 0.96f);
    colors[ImGuiCol_Border] = ImVec4(0.14f, 0.20f, 0.31f, 1.00f);
    colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    colors[ImGuiCol_FrameBg] = ImVec4(0.12f, 0.17f, 0.26f, 1.00f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.17f, 0.24f, 0.36f, 1.00f);
    colors[ImGuiCol_FrameBgActive] = ImVec4(0.21f, 0.30f, 0.45f, 1.00f);
    colors[ImGuiCol_TitleBg] = ImVec4(0.05f, 0.07f, 0.11f, 1.00f);
    colors[ImGuiCol_TitleBgActive] = ImVec4(0.07f, 0.10f, 0.15f, 1.00f);
    colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.05f, 0.07f, 0.11f, 1.00f);
    colors[ImGuiCol_MenuBarBg] = ImVec4(0.06f, 0.08f, 0.13f, 1.00f);
    colors[ImGuiCol_ScrollbarBg] = ImVec4(0.05f, 0.07f, 0.11f, 1.00f);
    colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.14f, 0.20f, 0.31f, 1.00f);
    colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.21f, 0.30f, 0.45f, 1.00f);
    colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.27f, 0.39f, 0.58f, 1.00f);
    colors[ImGuiCol_CheckMark] = ImVec4(0.23f, 0.51f, 0.96f, 1.00f);
    colors[ImGuiCol_SliderGrab] = ImVec4(0.23f, 0.51f, 0.96f, 1.00f);
    colors[ImGuiCol_SliderGrabActive] = ImVec4(0.38f, 0.65f, 1.00f, 1.00f);
    colors[ImGuiCol_Button] = ImVec4(0.12f, 0.17f, 0.26f, 1.00f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.15f, 0.38f, 0.75f, 1.00f);
    colors[ImGuiCol_ButtonActive] = ImVec4(0.11f, 0.30f, 0.61f, 1.00f);
    colors[ImGuiCol_Header] = ImVec4(0.12f, 0.17f, 0.26f, 1.00f);
    colors[ImGuiCol_HeaderHovered] = ImVec4(0.17f, 0.24f, 0.36f, 1.00f);
    colors[ImGuiCol_HeaderActive] = ImVec4(0.21f, 0.30f, 0.45f, 1.00f);
    colors[ImGuiCol_Tab] = ImVec4(0.07f, 0.10f, 0.15f, 1.00f);
    colors[ImGuiCol_TabHovered] = ImVec4(0.17f, 0.24f, 0.36f, 1.00f);
    colors[ImGuiCol_TabActive] = ImVec4(0.12f, 0.17f, 0.26f, 1.00f);
    colors[ImGuiCol_TableHeaderBg] = ImVec4(0.09f, 0.13f, 0.20f, 1.00f);
    colors[ImGuiCol_TableBorderStrong] = ImVec4(0.14f, 0.20f, 0.31f, 1.00f);
    colors[ImGuiCol_TableBorderLight] = ImVec4(0.11f, 0.16f, 0.24f, 1.00f);
    colors[ImGuiCol_TabUnfocused] = ImVec4(0.03f, 0.03f, 0.05f, 1.00f);
    colors[ImGuiCol_TabUnfocusedActive] = ImVec4(0.08f, 0.09f, 0.14f, 1.00f);
    colors[ImGuiCol_PlotLines] = ImVec4(0.23f, 0.51f, 0.96f, 1.00f);
    colors[ImGuiCol_TextSelectedBg] = ImVec4(0.15f, 0.38f, 0.75f, 0.50f);
    colors[ImGuiCol_NavHighlight] = ImVec4(0.23f, 0.51f, 0.96f, 1.00f);
#ifdef IMGUI_HAS_DOCK
    colors[ImGuiCol_DockingPreview] = ImVec4(0.23f, 0.51f, 0.96f, 0.40f);
    colors[ImGuiCol_DockingEmptyBg] = ImVec4(0.05f, 0.07f, 0.11f, 1.00f);
#endif
}

// -----------------------------------------------------------------------------
// 5. Amber Yellow (Warm Slate & Golden Amber)
// -----------------------------------------------------------------------------
void SetupImGuiAmberYellowStyle()
{
    LOG_SCOPE("::SetupImGuiAmberYellowStyle()");
    LOG_INFO("::SetupImGuiAmberYellowStyle(): setting theme");
    ImGuiStyle& style = ImGui::GetStyle();
    ImVec4* colors = style.Colors;
    ImGui::StyleColorsDark();

    ApplyCompactModernSizing(style, 4.0f, true);

    colors[ImGuiCol_Text] = ImVec4(0.96f, 0.93f, 0.86f, 1.00f);
    colors[ImGuiCol_TextDisabled] = ImVec4(0.53f, 0.49f, 0.42f, 1.00f);
    colors[ImGuiCol_WindowBg] = ImVec4(0.12f, 0.11f, 0.10f, 1.00f);
    colors[ImGuiCol_ChildBg] = ImVec4(0.09f, 0.08f, 0.07f, 1.00f);
    colors[ImGuiCol_PopupBg] = ImVec4(0.14f, 0.13f, 0.11f, 0.96f);
    colors[ImGuiCol_Border] = ImVec4(0.25f, 0.22f, 0.18f, 1.00f);
    colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    colors[ImGuiCol_FrameBg] = ImVec4(0.19f, 0.17f, 0.14f, 1.00f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.27f, 0.23f, 0.18f, 1.00f);
    colors[ImGuiCol_FrameBgActive] = ImVec4(0.34f, 0.29f, 0.21f, 1.00f);
    colors[ImGuiCol_TitleBg] = ImVec4(0.09f, 0.08f, 0.07f, 1.00f);
    colors[ImGuiCol_TitleBgActive] = ImVec4(0.12f, 0.11f, 0.10f, 1.00f);
    colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.09f, 0.08f, 0.07f, 1.00f);
    colors[ImGuiCol_MenuBarBg] = ImVec4(0.10f, 0.09f, 0.08f, 1.00f);
    colors[ImGuiCol_ScrollbarBg] = ImVec4(0.09f, 0.08f, 0.07f, 1.00f);
    colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.25f, 0.22f, 0.18f, 1.00f);
    colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.34f, 0.29f, 0.21f, 1.00f);
    colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.44f, 0.37f, 0.26f, 1.00f);
    colors[ImGuiCol_CheckMark] = ImVec4(0.96f, 0.62f, 0.04f, 1.00f);
    colors[ImGuiCol_SliderGrab] = ImVec4(0.96f, 0.62f, 0.04f, 1.00f);
    colors[ImGuiCol_SliderGrabActive] = ImVec4(1.00f, 0.73f, 0.20f, 1.00f);
    colors[ImGuiCol_Button] = ImVec4(0.19f, 0.17f, 0.14f, 1.00f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.72f, 0.44f, 0.00f, 1.00f);
    colors[ImGuiCol_ButtonActive] = ImVec4(0.58f, 0.35f, 0.00f, 1.00f);
    colors[ImGuiCol_Header] = ImVec4(0.19f, 0.17f, 0.14f, 1.00f);
    colors[ImGuiCol_HeaderHovered] = ImVec4(0.27f, 0.23f, 0.18f, 1.00f);
    colors[ImGuiCol_HeaderActive] = ImVec4(0.34f, 0.29f, 0.21f, 1.00f);
    colors[ImGuiCol_Tab] = ImVec4(0.12f, 0.11f, 0.10f, 1.00f);
    colors[ImGuiCol_TabHovered] = ImVec4(0.27f, 0.23f, 0.18f, 1.00f);
    colors[ImGuiCol_TabActive] = ImVec4(0.19f, 0.17f, 0.14f, 1.00f);
    colors[ImGuiCol_TableHeaderBg] = ImVec4(0.16f, 0.14f, 0.12f, 1.00f);
    colors[ImGuiCol_TableBorderStrong] = ImVec4(0.25f, 0.22f, 0.18f, 1.00f);
    colors[ImGuiCol_TableBorderLight] = ImVec4(0.20f, 0.18f, 0.15f, 1.00f);
    colors[ImGuiCol_TabUnfocused] = ImVec4(0.03f, 0.03f, 0.05f, 1.00f);
    colors[ImGuiCol_TabUnfocusedActive] = ImVec4(0.08f, 0.09f, 0.14f, 1.00f);
    colors[ImGuiCol_PlotLines] = ImVec4(0.96f, 0.62f, 0.04f, 1.00f);
    colors[ImGuiCol_TextSelectedBg] = ImVec4(0.72f, 0.44f, 0.00f, 0.50f);
    colors[ImGuiCol_NavHighlight] = ImVec4(0.96f, 0.62f, 0.04f, 1.00f);
#ifdef IMGUI_HAS_DOCK
    colors[ImGuiCol_DockingPreview] = ImVec4(0.96f, 0.62f, 0.04f, 0.40f);
    colors[ImGuiCol_DockingEmptyBg] = ImVec4(0.09f, 0.08f, 0.07f, 1.00f);
#endif
}

// -----------------------------------------------------------------------------
// 6. Dracula (Official Dracula Dark Palette - Compact)
// -----------------------------------------------------------------------------
void SetupImGuiDraculaStyle()
{
    LOG_SCOPE("::SetupImGuiDraculaStyle()");
    LOG_INFO("::SetupImGuiDraculaStyle(): setting theme");
    ImGuiStyle& style = ImGui::GetStyle();
    ImVec4* colors = style.Colors;
    ImGui::StyleColorsDark();

    ApplyCompactModernSizing(style, 4.0f, true);

    colors[ImGuiCol_Text] = ImVec4(0.97f, 0.97f, 0.95f, 1.00f);
    colors[ImGuiCol_TextDisabled] = ImVec4(0.38f, 0.45f, 0.64f, 1.00f);
    colors[ImGuiCol_WindowBg] = ImVec4(0.16f, 0.16f, 0.21f, 1.00f);
    colors[ImGuiCol_ChildBg] = ImVec4(0.16f, 0.16f, 0.21f, 0.00f);
    colors[ImGuiCol_PopupBg] = ImVec4(0.16f, 0.16f, 0.21f, 0.96f);
    colors[ImGuiCol_Border] = ImVec4(0.27f, 0.28f, 0.35f, 1.00f);
    colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    colors[ImGuiCol_FrameBg] = ImVec4(0.27f, 0.28f, 0.35f, 1.00f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.38f, 0.45f, 0.64f, 1.00f);
    colors[ImGuiCol_FrameBgActive] = ImVec4(0.48f, 0.55f, 0.74f, 1.00f);
    colors[ImGuiCol_TitleBg] = ImVec4(0.13f, 0.14f, 0.18f, 1.00f);
    colors[ImGuiCol_TitleBgActive] = ImVec4(0.16f, 0.16f, 0.21f, 1.00f);
    colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.13f, 0.14f, 0.18f, 1.00f);
    colors[ImGuiCol_MenuBarBg] = ImVec4(0.13f, 0.14f, 0.18f, 1.00f);
    colors[ImGuiCol_ScrollbarBg] = ImVec4(0.16f, 0.16f, 0.21f, 1.00f);
    colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.27f, 0.28f, 0.35f, 1.00f);
    colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.38f, 0.45f, 0.64f, 1.00f);
    colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.48f, 0.55f, 0.74f, 1.00f);
    colors[ImGuiCol_CheckMark] = ImVec4(0.31f, 0.98f, 0.48f, 1.00f);
    colors[ImGuiCol_SliderGrab] = ImVec4(0.74f, 0.58f, 0.98f, 1.00f);
    colors[ImGuiCol_SliderGrabActive] = ImVec4(0.84f, 0.68f, 1.00f, 1.00f);
    colors[ImGuiCol_Button] = ImVec4(0.27f, 0.28f, 0.35f, 1.00f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(1.00f, 0.47f, 0.78f, 1.00f);
    colors[ImGuiCol_ButtonActive] = ImVec4(0.80f, 0.37f, 0.62f, 1.00f);
    colors[ImGuiCol_Header] = ImVec4(0.27f, 0.28f, 0.35f, 1.00f);
    colors[ImGuiCol_HeaderHovered] = ImVec4(0.38f, 0.45f, 0.64f, 1.00f);
    colors[ImGuiCol_HeaderActive] = ImVec4(0.48f, 0.55f, 0.74f, 1.00f);
    colors[ImGuiCol_Tab] = ImVec4(0.16f, 0.16f, 0.21f, 1.00f);
    colors[ImGuiCol_TabHovered] = ImVec4(0.27f, 0.28f, 0.35f, 1.00f);
    colors[ImGuiCol_TabActive] = ImVec4(0.27f, 0.28f, 0.35f, 1.00f);
    colors[ImGuiCol_TableHeaderBg] = ImVec4(0.27f, 0.28f, 0.35f, 1.00f);
    colors[ImGuiCol_TableBorderStrong] = ImVec4(0.38f, 0.45f, 0.64f, 1.00f);
    colors[ImGuiCol_TableBorderLight] = ImVec4(0.27f, 0.28f, 0.35f, 1.00f);
    colors[ImGuiCol_TabUnfocused] = ImVec4(0.03f, 0.03f, 0.05f, 1.00f);
    colors[ImGuiCol_TabUnfocusedActive] = ImVec4(0.08f, 0.09f, 0.14f, 1.00f);
    colors[ImGuiCol_PlotLines] = ImVec4(0.55f, 0.91f, 0.99f, 1.00f);
    colors[ImGuiCol_TextSelectedBg] = ImVec4(0.27f, 0.28f, 0.35f, 1.00f);
    colors[ImGuiCol_NavHighlight] = ImVec4(0.74f, 0.58f, 0.98f, 1.00f);
#ifdef IMGUI_HAS_DOCK
    colors[ImGuiCol_DockingPreview] = ImVec4(0.74f, 0.58f, 0.98f, 0.50f);
    colors[ImGuiCol_DockingEmptyBg] = ImVec4(0.16f, 0.16f, 0.21f, 1.00f);
#endif
}

// -----------------------------------------------------------------------------
// 7. Catppuccin Mocha (Soft Dark Pastels - Compact)
// -----------------------------------------------------------------------------
void SetupImGuiCatppuccinMochaStyle()
{
    LOG_SCOPE("::SetupImGuiCatppuccinMochaStyle()");
    LOG_INFO("::SetupImGuiCatppuccinMochaStyle(): setting theme");
    ImGuiStyle& style = ImGui::GetStyle();
    ImVec4* colors = style.Colors;
    ImGui::StyleColorsDark();

    ApplyCompactModernSizing(style, 5.0f, false);

    colors[ImGuiCol_Text] = ImVec4(0.80f, 0.84f, 0.96f, 1.00f);
    colors[ImGuiCol_TextDisabled] = ImVec4(0.42f, 0.45f, 0.55f, 1.00f);
    colors[ImGuiCol_WindowBg] = ImVec4(0.12f, 0.12f, 0.18f, 1.00f);
    colors[ImGuiCol_ChildBg] = ImVec4(0.09f, 0.09f, 0.15f, 1.00f);
    colors[ImGuiCol_PopupBg] = ImVec4(0.07f, 0.07f, 0.11f, 0.96f);
    colors[ImGuiCol_Border] = ImVec4(0.19f, 0.20f, 0.27f, 1.00f);
    colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    colors[ImGuiCol_FrameBg] = ImVec4(0.19f, 0.20f, 0.27f, 1.00f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.25f, 0.26f, 0.35f, 1.00f);
    colors[ImGuiCol_FrameBgActive] = ImVec4(0.31f, 0.32f, 0.42f, 1.00f);
    colors[ImGuiCol_TitleBg] = ImVec4(0.09f, 0.09f, 0.15f, 1.00f);
    colors[ImGuiCol_TitleBgActive] = ImVec4(0.12f, 0.12f, 0.18f, 1.00f);
    colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.07f, 0.07f, 0.11f, 1.00f);
    colors[ImGuiCol_MenuBarBg] = ImVec4(0.09f, 0.09f, 0.15f, 1.00f);
    colors[ImGuiCol_ScrollbarBg] = ImVec4(0.09f, 0.09f, 0.15f, 1.00f);
    colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.31f, 0.32f, 0.42f, 1.00f);
    colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.37f, 0.38f, 0.51f, 1.00f);
    colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.42f, 0.45f, 0.55f, 1.00f);
    colors[ImGuiCol_CheckMark] = ImVec4(0.71f, 0.75f, 1.00f, 1.00f);
    colors[ImGuiCol_SliderGrab] = ImVec4(0.45f, 0.78f, 0.93f, 1.00f);
    colors[ImGuiCol_SliderGrabActive] = ImVec4(0.45f, 0.78f, 0.93f, 1.00f);
    colors[ImGuiCol_Button] = ImVec4(0.19f, 0.20f, 0.27f, 1.00f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.80f, 0.65f, 0.97f, 1.00f);
    colors[ImGuiCol_ButtonActive] = ImVec4(0.70f, 0.55f, 0.87f, 1.00f);
    colors[ImGuiCol_Header] = ImVec4(0.19f, 0.20f, 0.27f, 1.00f);
    colors[ImGuiCol_HeaderHovered] = ImVec4(0.25f, 0.26f, 0.35f, 1.00f);
    colors[ImGuiCol_HeaderActive] = ImVec4(0.31f, 0.32f, 0.42f, 1.00f);
    colors[ImGuiCol_Tab] = ImVec4(0.12f, 0.12f, 0.18f, 1.00f);
    colors[ImGuiCol_TabHovered] = ImVec4(0.31f, 0.32f, 0.42f, 1.00f);
    colors[ImGuiCol_TabActive] = ImVec4(0.19f, 0.20f, 0.27f, 1.00f);
    colors[ImGuiCol_TableHeaderBg] = ImVec4(0.19f, 0.20f, 0.27f, 1.00f);
    colors[ImGuiCol_TableBorderStrong] = ImVec4(0.25f, 0.26f, 0.35f, 1.00f);
    colors[ImGuiCol_TableBorderLight] = ImVec4(0.19f, 0.20f, 0.27f, 1.00f);
    colors[ImGuiCol_TabUnfocused] = ImVec4(0.03f, 0.03f, 0.05f, 1.00f);
    colors[ImGuiCol_TabUnfocusedActive] = ImVec4(0.08f, 0.09f, 0.14f, 1.00f);
    colors[ImGuiCol_PlotLines] = ImVec4(0.94f, 0.72f, 0.42f, 1.00f);
    colors[ImGuiCol_TextSelectedBg] = ImVec4(0.31f, 0.32f, 0.42f, 1.00f);
    colors[ImGuiCol_NavHighlight] = ImVec4(0.71f, 0.75f, 1.00f, 1.00f);
#ifdef IMGUI_HAS_DOCK
    colors[ImGuiCol_DockingPreview] = ImVec4(0.71f, 0.75f, 1.00f, 0.50f);
    colors[ImGuiCol_DockingEmptyBg] = ImVec4(0.12f, 0.12f, 0.18f, 1.00f);
#endif
}

// -----------------------------------------------------------------------------
// 8. Gruvbox Hard (Industrial Retro Contrast - Compact)
// -----------------------------------------------------------------------------
void SetupImGuiGruvboxHardStyle()
{
    LOG_SCOPE("::SetupImGuiGruvboxHardStyle()");
    LOG_INFO("::SetupImGuiGruvboxHardStyle(): setting theme");
    ImGuiStyle& style = ImGui::GetStyle();
    ImVec4* colors = style.Colors;
    ImGui::StyleColorsDark();

    ApplyCompactModernSizing(style, 2.0f, true);

    colors[ImGuiCol_Text] = ImVec4(0.92f, 0.86f, 0.70f, 1.00f);
    colors[ImGuiCol_TextDisabled] = ImVec4(0.57f, 0.51f, 0.45f, 1.00f);
    colors[ImGuiCol_WindowBg] = ImVec4(0.11f, 0.13f, 0.13f, 1.00f);
    colors[ImGuiCol_ChildBg] = ImVec4(0.11f, 0.13f, 0.13f, 0.00f);
    colors[ImGuiCol_PopupBg] = ImVec4(0.11f, 0.13f, 0.13f, 0.95f);
    colors[ImGuiCol_Border] = ImVec4(0.31f, 0.29f, 0.27f, 1.00f);
    colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    colors[ImGuiCol_FrameBg] = ImVec4(0.24f, 0.22f, 0.21f, 1.00f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.31f, 0.29f, 0.27f, 1.00f);
    colors[ImGuiCol_FrameBgActive] = ImVec4(0.40f, 0.36f, 0.33f, 1.00f);
    colors[ImGuiCol_TitleBg] = ImVec4(0.11f, 0.13f, 0.13f, 1.00f);
    colors[ImGuiCol_TitleBgActive] = ImVec4(0.11f, 0.13f, 0.13f, 1.00f);
    colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.11f, 0.13f, 0.13f, 1.00f);
    colors[ImGuiCol_MenuBarBg] = ImVec4(0.15f, 0.14f, 0.13f, 1.00f);
    colors[ImGuiCol_ScrollbarBg] = ImVec4(0.11f, 0.13f, 0.13f, 1.00f);
    colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.31f, 0.29f, 0.27f, 1.00f);
    colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.40f, 0.36f, 0.33f, 1.00f);
    colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.57f, 0.51f, 0.45f, 1.00f);
    colors[ImGuiCol_CheckMark] = ImVec4(0.72f, 0.73f, 0.15f, 1.00f);
    colors[ImGuiCol_SliderGrab] = ImVec4(0.51f, 0.65f, 0.60f, 1.00f);
    colors[ImGuiCol_SliderGrabActive] = ImVec4(0.55f, 0.73f, 0.67f, 1.00f);
    colors[ImGuiCol_Button] = ImVec4(0.31f, 0.29f, 0.27f, 1.00f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.98f, 0.29f, 0.20f, 1.00f);
    colors[ImGuiCol_ButtonActive] = ImVec4(0.80f, 0.20f, 0.15f, 1.00f);
    colors[ImGuiCol_Header] = ImVec4(0.24f, 0.22f, 0.21f, 1.00f);
    colors[ImGuiCol_HeaderHovered] = ImVec4(0.31f, 0.29f, 0.27f, 1.00f);
    colors[ImGuiCol_HeaderActive] = ImVec4(0.40f, 0.36f, 0.33f, 1.00f);
    colors[ImGuiCol_Tab] = ImVec4(0.24f, 0.22f, 0.21f, 1.00f);
    colors[ImGuiCol_TabHovered] = ImVec4(0.31f, 0.29f, 0.27f, 1.00f);
    colors[ImGuiCol_TabActive] = ImVec4(0.31f, 0.29f, 0.27f, 1.00f);
    colors[ImGuiCol_TableHeaderBg] = ImVec4(0.24f, 0.22f, 0.21f, 1.00f);
    colors[ImGuiCol_TableBorderStrong] = ImVec4(0.31f, 0.29f, 0.27f, 1.00f);
    colors[ImGuiCol_TableBorderLight] = ImVec4(0.24f, 0.22f, 0.21f, 1.00f);
    colors[ImGuiCol_TabUnfocused] = ImVec4(0.03f, 0.03f, 0.05f, 1.00f);
    colors[ImGuiCol_TabUnfocusedActive] = ImVec4(0.08f, 0.09f, 0.14f, 1.00f);
    colors[ImGuiCol_PlotLines] = ImVec4(0.98f, 0.74f, 0.18f, 1.00f);
    colors[ImGuiCol_TextSelectedBg] = ImVec4(0.31f, 0.29f, 0.27f, 1.00f);
    colors[ImGuiCol_NavHighlight] = ImVec4(0.98f, 0.29f, 0.20f, 1.00f);
#ifdef IMGUI_HAS_DOCK
    colors[ImGuiCol_DockingPreview] = ImVec4(0.72f, 0.73f, 0.15f, 0.50f);
    colors[ImGuiCol_DockingEmptyBg] = ImVec4(0.11f, 0.13f, 0.13f, 1.00f);
#endif
}

// -----------------------------------------------------------------------------
// 9. Crimson Vesuvius (Deep Basalt Charcoal & Fiery Crimson)
// -----------------------------------------------------------------------------
void SetupImGuiCrimsonVesuviusStyle()
{
    LOG_SCOPE("::SetupImGuiCrimsonVesuviusStyle()");
    LOG_INFO("::SetupImGuiCrimsonVesuviusStyle(): setting theme");
    ImGuiStyle& style = ImGui::GetStyle();
    ImVec4* colors = style.Colors;
    ImGui::StyleColorsDark();

    ApplyCompactModernSizing(style, 4.0f, true);

    colors[ImGuiCol_Text] = ImVec4(0.95f, 0.92f, 0.92f, 1.00f);
    colors[ImGuiCol_TextDisabled] = ImVec4(0.55f, 0.45f, 0.45f, 1.00f);
    colors[ImGuiCol_WindowBg] = ImVec4(0.12f, 0.09f, 0.09f, 1.00f);
    colors[ImGuiCol_ChildBg] = ImVec4(0.09f, 0.07f, 0.07f, 1.00f);
    colors[ImGuiCol_PopupBg] = ImVec4(0.14f, 0.10f, 0.10f, 0.96f);
    colors[ImGuiCol_Border] = ImVec4(0.26f, 0.17f, 0.17f, 1.00f);
    colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    colors[ImGuiCol_FrameBg] = ImVec4(0.20f, 0.13f, 0.13f, 1.00f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.29f, 0.17f, 0.17f, 1.00f);
    colors[ImGuiCol_FrameBgActive] = ImVec4(0.38f, 0.20f, 0.20f, 1.00f);
    colors[ImGuiCol_TitleBg] = ImVec4(0.09f, 0.07f, 0.07f, 1.00f);
    colors[ImGuiCol_TitleBgActive] = ImVec4(0.12f, 0.09f, 0.09f, 1.00f);
    colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.09f, 0.07f, 0.07f, 1.00f);
    colors[ImGuiCol_MenuBarBg] = ImVec4(0.10f, 0.08f, 0.08f, 1.00f);
    colors[ImGuiCol_ScrollbarBg] = ImVec4(0.09f, 0.07f, 0.07f, 1.00f);
    colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.26f, 0.17f, 0.17f, 1.00f);
    colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.38f, 0.20f, 0.20f, 1.00f);
    colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.50f, 0.24f, 0.24f, 1.00f);
    colors[ImGuiCol_CheckMark] = ImVec4(0.88f, 0.22f, 0.22f, 1.00f);
    colors[ImGuiCol_SliderGrab] = ImVec4(0.88f, 0.22f, 0.22f, 1.00f);
    colors[ImGuiCol_SliderGrabActive] = ImVec4(0.98f, 0.35f, 0.28f, 1.00f);
    colors[ImGuiCol_Button] = ImVec4(0.20f, 0.13f, 0.13f, 1.00f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.72f, 0.18f, 0.18f, 1.00f);
    colors[ImGuiCol_ButtonActive] = ImVec4(0.56f, 0.12f, 0.12f, 1.00f);
    colors[ImGuiCol_Header] = ImVec4(0.20f, 0.13f, 0.13f, 1.00f);
    colors[ImGuiCol_HeaderHovered] = ImVec4(0.29f, 0.17f, 0.17f, 1.00f);
    colors[ImGuiCol_HeaderActive] = ImVec4(0.38f, 0.20f, 0.20f, 1.00f);
    colors[ImGuiCol_Tab] = ImVec4(0.12f, 0.09f, 0.09f, 1.00f);
    colors[ImGuiCol_TabHovered] = ImVec4(0.29f, 0.17f, 0.17f, 1.00f);
    colors[ImGuiCol_TabActive] = ImVec4(0.20f, 0.13f, 0.13f, 1.00f);
    colors[ImGuiCol_TableHeaderBg] = ImVec4(0.17f, 0.11f, 0.11f, 1.00f);
    colors[ImGuiCol_TableBorderStrong] = ImVec4(0.26f, 0.17f, 0.17f, 1.00f);
    colors[ImGuiCol_TableBorderLight] = ImVec4(0.21f, 0.14f, 0.14f, 1.00f);
    colors[ImGuiCol_TabUnfocused] = ImVec4(0.03f, 0.03f, 0.05f, 1.00f);
    colors[ImGuiCol_TabUnfocusedActive] = ImVec4(0.08f, 0.09f, 0.14f, 1.00f);
    colors[ImGuiCol_PlotLines] = ImVec4(0.98f, 0.35f, 0.28f, 1.00f);
    colors[ImGuiCol_TextSelectedBg] = ImVec4(0.72f, 0.18f, 0.18f, 0.50f);
    colors[ImGuiCol_NavHighlight] = ImVec4(0.88f, 0.22f, 0.22f, 1.00f);
#ifdef IMGUI_HAS_DOCK
    colors[ImGuiCol_DockingPreview] = ImVec4(0.88f, 0.22f, 0.22f, 0.40f);
    colors[ImGuiCol_DockingEmptyBg] = ImVec4(0.09f, 0.07f, 0.07f, 1.00f);
#endif
}

// -----------------------------------------------------------------------------
// 10. Rose Quartz (Moody Charcoal & Soft Blush Accent)
// -----------------------------------------------------------------------------
void SetupImGuiRoseQuartzStyle()
{
    LOG_SCOPE("::SetupImGuiRoseQuartzStyle()");
    LOG_INFO("::SetupImGuiRoseQuartzStyle(): setting theme");
    ImGuiStyle& style = ImGui::GetStyle();
    ImVec4* colors = style.Colors;
    ImGui::StyleColorsDark();

    ApplyCompactModernSizing(style, 6.0f, false);

    colors[ImGuiCol_Text] = ImVec4(0.95f, 0.91f, 0.93f, 1.00f);
    colors[ImGuiCol_TextDisabled] = ImVec4(0.54f, 0.46f, 0.50f, 1.00f);
    colors[ImGuiCol_WindowBg] = ImVec4(0.12f, 0.10f, 0.11f, 1.00f);
    colors[ImGuiCol_ChildBg] = ImVec4(0.09f, 0.08f, 0.09f, 1.00f);
    colors[ImGuiCol_PopupBg] = ImVec4(0.14f, 0.11f, 0.13f, 0.96f);
    colors[ImGuiCol_Border] = ImVec4(0.25f, 0.19f, 0.22f, 1.00f);
    colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    colors[ImGuiCol_FrameBg] = ImVec4(0.19f, 0.15f, 0.17f, 1.00f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.27f, 0.20f, 0.24f, 1.00f);
    colors[ImGuiCol_FrameBgActive] = ImVec4(0.35f, 0.25f, 0.30f, 1.00f);
    colors[ImGuiCol_TitleBg] = ImVec4(0.09f, 0.08f, 0.09f, 1.00f);
    colors[ImGuiCol_TitleBgActive] = ImVec4(0.12f, 0.10f, 0.11f, 1.00f);
    colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.09f, 0.08f, 0.09f, 1.00f);
    colors[ImGuiCol_MenuBarBg] = ImVec4(0.10f, 0.09f, 0.10f, 1.00f);
    colors[ImGuiCol_ScrollbarBg] = ImVec4(0.09f, 0.08f, 0.09f, 1.00f);
    colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.25f, 0.19f, 0.22f, 1.00f);
    colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.35f, 0.25f, 0.30f, 1.00f);
    colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.46f, 0.32f, 0.39f, 1.00f);
    colors[ImGuiCol_CheckMark] = ImVec4(0.95f, 0.55f, 0.68f, 1.00f);
    colors[ImGuiCol_SliderGrab] = ImVec4(0.95f, 0.55f, 0.68f, 1.00f);
    colors[ImGuiCol_SliderGrabActive] = ImVec4(0.99f, 0.68f, 0.78f, 1.00f);
    colors[ImGuiCol_Button] = ImVec4(0.19f, 0.15f, 0.17f, 1.00f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.85f, 0.42f, 0.56f, 1.00f);
    colors[ImGuiCol_ButtonActive] = ImVec4(0.70f, 0.33f, 0.45f, 1.00f);
    colors[ImGuiCol_Header] = ImVec4(0.19f, 0.15f, 0.17f, 1.00f);
    colors[ImGuiCol_HeaderHovered] = ImVec4(0.27f, 0.20f, 0.24f, 1.00f);
    colors[ImGuiCol_HeaderActive] = ImVec4(0.35f, 0.25f, 0.30f, 1.00f);
    colors[ImGuiCol_Tab] = ImVec4(0.12f, 0.10f, 0.11f, 1.00f);
    colors[ImGuiCol_TabHovered] = ImVec4(0.27f, 0.20f, 0.24f, 1.00f);
    colors[ImGuiCol_TabActive] = ImVec4(0.19f, 0.15f, 0.17f, 1.00f);
    colors[ImGuiCol_TableHeaderBg] = ImVec4(0.16f, 0.13f, 0.15f, 1.00f);
    colors[ImGuiCol_TableBorderStrong] = ImVec4(0.25f, 0.19f, 0.22f, 1.00f);
    colors[ImGuiCol_TableBorderLight] = ImVec4(0.20f, 0.15f, 0.18f, 1.00f);
    colors[ImGuiCol_TabUnfocused] = ImVec4(0.03f, 0.03f, 0.05f, 1.00f);
    colors[ImGuiCol_TabUnfocusedActive] = ImVec4(0.08f, 0.09f, 0.14f, 1.00f);
    colors[ImGuiCol_PlotLines] = ImVec4(0.95f, 0.55f, 0.68f, 1.00f);
    colors[ImGuiCol_TextSelectedBg] = ImVec4(0.85f, 0.42f, 0.56f, 0.50f);
    colors[ImGuiCol_NavHighlight] = ImVec4(0.95f, 0.55f, 0.68f, 1.00f);
#ifdef IMGUI_HAS_DOCK
    colors[ImGuiCol_DockingPreview] = ImVec4(0.95f, 0.55f, 0.68f, 0.40f);
    colors[ImGuiCol_DockingEmptyBg] = ImVec4(0.09f, 0.08f, 0.09f, 1.00f);
#endif
}

// -----------------------------------------------------------------------------
// 11. Cyberpunk (Pitch Black, High-Contrast Neon Yellow & Cyan)
// -----------------------------------------------------------------------------
void SetupImGuiCyberpunkStyle()
{
    LOG_SCOPE("::SetupImGuiCyberpunkStyle()");
    LOG_INFO("::SetupImGuiCyberpunkStyle(): setting theme");
    ImGuiStyle& style = ImGui::GetStyle();
    ImVec4* colors = style.Colors;
    ImGui::StyleColorsDark();

    ApplyCompactModernSizing(style, 0.0f, true); // Sharp 0.0f edges for hard-surface sci-fi look

    // Main Text & Backgrounds
    colors[ImGuiCol_Text] = ImVec4(0.92f, 0.96f, 0.98f, 1.00f); // High-contrast crisp cyan-white
    colors[ImGuiCol_TextDisabled] = ImVec4(0.35f, 0.40f, 0.48f, 1.00f);
    colors[ImGuiCol_WindowBg] = ImVec4(0.04f, 0.04f, 0.07f, 1.00f); // Void midnight
    colors[ImGuiCol_ChildBg] = ImVec4(0.02f, 0.02f, 0.04f, 1.00f);
    colors[ImGuiCol_PopupBg] = ImVec4(0.06f, 0.06f, 0.09f, 0.98f);

    // Glowing Neon Borders
    colors[ImGuiCol_Border] = ImVec4(0.00f, 0.94f, 1.00f, 0.40f); // Electric Cyan (subtle idle glow)
    colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);

    // Frame Controls (Inputs, Checkboxes, Combo Boxes)
    colors[ImGuiCol_FrameBg] = ImVec4(0.08f, 0.09f, 0.14f, 1.00f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.95f, 0.00f, 0.45f, 0.35f); // Neon Magenta glow
    colors[ImGuiCol_FrameBgActive] = ImVec4(0.00f, 0.94f, 1.00f, 0.35f); // Electric Cyan glow

    // Title Bars
    colors[ImGuiCol_TitleBg] = ImVec4(0.03f, 0.03f, 0.06f, 1.00f);
    colors[ImGuiCol_TitleBgActive] = ImVec4(0.35f, 0.02f, 0.18f, 1.00f); // Deep Magenta accent
    colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.02f, 0.02f, 0.04f, 0.75f);
    colors[ImGuiCol_MenuBarBg] = ImVec4(0.05f, 0.05f, 0.08f, 1.00f);

    // Scrollbars & Sliders
    colors[ImGuiCol_ScrollbarBg] = ImVec4(0.02f, 0.02f, 0.04f, 1.00f);
    colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.00f, 0.94f, 1.00f, 0.60f); // Electric Cyan grab
    colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.95f, 0.00f, 0.45f, 0.80f); // Hot Pink hover
    colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.98f, 0.90f, 0.00f, 1.00f); // Warning Yellow active
    colors[ImGuiCol_CheckMark] = ImVec4(0.00f, 0.94f, 1.00f, 1.00f);
    colors[ImGuiCol_SliderGrab] = ImVec4(0.98f, 0.90f, 0.00f, 1.00f); // Electric Yellow
    colors[ImGuiCol_SliderGrabActive] = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);

    // Buttons & Interactive Elements
    colors[ImGuiCol_Button] = ImVec4(0.09f, 0.11f, 0.16f, 1.00f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.95f, 0.00f, 0.45f, 1.00f); // Hot Magenta hover
    colors[ImGuiCol_ButtonActive] = ImVec4(0.00f, 0.94f, 1.00f, 1.00f); // Electric Cyan active

    // Headers & Tree Nodes
    colors[ImGuiCol_Header] = ImVec4(0.12f, 0.14f, 0.22f, 1.00f);
    colors[ImGuiCol_HeaderHovered] = ImVec4(0.95f, 0.00f, 0.45f, 0.80f);
    colors[ImGuiCol_HeaderActive] = ImVec4(0.00f, 0.94f, 1.00f, 0.80f);

    // Tabs
    colors[ImGuiCol_Tab] = ImVec4(0.06f, 0.07f, 0.11f, 1.00f);
    colors[ImGuiCol_TabHovered] = ImVec4(0.95f, 0.00f, 0.45f, 0.80f);
    colors[ImGuiCol_TabActive] = ImVec4(0.18f, 0.04f, 0.12f, 1.00f);
    colors[ImGuiCol_TabUnfocused] = ImVec4(0.03f, 0.03f, 0.05f, 1.00f);
    colors[ImGuiCol_TabUnfocusedActive] = ImVec4(0.08f, 0.09f, 0.14f, 1.00f);

    // Tables & Data Grids
    colors[ImGuiCol_TableHeaderBg] = ImVec4(0.08f, 0.09f, 0.15f, 1.00f);
    colors[ImGuiCol_TableBorderStrong] =
        ImVec4(0.00f, 0.94f, 1.00f, 0.50f); // Electric Cyan outer grid
    colors[ImGuiCol_TableBorderLight] = ImVec4(0.00f, 0.94f, 1.00f, 0.20f); // Subtle inner grid lines
    colors[ImGuiCol_TableRowBg] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    colors[ImGuiCol_TableRowBgAlt] = ImVec4(0.00f, 0.94f, 1.00f, 0.03f); // Faint cyan alternating tint

    // Selections & Highlights
    colors[ImGuiCol_PlotLines] = ImVec4(0.00f, 0.94f, 1.00f, 1.00f);
    colors[ImGuiCol_TextSelectedBg] = ImVec4(0.95f, 0.00f, 0.45f, 0.40f);
    colors[ImGuiCol_NavHighlight] = ImVec4(0.00f, 0.94f, 1.00f, 1.00f);

#ifdef IMGUI_HAS_DOCK
    colors[ImGuiCol_DockingPreview] = ImVec4(0.95f, 0.00f, 0.45f, 0.40f);
    colors[ImGuiCol_DockingEmptyBg] = ImVec4(0.02f, 0.02f, 0.04f, 1.00f);
#endif
}

void SetupMidnightOceanStyle()
{
    LOG_SCOPE("::SetupMidnightOceanStyle()");
    LOG_INFO("::SetupMidnightOceanStyle(): setting theme");
    ImGuiStyle& style = ImGui::GetStyle();
    ImVec4* colors = style.Colors;
    ImGui::StyleColorsDark();
    ApplyCompactModernSizing(style, 5.0f, false);

    colors[ImGuiCol_Text] = ImVec4(0.82f, 0.92f, 0.96f, 1.00f);
    colors[ImGuiCol_TextDisabled] = ImVec4(0.39f, 0.50f, 0.57f, 1.00f);
    colors[ImGuiCol_WindowBg] = ImVec4(0.025f, 0.055f, 0.085f, 1.00f);
    colors[ImGuiCol_ChildBg] = ImVec4(0.035f, 0.075f, 0.115f, 1.00f);
    colors[ImGuiCol_PopupBg] = ImVec4(0.035f, 0.075f, 0.115f, 0.96f);
    colors[ImGuiCol_Border] = ImVec4(0.12f, 0.32f, 0.42f, 1.00f);
    colors[ImGuiCol_FrameBg] = ImVec4(0.055f, 0.13f, 0.18f, 1.00f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.08f, 0.24f, 0.31f, 1.00f);
    colors[ImGuiCol_FrameBgActive] = ImVec4(0.10f, 0.32f, 0.40f, 1.00f);
    colors[ImGuiCol_TitleBg] = ImVec4(0.02f, 0.045f, 0.075f, 1.00f);
    colors[ImGuiCol_TitleBgActive] = ImVec4(0.045f, 0.13f, 0.18f, 1.00f);
    colors[ImGuiCol_MenuBarBg] = ImVec4(0.035f, 0.075f, 0.115f, 1.00f);
    colors[ImGuiCol_CheckMark] = ImVec4(0.20f, 0.78f, 0.78f, 1.00f);
    colors[ImGuiCol_SliderGrab] = ImVec4(0.20f, 0.78f, 0.78f, 1.00f);
    colors[ImGuiCol_SliderGrabActive] = ImVec4(0.35f, 0.92f, 0.88f, 1.00f);
    colors[ImGuiCol_Button] = ImVec4(0.055f, 0.13f, 0.18f, 1.00f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.10f, 0.32f, 0.40f, 1.00f);
    colors[ImGuiCol_ButtonActive] = ImVec4(0.08f, 0.24f, 0.31f, 1.00f);
    colors[ImGuiCol_Header] = ImVec4(0.055f, 0.13f, 0.18f, 1.00f);
    colors[ImGuiCol_HeaderHovered] = ImVec4(0.10f, 0.32f, 0.40f, 1.00f);
    colors[ImGuiCol_HeaderActive] = ImVec4(0.08f, 0.24f, 0.31f, 1.00f);
    colors[ImGuiCol_Tab] = ImVec4(0.035f, 0.075f, 0.115f, 1.00f);
    colors[ImGuiCol_TabHovered] = ImVec4(0.10f, 0.32f, 0.40f, 1.00f);
    colors[ImGuiCol_TabActive] = ImVec4(0.055f, 0.13f, 0.18f, 1.00f);
    colors[ImGuiCol_PlotLines] = ImVec4(0.20f, 0.78f, 0.78f, 1.00f);
    colors[ImGuiCol_NavHighlight] = ImVec4(0.20f, 0.78f, 0.78f, 1.00f);
}

void SetupSolarFlareStyle()
{
    LOG_SCOPE("::SetupSolarFlareStyle()");
    LOG_INFO("::SetupSolarFlareStyle(): setting theme");
    ImGuiStyle& style = ImGui::GetStyle();
    ImVec4* colors = style.Colors;
    ImGui::StyleColorsDark();
    ApplyCompactModernSizing(style, 4.0f, true);

    colors[ImGuiCol_Text] = ImVec4(1.00f, 0.96f, 0.88f, 1.00f);
    colors[ImGuiCol_TextDisabled] = ImVec4(0.55f, 0.47f, 0.39f, 1.00f);
    colors[ImGuiCol_WindowBg] = ImVec4(0.075f, 0.055f, 0.045f, 1.00f);
    colors[ImGuiCol_ChildBg] = ImVec4(0.10f, 0.065f, 0.04f, 1.00f);
    colors[ImGuiCol_PopupBg] = ImVec4(0.12f, 0.08f, 0.055f, 0.96f);
    colors[ImGuiCol_Border] = ImVec4(0.43f, 0.25f, 0.12f, 1.00f);
    colors[ImGuiCol_FrameBg] = ImVec4(0.18f, 0.11f, 0.065f, 1.00f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.36f, 0.19f, 0.075f, 1.00f);
    colors[ImGuiCol_FrameBgActive] = ImVec4(0.50f, 0.25f, 0.075f, 1.00f);
    colors[ImGuiCol_TitleBg] = ImVec4(0.06f, 0.04f, 0.035f, 1.00f);
    colors[ImGuiCol_TitleBgActive] = ImVec4(0.20f, 0.09f, 0.035f, 1.00f);
    colors[ImGuiCol_MenuBarBg] = ImVec4(0.10f, 0.065f, 0.04f, 1.00f);
    colors[ImGuiCol_CheckMark] = ImVec4(1.00f, 0.62f, 0.12f, 1.00f);
    colors[ImGuiCol_SliderGrab] = ImVec4(1.00f, 0.62f, 0.12f, 1.00f);
    colors[ImGuiCol_SliderGrabActive] = ImVec4(1.00f, 0.82f, 0.25f, 1.00f);
    colors[ImGuiCol_Button] = ImVec4(0.18f, 0.11f, 0.065f, 1.00f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.78f, 0.32f, 0.08f, 1.00f);
    colors[ImGuiCol_ButtonActive] = ImVec4(0.55f, 0.20f, 0.055f, 1.00f);
    colors[ImGuiCol_Header] = ImVec4(0.18f, 0.11f, 0.065f, 1.00f);
    colors[ImGuiCol_HeaderHovered] = ImVec4(0.50f, 0.25f, 0.075f, 1.00f);
    colors[ImGuiCol_HeaderActive] = ImVec4(0.36f, 0.19f, 0.075f, 1.00f);
    colors[ImGuiCol_Tab] = ImVec4(0.10f, 0.065f, 0.04f, 1.00f);
    colors[ImGuiCol_TabHovered] = ImVec4(0.78f, 0.32f, 0.08f, 1.00f);
    colors[ImGuiCol_TabActive] = ImVec4(0.18f, 0.11f, 0.065f, 1.00f);
    colors[ImGuiCol_PlotLines] = ImVec4(1.00f, 0.62f, 0.12f, 1.00f);
    colors[ImGuiCol_NavHighlight] = ImVec4(1.00f, 0.62f, 0.12f, 1.00f);
}

void SetupBeaverStyle()
{
    LOG_SCOPE("::SetupBeaverStyle()");
    LOG_INFO("::SetupBeaverStyle(): setting theme");
    ImGuiStyle& style = ImGui::GetStyle();
    ImVec4* colors = style.Colors;
    ImGui::StyleColorsDark();
    ApplyCompactModernSizing(style, 5.0f, false);

    colors[ImGuiCol_Text] = ImVec4(0.96f, 0.93f, 0.86f, 1.00f);
    colors[ImGuiCol_TextDisabled] = ImVec4(0.52f, 0.45f, 0.38f, 1.00f);
    colors[ImGuiCol_WindowBg] = ImVec4(0.105f, 0.085f, 0.065f, 1.00f);
    colors[ImGuiCol_ChildBg] = ImVec4(0.13f, 0.105f, 0.080f, 1.00f);
    colors[ImGuiCol_PopupBg] = ImVec4(0.16f, 0.125f, 0.095f, 0.96f);
    colors[ImGuiCol_Border] = ImVec4(0.29f, 0.22f, 0.16f, 1.00f);
    colors[ImGuiCol_FrameBg] = ImVec4(0.20f, 0.155f, 0.115f, 1.00f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.31f, 0.215f, 0.145f, 1.00f);
    colors[ImGuiCol_FrameBgActive] = ImVec4(0.40f, 0.275f, 0.18f, 1.00f);
    colors[ImGuiCol_TitleBg] = ImVec4(0.085f, 0.065f, 0.050f, 1.00f);
    colors[ImGuiCol_TitleBgActive] = ImVec4(0.18f, 0.105f, 0.060f, 1.00f);
    colors[ImGuiCol_MenuBarBg] = ImVec4(0.13f, 0.105f, 0.080f, 1.00f);
    colors[ImGuiCol_CheckMark] = ImVec4(0.72f, 0.42f, 0.16f, 1.00f);
    colors[ImGuiCol_SliderGrab] = ImVec4(0.72f, 0.42f, 0.16f, 1.00f);
    colors[ImGuiCol_SliderGrabActive] = ImVec4(0.90f, 0.58f, 0.24f, 1.00f);
    colors[ImGuiCol_Button] = ImVec4(0.20f, 0.155f, 0.115f, 1.00f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.58f, 0.32f, 0.13f, 1.00f);
    colors[ImGuiCol_ButtonActive] = ImVec4(0.72f, 0.42f, 0.16f, 1.00f);
    colors[ImGuiCol_Header] = ImVec4(0.20f, 0.155f, 0.115f, 1.00f);
    colors[ImGuiCol_HeaderHovered] = ImVec4(0.31f, 0.215f, 0.145f, 1.00f);
    colors[ImGuiCol_HeaderActive] = ImVec4(0.40f, 0.275f, 0.18f, 1.00f);
    colors[ImGuiCol_Tab] = ImVec4(0.13f, 0.105f, 0.080f, 1.00f);
    colors[ImGuiCol_TabHovered] = ImVec4(0.58f, 0.32f, 0.13f, 1.00f);
    colors[ImGuiCol_TabActive] = ImVec4(0.20f, 0.155f, 0.115f, 1.00f);
    colors[ImGuiCol_PlotLines] = ImVec4(0.90f, 0.58f, 0.24f, 1.00f);
    colors[ImGuiCol_NavHighlight] = ImVec4(0.72f, 0.42f, 0.16f, 1.00f);
}

namespace {

constexpr char const* c_builtin_theme_names[] = {
    "Dark",
    "Light",
    "Warm Paper",
    "Catppuccin Latte",
    "Gruvbox Light",
    "Forest Green",
    "Cyberpunk",
    "Amethyst",
    "Sapphire",
    "AmberYellow",
    "Dracula",
    "CatppuccinMocha",
    "GruvboxHard",
    "CrimsonVesuvius",
    "RoseQuartz",
    "Midnight Ocean",
    "Solar Flare",
    "Beaver"};
constexpr std::size_t c_builtin_theme_count =
    sizeof(c_builtin_theme_names) / sizeof(c_builtin_theme_names[0]);

void ApplyBuiltinTheme(std::string_view name)
{
    if (name == "Light")
        SetupImGuiLightStyle();
    else if (name == "Warm Paper")
        SetupImGuiWarmPaperStyle();
    else if (name == "Catppuccin Latte")
        SetupImGuiCatppuccinLatteStyle();
    else if (name == "Gruvbox Light")
        SetupImGuiGruvboxLightStyle();
    else if (name == "Forest Green")
        SetupForestGreenStyle();
    else if (name == "Cyberpunk")
        SetupImGuiCyberpunkStyle();
    else if (name == "Amethyst")
        SetupImGuiAmethystStyle();
    else if (name == "Sapphire")
        SetupImGuiSapphireStyle();
    else if (name == "AmberYellow")
        SetupImGuiAmberYellowStyle();
    else if (name == "Dracula")
        SetupImGuiDraculaStyle();
    else if (name == "CatppuccinMocha")
        SetupImGuiCatppuccinMochaStyle();
    else if (name == "GruvboxHard")
        SetupImGuiGruvboxHardStyle();
    else if (name == "CrimsonVesuvius")
        SetupImGuiCrimsonVesuviusStyle();
    else if (name == "RoseQuartz")
        SetupImGuiRoseQuartzStyle();
    else if (name == "Midnight Ocean")
        SetupMidnightOceanStyle();
    else if (name == "Solar Flare")
        SetupSolarFlareStyle();
    else if (name == "Beaver")
        SetupBeaverStyle();
    else
        SetupImGuiDarkStyle();
    ImproveThemeVisibility();
}

bool IsBuiltinTheme(std::string_view name)
{
    for (auto const builtin_name : c_builtin_theme_names)
    {
        if (name == builtin_name)
            return true;
    }
    return false;
}

Graphite::Common::Utility::Theme::ThemeDefinition CurrentThemeDefinition(std::string name)
{
    Graphite::Common::Utility::Theme::ThemeDefinition theme;
    theme.name = std::move(name);
    auto& style = ImGui::GetStyle();
    theme.style = style;
    for (int i = 0; i < ImGuiCol_COUNT; ++i)
        theme.colors[static_cast<std::size_t>(i)] = style.Colors[i];
    return theme;
}

void ApplyThemeDefinition(Graphite::Common::Utility::Theme::ThemeDefinition const& theme)
{
    auto& style = ImGui::GetStyle();
    style.WindowPadding = theme.style.WindowPadding;
    style.FramePadding = theme.style.FramePadding;
    style.ItemSpacing = theme.style.ItemSpacing;
    style.ItemInnerSpacing = theme.style.ItemInnerSpacing;
    style.WindowRounding = theme.style.WindowRounding;
    style.FrameRounding = theme.style.FrameRounding;
    style.ScrollbarSize = theme.style.ScrollbarSize;
    style.FontSizeBase = theme.style.FontSizeBase;
    style.FontScaleMain = theme.style.FontScaleMain;
    style.FontScaleDpi = theme.style.FontScaleDpi;
    style.Alpha = theme.style.Alpha;
    style.DisabledAlpha = theme.style.DisabledAlpha;
    style.AntiAliasedLines = theme.style.AntiAliasedLines;
    style.AntiAliasedLinesUseTex = theme.style.AntiAliasedLinesUseTex;
    style.AntiAliasedFill = theme.style.AntiAliasedFill;
    for (int i = 0; i < ImGuiCol_COUNT; ++i)
        style.Colors[i] = theme.colors[static_cast<std::size_t>(i)];
}

bool ThemeStylesEqual(
    Graphite::Common::Utility::Theme::ThemeDefinition const& left,
    Graphite::Common::Utility::Theme::ThemeDefinition const& right)
{
    auto const& left_style = left.style;
    auto const& right_style = right.style;
    if (left_style.WindowPadding.x != right_style.WindowPadding.x ||
        left_style.WindowPadding.y != right_style.WindowPadding.y ||
        left_style.FramePadding.x != right_style.FramePadding.x ||
        left_style.FramePadding.y != right_style.FramePadding.y ||
        left_style.ItemSpacing.x != right_style.ItemSpacing.x ||
        left_style.ItemSpacing.y != right_style.ItemSpacing.y ||
        left_style.ItemInnerSpacing.x != right_style.ItemInnerSpacing.x ||
        left_style.ItemInnerSpacing.y != right_style.ItemInnerSpacing.y ||
        left_style.WindowRounding != right_style.WindowRounding ||
        left_style.FrameRounding != right_style.FrameRounding ||
        left_style.ScrollbarSize != right_style.ScrollbarSize ||
        left_style.FontSizeBase != right_style.FontSizeBase ||
        left_style.FontScaleMain != right_style.FontScaleMain ||
        left_style.FontScaleDpi != right_style.FontScaleDpi || left_style.Alpha != right_style.Alpha ||
        left_style.DisabledAlpha != right_style.DisabledAlpha ||
        left_style.AntiAliasedLines != right_style.AntiAliasedLines ||
        left_style.AntiAliasedLinesUseTex != right_style.AntiAliasedLinesUseTex ||
        left_style.AntiAliasedFill != right_style.AntiAliasedFill)
        return false;

    for (int i = 0; i < ImGuiCol_COUNT; ++i)
    {
        if (left.colors[static_cast<std::size_t>(i)].x != right.colors[static_cast<std::size_t>(i)].x ||
            left.colors[static_cast<std::size_t>(i)].y != right.colors[static_cast<std::size_t>(i)].y ||
            left.colors[static_cast<std::size_t>(i)].z != right.colors[static_cast<std::size_t>(i)].z ||
            left.colors[static_cast<std::size_t>(i)].w != right.colors[static_cast<std::size_t>(i)].w)
            return false;
    }
    return true;
}

std::string UniqueThemeName(
    std::string base_name,
    std::vector<Graphite::Common::Utility::Theme::ThemeDefinition> const& themes)
{
    auto exists = [&themes](std::string const& name) {
        if (IsBuiltinTheme(name))
            return true;
        return std::ranges::any_of(themes, [&name](auto const& theme) { return theme.name == name; });
    };

    if (!exists(base_name))
        return base_name;
    for (int suffix = 2;; ++suffix)
    {
        auto candidate = base_name + " " + std::to_string(suffix);
        if (!exists(candidate))
            return candidate;
    }
}

int ResponsiveColumnCount(float minimum_cell_width)
{
    auto const available_width = ImGui::GetContentRegionAvail().x;
    auto const spacing = ImGui::GetStyle().ItemSpacing.x;
    auto const columns =
        static_cast<int>((available_width + spacing) / (minimum_cell_width + spacing));
    return std::clamp(columns, 1, 4);
}

void RenderThemeColorGroup(ImGuiStyle& style, char const* group_name, int const first_color, int const last_color)
{
    ImGui::SeparatorText(group_name);

    auto const columns = ResponsiveColumnCount(190.0f);
    if (!ImGui::BeginTable(
            group_name, columns, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_NoHostExtendX))
        return;

    for (int i = first_color; i < last_color; ++i)
    {
        ImGui::TableNextColumn();
        ImGui::PushID(i);

        ImGui::BeginGroup();
        if (ImGui::ColorButton(
                "##theme_color",
                style.Colors[i],
                ImGuiColorEditFlags_NoTooltip | ImGuiColorEditFlags_NoInputs))
        {
            ImGui::OpenPopup("##theme_color_popup");
        }

        ImGui::SameLine();
        ImGui::TextWrapped("%s", ImGui::GetStyleColorName(i));
        ImGui::EndGroup();

        ImGuiStyle const& theme_style = ImGui::GetStyle();
        float const picker_width = ImGui::GetFrameHeight() * 12.0f;
        float const popup_width = picker_width + theme_style.WindowPadding.x * 2.0f;
        ImGui::SetNextWindowSizeConstraints(
            ImVec2(popup_width, 0.0f),
            ImVec2(std::numeric_limits<float>::max(), std::numeric_limits<float>::max()));
        if (ImGui::BeginPopup("##theme_color_popup"))
        {
            ImGui::SetNextItemWidth(-FLT_MIN);
            ImGui::ColorPicker4(
                "##theme_color_picker",
                &style.Colors[i].x,
                ImGuiColorEditFlags_NoSidePreview | ImGuiColorEditFlags_AlphaBar);
            ImGui::EndPopup();
        }

        ImGui::PopID();
    }

    ImGui::EndTable();
}

bool RenderSteppedFloat(
    char const* id,
    char const* label,
    float* value,
    float step,
    float minimum,
    float maximum,
    char const* format = "%.1f")
{
    bool modified = false;
    ImGui::PushID(id);
    ImVec2 const step_button_size(ImGui::GetFrameHeight(), ImGui::GetFrameHeight());
    ImGui::SetNextItemWidth(56.0f);
    if (ImGui::InputFloat("##value", value, 0.0f, 0.0f, format))
        modified = true;
    ImGui::SameLine();
    if (ImGui::Button("+##plus", step_button_size))
    {
        *value = std::clamp(*value + step, minimum, maximum);
        modified = true;
    }
    ImGui::SameLine();
    if (ImGui::Button("-##minus", step_button_size))
    {
        *value = std::clamp(*value - step, minimum, maximum);
        modified = true;
    }
    ImGui::SameLine();
    ImGui::TextUnformatted(label);
    *value = std::clamp(*value, minimum, maximum);
    ImGui::PopID();
    return modified;
}

bool RenderSteppedFloat2(char const* id, ImVec2* value, float step, float minimum, float maximum)
{
    bool modified = false;
    ImGui::PushID(id);

    auto render_component = [&](char const* id_component, char const* label, float* component) {
        ImGui::PushID(id_component);
        ImVec2 const step_button_size(ImGui::GetFrameHeight(), ImGui::GetFrameHeight());
        ImGui::SetNextItemWidth(56.0f);
        if (ImGui::InputFloat("##value", component, 0.0f, 0.0f, "%.1f"))
            modified = true;
        ImGui::SameLine();
        if (ImGui::Button("+##plus", step_button_size))
        {
            *component = std::clamp(*component + step, minimum, maximum);
            modified = true;
        }
        ImGui::SameLine();
        if (ImGui::Button("-##minus", step_button_size))
        {
            *component = std::clamp(*component - step, minimum, maximum);
            modified = true;
        }
        ImGui::SameLine();
        ImGui::TextUnformatted(label);
        ImGui::PopID();
    };

    render_component("X", "X", &value->x);
    render_component("Y", "Y", &value->y);
    value->x = std::clamp(value->x, minimum, maximum);
    value->y = std::clamp(value->y, minimum, maximum);
    ImGui::PopID();
    return modified;
}

} // namespace

void LoadSelectedTheme(std::filesystem::path const& theme_path)
{
    auto const saved_name = Graphite::Common::Utility::Theme::LoadThemeNameFromJson(theme_path);
    if (saved_name && IsBuiltinTheme(*saved_name))
        ApplyBuiltinTheme(*saved_name);
    else if (!Graphite::Common::Utility::Theme::LoadThemeFromJson(theme_path))
        SetupImGuiDarkStyle();
}

void RenderTheme(std::filesystem::path const& theme_path)
{
    LOG_SCOPE("::RenderTheme()");
    static std::string selected_theme{"Dark"};
    static std::vector<Graphite::Common::Utility::Theme::ThemeDefinition> custom_themes;
    static bool initializedFromDisk{false};
    static bool baseline_initialized{false};
    static Graphite::Common::Utility::Theme::ThemeDefinition baseline_theme;
    static char custom_name_buffer[128]{};
    auto const custom_themes_path = theme_path.parent_path() / "custom_themes.json";

    if (!initializedFromDisk)
    {
        initializedFromDisk = true;
        custom_themes = Graphite::Common::Utility::Theme::LoadThemeCollection(custom_themes_path);
        if (auto const saved_name = Graphite::Common::Utility::Theme::LoadThemeNameFromJson(theme_path))
            selected_theme = *saved_name;
        std::snprintf(custom_name_buffer, sizeof(custom_name_buffer), "%s", selected_theme.c_str());
        baseline_theme = CurrentThemeDefinition(selected_theme);
        baseline_initialized = true;
    }

    auto find_custom =
        [](std::vector<Graphite::Common::Utility::Theme::ThemeDefinition>& themes,
           std::string const& name) -> Graphite::Common::Utility::Theme::ThemeDefinition* {
        for (auto& theme : themes)
        {
            if (theme.name == name)
                return &theme;
        }
        return nullptr;
    };

    std::vector<std::string> theme_names;
    theme_names.reserve(c_builtin_theme_count + custom_themes.size());
    for (auto const builtin_name : c_builtin_theme_names)
        theme_names.emplace_back(builtin_name);
    for (auto const& theme : custom_themes)
        theme_names.push_back(theme.name);

    std::vector<char const*> theme_name_pointers;
    theme_name_pointers.reserve(theme_names.size());
    for (auto const& name : theme_names)
        theme_name_pointers.push_back(name.c_str());

    int current_index = 0;
    for (std::size_t i = 0; i < theme_names.size(); ++i)
    {
        if (theme_names[static_cast<std::size_t>(i)] == selected_theme)
        {
            current_index = static_cast<int>(i);
            break;
        }
    }

    ImGui::TextUnformatted("Theme");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(ImGui::CalcTextSize("Darkest possible theme name").x);
    if (ImGui::Combo(
            "##theme",
            &current_index,
            theme_name_pointers.data(),
            static_cast<int>(theme_name_pointers.size())))
    {
        selected_theme = theme_names[static_cast<std::size_t>(current_index)];
        if (IsBuiltinTheme(selected_theme))
            ApplyBuiltinTheme(selected_theme);
        else if (auto const custom_theme = find_custom(custom_themes, selected_theme))
            ApplyThemeDefinition(*custom_theme);
        std::snprintf(custom_name_buffer, sizeof(custom_name_buffer), "%s", selected_theme.c_str());
        Graphite::Common::Utility::Theme::SaveThemeToJson(theme_path, selected_theme);
        baseline_theme = CurrentThemeDefinition(selected_theme);
        baseline_initialized = true;
    }

    auto* selected_custom = find_custom(custom_themes, selected_theme);
    if (selected_custom)
    {
        ImGui::SameLine();
        ImGui::TextUnformatted("Name");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(140.0f);
        if (ImGui::InputText("##theme_name", custom_name_buffer, sizeof(custom_name_buffer)) &&
            custom_name_buffer[0] != '\0')
        {
            auto renamed = UniqueThemeName(custom_name_buffer, custom_themes);
            if (renamed != selected_custom->name)
            {
                selected_custom->name = renamed;
                selected_theme = renamed;
                std::snprintf(
                    custom_name_buffer, sizeof(custom_name_buffer), "%s", selected_theme.c_str());
                Graphite::Common::Utility::Theme::SaveThemeCollection(
                    custom_themes_path, custom_themes);
                Graphite::Common::Utility::Theme::SaveThemeToJson(theme_path, selected_theme);
            }
        }
    }

    ImGui::SameLine();
    if (ImGui::Button("Copy"))
    {
        auto copy = CurrentThemeDefinition(UniqueThemeName(selected_theme + " Copy", custom_themes));
        custom_themes.push_back(copy);
        selected_theme = copy.name;
        std::snprintf(custom_name_buffer, sizeof(custom_name_buffer), "%s", selected_theme.c_str());
        Graphite::Common::Utility::Theme::SaveThemeCollection(custom_themes_path, custom_themes);
        Graphite::Common::Utility::Theme::SaveThemeToJson(theme_path, selected_theme);
        baseline_theme = copy;
        baseline_initialized = true;
    }

    selected_custom = find_custom(custom_themes, selected_theme);
    if (selected_custom)
    {
        ImGui::SameLine();
        if (ImGui::Button("Save"))
        {
            *selected_custom = CurrentThemeDefinition(selected_theme);
            Graphite::Common::Utility::Theme::SaveThemeCollection(custom_themes_path, custom_themes);
            Graphite::Common::Utility::Theme::SaveThemeToJson(theme_path, selected_theme);
            baseline_theme = *selected_custom;
            baseline_initialized = true;
        }
    }
    if (selected_custom)
    {
        ImGui::SameLine();
        if (ImGui::Button("Delete"))
        {
            for (auto it = custom_themes.begin(); it != custom_themes.end();)
            {
                if (it->name == selected_theme)
                    it = custom_themes.erase(it);
                else
                    ++it;
            }
            selected_theme = "Dark";
            ApplyBuiltinTheme(selected_theme);
            std::snprintf(
                custom_name_buffer, sizeof(custom_name_buffer), "%s", selected_theme.c_str());
            Graphite::Common::Utility::Theme::SaveThemeCollection(custom_themes_path, custom_themes);
            Graphite::Common::Utility::Theme::SaveThemeToJson(theme_path, selected_theme);
        }
    }

    ImGui::SeparatorText("Theme Style");

    auto& style = ImGui::GetStyle();
    auto constexpr theme_style_names = std::array{"Dark", "Light"};
    int theme_style_index = style.Colors[ImGuiCol_WindowBg].x + style.Colors[ImGuiCol_WindowBg].y +
                                        style.Colors[ImGuiCol_WindowBg].z >
                                    1.5f
                                ? 1
                                : 0;

    ImGui::TextUnformatted("Style");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(100.0f);
    if (ImGui::Combo(
            "##theme_style",
            &theme_style_index,
            theme_style_names.data(),
            static_cast<int>(theme_style_names.size())))
    {
        if (theme_style_index == 1)
            ImGui::StyleColorsLight();
        else
            ImGui::StyleColorsDark();
    }

    ImGui::SeparatorText("Sizes");

    auto const size_columns = ResponsiveColumnCount(190.0f);
    if (ImGui::BeginTable(
            "ThemeSizeControls",
            size_columns,
            ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_NoHostExtendX))
    {
        ImGui::TableNextColumn();
        ImGui::TextUnformatted("Window Padding");
        ImGui::TextUnformatted(" ");
        RenderSteppedFloat2("WindowPadding", &style.WindowPadding, 1.0f, 0.0f, 20.0f);

        ImGui::TableNextColumn();
        ImGui::TextUnformatted("Frame Padding");
        ImGui::TextUnformatted(" ");
        RenderSteppedFloat2("FramePadding", &style.FramePadding, 1.0f, 0.0f, 20.0f);

        ImGui::TableNextColumn();
        ImGui::TextUnformatted("Item Spacing");
        ImGui::TextUnformatted(" ");
        RenderSteppedFloat2("ItemSpacing", &style.ItemSpacing, 1.0f, 0.0f, 20.0f);

        ImGui::TableNextColumn();
        ImGui::TextUnformatted("Inner Spacing");
        ImGui::TextUnformatted(" ");
        RenderSteppedFloat2("ItemInnerSpacing", &style.ItemInnerSpacing, 1.0f, 0.0f, 20.0f);

        ImGui::TableNextColumn();
        RenderSteppedFloat("WindowRounding", "Rounding", &style.WindowRounding, 0.5f, 0.0f, 12.0f);

        ImGui::TableNextColumn();
        RenderSteppedFloat("FrameRounding", "Frame Rounding", &style.FrameRounding, 0.5f, 0.0f, 12.0f);

        ImGui::TableNextColumn();
        RenderSteppedFloat("ScrollbarSize", "Scrollbar Size", &style.ScrollbarSize, 1.0f, 1.0f, 30.0f);

        ImGui::EndTable();
    }

    ImGui::SeparatorText("Colors");
    RenderThemeColorGroup(style, "Text", ImGuiCol_Text, ImGuiCol_TextDisabled + 1);
    RenderThemeColorGroup(style, "Surfaces", ImGuiCol_WindowBg, ImGuiCol_TitleBgCollapsed + 1);
    RenderThemeColorGroup(style, "Frames", ImGuiCol_FrameBg, ImGuiCol_FrameBgActive + 1);
    RenderThemeColorGroup(style, "Controls", ImGuiCol_CheckMark, ImGuiCol_InputTextCursor + 1);
    RenderThemeColorGroup(style, "Tabs", ImGuiCol_TabHovered, ImGuiCol_DockingEmptyBg + 1);
    RenderThemeColorGroup(style, "Plots and Tables", ImGuiCol_PlotLines, ImGuiCol_TableRowBgAlt + 1);
    RenderThemeColorGroup(style, "Text and Navigation", ImGuiCol_TextLink, ImGuiCol_COUNT);

    ImGui::SeparatorText("Fonts");
    RenderSteppedFloat("FontSizeBase", "Font Size Base", &style.FontSizeBase, 1.0f, 5.0f, 100.0f);
    RenderSteppedFloat(
        "FontScaleMain", "Font Scale Main", &style.FontScaleMain, 0.05f, 0.5f, 4.0f, "%.3f");
    RenderSteppedFloat(
        "FontScaleDpi", "Font Scale Dpi", &style.FontScaleDpi, 0.05f, 0.5f, 4.0f, "%.3f");

    ImGui::SeparatorText("Rendering");
    ImGui::Checkbox("Anti-aliased lines", &style.AntiAliasedLines);
    ImGui::Checkbox("Anti-aliased lines use texture", &style.AntiAliasedLinesUseTex);
    ImGui::Checkbox("Anti-aliased fill", &style.AntiAliasedFill);
    RenderSteppedFloat("GlobalAlpha", "Global Alpha", &style.Alpha, 0.05f, 0.20f, 1.0f, "%.2f");
    RenderSteppedFloat(
        "DisabledAlpha", "Disabled Alpha", &style.DisabledAlpha, 0.05f, 0.0f, 1.0f, "%.2f");

    if (baseline_initialized && IsBuiltinTheme(selected_theme))
    {
        auto const current_theme = CurrentThemeDefinition(selected_theme);
        if (!ThemeStylesEqual(baseline_theme, current_theme))
        {
            auto modified =
                CurrentThemeDefinition(UniqueThemeName(selected_theme + " Copy", custom_themes));
            custom_themes.push_back(modified);
            selected_theme = modified.name;
            std::snprintf(
                custom_name_buffer, sizeof(custom_name_buffer), "%s", selected_theme.c_str());
            Graphite::Common::Utility::Theme::SaveThemeCollection(custom_themes_path, custom_themes);
            Graphite::Common::Utility::Theme::SaveThemeToJson(theme_path, selected_theme);
            baseline_theme = modified;
        }
    }
}

} // namespace Beaver::Application::Views::Modules::SettingsView
