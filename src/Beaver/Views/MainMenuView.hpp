/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file MainMenuView.hpp
/// @author Alexandru Delegeanu
/// @version 0.6
/// @brief Render App's menu.
///

#pragma once

#include "Beaver.hpp"
#include "Beaver/Data/AppState.hpp"
#include "Graphite/Application/Views/TView.hpp"
#include "Graphite/Common/UI/FileDialog.hpp"

namespace Beaver::Application::Views {

class MainMenuView : public Graphite::Application::Views::TView<AppState, EBeaverAction>
{
public:
    static std::string_view GetViewName() noexcept;
    std::string_view GetName() const noexcept override;

    MainMenuView(
        Beaver::Application::BeaverApplication::Ptr application,
        Graphite::Application::Views::RenderPriority const render_priority);

    void OnAdd() override;
    void OnIterate() override;
    void OnRender() override;
    void OnRemove() override;

private:
    void RenderMenu();

    Graphite::Common::UI::FileDialog m_file_dialog;
    Graphite::Common::UI::FileDialog m_export_file_dialog;
    std::filesystem::path m_last_file_dialog_path;
};

} // namespace Beaver::Application::Views
