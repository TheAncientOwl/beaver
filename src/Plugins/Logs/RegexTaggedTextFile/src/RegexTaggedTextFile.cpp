/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file RegexTaggedTextFile.cpp
/// @author Alexandru Delegeanu
/// @version 9.2
/// @brief Implementation @see RegexTaggedTextFile.hpp
///

#include <string>

#include "Beaver/Plugins/Logs/RegexTaggedTextFile/RegexTaggedTextFile.hpp"
#include "Graphite/Common/UI/ImGuiHelpers.hpp"
#include "Graphite/Logger.hpp"

DEFINE_LOG_SCOPE(Beaver::Plugins::Logs::RegexTaggedTextFile::RegexTaggedTextFile);
USE_LOG_SCOPE(Beaver::Plugins::Logs::RegexTaggedTextFile::RegexTaggedTextFile);

BEAVER_REGISTER_LOGS_PLUGIN(Beaver::Plugins::Logs::RegexTaggedTextFile::RegexTaggedTextFile);

namespace Beaver::Plugins::Logs::RegexTaggedTextFile {

RegexTaggedTextFile::RegexTaggedTextFile() = default;
RegexTaggedTextFile::~RegexTaggedTextFile() = default;

std::string_view RegexTaggedTextFile::GetDisplayName() const
{
    return "RegexTaggedTextFile";
}

std::string_view RegexTaggedTextFile::GetDirectoryName() const
{
    return "RegexTaggedTextFile";
}

std::filesystem::path RegexTaggedTextFile::MakeDatabasePath(std::filesystem::path const& raw_logs_path) const
{
    auto const output_path{m_home_path / (raw_logs_path.filename().string() + ".db")};
    return output_path;
}

Graphite::Settings::PersistentSettings RegexTaggedTextFile::GetConfig() const
{
    return Graphite::Settings::PersistentSettings{m_home_path, "config"};
}

void RegexTaggedTextFile::SaveRegexTags(std::vector<std::shared_ptr<Data::RegexTag>> const& tags) const
{
    LOG_SCOPE("::SaveRegexTags()");
    LOG_INFO("::SaveRegexTags(): size == {}", tags.size());
    auto tags_json = nlohmann::json::array();

    for (auto const& tag : tags)
    {
        tags_json.push_back(
            nlohmann::json{
                {"id", tag->id.ToString()},
                {"display_name", tag->display_name},
                {"regex_data", tag->regex_data},
                {"visible", tag->visible}});
    }

    auto config{GetConfig()};
    config.SetJsonValue("tags", tags_json);
    config.Save();
}

std::vector<std::shared_ptr<Data::RegexTag>> RegexTaggedTextFile::LoadRegexTags() const
{
    LOG_SCOPE("::LoadRegexTags()");
    auto config{GetConfig()};
    auto tags_json_opt = config.GetJsonValue("tags");

    if (!tags_json_opt || !tags_json_opt->is_array())
    {
        LOG_WARN("::LoadRegexTags(): No tags found or invalid format.");
        return {};
    }

    Data::RegexTags loaded_tags;

    for (const auto& tag_obj : tags_json_opt.value())
    {
        try
        {
            auto tag = std::make_shared<Data::RegexTag>();
            tag->id = Beaver::API::LogsPlugin::UniqueID(tag_obj.at("id").get<std::string>());
            tag->display_name = tag_obj.at("display_name").get<std::string>();
            tag->regex_data = tag_obj.at("regex_data").get<std::string>();
            tag->visible = tag_obj.at("visible").get<bool>();

            loaded_tags.push_back(tag);
        }
        catch (const std::exception& e)
        {
            LOG_ERROR("::LoadRegexTags(): Failed to parse tag: {}", e.what());
        }
    }

    LOG_INFO("::SaveRegexTags(): size == {}", loaded_tags.size());
    return loaded_tags;
}

void RegexTaggedTextFile::SaveSettings() const
{
    LOG_SCOPE("::SaveSettings()");
    auto config{GetConfig()};
    config.SetJsonValue("import", m_settings.import_params);
    config.Save();
}

void RegexTaggedTextFile::LoadSettings()
{
    LOG_SCOPE("::LoadSettings()");
    auto config{GetConfig()};
    auto json_opt = config.GetJsonValue("import");

    if (!json_opt || !json_opt->is_object())
    {
        LOG_WARN("::LoadSettings(): Missing or invalid 'import' configuration.");
        m_settings.import_params = Data::Settings::ImportMultithreadingParams{};
        return;
    }

    try
    {
        m_settings.import_params = json_opt->get<Data::Settings::ImportMultithreadingParams>();
    }
    catch (const std::exception& e)
    {
        LOG_ERROR("::LoadSettings(): Failed to parse import settings: {}", e.what());
    }
}

std::string RegexTaggedTextFile::GetConfiguration() const
{
    nlohmann::json tags = nlohmann::json::array();
    for (auto const& tag : m_regex_tags.GetBack())
    {
        tags.push_back(
            nlohmann::json{
                {"id", tag->id.ToString()},
                {"display_name", tag->display_name},
                {"regex_data", tag->regex_data},
                {"visible", tag->visible}});
    }

    return nlohmann::json{{"tags", tags}, {"import", m_settings.import_params}}.dump();
}

bool RegexTaggedTextFile::SetConfiguration(std::string_view const configuration)
{
    if (configuration.empty())
    {
        return false;
    }

    try
    {
        auto const config = nlohmann::json::parse(configuration);
        Data::RegexTags tags{};
        for (auto const& tag_json : config.at("tags"))
        {
            auto tag = std::make_shared<Data::RegexTag>();
            tag->id = Beaver::API::LogsPlugin::UniqueID{tag_json.at("id").get<std::string>()};
            tag->display_name = tag_json.at("display_name").get<std::string>();
            tag->regex_data = tag_json.at("regex_data").get<std::string>();
            tag->visible = tag_json.at("visible").get<bool>();
            tags.push_back(std::move(tag));
        }

        auto import_params = config.at("import").get<Data::Settings::ImportMultithreadingParams>();
        m_settings.import_params = import_params;
        m_regex_tags.UpdateBackBufferCopy([&tags](Data::RegexTags& back) { back = std::move(tags); });
        m_regex_tags.SyncFrontBufferCopy();
        return true;
    }
    catch (std::exception const& error)
    {
        LOG_ERROR("::SetConfiguration(): invalid configuration: {}", error.what());
        return false;
    }
}

void RegexTaggedTextFile::UpdateImportedLogsHeader(std::vector<std::shared_ptr<Data::RegexTag>> const& tags)
{
    LOG_SCOPE("::UpdateImportedLogsHeader():");
    LOG_INFO("::UpdateImportedLogsHeader(): tags size == {}", tags.size());

    m_imported_logs_header.clear();
    for (auto const& tag : tags)
    {
        if (tag->visible)
        {
            m_imported_logs_header.push_back({tag->id, tag->display_name});
        }
    }
    m_imported_logs_header.push_back(
        {.id = Beaver::API::LogsPlugin::UniqueID::Generate(), .display_name = "Unparsed"});
}

} // namespace Beaver::Plugins::Logs::RegexTaggedTextFile

extern "C" GRAPHITE_EXPORT Beaver::API::LogsPlugin::IBeaverLogsPlugin* CreateBeaverLogsPlugin()
{
    return new Beaver::Plugins::Logs::RegexTaggedTextFile::RegexTaggedTextFile();
}
