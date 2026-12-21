/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file Interface.cpp
/// @author Alexandru Delegeanu
/// @version 1.1
/// @brief Implementation of @see IBeaverLogsPlugin.hpp
///

#include <cstring>

#include "Beaver/API/LogsPlugin/IBeaverLogsPlugin.hpp"

namespace Beaver::API::LogsPlugin {

namespace Adapter {

LogRowMetadata MakeMetadata(
    UniqueID const filter_id,
    UniqueID const highlight_filter_id,
    std::size_t const source_index) noexcept
{
    LogRowMetadata metadata{};

    std::memcpy(metadata.filter_id.data, filter_id.Data().data(), sizeof(metadata.filter_id.data));
    std::memcpy(
        metadata.highlight_id.data,
        highlight_filter_id.Data().data(),
        sizeof(metadata.highlight_id.data));
    metadata.source_index = source_index;

    return metadata;
}

} // namespace Adapter

} // namespace Beaver::API::LogsPlugin
