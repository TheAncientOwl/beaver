/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file Math.hpp
/// @author Alexandru Delegeanu
/// @version 0.1
/// @brief Implementation of @see Math.hpp
///

#include "Beaver/Common/Utility/Math.hpp"

namespace Beaver::Common::Utility::Math {

float Percentage(std::size_t const value, std::size_t const total) noexcept
{
    if (total > 0)
    {
        return static_cast<float>(value) / static_cast<float>(total) * 100.0f;
    }
    return 0;
}

} // namespace Beaver::Common::Utility::Math
