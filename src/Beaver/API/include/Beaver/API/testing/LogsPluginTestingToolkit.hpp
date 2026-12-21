/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file LogsPluginTestingToolkit.hpp
/// @author Alexandru Delegeanu
/// @version 2.9
/// @brief Helper toolkit for testing IBeaverLogsPlugins
///

#pragma once

#include <algorithm>
#include <array>
#include <cctype>
#include <chrono>
#include <filesystem>
#include <gtest/gtest.h>
#include <iomanip>
#include <memory>
#include <random>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "Beaver/API/LogsPlugin/IBeaverLogsPlugin.hpp"
#include "Beaver/API/LogsPlugin/Private/ABI/Adapter.hpp"
#include "Graphite/Logger.hpp"

namespace Beaver::API::Testing::LogsPluginTestingKit {

namespace LogEntry {

using Data = std::array<std::string, 4>;

inline constexpr std::string_view GetTimestamp(Data const& data) noexcept
{
    return data[0];
}
inline constexpr std::string_view GetChannel(Data const& data) noexcept
{
    return data[1];
}
inline constexpr std::string_view GetLevel(Data const& data) noexcept
{
    return data[2];
}
inline constexpr std::string_view GetPayload(Data const& data) noexcept
{
    return data[3];
}

} // namespace LogEntry

class ILogsPluginTestWrapper
{
public:
    virtual ~ILogsPluginTestWrapper() = default;
    ILogsPluginTestWrapper() = default;

    virtual void Setup(std::filesystem::path const& plugin_home_path) = 0;
    virtual void Teardown() = 0;
    virtual void WriteLogEntryToImportFile(LogEntry::Data const& header, LogEntry::Data const& entry) = 0;
    virtual void OnLogsGenerationProcessDone() = 0;
    virtual Beaver::API::LogsPlugin::IBeaverLogsPlugin& GetLogsPlugin() = 0;
    virtual std::filesystem::path GetImportLogsFilePath() const = 0;
};

struct TestConfiguration
{
    std::size_t logs_count{128};
    std::uint32_t seed{69420};
};

template <typename TWrapper>
class LogsPluginTestFixture : public ::testing::Test
{
protected:
    explicit LogsPluginTestFixture(TestConfiguration const& config = TestConfiguration{})
        : m_config(config)
    {
    }

    void SetUp() override
    {
        Graphite::Logger::DisableAllScopes();

        auto const timestamp = std::chrono::steady_clock::now().time_since_epoch().count();
        auto const nonce = std::random_device{}();
        std::size_t attempt{0};
        do
        {
            m_tmp_path = std::filesystem::temp_directory_path() /
                         ("beaver_test_" + std::to_string(timestamp) + "_" + std::to_string(nonce) +
                          "_" + std::to_string(attempt));
            ++attempt;
        } while (!std::filesystem::create_directory(m_tmp_path));

        m_wrapper = std::make_unique<TWrapper>();
        m_wrapper->Setup(m_tmp_path);
        SetupLogsData();

        m_wrapper->GetLogsPlugin().ImportLogs(m_wrapper->GetImportLogsFilePath());
    }

    void TearDown() override
    {
        if (m_wrapper)
        {
            m_wrapper->Teardown();
            m_wrapper.reset();
        }
        TeardownLogsData();

        if (std::filesystem::exists(m_tmp_path))
        {
            std::filesystem::remove_all(m_tmp_path);
        }
    }

    void SetupLogsData()
    {
        static constexpr LogEntry::Data header{"Timestamp", "Channel", "Level", "Payload"};
        static constexpr std::array<std::string_view, 4> channels = {
            "Channel1", "Channel2", "Channel3", "Channel4"};
        static constexpr std::array<std::string_view, 4> levels = {
            "info", "error", "debug", "trace"};

        std::mt19937 gen(m_config.seed);
        std::uniform_int_distribution<> level_dist(0, static_cast<int>(levels.size() - 1));
        std::uniform_int_distribution<> channel_dist(0, static_cast<int>(channels.size() - 1));

        using namespace std::string_literals;

        m_generated_logs.clear();
        m_generated_logs.reserve(m_config.logs_count);

        for (std::size_t log_idx = 1; log_idx <= m_config.logs_count; ++log_idx)
        {
            auto const seconds_since_noon = log_idx - 1;
            auto const hour = 12 + seconds_since_noon / 3600;
            auto const minute = (seconds_since_noon % 3600) / 60;
            auto const second = seconds_since_noon % 60;
            std::ostringstream timestamp;
            timestamp << "2026-01-01 " << std::setfill('0') << std::setw(2) << hour << ':'
                      << std::setw(2) << minute << ':' << std::setw(2) << second;

            m_generated_logs.push_back(
                LogEntry::Data{
                    timestamp.str(),
                    std::string(channels[static_cast<std::size_t>(channel_dist(gen))]),
                    std::string(levels[static_cast<std::size_t>(level_dist(gen))]),
                    "Dummy log entry number "s + std::to_string(log_idx) +
                        " ---------------------------"});

            m_wrapper->WriteLogEntryToImportFile(header, m_generated_logs.back());
        }
        m_wrapper->OnLogsGenerationProcessDone();
    }

    void TeardownLogsData() { m_generated_logs.clear(); }

    // --- Reusable Test Implementations ---

    void RunTestIO()
    {
        auto& logs_plugin = m_wrapper->GetLogsPlugin();
        EXPECT_EQ(logs_plugin.GetTotalLogs(), m_generated_logs.size());

        static std::vector<Beaver::API::LogsPlugin::Range> const ranges{{0, 2}, {2, 5}};
        Beaver::API::LogsPlugin::Private::ABI::Unsafe::IndexToLogRowMap index_to_log_row_map{};

        logs_plugin.GetLogs(
            ranges,
            +[](void* user_data,
                std::size_t const index,
                Beaver::API::LogsPlugin::Private::ABI::Safe::LogRowData const* data) {
                auto& logs = *static_cast<decltype(index_to_log_row_map)*>(user_data);

                auto& log = logs[index];
                log.data.clear();
                log.data.reserve(data->size);

                for (auto const& value : std::span{data->data, data->size})
                {
                    log.data.emplace_back(value.data, value.size);
                }
            },
            +[](void* user_data,
                std::size_t const index,
                Beaver::API::LogsPlugin::Private::ABI::Safe::LogRowMetadata const* metadata) {
                auto& logs = *static_cast<decltype(index_to_log_row_map)*>(user_data);

                logs[index].metadata =
                    Beaver::API::LogsPlugin::Private::ABI::Adapter::ToNative(*metadata);
            },
            &index_to_log_row_map);

        static std::initializer_list<std::size_t> const target_indices{0u, 1u, 2u, 3u, 4u};
        for (auto const index : target_indices)
        {
            ASSERT_TRUE(index_to_log_row_map.contains(index)) << "Missing imported index: " << index;
            auto const& plugin_log = index_to_log_row_map.at(index);
            auto const& generated_log = m_generated_logs[index];

            EXPECT_TRUE(
                plugin_log.data.size() == generated_log.size() ||
                (plugin_log.data.size() == generated_log.size() + 1 && plugin_log.data.back().empty()));
            for (std::size_t field_idx = 0; field_idx < generated_log.size(); ++field_idx)
            {
                EXPECT_EQ(plugin_log.data[field_idx], generated_log[field_idx]);
            }
        }
    }

    void RunTestReadAllLogs()
    {
        auto& logs_plugin = m_wrapper->GetLogsPlugin();
        const std::size_t total_logs = logs_plugin.GetTotalLogs();
        EXPECT_EQ(total_logs, m_generated_logs.size());

        if (total_logs == 0)
        {
            return;
        }

        std::vector<Beaver::API::LogsPlugin::Range> const ranges{{0, total_logs}};

        Beaver::API::LogsPlugin::Private::ABI::Unsafe::IndexToLogRowMap index_to_log_row_map{};

        logs_plugin.GetLogs(
            ranges,
            +[](void* user_data,
                std::size_t const index,
                Beaver::API::LogsPlugin::Private::ABI::Safe::LogRowData const* data) {
                auto& logs = *static_cast<decltype(index_to_log_row_map)*>(user_data);

                auto& log = logs[index];
                log.data.clear();
                log.data.reserve(data->size);

                for (auto const& value : std::span{data->data, data->size})
                {
                    log.data.emplace_back(value.data, value.size);
                }
            },
            +[](void* user_data,
                std::size_t const index,
                Beaver::API::LogsPlugin::Private::ABI::Safe::LogRowMetadata const* metadata) {
                auto& logs = *static_cast<decltype(index_to_log_row_map)*>(user_data);

                logs[index].metadata =
                    Beaver::API::LogsPlugin::Private::ABI::Adapter::ToNative(*metadata);
            },
            &index_to_log_row_map);

        for (std::size_t index = 0; index < total_logs; ++index)
        {
            ASSERT_TRUE(index_to_log_row_map.contains(index)) << "Missing log at index: " << index;
            auto const& plugin_log = index_to_log_row_map.at(index);
            auto const& generated_log = m_generated_logs[index];

            EXPECT_TRUE(
                plugin_log.data.size() == generated_log.size() ||
                (plugin_log.data.size() == generated_log.size() + 1 && plugin_log.data.back().empty()))
                << "Size mismatch at index: " << index;
            for (std::size_t field_idx = 0; field_idx < generated_log.size(); ++field_idx)
            {
                EXPECT_EQ(plugin_log.data[field_idx], generated_log[field_idx])
                    << "Mismatch at index " << index << ", field " << field_idx;
            }
        }
    }

    void RunTestOutOfBoundsQuery()
    {
        auto& logs_plugin = m_wrapper->GetLogsPlugin();
        const std::size_t total_logs = logs_plugin.GetTotalLogs();
        std::vector<Beaver::API::LogsPlugin::Range> const ranges{{total_logs + 10, total_logs + 20}};

        Beaver::API::LogsPlugin::Private::ABI::Unsafe::IndexToLogRowMap index_to_log_row_map{};

        logs_plugin.GetLogs(
            ranges,
            +[](void* user_data,
                std::size_t const index,
                Beaver::API::LogsPlugin::Private::ABI::Safe::LogRowData const* data) {
                auto& logs = *static_cast<decltype(index_to_log_row_map)*>(user_data);

                auto& log = logs[index];
                log.data.clear();
                log.data.reserve(data->size);

                for (auto const& value : std::span{data->data, data->size})
                {
                    log.data.emplace_back(value.data, value.size);
                }
            },
            +[](void* user_data,
                std::size_t const index,
                Beaver::API::LogsPlugin::Private::ABI::Safe::LogRowMetadata const* metadata) {
                auto& logs = *static_cast<decltype(index_to_log_row_map)*>(user_data);

                logs[index].metadata =
                    Beaver::API::LogsPlugin::Private::ABI::Adapter::ToNative(*metadata);
            },
            &index_to_log_row_map);
        EXPECT_TRUE(index_to_log_row_map.empty());
    }

    void RunTestBoundaryAndEmptyRanges()
    {
        auto& logs_plugin = m_wrapper->GetLogsPlugin();
        if (m_generated_logs.empty())
        {
            GTEST_SKIP() << "Boundary range test requires at least one generated log";
        }

        std::vector<Beaver::API::LogsPlugin::Range> const ranges{
            {0, 1},
            {m_generated_logs.size() - 1, m_generated_logs.size()},
            {m_generated_logs.size(), m_generated_logs.size()},
            {m_generated_logs.size() + 1, m_generated_logs.size() + 2}};

        Beaver::API::LogsPlugin::Private::ABI::Unsafe::IndexToLogRowMap rows{};
        logs_plugin.GetLogs(
            ranges,
            +[](void* user_data,
                std::size_t const index,
                Beaver::API::LogsPlugin::Private::ABI::Safe::LogRowData const* data) {
                auto& logs = *static_cast<decltype(rows)*>(user_data);
                auto& row = logs[index];
                row.data.clear();
                row.data.reserve(data->size);
                for (auto const& value : std::span{data->data, data->size})
                {
                    row.data.emplace_back(value.data, value.size);
                }
            },
            +[](void* user_data,
                std::size_t const index,
                Beaver::API::LogsPlugin::Private::ABI::Safe::LogRowMetadata const* metadata) {
                auto& logs = *static_cast<decltype(rows)*>(user_data);
                logs[index].metadata =
                    Beaver::API::LogsPlugin::Private::ABI::Adapter::ToNative(*metadata);
            },
            &rows);

        EXPECT_TRUE(rows.contains(0));
        EXPECT_TRUE(rows.contains(m_generated_logs.size() - 1));
        EXPECT_FALSE(rows.contains(m_generated_logs.size()));
    }

    void RunTestEmptyAndOverlappingRanges()
    {
        auto& logs_plugin = m_wrapper->GetLogsPlugin();
        std::vector<Beaver::API::LogsPlugin::Range> const ranges{{1, 4}, {3, 5}, {10, 10}};

        Beaver::API::LogsPlugin::Private::ABI::Unsafe::IndexToLogRowMap index_to_log_row_map{};

        logs_plugin.GetLogs(
            ranges,
            +[](void* user_data,
                std::size_t const index,
                Beaver::API::LogsPlugin::Private::ABI::Safe::LogRowData const* data) {
                auto& logs = *static_cast<decltype(index_to_log_row_map)*>(user_data);

                auto& log = logs[index];
                log.data.clear();
                log.data.reserve(data->size);

                for (auto const& value : std::span{data->data, data->size})
                {
                    log.data.emplace_back(value.data, value.size);
                }
            },
            +[](void* user_data,
                std::size_t const index,
                Beaver::API::LogsPlugin::Private::ABI::Safe::LogRowMetadata const* metadata) {
                auto& logs = *static_cast<decltype(index_to_log_row_map)*>(user_data);

                logs[index].metadata =
                    Beaver::API::LogsPlugin::Private::ABI::Adapter::ToNative(*metadata);
            },
            &index_to_log_row_map);

        static std::initializer_list<std::size_t> const expected_indices{1u, 2u, 3u, 4u};
        for (auto const index : expected_indices)
        {
            EXPECT_TRUE(index_to_log_row_map.contains(index));
        }
        EXPECT_FALSE(index_to_log_row_map.contains(10));
    }

    void RunTestMetadataAndHeader()
    {
        auto& logs_plugin = m_wrapper->GetLogsPlugin();
        EXPECT_FALSE(logs_plugin.GetDisplayName().empty());
        EXPECT_FALSE(logs_plugin.GetDirectoryName().empty());

        auto const table_header = logs_plugin.GetTableHeader();
        EXPECT_FALSE(table_header.empty());
        EXPECT_TRUE(
            table_header.size() == m_generated_logs.front().size() ||
            (table_header.size() == m_generated_logs.front().size() + 1 &&
             table_header.back().display_name.starts_with("Raw Log")));
    }

    void RunTestGeneratedDataIntegrity()
    {
        for (std::size_t index = 0; index < m_generated_logs.size(); ++index)
        {
            auto const& log = m_generated_logs[index];
            auto const timestamp = LogEntry::GetTimestamp(log);
            ASSERT_EQ(timestamp.size(), 19u) << "Timestamp at index " << index;
            EXPECT_EQ(timestamp[10], ' ');
            EXPECT_EQ(timestamp[13], ':');
            EXPECT_EQ(timestamp[16], ':');

            for (auto const position : {0u, 1u, 2u, 3u, 5u, 6u, 8u, 9u, 11u, 12u, 14u, 15u, 17u, 18u})
            {
                EXPECT_TRUE(std::isdigit(static_cast<unsigned char>(timestamp[position])))
                    << "Timestamp at index " << index << " contains an invalid digit";
            }

            EXPECT_FALSE(LogEntry::GetChannel(log).empty());
            EXPECT_FALSE(LogEntry::GetLevel(log).empty());
            EXPECT_FALSE(LogEntry::GetPayload(log).empty());
        }
    }

    void RunTestNavigationAPI()
    {
        auto& logs_plugin = m_wrapper->GetLogsPlugin();
        if (m_generated_logs.empty())
        {
            GTEST_SKIP() << "Navigation test requires at least one generated log";
        }

        Graphite::Common::Utility::UniqueID const filter_id{
            Graphite::Common::Utility::UniqueID::GetDefault()};

        if (m_generated_logs.size() > 1)
        {
            auto next_index = logs_plugin.GetNextLog(filter_id, 0);
            ASSERT_TRUE(next_index.has_value());
            EXPECT_GT(*next_index, 0);
        }

        const std::size_t last_index = logs_plugin.GetTotalLogs();
        auto out_of_bounds_next = logs_plugin.GetNextLog(filter_id, last_index);
        EXPECT_EQ(out_of_bounds_next, 0);

        if (m_generated_logs.size() > 1)
        {
            auto prev_index = logs_plugin.GetPrevLog(filter_id, last_index);
            ASSERT_TRUE(prev_index.has_value());
            EXPECT_LT(*prev_index, last_index);
        }

        auto out_of_bounds_prev = logs_plugin.GetPrevLog(filter_id, 0);
        EXPECT_EQ(out_of_bounds_prev, logs_plugin.GetTotalLogs() - 1);
    }

    void RunTestColumnSearchNavigation()
    {
        auto& logs_plugin = m_wrapper->GetLogsPlugin();
        auto const table_header = logs_plugin.GetTableHeader();
        if (m_generated_logs.empty() || table_header.size() < 3)
        {
            GTEST_SKIP() << "Column search requires generated logs and parsed columns";
        }

        std::string query{LogEntry::GetLevel(m_generated_logs.front())};
        std::transform(query.begin(), query.end(), query.begin(), [](unsigned char character) {
            return static_cast<char>(std::toupper(character));
        });

        auto const level_column =
            std::find_if(table_header.begin(), table_header.end(), [](auto const& column) {
                return column.display_name == "Level";
            });
        ASSERT_NE(level_column, table_header.end());

        auto const expected_index =
            std::find_if(m_generated_logs.begin(), m_generated_logs.end(), [&](auto const& entry) {
                auto const level = LogEntry::GetLevel(entry);
                return std::equal(
                    level.begin(), level.end(), query.begin(), query.end(), [](char lhs, char rhs) {
                        return std::tolower(static_cast<unsigned char>(lhs)) ==
                               std::tolower(static_cast<unsigned char>(rhs));
                    });
            });
        ASSERT_NE(expected_index, m_generated_logs.end());

        auto const found =
            logs_plugin.SearchNextLog(level_column->id, query, logs_plugin.GetTotalLogs() - 1);
        ASSERT_TRUE(found.has_value());
        EXPECT_EQ(*found, static_cast<std::size_t>(expected_index - m_generated_logs.begin()));
        auto const previous = logs_plugin.SearchPrevLog(level_column->id, query, *found);
        ASSERT_TRUE(previous.has_value());
        EXPECT_TRUE(
            std::equal(
                LogEntry::GetLevel(m_generated_logs[*previous]).begin(),
                LogEntry::GetLevel(m_generated_logs[*previous]).end(),
                query.begin(),
                query.end(),
                [](char lhs, char rhs) {
                    return std::tolower(static_cast<unsigned char>(lhs)) ==
                           std::tolower(static_cast<unsigned char>(rhs));
                }))
            << "Backward search should ignore case";
        auto const expected_regex_index =
            std::find_if(m_generated_logs.begin(), m_generated_logs.end(), [](auto const& entry) {
                return LogEntry::GetLevel(entry) == "error";
            });
        ASSERT_NE(expected_regex_index, m_generated_logs.end());
        auto const regex_match =
            logs_plugin.SearchNextLog(level_column->id, "^e[r]?ror$", logs_plugin.GetTotalLogs() - 1);
        ASSERT_TRUE(regex_match.has_value());
        EXPECT_EQ(
            *regex_match, static_cast<std::size_t>(expected_regex_index - m_generated_logs.begin()));
        EXPECT_FALSE(logs_plugin.SearchNextLog(level_column->id, "[", 0).has_value());
        EXPECT_FALSE(logs_plugin
                         .SearchNextLog(
                             level_column->id, "ERROR", logs_plugin.GetTotalLogs() - 1, false, true)
                         .has_value());
        EXPECT_FALSE(logs_plugin
                         .SearchNextLog(
                             level_column->id, "e.*or", logs_plugin.GetTotalLogs() - 1, true, false)
                         .has_value());

        auto const expected_not_query_index =
            std::find_if(m_generated_logs.begin(), m_generated_logs.end(), [&](auto const& entry) {
                auto const level = LogEntry::GetLevel(entry);
                return !std::equal(
                    level.begin(), level.end(), query.begin(), query.end(), [](char lhs, char rhs) {
                        return std::tolower(static_cast<unsigned char>(lhs)) ==
                               std::tolower(static_cast<unsigned char>(rhs));
                    });
            });
        ASSERT_NE(expected_not_query_index, m_generated_logs.end());
        auto const inverted_match = logs_plugin.SearchNextLog(
            level_column->id, query, logs_plugin.GetTotalLogs() - 1, true, true, true);
        ASSERT_TRUE(inverted_match.has_value());
        EXPECT_EQ(
            *inverted_match,
            static_cast<std::size_t>(expected_not_query_index - m_generated_logs.begin()));

        EXPECT_FALSE(logs_plugin.SearchNextLog(level_column->id, "not-present", 0).has_value());
        EXPECT_FALSE(logs_plugin.SearchNextLog(level_column->id, "", 0).has_value());
    }

    void RunTestFilterLifecycle()
    {
        auto& logs_plugin = m_wrapper->GetLogsPlugin();
        const std::size_t initial_total = logs_plugin.GetTotalLogs();

        logs_plugin.ApplyFilters({}, {});
        EXPECT_LE(logs_plugin.GetTotalLogs(), initial_total);

        logs_plugin.DisableFilters();
        EXPECT_EQ(logs_plugin.GetTotalLogs(), initial_total);
    }

    void RunTestAllLogsScopeAndSourceMapping()
    {
        auto& logs_plugin = m_wrapper->GetLogsPlugin();
        auto const header = logs_plugin.GetTableHeader();
        auto const level_column = std::find_if(header.begin(), header.end(), [](auto const& column) {
            return column.display_name == "Level";
        });
        ASSERT_NE(level_column, header.end());

        auto const level_column_index =
            static_cast<std::size_t>(std::distance(header.begin(), level_column));
        auto const filter_id = Beaver::API::LogsPlugin::UniqueID::Generate();
        auto const highlight_id = Beaver::API::LogsPlugin::UniqueID::Generate();

        Beaver::API::LogsPlugin::Private::ABI::Unsafe::Condition error_condition;
        error_condition.column_index = level_column_index;
        error_condition.data = "error";
        error_condition[Beaver::API::LogsPlugin::EConditionFlag::IsEquals] = true;
        error_condition[Beaver::API::LogsPlugin::EConditionFlag::IsCaseSensitive] = true;

        Beaver::API::LogsPlugin::Filter error_filter;
        error_filter.id = filter_id;
        error_filter.conditions = {error_condition};
        error_filter.priority = 10;

        Beaver::API::LogsPlugin::Private::ABI::Unsafe::Condition debug_condition;
        debug_condition.column_index = level_column_index;
        debug_condition.data = "debug";
        debug_condition[Beaver::API::LogsPlugin::EConditionFlag::IsEquals] = true;
        debug_condition[Beaver::API::LogsPlugin::EConditionFlag::IsCaseSensitive] = true;

        Beaver::API::LogsPlugin::Filter debug_highlight;
        debug_highlight.id = highlight_id;
        debug_highlight.conditions = {debug_condition};
        debug_highlight.priority = 20;
        debug_highlight.highlight_only = true;

        logs_plugin.ApplyFilters(std::array{error_filter}, std::array{debug_highlight});

        auto const filtered_total = logs_plugin.GetTotalLogs();
        auto const all_total = logs_plugin.GetTotalLogs(Beaver::API::LogsPlugin::ELogsScope::All);
        EXPECT_GT(filtered_total, 0);
        EXPECT_LT(filtered_total, all_total);
        EXPECT_EQ(all_total, m_generated_logs.size());
        EXPECT_EQ(
            logs_plugin.GetFilterMatchCount(filter_id),
            static_cast<std::size_t>(std::ranges::count_if(m_generated_logs, [](auto const& log) {
                return LogEntry::GetLevel(log) == "error";
            })));
        EXPECT_EQ(
            logs_plugin.GetFilterMatchCount(highlight_id),
            static_cast<std::size_t>(std::ranges::count_if(m_generated_logs, [](auto const& log) {
                return LogEntry::GetLevel(log) == "debug";
            })));

        struct Rows
        {
            std::unordered_map<std::size_t, std::size_t> source_by_view{};
            std::unordered_map<std::size_t, Beaver::API::LogsPlugin::Private::ABI::Unsafe::LogRowMetadata>
                metadata_by_view{};
        } filtered_rows;

        logs_plugin.GetLogs(
            std::array{Beaver::API::LogsPlugin::Range{.begin = 0, .end = filtered_total}},
            +[](void*, std::size_t, Beaver::API::LogsPlugin::LogRowData const*) {},
            +[](void* user_data,
                std::size_t const index,
                Beaver::API::LogsPlugin::LogRowMetadata const* metadata) {
                auto& rows = *static_cast<Rows*>(user_data);
                rows.source_by_view[index] = metadata->source_index;
                rows.metadata_by_view[index] =
                    Beaver::API::LogsPlugin::Private::ABI::Adapter::ToNative(*metadata);
            },
            &filtered_rows);

        for (auto const& [view_index, source_index] : filtered_rows.source_by_view)
        {
            ASSERT_LT(source_index, m_generated_logs.size());
            EXPECT_EQ(LogEntry::GetLevel(m_generated_logs[source_index]), "error")
                << "filtered view index " << view_index;
            EXPECT_EQ(filtered_rows.metadata_by_view.at(view_index).filter_id, filter_id);
        }

        std::unordered_map<std::size_t, Beaver::API::LogsPlugin::Private::ABI::Unsafe::LogRowMetadata> all_metadata;
        logs_plugin.GetLogs(
            std::array{Beaver::API::LogsPlugin::Range{.begin = 0, .end = all_total}},
            +[](void*, std::size_t, Beaver::API::LogsPlugin::LogRowData const*) {},
            +[](void* user_data,
                std::size_t const index,
                Beaver::API::LogsPlugin::LogRowMetadata const* metadata) {
                auto& rows = *static_cast<decltype(all_metadata)*>(user_data);
                rows[index] = Beaver::API::LogsPlugin::Private::ABI::Adapter::ToNative(*metadata);
            },
            &all_metadata,
            Beaver::API::LogsPlugin::ELogsScope::All);

        for (std::size_t index = 0; index < all_total; ++index)
        {
            ASSERT_TRUE(all_metadata.contains(index));
            EXPECT_EQ(all_metadata.at(index).source_index, index);
            if (LogEntry::GetLevel(m_generated_logs[index]) == "debug")
            {
                EXPECT_EQ(all_metadata.at(index).highlight_id, highlight_id);
            }
        }
    }

    void RunTestOperationStatus()
    {
        auto& logs_plugin = m_wrapper->GetLogsPlugin();
        EXPECT_LE(logs_plugin.GetLogsOperationProgress(), logs_plugin.GetLogsOperationTarget());
        auto const unit = logs_plugin.GetLogsOperationUnit();
        EXPECT_TRUE(
            unit == Beaver::API::LogsPlugin::ELogsOperationUnit::Logs ||
            unit == Beaver::API::LogsPlugin::ELogsOperationUnit::Bytes ||
            unit == Beaver::API::LogsPlugin::ELogsOperationUnit::None);
    }

    void RunTestOperationCancellation()
    {
        auto& logs_plugin = m_wrapper->GetLogsPlugin();
        logs_plugin.ResetOperationCancellation();
        EXPECT_FALSE(logs_plugin.IsOperationCancellationRequested());

        logs_plugin.RequestOperationCancellation();
        EXPECT_TRUE(logs_plugin.IsOperationCancellationRequested());

        auto const header = logs_plugin.GetTableHeader();
        auto const level_column = std::find_if(header.begin(), header.end(), [](auto const& column) {
            return column.display_name == "Level";
        });
        ASSERT_NE(level_column, header.end());
        EXPECT_FALSE(
            logs_plugin.SearchNextLog(level_column->id, "info", logs_plugin.GetTotalLogs() - 1)
                .has_value());

        auto const total_before_filter = logs_plugin.GetTotalLogs();
        logs_plugin.ApplyFilters({}, {});
        EXPECT_EQ(logs_plugin.GetTotalLogs(), total_before_filter);

        logs_plugin.ImportLogs(m_wrapper->GetImportLogsFilePath());
        EXPECT_EQ(logs_plugin.GetTotalLogs(), 0);

        logs_plugin.ResetOperationCancellation();
        EXPECT_FALSE(logs_plugin.IsOperationCancellationRequested());
    }

    void RunTestEnableDisableLifecycle()
    {
        auto& logs_plugin = m_wrapper->GetLogsPlugin();
        Beaver::API::LogsPlugin::Private::ABI::Unsafe::OnEnableData enable_data{};
        logs_plugin.OnEnable(enable_data);

        Beaver::API::LogsPlugin::Private::ABI::Unsafe::OnDisableData disable_data{};
        logs_plugin.OnDisable(disable_data);
    }

    std::filesystem::path m_tmp_path{};
    std::unique_ptr<ILogsPluginTestWrapper> m_wrapper{};
    TestConfiguration m_config{};
    std::vector<LogEntry::Data> m_generated_logs{};
};

} // namespace Beaver::API::Testing::LogsPluginTestingKit

/// Macro accepting a whole TestConfiguration struct via variadic arguments
#define BEAVER_DEFINE_LOGS_PLUGIN_TESTS(TWrapper, ...)                                         \
    namespace {                                                                                \
    struct TWrapper##_LoggerAutoShutdown                                                       \
    {                                                                                          \
        ~TWrapper##_LoggerAutoShutdown() { Graphite::Logger::GetLogger().Shutdown(); }         \
    };                                                                                         \
    static TWrapper##_LoggerAutoShutdown logger_auto_shutdown_##TWrapper;                      \
    }                                                                                          \
                                                                                               \
    class TWrapper##_LogsPluginTest                                                            \
        : public ::Beaver::API::Testing::LogsPluginTestingKit::LogsPluginTestFixture<TWrapper> \
    {                                                                                          \
    public:                                                                                    \
        TWrapper##_LogsPluginTest()                                                            \
            : ::Beaver::API::Testing::LogsPluginTestingKit::LogsPluginTestFixture<TWrapper>(   \
                  ::Beaver::API::Testing::LogsPluginTestingKit::TestConfiguration __VA_ARGS__) \
        {                                                                                      \
        }                                                                                      \
    };                                                                                         \
                                                                                               \
    TEST_F(TWrapper##_LogsPluginTest, TestIO)                                                  \
    {                                                                                          \
        this->RunTestIO();                                                                     \
    }                                                                                          \
    TEST_F(TWrapper##_LogsPluginTest, TestReadAllLogs)                                         \
    {                                                                                          \
        this->RunTestReadAllLogs();                                                            \
    }                                                                                          \
    TEST_F(TWrapper##_LogsPluginTest, TestOutOfBoundsQuery)                                    \
    {                                                                                          \
        this->RunTestOutOfBoundsQuery();                                                       \
    }                                                                                          \
    TEST_F(TWrapper##_LogsPluginTest, TestBoundaryAndEmptyRanges)                              \
    {                                                                                          \
        this->RunTestBoundaryAndEmptyRanges();                                                 \
    }                                                                                          \
    TEST_F(TWrapper##_LogsPluginTest, TestEmptyAndOverlappingRanges)                           \
    {                                                                                          \
        this->RunTestEmptyAndOverlappingRanges();                                              \
    }                                                                                          \
    TEST_F(TWrapper##_LogsPluginTest, TestMetadataAndHeader)                                   \
    {                                                                                          \
        this->RunTestMetadataAndHeader();                                                      \
    }                                                                                          \
    TEST_F(TWrapper##_LogsPluginTest, TestGeneratedDataIntegrity)                              \
    {                                                                                          \
        this->RunTestGeneratedDataIntegrity();                                                 \
    }                                                                                          \
    TEST_F(TWrapper##_LogsPluginTest, TestNavigationAPI)                                       \
    {                                                                                          \
        this->RunTestNavigationAPI();                                                          \
    }                                                                                          \
    TEST_F(TWrapper##_LogsPluginTest, TestColumnSearchNavigation)                              \
    {                                                                                          \
        this->RunTestColumnSearchNavigation();                                                 \
    }                                                                                          \
    TEST_F(TWrapper##_LogsPluginTest, TestFilterLifecycle)                                     \
    {                                                                                          \
        this->RunTestFilterLifecycle();                                                        \
    }                                                                                          \
    TEST_F(TWrapper##_LogsPluginTest, TestAllLogsScopeAndSourceMapping)                        \
    {                                                                                          \
        this->RunTestAllLogsScopeAndSourceMapping();                                           \
    }                                                                                          \
    TEST_F(TWrapper##_LogsPluginTest, TestOperationStatus)                                     \
    {                                                                                          \
        this->RunTestOperationStatus();                                                        \
    }                                                                                          \
    TEST_F(TWrapper##_LogsPluginTest, TestOperationCancellation)                               \
    {                                                                                          \
        this->RunTestOperationCancellation();                                                  \
    }                                                                                          \
    TEST_F(TWrapper##_LogsPluginTest, TestEnableDisableLifecycle)                              \
    {                                                                                          \
        this->RunTestEnableDisableLifecycle();                                                 \
    }
