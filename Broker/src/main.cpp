#include <winsock2.h>
#include "broker_policy.h"
#include "broker_stop_policy.h"
#include "hf_accounts.h"
#include "hf_catalog.h"
#include "hf_download.h"
#include "http_server.h"
#include "media_artifacts.h"
#include "media_tool.h"
#include "maya_control.h"
#include "broker_service.h"
#include "mcp_stdio.h"
#include "../../src/native/broker_process.h"
#include "../../src/authenticode.h"
#include <fstream>
#include <iostream>
#include <cwchar>

namespace fs = std::filesystem;

namespace {
constexpr const char* BrokerVersion = "0.0.1";

int WriteResult(const Json& value, int exitCode) {
    std::cout << value.dump() << '\n';
    return exitCode;
}

int Preflight(const fs::path& mayaRoot, const fs::path& selectedProfile) {
    Json result{{"broker_version", BrokerVersion}, {"broker_enabled_by_default", false},
                {"maya_root", Utf8(mayaRoot.wstring())}};
    try {
        if (!fs::exists(mayaRoot / L"maya.py") || !fs::exists(mayaRoot / L"serve" / L"web"))
            throw std::runtime_error("The selected folder is not a complete Maya-XS installation.");

        const fs::path profile = ResolveMayaProfilePath(mayaRoot, selectedProfile);

        Configuration config(mayaRoot, profile);
        std::ifstream file(profile);
        if (!file) throw std::runtime_error("The selected Maya profile could not be read.");
        Json profileData;
        file >> profileData;
        if (profileData.contains("model_management") &&
            (!profileData["model_management"].is_boolean() || !profileData["model_management"].get<bool>()))
            throw std::runtime_error("Maya model management is disabled in this profile; Broker requires its unload/load API.");
        if (!fs::exists(mayaRoot / L".venv" / L"Scripts" / L"python.exe"))
            throw std::runtime_error("Maya's existing private runtime is missing; Broker will not install or alter it.");

        InitializeCOM();
        MayaRuntime runtime(mayaRoot, 65535, profile);
        const auto owned = runtime.Owned();
        result["maya_running"] = !owned.empty();
        if (!owned.empty()) {
            if (!runtime.Ready())
                throw std::runtime_error("Maya is still starting or not healthy; Broker will not change it.");
            runtime.CheckStopAccess();
            result["can_stop_current_maya"] = true;
            maya_broker::MayaControl maya(mayaRoot, profile);
            const auto status = maya.Status();
            if (!status.contains("busy") || !status["busy"].is_boolean() ||
                !status.contains("queued") || !status["queued"].is_number_integer())
                throw std::runtime_error("Maya did not provide a verifiable request queue status; Broker will not change it.");
            result["maya_busy"] = status["busy"];
            result["maya_queued"] = status["queued"];
            if (status["busy"].get<bool>() || status["queued"].get<int64_t>() != 0)
                throw std::runtime_error("Maya has active or queued requests; wait for it to become idle before enabling Broker.");
            const auto health = maya.Health();
            if (!health.contains("unloaded") || !health["unloaded"].is_boolean())
                throw std::runtime_error("Maya did not confirm its current model state; Broker will not change it.");
            if (!maya_broker::BrokerHealthMatchesProfile(health, Utf8(config.model)))
                throw std::runtime_error("Maya's running model does not match the selected profile; Broker will not unload or stop it.");
            result["maya_model_loaded"] = !health["unloaded"].get<bool>();
            result["maya_active_model"] = health["model"];
        } else if (runtime.Ready()) {
            result["maya_running"] = true;
            result["maya_api_responding"] = true;
            result["maya_process_identity_verified"] = false;
            result["can_stop_current_maya"] = false;
            maya_broker::MayaControl maya(mayaRoot, profile);
            const auto status = maya.Status();
            if (!status.contains("busy") || !status["busy"].is_boolean() ||
                !status.contains("queued") || !status["queued"].is_number_integer())
                throw std::runtime_error("Maya's API is responding, but its listener process identity is not verifiable. Broker left it untouched.");
            result["maya_busy"] = status["busy"];
            result["maya_queued"] = status["queued"];
            const auto health = maya.Health();
            if (!health.contains("unloaded") || !health["unloaded"].is_boolean())
                throw std::runtime_error("Maya's API is responding, but neither its process identity nor model state is verifiable. Broker left it untouched.");
            if (!maya_broker::BrokerHealthMatchesProfile(health, Utf8(config.model)))
                throw std::runtime_error("Maya's running model does not match the selected profile; Broker will not take over the API.");
            result["maya_model_loaded"] = !health["unloaded"].get<bool>();
            result["maya_active_model"] = health["model"];
            if (status["busy"].get<bool>() || status["queued"].get<int64_t>() != 0)
                throw std::runtime_error("Maya has active or queued requests; Broker will not change it.");
            throw std::runtime_error("Maya's API is healthy and idle, but Broker could not match the listener process to the selected Maya profile. Nothing was stopped. If Maya is already running under Broker's private profile, check Broker status; otherwise verify the selected profile before retrying.");
        } else if (!runtime.PortAvailable()) {
            result["maya_running"] = false;
            result["maya_api_responding"] = false;
            result["maya_process_identity_verified"] = false;
            result["can_stop_current_maya"] = false;
            throw std::runtime_error("The configured Maya port is occupied by an unverified process; Broker left it untouched.");
        } else {
            result["maya_api_responding"] = false;
            result["maya_process_identity_verified"] = true;
            result["can_stop_current_maya"] = true;
            result["maya_busy"] = false;
            result["maya_queued"] = 0;
            result["maya_model_loaded"] = false;
        }

        result["ready"] = true;
        result["profile"] = Utf8(profile.filename().wstring());
        result["model"] = Utf8(config.model);
        result["maya_api_address"] = Utf8(config.Address());
        result["model_management"] = true;
        result["scope"] = "read-only local, Maya health/queue, and process-stop-access checks; no lifecycle changes";
        return WriteResult(result, 0);
    } catch (const std::exception& e) {
        result["ready"] = false;
        result["error"] = e.what();
        result["scope"] = "read-only preflight; no Maya lifecycle changes were made";
        return WriteResult(result, 2);
    }
}

int ListHfAccounts() {
    try {
        Json accounts = Json::array();
        for (const auto& account : maya_broker::HfAccountStore().List())
            accounts.push_back(Json{{"id", Utf8(account.id)}, {"label", Utf8(account.label)}});
        return WriteResult(Json{{"accounts", std::move(accounts)}, {"tokens_returned", false}}, 0);
    } catch (const std::exception& e) {
        return WriteResult(Json{{"error", e.what()}, {"tokens_returned", false}}, 2);
    }
}

int CopyBrokerAccessKey() {
    try {
        auto key = maya_broker::BrokerAccessKeyStore().Ensure();
        Json result{{"access_key", Utf8(key.Get())}};
        std::string payload = result.dump();
        std::cout.write(payload.data(), static_cast<std::streamsize>(payload.size()));
        std::cout.put('\n');
        if (!payload.empty()) SecureZeroMemory(payload.data(), payload.size());
        auto& secret = result["access_key"].get_ref<std::string&>();
        if (!secret.empty()) SecureZeroMemory(secret.data(), secret.size());
        return std::cout ? 0 : 2;
    } catch (const std::exception& e) {
        return WriteResult(Json{{"error", e.what()}}, 2);
    }
}

maya_broker::SecretText ReadHfToken() {
    const HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    DWORD originalMode = 0;
    const bool console = input != INVALID_HANDLE_VALUE && GetConsoleMode(input, &originalMode) != FALSE;
    if (console) {
        std::wcerr << L"Paste the Hugging Face token (input is hidden), then press Enter: ";
        if (!SetConsoleMode(input, originalMode & ~ENABLE_ECHO_INPUT))
            throw std::runtime_error("Could not disable console echo for the Hugging Face token.");
    }
    struct RestoreConsoleEcho {
        HANDLE input;
        DWORD mode;
        bool active;
        ~RestoreConsoleEcho() { if (active) SetConsoleMode(input, mode); }
    } restore{input, originalMode, console};

    std::wstring token;
    struct WipeInput {
        std::wstring& value;
        ~WipeInput() noexcept {
            if (!value.empty()) SecureZeroMemory(value.data(), value.size() * sizeof(wchar_t));
        }
    } wipeInput{token};
    std::getline(std::wcin, token);
    if (!std::wcin || token.empty()) {
        throw std::runtime_error("No Hugging Face token was received on standard input.");
    }
    if (console) std::wcerr << L"\n";
    return maya_broker::SecretText(token);
}

int SaveHfAccount(const std::wstring& id, const std::wstring& label) {
    try {
        auto token = ReadHfToken();
        maya_broker::HfAccountStore().Save(id, label, std::move(token));
        return WriteResult(Json{{"saved", true}, {"id", Utf8(id)}, {"label", Utf8(label)}, {"token_returned", false}}, 0);
    } catch (const std::exception& e) {
        return WriteResult(Json{{"error", e.what()}, {"token_returned", false}}, 2);
    }
}

int RemoveHfAccount(const std::wstring& id) {
    try {
        maya_broker::HfAccountStore().Delete(id);
        return WriteResult(Json{{"removed", true}, {"id", Utf8(id)}, {"token_returned", false}}, 0);
    } catch (const std::exception& e) {
        return WriteResult(Json{{"error", e.what()}, {"token_returned", false}}, 2);
    }
}

int ListHfTree(const std::wstring& accountId, const std::string& repository, const std::string& revision) {
    try {
        return WriteResult(maya_broker::HfCatalogClient().ListTree(accountId, repository, revision), 0);
    } catch (const std::exception& e) {
        return WriteResult(Json{{"error", e.what()}, {"token_exposed", false}}, 2);
    }
}

int ListHfRepositories(const std::wstring& accountId) {
    try {
        return WriteResult(maya_broker::HfCatalogClient().ListModelRepositories(accountId), 0);
    } catch (const std::exception& e) {
        return WriteResult(Json{{"error", e.what()}, {"token_exposed", false}}, 2);
    }
}

int DownloadHfFile(const fs::path& managerRoot, const std::wstring& accountId,
                   const std::string& repository, const std::string& repositoryPath,
                   const std::string& category, const std::string& revision) {
    try {
        const auto dataRoot = maya_broker::BrokerWritableDataRoot(managerRoot);
        return WriteResult(maya_broker::HfDownloader().DownloadSelectedFile(
            dataRoot, accountId, repository, revision, repositoryPath, category), 0);
    } catch (const std::exception& e) {
        return WriteResult(Json{{"error", e.what()}, {"token_exposed", false}}, 2);
    }
}

int ListMcpTools() {
    return WriteResult(Json{{"tools", Json::array({maya_broker::MediaCatalogToolDefinition(),
        maya_broker::MediaGenerationToolDefinition()})}}, 0);
}

int ListGallery(const fs::path& managerRoot) {
    try {
        const auto gallery = maya_broker::BrokerWritableDataRoot(managerRoot) / L"Broker" / L"gallery";
        return WriteResult(Json{{"artifacts", maya_broker::MediaArtifactStore(gallery).List()}}, 0);
    } catch (const std::exception& e) {
        return WriteResult(Json{{"error", e.what()}}, 2);
    }
}

int ListMediaRoots(const fs::path& managerRoot) {
    try {
        const auto dataRoot = maya_broker::BrokerWritableDataRoot(managerRoot);
        Json roots = Json::array();
        for (const auto& root : maya_broker::BrokerSettingsStore().ModelRoots(dataRoot))
            roots.push_back(Utf8(root.wstring()));
        return WriteResult(Json{{"roots", std::move(roots)}, {"default_root", Utf8((dataRoot / L"Broker" / L"assets").wstring())}}, 0);
    } catch (const std::exception& e) {
        return WriteResult(Json{{"error", e.what()}}, 2);
    }
}

int SaveMediaRoots(const fs::path& managerRoot) {
    try {
        const auto dataRoot = maya_broker::BrokerWritableDataRoot(managerRoot);
        std::string input((std::istreambuf_iterator<char>(std::cin)), std::istreambuf_iterator<char>());
        if (input.size() > 64 * 1024) throw std::runtime_error("The media folder list exceeds the Broker input limit.");
        auto request = Json::parse(input, nullptr, false);
        if (!request.is_object() || !request.contains("roots") || !request["roots"].is_array())
            throw std::runtime_error("The media folder request is invalid.");

        const auto defaultRoot = dataRoot / L"Broker" / L"assets";
        std::vector<fs::path> extraRoots;
        for (const auto& item : request["roots"]) {
            if (!item.is_string()) throw std::runtime_error("Each media folder must be an absolute path.");
            fs::path path(Wide(item.get<std::string>()));
            if (SamePath(path.wstring(), defaultRoot.wstring())) continue;
            extraRoots.push_back(std::move(path));
        }
        maya_broker::BrokerSettingsStore().SaveModelRoots(extraRoots);
        Json roots = Json::array();
        for (const auto& root : maya_broker::BrokerSettingsStore().ModelRoots(dataRoot))
            roots.push_back(Utf8(root.wstring()));
        return WriteResult(Json{{"saved", true}, {"roots", std::move(roots)}}, 0);
    } catch (const std::exception& e) {
        return WriteResult(Json{{"error", e.what()}}, 2);
    }
}

struct BrokerHttpReply {
    DWORD status = 0;
    Json body = Json::object();
};

BrokerHttpReply BrokerRequest(const Configuration& config, const wchar_t* method,
                              const wchar_t* path, const std::wstring& authorization = {},
                              const std::string& body = "{}") {
    HINTERNET session = WinHttpOpen(L"Maya Win-Manager Broker", WINHTTP_ACCESS_TYPE_NO_PROXY,
                                    WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!session) throw std::runtime_error("Windows could not open the Broker status connection.");
    WinHttpSetTimeouts(session, 1000, 1000, 3000, 5000);
    HINTERNET connection = WinHttpConnect(session, L"127.0.0.1", config.port, 0);
    HINTERNET request = connection ? WinHttpOpenRequest(connection, method, path, nullptr,
        WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, 0) : nullptr;
    BrokerHttpReply reply;
    maya_broker::SecretText headers;
    headers.Reserve(128 + authorization.size());
    headers.Append(L"Accept: application/json\r\n");
    const bool post = std::wstring_view(method) == L"POST";
    if (post) headers.Append(L"Content-Type: application/json\r\n");
    if (!authorization.empty()) {
        headers.Append(L"Authorization: ");
        headers.Append(authorization);
        headers.Append(L"\r\n");
    }
    const BOOL addedHeaders = request && WinHttpAddRequestHeaders(request, headers.Get().c_str(),
        static_cast<DWORD>(headers.Get().size()), WINHTTP_ADDREQ_FLAG_ADD);
    const BOOL requestSent = addedHeaders && WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
        post ? const_cast<char*>(body.data()) : WINHTTP_NO_REQUEST_DATA,
        post ? static_cast<DWORD>(body.size()) : 0,
        post ? static_cast<DWORD>(body.size()) : 0, 0);
    headers.Clear();
    const BOOL sent = requestSent && WinHttpReceiveResponse(request, nullptr);
    std::string response;
    if (sent) {
        DWORD size = sizeof(reply.status);
        WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                            WINHTTP_HEADER_NAME_BY_INDEX, &reply.status, &size, WINHTTP_NO_HEADER_INDEX);
        char buffer[4096];
        DWORD count = 0;
        while (response.size() < 128 * 1024 && WinHttpReadData(request, buffer, sizeof(buffer), &count) && count)
            response.append(buffer, count);
    }
    if (request) WinHttpCloseHandle(request);
    if (connection) WinHttpCloseHandle(connection);
    WinHttpCloseHandle(session);
    if (!sent) return reply;
    if (response.size() >= 128 * 1024) throw std::runtime_error("Broker returned an oversized control response.");
    reply.body = Json::parse(response, nullptr, false);
    if (reply.body.is_discarded()) throw std::runtime_error("Broker returned invalid control JSON.");
    return reply;
}

int ReadBrokerStatus(const fs::path& mayaRoot, const fs::path& profile) {
    try {
        const Configuration config(mayaRoot, profile);
        const auto reply = BrokerRequest(config, L"GET", L"/broker/status");
        if (reply.status != 200 || !reply.body.is_object())
            return WriteResult(Json{{"broker_enabled", false}, {"state", "disabled"},
                {"status", "Maya Broker is not running."}}, 0);
        Json result = reply.body;
        const auto state = result.value("state", std::string());
        const bool active = state != "disabled" &&
            (state != "failed" || result.value("maya_private", false));
        result["broker_enabled"] = active;
        const auto stopError = result.value("stop_error", std::string());
        const auto recoveryError = result.value("media_recovery_error", std::string());
        result["status"] = !recoveryError.empty() ? recoveryError : !stopError.empty() ? stopError : active
            ? "Maya Broker is " + state + "." : "Maya Broker is not running.";
        return WriteResult(result, 0);
    } catch (const std::exception& e) {
        return WriteResult(Json{{"broker_enabled", false}, {"state", "disabled"},
            {"status", "Maya Broker is not running."}, {"detail", e.what()}}, 0);
    }
}

int StopBroker(const fs::path& mayaRoot, const fs::path& profile, bool ensureMayaRunning = false) {
    try {
        const Configuration config(mayaRoot, profile);
        auto current = BrokerRequest(config, L"GET", L"/broker/status");
        const bool brokerProcessPresent = MayaBrokerProcessPresent();
        if (current.status != 200 || !current.body.is_object()) {
            if (brokerProcessPresent)
                throw std::runtime_error("A Maya Broker process still owns the engine, but its status endpoint is unavailable. Broker was left running; refresh status before retrying.");
            if (ensureMayaRunning)
                throw std::runtime_error("Maya Broker is already stopped. Refresh runtime status before requesting a live Maya-only switch.");
            return WriteResult(Json{{"broker_enabled", false}, {"state", "disabled"},
                {"status", "Maya Broker is not running."}}, 0);
        }
        const auto brokerState = current.body.value("state", std::string("unknown"));
        const bool mediaLease = current.body.value("media_lease", false);
        const bool mediaRecoveryAvailable = current.body.value("media_recovery_available", false);
        if (!BrokerStopRequestCanProceed(brokerState, current.body.value("maya_private", false),
                                         mediaLease, mediaRecoveryAvailable)) {
            if (mediaLease && !mediaRecoveryAvailable)
                throw std::runtime_error("A media job is still running. Broker remains active and keeps Maya's API protected until it finishes.");
            if (!brokerProcessPresent && !ensureMayaRunning)
                return WriteResult(Json{{"broker_enabled", false}, {"state", "disabled"},
                    {"status", "Maya Broker is not running."}}, 0);
            throw std::runtime_error("Maya Broker is " + brokerState + "; wait for it to return to ready before switching runtimes.");
        }
        if (!brokerProcessPresent)
            throw std::runtime_error("Broker status says ready but its ownership lock is missing. No runtime was changed; refresh Broker status.");
        const auto runningState = current.body.find("maya_was_running_before_broker");
        if (runningState == current.body.end() || !runningState->is_boolean())
            throw std::runtime_error("Broker did not report whether Maya was running before handoff. It was left running.");
        const bool mayaWasRunning = runningState->get<bool>();
        const auto loadedState = current.body.find("maya_model_was_loaded_before_broker");
        if (mayaWasRunning && (loadedState == current.body.end() || !loadedState->is_boolean()))
            throw std::runtime_error("Broker did not report Maya's previous model state. It was left running.");
        const bool mayaWasLoaded = mayaWasRunning ? loadedState->get<bool>() : false;
        auto key = maya_broker::BrokerAccessKeyStore().Ensure();
        maya_broker::SecretText authorization;
        authorization.Reserve(7 + key.Get().size());
        authorization.Append(L"Bearer ");
        authorization.Append(key.Get());
        key.Clear();
        const auto stopOptions = ensureMayaRunning
            ? std::string("{\"ensure_maya_running\":true}") : std::string("{}");
        const auto stop = BrokerRequest(config, L"POST", L"/broker/control/stop",
                                        authorization.Get(), stopOptions);
        authorization.Clear();
        if (stop.status != 202)
            throw std::runtime_error(stop.body.value("error", std::string("Broker rejected the stop request.")));

        const ULONGLONG deadline = GetTickCount64() + 15ULL * 60 * 1000;
        bool brokerStopped = false;
        while (GetTickCount64() < deadline) {
            bool brokerEndpointGone = true;
            bool stopPending = false;
            Json activeStatus = Json::object();
            try {
                const auto status = BrokerRequest(config, L"GET", L"/broker/status");
                brokerEndpointGone = status.status != 200 || !status.body.is_object();
                if (!brokerEndpointGone) {
                    activeStatus = status.body;
                    stopPending = activeStatus.value("stop_pending", true);
                }
            } catch (...) { brokerEndpointGone = true; }
            const bool brokerMutexGone = !MayaBrokerProcessPresent();
            brokerStopped = BrokerStopServiceExited(brokerEndpointGone, brokerMutexGone);
            if (brokerStopped) break;
            if (!BrokerStopShouldContinueWaiting(brokerEndpointGone, brokerMutexGone, stopPending)) {
                activeStatus["broker_enabled"] = true;
                    const auto recoveryError = activeStatus.value("media_recovery_error", std::string());
                    const auto stopError = activeStatus.value("stop_error", std::string());
                    activeStatus["status"] = !recoveryError.empty() ? recoveryError : stopError.empty()
                    ? "Maya Broker remains active; stop was not completed and no second Maya engine was started."
                    : stopError;
                return WriteResult(activeStatus, 0);
            }
            Sleep(500);
        }
        if (!brokerStopped) throw std::runtime_error("Broker has not released its API endpoint and ownership lock. It was left running; refresh status before retrying.");

        InitializeCOM();
        const bool shouldMayaRun = BrokerStopShouldStartMaya(mayaWasRunning, ensureMayaRunning);
        bool mayaReady = false;
        try {
            MayaRuntime runtime(mayaRoot, config.port, profile);
            if (shouldMayaRun) {
                const ULONGLONG mayaDeadline = GetTickCount64() + 15ULL * 60 * 1000;
                maya_broker::MayaControl normal(mayaRoot, profile);
                while (GetTickCount64() < mayaDeadline) {
                    try {
                        if (runtime.Ready()) {
                            const auto health = normal.Health();
                            const auto unloaded = health.find("unloaded");
                            const bool modelStateKnown = unloaded != health.end() && unloaded->is_boolean();
                            const bool mayaIsLoaded = modelStateKnown && !unloaded->get<bool>();
                            mayaReady = BrokerStopMayaStateRestored(mayaWasRunning, ensureMayaRunning,
                                true, modelStateKnown, mayaWasLoaded, mayaIsLoaded, false);
                            if (mayaReady) break;
                        }
                    } catch (...) {}
                    Sleep(500);
                }
            } else {
                mayaReady = BrokerStopMayaStateRestored(false, false, false, false,
                                                         false, false, runtime.Owned().empty());
            }
            CoUninitialize();
        } catch (...) { CoUninitialize(); throw; }
        if (!mayaReady) throw std::runtime_error("Broker stopped, but Maya did not return to its previous running and model-loaded state.");
        return WriteResult(Json{{"broker_enabled", false}, {"state", "disabled"},
            {"maya_restored", mayaWasRunning},
            {"maya_started", ensureMayaRunning && !mayaWasRunning},
            {"maya_running", shouldMayaRun},
            {"status", ensureMayaRunning && !mayaWasRunning
                ? "Broker stopped; Maya was started on its configured address."
                : mayaWasRunning
                    ? "Broker stopped; Maya is back on its configured address and previous model state."
                    : "Broker stopped; Maya remains stopped as it was before Broker was enabled."}}, 0);
    } catch (const std::exception& e) {
        const bool brokerStillPresent = MayaBrokerProcessPresent();
        if (brokerStillPresent) {
            try {
                const Configuration config(mayaRoot, profile);
                const auto status = BrokerRequest(config, L"GET", L"/broker/status");
                if (status.status == 200 && status.body.is_object()) {
                    Json activeStatus = status.body;
                    activeStatus["broker_enabled"] = true;
                    const auto stopError = activeStatus.value("stop_error", std::string());
                    activeStatus["status"] = stopError.empty() ? e.what() : stopError;
                    return WriteResult(activeStatus, 0);
                }
            } catch (...) {}
        }
        return WriteResult(Json{{"broker_enabled", brokerStillPresent},
            {"state", brokerStillPresent ? "unknown" : "disabled"},
            {"maya_running", false}, {"status", e.what()}}, 2);
    }
}

int RunService(const fs::path& mayaRoot, const fs::path& managerRoot, const fs::path& profile) {
    HANDLE mutex = CreateMutexW(nullptr, FALSE, L"Local\\MayaXS.WinManager.MayaBroker");
    if (!mutex) return WriteResult(Json{{"error", "Windows could not create the Broker single-instance lock."}}, 2);
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        CloseHandle(mutex);
        return WriteResult(Json{{"error", "A Maya Broker instance is already running."}}, 3);
    }
    try {
        maya_broker::MayaBrokerService service(mayaRoot, managerRoot, profile);
        service.Run();
        ReleaseMutex(mutex);
        CloseHandle(mutex);
        return 0;
    } catch (const std::exception& e) {
        try {
            const auto logDirectory = maya_broker::BrokerEnsureDirectories(
                maya_broker::BrokerWritableDataRoot(managerRoot), {L"Broker", L"logs"});
            std::ofstream log(logDirectory / L"latest.log", std::ios::binary | std::ios::trunc);
            if (log) log << "Maya Broker startup/runtime error: " << e.what() << "\r\n";
        } catch (...) {}
        ReleaseMutex(mutex);
        CloseHandle(mutex);
        return WriteResult(Json{{"error", e.what()}}, 2);
    } catch (...) {
        ReleaseMutex(mutex);
        CloseHandle(mutex);
        return WriteResult(Json{{"error", "Maya Broker stopped after an unknown error."}}, 2);
    }
}
}

int wmain(int argc, wchar_t** argv) {
    wchar_t executablePath[32768]{};
    const DWORD executableLength = GetModuleFileNameW(nullptr, executablePath, static_cast<DWORD>(sizeof(executablePath) / sizeof(executablePath[0])));
    if (!executableLength || executableLength >= sizeof(executablePath) / sizeof(executablePath[0]) ||
        !MayaAuthenticodeValid(fs::path(executablePath)))
        return WriteResult(Json{{"error", "Maya Broker was blocked because its local Authenticode signature is missing or untrusted."}}, 2);
    if (argc == 2 && std::wstring_view(argv[1]) == L"--version")
        return WriteResult(Json{{"name", "Maya Broker"}, {"version", BrokerVersion}, {"architecture", "x64"}}, 0);
    if (argc == 3 && std::wstring_view(argv[1]) == L"--mcp-stdio") {
        wchar_t* end = nullptr;
        const unsigned long value = std::wcstoul(argv[2], &end, 10);
        if (!end || *end || value < 1 || value > 65535) return 64;
        return maya_broker::RunMcpStdio(static_cast<unsigned short>(value));
    }
    if (argc == 2 && std::wstring_view(argv[1]) == L"--hf-accounts")
        return ListHfAccounts();
    if (argc == 2 && std::wstring_view(argv[1]) == L"--broker-access-key")
        return CopyBrokerAccessKey();
    if (argc == 4 && std::wstring_view(argv[1]) == L"--hf-account-add")
        return SaveHfAccount(argv[2], argv[3]);
    if (argc == 3 && std::wstring_view(argv[1]) == L"--hf-account-remove")
        return RemoveHfAccount(argv[2]);
    if (argc == 3 && std::wstring_view(argv[1]) == L"--hf-repositories")
        return ListHfRepositories(argv[2]);
    if (argc == 2 && std::wstring_view(argv[1]) == L"--mcp-tools")
        return ListMcpTools();
    if (argc == 3 && std::wstring_view(argv[1]) == L"--gallery-list")
        return ListGallery(fs::path(argv[2]));
    if (argc == 3 && std::wstring_view(argv[1]) == L"--media-roots")
        return ListMediaRoots(fs::path(argv[2]));
    if (argc == 3 && std::wstring_view(argv[1]) == L"--media-roots-save")
        return SaveMediaRoots(fs::path(argv[2]));
    if ((argc == 4 || argc == 5) && std::wstring_view(argv[1]) == L"--hf-tree")
        return ListHfTree(argv[2], Utf8(argv[3]), argc == 5 ? Utf8(argv[4]) : "main");
    if ((argc == 7 || argc == 8) && std::wstring_view(argv[1]) == L"--hf-download")
        return DownloadHfFile(fs::path(argv[2]), argv[3], Utf8(argv[4]), Utf8(argv[5]),
                              Utf8(argv[6]), argc == 8 ? Utf8(argv[7]) : "main");
    if (argc == 4 && std::wstring_view(argv[1]) == L"--preflight")
        return Preflight(fs::path(argv[2]), fs::path(argv[3]));
    if (argc == 4 && std::wstring_view(argv[1]) == L"--broker-status")
        return ReadBrokerStatus(fs::path(argv[2]), fs::path(argv[3]));
    if (argc == 4 && std::wstring_view(argv[1]) == L"--broker-stop")
        return StopBroker(fs::path(argv[2]), fs::path(argv[3]), false);
    if (argc == 4 && std::wstring_view(argv[1]) == L"--broker-switch-maya")
        return StopBroker(fs::path(argv[2]), fs::path(argv[3]), true);
    if (argc == 5 && std::wstring_view(argv[1]) == L"--serve")
        return RunService(fs::path(argv[2]), fs::path(argv[3]), fs::path(argv[4]));
    return WriteResult(Json{{"error", "Use --version, --mcp-stdio <Broker-port>, --mcp-tools, --gallery-list <Win-Manager-root>, --media-roots <Win-Manager-root>, --media-roots-save <Win-Manager-root> (JSON from stdin), --broker-access-key, --hf-accounts, --hf-account-add <alias> <label> (token from stdin), --hf-account-remove <alias>, --hf-repositories <account-alias>, --hf-tree <account-alias> <owner/model> [revision], --hf-download <Win-Manager-root> <account-alias> <owner/model> <repository-path> <category> [revision], --preflight <Maya-XS-root> <profile>, --broker-status <Maya-XS-root> <profile>, --broker-stop <Maya-XS-root> <profile>, --broker-switch-maya <Maya-XS-root> <profile>, or --serve <Maya-XS-root> <Win-Manager-root> <profile>"}}, 64);
}
