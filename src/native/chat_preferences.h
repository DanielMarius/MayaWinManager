#pragma once
#include "http.h"
#include "maya_agent_mcp_config.h"
#include <algorithm>
#include <string>
#include <vector>

inline int ChatThemeComboIndex(const std::string &theme)
{
    return theme == "system" ? 0 : theme == "light" ? 2 : 1;
}

inline int ChatSchemeComboIndex(const std::string &scheme)
{
    return scheme == "violet" ? 1 : 0;
}

inline std::string ChatSavedScheme(const Json &prefs)
{
    if (!prefs.is_object() || !prefs.contains("scheme") || !prefs["scheme"].is_string()) return "violet";
    return prefs["scheme"] == "violet" ? "violet" : "default";
}

inline int ChatProfileComboIndex(const std::wstring &profile)
{
    return profile == L"maya-ds4.json" ? 0 : 1;
}

inline std::wstring ChatSavedProfile(const Json &prefs)
{
    if (prefs.is_object() && prefs.contains("profile") && prefs["profile"].is_string())
    {
        const auto profile = prefs["profile"].get<std::string>();
        if (profile.size() > 10 && profile.rfind("maya-", 0) == 0 &&
            profile.substr(profile.size() - 5) == ".json" &&
            profile.find_first_of("/\\") == std::string::npos &&
            profile.find(".shared-settings.json") == std::string::npos)
            return Wide(profile);
    }
    return L"maya-ds4-abliterated.json";
}

inline Json NormalizeHarnessChatSettings(const Json &settings = Json::object())
{
    Json result{{"runtime", "maya-agent"}, {"workspace", ""}, {"tool_approval", "ask"},
                {"access_mode", "normal"}, {"composer_override", false},
                {"reasoning", "model"}, {"mcp", false}, {"web_search", true}, {"desktop", false},
                {"local_tools", true}, {"host_tools", false}, {"host_ssh_target", ""}, {"host_ssh_directory", ""}, {"host_ssh_auth", "key"}, {"host_ssh_platform", "linux"}, {"host_http_origin", ""}, {"host_embedding_model", ""}, {"outlook", false}, {"messaging", false}, {"adguard", false}, {"adguard_url", ""}, {"searxng_url", ""}, {"browser_signed_in", false},
                {"mcp_servers", Json::array()}, {"disabled_plugins", Json::array()}, {"mail_archive", false}, {"mobile_approval", false},
                  {"companion", {{"enabled", false}, {"floating", false}, {"instant", false}, {"thinking", "low"}, {"name", "Maya"}, {"style", "balanced"},
                               {"persona", "geralt"}, {"speak", true}, {"schedule_minutes", 0},
                               {"placement", {{"device", ""}, {"x", 0}, {"y", 0}}},
                               {"schedule_prompt", "Summarize the current chat in a short checklist."}}},
                {"voice", {{"exe", ""}, {"model", ""}}}};
    if (!settings.is_object()) return result;
    if (settings.contains("runtime") && settings["runtime"].is_string())
    {
        const auto runtime = settings["runtime"].get<std::string>();
        result["runtime"] = runtime == "harness" || runtime == "maya-agent" ? "maya-agent" : "maya";
    }
    if (settings.contains("workspace") && settings["workspace"].is_string())
    {
        const auto workspace = settings["workspace"].get<std::string>();
        if (workspace.size() <= 32767 && workspace.find('\0') == std::string::npos)
            result["workspace"] = workspace;
    }
    for (const auto *key : {"host_ssh_target", "host_ssh_directory", "host_http_origin", "host_embedding_model"})
        if (settings.contains(key) && settings[key].is_string()) {
            const auto &value = settings[key].get_ref<const std::string &>();
            if (value.size() <= 512 && value.find_first_of("\r\n\0", 0, 3) == std::string::npos) result[key] = value;
        }
    for (const auto *key : {"host_ssh_auth", "host_ssh_platform"}) {
        if (!settings.contains(key) || !settings[key].is_string()) continue;
        const auto value = settings[key].get<std::string>();
        if (std::string(key) == "host_ssh_auth" && (value == "key" || value == "password")) result[key] = value;
        if (std::string(key) == "host_ssh_platform" && (value == "linux" || value == "windows")) result[key] = value;
    }
    if (settings.contains("adguard_url") && settings["adguard_url"].is_string())
    {
        const auto &url = settings["adguard_url"].get_ref<const std::string &>();
        if (url.size() <= 96 && url.find_first_of("\r\n\0", 0, 3) == std::string::npos)
            result["adguard_url"] = url;
    }
    if (settings.contains("tool_approval") && settings["tool_approval"].is_string() &&
        settings["tool_approval"] == "deny")
        result["tool_approval"] = "deny";
    if (settings.contains("access_mode") && settings["access_mode"].is_string() &&
        settings["access_mode"] == "full") result["access_mode"] = "full";
    if (settings.contains("composer_override") && settings["composer_override"].is_boolean())
        result["composer_override"] = settings["composer_override"];
    if (settings.contains("reasoning") && settings["reasoning"].is_string())
    {
        const auto reasoning = settings["reasoning"].get<std::string>();
        if (reasoning == "low" || reasoning == "high" || reasoning == "max")
            result["reasoning"] = reasoning;
    }
    for (const auto *key : {"mcp", "web_search", "desktop", "mail_archive", "mobile_approval", "local_tools", "host_tools", "outlook", "adguard", "browser_signed_in", "messaging"})
        if (settings.contains(key) && settings[key].is_boolean()) result[key] = settings[key];
    if (settings.contains("searxng_url") && settings["searxng_url"].is_string())
    {
        const auto endpoint = settings["searxng_url"].get<std::string>();
        if (endpoint.size() <= 512 && endpoint.find('\0') == std::string::npos &&
            endpoint.find_first_of("\r\n") == std::string::npos)
            result["searxng_url"] = endpoint;
    }
    result["mcp_servers"] = maya_agent_mcp_config::NormalizeServerSettings(
        settings.contains("mcp_servers") ? settings["mcp_servers"] : Json::array());
    if (settings.contains("disabled_plugins") && settings["disabled_plugins"].is_array())
    {
        for (const auto &id : settings["disabled_plugins"])
            if (id.is_string() && id.get_ref<const std::string &>().size() <= 64 &&
                result["disabled_plugins"].size() < 128)
                result["disabled_plugins"].push_back(id);
    }
    if (settings.contains("companion") && settings["companion"].is_object())
    {
        const auto &c = settings["companion"];
        if (c.contains("placement") && c["placement"].is_object())
        {
            const auto &p = c["placement"];
            if (p.contains("device") && p["device"].is_string())
            {
                const auto device = p["device"].get<std::string>();
                if (device.size() <= 64 && device.find('\0') == std::string::npos)
                    result["companion"]["placement"]["device"] = device;
            }
            for (const auto *key : {"x", "y"})
                if (p.contains(key) && p[key].is_number_integer())
                {
                    const auto value = p[key].get<int64_t>();
                    if (value >= -32768 && value <= 32768) result["companion"]["placement"][key] = value;
                }
        }
        for (const auto *key : {"enabled", "floating", "speak", "instant"})
            if (c.contains(key) && c[key].is_boolean()) result["companion"][key] = c[key];
        if (c.contains("thinking") && c["thinking"].is_string() &&
            (c["thinking"] == "low" || c["thinking"] == "medium" || c["thinking"] == "high"))
            result["companion"]["thinking"] = c["thinking"];
        if (c.contains("schedule_minutes") && c["schedule_minutes"].is_number_integer())
        {
            const auto minutes = c["schedule_minutes"].get<int64_t>();
            if (minutes == 60 || minutes == 240 || minutes == 1440)
                result["companion"]["schedule_minutes"] = minutes;
        }
        if (c.contains("schedule_prompt") && c["schedule_prompt"].is_string())
        {
            const auto &prompt = c["schedule_prompt"].get_ref<const std::string &>();
            if (!prompt.empty() && prompt.size() <= 1000 &&
                prompt.find_first_of("\r\n\0", 0, 3) == std::string::npos)
                result["companion"]["schedule_prompt"] = prompt;
        }
        if (c.contains("persona") && c["persona"].is_string())
        {
            const auto id = c["persona"].get<std::string>();
            for (const auto *valid : {"geralt", "spike", "kakashi", "levi", "gojou", "tifa", "nier", "motoko", "mel", "zelda"})
                if (id == valid) result["companion"]["persona"] = id;
        }
        if (c.contains("name") && c["name"].is_string() && !c["name"].get_ref<const std::string &>().empty() &&
            c["name"].get_ref<const std::string &>().size() <= 48 &&
            c["name"].get_ref<const std::string &>().find_first_of("\r\n\0", 0, 3) == std::string::npos)
            result["companion"]["name"] = c["name"];
        if (c.contains("style") && c["style"].is_string() &&
            (c["style"] == "balanced" || c["style"] == "concise" || c["style"] == "coach"))
            result["companion"]["style"] = c["style"];
    }
    if (settings.contains("voice") && settings["voice"].is_object())
        for (const auto *key : {"exe", "model"})
            if (settings["voice"].contains(key) && settings["voice"][key].is_string())
            {
                const auto &path = settings["voice"][key].get_ref<const std::string &>();
                if (path.size() <= 32767 && path.find('\0') == std::string::npos) result["voice"][key] = path;
            }
    if (settings.contains("agent_skills") && settings["agent_skills"].is_array())
    {
        Json selected = Json::array();
        for (const auto &item : settings["agent_skills"])
        {
            if (!item.is_string() || selected.size() >= 128) continue;
            const auto name = item.get<std::string>();
            if (name.empty() || name.size() > 64 || name.front() == '-' || name.back() == '-' ||
                name.find("--") != std::string::npos || name.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-") != std::string::npos ||
                name.find('\0') != std::string::npos)
                continue;
            if (std::find(selected.begin(), selected.end(), item) == selected.end()) selected.push_back(item);
        }
        result["agent_skills"] = std::move(selected);
    }
    return result;
}

// Preserve settings owned by other pages when saving the Chat defaults controls.
inline Json MergeHarnessChatControls(Json current, const Json &controls)
{
    if (!current.is_object()) current = Json::object();
    for (const auto *key : {"runtime", "workspace", "searxng_url", "reasoning", "tool_approval",
                            "mcp", "web_search", "desktop"})
        if (controls.contains(key)) current[key] = controls[key];
    return NormalizeHarnessChatSettings(current);
}

inline Json ChatHarnessSettings(const Json &prefs)
{
    if (!prefs.is_object()) return NormalizeHarnessChatSettings();
    const auto key = prefs.contains("maya_agent") ? "maya_agent" : "harness";
    return NormalizeHarnessChatSettings(prefs.contains(key) ? prefs[key] : Json::object());
}

inline Json ChatHarnessSettingsForRequest(const Json &defaults, const std::string &chatRuntime,
                                          const Json &chatSettings = Json::object())
{
    auto settings = NormalizeHarnessChatSettings(defaults);
    settings["runtime"] = chatRuntime == "harness" || chatRuntime == "maya-agent" ? "maya-agent" : "maya";
    if (chatSettings.is_object() && chatSettings.contains("composer_override") &&
        chatSettings["composer_override"].is_boolean() && chatSettings["composer_override"].get<bool>())
    {
        const auto selected = NormalizeHarnessChatSettings(chatSettings);
        for (const auto *key : {"workspace", "access_mode", "desktop"}) settings[key] = selected[key];
        settings["composer_override"] = true;
    }
    return settings;
}

inline bool ChatRuntimeUsesAgent(const std::string &runtime)
{
    return runtime == "harness" || runtime == "maya-agent";
}

inline bool ChatUsesHarness(const Json &settings)
{
    const auto runtime = NormalizeHarnessChatSettings(settings).value("runtime", std::string("maya"));
    return ChatRuntimeUsesAgent(runtime);
}

inline Json ChatPreferences(const std::string &system, bool showThinking = true, const Json &sampling = Json::object(),
                            const std::string &theme = {}, const std::string &scheme = {},
                            const Json &turboSnapshot = nullptr, bool mcp = true,
                            const std::string &gpuOpen = {}, bool sidebarOpen = true,
                            const std::wstring &currentChat = {}, const std::string &modelId = {},
                            const std::string &profile = {}, const Json &harnessSettings = Json::object())
{
    Json prefs{{"system", system}, {"show_thinking", showThinking}};
    if (sampling.is_object() && !sampling.empty()) prefs["sampling"] = sampling;
    if (!theme.empty()) prefs["theme"] = theme;
    if (!scheme.empty()) prefs["scheme"] = scheme;
    if (!turboSnapshot.is_null()) prefs["turbo_snapshot"] = turboSnapshot;
    if (!mcp) prefs["mcp"] = false;
    if (!gpuOpen.empty()) prefs["gpu_open"] = gpuOpen;
    if (!sidebarOpen) prefs["side_open"] = false;
    if (!currentChat.empty()) prefs["current_chat"] = Utf8(currentChat);
    if (!modelId.empty()) prefs["model_id"] = modelId;
    if (!profile.empty()) prefs["profile"] = profile;
    if (harnessSettings.is_object() && !harnessSettings.empty())
        prefs["maya_agent"] = NormalizeHarnessChatSettings(harnessSettings);
    return prefs;
}

inline std::string ChatSavedModelId(const Json &prefs)
{
    return prefs.is_object() && prefs.contains("model_id") && prefs["model_id"].is_string()
               ? prefs["model_id"].get<std::string>() : std::string();
}

inline std::string ChatModelIdentity(const Json &health)
{
    if (!health.is_object() || !health.contains("model") || !health["model"].is_string()) return {};
    const auto model = health["model"].get<std::string>();
    if (model.empty()) return {};
    const auto label = health.contains("model_label") && health["model_label"].is_string()
                           ? health["model_label"].get<std::string>() : std::string();
    return model + "|" + label;
}

inline bool ChatModelChanged(const std::string &saved, const std::string &current)
{
    return !saved.empty() && !current.empty() && saved != current;
}
inline bool ChatModelListNeedsRefreshAfterStatus(bool modelChanged, bool managerSwitchWatching) noexcept
{
    return modelChanged && !managerSwitchWatching;
}

inline Json ResetChatSamplingForModelChange(Json sampling)
{
    if (!sampling.is_object()) return Json::object();
    for (auto it = sampling.begin(); it != sampling.end();)
    {
        if (it.value().is_object())
        {
            for (const auto *key : {"reasoning_effort", "temperature", "top_p", "top_k", "min_p",
                                    "repetition_penalty", "frequency_penalty", "presence_penalty"})
                it.value().erase(key);
            if (it.value().empty()) { it = sampling.erase(it); continue; }
        }
        ++it;
    }
    return sampling;
}

inline std::wstring ChatCurrentChatId(const Json &prefs)
{
    return prefs.is_object() && prefs.contains("current_chat") && prefs["current_chat"].is_string()
               ? Wide(prefs["current_chat"].get<std::string>())
               : std::wstring();
}

inline int ChatPreferredIndex(const std::vector<std::wstring> &ids, const std::wstring &preferred)
{
    if (!preferred.empty())
        for (size_t i = 0; i < ids.size(); ++i)
            if (ids[i] == preferred) return static_cast<int>(i);
    return ids.empty() ? -1 : 0;
}

inline bool ChatMcpEnabled(const Json &prefs)
{
    return !prefs.is_object() || !prefs.contains("mcp") || !prefs["mcp"].is_boolean() || prefs["mcp"].get<bool>();
}

inline std::string ChatMonitorGpuOpenKey(const Json &prefs)
{
    return prefs.is_object() && prefs.contains("gpu_open") && prefs["gpu_open"].is_string()
               ? prefs["gpu_open"].get<std::string>()
               : std::string();
}

inline bool ChatSidebarOpen(const Json &prefs)
{
    return !prefs.is_object() || !prefs.contains("side_open") || !prefs["side_open"].is_boolean() ||
           prefs["side_open"].get<bool>();
}

inline bool ChatShowThinking(const Json &prefs)
{
    return !prefs.is_object() || !prefs.contains("show_thinking") || !prefs["show_thinking"].is_boolean()
               ? true
               : prefs["show_thinking"].get<bool>();
}

inline std::string ChatDefaultInstructions(const Json &prefs)
{
    return prefs.is_object() && prefs.contains("system") && prefs["system"].is_string()
               ? prefs["system"].get<std::string>()
               : std::string();
}

constexpr bool NativeInstructionAutosaveNeeded(bool fieldFocused, bool changed) noexcept
{
    return fieldFocused && changed;
}
