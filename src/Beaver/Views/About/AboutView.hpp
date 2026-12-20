/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file AboutView.hpp
/// @author Alexandru Delegeanu
/// @version 0.5
/// @brief Debug menus.
///

#pragma once

#include "Beaver.hpp"
#include "Beaver/Data/AppState.hpp"

#include "Graphite/Application/Views/TSoftCloseableView.hpp"

namespace Beaver::Application::Views {

class AboutView : public Graphite::Application::Views::TSoftCloseableView<AppState, EBeaverAction>
{
public:
    static std::string_view GetViewName() noexcept;
    std::string_view GetName() const noexcept override;

    AboutView(
        BeaverApplication::BeaverApplication::Ptr application,
        Graphite::Application::Views::RenderPriority const render_priority);

    void OnAdd() override;
    void OnIterate() override;
    void OnRender() override;
    void OnRemove() override;

    inline bool IsActive() const noexcept override;
    inline void SetIsActive(bool const open) override;
    inline std::string_view GetDisplayName() const noexcept override;

private:
    void RenderLogger();
};

} // namespace Beaver::Application::Views
