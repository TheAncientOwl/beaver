/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file SearchNextLog.cpp
/// @author Alexandru Delegeanu
/// @version 0.3
/// @brief Search next log with global filter
///

#include <algorithm>
#include <limits>
#include <re2/re2.h>

#include "Beaver/Plugins/Logs/RegexTaggedTextFile/RegexTaggedTextFile.hpp"
#include "Graphite/Logger.hpp"

DEFINE_LOG_SCOPE(Beaver::Plugins::Logs::RegexTaggedTextFile::SearchLog);
USE_LOG_SCOPE(Beaver::Plugins::Logs::RegexTaggedTextFile::SearchLog);

namespace Beaver::Plugins::Logs::RegexTaggedTextFile {

std::optional<std::size_t> RegexTaggedTextFile::SearchLog(
    Beaver::API::LogsPlugin::UniqueID const& column_id,
    std::string_view const text,
    std::size_t const current_index,
    bool const forward,
    bool const ignore_case,
    bool const use_regex,
    bool const invert)
{
    LOG_SCOPE("::SearchLog()");

    auto const column_it = std::find_if(
        m_imported_logs_header.begin(), m_imported_logs_header.end(), [&](auto const& column) {
            return column.id == column_id;
        });
    if (column_it == m_imported_logs_header.end() || text.empty() || m_filtered_logs.empty())
    {
        return std::nullopt;
    }

    re2::RE2::Options options;
    options.set_case_sensitive(!ignore_case);
    auto const pattern = use_regex ? std::string{text} : re2::RE2::QuoteMeta(std::string{text});
    re2::RE2 regex{pattern, options};
    if (!regex.ok())
    {
        LOG_ERROR("::SearchLog(): Invalid RE2 pattern '{}': {}", text, regex.error());
        return std::nullopt;
    }

    m_logs_operation_target = m_filtered_logs.size();
    m_logs_operation_progress = 0;

    auto const column_index =
        static_cast<std::size_t>(std::distance(m_imported_logs_header.begin(), column_it));
    static constexpr std::size_t batch_size{256};

    auto search_batch = [&](std::size_t const begin,
                            std::size_t const end) -> std::optional<std::size_t> {
        auto const batch_count = end - begin;
        std::vector<std::vector<std::string>> rows(batch_count);
        std::vector<SQLiteStorage::Range> ranges{};
        std::vector<std::pair<std::size_t, std::vector<std::string>*>> out_rows{};
        ranges.reserve(batch_count);
        out_rows.reserve(batch_count);

        for (std::size_t index = begin; index < end; ++index)
        {
            auto const log_id = m_filtered_logs[index].log_id;
            ranges.push_back(
                {.begin = log_id,
                 .end = log_id == std::numeric_limits<std::size_t>::max() ? log_id : log_id + 1});
            out_rows.emplace_back(log_id, &rows[index - begin]);
        }

        for (auto const& storage : m_sqlite_storages)
        {
            if (IsOperationCancellationRequested())
            {
                return std::nullopt;
            }
            if (!storage->ReadRowsByIDsInto(ranges, out_rows))
            {
                LOG_ERROR("::SearchLog(): Failed to read logs for regex search");
                return std::nullopt;
            }
        }

        for (std::size_t step = 0; step < rows.size(); ++step)
        {
            auto const offset = forward ? step : rows.size() - step - 1;
            m_logs_operation_progress.fetch_add(1, std::memory_order_relaxed);
            auto const& row = rows[offset];
            if (column_index >= row.size())
            {
                continue;
            }

            bool const matches = re2::RE2::PartialMatch(row[column_index], regex);
            if (matches != invert)
            {
                return begin + offset;
            }
        }

        return std::nullopt;
    };

    auto search_range = [&](std::size_t const begin,
                            std::size_t const end) -> std::optional<std::size_t> {
        if (forward)
        {
            for (std::size_t batch_begin = begin; batch_begin < end; batch_begin += batch_size)
            {
                if (IsOperationCancellationRequested())
                {
                    return std::nullopt;
                }
                if (auto const found =
                        search_batch(batch_begin, std::min(end, batch_begin + batch_size)))
                {
                    return found;
                }
            }
        }
        else
        {
            for (auto batch_end = end; batch_end > begin;)
            {
                if (IsOperationCancellationRequested())
                {
                    return std::nullopt;
                }
                auto const batch_begin =
                    batch_end > begin + batch_size ? batch_end - batch_size : begin;
                if (auto const found = search_batch(batch_begin, batch_end))
                {
                    return found;
                }
                batch_end = batch_begin;
            }
        }
        return std::nullopt;
    };

    std::optional<std::size_t> result{};
    if (forward)
    {
        auto const start = current_index >= m_filtered_logs.size()
                               ? 0
                               : std::min(current_index + 1, m_filtered_logs.size());
        if (auto const found = search_range(start, m_filtered_logs.size()))
        {
            result = found;
        }
        if (!result)
        {
            result = search_range(0, start);
        }
    }
    else
    {
        auto const end = std::min(current_index, m_filtered_logs.size());
        result = search_range(0, end);
        if (!result)
        {
            result = search_range(end, m_filtered_logs.size());
        }
    }
    m_logs_operation_progress = 0;
    m_logs_operation_target = 0;
    return IsOperationCancellationRequested() ? std::nullopt : result;
}

std::optional<std::size_t> RegexTaggedTextFile::SearchNextLog(
    Beaver::API::LogsPlugin::UniqueID const& column_id,
    std::string_view const text,
    std::size_t const current_index,
    bool const ignore_case,
    bool const regex,
    bool const invert)
{
    return SearchLog(column_id, text, current_index, true, ignore_case, regex, invert);
}

std::optional<std::size_t> RegexTaggedTextFile::SearchPrevLog(
    Beaver::API::LogsPlugin::UniqueID const& column_id,
    std::string_view const text,
    std::size_t const current_index,
    bool const ignore_case,
    bool const regex,
    bool const invert)
{
    return SearchLog(column_id, text, current_index, false, ignore_case, regex, invert);
}

} // namespace Beaver::Plugins::Logs::RegexTaggedTextFile
