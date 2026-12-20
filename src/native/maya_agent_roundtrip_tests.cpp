#include <winsock2.h>
#include <ws2tcpip.h>
#include "maya_agent.h"
#include "agent_workspace.h"
#include "chat_tools.h"
#include <atomic>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <thread>
#include <vector>

namespace
{
namespace fs = std::filesystem;

void Require(bool condition, const char *message)
{
    if (!condition) throw std::runtime_error(message);
}

struct Socket
{
    SOCKET value = INVALID_SOCKET;
    ~Socket() { if (value != INVALID_SOCKET) closesocket(value); }
    Socket() = default;
    explicit Socket(SOCKET socket) : value(socket) {}
    Socket(const Socket &) = delete;
    Socket &operator=(const Socket &) = delete;
};

std::string ReadBody(SOCKET socket)
{
    const DWORD timeout = 10000;
    setsockopt(socket, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char *>(&timeout), sizeof(timeout));
    std::string request;
    char buffer[2048];
    std::size_t end = std::string::npos;
    while ((end = request.find("\r\n\r\n")) == std::string::npos)
    {
        const int count = recv(socket, buffer, sizeof(buffer), 0);
        Require(count > 0 && request.size() < 65536, "Incomplete HTTP headers.");
        request.append(buffer, count);
    }
    Require(request.rfind("POST /v1/chat/completions ", 0) == 0, "Unexpected HTTP path.");
    std::istringstream headers(request.substr(0, end));
    std::string line;
    std::size_t length = 0;
    while (std::getline(headers, line))
        if (line.rfind("Content-Length:", 0) == 0) length = std::stoul(line.substr(15));
    Require(length > 0 && length < 1024 * 1024, "Invalid request length.");
    while (request.size() < end + 4 + length)
    {
        const int count = recv(socket, buffer, sizeof(buffer), 0);
        Require(count > 0, "Incomplete HTTP body.");
        request.append(buffer, count);
    }
    return request.substr(end + 4, length);
}

std::string Event(const Json &delta)
{
    return "data: " + Json{{"choices", Json::array({Json{{"delta", delta}}})}}.dump() + "\n\n";
}

void Reply(SOCKET socket, const std::string &body)
{
    const auto response = "HTTP/1.1 200 OK\r\nContent-Type: text/event-stream\r\nContent-Length: " +
        std::to_string(body.size()) + "\r\nConnection: close\r\n\r\n" + body;
    std::size_t offset = 0;
    while (offset < response.size())
    {
        const int count = send(socket, response.data() + offset, static_cast<int>(response.size() - offset), 0);
        Require(count > 0, "Cannot send fixture response.");
        offset += static_cast<std::size_t>(count);
    }
}

class FixtureServer
{
public:
    FixtureServer()
    {
        listener.value = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        Require(listener.value != INVALID_SOCKET, "Cannot create fixture socket.");
        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        Require(bind(listener.value, reinterpret_cast<sockaddr *>(&address), sizeof(address)) == 0 &&
                listen(listener.value, 2) == 0, "Cannot bind the loopback fixture.");
        int size = sizeof(address);
        Require(getsockname(listener.value, reinterpret_cast<sockaddr *>(&address), &size) == 0,
                "Cannot read fixture port.");
        port = ntohs(address.sin_port);
        worker = std::thread([this] {
            try
            {
                for (int round = 0; round < 2; ++round)
                {
                    fd_set ready;
                    FD_ZERO(&ready);
                    FD_SET(listener.value, &ready);
                    timeval timeout{10, 0};
                    Require(select(0, &ready, nullptr, nullptr, &timeout) > 0, "Fixture accept timed out.");
                    Socket client(accept(listener.value, nullptr, nullptr));
                    Require(client.value != INVALID_SOCKET, "Fixture accept failed.");
                    requests.push_back(Json::parse(ReadBody(client.value)));
                    if (round == 0)
                    {
                        const Json first{{"index", 0}, {"id", "call-read"}, {"type", "function"},
                            {"function", {{"name", "workspace_"}, {"arguments", "{\"path\":\""}}}};
                        const Json second{{"index", 0}, {"function", {{"name", "read"}, {"arguments", "src/note.txt\"}"}}}};
                        Reply(client.value, Event(Json{{"reasoning_content", "Read the file."}}) +
                            Event(Json{{"tool_calls", Json::array({first})}}) +
                            Event(Json{{"tool_calls", Json::array({second})}}) + "data: [DONE]\n\n");
                    }
                    else Reply(client.value, Event(Json{{"content", "The note says "}}) +
                        Event(Json{{"content", "round-trip verified."}}) + "data: [DONE]\n\n");
                }
            }
            catch (...) { error = std::current_exception(); }
        });
    }
    ~FixtureServer() { if (worker.joinable()) worker.join(); }
    void Finish()
    {
        if (worker.joinable()) worker.join();
        if (error) std::rethrow_exception(error);
    }
    unsigned short port{};
    std::vector<Json> requests;
private:
    Socket listener;
    std::thread worker;
    std::exception_ptr error;
};

void WriteNew(const fs::path &path, const std::string &content)
{
    Require(!fs::exists(path), "Fixture path already exists.");
    std::ofstream file(path, std::ios::binary);
    Require(static_cast<bool>(file << content), "Cannot write fixture file.");
}
}

int main(int argc, char **argv)
{
    WSADATA data{};
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) return 1;
    int status = 0;
    try
    {
        Require(argc == 2, "Pass a new fixture parent directory.");
        const fs::path root = fs::path(argv[1]) / "agent-roundtrip";
        Require(fs::create_directory(root), "Fixture directory must be new.");
        fs::create_directory(root / "src");
        WriteNew(root / "src" / "note.txt", "round-trip verified.\n");
        FixtureServer server;
        WriteNew(root / "maya-fixture.json", Json{{"host", "127.0.0.1"}, {"port", server.port},
            {"model_name", "fixture"}}.dump());
        MayaHttp http(Configuration(root, L"maya-fixture.json", false));
        maya_agent_catalog::Registry catalog;
        for (const auto &schema : maya_agent_workspace::ToolSchemas())
            Require(catalog.AddOpenAi(schema, maya_agent_catalog::Kind::workspace), "Cannot register workspace tool.");
        Json body{{"model", "fixture"}, {"stream", true}, {"messages", Json::array({
            Json{{"role", "user"}, {"content", "Read the file src/note.txt in this workspace."}}})}};
        const auto required = MayaAgentRequiredToolForPrompt(catalog, body["messages"], catalog.Names());
        Require(required == "workspace_read", "The prompt did not select the expected tool.");
        const auto visible = MayaAgentInitialToolNames(catalog, required);
        body["tools"] = MayaAgentFilterToolSchemas(catalog.ApiSchemas(), visible);
        MayaAgentAppendSystemPolicy(body["messages"]);
        MayaAgentAppendToolUsagePolicy(body["messages"], body["tools"]);
        MayaAgentSetRequiredToolChoice(body, required);
        std::atomic<HINTERNET> active{nullptr};
        MayaAgentToolCallAccumulator calls;
        std::string answer, thoughts;
        const auto consume = [&](const Json &frame) {
            const auto delta = ParseNativeChatStreamDelta(frame);
            answer += delta.content;
            thoughts += delta.reasoning;
            for (const auto &call : delta.toolCalls) Require(calls.Add(call), "Invalid streamed tool delta.");
        };
        http.Stream(body, active, consume);
        Require(calls.Valid(visible) && calls.StartsWith(required) && calls.Size() == 1, "Invalid tool call.");
        const auto &call = calls.Calls().begin()->second;
        const auto arguments = Json::parse(call.arguments);
        Require(maya_agent_workspace::ToolArgumentsValid(call.name, arguments), "Tool arguments rejected.");
        const auto result = maya_agent_workspace::ExecuteTool(call.name, arguments, root.string());
        Require(result.find("round-trip verified.") != std::string::npos, "Workspace tool did not read the file.");
        const Json records = Json::array({Json{{"id", call.id}, {"name", call.name}, {"arguments", arguments},
            {"round", 0}, {"at", answer.size()}, {"rat", thoughts.size()}, {"state", "completed"}, {"result", result}}});
        for (auto &message : AssistantApiMessages(answer, records, false, false, thoughts, false))
            body["messages"].push_back(std::move(message));
        MayaAgentReleaseForcedToolChoice(body);
        MayaAgentAppendBuiltInToolCompletedPolicy(body["messages"], call.name);
        answer.clear();
        http.Stream(body, active, consume);
        server.Finish();
        Require(answer == "The note says round-trip verified.", "Final streamed answer was not reconstructed.");
        Require(server.requests.size() == 2, "Expected two model requests.");
        Require(server.requests[0]["tool_choice"]["function"]["name"] == required &&
                server.requests[0]["tools"].is_array(), "First request omitted the selected tool.");
        const auto &messages = server.requests[1]["messages"];
        bool foundCall = false, foundResult = false;
        for (const auto &message : messages)
        {
            if (message.value("role", std::string()) == "assistant" && message.contains("tool_calls"))
                foundCall = message["tool_calls"][0]["id"] == call.id &&
                    message["tool_calls"][0]["function"]["name"] == call.name;
            if (message.value("role", std::string()) == "tool")
                foundResult = message["tool_call_id"] == call.id && message["content"] == result;
        }
        Require(foundCall && foundResult && server.requests[1]["tool_choice"] == "auto",
                "Follow-up omitted the matching tool call or result.");
        Require(!maya_agent_workspace::ToolArgumentsValid("workspace_read", Json{{"path", "../outside.txt"}}),
                "Workspace traversal was accepted.");
        std::cout << "PASS isolated streamed tool round trip, result handoff and traversal rejection\n";
    }
    catch (const std::exception &error) { std::cerr << error.what() << '\n'; status = 1; }
    WSACleanup();
    return status;
}
