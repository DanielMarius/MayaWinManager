#pragma once

#include "media_artifacts.h"
#include "media_tool.h"
#include "broker_paths.h"
#include "broker_policy.h"
#include "maya_control.h"
#include "maya_proxy.h"
#include <filesystem>
#include <functional>
#include <sstream>
#include <thread>

namespace maya_broker {
namespace fs = std::filesystem;

class McpRequestCancelled : public std::runtime_error {
public:
    McpRequestCancelled() : std::runtime_error("The MCP media request was cancelled.") {}
};

class MediaRecoveryError : public std::runtime_error {
public:
    explicit MediaRecoveryError(const char* message) : std::runtime_error(message) {}
};

inline bool McpCancelled(const std::function<bool()>& isCancelled) noexcept {
    try { return isCancelled && isCancelled(); }
    catch (...) { return true; }
}

inline void ThrowIfMcpCancelled(const std::function<bool()>& isCancelled) {
    if (McpCancelled(isCancelled)) throw McpRequestCancelled();
}

class OwnedMediaServer {
public:
    OwnedMediaServer() = default;
    OwnedMediaServer(const OwnedMediaServer&) = delete;
    OwnedMediaServer& operator=(const OwnedMediaServer&) = delete;
    ~OwnedMediaServer() { Stop(); }

    void Start(const fs::path& executable, const fs::path& workingDirectory,
               const fs::path& gallery, const std::vector<fs::path>& modelRoots,
               const std::function<bool()>& isCancelled = {}, bool offloadToCpu = false) {
        ThrowIfMcpCancelled(isCancelled);
        if (process_) throw std::runtime_error("The Broker media server is already running.");
        if (!fs::is_regular_file(executable) || IsReparse(executable))
            throw std::runtime_error("The native media server is missing or is not a regular file.");
        if (modelRoots.empty() || modelRoots.size() > 8)
            throw std::runtime_error("Configure between one and eight media model folders in Maya Win-Manager.");
        std::vector<fs::path> canonicalRoots;
        for (const auto& root : modelRoots) {
            std::error_code error;
            const auto canonical = fs::canonical(root, error);
            if (error || !fs::is_directory(canonical) || IsReparse(canonical))
                throw std::runtime_error("A configured media model folder is unavailable or unsafe.");
            if (std::none_of(canonicalRoots.begin(), canonicalRoots.end(), [&](const auto& item) {
                    return _wcsicmp(item.c_str(), canonical.c_str()) == 0;
                })) canonicalRoots.push_back(canonical);
        }

        const auto port = FreeLoopbackPort();
        std::wstring command = Quote(executable.wstring()) + L" --listen-ip 127.0.0.1 --listen-port " +
            std::to_wstring(port) + L" --output-dir " + Quote(gallery.wstring()) +
            L" --max-pending-jobs 1 --completed-ttl-seconds 60 --weight-residency-ttl 0 --no-media-view";
        if (offloadToCpu) command += L" --offload-to-cpu";
        for (const auto& root : canonicalRoots) command += L" --model-dir " + Quote(root.wstring());

        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        startup.dwFlags = STARTF_USESHOWWINDOW;
        startup.wShowWindow = SW_HIDE;
        PROCESS_INFORMATION info{};
        if (!CreateProcessW(executable.c_str(), command.data(), nullptr, nullptr, FALSE,
                            CREATE_NO_WINDOW | CREATE_NEW_PROCESS_GROUP, nullptr,
                            workingDirectory.c_str(), &startup, &info))
            throw std::runtime_error("Windows could not start the native media server (error " +
                                     std::to_string(GetLastError()) + ").");
        CloseHandle(info.hThread);
        process_ = info.hProcess;
        port_ = port;
        try { WaitUntilReady(isCancelled); }
        catch (...) { Stop(); throw; }
    }

    unsigned short Port() const noexcept { return port_; }
    HANDLE Process() const noexcept { return process_; }

    bool Stop() noexcept {
        if (!process_) return true;
        if (WaitForSingleObject(process_, 0) == WAIT_TIMEOUT) {
            if (!TerminateProcess(process_, 0)) return false;
            if (WaitForSingleObject(process_, 30000) != WAIT_OBJECT_0) return false;
        }
        CloseHandle(process_);
        process_ = nullptr;
        port_ = 0;
        return true;
    }

private:
    static bool IsReparse(const fs::path& path) {
        const DWORD attributes = GetFileAttributesW(path.c_str());
        return attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0;
    }

    static unsigned short FreeLoopbackPort() {
        WSADATA data{};
        if (WSAStartup(MAKEWORD(2, 2), &data) != 0)
            throw std::runtime_error("Windows sockets could not be initialized for the media loopback port.");
        SOCKET socketHandle = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (socketHandle == INVALID_SOCKET) { WSACleanup(); throw std::runtime_error("Could not allocate a media loopback socket."); }
        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        address.sin_port = 0;
        int result = bind(socketHandle, reinterpret_cast<const sockaddr*>(&address), sizeof(address));
        int length = sizeof(address);
        if (result == 0) result = getsockname(socketHandle, reinterpret_cast<sockaddr*>(&address), &length);
        const unsigned short port = result == 0 ? ntohs(address.sin_port) : 0;
        closesocket(socketHandle);
        WSACleanup();
        if (!port) throw std::runtime_error("Windows could not reserve an ephemeral media loopback port.");
        return port;
    }

    static std::wstring Quote(const std::wstring& value) {
        std::wstring result = L"\"";
        size_t slashes = 0;
        for (wchar_t c : value) {
            if (c == L'\\') { ++slashes; continue; }
            if (c == L'\"') result.append(slashes * 2 + 1, L'\\');
            else result.append(slashes, L'\\');
            result.push_back(c);
            slashes = 0;
        }
        result.append(slashes * 2, L'\\');
        result.push_back(L'\"');
        return result;
    }

    Json Request(const std::string& method, const std::wstring& path, const Json* body = nullptr,
                 size_t maxResponse = 96 * 1024 * 1024) const {
        std::vector<char> bytes;
        std::map<std::string, std::string> headers{{"accept", "application/json"}};
        if (body) {
            const auto text = body->dump();
            bytes.assign(text.begin(), text.end());
            headers["content-type"] = "application/json";
        }
        const auto handles = OpenLoopbackRequest(Wide(method).c_str(), path, port_, headers, bytes);
        auto reply = QueryLoopbackReply(handles);
        std::string response;
        std::vector<char> buffer(64 * 1024);
        for (;;) {
            DWORD count = 0;
            if (!WinHttpReadData(handles->request, buffer.data(), static_cast<DWORD>(buffer.size()), &count))
                throw std::runtime_error("The media server response stream was interrupted.");
            if (!count) break;
            if (response.size() + count > maxResponse)
                throw std::runtime_error("The media server response exceeded the Broker's 96 MiB limit.");
            response.append(buffer.data(), count);
        }
        auto json = Json::parse(response, nullptr, false);
        if (json.is_discarded()) throw std::runtime_error("The media server returned invalid JSON.");
        if (reply.status < 200 || reply.status >= 300) {
            std::string message = "The media server returned HTTP " + std::to_string(reply.status) + ".";
            if (json.contains("error")) {
                const auto& error = json["error"];
                if (error.is_object() && error.value("message", std::string()).size() <= 512)
                    message += " " + error.value("message", std::string());
                else if (error.is_string() && error.get<std::string>().size() <= 512)
                    message += " " + error.get<std::string>();
            }
            throw std::runtime_error(message);
        }
        return json;
    }

    void WaitUntilReady(const std::function<bool()>& isCancelled) const {
        const ULONGLONG deadline = GetTickCount64() + 120000;
        while (GetTickCount64() < deadline) {
            ThrowIfMcpCancelled(isCancelled);
            if (WaitForSingleObject(process_, 0) == WAIT_OBJECT_0)
                throw std::runtime_error("The native media server exited before becoming ready.");
            try {
                const auto response = Request("GET", L"/sdcpp/v1/capabilities");
                if (response.is_object() && response.contains("supported_modes")) return;
            } catch (...) {}
            Sleep(500);
        }
        throw std::runtime_error("The native media server did not become ready within two minutes.");
    }

    HANDLE process_ = nullptr;
    unsigned short port_ = 0;

public:
    Json Catalog(const std::function<bool()>& isCancelled = {}) const {
        constexpr size_t maxCatalogResponse = 16 * 1024 * 1024;
        ThrowIfMcpCancelled(isCancelled);
        auto recipes = Request("GET", L"/sdcpp/v1/recipes", nullptr, maxCatalogResponse);
        ThrowIfMcpCancelled(isCancelled);
        auto files = Request("GET", L"/sdcpp/v1/model-files", nullptr, maxCatalogResponse);
        ThrowIfMcpCancelled(isCancelled);
        if (!recipes.is_object() || !recipes.contains("recipes") || !recipes["recipes"].is_array() ||
            !files.is_object() || !files.contains("files") || !files["files"].is_array())
            throw std::runtime_error("The native media server returned an invalid recipe or model-file catalog.");
        return Json{{"recipes", std::move(recipes)}, {"model_files", std::move(files)}};
    }

    Json Generate(const MediaRequest& request, const std::function<bool()>& isCancelled = {}) const {
        ThrowIfMcpCancelled(isCancelled);
        const auto recipes = Request("GET", L"/sdcpp/v1/recipes");
        ThrowIfMcpCancelled(isCancelled);
        const auto files = Request("GET", L"/sdcpp/v1/model-files");
        ThrowIfMcpCancelled(isCancelled);
        ValidateSelection(request.payload, recipes, files);
        const auto endpoint = request.mode == "image" ? L"/sdcpp/v1/img_gen" : L"/sdcpp/v1/vid_gen";
        const auto accepted = Request("POST", endpoint, &request.payload);
        if (!accepted.contains("id") || !accepted["id"].is_string())
            throw std::runtime_error("The media server did not return a job ID.");
        const auto id = accepted["id"].get<std::string>();
        if (id.empty() || id.size() > 96 || !std::all_of(id.begin(), id.end(), [](unsigned char c) {
                return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                       (c >= '0' && c <= '9') || c == '_' || c == '-';
            })) throw std::runtime_error("The media server returned an invalid job ID.");

        const auto pollPath = L"/sdcpp/v1/jobs/" + Wide(id);
        const auto cancelPath = pollPath + L"/cancel";
        const ULONGLONG deadline = GetTickCount64() + 2ULL * 60 * 60 * 1000;
        bool cancelSent = false;
        ULONGLONG cancelDeadline = 0;
        while (GetTickCount64() < deadline) {
            if (WaitForSingleObject(process_, 0) == WAIT_OBJECT_0)
                throw std::runtime_error("The native media server exited during generation.");
            const auto job = Request("GET", pollPath);
            const auto status = job.value("status", std::string());
            if (status == "completed") return job;
            if (status == "failed" || status == "cancelled") {
                if (status == "cancelled" && McpCancelled(isCancelled)) throw McpRequestCancelled();
                std::string message = "Media generation " + status + ".";
                if (job.contains("error") && job["error"].is_object()) {
                    const auto detail = job["error"].value("message", std::string());
                    if (detail.size() <= 1024) message += " " + detail;
                }
                throw std::runtime_error(message);
            }
            if (!cancelSent && McpCancelled(isCancelled)) {
                (void)Request("POST", cancelPath);
                cancelSent = true;
                cancelDeadline = GetTickCount64() + 60000;
            }
            if (cancelSent && GetTickCount64() >= cancelDeadline)
                throw std::runtime_error("The media server did not confirm cancellation within 60 seconds.");
            Sleep(cancelSent ? 500 : 1000);
        }
        throw std::runtime_error("Media generation exceeded the two-hour Broker limit.");
    }

private:
    static std::string FileCategory(const Json& file) {
        if (file.contains("category") && file["category"].is_string())
            return file["category"].get<std::string>();
        return {};
    }

    static void ValidateSelection(const Json& request, const Json& recipes, const Json& files) {
        const auto& selected = request.at("model");
        const auto recipeId = selected.at("recipe").get<std::string>();
        const Json* recipe = nullptr;
        if (recipes.contains("recipes") && recipes["recipes"].is_array())
            for (const auto& item : recipes["recipes"])
                if (item.is_object() && item.value("id", std::string()) == recipeId) { recipe = &item; break; }
        if (!recipe) throw std::runtime_error("The selected media recipe is not present in the installed catalog.");
        if (!files.contains("files") || !files["files"].is_array())
            throw std::runtime_error("The media server did not provide a model-file catalog.");

        std::map<std::string, const Json*> available;
        for (const auto& item : files["files"])
            if (item.is_object() && item.contains("id") && item["id"].is_string())
                available.emplace(item["id"].get<std::string>(), &item);
        std::map<std::string, std::vector<std::string>> slots;
        if (recipe->contains("slots") && (*recipe)["slots"].is_array()) {
            for (const auto& slot : (*recipe)["slots"]) {
                if (!slot.is_object() || !slot.contains("id") || !slot["id"].is_string()) continue;
                std::vector<std::string> categories;
                if (slot.contains("categories") && slot["categories"].is_array())
                    for (const auto& category : slot["categories"])
                        if (category.is_string()) categories.push_back(category.get<std::string>());
                if (categories.empty() && slot.contains("category") && slot["category"].is_string())
                    categories.push_back(slot["category"].get<std::string>());
                slots.emplace(slot["id"].get<std::string>(), std::move(categories));
            }
        }
        const auto& mappings = selected.at("models");
        for (auto it = mappings.begin(); it != mappings.end(); ++it) {
            const auto slot = slots.find(it.key());
            const auto file = available.find(it.value().get<std::string>());
            if (slot == slots.end() || file == available.end())
                throw std::runtime_error("A selected media model file or component slot is not in the installed catalog.");
            const auto category = FileCategory(*file->second);
            if (!slot->second.empty() && std::find(slot->second.begin(), slot->second.end(), category) == slot->second.end())
                throw std::runtime_error("A selected media model file does not match its recipe component category.");
        }
        for (const auto& [id, categories] : slots) {
            const bool required = [&] {
                for (const auto& slot : (*recipe)["slots"])
                    if (slot.is_object() && slot.value("id", std::string()) == id) return slot.value("required", false);
                return false;
            }();
            if (required && !mappings.contains(id))
                throw std::runtime_error("A required media recipe component is not selected: " + id);
        }
        if (request.contains("lora") && request["lora"].is_array()) {
            for (const auto& lora : request["lora"]) {
                const auto path = lora.value("path", std::string());
                const auto file = available.find(path);
                if (file == available.end() || FileCategory(*file->second) != "loras")
                    throw std::runtime_error("A selected LoRA is not present in the installed media catalog.");
            }
        }
    }
};

struct MediaRunResult {
    Json artifact = Json::object();
    std::string error;
};

inline MediaRunResult RunMediaGeneration(const fs::path& managerRoot,
                                         const fs::path& mayaRoot,
                                         const fs::path& profile,
                                         unsigned short mayaPort,
                                         const std::vector<fs::path>& modelRoots,
                                         OwnedMediaServer& media,
                                         const MediaRequest& request,
                                         const std::function<bool()>& isCancelled = {},
                                         const std::function<void(State)>& reportState = {}) {
    ThrowIfMcpCancelled(isCancelled);
    const auto brokerRoot = managerRoot / L"Broker";
    const auto galleryRoot = BrokerEnsureDirectories(managerRoot, {L"Broker", L"gallery"});
    const auto serverExecutable = managerRoot / L"builds" / L"Broker" / L"bin" / L"sd-server.exe";
    if (!fs::is_regular_file(serverExecutable))
        throw std::runtime_error("The native media runtime has not been built yet. Maya was left loaded.");
    for (const auto& root : modelRoots)
        if (!fs::is_directory(root)) throw std::runtime_error("A configured media model folder is unavailable. Maya was left loaded.");

    MayaControl maya(mayaRoot, profile, L"127.0.0.1", mayaPort);
    const auto before = maya.Status();
    if (!before.contains("busy") || !before["busy"].is_boolean() ||
        !before.contains("queued") || !before["queued"].is_number_integer() ||
        before["busy"].get<bool>() || before["queued"].get<int64_t>() != 0)
        throw std::runtime_error("Maya is busy or its idle state cannot be verified. The media job was not started.");
    const auto health = maya.Health();
    if (!health.contains("unloaded") || !health["unloaded"].is_boolean())
        throw std::runtime_error("Maya's loaded state could not be verified. The media job was not started.");
    const bool mayaWasLoaded = !health["unloaded"].get<bool>();
    bool mediaStopped = true;
    bool mayaUnloadAttempted = false;
    bool mayaUnloadPhaseEntered = false;
    try {
        ThrowIfMcpCancelled(isCancelled);
        mayaUnloadPhaseEntered = true;
        if (reportState) reportState(State::unloading_maya);
        if (mayaWasLoaded) {
            mayaUnloadAttempted = true;
            maya.Unload();
        }
        ThrowIfMcpCancelled(isCancelled);
        if (reportState) reportState(State::starting_media);
        media.Start(serverExecutable, brokerRoot, galleryRoot, modelRoots, isCancelled,
                    MediaShouldOffloadWeightsToCpu(request));
        if (reportState) reportState(State::media_running);
        ThrowIfMcpCancelled(isCancelled);
        const auto completed = media.Generate(request, isCancelled);
        if (reportState) reportState(State::stopping_media);
        if (!media.Stop()) {
            mediaStopped = false;
            throw std::runtime_error("The media server did not exit; Maya remains unloaded to protect VRAM.");
        }
        const auto metadata = MediaArtifactStore(galleryRoot).Save(request.mode, request.payload, completed);
        if (reportState) reportState(State::restoring_maya);
        if (mayaWasLoaded) maya.Load();
        return {metadata, {}};
    } catch (...) {
        if (media.Process()) {
            if (reportState) reportState(State::stopping_media);
            mediaStopped = media.Stop();
        }
        if (!mediaStopped)
            throw MediaRecoveryError("The media server did not stop; Broker has kept the API gated because Maya's previous model state cannot be safely restored.");
        if (mediaStopped && mayaUnloadPhaseEntered) {
            if (reportState) reportState(State::restoring_maya);
            if (BrokerShouldRestoreLoadedMaya(mayaWasLoaded, mayaUnloadAttempted, mediaStopped)) {
                try {
                    const auto restoreHealth = maya.Health();
                    if (!restoreHealth.contains("unloaded") || !restoreHealth["unloaded"].is_boolean())
                        throw std::runtime_error("Maya did not confirm its model state during restoration.");
                    if (restoreHealth["unloaded"].get<bool>()) maya.Load();
                } catch (...) {
                    throw MediaRecoveryError("Media generation failed and Maya's model state could not be verified or restored; Broker has kept the API gated.");
                }
            }
        }
        throw;
    }
}

inline Json RunMediaCatalog(const fs::path& managerRoot,
                            const fs::path& mayaRoot,
                            const fs::path& profile,
                            unsigned short mayaPort,
                            const std::vector<fs::path>& modelRoots,
                            OwnedMediaServer& media,
                            const std::function<bool()>& isCancelled = {},
                            const std::function<void(State)>& reportState = {}) {
    ThrowIfMcpCancelled(isCancelled);
    const auto brokerRoot = managerRoot / L"Broker";
    const auto galleryRoot = BrokerEnsureDirectories(managerRoot, {L"Broker", L"gallery"});
    const auto serverExecutable = managerRoot / L"builds" / L"Broker" / L"bin" / L"sd-server.exe";
    if (!fs::is_regular_file(serverExecutable))
        throw std::runtime_error("The native media runtime has not been built yet. Maya was left unchanged.");

    MayaControl maya(mayaRoot, profile, L"127.0.0.1", mayaPort);
    const auto status = maya.Status();
    if (!status.contains("busy") || !status["busy"].is_boolean() ||
        !status.contains("queued") || !status["queued"].is_number_integer() ||
        status["busy"].get<bool>() || status["queued"].get<int64_t>() != 0)
        throw std::runtime_error("Maya is busy or its idle state cannot be verified. The catalog was not read.");
    const auto health = maya.Health();
    if (!health.contains("unloaded") || !health["unloaded"].is_boolean())
        throw std::runtime_error("Maya's loaded state could not be verified. The catalog was not read.");
    const bool mayaWasLoaded = !health["unloaded"].get<bool>();

    bool mediaStopped = true;
    bool mayaUnloadAttempted = false;
    bool mayaUnloadPhaseEntered = false;
    try {
        ThrowIfMcpCancelled(isCancelled);
        mayaUnloadPhaseEntered = true;
        if (reportState) reportState(State::unloading_maya);
        if (mayaWasLoaded) {
            mayaUnloadAttempted = true;
            maya.Unload();
        }
        ThrowIfMcpCancelled(isCancelled);
        if (reportState) reportState(State::starting_media);
        media.Start(serverExecutable, brokerRoot, galleryRoot, modelRoots, isCancelled);
        if (reportState) reportState(State::media_running);
        auto catalog = media.Catalog(isCancelled);
        ThrowIfMcpCancelled(isCancelled);
        if (reportState) reportState(State::stopping_media);
        if (!media.Stop()) {
            mediaStopped = false;
            throw std::runtime_error("The media server did not exit; Maya remains unloaded to protect VRAM.");
        }
        if (reportState) reportState(State::restoring_maya);
        if (mayaWasLoaded) maya.Load();
        return catalog;
    } catch (...) {
        if (media.Process()) {
            if (reportState) reportState(State::stopping_media);
            mediaStopped = media.Stop();
        }
        if (!mediaStopped)
            throw MediaRecoveryError("The media server did not stop; Broker has kept the API gated because Maya's previous model state cannot be safely restored.");
        if (mediaStopped && mayaUnloadPhaseEntered) {
            if (reportState) reportState(State::restoring_maya);
            if (BrokerShouldRestoreLoadedMaya(mayaWasLoaded, mayaUnloadAttempted, mediaStopped)) {
                try {
                    const auto restoreHealth = maya.Health();
                    if (!restoreHealth.contains("unloaded") || !restoreHealth["unloaded"].is_boolean())
                        throw std::runtime_error("Maya did not confirm its model state during restoration.");
                    if (restoreHealth["unloaded"].get<bool>()) maya.Load();
                } catch (...) {
                    throw MediaRecoveryError("The media catalog failed and Maya's model state could not be verified or restored; Broker has kept the API gated.");
                }
            }
        }
        throw;
    }
}

} // namespace maya_broker
