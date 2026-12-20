/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file FiltersSerialization.hpp
/// @author Alexandru Delegeanu
/// @version 0.1
/// @brief Serialization helpers for an individual filter tab.
///

#pragma once

#include <nlohmann/json.hpp>

#include "Beaver/Data/Data.hpp"

namespace Beaver::Application::Data::Filters {

nlohmann::json SerializeTab(Tab const& tab);
Tab::Ptr DeserializeTab(nlohmann::json const& json);

} // namespace Beaver::Application::Data::Filters
