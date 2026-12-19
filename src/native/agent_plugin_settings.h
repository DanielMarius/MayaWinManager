#pragma once

#include "chat_preferences.h"
#include "maya_agent_catalog.h"
#include "agent_skills.h"
#include "maya_agent_public_catalog.h"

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

inline bool PublicToolEnabled(const Json &settings, const std::string &name)
{
    return maya_agent_public_catalog::IsTool(name) && Allowed(settings, "maya.public-catalog") &&
           Allowed(settings, PublicToolId(name));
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

inline Json SetAllowed(Json settings, const std::string &id, bool enabled)
{
    auto &disabled = settings["disabled_plugins"];
    if (!disabled.is_array()) disabled = Json::array();
    const auto found = std::find(disabled.begin(), disabled.end(), Json(id));
    if (enabled && found != disabled.end()) disabled.erase(found);
    if (!enabled && found == disabled.end()) disabled.push_back(id);
    return NormalizeHarnessChatSettings(settings);
}

inline std::vector<Card> Cards(const Json &settings, const std::vector<maya_agent_skills::Skill> &skills)
{
    std::vector<Card> cards;
    const auto &plugins = maya_agent_catalog::PluginCatalog();
    for (const auto &p : plugins)
    {
        if (p.kind != maya_agent_catalog::PluginKind::nativeTool) continue;
        bool configured = p.id == "maya.web-research" ? settings.value("web_search", true) :
            p.id == "maya.workspace" ? !settings.value("workspace", std::string()).empty() :
            p.id == "maya.desktop" ? settings.value("desktop", false) :
            p.id == "maya.mail-archive" ? settings.value("mail_archive", false) && !settings.value("workspace", std::string()).empty() :
            p.id == "maya.broker-media" ? settings.value("mcp", false) : true;
        cards.push_back({p.id, p.title, p.summary, "Plugin", configured && Allowed(settings, p.id), 0});
    }
    cards.push_back({"maya.public-catalog", "GitHub and Hugging Face",
        "Read public repository, issue, release, model and dataset information over HTTPS.", "Plugin",
        Allowed(settings, "maya.public-catalog"), 0});
    for (const auto &schema : maya_agent_public_catalog::ToolSchemas())
    {
        const auto &function = schema.at("function");
        const auto name = function.at("name").get<std::string>();
        const auto id = PublicToolId(name);
        cards.push_back({id, name, function.at("description").get<std::string>() +
            " Requires the GitHub and Hugging Face plugin.", "Tool", Allowed(settings, id), 0});
    }
    const auto servers = settings.value("mcp_servers", Json::array());
    if (servers.is_array()) for (std::size_t i = 0; i < servers.size(); ++i)
    {
        const auto &server = servers[i];
        if (!server.is_object() || !server.contains("id") || !server["id"].is_string()) continue;
        const auto id = server["id"].get<std::string>();
        cards.push_back({id, id, "Configured MCP connector. Each tool call requires approval.", "MCP", server.value("enabled", false), i});
    }
    for (std::size_t i = 0; i < skills.size(); ++i)
        cards.push_back({skills[i].name, skills[i].name, skills[i].description, "Skill", skills[i].enabled, i});
    return cards;
}
}
