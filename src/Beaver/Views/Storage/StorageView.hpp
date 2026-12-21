/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file StorageView.hpp
/// @author Alexandru Delegeanu
/// @version 0.2
/// @brief View for managing parsed logs storage.
///

#pragma once

#include <unordered_set>

#include "Beaver.hpp"
#include "Graphite/Application/Views/TSoftCloseableView.hpp"
#include "Graphite/Common/UI/FileDialog.hpp"

namespace Beaver::Application::Views {

class StorageView : public Graphite::Application::Views::TSoftCloseableView<AppState, EBeaverAction>
{
public:
    static std::string_view GetViewName() noexcept;
    std::string_view GetName() const noexcept override;

    StorageView(
        BeaverApplication::Ptr application,
        Graphite::Application::Views::RenderPriority render_priority);

    void OnAdd() override;
    void OnIterate() override;
    void OnRender() override;
    void OnRemove() override;

    bool IsActive() const noexcept override;
    void SetIsActive(bool active) override;
    std::string_view GetDisplayName() const noexcept override;

private:
    std::unordered_set<std::string> m_notified_missing_plugins{};
    std::unordered_set<std::string> m_notified_source_files{};
    Graphite::Common::UI::FileDialog m_reimport_dialog{};
    std::optional<Data::Logs::ImportedLog> m_reimport_target{};
};

} // namespace Beaver::Application::Views
