#pragma once

#include "maya_agent_huggingface.h"
#include "maya_agent_mcp_config.h"

namespace maya_agent_services
{
inline constexpr wchar_t GitHubTarget[] = L"MayaXS.WinManager.Agent.GitHub";
inline constexpr wchar_t AdGuardTarget[] = L"MayaXS.WinManager.Agent.AdGuard";
struct Credential
{
    std::wstring value;
    ~Credential() { if (!value.empty()) SecureZeroMemory(value.data(), value.size() * sizeof(wchar_t)); }
};
inline bool IsTool(const std::string &name)
{
    return name == "adguard_status" || name == "adguard_stats" || name == "adguard_query_log" ||
           name == "adguard_rule_add" || name == "adguard_filter_add" || name == "adguard_filter_set_enabled";
}
inline Json ToolSchemas()
{
    Json tools = Json::array();
    const auto add = [&](const char *name, const char *description, Json props, Json required) {
        const Json parameters{{"type", "object"}, {"properties", props}, {"required", required},
                              {"additionalProperties", false}};
        const Json function{{"name", name}, {"description", description}, {"parameters", parameters}};
        tools.push_back(Json{{"type", "function"}, {"function", function}});
    };
    add("adguard_status", "Read the configured AdGuard Home filtering status.", Json::object(), Json::array());
    add("adguard_stats", "Read statistics from the configured AdGuard Home server.", Json::object(), Json::array());
    add("adguard_query_log", "Read recent DNS queries from the configured AdGuard Home server. Results may contain private domains.",
        Json::object(), Json::array());
    add("adguard_rule_add", "Append one custom filtering rule to the configured AdGuard Home server. This changes network filtering.",
        Json{{"rule", {{"type", "string"}, {"minLength", 1}, {"maxLength", 512}}}}, Json::array({"rule"}));
    const Json url{{"type", "string"}, {"minLength", 1}, {"maxLength", 2048}};
    const Json flag{{"type", "boolean"}};
    add("adguard_filter_add", "Subscribe AdGuard Home to a public HTTPS filter list. This changes network filtering. Specify whether it is an allowlist.",
        Json{{"url", url}, {"name", {{"type", "string"}, {"minLength", 1}, {"maxLength", 128}}}, {"whitelist", flag}},
        Json::array({"url", "name", "whitelist"}));
    add("adguard_filter_set_enabled", "Enable or disable an existing AdGuard Home filter subscription by its exact URL. Read adguard_status first.",
        Json{{"url", url}, {"enabled", flag}, {"whitelist", flag}}, Json::array({"url", "enabled", "whitelist"}));
    return tools;
}
struct Address { std::wstring host; INTERNET_PORT port = 0; bool secure = false; };
inline Address ParseAddress(const std::string &text)
{
    // Literal RFC1918 or loopback IPv4 only. This avoids DNS rebinding and proxies.
    if (text.size() > 96 || text.find_first_of("\r\n\0", 0, 3) != std::string::npos)
        throw std::runtime_error("Invalid AdGuard address.");
    const auto wide = Wide(text);
    URL_COMPONENTS u{}; u.dwStructSize = sizeof(u);
    u.dwSchemeLength = u.dwHostNameLength = u.dwUrlPathLength = u.dwExtraInfoLength =
        u.dwUserNameLength = u.dwPasswordLength = static_cast<DWORD>(-1);
    if (!WinHttpCrackUrl(wide.c_str(), 0, 0, &u) ||
        (u.nScheme != INTERNET_SCHEME_HTTP && u.nScheme != INTERNET_SCHEME_HTTPS) ||
        u.dwUserNameLength || u.dwPasswordLength || u.dwExtraInfoLength ||
        (u.dwUrlPathLength && std::wstring(u.lpszUrlPath, u.dwUrlPathLength) != L"/"))
        throw std::runtime_error("Use an HTTP(S) IPv4 address and port without a path or credentials.");
    std::wstring host(u.lpszHostName, u.dwHostNameLength);
    unsigned a = 0, b = 0, c = 0, d = 0; wchar_t extra{};
    if (swscanf_s(host.c_str(), L"%u.%u.%u.%u%c", &a, &b, &c, &d, &extra, 1) != 4 ||
        a > 255 || b > 255 || c > 255 || d > 255 ||
        host != std::to_wstring(a) + L"." + std::to_wstring(b) + L"." + std::to_wstring(c) + L"." + std::to_wstring(d) ||
        !(a == 127 || a == 10 || (a == 172 && b >= 16 && b <= 31) || (a == 192 && b == 168)))
        throw std::runtime_error("AdGuard must use a private or loopback IPv4 address.");
    return {host, u.nPort, u.nScheme == INTERNET_SCHEME_HTTPS};
}
inline void Validate(const std::string &name, const Json &args)
{
    if (!IsTool(name) || !args.is_object()) throw std::runtime_error("Invalid AdGuard tool.");
    if (name == "adguard_filter_add" || name == "adguard_filter_set_enabled") {
        const bool adding = name == "adguard_filter_add";
        if (args.size() != 3 || !args.contains("url") || !args["url"].is_string() ||
            !MayaAgentIsPublicHttpsUrl(args["url"].get<std::string>()) ||
            !args.contains("whitelist") || !args["whitelist"].is_boolean() ||
            (adding && (!args.contains("name") || !args["name"].is_string() ||
                        !maya_agent_huggingface::SafeText(args["name"].get<std::string>(), 128))) ||
            (!adding && (!args.contains("enabled") || !args["enabled"].is_boolean())))
            throw std::runtime_error("Supply a public HTTPS filter URL, allowlist flag and name or enabled state.");
    } else if (name != "adguard_rule_add") {
        if (!args.empty()) throw std::runtime_error("This AdGuard tool takes no arguments.");
    } else {
        if (args.size() != 1 || !args.contains("rule") || !args["rule"].is_string() ||
            !maya_agent_huggingface::SafeText(args["rule"].get<std::string>()))
            throw std::runtime_error("Supply one single-line filter rule.");
    }
}
inline std::string AdGuardRequest(const Address &address, const std::wstring &path, const wchar_t *method,
                                  const std::string &body, std::atomic<HINTERNET> &active,
                                  const std::atomic_bool &cancelled)
{
    Credential credential;
    maya_agent_mcp_config::ReadCredential(AdGuardTarget, credential.value);
    MayaAgentWebHandle session(WinHttpOpen(L"Maya Win-Manager/0.0.10", WINHTTP_ACCESS_TYPE_NO_PROXY,
                                          WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0));
    if (!session.Get() || !WinHttpSetTimeouts(session.Get(), 5000, 5000, 10000, 15000))
        throw std::runtime_error("Could not initialize AdGuard connection.");
    MayaAgentWebHandle connection(WinHttpConnect(session.Get(), address.host.c_str(), address.port, 0));
    if (!connection.Get()) throw std::runtime_error("Could not connect to AdGuard.");
    auto raw = WinHttpOpenRequest(connection.Get(), method, path.c_str(), nullptr, WINHTTP_NO_REFERER,
                                  WINHTTP_DEFAULT_ACCEPT_TYPES, address.secure ? WINHTTP_FLAG_SECURE : 0);
    if (!raw) throw std::runtime_error("Could not open AdGuard request.");
    MayaAgentWebRequest request(raw, active);
    DWORD noRedirect = WINHTTP_DISABLE_REDIRECTS;
    if (!WinHttpSetOption(request.Get(), WINHTTP_OPTION_DISABLE_FEATURE, &noRedirect, sizeof(noRedirect)))
        throw std::runtime_error("Could not disable AdGuard redirects.");
    std::wstring headers = L"Content-Type: application/json\r\n";
    if (!credential.value.empty()) {
        const auto encoded = maya_agent_huggingface::Base64(Utf8(credential.value));
        headers += L"Authorization: Basic " + Wide(encoded) + L"\r\n";
    }
    const BOOL sent = !cancelled.load() && WinHttpSendRequest(request.Get(), headers.c_str(), static_cast<DWORD>(headers.size()),
        body.empty() ? WINHTTP_NO_REQUEST_DATA : const_cast<char *>(body.data()),
        static_cast<DWORD>(body.size()), static_cast<DWORD>(body.size()), 0);
    SecureZeroMemory(headers.data(), headers.size() * sizeof(wchar_t));
    if (!sent || !WinHttpReceiveResponse(request.Get(), nullptr)) throw std::runtime_error("AdGuard request failed or was cancelled.");
    DWORD status = 0, size = sizeof(status);
    if (!WinHttpQueryHeaders(request.Get(), WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
        WINHTTP_HEADER_NAME_BY_INDEX, &status, &size, WINHTTP_NO_HEADER_INDEX) || status < 200 || status >= 300)
        throw std::runtime_error("AdGuard returned HTTP " + std::to_string(status) + ".");
    std::string result; char buffer[8192];
    for (;;) {
        DWORD count = 0;
        if (cancelled.load() || !WinHttpReadData(request.Get(), buffer, sizeof(buffer), &count))
            throw std::runtime_error("AdGuard response failed.");
        if (!count) break;
        if (result.size() + count > 2 * 1024 * 1024) throw std::runtime_error("AdGuard response exceeds the size limit.");
        result.append(buffer, count);
    }
    return result;
}
inline std::string Execute(const std::string &name, const Json &args, const std::string &url,
                           std::atomic<HINTERNET> &active, const std::atomic_bool &cancelled)
{
    Validate(name, args);
    const auto address = ParseAddress(url);
    if (name == "adguard_filter_add") {
        (void)AdGuardRequest(address, L"/control/filtering/add_url", L"POST", args.dump(), active, cancelled);
        return "AdGuard accepted the filter subscription.";
    }
    if (name == "adguard_filter_set_enabled") {
        const auto current = AdGuardRequest(address, L"/control/filtering/status", L"GET", {}, active, cancelled);
        const auto data = Json::parse(current, nullptr, false);
        const auto list = args.at("whitelist").get<bool>() ? "whitelist_filters" : "filters";
        if (!data.is_object() || !data.contains(list) || !data.at(list).is_array())
            throw std::runtime_error("AdGuard did not return its filter subscriptions.");
        for (const auto &filter : data.at(list)) {
            if (!filter.is_object() || !filter.contains("url") || filter.at("url") != args.at("url") ||
                !filter.contains("name") || !filter.at("name").is_string() ||
                !filter.contains("enabled") || !filter.at("enabled").is_boolean()) continue;
            if (filter.at("enabled") == args.at("enabled")) return "Filter already has the requested state.";
            const Json body{{"url", args.at("url")}, {"whitelist", args.at("whitelist")},
                {"data", {{"url", filter.at("url")}, {"name", filter.at("name")}, {"enabled", args.at("enabled")}}}};
            (void)AdGuardRequest(address, L"/control/filtering/set_url", L"POST", body.dump(), active, cancelled);
            return "AdGuard accepted the filter state change.";
        }
        throw std::runtime_error("No matching AdGuard filter subscription was found.");
    }
    if (name == "adguard_rule_add") {
        const auto current = AdGuardRequest(address, L"/control/filtering/status", L"GET", {}, active, cancelled);
        auto data = Json::parse(current, nullptr, false);
        if (!data.is_object() || !data.contains("user_rules") || !data["user_rules"].is_array())
            throw std::runtime_error("AdGuard did not return its existing custom rules.");
        auto &rules = data["user_rules"];
        const auto rule = args.at("rule");
        if (std::find(rules.begin(), rules.end(), rule) != rules.end()) return "Rule already exists.";
        if (rules.size() >= 10000) throw std::runtime_error("AdGuard rule limit reached.");
        rules.push_back(rule);
        (void)AdGuardRequest(address, L"/control/filtering/set_rules", L"POST",
                              Json{{"rules", rules}}.dump(), active, cancelled);
        return "AdGuard accepted the added rule.";
    }
    const auto path = name == "adguard_status" ? L"/control/filtering/status" :
                      name == "adguard_stats" ? L"/control/stats" : L"/control/querylog?limit=25";
    auto response = AdGuardRequest(address, path, L"GET", {}, active, cancelled);
    return "AdGuard response (private network data): " + response.substr(0, 24000);
}
inline std::string CreateGitHubPullRequest(const Json &args, std::atomic<HINTERNET> &active,
                                           const std::atomic_bool &cancelled)
{
    const auto repo = args.at("repository").get<std::string>();
    if (!maya_agent_huggingface::RepositoryId(repo)) throw std::runtime_error("Invalid GitHub repository.");
    Credential credential;
    if (!maya_agent_mcp_config::ReadCredential(GitHubTarget, credential.value))
        throw std::runtime_error("Configure a GitHub token in Plugins/Skills > GitHub settings first.");
    const auto body = Json{{"title", args.at("message")}, {"head", args.at("branch")},
                           {"base", args.at("base")}, {"body", args.at("body")}}.dump();
    const auto response = maya_agent_huggingface::Request(L"api.github.com", Wide("/repos/" + repo + "/pulls"),
        L"POST", credential.value, body, L"application/json", 1024 * 1024, active, cancelled);
    if (response.status < 200 || response.status >= 300) throw std::runtime_error("GitHub redirected the pull request.");
    auto doc = Json::parse(response.body, nullptr, false);
    if (!doc.is_object() || !doc.contains("html_url") || !doc["html_url"].is_string())
        throw std::runtime_error("GitHub returned no pull request URL.");
    return "Pull request created: " + doc["html_url"].get<std::string>();
}
} // namespace maya_agent_services
