#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <bcrypt.h>
#include "maya_agent.h"
#include "agent_workspace.h"
#include "chat_tools.h"
#include <filesystem>
#include <fstream>
#include <iostream>

namespace {
namespace fs = std::filesystem;

void Require(bool ok, const char *message)
{
    if (!ok) throw std::runtime_error(message);
}

struct Handle {
    HANDLE value = nullptr;
    explicit Handle(HANDLE h = nullptr) : value(h) {}
    ~Handle() { if (value && value != INVALID_HANDLE_VALUE) CloseHandle(value); }
    Handle(const Handle &) = delete;
    Handle &operator=(const Handle &) = delete;
};

unsigned short FreeLoopbackPort()
{
    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    Require(s != INVALID_SOCKET, "Cannot create test socket.");
    sockaddr_in a{}; a.sin_family = AF_INET; a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    int size = sizeof(a);
    bool ok = bind(s, reinterpret_cast<sockaddr *>(&a), sizeof(a)) == 0 &&
              getsockname(s, reinterpret_cast<sockaddr *>(&a), &size) == 0;
    closesocket(s);
    Require(ok, "Cannot allocate a loopback port.");
    return ntohs(a.sin_port);
}

bool OwnsListener(DWORD pid, unsigned short port)
{
    ULONG size = 0;
    GetExtendedTcpTable(nullptr, &size, FALSE, AF_INET, TCP_TABLE_OWNER_PID_LISTENER, 0);
    std::vector<BYTE> bytes(size);
    if (!size || GetExtendedTcpTable(bytes.data(), &size, FALSE, AF_INET, TCP_TABLE_OWNER_PID_LISTENER, 0) != NO_ERROR)
        return false;
    const auto table = reinterpret_cast<const MIB_TCPTABLE_OWNER_PID *>(bytes.data());
    for (DWORD i = 0; i < table->dwNumEntries; ++i) {
        const auto &r = table->table[i];
        if (r.dwOwningPid == pid && ntohs(static_cast<u_short>(r.dwLocalPort)) == port &&
            r.dwLocalAddr == htonl(INADDR_LOOPBACK)) return true;
    }
    return false;
}

// The job contains only the server created by this test, including its children.
struct Server {
    Handle job{CreateJobObjectW(nullptr, nullptr)};
    Handle process;
    DWORD pid = 0;
    explicit Server(const fs::path &runtime, const fs::path &output, unsigned short port,
                    const std::wstring &key)
    {
        Require(job.value != nullptr, "Cannot create test job.");
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
        limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        Require(SetInformationJobObject(job.value, JobObjectExtendedLimitInformation, &limits, sizeof(limits)),
                "Cannot contain test server.");
        SECURITY_ATTRIBUTES inherit{sizeof(inherit), nullptr, TRUE};
        Handle log(CreateFileW((output / L"server.log").c_str(), GENERIC_WRITE, FILE_SHARE_READ, &inherit,
                               CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr));
        Handle input(CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &inherit,
                                 OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr));
        Require(log.value != INVALID_HANDLE_VALUE && input.value != INVALID_HANDLE_VALUE, "Cannot open test logs.");
        wchar_t windows[MAX_PATH]{};
        Require(GetWindowsDirectoryW(windows, MAX_PATH) != 0, "Cannot locate Windows.");
        const auto system = fs::path(windows) / L"System32";
        std::vector<std::wstring> entries{
            L"LLAMA_API_KEY=" + key, L"PATH=" + system.wstring() + L";" + windows,
            L"TEMP=" + output.wstring(), L"TMP=" + output.wstring(), L"SystemRoot=" + std::wstring(windows)};
        std::sort(entries.begin(), entries.end(), [](const auto &a, const auto &b) { return _wcsicmp(a.c_str(), b.c_str()) < 0; });
        std::vector<wchar_t> env;
        for (const auto &e : entries) { env.insert(env.end(), e.begin(), e.end()); env.push_back(0); }
        env.push_back(0);
        const auto exe = runtime / L"llama-server.exe";
        std::wstring command = L"\"" + exe.wstring() + L"\" --model \"" +
            (runtime / L"Qwen3-4B-Instruct-2507-Q4_K_M.gguf").wstring() +
            L"\" --host 127.0.0.1 --port " + std::to_wstring(port) +
            L" --ctx-size 4096 --n-gpu-layers 0 --threads 4 --parallel 1 --alias maya-companion --jinja --no-ui";
        STARTUPINFOW startup{}; startup.cb = sizeof(startup);
        startup.dwFlags = STARTF_USESTDHANDLES; startup.hStdInput = input.value;
        startup.hStdOutput = log.value; startup.hStdError = log.value;
        PROCESS_INFORMATION pi{};
        Require(CreateProcessW(exe.c_str(), command.data(), nullptr, nullptr, TRUE,
            CREATE_NO_WINDOW | CREATE_UNICODE_ENVIRONMENT | CREATE_SUSPENDED | BELOW_NORMAL_PRIORITY_CLASS,
            env.data(), runtime.c_str(), &startup, &pi) != FALSE, "Cannot launch verified test server.");
        process.value = pi.hProcess; pid = pi.dwProcessId;
        Handle thread(pi.hThread);
        if (!AssignProcessToJobObject(job.value, process.value)) {
            TerminateProcess(process.value, 1); WaitForSingleObject(process.value, 3000);
            throw std::runtime_error("Cannot assign the test server to its job.");
        }
        Require(ResumeThread(thread.value) != static_cast<DWORD>(-1), "Cannot resume the test server.");
    }
    ~Server() {
        if (job.value) { CloseHandle(job.value); job.value = nullptr; }
        if (process.value) WaitForSingleObject(process.value, 5000);
    }
};
}

int wmain(int argc, wchar_t **argv)
{
    WSADATA data{};
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) return 1;
    int result = 1;
    try {
        Require(argc == 3, "Pass verified runtime and new output directory.");
        const fs::path runtime = fs::absolute(argv[1]), output = fs::absolute(argv[2]);
        const auto workspace = output / L"workspace";
        Require(fs::create_directory(workspace), "Test workspace must be new.");
        std::ofstream note(workspace / L"note.txt", std::ios::binary);
        note << "MAYA_LIVE_FIXTURE_42\n"; note.close();
        BYTE random[32]{};
        Require(BCryptGenRandom(nullptr, random, sizeof(random), BCRYPT_USE_SYSTEM_PREFERRED_RNG) >= 0,
                "Cannot create an ephemeral test key.");
        constexpr wchar_t hex[] = L"0123456789abcdef";
        std::wstring key;
        for (BYTE b : random) { key += hex[b >> 4]; key += hex[b & 15]; }
        const auto port = FreeLoopbackPort();
        Server server(runtime, output, port, key);
        Configuration config(port, L"maya-companion");
        config.apiKey = key; config.resumable = false;
        MayaHttp http(config);
        bool ready = false;
        const auto deadline = GetTickCount64() + 120000;
        while (GetTickCount64() < deadline) {
            Require(WaitForSingleObject(server.process.value, 0) == WAIT_TIMEOUT, "Test server exited. See server.log.");
            if (OwnsListener(server.pid, port)) {
                try {
                    auto models = http.Get(L"/v1/models", 1000);
                    ready = models.is_object() && models.contains("data") && models["data"].is_array();
                } catch (const std::exception &) {}
                if (ready) break;
            }
            Sleep(250);
        }
        Require(ready, "Test server did not become ready.");
        maya_agent_catalog::Registry catalog;
        for (const auto &schema : maya_agent_workspace::ToolSchemas())
            if (schema.at("function").at("name") == "workspace_read")
                Require(catalog.AddOpenAi(schema, maya_agent_catalog::Kind::workspace), "Cannot register test tool.");
        Json body{{"model", "maya-companion"}, {"stream", true}, {"temperature", 0}, {"max_tokens", 160},
            {"messages", Json::array({Json{{"role", "user"}, {"content",
                "Read the file note.txt in this workspace using workspace_read. Then reply with its code only."}}})}};
        const auto required = MayaAgentRequiredToolForPrompt(catalog, body["messages"], catalog.Names());
        Require(required == "workspace_read", "The prompt did not select workspace_read.");
        body["tools"] = catalog.ApiSchemas();
        MayaAgentAppendSystemPolicy(body["messages"]);
        MayaAgentAppendToolUsagePolicy(body["messages"], body["tools"]);
        MayaAgentSetRequiredToolChoice(body, required);
        std::atomic<HINTERNET> active{nullptr};
        MayaAgentToolCallAccumulator calls;
        std::string answer, thoughts;
        const auto consume = [&](const Json &frame) {
            const auto delta = ParseNativeChatStreamDelta(frame);
            answer += delta.content; thoughts += delta.reasoning;
            for (const auto &call : delta.toolCalls) Require(calls.Add(call), "Invalid streamed tool delta.");
        };
        http.Stream(body, active, consume);
        Require(calls.Valid(catalog.Names()) && calls.StartsWith(required) && calls.Size() == 1,
                "The real model did not return the required tool call.");
        const auto call = calls.Calls().begin()->second;
        const auto args = Json::parse(call.arguments);
        Require(maya_agent_workspace::ToolArgumentsValid(call.name, args), "Model tool arguments were rejected.");
        const auto outputText = maya_agent_workspace::ExecuteTool(call.name, args, workspace.string());
        Require(outputText.find("MAYA_LIVE_FIXTURE_42") != std::string::npos, "Workspace read returned no fixture code.");
        const Json records = Json::array({Json{{"id", call.id}, {"name", call.name}, {"arguments", args},
            {"round", 0}, {"at", answer.size()}, {"rat", thoughts.size()}, {"state", "completed"}, {"result", outputText}}});
        for (auto &message : AssistantApiMessages(answer, records, false, false, thoughts, false))
            body["messages"].push_back(std::move(message));
        MayaAgentReleaseForcedToolChoice(body);
        MayaAgentAppendBuiltInToolCompletedPolicy(body["messages"], call.name);
        answer.clear(); thoughts.clear();
        http.Stream(body, active, [&](const Json &frame) { answer += ParseNativeChatStreamDelta(frame).content; });
        Require(answer.find("MAYA_LIVE_FIXTURE_42") != std::string::npos, "Model failed to use the tool result.");
        std::cout << "PASS real Qwen3-4B CPU streamed tool call, workspace read and result synthesis\n";
        result = 0;
    } catch (const std::exception &e) {
        std::cerr << "FAIL " << e.what() << '\n';
    }
    WSACleanup();
    return result;
}
