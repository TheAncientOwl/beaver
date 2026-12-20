/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file SQLiteStorageTest.cpp
/// @author Alexandru Delegeanu
/// @version 9.8
/// @brief Logs::Text::RegexTaggedTextFile::::SQLiteStorage Google Test Suite
///

#include <chrono>
#include <filesystem>
#include <random>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "Graphite/Logger.hpp"
#include "SQLite/SQLiteStorage.hpp"

using namespace Beaver::Plugins::Logs::RegexTaggedTextFile;

namespace {
struct LoggerAutoShutdown
{
    ~LoggerAutoShutdown() { Graphite::Logger::GetLogger().Shutdown(); }
};
static LoggerAutoShutdown logger_auto_shutdown;
} // namespace

class RegexTaggedTextFile_SQLiteStorageTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        Graphite::Logger::DisableAllScopes();

        auto const timestamp = std::chrono::steady_clock::now().time_since_epoch().count();
        m_database_path = std::filesystem::temp_directory_path() /
                          ("beaver_regex_tagged_text_file_sqlite_" + std::to_string(timestamp) +
                           "_" + std::to_string(std::random_device{}()) + ".db");
        std::filesystem::remove(m_database_path);
    }

    void TearDown() override
    {
        m_storage.Close();
        std::filesystem::remove(m_database_path);
    }

    void OpenStorage(std::size_t id_offset = 0)
    {
        ASSERT_TRUE(m_storage.Open(m_database_path, {"field_a", "field_b"}, id_offset));
        ASSERT_TRUE(m_storage.BeginTransaction());
    }

    std::filesystem::path m_database_path{};
    SQLiteStorage m_storage{};
};

TEST_F(RegexTaggedTextFile_SQLiteStorageTest, WritesRowsWithConfiguredIdOffset)
{
    OpenStorage(100);

    // Flattened 1D vector (2 rows * 2 fields)
    std::vector<std::string_view> rows{"first", "one", "second", "two"};
    std::size_t const field_count = 2;
    std::vector<Data::FilteredLog> filtered_logs;

    ASSERT_TRUE(m_storage.WriteChunk(rows, 2, field_count, filtered_logs));
    ASSERT_TRUE(m_storage.Commit());

    ASSERT_EQ(filtered_logs.size(), 2);
    EXPECT_EQ(filtered_logs[0].log_id, 100);
    EXPECT_EQ(filtered_logs[1].log_id, 101);
}

TEST_F(RegexTaggedTextFile_SQLiteStorageTest, WritesRowsWithSingleWriterPath)
{
    OpenStorage(100);

    std::vector<std::string_view> rows{"first", "one", "second", "two"};
    std::size_t const field_count = 2;

    ASSERT_TRUE(m_storage.WriteChunkSingleWriter(rows, 2, field_count));
    ASSERT_TRUE(m_storage.Commit());

    std::vector<std::size_t> ids;
    std::vector<std::string> values;
    ASSERT_TRUE(
        m_storage.ReadRowsViews([&](std::size_t const id, std::vector<std::string_view> const& row) {
            ids.push_back(id);
            values.emplace_back(row.at(0));
            return true;
        }));
    EXPECT_EQ(ids, (std::vector<std::size_t>{100, 101}));
    EXPECT_EQ(values, (std::vector<std::string>{"first", "second"}));
}

TEST_F(RegexTaggedTextFile_SQLiteStorageTest, ReadsRowsFromHalfOpenRanges)
{
    OpenStorage(100);

    std::vector<std::string_view> rows{"first", "one", "second", "two", "third", "three"};
    std::size_t const field_count = 2;
    std::vector<Data::FilteredLog> filtered_logs;
    ASSERT_TRUE(m_storage.WriteChunk(rows, 3, field_count, filtered_logs));
    ASSERT_TRUE(m_storage.Commit());

    std::vector<std::string> second_row;
    std::vector<std::string> third_row;
    std::vector<std::pair<std::size_t, std::vector<std::string>*>> destinations{
        {101, &second_row}, {102, &third_row}};
    ASSERT_TRUE(m_storage.ReadRowsByIDsInto({{.begin = 101, .end = 103}}, destinations));

    EXPECT_EQ(second_row, (std::vector<std::string>{"second", "two"}));
    EXPECT_EQ(third_row, (std::vector<std::string>{"third", "three"}));
}

TEST_F(RegexTaggedTextFile_SQLiteStorageTest, ReadsRowsIntoExistingVectors)
{
    OpenStorage(100);

    std::vector<std::string_view> rows{"first", "one", "second", "two"};
    std::size_t const field_count = 2;
    std::vector<Data::FilteredLog> filtered_logs;
    ASSERT_TRUE(m_storage.WriteChunk(rows, 2, field_count, filtered_logs));
    ASSERT_TRUE(m_storage.Commit());

    std::vector<std::string> output{"stale", "data"};
    output.reserve(8);
    auto const* const output_storage = output.data();
    std::vector<std::pair<std::size_t, std::vector<std::string>*>> destinations{{100, &output}};

    ASSERT_TRUE(m_storage.ReadRowsByIDsInto({{.begin = 100, .end = 102}}, destinations));

    EXPECT_EQ(output, (std::vector<std::string>{"first", "one"}));
    EXPECT_EQ(output.data(), output_storage);
}

TEST_F(RegexTaggedTextFile_SQLiteStorageTest, ReadsMultipleRangesAndIgnoresEmptyRanges)
{
    OpenStorage();

    std::vector<std::string_view> rows{"zero", "0", "one", "1", "two", "2", "three", "3"};
    std::size_t const field_count = 2;
    std::vector<Data::FilteredLog> filtered_logs;
    ASSERT_TRUE(m_storage.WriteChunk(rows, 4, field_count, filtered_logs));
    ASSERT_TRUE(m_storage.Commit());

    std::vector<std::string> one_row;
    std::vector<std::string> three_row;
    std::vector<std::pair<std::size_t, std::vector<std::string>*>> destinations{
        {1, &one_row}, {3, &three_row}};
    ASSERT_TRUE(m_storage.ReadRowsByIDsInto(
        {{.begin = 1, .end = 2}, {.begin = 3, .end = 3}, {.begin = 3, .end = 4}}, destinations));

    EXPECT_EQ(one_row, (std::vector<std::string>{"one", "1"}));
    EXPECT_EQ(three_row, (std::vector<std::string>{"three", "3"}));
}

TEST_F(RegexTaggedTextFile_SQLiteStorageTest, ReadsAllRowsInIdOrder)
{
    OpenStorage(50);

    std::vector<std::string_view> rows{"first", "one", "second", "two"};
    std::size_t const field_count = 2;
    std::vector<Data::FilteredLog> filtered_logs;
    ASSERT_TRUE(m_storage.WriteChunk(rows, 2, field_count, filtered_logs));
    ASSERT_TRUE(m_storage.Commit());

    std::vector<std::size_t> ids;
    std::vector<std::string> values;
    ASSERT_TRUE(
        m_storage.ReadRowsViews([&](std::size_t const id, std::vector<std::string_view> const& row) {
            ids.push_back(id);
            values.emplace_back(row.at(0));
            return true;
        }));

    EXPECT_EQ(ids, (std::vector<std::size_t>{50, 51}));
    EXPECT_EQ(values, (std::vector<std::string>{"first", "second"}));
}

TEST_F(RegexTaggedTextFile_SQLiteStorageTest, WritesOnlyActiveRowsFromChunk)
{
    OpenStorage();

    std::vector<std::string_view> rows{"active", "row", "ignored", "row"};
    std::size_t const field_count = 2;
    std::vector<Data::FilteredLog> filtered_logs;
    ASSERT_TRUE(m_storage.WriteChunk(rows, 1, field_count, filtered_logs));
    ASSERT_TRUE(m_storage.Commit());

    std::vector<std::string> values;
    ASSERT_TRUE(m_storage.ReadRowsViews([&](std::size_t, std::vector<std::string_view> const& row) {
        values.emplace_back(row.at(0));
        return true;
    }));

    ASSERT_EQ(values.size(), 1);
    EXPECT_EQ(values[0], "active");
    ASSERT_EQ(filtered_logs.size(), 1);
    EXPECT_EQ(filtered_logs[0].log_id, 0);
}

TEST_F(RegexTaggedTextFile_SQLiteStorageTest, MissingIdsAreNotReturned)
{
    OpenStorage();

    std::vector<std::string_view> rows{"only", "row"};
    std::size_t const field_count = 2;
    std::vector<Data::FilteredLog> filtered_logs;
    ASSERT_TRUE(m_storage.WriteChunk(rows, 1, field_count, filtered_logs));
    ASSERT_TRUE(m_storage.Commit());

    std::vector<std::string> output;
    std::vector<std::pair<std::size_t, std::vector<std::string>*>> destinations{{10, &output}};
    ASSERT_TRUE(m_storage.ReadRowsByIDsInto({{.begin = 10, .end = 20}}, destinations));
    EXPECT_TRUE(output.empty());
}

TEST_F(RegexTaggedTextFile_SQLiteStorageTest, ReopenReplacesPreviousDatabaseContents)
{
    OpenStorage();

    std::size_t const field_count = 2;
    std::vector<Data::FilteredLog> filtered_logs;
    ASSERT_TRUE(m_storage.WriteChunk({"old", "row"}, 1, field_count, filtered_logs));
    ASSERT_TRUE(m_storage.Commit());
    m_storage.Close();

    std::filesystem::remove(m_database_path);
    ASSERT_TRUE(m_storage.Open(m_database_path, {"field_a", "field_b"}, 200));
    ASSERT_TRUE(m_storage.BeginTransaction());
    ASSERT_TRUE(m_storage.WriteChunk({"new", "row"}, 1, field_count, filtered_logs));
    ASSERT_TRUE(m_storage.Commit());

    std::vector<std::size_t> ids;
    std::vector<std::string> values;
    ASSERT_TRUE(
        m_storage.ReadRowsViews([&](std::size_t const id, std::vector<std::string_view> const& row) {
            ids.push_back(id);
            values.emplace_back(row.at(0));
            return true;
        }));
    ASSERT_EQ(ids, (std::vector<std::size_t>{200}));
    EXPECT_EQ(values, (std::vector<std::string>{"new"}));
}

TEST_F(RegexTaggedTextFile_SQLiteStorageTest, StreamsRowsAsStringViews)
{
    OpenStorage(10);

    std::vector<std::string_view> rows{"first", "one", "second", "two"};
    std::size_t const field_count = 2;
    std::vector<Data::FilteredLog> filtered_logs;
    ASSERT_TRUE(m_storage.WriteChunk(rows, 2, field_count, filtered_logs));
    ASSERT_TRUE(m_storage.Commit());

    std::vector<std::size_t> ids;
    std::vector<std::string> values;
    ASSERT_TRUE(
        m_storage.ReadRowsViews([&](std::size_t const id, std::vector<std::string_view> const& row) {
            ids.push_back(id);
            values.emplace_back(row.at(0));
            return true;
        }));

    EXPECT_EQ(ids, (std::vector<std::size_t>{10, 11}));
    EXPECT_EQ(values, (std::vector<std::string>{"first", "second"}));
}

TEST_F(RegexTaggedTextFile_SQLiteStorageTest, OpensExistingDatabaseReadOnly)
{
    OpenStorage(10);

    ASSERT_TRUE(m_storage.WriteChunk({"first", "one", "second", "two"}, 2, 2));
    ASSERT_TRUE(m_storage.Commit());
    m_storage.Close();

    ASSERT_TRUE(m_storage.OpenExisting(m_database_path, {"field_a", "field_b"}, 10));
    EXPECT_EQ(m_storage.GetWrittenRows(), 2);

    std::vector<std::size_t> ids;
    ASSERT_TRUE(m_storage.ReadRowsViews([&](std::size_t const id, std::vector<std::string_view> const&) {
        ids.push_back(id);
        return true;
    }));
    EXPECT_EQ(ids, (std::vector<std::size_t>{10, 11}));
}

TEST_F(RegexTaggedTextFile_SQLiteStorageTest, DiscoversFieldsWhenOpeningExistingDatabase)
{
    OpenStorage(10);
    ASSERT_TRUE(m_storage.WriteChunk({"first", "one", "second", "two"}, 2, 2));
    ASSERT_TRUE(m_storage.Commit());
    m_storage.Close();

    ASSERT_TRUE(m_storage.OpenExisting(m_database_path, {}, 10));
    EXPECT_EQ(m_storage.GetFields(), (std::vector<std::string>{"field_a", "field_b"}));

    std::vector<std::string> output;
    std::vector<std::pair<std::size_t, std::vector<std::string>*>> destinations{{10, &output}};
    ASSERT_TRUE(m_storage.ReadRowsByIDsInto({{.begin = 10, .end = 11}}, destinations));
    EXPECT_EQ(output, (std::vector<std::string>{"first", "one"}));
}

TEST_F(RegexTaggedTextFile_SQLiteStorageTest, StreamingReadCanStopEarly)
{
    OpenStorage();

    std::vector<std::string_view> rows{"first", "one", "second", "two"};
    std::size_t const field_count = 2;
    std::vector<Data::FilteredLog> filtered_logs;
    ASSERT_TRUE(m_storage.WriteChunk(rows, 2, field_count, filtered_logs));
    ASSERT_TRUE(m_storage.Commit());

    std::size_t rows_seen{0};
    EXPECT_FALSE(m_storage.ReadRowsViews([&](std::size_t, std::vector<std::string_view> const&) {
        ++rows_seen;
        return false;
    }));
    EXPECT_EQ(rows_seen, 1);
}
