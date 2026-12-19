/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file BaseView.hpp
/// @author Alexandru Delegeanu
/// @version 0.4
/// @brief Render App's menu.
///

#pragma once

#include "Beaver.hpp"
#include "Beaver/Data/AppState.hpp"
#include "Graphite/Application/Views/TView.hpp"

namespace Beaver::Application::Views {

class BaseView : public Graphite::Application::Views::TView<AppState, EBeaverAction>
{
public:
    static std::string_view GetViewName() noexcept;
    std::string_view GetName() const noexcept override;

    BaseView(
        BeaverApplication::BeaverApplication::Ptr application,
        Graphite::Application::Views::RenderPriority const render_priority);

    void OnAdd() override;
    void OnIterate() override;
    void OnRender() override;
    void OnRemove() override;
};

} // namespace Beaver::Application::Views
