/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file BaseView.cpp
/// @author Alexandru Delegeanu
/// @version 0.13
/// @brief Implementation of @see BaseView.hpp.
///

#include <cmath>
#include <cstdio>
#include <filesystem>

#include "BaseView.hpp"

#include "Graphite/Logger.hpp"
#include "imgui.h"

DEFINE_LOG_SCOPE(Beaver::Application::Views::BaseView);
USE_LOG_SCOPE(Beaver::Application::Views::BaseView);

namespace Beaver::Application::Views {

// Default ImGui layout for first launch
static const char* DEFAULT_IMGUI_LAYOUT = R"(
[Window][WindowOverViewport_11111111]
Pos=0,22
Size=950,728
Collapsed=0

[Window][Debug##Default]
Pos=68,104
Size=400,400
Collapsed=0

[Window][ Logs]
Pos=0,22
Size=950,400
Collapsed=0
DockId=0x00000001,0

[Window][ Dev]
Pos=0,22
Size=950,400
Collapsed=0
DockId=0x00000001,5

[Window][ Filters]
Pos=0,424
Size=950,326
Collapsed=0
DockId=0x00000002,0

[Window][Select Log File to Import]
Pos=132,71
Size=700,500
Collapsed=0

[Window][Settings]
Pos=0,22
Size=950,464
Collapsed=0
DockId=0x00000001,3

[Window][ Settings]
Pos=0,22
Size=950,400
Collapsed=0
DockId=0x00000001,1

[Window][ Debug]
Pos=211,160
Size=377,174
Collapsed=0

[Window][ Logs Progress]
Pos=144,138
Size=600,100
Collapsed=0

[Window][ Logs Progress]
Pos=146,113
Size=443,183
Collapsed=0

[Window][ Logs Progress]
Pos=121,169
Size=855,195
Collapsed=0

[Window][ Logs Progress]
Pos=102,97
Size=352,143
Collapsed=0

[Window][ Select Log File to Import]
Pos=60,60
Size=700,500
Collapsed=0

[Window][ Select Logs File to Import]
Pos=165,151
Size=700,500
Collapsed=0

[Window][Import Settings]
Pos=115,98
Size=168,60
Collapsed=0

[Window][ About]
Pos=0,22
Size=950,364
Collapsed=0
DockId=0x00000001,3

[Window][ About]
Pos=0,22
Size=950,400
Collapsed=0
DockId=0x00000001,4

[Window][Load Last Opened Logs?]
Pos=194,205
Size=286,121
Collapsed=0

[Window][ Storage]
Pos=0,22
Size=950,515
Collapsed=0
DockId=0x00000001,4

[Window][ Storage]
Pos=0,22
Size=950,400
Collapsed=0
DockId=0x00000001,2

[Window][Storage Log Actions]
Pos=115,266
Size=720,240
Collapsed=0

[Window][Export Regex Configurator]
Pos=60,60
Size=700,500
Collapsed=0

[Window][Import Regex Configurator]
Pos=60,60
Size=700,500
Collapsed=0

[Window][Export Filter Tab]
Pos=60,60
Size=700,500
Collapsed=0

[Window][Import Filter Tab]
Pos=60,60
Size=700,500
Collapsed=0

[Window][Import Log Plugins]
Pos=60,60
Size=700,500
Collapsed=0

[Window][ All Logs]
Pos=0,22
Size=950,400
Collapsed=0
DockId=0x00000001,3

[Table][0xB237F4D5,2]
RefScale=16
Column 0  Width=218
Column 1  Width=678

[Table][0x4DE70969,4]
RefScale=16
Column 0  Width=66
Column 1  Width=59
Column 2  Width=59
Column 3  Width=652

[Table][0x487683E2,4]
RefScale=16
Column 0  Width=66
Column 1  Width=59
Column 2  Width=37
Column 3  Width=5811

[Table][0x210F1456,5]
RefScale=16
Column 0  Width=51
Column 1  Width=66
Column 2  Width=59
Column 3  Width=37
Column 4  Width=5811

[Table][0x7A39EE19,4]
RefScale=16
Column 0  Weight=1.0000
Column 1  Width=44
Column 2  Width=139
Column 3  Width=241

[Table][0x4EC2A0CA,4]
RefScale=16
Column 0  Width=58
Column 1  Width=44
Column 2  Width=139
Column 3  Weight=1.0000

[Table][0x9651F4F1,6]
RefScale=16
Column 0  Width=117
Column 1  Width=37
Column 2  Width=66
Column 3  Width=59
Column 4  Width=37
Column 5  Width=7150

[Table][0x1BE8D7FC,6]
RefScale=16
Column 0  Width=117
Column 1  Width=37
Column 2  Width=66
Column 3  Width=59
Column 4  Width=37
Column 5  Width=7150

[Docking][Data]
DockSpace   ID=0x08BD597D Window=0x1BBC0F80 Pos=606,274 Size=950,728 Split=Y Selected=0xF82A8BBB
  DockNode  ID=0x00000001 Parent=0x08BD597D SizeRef=950,400 CentralNode=1 Selected=0xF82A8BBB
  DockNode  ID=0x00000002 Parent=0x08BD597D SizeRef=950,326 Selected=0x28C6CA5A

)";

std::string_view BaseView::GetViewName() noexcept
{
    return "BaseView";
}

std::string_view BaseView::GetName() const noexcept
{
    return BaseView::GetViewName();
}

BaseView::BaseView(
    BeaverApplication::BeaverApplication::Ptr application,
    Graphite::Application::Views::RenderPriority const render_priority)
    : TView{std::move(application), render_priority}
{
    LOG_SCOPE("::BaseView()");
}

void BaseView::OnAdd()
{
    LOG_SCOPE("::OnAdd()");
    if (ImGui::GetCurrentContext() == nullptr)
    {
        ImGui::CreateContext();
    }

    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

    // --- Resolve Custom Path ---
    static std::string persistent_path{}; // Must stay alive for ImGui
    persistent_path = (m_application->As<BeaverApplication>()->GetHomePath() / "beaver.ini").string();
    io.IniFilename = persistent_path.c_str();

    // --- Set Default Layout ---
    if (io.IniFilename && !std::filesystem::exists(io.IniFilename))
    {
        LOG_INFO("imgui.ini not found, loading DEFAULT_IMGUI_LAYOUT");
        ImGui::LoadIniSettingsFromMemory(DEFAULT_IMGUI_LAYOUT);
    }
}

void BaseView::OnIterate()
{
    LOG_SCOPE("::OnIterate()");
}

void BaseView::OnRender()
{
    LOG_SCOPE("::OnRender()");
    ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport(), ImGuiDockNodeFlags_None);

    auto const now = ImGui::GetTime();
    for (auto& notification : m_application->As<BeaverApplication>()->TakeNotifications())
    {
        m_notifications.push_back(
            Notification{
                .title = std::move(notification.title),
                .message = std::move(notification.message),
                .expires_at = now + 6.0});
    }

    std::erase_if(m_notifications, [now](Notification const& notification) {
        return notification.expires_at <= now;
    });

    float y = ImGui::GetMainViewport()->WorkPos.y + ImGui::GetStyle().ItemSpacing.y;
    for (std::size_t index = 0; index < m_notifications.size(); ++index)
    {
        ImGui::SetNextWindowPos(
            ImVec2(
                ImGui::GetMainViewport()->WorkPos.x + ImGui::GetMainViewport()->WorkSize.x -
                    ImGui::GetStyle().ItemSpacing.x,
                y),
            ImGuiCond_Always,
            ImVec2(1.0f, 0.0f));
        ImGui::SetNextWindowSizeConstraints(ImVec2(420.0f, 0.0f), ImVec2(680.0f, 220.0f));
        ImGui::SetNextWindowBgAlpha(0.94f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.5f);
        ImVec4 border_color = ImGui::GetStyleColorVec4(ImGuiCol_CheckMark);
        border_color.w = 0.65f;
        ImGui::PushStyleColor(ImGuiCol_Border, border_color);
        char window_label[48]{};
        char close_label[64]{};
        std::snprintf(window_label, sizeof(window_label), "##beaver-notification-%zu", index);
        std::snprintf(close_label, sizeof(close_label), "X##close-beaver-notification-%zu", index);
        bool open = true;
        ImGui::Begin(
            window_label,
            nullptr,
            ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_AlwaysAutoResize |
                ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoNav |
                ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoCollapse |
                ImGuiWindowFlags_NoDocking);

        auto const content_start = ImGui::GetCursorPos();
        float const close_button_size = ImGui::GetFrameHeight();
        double const remaining_seconds = std::max(0.0, m_notifications[index].expires_at - now);
        char remaining_text[16];
        std::snprintf(
            remaining_text,
            sizeof(remaining_text),
            "%ds",
            static_cast<int>(std::ceil(remaining_seconds)));
        float const countdown_width = ImGui::CalcTextSize(remaining_text).x;
        float const controls_width =
            countdown_width + ImGui::GetStyle().ItemSpacing.x + close_button_size;

        ImGui::SetCursorPosX(ImGui::GetWindowContentRegionMax().x - controls_width);
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%s", remaining_text);
        ImGui::SameLine();
        ImGui::SetCursorPosX(ImGui::GetWindowContentRegionMax().x - close_button_size);
        open = !ImGui::Button(close_label, ImVec2(close_button_size, close_button_size));
        ImGui::SetCursorPos(content_start);

        float const wrap_position =
            ImGui::GetWindowContentRegionMax().x - controls_width - ImGui::GetStyle().ItemSpacing.x;
        ImGui::PushTextWrapPos(wrap_position);
        if (!m_notifications[index].title.empty())
        {
            ImGui::TextUnformatted(m_notifications[index].title.c_str());
            ImGui::Spacing();
        }
        ImGui::TextWrapped("%s", m_notifications[index].message.c_str());
        ImGui::PopTextWrapPos();
        y += ImGui::GetWindowSize().y + ImGui::GetStyle().ItemSpacing.y;
        ImGui::End();
        ImGui::PopStyleColor();
        ImGui::PopStyleVar();
        if (!open)
            m_notifications[index].expires_at = now;
    }
}

void BaseView::OnRemove()
{
    LOG_SCOPE("::OnRemove()");
}

} // namespace Beaver::Application::Views
