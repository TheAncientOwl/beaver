/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file FiltersView.hpp
/// @author Alexandru Delegeanu
/// @version 0.12
/// @brief Main view responsible for rendering logs table.
///

#pragma once

#include "Beaver.hpp"
#include "Beaver/Data/AppState.hpp"
#include "FiltersViewActions.hpp"
#include "Graphite/Application/Views/TSoftCloseableView.hpp"
#include "Graphite/Application/Views/Utility/TDispatcher.hpp"
#include "Graphite/Common/UI/FileDialog.hpp"

namespace Beaver::Application::Views {

class FiltersView
    : public Graphite::Application::Views::TSoftCloseableView<AppState, EBeaverAction>
    , public Graphite::Application::Views::Utility::
          TDispatcher<FiltersView, EBeaverAction::FilterAction, Actions::FiltersView::FilterActionPayload>
{
public: // Public API
    static std::string_view GetViewName() noexcept;
    std::string_view GetName() const noexcept override;

    FiltersView(
        BeaverApplication::BeaverApplication::Ptr application,
        Graphite::Application::Views::RenderPriority const render_priority);

    void OnAdd() override;
    void OnIterate() override;
    void OnRender() override;
    void OnRemove() override;

    inline bool IsActive() const noexcept override;
    inline void SetIsActive(bool const open) override;
    inline std::string_view GetDisplayName() const noexcept override;

private: // Private API
    void MarkFiltersMetadataDirty();
    void MarkFiltersMetadataNotSavedOnDisk();
    void ImportTab(std::filesystem::path const& path);
    void ExportTab(std::filesystem::path const& path);

private: // Private Rendering API
    void RenderToolbar();
    void RenderTabs();
    void RenderTabEditActions(std::shared_ptr<Beaver::Application::Data::Filters::Tab> tab_ptr);
    void RenderTabFileActions(std::shared_ptr<Beaver::Application::Data::Filters::Tab> tab_ptr);

    void RenderTab(std::shared_ptr<Beaver::Application::Data::Filters::Tab> tab_ptr);
    void RenderFilter(
        Graphite::Common::Utility::UniqueID const& owning_tab_id,
        Beaver::Application::Data::Filters::Filter& filter);
    void RenderCondition(
        Graphite::Common::Utility::UniqueID const& owning_tab_id,
        Graphite::Common::Utility::UniqueID const& owning_filter_id,
        Beaver::Application::Data::Filters::Condition& condition);

    Graphite::Common::UI::FileDialog m_import_tab_dialog{};
    Graphite::Common::UI::FileDialog m_export_tab_dialog{};
    Graphite::Common::Utility::UniqueID m_import_tab_id{
        Graphite::Common::Utility::UniqueID::GetDefault()};
    Graphite::Common::Utility::UniqueID m_export_tab_id{
        Graphite::Common::Utility::UniqueID::GetDefault()};
    Graphite::Common::Utility::UniqueID m_selected_tab_id{
        Graphite::Common::Utility::UniqueID::GetDefault()};
};

} // namespace Beaver::Application::Views
