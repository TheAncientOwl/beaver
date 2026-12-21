/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file BaseView.hpp
/// @author Alexandru Delegeanu
/// @version 0.6
/// @brief Render App's menu.
///

#pragma once

#include <vector>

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

private:
    struct Notification
    {
        std::string title{};
        std::string message{};
        double expires_at{};
    };

    std::vector<Notification> m_notifications{};
};

} // namespace Beaver::Application::Views
