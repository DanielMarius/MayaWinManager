#pragma once

#include "chat_preferences.h"
#include "maya_agent_catalog.h"
#include "agent_skills.h"
#include "maya_agent_public_catalog.h"
#include "maya_agent_huggingface.h"

namespace maya_plugin_settings
{
struct Card
{
    std::string id, title, description, kind;
    bool enabled{};
    std::size_t index{};
};

inline bool Allowed(const Json &settings, const std::string &id)
{
    const auto disabled = settings.value("disabled_plugins", Json::array());
    return !disabled.is_array() || std::find(disabled.begin(), disabled.end(), Json(id)) == disabled.end();
}

inline std::string PublicToolId(const std::string &name) { return "maya.tool." + name; }

inline const char *PublicGroup(const std::string &name)
{
    return name.rfind("github_", 0) == 0 ? "maya.github" : "maya.huggingface";
}

inline bool PublicToolEnabled(const Json &settings, const std::string &name)
{
    return (maya_agent_public_catalog::IsTool(name) || maya_agent_huggingface::IsTool(name)) && Allowed(settings, "maya.public-catalog") &&
           Allowed(settings, PublicGroup(name)) && Allowed(settings, PublicToolId(name));
}

// This only controls the Manager's Agent requests. Engine capabilities remain unchanged.
inline Json VisionHealth(Json health, bool agent, const Json &settings)
{
    if (!health.is_object()) health = Json::object();
    health.erase("agent_vision_disabled");
    if (agent && !Allowed(settings, "maya.vision"))
    {
        health["images"] = false;
        health["videos"] = false;
        health["agent_vision_disabled"] = true;
    }
    return health;
}

inline bool GroupedPlugin(const std::string &id)
{
    return id == "maya.web-research" || id == "maya.desktop" || id == "maya.github" || id == "maya.huggingface";
}

inline std::vector<std::string> GroupTools(const std::string &id)
{
    if (id == "maya.web-research" || id == "maya.desktop")
        for (const auto &plugin : maya_agent_catalog::PluginCatalog())
            if (plugin.id == id) return plugin.capabilities;
    std::vector<std::string> names;
    if (id != "maya.github" && id != "maya.huggingface") return names;
    for (const auto &schema : maya_agent_public_catalog::ToolSchemas())
    {
        const auto name = schema.at("function").at("name").get<std::string>();
        if (id == PublicGroup(name)) names.push_back(name);
    }
    if (id == "maya.huggingface")
        for (const auto &schema : maya_agent_huggingface::ToolSchemas())
            names.push_back(schema.at("function").at("name").get<std::string>());
    return names;
}

inline bool GroupToolEnabled(const Json &settings, const std::string &group, const std::string &name)
{
    if (!GroupedPlugin(group) || !Allowed(settings, group)) return false;
    const auto tools = GroupTools(group);
    if (std::find(tools.begin(), tools.end(), name) == tools.end()) return false;
    if (group == "maya.web-research")
        return settings.value("web_search", true) && Allowed(settings, PublicToolId(name));
    if (group == "maya.desktop")
        return settings.value("desktop", false) && Allowed(settings, PublicToolId(name));
    return PublicToolEnabled(settings, name);
}
inline Json SetAllowed(Json settings, const std::string &id, bool enabled)
{
    auto &disabled = settings["disabled_plugins"];
    if (!disabled.is_array()) disabled = Json::array();
    const auto found = std::find(disabled.begin(), disabled.end(), Json(id));
    if (enabled && found != disabled.end()) disabled.erase(found);
    if (!enabled && found == disabled.end()) disabled.push_back(id);
    return NormalizeHarnessChatSettings(settings);
}

// The optional catalog supplies descriptive metadata only. Executable
// capabilities remain in the Manager's reviewed native handlers.
inline void ApplyCatalogMetadata(Card &card, const std::filesystem::path &catalog)
{
    if (catalog.empty() || card.id.rfind("maya.", 0) != 0) return;
    const auto slug = card.id.substr(5);
    if (slug.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-") != std::string::npos) return;
    const auto path = catalog / L"plugins" / Wide(slug) / L"plugin.json";
    std::error_code ec;
    const auto size = std::filesystem::file_size(path, ec);
    if (ec || size > 65536) return;
    std::ifstream input(path);
    const auto data = Json::parse(input, nullptr, false);
    if (!data.is_object() || !data.contains("id") || !data["id"].is_string() || data["id"] != card.id) return;
    for (const auto &field : {"title", "description"})
    {
        if (!data.contains(field) || !data[field].is_string()) continue;
        const auto value = data[field].get<std::string>();
        if (value.empty() || value.size() > 512 || value.find_first_of("\r\n\0", 0, 3) != std::string::npos) continue;
        if (std::string(field) == "title") card.title = value; else card.description = value;
    }
}

inline std::vector<Card> CatalogConnectors(const Json &settings, const std::filesystem::path &catalog)
{
    std::vector<Card> result;
    if (catalog.empty()) return result;
    const auto folder = catalog / L"plugins";
    std::error_code ec;
    std::filesystem::directory_iterator it(folder, ec), end;
    for (; !ec && it != end && result.size() < 64; it.increment(ec))
    {
        const auto status = it->symlink_status(ec);
        if (ec || !std::filesystem::is_directory(status)) { ec.clear(); continue; }
        const auto slug = Utf8(it->path().filename().wstring());
        if (slug.empty() || slug.size() > 8 || slug.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-") != std::string::npos) continue;
        const auto manifest = it->path() / L"plugin.json";
        const auto size = std::filesystem::file_size(manifest, ec);
        if (ec || size > 65536) { ec.clear(); continue; }
        std::ifstream input(manifest);
        const auto doc = Json::parse(input, nullptr, false);
        const auto id = "maya.catalog." + slug;
        if (!doc.is_object() || !doc.contains("id") || !doc["id"].is_string() || doc["id"] != id ||
            !doc.contains("kind") || !doc["kind"].is_string() || doc["kind"] != "mcp" ||
            !doc.contains("url") || !doc["url"].is_string() ||
            !maya_agent_mcp_config::ValidStreamableHttpUrl(doc["url"].get<std::string>()) ||
            !doc.contains("title") || !doc["title"].is_string() || !doc.contains("description") || !doc["description"].is_string()) continue;
        const auto title = doc["title"].get<std::string>(), description = doc["description"].get<std::string>();
        if (title.empty() || title.size() > 80 || description.size() > 512 ||
            title.find_first_of("\r\n\0", 0, 3) != std::string::npos ||
            description.find_first_of("\r\n\0", 0, 3) != std::string::npos) continue;
        bool enabled = false;
        const auto servers = settings.value("mcp_servers", Json::array());
        if (servers.is_array()) for (const auto &server : servers)
            if (server.is_object() && server.contains("id") && server["id"].is_string() && server["id"] == "cat-" + slug)
                enabled = server.value("enabled", false);
        result.push_back({id, title, description, "Catalog", enabled, 0});
    }
    return result;
}

inline std::vector<Card> Cards(const Json &settings, const std::vector<maya_agent_skills::Skill> &skills,
                               const std::filesystem::path &catalog = {})
{
    std::vector<Card> cards;
    const auto &plugins = maya_agent_catalog::PluginCatalog();
    for (const auto &p : plugins)
    {
        if (p.kind != maya_agent_catalog::PluginKind::nativeTool) continue;
        bool configured = p.id == "maya.web-research" ? settings.value("web_search", true) :
            p.id == "maya.workspace" ? !settings.value("workspace", std::string()).empty() :
            p.id == "maya.desktop" ? settings.value("desktop", false) :
            p.id == "maya.local-assistant" ? settings.value("local_tools", false) :
            p.id == "maya.outlook" ? settings.value("outlook", false) :
            p.id == "maya.messaging" ? settings.value("messaging", false) :
            p.id == "maya.adguard" ? settings.value("adguard", false) :
            p.id == "maya.mail-archive" ? settings.value("mail_archive", false) && !settings.value("workspace", std::string()).empty() :
            p.id == "maya.broker-media" ? settings.value("mcp", false) : true;
        cards.push_back({p.id, p.title, p.summary, "Plugin", configured && Allowed(settings, p.id), 0});
    }
    for (const auto &group : std::vector<std::pair<std::string, std::string>>{
             {"maya.github", "GitHub"}, {"maya.huggingface", "Hugging Face"}})
    {
        cards.push_back({group.first, group.second,
            group.first == "maya.github" ? "Search and inspect public repositories, issues and releases."
                                        : "Search the Hub, read and download files, use hosted inference, and manage repositories with saved accounts.",
            "Plugin", Allowed(settings, "maya.public-catalog") && Allowed(settings, group.first), 0});
    }
    const auto catalogCards = CatalogConnectors(settings, catalog);
    const auto servers = settings.value("mcp_servers", Json::array());
    if (servers.is_array()) for (std::size_t i = 0; i < servers.size(); ++i)
    {
        const auto &server = servers[i];
        if (!server.is_object() || !server.contains("id") || !server["id"].is_string()) continue;
        const auto id = server["id"].get<std::string>();
        if (id.rfind("cat-", 0) == 0 && std::any_of(catalogCards.begin(), catalogCards.end(), [&](const Card &c) {
            return c.id == "maya.catalog." + id.substr(4);
        })) continue;
        cards.push_back({id, id, "Configured MCP connector. Each tool call requires approval.", "MCP", server.value("enabled", false), i});
    }
    for (std::size_t i = 0; i < skills.size(); ++i)
        cards.push_back({skills[i].name, skills[i].name, skills[i].description, "Skill", skills[i].enabled, i});
    for (auto &card : cards) if (card.kind == "Plugin") ApplyCatalogMetadata(card, catalog);
    for (const auto &card : catalogCards) cards.push_back(card);
    return cards;
}
}
