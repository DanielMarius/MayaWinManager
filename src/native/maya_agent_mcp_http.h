#pragma once

#include "maya_agent_mcp_config.h"
#include <winhttp.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <map>
#include <mutex>
#include <set>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace maya_agent_mcp_stdio
{

constexpr std::size_t HttpMaxFrameBytes = 8 * 1024 * 1024;
constexpr std::size_t HttpMaxListedTools = 128;
constexpr int HttpMaxToolPages = 8;
constexpr DWORD HttpDiscoverTimeoutMs = 8000;
constexpr DWORD HttpListTimeoutMs = 15000;
constexpr DWORD HttpToolTimeoutMs = 120000;

struct StreamableUrl
{
    std::wstring host;
    std::wstring target;
    INTERNET_PORT port = INTERNET_DEFAULT_HTTPS_PORT;
    bool secure = true;
};

inline StreamableUrl ParseStreamableUrl(const std::string &url)
{
    if (!maya_agent_mcp_config::ValidStreamableHttpUrl(url))
        throw std::runtime_error("MCP Streamable HTTP URL is invalid or violates endpoint security rules.");
    const auto wide = Wide(url);
    URL_COMPONENTS parts{};
    parts.dwStructSize = sizeof(parts);
    parts.dwSchemeLength = parts.dwHostNameLength = parts.dwUserNameLength =
        parts.dwPasswordLength = parts.dwUrlPathLength = parts.dwExtraInfoLength = static_cast<DWORD>(-1);
    if (!WinHttpCrackUrl(wide.c_str(), static_cast<DWORD>(wide.size()), 0, &parts) ||
        !parts.lpszHostName || !parts.dwHostNameLength)
        throw std::runtime_error("MCP Streamable HTTP URL could not be parsed.");
    StreamableUrl result;
    result.host.assign(parts.lpszHostName, parts.dwHostNameLength);
    result.target = parts.dwUrlPathLength ? std::wstring(parts.lpszUrlPath, parts.dwUrlPathLength) : L"/";
    if (result.target.empty()) result.target = L"/";
    if (parts.dwExtraInfoLength) result.target.append(parts.lpszExtraInfo, parts.dwExtraInfoLength);
    result.port = parts.nPort;
    result.secure = parts.nScheme == INTERNET_SCHEME_HTTPS;
    return result;
}

inline std::string Base64Utf8(const std::string &input)
{
    static constexpr char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string output;
    output.reserve(((input.size() + 2) / 3) * 4);
    for (std::size_t i = 0; i < input.size(); i += 3)
    {
        const auto a = static_cast<unsigned char>(input[i]);
        const auto b = i + 1 < input.size() ? static_cast<unsigned char>(input[i + 1]) : 0;
        const auto c = i + 2 < input.size() ? static_cast<unsigned char>(input[i + 2]) : 0;
        output.push_back(alphabet[a >> 2]);
        output.push_back(alphabet[((a & 3) << 4) | (b >> 4)]);
        output.push_back(i + 1 < input.size() ? alphabet[((b & 15) << 2) | (c >> 6)] : '=');
        output.push_back(i + 2 < input.size() ? alphabet[c & 63] : '=');
    }
    return output;
}

inline std::string ModernHeaderValue(const std::string &value)
{
    const bool safe = !value.empty() &&
        std::all_of(value.begin(), value.end(), [](unsigned char ch) { return ch == '\t' || (ch >= 0x20 && ch <= 0x7e); }) &&
        value.front() != ' ' && value.front() != '\t' && value.back() != ' ' && value.back() != '\t' &&
        !(value.rfind("=?base64?", 0) == 0 && value.size() >= 11 && value.substr(value.size() - 2) == "?=");
    return safe ? value : "=?base64?" + Base64Utf8(value) + "?=";
}

struct ParameterHeader
{
    std::vector<std::string> path;
    std::string name;
    std::string type;
};

inline bool CollectParameterHeadersAt(const Json &node, bool reachable, std::vector<std::string> &path,
                                      std::vector<ParameterHeader> &headers, std::set<std::string> &seen,
                                      std::string &failure, int depth = 0)
{
    if (depth > 32) { failure = "MCP tool schema nesting exceeded the HTTP header scan limit."; return false; }
    if (node.is_object())
    {
        if (node.contains("x-mcp-header"))
        {
            if (!reachable || path.empty() || !node["x-mcp-header"].is_string())
            { failure = "MCP tool has an x-mcp-header annotation outside a static properties path."; return false; }
            const auto headerName = node["x-mcp-header"].get<std::string>();
            if (!maya_agent_mcp_config::ValidHttpHeaderName(headerName))
            { failure = "MCP tool has an invalid x-mcp-header name."; return false; }
            const auto type = node.contains("type") && node["type"].is_string()
                ? node["type"].get<std::string>() : std::string();
            if (type != "string" && type != "integer" && type != "boolean")
            { failure = "MCP x-mcp-header parameters must have string, integer, or boolean type."; return false; }
            std::string key = headerName;
            std::transform(key.begin(), key.end(), key.begin(), [](unsigned char ch) {
                return static_cast<char>((ch >= 'A' && ch <= 'Z') ? ch - 'A' + 'a' : ch);
            });
            if (!seen.insert(key).second)
            { failure = "MCP tool has duplicate x-mcp-header names."; return false; }
            headers.push_back({path, headerName, type});
        }
        for (auto it = node.begin(); it != node.end(); ++it)
        {
            if (it.key() == "properties" && it.value().is_object())
            {
                for (auto property = it.value().begin(); property != it.value().end(); ++property)
                {
                    path.push_back(property.key());
                    if (!CollectParameterHeadersAt(property.value(), reachable, path, headers, seen, failure, depth + 1))
                        return false;
                    path.pop_back();
                }
            }
            else if (it.value().is_object() || it.value().is_array())
            {
                if (!CollectParameterHeadersAt(it.value(), false, path, headers, seen, failure, depth + 1)) return false;
            }
        }
    }
    else if (node.is_array())
    {
        for (const auto &item : node)
            if ((item.is_object() || item.is_array()) &&
                !CollectParameterHeadersAt(item, false, path, headers, seen, failure, depth + 1)) return false;
    }
    return true;
}

inline bool CollectParameterHeaders(const Json &tool, std::vector<ParameterHeader> &headers, std::string &failure)
{
    headers.clear();
    failure.clear();
    if (!tool.contains("inputSchema") || !tool["inputSchema"].is_object()) return true;
    std::vector<std::string> path;
    std::set<std::string> seen;
    return CollectParameterHeadersAt(tool["inputSchema"], true, path, headers, seen, failure);
}

inline bool ResolveHeaderArgument(const Json &arguments, const ParameterHeader &header,
                                  std::string &value, bool &present)
{
    const Json *current = &arguments;
    for (const auto &name : header.path)
    {
        if (!current->is_object() || !current->contains(name)) { present = false; return true; }
        current = &(*current)[name];
    }
    if (current->is_null()) { present = false; return true; }
    present = true;
    if (header.type == "string")
    {
        if (!current->is_string()) return false;
        value = current->get<std::string>();
    }
    else if (header.type == "integer")
    {
        if (!current->is_number_integer()) return false;
        if (current->is_number_unsigned())
        {
            const auto number = current->get<std::uint64_t>();
            if (number > 9007199254740991ULL) return false;
            value = std::to_string(number);
        }
        else
        {
            const auto number = current->get<std::int64_t>();
            if (number < -9007199254740991LL || number > 9007199254740991LL) return false;
            value = std::to_string(number);
        }
    }
    else
    {
        if (!current->is_boolean()) return false;
        value = current->get<bool>() ? "true" : "false";
    }
    return true;
}

struct HttpExchange
{
    std::string requestId;
    DWORD status = 0;
    std::string contentType;
    std::string sessionId;
    std::string body;
};

class StreamableHttpClient : public maya_agent_mcp_config::Client
{
public:
    StreamableHttpClient(std::string id, Json normalized)
        : id_(std::move(id)), normalized_(std::move(normalized)), url_(ParseStreamableUrl(normalized_.value("url", std::string())))
    {
        if (normalized_.contains("header_names") && normalized_["header_names"].is_array())
            for (const auto &name : normalized_["header_names"])
                if (name.is_string()) headerNames_.push_back(name.get<std::string>());
    }

    ~StreamableHttpClient() override { Shutdown(); }
    StreamableHttpClient(const StreamableHttpClient &) = delete;
    StreamableHttpClient &operator=(const StreamableHttpClient &) = delete;

    std::vector<Json> ListTools(const std::atomic_bool &cancelled) override
    {
        std::lock_guard<std::mutex> lock(requestMutex_);
        EnsureConnectedLocked(cancelled);
        std::vector<Json> tools;
        std::map<std::string, std::vector<ParameterHeader>> schemas;
        std::set<std::string> cursors;
        std::string cursor;
        for (int page = 0; page < HttpMaxToolPages; ++page)
        {
            Json params = Json::object();
            if (!cursor.empty()) params["cursor"] = cursor;
            const auto response = RequestLocked("tools/list", std::move(params), HttpListTimeoutMs, cancelled);
            const auto result = CheckResult(response, "tools/list");
            if (!result.contains("tools") || !result["tools"].is_array())
                throw std::runtime_error("MCP HTTP connector '" + id_ + "' returned an invalid tools/list result.");
            for (const auto &tool : result["tools"])
            {
                if (tools.size() >= HttpMaxListedTools)
                    throw std::runtime_error("MCP HTTP connector '" + id_ + "' exceeded the 128-tool catalog limit.");
                if (!tool.is_object() || !tool.contains("name") || !tool["name"].is_string()) continue;
                std::vector<ParameterHeader> headers;
                std::string failure;
                if (!CollectParameterHeaders(tool, headers, failure)) continue;
                const auto name = tool["name"].get<std::string>();
                if (name.empty() || name.size() > 256 || name.find('\0') != std::string::npos) continue;
                schemas[name] = std::move(headers);
                tools.push_back(tool);
            }
            cursor = result.contains("nextCursor") && result["nextCursor"].is_string()
                ? result["nextCursor"].get<std::string>() : std::string();
            if (cursor.empty())
            {
                toolHeaders_ = std::move(schemas);
                return tools;
            }
            if (cursor.size() > 1024 || !cursors.insert(cursor).second)
                throw std::runtime_error("MCP HTTP connector '" + id_ + "' returned an invalid or repeated pagination cursor.");
        }
        throw std::runtime_error("MCP HTTP connector '" + id_ + "' exceeded the 8-page tools/list limit.");
    }

    Json CallTool(const std::string &name, const Json &arguments, const std::atomic_bool &cancelled) override
    {
        if (name.empty() || name.size() > 256 || name.find('\0') != std::string::npos ||
            !arguments.is_object() || arguments.dump().size() > 24 * 1024)
            throw std::runtime_error("MCP tool name or arguments exceed Maya Agent's safety limits.");
        std::lock_guard<std::mutex> lock(requestMutex_);
        EnsureConnectedLocked(cancelled);
        std::vector<ParameterHeader> headers;
        const auto schema = toolHeaders_.find(name);
        if (protocol_ == Protocol::modern && schema != toolHeaders_.end()) headers = schema->second;
        return RequestLocked("tools/call", Json{{"name", name}, {"arguments", arguments}}, HttpToolTimeoutMs,
                             cancelled, &headers);
    }

    void Shutdown() noexcept override
    {
        CancelActive();
        std::lock_guard<std::mutex> lock(requestMutex_);
        protocol_ = Protocol::unknown;
        protocolVersion_.clear();
        sessionId_.clear();
        toolHeaders_.clear();
    }

    const Json &Configuration() const noexcept override { return normalized_; }

private:
    enum class Protocol { unknown, modern, legacy };

    static bool IsModernVersion(const std::string &version)
    {
        return version == maya_agent_mcp_config::ProtocolLatest;
    }

    static std::vector<std::string> SupportedVersions(const Json &response)
    {
        std::vector<std::string> result;
        const Json *source = nullptr;
        if (response.contains("result") && response["result"].is_object() && response["result"].contains("supportedVersions"))
            source = &response["result"]["supportedVersions"];
        else if (response.contains("error") && response["error"].is_object() && response["error"].contains("data") &&
                 response["error"]["data"].is_object() && response["error"]["data"].contains("supported"))
            source = &response["error"]["data"]["supported"];
        if (source && source->is_array())
            for (const auto &version : *source) if (version.is_string()) result.push_back(version.get<std::string>());
        return result;
    }

    static std::string PreferredSupportedVersion(const std::vector<std::string> &supported)
    {
        if (std::find(supported.begin(), supported.end(), maya_agent_mcp_config::ProtocolLatest) != supported.end())
            return maya_agent_mcp_config::ProtocolLatest;
        for (const auto *version : maya_agent_mcp_config::LegacyProtocols)
            if (std::find(supported.begin(), supported.end(), version) != supported.end()) return version;
        return {};
    }

    Json ModernMeta() const
    {
        return Json{{"io.modelcontextprotocol/protocolVersion", protocolVersion_},
                    {"io.modelcontextprotocol/clientInfo", {{"name", "Maya Win-Manager"}, {"version", "0.0.7-dev"}}},
                    {"io.modelcontextprotocol/clientCapabilities", Json::object()}};
    }

    void EnsureConnectedLocked(const std::atomic_bool &cancelled)
    {
        if (cancelled.load()) throw std::runtime_error("MCP operation cancelled by the user.");
        if (protocol_ != Protocol::unknown) return;
        protocolVersion_ = maya_agent_mcp_config::ProtocolLatest;
        Json discoverParams{{"_meta", ModernMeta()}};
        const auto discover = RequestExchange("server/discover", std::move(discoverParams), HttpDiscoverTimeoutMs,
                                             cancelled, true, nullptr, false);
        if (discover.status >= 200 && discover.status < 300)
        {
            const auto response = ParseResponse(discover, discover.requestId, true);
            if (!response.contains("error"))
            {
                const auto selected = PreferredSupportedVersion(SupportedVersions(response));
                if (selected.empty()) throw std::runtime_error("MCP HTTP connector '" + id_ + "' did not advertise a supported protocol version.");
                if (IsModernVersion(selected)) { protocolVersion_ = selected; protocol_ = Protocol::modern; return; }
                InitializeLegacyLocked(selected, cancelled);
                return;
            }
            if (response["error"].is_object() && response["error"].value("code", 0) == -32022)
            {
                const auto selected = PreferredSupportedVersion(SupportedVersions(response));
                if (selected.empty()) throw std::runtime_error("MCP HTTP connector '" + id_ + "' listed no compatible protocol version.");
                if (IsModernVersion(selected)) { protocolVersion_ = selected; protocol_ = Protocol::modern; return; }
                InitializeLegacyLocked(selected, cancelled);
                return;
            }
        }
        else
        {
            if ((discover.status == 400 || discover.status == 404 || discover.status == 405) && !discover.body.empty())
            {
                const auto response = ParseResponse(discover, discover.requestId, false);
                if (response.contains("error") && response["error"].is_object())
                {
                    const auto code = response["error"].value("code", 0);
                    if (code == -32022)
                    {
                        const auto selected = PreferredSupportedVersion(SupportedVersions(response));
                        if (selected.empty()) throw std::runtime_error("MCP HTTP connector '" + id_ + "' rejected the protocol version and listed no compatible version.");
                        if (IsModernVersion(selected)) { protocolVersion_ = selected; protocol_ = Protocol::modern; return; }
                        InitializeLegacyLocked(selected, cancelled);
                        return;
                    }
                    if (code == -32020)
                        throw std::runtime_error("MCP HTTP connector rejected Maya Agent's protocol metadata headers; its modern protocol support is incompatible.");
                    if (code == -32601)
                        throw std::runtime_error("MCP HTTP endpoint returned a modern method-not-found error for server/discover; its protocol implementation is incompatible.");
                }
            }
            else if (!(discover.status == 400 || discover.status == 404 || discover.status == 405))
                throw HttpFailure(discover);
        }
        InitializeLegacyLocked(maya_agent_mcp_config::LegacyProtocols[0], cancelled);
    }

    void InitializeLegacyLocked(const std::string &requested, const std::atomic_bool &cancelled)
    {
        std::vector<std::string> attempts{requested};
        for (const auto *version : maya_agent_mcp_config::LegacyProtocols)
            if (std::find(attempts.begin(), attempts.end(), version) == attempts.end()) attempts.push_back(version);
        std::string lastError;
        for (const auto &version : attempts)
        {
            if (cancelled.load()) throw std::runtime_error("MCP initialization cancelled by the user.");
            sessionId_.clear();
            protocolVersion_ = version;
            Json params{{"protocolVersion", version}, {"capabilities", {{"tools", {{"listChanged", false}}}}},
                        {"clientInfo", {{"name", "Maya Win-Manager"}, {"version", "0.0.7-dev"}}}};
            HttpExchange exchange;
            try { exchange = RequestExchange("initialize", std::move(params), HttpDiscoverTimeoutMs, cancelled, false, nullptr, false); }
            catch (const std::exception &error) { lastError = error.what(); continue; }
            sessionId_ = exchange.sessionId;
            if (exchange.status < 200 || exchange.status >= 300)
            {
                lastError = "HTTP " + std::to_string(exchange.status);
                continue;
            }
            Json response;
            try { response = ParseResponse(exchange, exchange.requestId, true); }
            catch (const std::exception &error) { lastError = error.what(); continue; }
            if (response.contains("error"))
            {
                lastError = "the remote server rejected MCP initialization";
                continue;
            }
            if (!response.contains("result") || !response["result"].is_object())
            {
                lastError = "MCP initialize returned an invalid result.";
                continue;
            }
            const auto negotiated = response["result"].value("protocolVersion", version);
            const bool known = std::find(std::begin(maya_agent_mcp_config::LegacyProtocols),
                std::end(maya_agent_mcp_config::LegacyProtocols), negotiated) != std::end(maya_agent_mcp_config::LegacyProtocols);
            if (!known) { lastError = "MCP initialize selected an unsupported protocol version."; continue; }
            protocolVersion_ = negotiated;
            protocol_ = Protocol::legacy;
            const auto initialized = RequestExchange("notifications/initialized", Json::object(), HttpDiscoverTimeoutMs,
                                                     cancelled, false, nullptr, true);
            if (initialized.status != 202 && (initialized.status < 200 || initialized.status >= 300))
                throw HttpFailure(initialized);
            return;
        }
        protocol_ = Protocol::unknown;
        throw std::runtime_error("MCP HTTP connector '" + id_ + "' could not negotiate Streamable HTTP (" + lastError + ").");
    }

    Json RequestLocked(const std::string &method, Json params, DWORD timeoutMs,
                       const std::atomic_bool &cancelled, const std::vector<ParameterHeader> *parameterHeaders = nullptr)
    {
        const bool modern = protocol_ == Protocol::modern;
        if (modern)
        {
            if (!params.is_object()) params = Json::object();
            params["_meta"] = ModernMeta();
        }
        const auto exchange = RequestExchange(method, std::move(params), timeoutMs, cancelled, modern, parameterHeaders, false);
        if (exchange.status < 200 || exchange.status >= 300) throw HttpFailure(exchange);
        auto response = ParseResponse(exchange, exchange.requestId, true);
        if (response.contains("error") && !response["error"].is_object())
            throw std::runtime_error("MCP HTTP connector returned an invalid JSON-RPC error.");
        return response;
    }

    static std::string NextId()
    {
        static std::atomic<std::uint64_t> sequence{1};
        return "mcp-http-" + std::to_string(GetCurrentProcessId()) + "-" +
               std::to_string(sequence.fetch_add(1, std::memory_order_relaxed));
    }

    HttpExchange RequestExchange(const std::string &method, Json params, DWORD timeoutMs,
                                 const std::atomic_bool &cancelled, bool modern,
                                 const std::vector<ParameterHeader> *parameterHeaders, bool notification)
    {
        if (cancelled.load()) throw std::runtime_error("MCP request cancelled by the user.");
        std::string requestId;
        Json payload{{"jsonrpc", "2.0"}, {"method", method}, {"params", std::move(params)}};
        if (!notification)
        {
            requestId = NextId();
            payload["id"] = requestId;
        }
        if (modern) payload["params"]["_meta"] = ModernMeta();
        const auto body = payload.dump(-1, ' ', false, Json::error_handler_t::replace);
        if (body.size() > 1024 * 1024) throw std::runtime_error("MCP HTTP request exceeded the 1 MiB body limit.");

        HINTERNET session = WinHttpOpen(L"Maya Win-Manager MCP/0.0.7-dev", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                        WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
        if (!session) throw std::runtime_error("MCP HTTP connection could not be opened.");
        WinHttpSetTimeouts(session, 5000, 5000, 30000, timeoutMs);
        HINTERNET connection = WinHttpConnect(session, url_.host.c_str(), url_.port, 0);
        if (!connection) { WinHttpCloseHandle(session); throw std::runtime_error("MCP HTTP endpoint connection failed."); }
        HINTERNET request = WinHttpOpenRequest(connection, L"POST", url_.target.c_str(),
                                               nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                               url_.secure ? WINHTTP_FLAG_SECURE : 0);
        if (!request) { WinHttpCloseHandle(connection); WinHttpCloseHandle(session); throw std::runtime_error("MCP HTTP request could not be created."); }
        DWORD redirectPolicy = WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
        if (!WinHttpSetOption(request, WINHTTP_OPTION_REDIRECT_POLICY, &redirectPolicy, sizeof(redirectPolicy)))
        {
            WinHttpCloseHandle(request);
            WinHttpCloseHandle(connection);
            WinHttpCloseHandle(session);
            throw std::runtime_error("MCP HTTP redirect protection could not be enabled; the connector was not contacted.");
        }
        active_.store(request, std::memory_order_release);
        std::atomic_bool finished{false};
        std::thread cancellation;
        try
        {
            cancellation = std::thread([&] {
                while (!finished.load(std::memory_order_acquire))
                {
                    if (cancelled.load(std::memory_order_acquire)) { CancelActive(); return; }
                    Sleep(25);
                }
            });
        }
        catch (...)
        {
            if (active_.exchange(nullptr, std::memory_order_acq_rel) == request) WinHttpCloseHandle(request);
            WinHttpCloseHandle(connection);
            WinHttpCloseHandle(session);
            throw;
        }
        HttpExchange result;
        result.requestId = requestId;
        std::wstring headers;
        struct WipeHeaders
        {
            std::wstring &value;
            ~WipeHeaders() { if (!value.empty()) SecureZeroMemory(value.data(), value.size() * sizeof(wchar_t)); }
        } wipeHeaders{headers};
        try
        {
            headers = L"Accept: application/json, text/event-stream\r\nContent-Type: application/json\r\n";
            if (modern)
            {
                headers += L"MCP-Protocol-Version: " + Wide(protocolVersion_) + L"\r\n";
                headers += L"Mcp-Method: " + Wide(method) + L"\r\n";
                if (payload["params"].contains("name") && payload["params"]["name"].is_string())
                    headers += L"Mcp-Name: " + Wide(ModernHeaderValue(payload["params"]["name"].get<std::string>())) + L"\r\n";
                else if (payload["params"].contains("uri") && payload["params"]["uri"].is_string())
                    headers += L"Mcp-Name: " + Wide(ModernHeaderValue(payload["params"]["uri"].get<std::string>())) + L"\r\n";
                if (method == "tools/call" && parameterHeaders)
                    AppendParameterHeaders(headers, *parameterHeaders, payload["params"]["arguments"]);
            }
            if (!modern && !protocolVersion_.empty()) headers += L"MCP-Protocol-Version: " + Wide(protocolVersion_) + L"\r\n";
            if (!sessionId_.empty()) headers += L"Mcp-Session-Id: " + Wide(sessionId_) + L"\r\n";
            AppendCredentialHeaders(headers);
            const BOOL sent = WinHttpAddRequestHeaders(request, headers.c_str(), static_cast<DWORD>(headers.size()), WINHTTP_ADDREQ_FLAG_ADD) &&
                WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
                    body.empty() ? WINHTTP_NO_REQUEST_DATA : const_cast<char *>(body.data()),
                    static_cast<DWORD>(body.size()), static_cast<DWORD>(body.size()), 0) &&
                WinHttpReceiveResponse(request, nullptr);
            if (!sent) throw std::runtime_error(cancelled.load() ? "MCP request cancelled by the user." : "MCP HTTP endpoint request failed.");
            DWORD statusSize = sizeof(result.status);
            if (!WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                                     WINHTTP_HEADER_NAME_BY_INDEX, &result.status, &statusSize, WINHTTP_NO_HEADER_INDEX))
                throw std::runtime_error("MCP HTTP endpoint returned no status code.");
            result.contentType = ReadHeader(request, WINHTTP_QUERY_CONTENT_TYPE);
            std::transform(result.contentType.begin(), result.contentType.end(), result.contentType.begin(), [](unsigned char ch) {
                return static_cast<char>((ch >= 'A' && ch <= 'Z') ? ch - 'A' + 'a' : ch);
            });
            result.sessionId = ReadHeader(request, WINHTTP_QUERY_CUSTOM, L"Mcp-Session-Id");
            if (result.sessionId.size() > 256 || result.sessionId.find_first_of("\r\n") != std::string::npos)
                throw std::runtime_error("MCP HTTP endpoint returned an invalid session identifier.");
            if (!notification) ReadBody(request, result.body, cancelled);
        }
        catch (...)
        {
            finished.store(true, std::memory_order_release);
            if (cancellation.joinable()) cancellation.join();
            if (active_.exchange(nullptr, std::memory_order_acq_rel) == request) WinHttpCloseHandle(request);
            WinHttpCloseHandle(connection);
            WinHttpCloseHandle(session);
            if (cancelled.load()) throw std::runtime_error("MCP request cancelled by the user.");
            throw;
        }
        finished.store(true, std::memory_order_release);
        if (cancellation.joinable()) cancellation.join();
        if (active_.exchange(nullptr, std::memory_order_acq_rel) == request) WinHttpCloseHandle(request);
        WinHttpCloseHandle(connection);
        WinHttpCloseHandle(session);
        if (cancelled.load()) throw std::runtime_error("MCP request cancelled by the user.");
        return result;
    }

    void AppendCredentialHeaders(std::wstring &headers) const
    {
        for (const auto &name : headerNames_)
        {
            std::wstring value;
            if (!maya_agent_mcp_config::ReadCredential(
                    maya_agent_mcp_config::HeaderCredentialTarget(id_, name), value))
                throw std::runtime_error("MCP HTTP connector '" + id_ + "' is missing a saved Windows Credential Manager header. Re-import its config to save it.");
            struct Wipe { std::wstring &value; ~Wipe() { if (!value.empty()) SecureZeroMemory(value.data(), value.size() * sizeof(wchar_t)); } } wipe{value};
            if (value.empty() || value.find_first_of(L"\r\n") != std::wstring::npos ||
                std::any_of(value.begin(), value.end(), [](wchar_t ch) { return ch < 0x20 || ch > 0x7e; }))
                throw std::runtime_error("MCP HTTP connector credential contains an unsafe header value.");
            headers += Wide(name) + L": " + value + L"\r\n";
        }
    }

    static void AppendParameterHeaders(std::wstring &headers, const std::vector<ParameterHeader> &parameters,
                                       const Json &arguments)
    {
        for (const auto &parameter : parameters)
        {
            std::string value;
            bool present = false;
            if (!ResolveHeaderArgument(arguments, parameter, value, present))
                throw std::runtime_error("MCP tool argument type does not match its x-mcp-header schema.");
            if (!present) continue;
            if (value.size() > 4096) throw std::runtime_error("MCP x-mcp-header parameter exceeds 4 KiB.");
            headers += L"Mcp-Param-" + Wide(parameter.name) + L": " + Wide(ModernHeaderValue(value)) + L"\r\n";
        }
    }

    static std::string ReadHeader(HINTERNET request, DWORD query, LPCWSTR custom = WINHTTP_HEADER_NAME_BY_INDEX)
    {
        DWORD bytes = 0;
        WinHttpQueryHeaders(request, query, custom, WINHTTP_NO_OUTPUT_BUFFER, &bytes, WINHTTP_NO_HEADER_INDEX);
        if (GetLastError() != ERROR_INSUFFICIENT_BUFFER || bytes < sizeof(wchar_t) || bytes > 8192) return {};
        std::vector<wchar_t> buffer(bytes / sizeof(wchar_t) + 1, L'\0');
        if (!WinHttpQueryHeaders(request, query, custom, buffer.data(), &bytes, WINHTTP_NO_HEADER_INDEX)) return {};
        const auto length = wcsnlen_s(buffer.data(), buffer.size());
        const int needed = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, buffer.data(), static_cast<int>(length), nullptr, 0, nullptr, nullptr);
        if (needed <= 0) return {};
        std::string value(static_cast<std::size_t>(needed), '\0');
        if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, buffer.data(), static_cast<int>(length), value.data(), needed, nullptr, nullptr) != needed)
            return {};
        return value;
    }

    static void ReadBody(HINTERNET request, std::string &body, const std::atomic_bool &cancelled)
    {
        char buffer[8192];
        for (;;)
        {
            if (cancelled.load()) throw std::runtime_error("MCP request cancelled by the user.");
            DWORD available = 0;
            if (!WinHttpQueryDataAvailable(request, &available))
                throw std::runtime_error(cancelled.load() ? "MCP request cancelled by the user." : "MCP HTTP response stream failed.");
            if (!available) break;
            if (body.size() + available > HttpMaxFrameBytes) throw std::runtime_error("MCP HTTP response exceeded the 8 MiB limit.");
            DWORD read = 0;
            if (!WinHttpReadData(request, buffer, std::min<DWORD>(available, sizeof(buffer)), &read))
                throw std::runtime_error(cancelled.load() ? "MCP request cancelled by the user." : "MCP HTTP response stream failed.");
            if (!read) break;
            body.append(buffer, read);
        }
    }

    static Json ParseResponse(const HttpExchange &exchange, const std::string &expectedId, bool requireId)
    {
        const bool isEventStream = exchange.contentType.find("text/event-stream") != std::string::npos;
        if (!isEventStream)
        {
            auto response = Json::parse(exchange.body, nullptr, false);
            if (response.is_discarded() || !response.is_object())
                throw std::runtime_error("MCP HTTP connector returned an invalid JSON-RPC response.");
            if (requireId && (expectedId.empty() || !response.contains("id") ||
                (response["id"].is_string() ? response["id"].get<std::string>() != expectedId : response["id"].dump() != expectedId)))
                throw std::runtime_error("MCP HTTP connector response ID did not match the request.");
            return response;
        }
        std::string data;
        std::size_t cursor = 0;
        Json matched;
        while (cursor <= exchange.body.size())
        {
            auto end = exchange.body.find('\n', cursor);
            if (end == std::string::npos) end = exchange.body.size();
            std::string line = exchange.body.substr(cursor, end - cursor);
            if (!line.empty() && line.back() == '\r') line.pop_back();
            cursor = end == exchange.body.size() ? exchange.body.size() + 1 : end + 1;
            if (line.empty())
            {
                if (!data.empty())
                {
                    auto message = Json::parse(data, nullptr, false);
                    if (!message.is_discarded() && message.is_object() && message.contains("id"))
                    {
                        const auto id = message["id"].is_string() ? message["id"].get<std::string>() : message["id"].dump();
                        if (!expectedId.empty() && id == expectedId) matched = std::move(message);
                    }
                    data.clear();
                }
                continue;
            }
            if (line[0] == ':') continue;
            if (line.rfind("data:", 0) == 0)
            {
                auto value = line.substr(5);
                if (!value.empty() && value.front() == ' ') value.erase(value.begin());
                if (!data.empty()) data.push_back('\n');
                data += value;
            }
        }
        if (!data.empty())
        {
            auto message = Json::parse(data, nullptr, false);
            if (!message.is_discarded() && message.is_object() && message.contains("id"))
            {
                const auto id = message["id"].is_string() ? message["id"].get<std::string>() : message["id"].dump();
                if (!expectedId.empty() && id == expectedId) matched = std::move(message);
            }
        }
        if (requireId && matched.is_null()) throw std::runtime_error("MCP HTTP SSE stream ended without its matching JSON-RPC response.");
        return matched;
    }

    static Json CheckResult(const Json &response, const std::string &method)
    {
        if (response.contains("error"))
        {
            const auto &error = response["error"];
            const auto message = error.is_object() ? error.value("message", std::string("MCP request failed.")) : std::string("MCP returned an invalid JSON-RPC error.");
            throw std::runtime_error("MCP " + method + " failed: " + message);
        }
        if (!response.contains("result") || !response["result"].is_object())
            throw std::runtime_error("MCP " + method + " returned no result object.");
        if (response["result"].contains("resultType") && response["result"]["resultType"].is_string() &&
            response["result"]["resultType"] != "complete")
            throw std::runtime_error("MCP connector requested an interactive round trip that Maya Agent does not support yet.");
        return response["result"];
    }

    static std::string HttpFailure(const HttpExchange &exchange)
    {
        const auto parsed = Json::parse(exchange.body, nullptr, false);
        if (parsed.is_object() && parsed.contains("error") && parsed["error"].is_object())
            return "MCP HTTP endpoint rejected the request (HTTP " + std::to_string(exchange.status) + ").";
        return "MCP HTTP endpoint returned HTTP " + std::to_string(exchange.status) + ".";
    }

    void CancelActive() noexcept
    {
        const auto request = active_.exchange(nullptr, std::memory_order_acq_rel);
        if (request) WinHttpCloseHandle(request);
    }

    std::string id_;
    Json normalized_;
    StreamableUrl url_;
    std::vector<std::string> headerNames_;
    std::map<std::string, std::vector<ParameterHeader>> toolHeaders_;
    std::mutex requestMutex_;
    std::atomic<HINTERNET> active_{nullptr};
    Protocol protocol_ = Protocol::unknown;
    std::string protocolVersion_;
    std::string sessionId_;
};

} // namespace maya_agent_mcp_stdio
