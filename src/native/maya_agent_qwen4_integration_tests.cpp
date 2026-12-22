#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <bcrypt.h>
#include "maya_agent.h"
#include "agent_workspace.h"
#include "chat_tools.h"
#include "maya_agent_desktop.h"
#include "maya_agent_local.h"
#include "maya_agent_outlook.h"
#include <filesystem>
#include <fstream>
#include <iostream>

namespace {
namespace fs = std::filesystem;

void Require(bool ok, const char *message) {
    if (!ok) throw std::runtime_error(message);
}

struct Handle {
    HANDLE value = nullptr;
    explicit Handle(HANDLE h = nullptr) : value(h) {}
    ~Handle() { if (value && value != INVALID_HANDLE_VALUE) CloseHandle(value); }
    Handle(const Handle &) = delete;
    Handle &operator=(const Handle &) = delete;
    void close() { if (value && value != INVALID_HANDLE_VALUE) CloseHandle(value); value = nullptr; }
};

unsigned short FreeLoopbackPort() {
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

bool OwnsListener(DWORD pid, unsigned short port) {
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

// The job contains only processes created by this test. Never attach to the live Maya process.
struct Server {
    Handle job{CreateJobObjectW(nullptr, nullptr)}, process, input;
    DWORD pid = 0;
    Server(const fs::path &root, const fs::path &output, unsigned short port, const std::wstring &key) {
        Require(job.value != nullptr, "Cannot create test job.");
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
        limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE | JOB_OBJECT_LIMIT_JOB_MEMORY;
        limits.JobMemoryLimit = 12ull * 1024 * 1024 * 1024;
        Require(SetInformationJobObject(job.value, JobObjectExtendedLimitInformation, &limits, sizeof(limits)),
                "Cannot limit test job memory.");
        SECURITY_ATTRIBUTES inherit{sizeof(inherit), nullptr, TRUE};
        Handle log(CreateFileW((output / L"server.log").c_str(), GENERIC_WRITE, FILE_SHARE_READ, &inherit,
                               CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr));
        Require(log.value != INVALID_HANDLE_VALUE, "Cannot create test log.");
        HANDLE readPipe = nullptr, writePipe = nullptr;
        Require(CreatePipe(&readPipe, &writePipe, &inherit, 0), "Cannot create test input pipe.");
        Handle read(readPipe); input.value = writePipe;
        Require(SetHandleInformation(input.value, HANDLE_FLAG_INHERIT, 0), "Cannot protect test input pipe.");
        wchar_t windows[MAX_PATH]{};
        Require(GetWindowsDirectoryW(windows, MAX_PATH) != 0, "Cannot locate Windows.");
        const auto system = fs::path(windows) / L"System32";
        std::vector<std::wstring> entries{
            L"MAYA_TEST_KEY=" + key, L"MAYA_UPDATE_CHECK=0", L"MAYA_SAVINGS_PATH=off", L"MAYA_Q4_SLOT_KEEP=0",
            L"PATH=" + system.wstring() + L";" + windows, L"TEMP=" + output.wstring(), L"TMP=" + output.wstring(),
            L"SystemRoot=" + std::wstring(windows), L"PYTHONDONTWRITEBYTECODE=1"};
        std::sort(entries.begin(), entries.end(), [](const auto &a, const auto &b) { return _wcsicmp(a.c_str(), b.c_str()) < 0; });
        std::vector<wchar_t> env;
        for (const auto &e : entries) { env.insert(env.end(), e.begin(), e.end()); env.push_back(0); }
        env.push_back(0);
        const auto exe = root / L"runtime" / L"Python311" / L"python.exe";
        const auto script = root / L"WinManager" / L"src" / L"native" / L"maya_qwen4_test_server.py";
        std::wstring command = L"\"" + exe.wstring() + L"\" -B \"" + script.wstring() + L"\" \"" + root.wstring() +
            L"\" \"" + output.wstring() + L"\" " + std::to_wstring(port);
        STARTUPINFOW startup{}; startup.cb = sizeof(startup); startup.dwFlags = STARTF_USESTDHANDLES;
        startup.hStdInput = read.value; startup.hStdOutput = log.value; startup.hStdError = log.value;
        PROCESS_INFORMATION pi{};
        Require(CreateProcessW(exe.c_str(), command.data(), nullptr, nullptr, TRUE,
            CREATE_NO_WINDOW | CREATE_UNICODE_ENVIRONMENT | CREATE_SUSPENDED | BELOW_NORMAL_PRIORITY_CLASS,
            env.data(), output.c_str(), &startup, &pi) != FALSE, "Cannot launch isolated Maya fixture.");
        process.value = pi.hProcess; pid = pi.dwProcessId;
        Handle thread(pi.hThread);
        if (!AssignProcessToJobObject(job.value, process.value)) {
            TerminateProcess(process.value, 1); WaitForSingleObject(process.value, 3000);
            throw std::runtime_error("Cannot contain isolated Maya fixture.");
        }
        Require(ResumeThread(thread.value) != static_cast<DWORD>(-1), "Cannot resume isolated Maya fixture.");
    }
    ~Server() {
        input.close();  // ask only our fixture to shut down normally
        if (process.value) WaitForSingleObject(process.value, 10000);
        job.close();  // bounds the lifetime of our process tree even on a timeout
        if (process.value) WaitForSingleObject(process.value, 5000);
    }
};
}

int wmain(int argc, wchar_t **argv) {
    WSADATA data{};
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) return 1;
    int result = 1;
    try {
        Require(argc == 3 || (argc == 4 && std::wstring(argv[3]) == L"--audit"),
                "Pass Maya root, a new output directory, and optionally --audit.");
        const fs::path root = fs::absolute(argv[1]), output = fs::absolute(argv[2]);
        const auto workspace = output / L"workspace";
        Require(fs::create_directory(workspace), "Test workspace must be new.");
        std::ofstream note(workspace / L"note.txt", std::ios::binary);
        note << "MAYA_QWEN4_FIXTURE_73\n"; note.close();
        BYTE random[32]{};
        Require(BCryptGenRandom(nullptr, random, sizeof(random), BCRYPT_USE_SYSTEM_PREFERRED_RNG) >= 0,
                "Cannot create an ephemeral test key.");
        constexpr wchar_t hex[] = L"0123456789abcdef";
        std::wstring key;
        for (BYTE b : random) { key += hex[b >> 4]; key += hex[b & 15]; }
        const auto port = FreeLoopbackPort();
        Server server(root, output, port, key);
        Configuration config(port, L"qwen4-local-test");
        config.apiKey = key; config.resumable = false;
        MayaHttp http(config);
        bool ready = false;
        const auto deadline = GetTickCount64() + 180000;
        while (GetTickCount64() < deadline) {
            Require(WaitForSingleObject(server.process.value, 0) == WAIT_TIMEOUT, "Fixture exited. See server.log and engine.log.");
            if (OwnsListener(server.pid, port)) {
                try { ready = http.Get(L"/v1/models", 1000).contains("data"); } catch (const std::exception &) {}
                if (ready) break;
            }
            Sleep(250);
        }
        Require(ready, "Isolated Qwen4 fixture did not become ready.");
        std::cout << "READY isolated Qwen4 fixture" << std::endl;
        maya_agent_catalog::Registry catalog;
        if (argc == 4) {
            for (const auto &schema : maya_agent_local::ToolSchemas())
                Require(catalog.AddOpenAi(schema, maya_agent_catalog::Kind::local), "Cannot register local tool.");
            for (const auto &schema : maya_agent_desktop::ToolSchemas())
                Require(catalog.AddOpenAi(schema, maya_agent_catalog::Kind::desktop), "Cannot register desktop tool.");
            for (const auto &schema : maya_agent_workspace::ToolSchemas())
                Require(catalog.AddOpenAi(schema, maya_agent_catalog::Kind::workspace), "Cannot register workspace tool.");
            for (const auto &schema : maya_agent_outlook::ToolSchemas())
                Require(catalog.AddOpenAi(schema, maya_agent_catalog::Kind::outlook), "Cannot register Outlook tool.");
            for (const auto &schema : MayaAgentWebToolSchemas())
                Require(catalog.AddOpenAi(schema, maya_agent_catalog::Kind::web), "Cannot register web tool.");
            Json body{{"model", "qwen4-local-test"}, {"stream", true}, {"temperature", 0}, {"max_tokens", 768},
                {"reasoning_effort", "none"}, {"messages", Json::array({Json{{"role", "user"}, {"content",
                    "check your tools and see whaht else do you need to work efiecently"}}})}};
            Require(MayaAgentPromptAsksToolCapability(MayaAgentLastUserPrompt(body["messages"])), "Audit was not recognized.");
            MayaAgentAppendSystemPolicy(body["messages"]);
            MayaAgentAppendCapabilityAuditPolicy(body["messages"], catalog, "Selected workspace is empty.", Json::object());
            std::atomic<HINTERNET> active{nullptr};
            std::string answer, finish;
            http.Stream(body, active, [&](const Json &frame) {
                const auto delta = ParseNativeChatStreamDelta(frame);
                Require(delta.toolCalls.empty(), "Capability audit unexpectedly called a tool.");
                answer += delta.content;
                if (frame.contains("choices") && frame["choices"].is_array() && !frame["choices"].empty()) {
                    const auto &choice = frame["choices"][0];
                    if (choice.contains("finish_reason") && choice["finish_reason"].is_string())
                        finish = choice["finish_reason"].get<std::string>();
                }
            });
            std::ofstream response(output / L"audit-answer.txt", std::ios::binary);
            response << answer; response.close();
            Require(finish == "stop", "Capability audit did not finish naturally.");
            auto lower = answer;
            std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
            Require(lower.find("memory") != std::string::npos || lower.find("preferences") != std::string::npos,
                    "Audit omitted persistent preferences.");
            Require(lower.find("workspace") != std::string::npos || lower.find("folder") != std::string::npos,
                    "Audit omitted the selected workspace.");
            Require(lower.find("outlook") != std::string::npos || lower.find("email") != std::string::npos ||
                    lower.find("mail") != std::string::npos, "Audit omitted the mail setup requirement.");
            Require(lower.find("screenshot") != std::string::npos || lower.find("screen") != std::string::npos,
                    "Audit omitted desktop capture.");
            std::cout << "PASS real Qwen4 capability audit response" << std::endl;
            result = 0;
        } else {
        for (const auto &schema : maya_agent_workspace::ToolSchemas())
            if (schema.at("function").at("name") == "workspace_read")
                Require(catalog.AddOpenAi(schema, maya_agent_catalog::Kind::workspace), "Cannot register test tool.");
        Json body{{"model", "qwen4-local-test"}, {"stream", true}, {"temperature", 0}, {"max_tokens", 128},
            {"reasoning_effort", "none"}, {"messages", Json::array({Json{{"role", "user"}, {"content",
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
        http.Stream(body, active, [&](const Json &frame) {
            const auto delta = ParseNativeChatStreamDelta(frame);
            answer += delta.content; thoughts += delta.reasoning;
            for (const auto &call : delta.toolCalls) Require(calls.Add(call), "Invalid streamed tool delta.");
        });
        Require(calls.Valid(catalog.Names()) && calls.StartsWith(required) && calls.Size() == 1,
                "Qwen4 did not return the required tool call.");
        const auto call = calls.Calls().begin()->second;
        const auto args = Json::parse(call.arguments);
        Require(maya_agent_workspace::ToolArgumentsValid(call.name, args), "Model tool arguments were rejected.");
        const auto outputText = maya_agent_workspace::ExecuteTool(call.name, args, workspace.string());
        Require(outputText.find("MAYA_QWEN4_FIXTURE_73") != std::string::npos, "Workspace read returned no fixture code.");
        std::cout << "PASS Qwen4 streamed tool call and workspace read" << std::endl;
        const Json records = Json::array({Json{{"id", call.id}, {"name", call.name}, {"arguments", args},
            {"round", 0}, {"at", answer.size()}, {"rat", thoughts.size()}, {"state", "completed"}, {"result", outputText}}});
        for (auto &message : AssistantApiMessages(answer, records, false, false, thoughts, false))
            body["messages"].push_back(std::move(message));
        MayaAgentReleaseForcedToolChoice(body);
        MayaAgentAppendBuiltInToolCompletedPolicy(body["messages"], call.name);
        answer.clear();
        http.Stream(body, active, [&](const Json &frame) { answer += ParseNativeChatStreamDelta(frame).content; });
        Require(answer.find("MAYA_QWEN4_FIXTURE_73") != std::string::npos, "Qwen4 failed to use the tool result.");
        std::cout << "PASS real Qwen4-35B CPU streamed tool result synthesis" << std::endl;
        result = 0;
        }
    } catch (const std::exception &e) { std::cerr << "FAIL " << e.what() << '\n'; }
    WSACleanup();
    return result;
}
