#pragma once

#include <winsock2.h>
#include "maya_agent_mcp_config.h"
#include "maya_agent_mcp_http.h"
#include <array>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace maya_agent_mcp_stdio
{
namespace fs = std::filesystem;

constexpr std::size_t MaxFrameBytes = 8 * 1024 * 1024;
constexpr std::size_t MaxQueuedFrames = 128;
constexpr std::size_t MaxListedTools = 128;
constexpr int MaxToolPages = 8;
constexpr DWORD DiscoverTimeoutMs = 5000;
constexpr DWORD ListTimeoutMs = 15000;
constexpr DWORD ToolTimeoutMs = 120000;

struct Server
{
    std::string id;
    std::string transport = "stdio";
    std::string url;
    fs::path command;
    fs::path cwd;
    std::vector<std::wstring> args;
    std::vector<std::string> envNames;
    std::vector<std::string> headerNames;
    Json normalized;
};

inline bool ParseServer(const Json &item, Server &server, std::string *failure = nullptr)
{
    const auto fail = [&](const char *why) { if (failure) *failure = why; return false; };
    if (!item.is_object() || !item.contains("id") || !item["id"].is_string())
        return fail("MCP server settings need a string ID.");
    Json normalized;
    if (!maya_agent_mcp_config::ValidateServerObject(item, item["id"].get<std::string>(), normalized, failure))
        return false;
    try
    {
        Server candidate;
        candidate.id = normalized["id"].get<std::string>();
        candidate.transport = normalized.value("transport", std::string("stdio"));
        if (candidate.transport == "streamable-http")
        {
            candidate.url = normalized.value("url", std::string());
            if (!maya_agent_mcp_config::ValidStreamableHttpUrl(candidate.url))
            {
                if (failure) *failure = "MCP connector '" + candidate.id + "' has an invalid or unsafe Streamable HTTP URL.";
                return false;
            }
            for (const auto &name : normalized["header_names"])
                candidate.headerNames.push_back(name.get<std::string>());
        }
        else
        {
            candidate.command = fs::path(Wide(normalized["command"].get<std::string>()));
            candidate.cwd = fs::path(Wide(normalized["cwd"].get<std::string>()));
            std::error_code ec;
            if (!maya_agent_mcp_config::ExecutableExists(candidate.command) ||
                !fs::is_directory(candidate.cwd, ec) || ec)
            {
                if (failure) *failure = "MCP connector '" + candidate.id + "' needs an installed .exe and an existing working folder.";
                return false;
            }
            for (const auto &arg : normalized["args"])
                candidate.args.push_back(Wide(arg.get<std::string>()));
            for (const auto &name : normalized["env_names"])
                candidate.envNames.push_back(name.get<std::string>());
        }
        candidate.normalized = std::move(normalized);
        server = std::move(candidate);
        if (failure) failure->clear();
        return true;
    }
    catch (const std::exception &)
    {
        return fail("MCP server settings could not be decoded.");
    }
}

inline std::wstring QuoteWindowsArgument(const std::wstring &argument)
{
    if (!argument.empty() && argument.find_first_of(L" \t\n\v\"") == std::wstring::npos) return argument;
    std::wstring quoted = L"\"";
    std::size_t slashes = 0;
    for (const auto ch : argument)
    {
        if (ch == L'\\') { ++slashes; continue; }
        if (ch == L'\"')
        {
            quoted.append(slashes * 2 + 1, L'\\');
            quoted.push_back(L'\"');
            slashes = 0;
            continue;
        }
        quoted.append(slashes, L'\\');
        slashes = 0;
        quoted.push_back(ch);
    }
    quoted.append(slashes * 2, L'\\');
    quoted.push_back(L'\"');
    return quoted;
}

inline std::wstring EnvironmentKey(const std::wstring &record)
{
    const auto equals = record.find(L'=');
    return equals == std::wstring::npos ? std::wstring() : record.substr(0, equals);
}

inline bool EnvironmentNameAllowedByDefault(const std::wstring &key)
{
    static const std::set<std::wstring> allowed = {
        L"APPDATA", L"COMSPEC", L"HOMEDRIVE", L"HOMEPATH", L"LOCALAPPDATA", L"PATH", L"PATHEXT",
        L"PROGRAMDATA", L"SYSTEMROOT", L"TEMP", L"TMP", L"USERPROFILE", L"WINDIR"
    };
    return std::any_of(allowed.begin(), allowed.end(), [&](const std::wstring &candidate) {
        return _wcsicmp(candidate.c_str(), key.c_str()) == 0;
    });
}

inline std::vector<wchar_t> BuildEnvironmentBlock(const Server &server)
{
    std::map<std::wstring, std::wstring> values;
    std::vector<std::wstring> secretNames;
    for (const auto &name : server.envNames) secretNames.push_back(Wide(name));
    struct WipeConfiguredSecrets
    {
        std::map<std::wstring, std::wstring> &values;
        const std::vector<std::wstring> &names;
        ~WipeConfiguredSecrets()
        {
            for (auto &entry : values)
                if (std::any_of(names.begin(), names.end(), [&](const std::wstring &name) {
                        return _wcsicmp(entry.first.c_str(), name.c_str()) == 0;
                    }) && !entry.second.empty())
                    SecureZeroMemory(entry.second.data(), entry.second.size() * sizeof(wchar_t));
        }
    } wipeConfigured{values, secretNames};
    LPWCH source = GetEnvironmentStringsW();
    if (!source) throw std::runtime_error("Maya Agent could not read the Windows environment for its MCP server.");
    try
    {
        for (const wchar_t *entry = source; *entry; entry += wcslen(entry) + 1)
        {
            const std::wstring record(entry);
            const auto key = EnvironmentKey(record);
            if (EnvironmentNameAllowedByDefault(key)) values[key] = record.substr(key.size() + 1);
        }
    }
    catch (...)
    {
        FreeEnvironmentStringsW(source);
        throw;
    }
    FreeEnvironmentStringsW(source);

    for (const auto &name : server.envNames)
    {
        std::wstring value;
        if (!maya_agent_mcp_config::ReadEnvironmentCredential(server.id, name, value))
            throw std::runtime_error("MCP connector '" + server.id + "' is missing its Windows Credential Manager value for " + name + ". Re-import its config to save that value.");
        struct WipeValue { std::wstring &value; ~WipeValue() { if (!value.empty()) SecureZeroMemory(value.data(), value.size() * sizeof(wchar_t)); } } wipeValue{value};
        values[Wide(name)] = value;
    }

    std::vector<wchar_t> block;
    for (const auto &entry : values)
    {
        block.insert(block.end(), entry.first.begin(), entry.first.end());
        block.push_back(L'=');
        block.insert(block.end(), entry.second.begin(), entry.second.end());
        block.push_back(L'\0');
    }
    block.push_back(L'\0');
    return block;
}

struct JsonLineResult
{
    std::string id;
    Json frame;
};

class StdioClient : public maya_agent_mcp_config::Client
{
public:
    explicit StdioClient(Server server) : server_(std::move(server)) {}
    ~StdioClient() { Shutdown(); }
    StdioClient(const StdioClient &) = delete;
    StdioClient &operator=(const StdioClient &) = delete;

    std::vector<Json> ListTools(const std::atomic_bool &cancelled) override
    {
        std::lock_guard<std::mutex> requestLock(requestMutex_);
        EnsureConnectedLocked(cancelled);
        std::vector<Json> tools;
        std::set<std::string> cursors;
        std::string cursor;
        for (int page = 0; page < MaxToolPages; ++page)
        {
            Json params = Json::object();
            if (!cursor.empty()) params["cursor"] = cursor;
            const Json response = RequestLocked("tools/list", std::move(params), ListTimeoutMs, cancelled);
            const auto result = CheckResult(response, "tools/list");
            if (!result.contains("tools") || !result["tools"].is_array())
                throw std::runtime_error("MCP connector '" + server_.id + "' returned an invalid tools/list result.");
            for (const auto &tool : result["tools"])
            {
                if (tools.size() >= MaxListedTools)
                    throw std::runtime_error("MCP connector '" + server_.id + "' exceeded the 128-tool catalog limit.");
                tools.push_back(tool);
            }
            cursor = result.contains("nextCursor") && result["nextCursor"].is_string()
                ? result["nextCursor"].get<std::string>() : std::string();
            if (cursor.empty()) return tools;
            if (cursor.size() > 1024 || !cursors.insert(cursor).second)
                throw std::runtime_error("MCP connector '" + server_.id + "' returned an invalid or repeated pagination cursor.");
        }
        throw std::runtime_error("MCP connector '" + server_.id + "' exceeded the 8-page tools/list limit.");
    }

    Json CallTool(const std::string &name, const Json &arguments, const std::atomic_bool &cancelled) override
    {
        if (name.empty() || name.size() > 256 || name.find('\0') != std::string::npos ||
            !arguments.is_object() || arguments.dump().size() > 24 * 1024)
            throw std::runtime_error("MCP tool name or arguments exceed Maya Agent's safety limits.");
        std::lock_guard<std::mutex> requestLock(requestMutex_);
        EnsureConnectedLocked(cancelled);
        const auto response = RequestLocked("tools/call", Json{{"name", name}, {"arguments", arguments}}, ToolTimeoutMs, cancelled);
        const auto result = CheckResult(response, "tools/call");
        if (result.contains("resultType") && result["resultType"].is_string() &&
            result["resultType"] != "complete")
            throw std::runtime_error("MCP connector '" + server_.id + "' requested an interactive protocol round trip that Maya Agent does not support yet.");
        return response;
    }

    void Shutdown() noexcept override
    {
        std::lock_guard<std::mutex> requestLock(requestMutex_);
        StopLocked();
    }

    const Json &Configuration() const noexcept override { return server_.normalized; }

private:
    enum class Protocol { unknown, modern, legacy };

    std::string NextId()
    {
        static std::atomic<std::uint64_t> sequence{1};
        return "mcp-" + std::to_string(GetCurrentProcessId()) + "-" +
               std::to_string(sequence.fetch_add(1, std::memory_order_relaxed));
    }

    static bool IsModernProtocol(const std::string &version)
    {
        return version == maya_agent_mcp_config::ProtocolLatest;
    }

    static std::vector<std::string> SupportedVersions(const Json &response)
    {
        std::vector<std::string> result;
        const Json *source = nullptr;
        if (response.contains("result") && response["result"].is_object() &&
            response["result"].contains("supportedVersions"))
            source = &response["result"]["supportedVersions"];
        else if (response.contains("error") && response["error"].is_object() &&
                 response["error"].contains("data") && response["error"]["data"].is_object() &&
                 response["error"]["data"].contains("supported"))
            source = &response["error"]["data"]["supported"];
        if (!source || !source->is_array()) return result;
        for (const auto &item : *source)
            if (item.is_string()) result.push_back(item.get<std::string>());
        return result;
    }

    static std::string PreferredSupportedVersion(const std::vector<std::string> &supported)
    {
        const std::string modern = maya_agent_mcp_config::ProtocolLatest;
        if (std::find(supported.begin(), supported.end(), modern) != supported.end()) return modern;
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
        if (process_.hProcess && WaitForSingleObject(process_.hProcess, 0) == WAIT_TIMEOUT && protocol_ != Protocol::unknown)
        {
            std::lock_guard<std::mutex> queueLock(queueMutex_);
            if (!readerClosed_ && readerFailure_.empty()) return;
        }
        if (process_.hProcess) StopLocked();
        StartLocked();

        protocolVersion_ = maya_agent_mcp_config::ProtocolLatest;
        Json discoverResponse;
        bool discovered = false;
        try
        {
            Json params = Json{{"_meta", ModernMeta()}};
            discoverResponse = RequestRawLocked("server/discover", std::move(params), DiscoverTimeoutMs, cancelled, true, false);
            discovered = true;
        }
        catch (const std::exception &)
        {
            if (cancelled.load()) throw;
        }

        if (discovered && !discoverResponse.contains("error"))
        {
            const auto versions = SupportedVersions(discoverResponse);
            const auto selected = PreferredSupportedVersion(versions);
            if (selected.empty()) throw std::runtime_error("MCP connector '" + server_.id + "' did not advertise a supported protocol version.");
            if (IsModernProtocol(selected))
            {
                protocolVersion_ = selected;
                protocol_ = Protocol::modern;
                return;
            }
            InitializeLegacyLocked(selected, cancelled);
            return;
        }
        if (discovered && discoverResponse.contains("error") &&
            discoverResponse["error"].is_object() && discoverResponse["error"].value("code", 0) == -32022)
        {
            const auto selected = PreferredSupportedVersion(SupportedVersions(discoverResponse));
            if (selected.empty()) throw std::runtime_error("MCP connector '" + server_.id + "' rejected Maya's protocol version and listed no compatible version.");
            if (IsModernProtocol(selected))
            {
                protocolVersion_ = selected;
                protocol_ = Protocol::modern;
                return;
            }
            InitializeLegacyLocked(selected, cancelled);
            return;
        }
        InitializeLegacyLocked(maya_agent_mcp_config::LegacyProtocols[0], cancelled);
    }

    void InitializeLegacyLocked(const std::string &requestedVersion, const std::atomic_bool &cancelled)
    {
        std::vector<std::string> attempts{requestedVersion};
        for (const auto *candidate : maya_agent_mcp_config::LegacyProtocols)
            if (std::find(attempts.begin(), attempts.end(), candidate) == attempts.end()) attempts.push_back(candidate);
        std::string lastError;
        for (const auto &version : attempts)
        {
            if (cancelled.load()) throw std::runtime_error("MCP initialization cancelled by the user.");
            Json response;
            try
            {
                response = RequestRawLocked("initialize",
                    Json{{"protocolVersion", version}, {"capabilities", {{"tools", {{"listChanged", false}}}}},
                         {"clientInfo", {{"name", "Maya Win-Manager"}, {"version", "0.0.7-dev"}}}},
                    8000, cancelled, false, false);
            }
            catch (const std::exception &e)
            {
                lastError = e.what();
                continue;
            }
            if (response.contains("error"))
            {
                lastError = response["error"].value("message", std::string("MCP initialize was rejected."));
                continue;
            }
            if (!response.contains("result") || !response["result"].is_object())
            {
                lastError = "MCP initialize returned an invalid result.";
                continue;
            }
            const auto negotiated = response["result"].value("protocolVersion", version);
            const bool knownLegacy = std::find(std::begin(maya_agent_mcp_config::LegacyProtocols),
                std::end(maya_agent_mcp_config::LegacyProtocols), negotiated) !=
                std::end(maya_agent_mcp_config::LegacyProtocols);
            if (!knownLegacy)
            {
                lastError = "MCP initialize selected an unsupported protocol version.";
                continue;
            }
            protocolVersion_ = negotiated;
            protocol_ = Protocol::legacy;
            SendNotificationLocked("notifications/initialized", Json::object());
            return;
        }
        throw std::runtime_error("MCP connector '" + server_.id + "' could not negotiate MCP stdio (" + lastError + ").");
    }

    Json RequestLocked(const std::string &method, Json params, DWORD timeoutMs, const std::atomic_bool &cancelled)
    {
        const bool modern = protocol_ == Protocol::modern;
        if (modern)
        {
            if (!params.is_object()) params = Json::object();
            params["_meta"] = ModernMeta();
        }
        const auto response = RequestRawLocked(method, std::move(params), timeoutMs, cancelled, modern);
        if (response.contains("error"))
        {
            const auto code = response["error"].is_object() ? response["error"].value("code", 0) : 0;
            const auto versions = SupportedVersions(response);
            if (code == -32022 && modern)
                throw std::runtime_error("MCP connector '" + server_.id + "' changed its supported protocol versions; reconnect the tool and try again.");
            if (!response["error"].is_object())
                throw std::runtime_error("MCP connector '" + server_.id + "' returned an invalid JSON-RPC error.");
            (void)versions;
        }
        return response;
    }

    Json RequestRawLocked(const std::string &method, Json params, DWORD timeoutMs,
                          const std::atomic_bool &cancelled, bool modern, bool terminateOnTimeout = true)
    {
        if (!params.is_object()) params = Json::object();
        const std::string id = NextId();
        Json request{{"jsonrpc", "2.0"}, {"id", id}, {"method", method}, {"params", std::move(params)}};
        if (modern) request["params"]["_meta"] = ModernMeta();
        SendLineLocked(request.dump(-1, ' ', false, Json::error_handler_t::replace));
        return WaitResponseLocked(id, timeoutMs, cancelled, terminateOnTimeout);
    }

    void SendNotificationLocked(const std::string &method, Json params)
    {
        Json notification{{"jsonrpc", "2.0"}, {"method", method}};
        if (!params.empty()) notification["params"] = std::move(params);
        SendLineLocked(notification.dump(-1, ' ', false, Json::error_handler_t::replace));
    }

    Json WaitResponseLocked(const std::string &expectedId, DWORD timeoutMs,
                            const std::atomic_bool &cancelled, bool terminateOnTimeout)
    {
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeoutMs);
        while (std::chrono::steady_clock::now() < deadline)
        {
            if (cancelled.load())
            {
                try { SendNotificationLocked("notifications/cancelled", Json{{"requestId", expectedId}, {"reason", "Cancelled by user."}}); }
                catch (...) {}
                if (terminateOnTimeout) StopLocked();
                throw std::runtime_error("MCP request cancelled by the user.");
            }
            Json message;
            bool haveMessage = false;
            {
                std::unique_lock<std::mutex> lock(queueMutex_);
                queueReady_.wait_for(lock, std::chrono::milliseconds(50), [&] {
                    return !incoming_.empty() || readerClosed_ || !readerFailure_.empty();
                });
                if (!incoming_.empty())
                {
                    message = std::move(incoming_.front());
                    incoming_.pop_front();
                    haveMessage = true;
                }
                else if (readerClosed_ || !readerFailure_.empty())
                {
                    const auto failure = readerFailure_.empty() ? "MCP server closed stdout unexpectedly." : readerFailure_;
                    throw std::runtime_error("MCP connector '" + server_.id + "': " + failure);
                }
            }
            if (!haveMessage) continue;
            if (message.is_object() && message.contains("id") && message["id"].is_string() &&
                message["id"].get<std::string>() == expectedId)
                return message;
            if (message.is_object() && message.contains("method") && message["method"].is_string() &&
                message.contains("id"))
            {
                Json error{{"jsonrpc", "2.0"}, {"id", message["id"]},
                           {"error", {{"code", -32601}, {"message", "Maya Agent does not support server-initiated MCP requests."}}}};
                SendLineLocked(error.dump());
            }
        }
        if (terminateOnTimeout)
        {
            try { SendNotificationLocked("notifications/cancelled", Json{{"requestId", expectedId}, {"reason", "MCP request timed out."}}); }
            catch (...) {}
            StopLocked();
        }
        throw std::runtime_error("MCP connector '" + server_.id + "' timed out while handling a request.");
    }

    static Json CheckResult(const Json &response, const char *method)
    {
        if (!response.is_object() || response.value("jsonrpc", std::string()) != "2.0")
            throw std::runtime_error(std::string("MCP ") + method + " returned a malformed JSON-RPC response.");
        if (response.contains("error") && response["error"].is_object())
        {
            const auto message = response["error"].value("message", std::string("unspecified MCP error"));
            throw std::runtime_error(std::string("MCP ") + method + " failed: " + message);
        }
        if (!response.contains("result") || !response["result"].is_object())
            throw std::runtime_error(std::string("MCP ") + method + " returned no result object.");
        const auto &result = response["result"];
        if (result.contains("resultType") && result["resultType"].is_string() && result["resultType"] != "complete")
            throw std::runtime_error(std::string("MCP ") + method + " returned an unsupported interactive result.");
        return result;
    }

    void StartLocked()
    {
        SECURITY_ATTRIBUTES inheritable{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
        HANDLE childStdout = INVALID_HANDLE_VALUE, stdoutRead = INVALID_HANDLE_VALUE;
        HANDLE stdinRead = INVALID_HANDLE_VALUE, childStdin = INVALID_HANDLE_VALUE;
        HANDLE nullStderr = INVALID_HANDLE_VALUE;
        const auto closeLocal = [&] {
            for (HANDLE *handle : {&childStdout, &stdoutRead, &stdinRead, &childStdin, &nullStderr})
                if (*handle != INVALID_HANDLE_VALUE) { CloseHandle(*handle); *handle = INVALID_HANDLE_VALUE; }
        };
        if (!CreatePipe(&stdoutRead, &childStdout, &inheritable, 0) ||
            !SetHandleInformation(stdoutRead, HANDLE_FLAG_INHERIT, 0) ||
            !CreatePipe(&stdinRead, &childStdin, &inheritable, 0) ||
            !SetHandleInformation(childStdin, HANDLE_FLAG_INHERIT, 0))
        {
            closeLocal();
            throw std::runtime_error("Windows could not create private pipes for MCP connector '" + server_.id + "'.");
        }
        nullStderr = CreateFileW(L"NUL", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
            &inheritable, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (nullStderr == INVALID_HANDLE_VALUE)
        {
            closeLocal();
            throw std::runtime_error("Windows could not isolate MCP server stderr.");
        }

        SIZE_T attributeBytes = 0;
        InitializeProcThreadAttributeList(nullptr, 1, 0, &attributeBytes);
        std::vector<unsigned char> attributeStorage(attributeBytes);
        auto attributes = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(attributeStorage.data());
        if (!InitializeProcThreadAttributeList(attributes, 1, 0, &attributeBytes))
        {
            closeLocal();
            throw std::runtime_error("Windows could not prepare a restricted MCP process handle list.");
        }
        HANDLE inheritedHandles[] = {stdinRead, childStdout, nullStderr};
        const bool attributesReady = UpdateProcThreadAttribute(attributes, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
            inheritedHandles, sizeof(inheritedHandles), nullptr, nullptr) != FALSE;
        STARTUPINFOEXW startup{};
        startup.StartupInfo.cb = sizeof(startup);
        startup.StartupInfo.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
        startup.StartupInfo.wShowWindow = SW_HIDE;
        startup.StartupInfo.hStdInput = stdinRead;
        startup.StartupInfo.hStdOutput = childStdout;
        startup.StartupInfo.hStdError = nullStderr;

        std::wstring commandLine = QuoteWindowsArgument(server_.command.wstring());
        for (const auto &arg : server_.args) { commandLine.push_back(L' '); commandLine += QuoteWindowsArgument(arg); }
        std::vector<wchar_t> mutableCommand(commandLine.begin(), commandLine.end());
        mutableCommand.push_back(L'\0');
        auto environment = BuildEnvironmentBlock(server_);
        struct WipeEnvironment
        {
            std::vector<wchar_t> &value;
            ~WipeEnvironment() { if (!value.empty()) SecureZeroMemory(value.data(), value.size() * sizeof(wchar_t)); }
        } wipeEnvironment{environment};
        PROCESS_INFORMATION process{};
        const BOOL started = attributesReady && CreateProcessW(server_.command.c_str(), mutableCommand.data(),
            nullptr, nullptr, TRUE, CREATE_NO_WINDOW | EXTENDED_STARTUPINFO_PRESENT | CREATE_UNICODE_ENVIRONMENT,
            environment.data(), server_.cwd.c_str(), &startup.StartupInfo, &process);
        DeleteProcThreadAttributeList(attributes);
        if (!started)
        {
            const auto error = GetLastError();
            closeLocal();
            throw std::runtime_error("Windows could not start MCP connector '" + server_.id +
                                     "' (CreateProcess error " + std::to_string(error) + ").");
        }
        if (stdinRead != INVALID_HANDLE_VALUE) { CloseHandle(stdinRead); stdinRead = INVALID_HANDLE_VALUE; }
        if (childStdout != INVALID_HANDLE_VALUE) { CloseHandle(childStdout); childStdout = INVALID_HANDLE_VALUE; }
        if (nullStderr != INVALID_HANDLE_VALUE) { CloseHandle(nullStderr); nullStderr = INVALID_HANDLE_VALUE; }

        HANDLE job = CreateJobObjectW(nullptr, nullptr);
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
        limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        if (!job || !SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits, sizeof(limits)) ||
            !AssignProcessToJobObject(job, process.hProcess))
        {
            const auto error = GetLastError();
            if (job) CloseHandle(job);
            TerminateProcess(process.hProcess, 0x4D43);
            WaitForSingleObject(process.hProcess, 2000);
            CloseHandle(process.hThread);
            CloseHandle(process.hProcess);
            closeLocal();
            throw std::runtime_error("Maya Agent could not contain MCP connector '" + server_.id +
                                     "' in a private Windows job (error " + std::to_string(error) + ").");
        }
        process_ = process;
        job_ = job;
        input_ = childStdin;
        output_ = stdoutRead;
        childStdin = stdoutRead = INVALID_HANDLE_VALUE;
        protocol_ = Protocol::unknown;
        readerClosed_ = false;
        readerFailure_.clear();
        incoming_.clear();
        try { reader_ = std::thread([this] { ReadLoop(); }); }
        catch (...)
        {
            StopLocked();
            throw std::runtime_error("Maya Agent could not start the MCP response reader.");
        }
    }

    void SendLineLocked(const std::string &line)
    {
        if (line.empty() || line.size() > MaxFrameBytes)
            throw std::runtime_error("Maya Agent MCP request exceeded the 8 MiB frame limit.");
        std::string wire = line;
        wire.push_back('\n');
        std::lock_guard<std::mutex> lock(writeMutex_);
        std::size_t offset = 0;
        while (offset < wire.size())
        {
            DWORD written = 0;
            const DWORD count = static_cast<DWORD>(std::min<std::size_t>(wire.size() - offset, 64 * 1024));
            if (!WriteFile(input_, wire.data() + offset, count, &written, nullptr) || !written)
                throw std::runtime_error("MCP connector '" + server_.id + "' closed its input pipe.");
            offset += written;
        }
    }

    void ReadLoop() noexcept
    {
        std::string pending;
        std::array<char, 8192> buffer{};
        for (;;)
        {
            DWORD received = 0;
            if (!ReadFile(output_, buffer.data(), static_cast<DWORD>(buffer.size()), &received, nullptr) || received == 0)
                break;
            for (DWORD i = 0; i < received; ++i)
            {
                const char ch = buffer[i];
                if (ch == '\n')
                {
                    if (!pending.empty() && pending.back() == '\r') pending.pop_back();
                    if (!pending.empty())
                    {
                        auto parsed = Json::parse(pending, nullptr, false);
                        if (parsed.is_discarded() || !parsed.is_object() || parsed.value("jsonrpc", std::string()) != "2.0")
                        {
                            SetReaderFailure("MCP server wrote a non-JSON-RPC line to stdout.");
                            pending.clear();
                            goto done;
                        }
                        {
                            std::lock_guard<std::mutex> lock(queueMutex_);
                            if (incoming_.size() >= MaxQueuedFrames)
                            {
                                readerFailure_ = "MCP server flooded the response pipe.";
                                pending.clear();
                                queueReady_.notify_all();
                                goto done;
                            }
                            incoming_.push_back(std::move(parsed));
                        }
                        queueReady_.notify_all();
                    }
                    pending.clear();
                }
                else
                {
                    if (pending.size() >= MaxFrameBytes)
                    {
                        SetReaderFailure("MCP server exceeded the 8 MiB frame limit.");
                        goto done;
                    }
                    pending.push_back(ch);
                }
            }
        }
    done:
        {
            std::lock_guard<std::mutex> lock(queueMutex_);
            readerClosed_ = true;
        }
        queueReady_.notify_all();
    }

    void SetReaderFailure(const char *failure) noexcept
    {
        std::lock_guard<std::mutex> lock(queueMutex_);
        readerFailure_ = failure;
        queueReady_.notify_all();
    }

    void StopLocked() noexcept
    {
        protocol_ = Protocol::unknown;
        if (input_ != INVALID_HANDLE_VALUE) { CloseHandle(input_); input_ = INVALID_HANDLE_VALUE; }
        if (process_.hProcess && WaitForSingleObject(process_.hProcess, 1000) == WAIT_TIMEOUT)
        {
            if (job_) TerminateJobObject(job_, 0x4D43);
            else TerminateProcess(process_.hProcess, 0x4D43);
            WaitForSingleObject(process_.hProcess, 2000);
        }
        // Closing the kill-on-close job also ends any child process that kept stdout open.
        if (job_) { CloseHandle(job_); job_ = nullptr; }
        if (reader_.joinable())
        {
            CancelSynchronousIo(reader_.native_handle());
            reader_.join();
        }
        if (output_ != INVALID_HANDLE_VALUE) { CloseHandle(output_); output_ = INVALID_HANDLE_VALUE; }
        if (process_.hThread) { CloseHandle(process_.hThread); process_.hThread = nullptr; }
        if (process_.hProcess) { CloseHandle(process_.hProcess); process_.hProcess = nullptr; }
        process_.dwProcessId = process_.dwThreadId = 0;
        {
            std::lock_guard<std::mutex> lock(queueMutex_);
            incoming_.clear();
            readerClosed_ = true;
            readerFailure_.clear();
        }
        queueReady_.notify_all();
    }

    Server server_;
    PROCESS_INFORMATION process_{};
    HANDLE input_ = INVALID_HANDLE_VALUE;
    HANDLE output_ = INVALID_HANDLE_VALUE;
    HANDLE job_ = nullptr;
    std::thread reader_;
    std::mutex requestMutex_;
    std::mutex writeMutex_;
    std::mutex queueMutex_;
    std::condition_variable queueReady_;
    std::deque<Json> incoming_;
    bool readerClosed_ = true;
    std::string readerFailure_;
    Protocol protocol_ = Protocol::unknown;
    std::string protocolVersion_;
};

class Pool
{
public:
    void Configure(const Json &settings)
    {
        const auto normalized = maya_agent_mcp_config::NormalizeServerSettings(settings);
        std::map<std::string, std::string> retained;
        for (const auto &item : normalized)
            if (item.value("enabled", false)) retained[item["id"].get<std::string>()] = item.dump();

        std::vector<std::shared_ptr<maya_agent_mcp_config::Client>> retired;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            for (auto it = clients_.begin(); it != clients_.end();)
            {
                const auto keep = retained.find(it->first);
                if (keep == retained.end() || keep->second != it->second->Configuration().dump())
                {
                    retired.push_back(std::move(it->second));
                    it = clients_.erase(it);
                }
                else ++it;
            }
        }
        for (const auto &client : retired) client->Shutdown();
    }

    std::vector<std::pair<std::string, Json>> ListEnabledTools(const Json &settings,
                                                               const std::atomic_bool &cancelled,
                                                               std::vector<std::string> *warnings = nullptr)
    {
        const auto normalized = maya_agent_mcp_config::NormalizeServerSettings(settings);
        std::vector<std::pair<std::string, Json>> result;
        for (const auto &item : normalized)
        {
            if (!item.value("enabled", false) || cancelled.load()) continue;
            Server server;
            std::string failure;
            if (!ParseServer(item, server, &failure))
            {
                if (warnings) warnings->push_back(failure);
                continue;
            }
            try
            {
                const auto client = GetClient(server);
                for (auto &tool : client->ListTools(cancelled)) result.emplace_back(server.id, std::move(tool));
            }
            catch (const std::exception &e)
            {
                if (warnings) warnings->push_back(e.what());
            }
        }
        return result;
    }

    Json CallTool(const std::string &serverId, const std::string &name, const Json &arguments,
                  const std::atomic_bool &cancelled)
    {
        std::shared_ptr<maya_agent_mcp_config::Client> client;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            const auto found = clients_.find(serverId);
            if (found != clients_.end()) client = found->second;
        }
        if (!client) throw std::runtime_error("MCP connector '" + serverId + "' is no longer enabled.");
        return client->CallTool(name, arguments, cancelled);
    }

    ~Pool()
    {
        std::vector<std::shared_ptr<maya_agent_mcp_config::Client>> clients;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            for (auto &entry : clients_) clients.push_back(std::move(entry.second));
            clients_.clear();
        }
        for (const auto &client : clients) client->Shutdown();
    }

private:
    std::shared_ptr<maya_agent_mcp_config::Client> GetClient(const Server &server)
    {
        const auto normalized = server.normalized.dump();
        std::lock_guard<std::mutex> lock(mutex_);
        const auto found = clients_.find(server.id);
        if (found != clients_.end())
        {
            if (found->second->Configuration().dump() == normalized) return found->second;
            found->second->Shutdown();
            clients_.erase(found);
        }
        std::shared_ptr<maya_agent_mcp_config::Client> client;
        if (server.transport == "streamable-http")
            client = std::make_shared<StreamableHttpClient>(server.id, server.normalized);
        else
            client = std::make_shared<StdioClient>(server);
        clients_[server.id] = client;
        return client;
    }

    std::mutex mutex_;
    std::map<std::string, std::shared_ptr<maya_agent_mcp_config::Client>> clients_;
};

} // namespace maya_agent_mcp_stdio
