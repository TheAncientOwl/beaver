/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file PluginTest.cpp
/// @author Alexandru Delegeanu
/// @version 9.4
/// @brief Logs::Text::RegexTaggedTextFile:: Google Test Suite
///

#include <fstream>
#include <gtest/gtest.h>

#include "Beaver/API/testing/LogsPluginTestingToolkit.hpp"
#include "Beaver/Plugins/Logs/RegexTaggedTextFile/RegexTaggedTextFile.hpp"

using namespace Beaver::API::Testing::LogsPluginTestingKit;

class RegexTaggedTextFile_LogsPluginWrapper : public ILogsPluginTestWrapper
{
public:
    /**
     * @brief Create logs plugin and setup its internals
     */
    void Setup(std::filesystem::path const& plugin_home_path) final override
    {
        m_home_path = plugin_home_path;
        m_raw_logs_file.open(GetImportLogsFilePath());

        if (!m_raw_logs_file.is_open())
        {
            throw std::runtime_error(
                "Failed to open log file for writing at: " + GetImportLogsFilePath().string());
        }

        {
            // override tags to match generated test entries style
            std::vector<Beaver::Plugins::Logs::RegexTaggedTextFile::Data::RegexTag> tags{};
            {
                auto& new_tag = tags.emplace_back();
                new_tag.display_name = "Timestamp";
                new_tag.regex_data = R"(^\d{4}-\d{2}-\d{2} \d{2}:\d{2}:\d+)";
                new_tag.id = Beaver::API::LogsPlugin::UniqueID::Generate();
                new_tag.visible = true;
            }
            {
                auto& new_tag = tags.emplace_back();
                new_tag.display_name = "-";
                new_tag.regex_data = R"(\s+)";
                new_tag.id = Beaver::API::LogsPlugin::UniqueID::Generate();
                new_tag.visible = false;
            }
            {
                auto& new_tag = tags.emplace_back();
                new_tag.display_name = "Channel";
                new_tag.regex_data = R"(Channel[1-4])";
                new_tag.id = Beaver::API::LogsPlugin::UniqueID::Generate();
                new_tag.visible = true;
            }
            {
                auto& new_tag = tags.emplace_back();
                new_tag.display_name = "-";
                new_tag.regex_data = R"(\s+)";
                new_tag.id = Beaver::API::LogsPlugin::UniqueID::Generate();
                new_tag.visible = false;
            }
            {
                auto& new_tag = tags.emplace_back();
                new_tag.display_name = "Level";
                new_tag.regex_data = R"(trace|info|error|debug|warn)";
                new_tag.id = Beaver::API::LogsPlugin::UniqueID::Generate();
                new_tag.visible = true;
            }
            {
                auto& new_tag = tags.emplace_back();
                new_tag.display_name = "-";
                new_tag.regex_data = R"(\s+)";
                new_tag.id = Beaver::API::LogsPlugin::UniqueID::Generate();
                new_tag.visible = false;
            }
            {
                auto& new_tag = tags.emplace_back();
                new_tag.display_name = "Payload";
                new_tag.regex_data = R"(.*)";
                new_tag.id = Beaver::API::LogsPlugin::UniqueID::Generate();
                new_tag.visible = true;
            }

            auto tags_json = nlohmann::json::array();

            for (auto const& tag : tags)
            {
                tags_json.push_back(
                    nlohmann::json{
                        {"id", tag.id.ToString()},
                        {"display_name", tag.display_name},
                        {"regex_data", tag.regex_data},
                        {"visible", tag.visible}});
            }

            auto config{Graphite::Settings::PersistentSettings{m_home_path, "config"}};
            config.SetJsonValue("tags", tags_json);
            config.Save();

            m_plugin.OnEnable({.plugin_home_path = m_home_path});
        }
    }

    /**
     * @brief Cleanup
     */
    void Teardown() final override { m_plugin.OnDisable({}); }

    /**
     * @brief Used to generate input data file during @see LogsPluginTestSuite::Setup
     *
     * @param header
     * @param entry
     */
    void WriteLogEntryToImportFile(LogEntry::Data const& /*header*/, LogEntry::Data const& entry) final override
    {
        for (std::size_t idx = 0; idx < entry.size(); ++idx)
        {
            m_raw_logs_file << entry[idx] << (entry.size() >= 1 && idx < entry.size() - 1 ? " " : "");
        }
        m_raw_logs_file << '\n';
    }

    /**
     * @brief Cleanup after @see LogsPluginTestSuite::WriteLogEntryToImportFile
     *
     * @param header
     * @param entry
     */
    void OnLogsGenerationProcessDone() final override { m_raw_logs_file.close(); }

    /**
     * @brief Get the Logs Plugin object
     *f
     * @return Beaver::API::LogsPlugin::IBeaverLogsPlugin&
     */
    Beaver::API::LogsPlugin::IBeaverLogsPlugin& GetLogsPlugin() final override { return m_plugin; }

    /**
     * @brief Get the path to the raw format log file ~ .txt
     *
     * @return std::filesystem::path
     */
    std::filesystem::path GetImportLogsFilePath() const final override
    {
        return m_home_path / "raw_logs.txt";
    }

private:
    Beaver::Plugins::Logs::RegexTaggedTextFile::RegexTaggedTextFile m_plugin{};
    std::filesystem::path m_home_path{};
    std::ofstream m_raw_logs_file{};
};

BEAVER_DEFINE_LOGS_PLUGIN_TESTS(RegexTaggedTextFile_LogsPluginWrapper, {.logs_count = 2000, .seed = 69420});

TEST(RegexTaggedTextFile_CachedStorageTest, LoadsWithoutReadingOriginalFile)
{
    auto const home =
        std::filesystem::temp_directory_path() /
        ("beaver_cached_plugin_" + Graphite::Common::Utility::UniqueID::Generate().ToString());
    auto const source_path = home / "cached.log";
    std::filesystem::create_directories(home);
    {
        std::ofstream source{source_path};
        source << "123 Channel1 info cached payload\n";
    }

    Beaver::Plugins::Logs::RegexTaggedTextFile::RegexTaggedTextFile plugin{};
    plugin.OnEnable({.plugin_home_path = home});
    plugin.ImportLogs(source_path);
    ASSERT_GT(plugin.GetTotalLogs(), 0);

    std::error_code error{};
    ASSERT_TRUE(std::filesystem::remove(source_path, error));
    ASSERT_FALSE(error);
    EXPECT_TRUE(plugin.LoadLogs(source_path));
    EXPECT_GT(plugin.GetTotalLogs(), 0);
    EXPECT_FALSE(plugin.GetTableHeader().empty());

    std::vector<std::vector<std::string>> loaded_rows{};
    plugin.GetLogs(
        std::array{Beaver::API::LogsPlugin::Range{.begin = 0, .end = 1}},
        +[](void* user_data, std::size_t, Beaver::API::LogsPlugin::LogRowData const* data) {
            auto& rows = *static_cast<std::vector<std::vector<std::string>>*>(user_data);
            auto& row = rows.emplace_back();
            for (auto const& item : std::span{data->data, data->size})
            {
                row.emplace_back(item.data, item.size);
            }
        },
        +[](void*, std::size_t, Beaver::API::LogsPlugin::LogRowMetadata const*) {},
        &loaded_rows);
    EXPECT_EQ(loaded_rows.size(), 1);
    ASSERT_FALSE(loaded_rows.front().empty());
    EXPECT_EQ(loaded_rows.front().back(), "cached payload");

    plugin.OnDisable({});
    std::filesystem::remove_all(home, error);
}

TEST(RegexTaggedTextFile_CachedStorageTest, LoadsLegacyStorageWithoutManifest)
{
    auto const home =
        std::filesystem::temp_directory_path() /
        ("beaver_cached_legacy_" + Graphite::Common::Utility::UniqueID::Generate().ToString());
    auto const source_path = home / "legacy.log";
    std::filesystem::create_directories(home);
    {
        std::ofstream source{source_path};
        source << "123 Channel1 info cached payload\n";
    }

    Beaver::Plugins::Logs::RegexTaggedTextFile::RegexTaggedTextFile plugin{};
    plugin.OnEnable({.plugin_home_path = home});
    plugin.ImportLogs(source_path);

    auto const manifest = home / "legacy.log.db" / "manifest.json";
    std::error_code error{};
    ASSERT_TRUE(std::filesystem::remove(manifest, error));
    ASSERT_TRUE(std::filesystem::remove(source_path, error));

    EXPECT_TRUE(plugin.LoadLogs(source_path));
    EXPECT_GT(plugin.GetTotalLogs(), 0);
    EXPECT_FALSE(plugin.GetTableHeader().empty());

    std::vector<std::size_t> loaded_rows{};
    plugin.GetLogs(
        std::array{Beaver::API::LogsPlugin::Range{.begin = 0, .end = 1}},
        +[](void* user_data, std::size_t, Beaver::API::LogsPlugin::LogRowData const* data) {
            auto& rows = *static_cast<std::vector<std::size_t>*>(user_data);
            rows.push_back(data->size);
        },
        +[](void*, std::size_t, Beaver::API::LogsPlugin::LogRowMetadata const*) {},
        &loaded_rows);
    EXPECT_EQ(loaded_rows.size(), 1);
    EXPECT_GT(loaded_rows.front(), 0);

    plugin.OnDisable({});
    std::filesystem::remove_all(home, error);
}

TEST(RegexTaggedTextFile_ConfigurationTest, RoundTripsConfiguration)
{
    auto const home =
        std::filesystem::temp_directory_path() /
        ("beaver_config_roundtrip_" + Graphite::Common::Utility::UniqueID::Generate().ToString());
    std::filesystem::create_directories(home);

    Beaver::Plugins::Logs::RegexTaggedTextFile::RegexTaggedTextFile plugin{};
    plugin.OnEnable({.plugin_home_path = home});
    auto const original = plugin.GetConfiguration();
    ASSERT_FALSE(original.empty());

    auto changed = nlohmann::json::parse(original);
    changed["tags"][0]["display_name"] = "Changed";
    ASSERT_TRUE(plugin.SetConfiguration(changed.dump()));
    EXPECT_NE(plugin.GetConfiguration(), original);
    ASSERT_TRUE(plugin.SetConfiguration(original));
    EXPECT_EQ(plugin.GetConfiguration(), original);

    plugin.OnDisable({});
    std::error_code error{};
    std::filesystem::remove_all(home, error);
}

TEST(RegexTaggedTextFile_CachedStorageTest, DeleteRemovesStorageButKeepsSourceFile)
{
    auto const home =
        std::filesystem::temp_directory_path() /
        ("beaver_cached_delete_" + Graphite::Common::Utility::UniqueID::Generate().ToString());
    auto const source_path = home / "source.log";
    std::filesystem::create_directories(home);
    {
        std::ofstream source{source_path};
        source << "123 Channel1 info cached payload\n";
    }

    Beaver::Plugins::Logs::RegexTaggedTextFile::RegexTaggedTextFile plugin{};
    plugin.OnEnable({.plugin_home_path = home});
    plugin.ImportLogs(source_path);

    auto const storage_path = plugin.GetLogsStoragePath(source_path);
    ASSERT_TRUE(std::filesystem::exists(storage_path));
    EXPECT_GT(plugin.GetLogsStorageSize(source_path), 0);
    EXPECT_TRUE(plugin.DeleteLogs(source_path));
    EXPECT_FALSE(std::filesystem::exists(storage_path));
    EXPECT_TRUE(std::filesystem::exists(source_path));

    plugin.OnDisable({});
    std::error_code error{};
    std::filesystem::remove_all(home, error);
}

TEST(RegexTaggedTextFile_ConfigurationTest, ImportsAndExportsConfigurationFiles)
{
    auto const home =
        std::filesystem::temp_directory_path() /
        ("beaver_config_file_" + Graphite::Common::Utility::UniqueID::Generate().ToString());
    std::filesystem::create_directories(home);
    auto const import_path = home / "import.json";
    auto const export_path = home / "export.json";

    Beaver::Plugins::Logs::RegexTaggedTextFile::RegexTaggedTextFile plugin{};
    plugin.OnEnable({.plugin_home_path = home});

    auto configuration = nlohmann::json::parse(plugin.GetConfiguration());
    configuration["tags"][0]["display_name"] = "Imported Timestamp";
    configuration["import"]["workers_count"] = 7;
    {
        std::ofstream file{import_path};
        file << configuration.dump(4);
    }

    ASSERT_TRUE(plugin.ImportConfiguration(import_path));
    EXPECT_EQ(nlohmann::json::parse(plugin.GetConfiguration()), configuration);
    ASSERT_TRUE(plugin.ExportConfiguration(export_path));
    std::ifstream exported_file{export_path};
    nlohmann::json exported_configuration{};
    exported_file >> exported_configuration;
    EXPECT_EQ(exported_configuration, configuration);

    Beaver::Plugins::Logs::RegexTaggedTextFile::RegexTaggedTextFile reloaded_plugin{};
    reloaded_plugin.OnEnable({.plugin_home_path = home});
    EXPECT_EQ(nlohmann::json::parse(reloaded_plugin.GetConfiguration()), configuration);

    auto const before_invalid_import = plugin.GetConfiguration();
    {
        std::ofstream file{import_path};
        file << R"({"tags": "invalid"})";
    }
    EXPECT_FALSE(plugin.ImportConfiguration(import_path));
    EXPECT_EQ(plugin.GetConfiguration(), before_invalid_import);

    reloaded_plugin.OnDisable({});
    plugin.OnDisable({});
    std::error_code error{};
    std::filesystem::remove_all(home, error);
}
