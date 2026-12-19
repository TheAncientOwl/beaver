/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file Data.hpp
/// @author Alexandru Delegeanu
/// @version 1.0
/// @brief Data structs
///

#include <string>

#include "Beaver/API/LogsPlugin/IBeaverLogsPlugin.hpp"
namespace Beaver::Plugins::Logs::Text::RegexTags::V1::Data {

struct RegexTag
{
    Beaver::API::LogsPlugin::UniqueID id{};
    std::string display_name{};
    std::string regex_data{};
    bool visible{};
};

using RegexTags = std::vector<std::shared_ptr<Data::RegexTag>>;

} // namespace Beaver::Plugins::Logs::Text::RegexTags::V1::Data
