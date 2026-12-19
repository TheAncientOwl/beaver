/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file TAppAction.hpp
/// @author Alexandru Delegeanu
/// @version 0.2
/// @brief
///

#include <any>

namespace Graphite::Common::Utility {

template <typename ActionEnum>
struct TAppAction
{
    ActionEnum type;
    std::any payload;
};

} // namespace Graphite::Common::Utility