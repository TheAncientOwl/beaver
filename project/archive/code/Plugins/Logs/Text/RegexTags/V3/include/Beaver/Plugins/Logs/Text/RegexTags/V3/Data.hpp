/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file Data.hpp
/// @author Alexandru Delegeanu
/// @version 3.1
/// @brief Data structs
///

#pragma once

#include <string>

#include "Beaver/API/LogsPlugin/IBeaverLogsPlugin.hpp"

namespace Beaver::Plugins::Logs::Text::RegexTags::V3::Data {

struct RegexTag
{
    Beaver::API::LogsPlugin::UniqueID id{};
    std::string display_name{};
    std::string regex_data{};
    bool visible{};
};

using RegexTags = std::vector<std::shared_ptr<Data::RegexTag>>;

} // namespace Beaver::Plugins::Logs::Text::RegexTags::V3::Data
