#pragma once
#include <algorithm>
#include <chrono>
#include <deque>
#include <mutex>
#include <string>
#include <vector>

// Observation points for the native agent dispatcher. Records contain no arguments or results.
namespace maya_hooks
{
struct Event { std::chrono::system_clock::time_point time; std::string hook, owner, tool, state; };
inline std::mutex mutex;
inline std::deque<Event> events;
inline const char *Description(const std::string &hook)
{
    if (hook == "context") return "Context assembled, enabled skill descriptions are supplied to the model";
    if (hook == "request") return "Model requested a registered tool";
    if (hook == "approval") return "Tool approval was requested or resolved";
    if (hook == "dispatch") return "Validated tool entered its native or MCP handler";
    if (hook == "result") return "Tool completed, failed or was denied";
    return "Unknown hook";
}
inline std::string Owner(const std::string &tool, const std::string &server = {})
{
    for (const auto &plugin : maya_agent_catalog::PluginCatalog())
        if (std::find(plugin.capabilities.begin(), plugin.capabilities.end(), tool) != plugin.capabilities.end())
            return plugin.id;
    if (tool.rfind("github_", 0) == 0) return "maya.github";
    if (tool.rfind("huggingface_", 0) == 0 || tool.rfind("hf_", 0) == 0) return "maya.huggingface";
    if (tool == "skill_view" || tool == "skill_reference" || tool == "skills_list") return "maya.agent-skills";
    if (server == "local") return "maya.local-assistant";
    if (server == "windows") return "maya.desktop";
    if (server == "skills") return "maya.agent-skills";
    if (server == "huggingface") return "maya.huggingface";
    if (!server.empty() && server != "maya" && server != "public-catalog") return server;
    return "maya";
}
inline void Record(std::string hook, std::string owner, std::string tool, std::string state)
{
    std::lock_guard<std::mutex> lock(mutex);
    if (events.size() == 128) events.pop_front();
    events.push_back({std::chrono::system_clock::now(), std::move(hook), std::move(owner), std::move(tool), std::move(state)});
}
inline std::vector<Event> Snapshot()
{
    std::lock_guard<std::mutex> lock(mutex);
    return {events.begin(), events.end()};
}
}
