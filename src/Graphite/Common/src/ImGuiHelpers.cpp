/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file ImGuiHelpers.cpp
/// @author Alexandru Delegeanu
/// @version 0.5
/// @brief Implementation of @see Graphite/Common/UI/ImGuiHelpers.hpp
///

#include <algorithm>
#include <array>
#include <cmath>

#include "Graphite/Common/UI/ImGuiHelpers.hpp"

namespace Graphite::Common::UI {

namespace {

ImVec4 Blend(ImVec4 const foreground, ImVec4 const background)
{
    float const alpha = foreground.w;
    return {
        foreground.x * alpha + background.x * (1.0f - alpha),
        foreground.y * alpha + background.y * (1.0f - alpha),
        foreground.z * alpha + background.z * (1.0f - alpha),
        1.0f};
}

float RelativeLuminance(ImVec4 const color)
{
    auto const linearize = [](float component) {
        return component <= 0.04045f
                   ? component / 12.92f
                   : std::pow((component + 0.055f) / 1.055f, 2.4f);
    };
    return 0.2126f * linearize(color.x) + 0.7152f * linearize(color.y) +
           0.0722f * linearize(color.z);
}

float ContrastRatio(ImVec4 const lhs, ImVec4 const rhs)
{
    auto const lhs_luminance = RelativeLuminance(lhs);
    auto const rhs_luminance = RelativeLuminance(rhs);
    return (std::max(lhs_luminance, rhs_luminance) + 0.05f) /
           (std::min(lhs_luminance, rhs_luminance) + 0.05f);
}

} // namespace

ImVec4 GetReadableTextColor(ImVec4 text_color, ImVec4 row_background)
{
    auto const& style = ImGui::GetStyle();
    auto const surface = style.Colors[ImGuiCol_WindowBg];
    if (RelativeLuminance(style.Colors[ImGuiCol_Text]) >= RelativeLuminance(surface))
    {
        return text_color;
    }

    auto const background = Blend(row_background, surface);
    static constexpr float target_contrast = 4.5f;
    if (ContrastRatio(Blend(text_color, background), background) >= target_contrast)
    {
        return text_color;
    }

    static constexpr std::array darkening_factors{
        0.9f, 0.8f, 0.7f, 0.6f, 0.5f, 0.4f, 0.3f, 0.2f, 0.1f};
    for (auto const factor : darkening_factors)
    {
        auto adjusted = ImVec4(
            text_color.x * factor,
            text_color.y * factor,
            text_color.z * factor,
            text_color.w);
        if (ContrastRatio(Blend(adjusted, background), background) >= target_contrast)
        {
            return adjusted;
        }
    }

    return style.Colors[ImGuiCol_Text];
}

void VerticalSeparator(float height, float thickness, float reserved_width)
{
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    float frame_height = ImGui::GetFrameHeight();

    // height of the line
    if (height <= 0.0f)
        height = frame_height * 0.7f;

    ImVec2 pos = ImGui::GetCursorScreenPos();

    // horizontal center inside reserved space
    float x_center = pos.x + reserved_width * 0.5f;
    float y_start = pos.y + (frame_height - height) * 0.5f;

    ImU32 color = ImGui::GetColorU32(ImGuiCol_Separator);

    draw_list->AddLine(ImVec2(x_center, y_start), ImVec2(x_center, y_start + height), color, thickness);

    // reserve the width for layout
    ImGui::Dummy(ImVec2(reserved_width, frame_height));
    ImGui::SameLine();
}

void ProgressBar(float const current_percent, float const width, const char* const overlay)
{
    auto const percent = std::clamp(current_percent, 0.0f, 100.0f);
    auto const fraction = percent / 100.0f;

    char default_overlay_buf[32];
    if (!overlay)
    {
        std::snprintf(
            default_overlay_buf, sizeof(default_overlay_buf), "%.1f%%", static_cast<double>(percent));
    }
    const char* const text_to_render = overlay ? overlay : default_overlay_buf;

    // 1. Render progress bar frame
    ImGui::ProgressBar(fraction, ImVec2(width, 0.0f), "");

    // 2. Get bounding box
    ImVec2 const min = ImGui::GetItemRectMin();
    ImVec2 const max = ImGui::GetItemRectMax();

    // 3. Center overlay text
    ImVec2 const text_size = ImGui::CalcTextSize(text_to_render);
    ImVec2 const text_pos = ImVec2(
        min.x + (max.x - min.x - text_size.x) * 0.5f, min.y + (max.y - min.y - text_size.y) * 0.5f);

    auto* draw_list = ImGui::GetWindowDrawList();

    // 4. Subtle 1px drop-shadow (keeps icon/font clean without heavy border distortion)
    draw_list->AddText(
        ImVec2(text_pos.x + 1.0f, text_pos.y + 1.0f), IM_COL32(0, 0, 0, 200), text_to_render);

    // 5. Crisp primary text
    draw_list->AddText(text_pos, ImGui::GetColorU32(ImGuiCol_Text), text_to_render);
}

bool Hyperlink(const char* label, const char* url)
{
    // Style text with a classic hyperlink blue color
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.2f, 0.6f, 1.0f, 1.0f));
    ImGui::Text("%s", label);
    bool clicked = false;

    if (ImGui::IsItemHovered())
    {
        // Change cursor to hand to indicate it's clickable
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

        // Draw an underline beneath the text
        ImVec2 min = ImGui::GetItemRectMin();
        ImVec2 max = ImGui::GetItemRectMax();
        ImGui::GetWindowDrawList()->AddLine(
            ImVec2(min.x, max.y),
            ImVec2(max.x, max.y),
            ImGui::GetColorU32(ImVec4(0.2f, 0.6f, 1.0f, 1.0f)));

        // Handle click event to open URL cross-platform
        if (ImGui::IsItemClicked())
        {
            clicked = true;
            std::string command{};
#if defined(_WIN32)
            command = "start " + std::string(url);
#elif defined(__APPLE__)
            command = "open " + std::string(url);
#else
            command = "xdg-open " + std::string(url);
#endif
            std::system(command.c_str());
        }
    }

    ImGui::PopStyleColor();
    return clicked;
}

} // namespace Graphite::Common::UI
