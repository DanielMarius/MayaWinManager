#include "maya_agent_mcp_stdio.h"
#include <cassert>
#include <iostream>
#include <map>
#include <sstream>
#include <thread>

using namespace maya_agent_mcp_stdio;

namespace
{
Json Reply(const Json &request, Json result)
{
    return Json{{"jsonrpc", "2.0"}, {"id", request.value("id", Json(nullptr))}, {"result", std::move(result)}};
}

bool IsModern(const Json &request)
{
    return request.contains("params") && request["params"].is_object() &&
           request["params"].contains("_meta") && request["params"]["_meta"].is_object() &&
           request["params"]["_meta"].value("io.modelcontextprotocol/protocolVersion", std::string()) ==
               maya_agent_mcp_config::ProtocolLatest;
}

bool FixtureUsesModern(const std::string &mode)
{
    return mode != "legacy";
}

int RunFixture(const std::string &mode)
{
    std::string line;
    while (std::getline(std::cin, line))
    {
        const auto request = Json::parse(line, nullptr, false);
        if (request.is_discarded() || !request.is_object()) return 31;
        if (!request.contains("id")) continue;
        const auto method = request.value("method", std::string());
        if (mode == "malformed")
        {
            std::cout << "not a JSON-RPC frame" << std::endl;
            continue;
        }
        if (method == "server/discover")
        {
            if (mode == "legacy")
            {
                std::cout << Json{{"jsonrpc", "2.0"}, {"id", request["id"]},
                    {"error", {{"code", -32601}, {"message", "Unknown method"}}}}.dump() << std::endl;
                continue;
            }
            if (!IsModern(request)) return 32;
            auto result = Json{{"resultType", "complete"}, {"supportedVersions", Json::array({"2026-07-28"})},
                              {"capabilities", {{"tools", Json::object()}}}};
            std::cout << Reply(request, result).dump() << std::endl;
        }
        else if (method == "initialize")
        {
            auto result = Json{{"protocolVersion", "2025-11-25"}, {"capabilities", {{"tools", Json::object()}}},
                               {"serverInfo", {{"name", "fixture"}, {"version", "1"}}}};
            std::cout << Reply(request, result).dump() << std::endl;
        }
        else if (method == "tools/list")
        {
            if (FixtureUsesModern(mode) != IsModern(request)) return 33;
            Json result{{"tools", Json::array()}};
            if (!request["params"].value("cursor", std::string()).empty())
                result["tools"].push_back(Json{{"name", "second"}, {"description", "second page"},
                    {"inputSchema", {{"type", "object"}}}});
            else
            {
                result["tools"].push_back(Json{{"name", "echo_tool"}, {"description", "Echo text."},
                    {"inputSchema", {{"type", "object"}, {"properties", {{"text", {{"type", "string"}}}}},
                                      {"required", Json::array({"text"})}}}});
                result["nextCursor"] = "page-two";
            }
            if (mode == "modern") result["resultType"] = "complete";
            std::cout << Reply(request, result).dump() << std::endl;
        }
        else if (method == "tools/call")
        {
            if (FixtureUsesModern(mode) != IsModern(request)) return 34;
            if (mode == "hang") continue;
            const auto arg = request["params"].value("arguments", Json::object());
            auto result = Json{{"content", Json::array({Json{{"type", "text"},
                {"text", "echo:" + arg.value("text", std::string())}}})}};
            if (mode == "modern") result["resultType"] = "complete";
            std::cout << Reply(request, result).dump() << std::endl;
        }
        else if (method == "notifications/initialized")
        {
            continue;
        }
        else
        {
            std::cout << Json{{"jsonrpc", "2.0"}, {"id", request["id"]},
                {"error", {{"code", -32601}, {"message", "Unknown method"}}}}.dump() << std::endl;
        }
    }
    return 0;
}

fs::path CurrentExecutable()
{
    std::vector<wchar_t> path(32768, L'\0');
    const DWORD count = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
    if (!count || count >= path.size()) throw std::runtime_error("Could not locate MCP regression executable.");
    path.resize(count);
    return fs::path(std::wstring(path.data(), count));
}

Server FixtureServer(const std::string &mode)
{
    Server server;
    server.id = "fixture";
    server.command = CurrentExecutable();
    server.cwd = fs::current_path();
    server.args = {L"--mcp-fixture", Wide(mode)};
    server.normalized = Json{{"id", server.id}, {"command", maya_agent_mcp_config::PathUtf8(server.command)},
        {"args", Json::array({"--mcp-fixture", mode})}, {"cwd", maya_agent_mcp_config::PathUtf8(server.cwd)},
        {"env_names", Json::array()}, {"enabled", true}};
    return server;
}

std::string LowerAscii(std::string value)
{
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
        return static_cast<char>((ch >= 'A' && ch <= 'Z') ? ch - 'A' + 'a' : ch);
    });
    return value;
}

class LocalStreamableFixture
{
public:
    explicit LocalStreamableFixture(std::string mode) : mode_(std::move(mode))
    {
        listener_ = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        assert(listener_ != INVALID_SOCKET);
        u_long nonblocking = 1;
        assert(ioctlsocket(listener_, FIONBIO, &nonblocking) == 0);
        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        address.sin_port = 0;
        assert(bind(listener_, reinterpret_cast<const sockaddr *>(&address), sizeof(address)) == 0);
        assert(listen(listener_, 8) == 0);
        int addressLength = sizeof(address);
        assert(getsockname(listener_, reinterpret_cast<sockaddr *>(&address), &addressLength) == 0);
        port_ = ntohs(address.sin_port);
        worker_ = std::thread([this] { Serve(); });
    }

    ~LocalStreamableFixture()
    {
        stopping_ = true;
        if (listener_ != INVALID_SOCKET) closesocket(listener_);
        if (worker_.joinable()) worker_.join();
    }

    std::string Url() const { return "http://127.0.0.1:" + std::to_string(port_) + "/mcp"; }
    bool Failed() const { return failed_.load(); }

private:
    static std::string HeaderValue(const std::map<std::string, std::string> &headers, const std::string &name)
    {
        const auto found = headers.find(LowerAscii(name));
        return found == headers.end() ? std::string() : found->second;
    }

    static bool ReadRequest(SOCKET client, std::string &head, std::string &body)
    {
        std::string bytes;
        char buffer[4096];
        std::size_t bodyLength = 0;
        std::size_t headerEnd = std::string::npos;
        for (;;)
        {
            const int count = recv(client, buffer, sizeof(buffer), 0);
            if (count <= 0) return false;
            bytes.append(buffer, static_cast<std::size_t>(count));
            if (bytes.size() > 2 * 1024 * 1024) return false;
            if (headerEnd == std::string::npos)
            {
                headerEnd = bytes.find("\r\n\r\n");
                if (headerEnd != std::string::npos)
                {
                    head = bytes.substr(0, headerEnd);
                    const auto lowered = LowerAscii(head);
                    const auto contentLength = lowered.find("content-length:");
                    if (contentLength != std::string::npos)
                    {
                        auto begin = contentLength + 15;
                        while (begin < head.size() && (head[begin] == ' ' || head[begin] == '\t')) ++begin;
                        bodyLength = static_cast<std::size_t>(std::strtoull(head.c_str() + begin, nullptr, 10));
                    }
                }
            }
            if (headerEnd != std::string::npos && bytes.size() >= headerEnd + 4 + bodyLength)
            {
                body = bytes.substr(headerEnd + 4, bodyLength);
                return true;
            }
        }
    }

    static std::map<std::string, std::string> ParseHeaders(const std::string &head)
    {
        std::map<std::string, std::string> headers;
        std::istringstream input(head);
        std::string line;
        std::getline(input, line);
        while (std::getline(input, line))
        {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            const auto colon = line.find(':');
            if (colon == std::string::npos) continue;
            auto name = LowerAscii(line.substr(0, colon));
            auto value = line.substr(colon + 1);
            while (!value.empty() && (value.front() == ' ' || value.front() == '\t')) value.erase(value.begin());
            headers[name] = value;
        }
        return headers;
    }

    static bool SendAll(SOCKET client, const std::string &bytes)
    {
        std::size_t sent = 0;
        while (sent < bytes.size())
        {
            const int count = send(client, bytes.data() + sent, static_cast<int>(bytes.size() - sent), 0);
            if (count <= 0) return false;
            sent += static_cast<std::size_t>(count);
        }
        return true;
    }

    static void Respond(SOCKET client, int status, const std::string &contentType, const std::string &body,
                        const std::string &extraHeaders = {})
    {
        const char *reason = status == 200 ? "OK" : (status == 202 ? "Accepted" : status == 404 ? "Not Found" : "Bad Request");
        const auto response = "HTTP/1.1 " + std::to_string(status) + " " + reason + "\r\n" +
            (contentType.empty() ? std::string() : "Content-Type: " + contentType + "\r\n") +
            extraHeaders + "Content-Length: " + std::to_string(body.size()) +
            "\r\nConnection: close\r\n\r\n" + body;
        SendAll(client, response);
    }

    void Handle(SOCKET client)
    {
        std::string head, body;
        if (!ReadRequest(client, head, body)) { failed_ = true; return; }
        const auto headers = ParseHeaders(head);
        const auto request = Json::parse(body, nullptr, false);
        if (!request.is_object() || !request.contains("method")) { failed_ = true; Respond(client, 400, "application/json", "{}"); return; }
        const auto method = request.value("method", std::string());
        const auto requestId = request.contains("id") ? request["id"] : Json(nullptr);
        if (mode_ == "legacy" && method == "server/discover")
        {
            Respond(client, 404, "application/json", "{}");
            return;
        }
        if (method == "notifications/initialized")
        {
            if (mode_ != "legacy" || HeaderValue(headers, "mcp-session-id") != "fixture-session") failed_ = true;
            Respond(client, 202, "", "");
            return;
        }
        if (method == "server/discover")
        {
            if (mode_ != "modern" || HeaderValue(headers, "mcp-method") != method ||
                HeaderValue(headers, "mcp-protocol-version") != maya_agent_mcp_config::ProtocolLatest ||
                !request["params"].contains("_meta")) failed_ = true;
            Json result{{"resultType", "complete"}, {"supportedVersions", Json::array({maya_agent_mcp_config::ProtocolLatest})},
                        {"capabilities", {{"tools", Json::object()}}}};
            Json response{{"jsonrpc", "2.0"}, {"id", requestId}, {"result", result}};
            Respond(client, 200, "application/json", response.dump());
            return;
        }
        if (method == "initialize")
        {
            if (mode_ != "legacy" || request["params"].value("protocolVersion", std::string()) != "2025-11-25") failed_ = true;
            Json result{{"protocolVersion", "2025-11-25"}, {"capabilities", {{"tools", Json::object()}}},
                        {"serverInfo", {{"name", "local-fixture"}, {"version", "1"}}}};
            Json response{{"jsonrpc", "2.0"}, {"id", requestId}, {"result", result}};
            Respond(client, 200, "application/json", response.dump(), "Mcp-Session-Id: fixture-session\r\n");
            return;
        }
        if (mode_ == "modern")
        {
            const auto version = HeaderValue(headers, "mcp-protocol-version");
            if (version != maya_agent_mcp_config::ProtocolLatest ||
                HeaderValue(headers, "mcp-method") != method ||
                !request["params"].contains("_meta") ||
                request["params"]["_meta"].value("io.modelcontextprotocol/protocolVersion", std::string()) != version)
                failed_ = true;
        }
        else if (HeaderValue(headers, "mcp-session-id") != "fixture-session" ||
                 HeaderValue(headers, "mcp-protocol-version") != "2025-11-25") failed_ = true;

        if (method == "tools/list")
        {
            Json tool{{"name", "echo_tool"}, {"description", "Local MCP HTTP test."},
                {"inputSchema", {{"type", "object"}, {"properties", {{"query", {{"type", "string"}, {"x-mcp-header", "Query"}}}}}}}};
            Json result{{"tools", Json::array({tool})}};
            if (mode_ == "modern") result["resultType"] = "complete";
            Json response{{"jsonrpc", "2.0"}, {"id", requestId}, {"result", result}};
            Respond(client, 200, "application/json", response.dump());
            return;
        }
        if (method == "tools/call")
        {
            const auto name = request["params"].value("name", std::string());
            const auto query = request["params"]["arguments"].value("query", std::string());
            if (mode_ == "modern" &&
                (HeaderValue(headers, "mcp-name") != name ||
                 HeaderValue(headers, "mcp-param-query") != "=?base64?IGhlbGxvIA==?=")) failed_ = true;
            auto result = Json{{"content", Json::array({Json{{"type", "text"}, {"text", "echo:" + query}}})}};
            if (mode_ == "modern")
            {
                result["resultType"] = "complete";
                const Json response{{"jsonrpc", "2.0"}, {"id", requestId}, {"result", result}};
                Respond(client, 200, "text/event-stream", "data: " + response.dump() + "\n\n");
            }
            else
            {
                const Json response{{"jsonrpc", "2.0"}, {"id", requestId}, {"result", result}};
                Respond(client, 200, "application/json", response.dump());
            }
            return;
        }
        failed_ = true;
        Respond(client, 404, "application/json", "{}");
    }

    void Serve()
    {
        while (!stopping_.load())
        {
            sockaddr_in peer{};
            int length = sizeof(peer);
            const SOCKET client = accept(listener_, reinterpret_cast<sockaddr *>(&peer), &length);
            if (client == INVALID_SOCKET)
            {
                Sleep(10);
                continue;
            }
            // The listener is nonblocking for shutdown. Read each accepted request in blocking mode.
            u_long blocking = 0;
            if (ioctlsocket(client, FIONBIO, &blocking) != 0)
            {
                failed_ = true;
                closesocket(client);
                continue;
            }
            DWORD timeoutMs = 4000;
            setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char *>(&timeoutMs), sizeof(timeoutMs));
            Handle(client);
            shutdown(client, SD_BOTH);
            closesocket(client);
        }
    }

    std::string mode_;
    SOCKET listener_ = INVALID_SOCKET;
    unsigned short port_ = 0;
    std::atomic_bool stopping_{false};
    std::atomic_bool failed_{false};
    std::thread worker_;
};

void CheckStreamableHttp(const std::string &mode)
{
    LocalStreamableFixture fixture(mode);
    const Json settings = Json::array({Json{{"id", "remote"}, {"transport", "streamable-http"},
        {"url", fixture.Url()}, {"header_names", Json::array()}, {"enabled", true}}});
    const auto normalized = maya_agent_mcp_config::NormalizeServerSettings(settings);
    assert(normalized.size() == 1 && normalized[0].value("transport", std::string()) == "streamable-http");
    std::vector<std::string> warnings;
    std::atomic_bool cancelled{false};
    Pool pool;
    pool.Configure(normalized);
    const auto tools = pool.ListEnabledTools(normalized, cancelled, &warnings);
    if (!warnings.empty() || tools.size() != 1)
    {
        std::cerr << "Streamable HTTP fixture " << mode << ": tools=" << tools.size() << '\n';
        for (const auto &warning : warnings) std::cerr << warning << '\n';
    }
    assert(warnings.empty() && tools.size() == 1 && tools[0].first == "remote" && tools[0].second["name"] == "echo_tool");
    const auto response = pool.CallTool("remote", "echo_tool", Json{{"query", " hello "}}, cancelled);
    assert(response.contains("id") && response["result"]["content"][0]["text"] == "echo: hello ");
    pool.Configure(Json::array());
    assert(!fixture.Failed());
}

void CheckModernAndLegacy(const std::string &mode)
{
    std::atomic_bool cancelled{false};
    StdioClient client(FixtureServer(mode));
    const auto tools = client.ListTools(cancelled);
    assert(tools.size() == 2 && tools[0]["name"] == "echo_tool" && tools[1]["name"] == "second");
    const auto response = client.CallTool("echo_tool", Json{{"text", "hello"}}, cancelled);
    assert(response["result"]["content"][0]["text"] == "echo:hello");
}
}

int main(int argc, char **argv)
{
    if (argc == 3 && std::string(argv[1]) == "--mcp-fixture") return RunFixture(argv[2]);
    assert(argc == 1);
    assert(QuoteWindowsArgument(L"plain") == L"plain");
    assert(QuoteWindowsArgument(L"") == L"\"\"");
    assert(QuoteWindowsArgument(L"two words") == L"\"two words\"");
    CheckModernAndLegacy("modern");
    CheckModernAndLegacy("legacy");

    WSADATA wsa{};
    assert(WSAStartup(MAKEWORD(2, 2), &wsa) == 0);
    assert(maya_agent_mcp_config::ValidStreamableHttpUrl("https://example.com/mcp"));
    assert(maya_agent_mcp_config::ValidStreamableHttpUrl("http://localhost:8080/mcp"));
    assert(!maya_agent_mcp_config::ValidStreamableHttpUrl("http://example.com/mcp"));
    assert(!maya_agent_mcp_config::ValidStreamableHttpUrl("https://user:pass@example.com/mcp"));
    assert(!maya_agent_mcp_config::ValidStreamableHttpUrl("https://example.com/mcp?token=leak"));
    assert(ModernHeaderValue(" hello ") == "=?base64?IGhlbGxvIA==?=");

    CheckStreamableHttp("modern");
    CheckStreamableHttp("legacy");

    std::atomic_bool cancelled{false};
    StdioClient malformed(FixtureServer("malformed"));
    bool malformedRejected = false;
    try { malformed.ListTools(cancelled); }
    catch (const std::exception &) { malformedRejected = true; }
    assert(malformedRejected);

    StdioClient hanging(FixtureServer("hang"));
    assert(hanging.ListTools(cancelled).size() == 2);
    std::atomic_bool cancelCall{false};
    std::atomic_bool cancelFailed{false};
    std::thread call([&] {
        try { hanging.CallTool("echo_tool", Json{{"text", "stop"}}, cancelCall); }
        catch (const std::exception &) { cancelFailed = true; }
    });
    Sleep(200);
    cancelCall = true;
    call.join();
    assert(cancelFailed);
    hanging.Shutdown();

    const auto executable = CurrentExecutable();
    Json imported;
    maya_agent_mcp_config::ImportPlan plan;
    const Json manifest{{"mcpServers", {{"test", {{"command", maya_agent_mcp_config::PathUtf8(executable)},
        {"args", Json::array()}, {"cwd", maya_agent_mcp_config::PathUtf8(fs::current_path())},
        {"env", {{"MCP_TEST_TOKEN", "synthetic-secret"}}}}}}}};
    std::string failure;
    assert(maya_agent_mcp_config::ParseImportManifest(manifest, plan, &failure));
    assert(plan.servers.size() == 1 && plan.servers[0]["enabled"] == false &&
           plan.servers.dump().find("synthetic-secret") == std::string::npos &&
           plan.servers[0]["env_names"][0] == "MCP_TEST_TOKEN" && plan.secrets.size() == 1);
    imported = maya_agent_mcp_config::NormalizeServerSettings(plan.servers);
    assert(imported.size() == 1 && imported[0]["enabled"] == false);
    auto invalid = plan.servers;
    invalid[0]["command"] = "C:/not-installed/server.exe";
    assert(maya_agent_mcp_config::NormalizeServerSettings(invalid).size() == 1);
    invalid[0]["command"] = "C:/not-installed/server.cmd";
    assert(maya_agent_mcp_config::NormalizeServerSettings(invalid).empty());
    Json pathCommand{{"id", "path-test"}, {"command", "where.exe"}, {"args", Json::array()},
        {"cwd", maya_agent_mcp_config::PathUtf8(fs::current_path())}, {"enabled", false}};
    Json pathNormalized;
    assert(maya_agent_mcp_config::ValidateServerObject(pathCommand, "path-test", pathNormalized, &failure));
    assert(pathNormalized["command"].is_string() &&
           fs::path(Wide(pathNormalized["command"].get<std::string>())).is_absolute());

    Json httpPlanDocument{{"mcpServers", {{"web", {{"url", "https://example.com/mcp"},
        {"headers", {{"Authorization", "Bearer synthetic-secret"}}}}}}}};
    maya_agent_mcp_config::ImportPlan httpPlan;
    assert(maya_agent_mcp_config::ParseImportManifest(httpPlanDocument, httpPlan, &failure));
    assert(httpPlan.servers.size() == 1 && httpPlan.servers[0].value("transport", std::string()) == "streamable-http" &&
           httpPlan.servers[0]["enabled"] == false && httpPlan.servers.dump().find("synthetic-secret") == std::string::npos &&
           httpPlan.secrets.size() == 1);

    WSACleanup();
    std::cout << "Native MCP fixtures passed: stdio and Streamable HTTP (modern/legacy), SSE, header mirroring, cancellation, and safe import.\n";
    return 0;
}
