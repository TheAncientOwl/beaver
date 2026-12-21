/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file LogsPluginAdapter.cpp
/// @author Alexandru Delegeanu
/// @version 1.7
/// @brief Implementation of @see LogsPluginAdapter.hpp
///

#include "Beaver/API/LogsPlugin/Private/LogsPluginAdapter.hpp"
#include "Beaver/API/LogsPlugin/Private/ABI/Adapter.hpp"
#include "Beaver/API/LogsPlugin/Private/LogsPluginAPI.hpp"

namespace Beaver::API::LogsPlugin::Private {

LogsPluginAdapter::LogsPluginAdapter(LogsPluginAPI const api) : m_api{api}
{
}

LogsPluginAdapter::~LogsPluginAdapter()
{
    if (m_api.Destroy && m_api.instance)
    {
        m_api.Destroy(m_api.instance);
    }
}

LogsPluginAdapter& LogsPluginAdapter::operator=(LogsPluginAdapter&& other) noexcept
{
    if (this == &other)
        return *this;

    if (m_api.Destroy && m_api.instance)
    {
        m_api.Destroy(m_api.instance);
    }

    m_api = other.m_api;
    other.m_api = {};

    m_table_header = std::move(other.m_table_header);

    return *this;
}

LogsPluginAdapter::LogsPluginAdapter(LogsPluginAdapter&& other) noexcept
    : m_api{other.m_api}, m_table_header{std::move(other.m_table_header)}
{
    other.m_api = {};
}

std::string_view LogsPluginAdapter::GetDisplayName() const
{
    return ABI::Adapter::ToNative(m_api.GetDisplayName(m_api.instance));
}

std::string_view LogsPluginAdapter::GetDirectoryName() const
{
    return ABI::Adapter::ToNative(m_api.GetDirectoryName(m_api.instance));
}

void LogsPluginAdapter::OnEnable(ABI::Unsafe::OnEnableData const& data)
{
    auto const path = data.plugin_home_path.u8string();

    auto const safe_data = ABI::Safe::OnEnableData{
        .plugin_home_path = ABI::Safe::StringView{
            .data = reinterpret_cast<char const*>(path.data()), .size = path.size()}};

    m_api.OnEnable(m_api.instance, safe_data);
}

void LogsPluginAdapter::OnDisable(ABI::Unsafe::OnDisableData const& data)
{
    m_api.OnDisable(m_api.instance, ABI::Adapter::ToSafe(data));
}

void LogsPluginAdapter::RenderMenu()
{
    m_api.RenderMenu(m_api.instance);
}

void LogsPluginAdapter::ImportLogs(std::filesystem::path const& path)
{
    auto const path_string = path.u8string();

    m_api.ImportLogs(
        m_api.instance,
        ABI::Safe::StringView{
            .data = reinterpret_cast<char const*>(path_string.data()), .size = path_string.size()});
}

bool LogsPluginAdapter::LoadLogs(std::filesystem::path const& path)
{
    if (m_api.LoadLogs == nullptr)
    {
        return false;
    }

    auto const path_string = path.u8string();
    return m_api.LoadLogs(
        m_api.instance,
        ABI::Safe::StringView{
            .data = reinterpret_cast<char const*>(path_string.data()), .size = path_string.size()});
}

std::string LogsPluginAdapter::GetConfiguration() const
{
    if (m_api.GetConfiguration == nullptr)
    {
        return {};
    }
    return std::string{ABI::Adapter::ToNative(m_api.GetConfiguration(m_api.instance))};
}

bool LogsPluginAdapter::SetConfiguration(std::string_view const configuration)
{
    if (m_api.SetConfiguration == nullptr)
    {
        return configuration.empty();
    }
    return m_api.SetConfiguration(
        m_api.instance,
        ABI::Safe::StringView{.data = configuration.data(), .size = configuration.size()});
}

void LogsPluginAdapter::ResetOperationCancellation()
{
    if (m_api.ResetOperationCancellation != nullptr)
    {
        m_api.ResetOperationCancellation(m_api.instance);
    }
}

void LogsPluginAdapter::RequestOperationCancellation()
{
    if (m_api.RequestOperationCancellation != nullptr)
    {
        m_api.RequestOperationCancellation(m_api.instance);
    }
}

bool LogsPluginAdapter::IsOperationCancellationRequested() const
{
    return m_api.IsOperationCancellationRequested != nullptr &&
           m_api.IsOperationCancellationRequested(m_api.instance) != 0;
}

bool LogsPluginAdapter::DeleteLogs(std::filesystem::path const& path)
{
    if (m_api.DeleteLogs == nullptr)
    {
        return false;
    }
    auto const path_string = path.u8string();
    return m_api.DeleteLogs(
        m_api.instance,
        ABI::Safe::StringView{
            .data = reinterpret_cast<char const*>(path_string.data()), .size = path_string.size()});
}

std::uintmax_t LogsPluginAdapter::GetLogsStorageSize(std::filesystem::path const& path) const
{
    if (m_api.GetLogsStorageSize == nullptr)
    {
        return 0;
    }
    auto const path_string = path.u8string();
    return m_api.GetLogsStorageSize(
        m_api.instance,
        ABI::Safe::StringView{
            .data = reinterpret_cast<char const*>(path_string.data()), .size = path_string.size()});
}

std::filesystem::path LogsPluginAdapter::GetLogsStoragePath(std::filesystem::path const& path) const
{
    if (m_api.GetLogsStoragePath == nullptr)
    {
        return {};
    }
    auto const path_string = path.u8string();
    return std::filesystem::path{ABI::Adapter::ToNative(m_api.GetLogsStoragePath(
        m_api.instance,
        ABI::Safe::StringView{
            .data = reinterpret_cast<char const*>(path_string.data()), .size = path_string.size()}))};
}

std::optional<std::size_t> LogsPluginAdapter::GetNextLog(
    Graphite::Common::Utility::UniqueID const& filter_id,
    std::size_t const current_index)
{
    auto const safe_filter_id = ABI::Adapter::ToSafe(filter_id);

    std::size_t index{};

    if (!m_api.GetNextLog(m_api.instance, safe_filter_id, current_index, &index))
    {
        return std::nullopt;
    }

    return index;
}

std::optional<std::size_t> LogsPluginAdapter::GetPrevLog(
    Graphite::Common::Utility::UniqueID const& filter_id,
    std::size_t const current_index)
{
    auto const safe_filter_id = ABI::Adapter::ToSafe(filter_id);

    std::size_t index{};

    if (!m_api.GetPrevLog(m_api.instance, safe_filter_id, current_index, &index))
    {
        return std::nullopt;
    }

    return index;
}

std::optional<std::size_t> LogsPluginAdapter::SearchNextLog(
    Graphite::Common::Utility::UniqueID const& column_id,
    std::string_view const text,
    std::size_t const current_index,
    bool const ignore_case,
    bool const regex,
    bool const invert)
{
    std::size_t index{};
    auto const safe_column_id = ABI::Adapter::ToSafe(column_id);
    ABI::Safe::StringView const safe_text{.data = text.data(), .size = text.size()};

    if (!m_api.SearchNextLog(
            m_api.instance,
            safe_column_id,
            safe_text,
            current_index,
            static_cast<std::uint8_t>(ignore_case),
            static_cast<std::uint8_t>(regex),
            static_cast<std::uint8_t>(invert),
            &index))
    {
        return std::nullopt;
    }

    return index;
}

std::optional<std::size_t> LogsPluginAdapter::SearchPrevLog(
    Graphite::Common::Utility::UniqueID const& column_id,
    std::string_view const text,
    std::size_t const current_index,
    bool const ignore_case,
    bool const regex,
    bool const invert)
{
    std::size_t index{};
    auto const safe_column_id = ABI::Adapter::ToSafe(column_id);
    ABI::Safe::StringView const safe_text{.data = text.data(), .size = text.size()};

    if (!m_api.SearchPrevLog(
            m_api.instance,
            safe_column_id,
            safe_text,
            current_index,
            static_cast<std::uint8_t>(ignore_case),
            static_cast<std::uint8_t>(regex),
            static_cast<std::uint8_t>(invert),
            &index))
    {
        return std::nullopt;
    }

    return index;
}

void LogsPluginAdapter::ApplyFilters(
    std::span<ABI::Unsafe::Filter const> const filters,
    std::span<ABI::Unsafe::Filter const> const highlight_only)
{
    // >> filters
    std::vector<std::vector<ABI::Safe::Condition>> safe_filter_conditions{};
    // TODO: reserve

    std::vector<ABI::Safe::Filter> safe_filters{};
    safe_filters.reserve(filters.size());

    for (auto const& filter : filters)
    {
        safe_filter_conditions.emplace_back();
        auto& conditions = safe_filter_conditions.back();
        conditions.reserve(filter.conditions.size());

        for (auto const& condition : filter.conditions)
        {
            conditions.emplace_back(ABI::Adapter::ToSafe(condition));
        }

        safe_filters.emplace_back(
            ABI::Safe::Filter{
                .id = ABI::Adapter::ToSafe(filter.id),
                .conditions =
                    ABI::Safe::ConditionsSpan{.data = conditions.data(), .size = conditions.size()},
                .priority = filter.priority,
                .highlight_only = static_cast<std::uint8_t>(filter.highlight_only)});
    }

    // >> highlight_only
    std::vector<std::vector<ABI::Safe::Condition>> safe_highlight_only_conditions{};
    // TODO: reserve

    std::vector<ABI::Safe::Filter> safe_highlight_only;
    safe_highlight_only.reserve(highlight_only.size());

    for (auto const& filter : highlight_only)
    {
        safe_highlight_only_conditions.emplace_back();
        auto& conditions = safe_highlight_only_conditions.back();
        conditions.reserve(filter.conditions.size());

        for (auto const& condition : filter.conditions)
        {
            conditions.emplace_back(ABI::Adapter::ToSafe(condition));
        }

        safe_highlight_only.emplace_back(
            ABI::Safe::Filter{
                .id = ABI::Adapter::ToSafe(filter.id),
                .conditions =
                    ABI::Safe::ConditionsSpan{.data = conditions.data(), .size = conditions.size()},
                .priority = filter.priority,
                .highlight_only = static_cast<std::uint8_t>(filter.highlight_only)});
    }

    // >> call
    m_api.ApplyFilters(
        m_api.instance,
        ABI::Safe::FiltersSpan{.data = safe_filters.data(), .size = safe_filters.size()},
        ABI::Safe::FiltersSpan{.data = safe_highlight_only.data(), .size = safe_highlight_only.size()});
}

void LogsPluginAdapter::DisableFilters()
{
    m_api.DisableFilters(m_api.instance);
}

std::size_t LogsPluginAdapter::GetFilterMatchCount(Graphite::Common::Utility::UniqueID const& filter_id) const
{
    if (m_api.GetFilterMatchCount == nullptr)
    {
        return 0;
    }
    return m_api.GetFilterMatchCount(m_api.instance, ABI::Adapter::ToSafe(filter_id));
}

std::span<Beaver::API::LogsPlugin::ColumnDetails const> LogsPluginAdapter::GetTableHeader() const
{
    auto const columns = m_api.GetTableHeader(m_api.instance);

    m_table_header.clear();
    m_table_header.reserve(columns.size);

    for (auto const& column : std::span{columns.data, columns.size})
    {
        m_table_header.emplace_back(ABI::Adapter::ToNative(column));
    }

    return m_table_header;
}

std::size_t LogsPluginAdapter::GetTotalLogs(ELogsScope const scope) const
{
    return m_api.GetTotalLogs(m_api.instance, scope);
}

void LogsPluginAdapter::GetLogs(
    std::span<ABI::Safe::Range const> const ranges,
    Beaver::API::LogsPlugin::WriteLogRowDataFn write_data,
    Beaver::API::LogsPlugin::WriteLogRowMetadataFn write_metadata,
    void* user_data,
    ELogsScope const scope)
{
    m_api.GetLogs(
        m_api.instance,
        ABI::Safe::RangesSpan{.data = ranges.data(), .size = ranges.size()},
        ABI::Safe::LogRowWriter{
            .user_data = user_data, .write_data = write_data, .write_metadata = write_metadata},
        scope);
}

std::size_t LogsPluginAdapter::GetLogsOperationTarget() const
{
    return m_api.GetLogsOperationTarget(m_api.instance);
}

ABI::Safe::ELogsOperationUnit LogsPluginAdapter::GetLogsOperationUnit() const
{
    return m_api.GetLogsOperationUnit(m_api.instance);
}

std::size_t LogsPluginAdapter::GetLogsOperationProgress() const
{
    return m_api.GetLogsOperationProgress(m_api.instance);
}

} // namespace Beaver::API::LogsPlugin::Private
