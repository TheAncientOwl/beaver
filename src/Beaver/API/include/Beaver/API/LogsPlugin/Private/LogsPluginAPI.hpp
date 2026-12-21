/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file LogsPluginAPI.hpp
/// @author Alexandru Delegeanu
/// @version 1.7
/// @brief Plugin interface of Beaver logs logic (parse/select/filter/...).
///

#pragma once

#include "Beaver/API/LogsPlugin/Private/ABI/Safe.hpp"

namespace Beaver::API::LogsPlugin::Private {

struct LogsPluginAPI
{
    void* instance;

    void (*Destroy)(void* instance);

    ABI::Safe::StringView (*GetDisplayName)(void const* instance);
    ABI::Safe::StringView (*GetDirectoryName)(void const* instance);

    void (*OnEnable)(void* instance, ABI::Safe::OnEnableData const data);
    void (*OnDisable)(void* instance, ABI::Safe::OnDisableData const data);

    void (*RenderMenu)(void* instance);

    void (*ImportLogs)(void* instance, ABI::Safe::StringView const path);

    bool (*GetNextLog)(
        void* instance,
        ABI::Safe::UniqueID const filter_id,
        std::size_t const current_index,
        std::size_t* const out_index);

    bool (*GetPrevLog)(
        void* instance,
        ABI::Safe::UniqueID const filter_id,
        std::size_t const current_index,
        std::size_t* const out_index);

    bool (*SearchNextLog)(
        void* instance,
        ABI::Safe::UniqueID const column_id,
        ABI::Safe::StringView const text,
        std::size_t const current_index,
        std::uint8_t const ignore_case,
        std::uint8_t const regex,
        std::uint8_t const invert,
        std::size_t* const out_index);

    bool (*SearchPrevLog)(
        void* instance,
        ABI::Safe::UniqueID const column_id,
        ABI::Safe::StringView const text,
        std::size_t const current_index,
        std::uint8_t const ignore_case,
        std::uint8_t const regex,
        std::uint8_t const invert,
        std::size_t* const out_index);

    void (*ApplyFilters)(
        void* instance,
        ABI::Safe::FiltersSpan const filters,
        ABI::Safe::FiltersSpan const highlight_only);

    void (*DisableFilters)(void* instance);

    std::size_t (*GetFilterMatchCount)(void const* instance, ABI::Safe::UniqueID const filter_id);

    ABI::Safe::ColumnsDetailsSpan (*GetTableHeader)(void const* instance);

    std::size_t (*GetTotalLogs)(void const* instance, ABI::Safe::ELogsScope const scope);

    void (*GetLogs)(
        void* instance,
        ABI::Safe::RangesSpan const ranges,
        ABI::Safe::LogRowWriter writer,
        ABI::Safe::ELogsScope const scope);

    std::size_t (*GetLogsOperationTarget)(void const* instance);
    ABI::Safe::ELogsOperationUnit (*GetLogsOperationUnit)(void const* instance);
    std::size_t (*GetLogsOperationProgress)(void const* instance);

    bool (*LoadLogs)(void* instance, ABI::Safe::StringView const path);
    ABI::Safe::StringView (*GetConfiguration)(void const* instance);
    bool (*SetConfiguration)(void* instance, ABI::Safe::StringView const configuration);
    void (*ResetOperationCancellation)(void* instance);
    void (*RequestOperationCancellation)(void* instance);
    std::uint8_t (*IsOperationCancellationRequested)(void const* instance);
    bool (*DeleteLogs)(void* instance, ABI::Safe::StringView const path);
    std::uintmax_t (*GetLogsStorageSize)(void const* instance, ABI::Safe::StringView const path);
    ABI::Safe::StringView (*GetLogsStoragePath)(void const* instance, ABI::Safe::StringView const path);
};

} // namespace Beaver::API::LogsPlugin::Private
