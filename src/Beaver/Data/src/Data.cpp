/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file Data.cpp
/// @author Alexandru Delegeanu
/// @version 0.1
/// @brief Implementation of @see BeaverData/Data.hpp::Tabs.
///

#include "Beaver/Data/Data.hpp"

namespace Beaver::Application::Data {

namespace Filters {

void Tab::UpdateImGuiID()
{
    imgui_id = name + "###" + id.ToString();
}

} // namespace Filters

} // namespace Beaver::Application::Data
