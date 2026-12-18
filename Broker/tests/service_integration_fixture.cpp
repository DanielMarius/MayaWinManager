#include <winsock2.h>
#include "../src/broker_stop_policy.h"
#include "../src/broker_service.h"
#include "../../src/authenticode.h"
#include <filesystem>
#include <iostream>

namespace fs = std::filesystem;
using namespace maya_broker;

static HttpResponse Reply(const Json& value, USHORT status = 200) {
    HttpResponse response;
    response.status = status;
    response.body = value.dump();
    return response;
}

static std::wstring QuoteArgument(const std::wstring& value) {
    std::wstring result = L"\"";
    size_t slashes = 0;
    for (wchar_t c : value) {
        if (c == L'\\') { ++slashes; continue; }
        result.append(c == L'\"' ? slashes * 2 + 1 : slashes, L'\\');
        result.push_back(c);
        slashes = 0;
    }
    result.append(slashes * 2, L'\\');
    return result + L"\"";
}

// The Broker stops this wrapper. Its private job then stops only the CPU server.
static int ServeRealCpuMedia(const fs::path& run, int argc, wchar_t** argv) {
    const auto executable = run / L"real-media.exe";
    if (!fs::is_regular_file(executable) || !MayaAuthenticodeValid(executable)) return 2;
    HANDLE job = CreateJobObjectW(nullptr, nullptr);
    if (!job) return 2;
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
    limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if (!SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits, sizeof(limits)) ||
        !SetEnvironmentVariableW(L"CUDA_VISIBLE_DEVICES", L"-1")) { CloseHandle(job); return 2; }
    std::wstring command = QuoteArgument(executable.wstring());
    for (int i = 1; i < argc; ++i) command += L" " + QuoteArgument(argv[i]);
    command += L" --backend cpu --params-backend cpu --threads 4";
    SECURITY_ATTRIBUTES security{sizeof(security), nullptr, TRUE};
    const auto logPath = run / (L"real-media-" + std::to_wstring(GetCurrentProcessId()) + L".log");
    HANDLE log = CreateFileW(logPath.c_str(), GENERIC_WRITE, FILE_SHARE_READ,
                             &security, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (log == INVALID_HANDLE_VALUE) { CloseHandle(job); return 2; }
    STARTUPINFOW startup{}; startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdOutput = log; startup.hStdError = log;
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(executable.c_str(), command.data(), nullptr, nullptr, TRUE,
                        CREATE_SUSPENDED | CREATE_NO_WINDOW, nullptr, run.c_str(), &startup, &process)) {
        CloseHandle(log); CloseHandle(job); return 2;
    }
    CloseHandle(log);
    if (!AssignProcessToJobObject(job, process.hProcess)) {
        TerminateProcess(process.hProcess, 1); WaitForSingleObject(process.hProcess, INFINITE);
        CloseHandle(process.hThread); CloseHandle(process.hProcess); CloseHandle(job); return 2;
    }
    ResumeThread(process.hThread); CloseHandle(process.hThread);
    WaitForSingleObject(process.hProcess, INFINITE);
    DWORD code = 1; GetExitCodeProcess(process.hProcess, &code);
    CloseHandle(process.hProcess); CloseHandle(job);
    return static_cast<int>(code);
}

// CPU-only media protocol fixture. It never opens model files or a GPU.
static int ServeMedia(unsigned short port) {
    HttpServer server;
    server.Start(L"127.0.0.1", port, [](HttpRequest&& request) {
        const auto& path = request.path;
        if (path == L"/sdcpp/v1/capabilities")
            return Reply(Json{{"supported_modes", Json::array({"image"})}});
        if (path == L"/sdcpp/v1/recipes")
            return Reply(Json{{"recipes", Json::array({Json{{"id", "fixture"}, {"slots", Json::array({
                Json{{"id", "model"}, {"category", "checkpoints"}, {"required", true}}})}}})}});
        if (path == L"/sdcpp/v1/model-files")
            return Reply(Json{{"files", Json::array({Json{{"id", "fixture.safetensors"}, {"category", "checkpoints"}}})}});
        if (path == L"/sdcpp/v1/img_gen" && request.method == "POST") {
            const auto body = Json::parse(request.body.begin(), request.body.end());
            return Reply(Json{{"id", body.value("prompt", std::string()) == "fail-media" ? "failed" : "ok"}});
        }
        if (path == L"/sdcpp/v1/jobs/failed")
            return Reply(Json{{"status", "failed"}, {"error", Json{{"message", "fixture failure"}}}});
        if (path == L"/sdcpp/v1/jobs/ok")
            return Reply(Json{{"id", "ok"}, {"status", "completed"}, {"result", Json{
                {"output_format", "png"}, {"images", Json::array({Json{{"b64_json",
                "iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAIAAACQd1PeAAAADElEQVR4nGNg+M8AAAICAQB7CYF4AAAAAElFTkSuQmCC"}}})}}}});
        return Reply(Json{{"error", "Unexpected fixture request"}}, 404);
    });
    for (;;) Sleep(1000);
}

// Every test subprocess is born inside this job. Closing it can only stop
// descendants of this fixture, including on failure or timeout.
static int RunJob(const fs::path& script, const fs::path& run, const fs::path& maya,
                  const fs::path& executable, const fs::path& powershell) {
    const std::wstring jobName = L"Local\\MayaBrokerFixture-" + run.filename().wstring();
    const HANDLE job = CreateJobObjectW(nullptr, jobName.c_str());
    if (!job) throw std::runtime_error("Could not create the fixture job.");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        CloseHandle(job); throw std::runtime_error("The fixture job already exists.");
    }
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
    limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    wchar_t realMedia[2]{};
    if (GetEnvironmentVariableW(L"MAYA_FIXTURE_REAL_MEDIA", realMedia, 2) && realMedia[0] == L'1') {
        limits.BasicLimitInformation.LimitFlags |= JOB_OBJECT_LIMIT_JOB_MEMORY;
        limits.JobMemoryLimit = 10ULL * 1024 * 1024 * 1024;
        JOBOBJECT_CPU_RATE_CONTROL_INFORMATION cpu{};
        cpu.ControlFlags = JOB_OBJECT_CPU_RATE_CONTROL_ENABLE | JOB_OBJECT_CPU_RATE_CONTROL_HARD_CAP;
        cpu.CpuRate = 2000;
        if (!SetInformationJobObject(job, JobObjectCpuRateControlInformation, &cpu, sizeof(cpu))) {
            CloseHandle(job); throw std::runtime_error("Could not limit the fixture CPU rate.");
        }
    }
    if (!SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits, sizeof(limits))) {
        CloseHandle(job); throw std::runtime_error("Could not secure the fixture job.");
    }
    auto quote = [](const fs::path& path) { return L"\"" + path.wstring() + L"\""; };
    if (!fs::is_regular_file(powershell)) {
        CloseHandle(job); throw std::runtime_error("The fixture PowerShell 7 path was not supplied.");
    }
    std::wstring command = quote(powershell) + L" -NoProfile -NonInteractive -ExecutionPolicy Bypass -File " +
        quote(script) + L" -RunRoot " + quote(run) + L" -MayaRoot " + quote(maya) +
        L" -FixtureExecutable " + quote(executable);
    STARTUPINFOW startup{}; startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    if (!SetEnvironmentVariableW(L"MAYA_FIXTURE_JOB", jobName.c_str())) {
        CloseHandle(job); throw std::runtime_error("Could not identify the fixture job.");
    }
    if (!CreateProcessW(powershell.c_str(), command.data(), nullptr, nullptr, TRUE,
                        CREATE_SUSPENDED | CREATE_NO_WINDOW, nullptr, nullptr, &startup, &process)) {
        CloseHandle(job); throw std::runtime_error("Could not start the fixture driver.");
    }
    if (!AssignProcessToJobObject(job, process.hProcess)) {
        TerminateProcess(process.hProcess, 1); WaitForSingleObject(process.hProcess, INFINITE);
        CloseHandle(process.hThread); CloseHandle(process.hProcess); CloseHandle(job);
        throw std::runtime_error("Could not contain the fixture driver.");
    }
    ResumeThread(process.hThread);
    CloseHandle(process.hThread);
    DWORD code = 1;
    if (WaitForSingleObject(process.hProcess, 600000) == WAIT_OBJECT_0)
        GetExitCodeProcess(process.hProcess, &code);
    CloseHandle(job);
    CloseHandle(process.hProcess);
    return static_cast<int>(code);
}

static bool InFixtureJob() {
    wchar_t jobName[32768]{};
    const DWORD length = GetEnvironmentVariableW(L"MAYA_FIXTURE_JOB", jobName, 32768);
    if (!length || length >= 32768) return false;
    const HANDLE job = OpenJobObjectW(JOB_OBJECT_QUERY, FALSE, jobName);
    BOOL contained = FALSE;
    const bool verified = job && IsProcessInJob(GetCurrentProcess(), job, &contained) && contained;
    if (job) CloseHandle(job);
    return verified;
}

int wmain(int argc, wchar_t** argv) {
    try {
        wchar_t module[32768]{};
        const DWORD length = GetModuleFileNameW(nullptr, module, 32768);
        if (!length || length >= 32768 || !MayaAuthenticodeValid(fs::path(module))) return 2;
        if (argc == 7 && std::wstring_view(argv[1]) == L"--job")
            return RunJob(argv[2], argv[3], argv[4], argv[5], argv[6]);
        if (!InFixtureJob()) return 2;
        if (argc == 2 && std::wstring_view(argv[1]) == L"--credential-check") {
            PCREDENTIALW credential = nullptr;
            if (CredReadW(MayaApiKeyCredentialName(), CRED_TYPE_GENERIC, 0, &credential)) {
                if (credential->CredentialBlob) SecureZeroMemory(credential->CredentialBlob, credential->CredentialBlobSize);
                CredFree(credential);
                return 2;  // A production API override must never be used by the fixture.
            }
            if (GetLastError() != ERROR_NOT_FOUND) return 2;
            if (!CredReadW(BrokerAccessCredential, CRED_TYPE_GENERIC, 0, &credential)) return 3;
            if (credential->CredentialBlob) SecureZeroMemory(credential->CredentialBlob, credential->CredentialBlobSize);
            CredFree(credential);
            return 0;  // The Broker key already exists, so Ensure() need not create one.
        }
        if (argc > 1 && std::wstring_view(argv[1]) == L"--listen-ip") {
            wchar_t realMedia[2]{};
            if (GetEnvironmentVariableW(L"MAYA_FIXTURE_REAL_MEDIA", realMedia, 2) && realMedia[0] == L'1') {
                auto run = fs::path(module);
                for (int i = 0; i < 5; ++i) run = run.parent_path();
                if (!fs::is_regular_file(run / L"manager" / L"fixture.marker")) return 2;
                return ServeRealCpuMedia(run, argc, argv);
            }
            for (int i = 2; i + 1 < argc; ++i) if (std::wstring_view(argv[i]) == L"--listen-port") {
                const auto port = std::stoul(argv[i + 1]);
                return port && port <= 65535 ? ServeMedia(static_cast<unsigned short>(port)) : 2;
            }
            return 2;
        }
        if (argc != 5 || std::wstring_view(argv[1]) != L"--service") return 2;
        const fs::path maya = fs::absolute(argv[2]), manager = fs::absolute(argv[3]), profile = fs::absolute(argv[4]);
        if (!fs::is_regular_file(manager / L"fixture.marker") || !fs::is_regular_file(maya / L"fixture.marker") ||
            profile.parent_path() != maya || maya.parent_path() != manager.parent_path() ||
            !fs::equivalent(maya.parent_path(), fs::path(module).parent_path()) ||
            maya.filename() != L"maya" || manager.filename() != L"manager") return 2;
        if (BrokerSettingsStore().ModelRoots(manager).size() != 1)
            throw std::runtime_error("Fixture requires the default isolated media folder.");
        // The driver assigns this process to its private job before opening the gate.
        const auto gate = manager / L"service.gate";
        const auto deadline = GetTickCount64() + 15000;
        while (!fs::exists(gate) && GetTickCount64() < deadline) Sleep(50);
        if (!fs::exists(gate)) return 2;
        MayaBrokerService service(maya, manager, profile);
        service.Run();
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
