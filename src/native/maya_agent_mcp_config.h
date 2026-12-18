#pragma once

#include "http.h"
#include "secure_text.h"
#include <algorithm>
#include <atomic>
#include <cwctype>
#include <filesystem>
#include <set>
#include <string>
#include <vector>
#include <windows.h>
#include <wincred.h>

namespace maya_agent_mcp_config
{
namespace fs = std::filesystem;
inline std::string PathUtf8(const fs::path &path)
{
    const auto &wide = path.native();
    if (wide.empty()) return {};
    const int needed = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wide.data(),
                                            static_cast<int>(wide.size()), nullptr, 0, nullptr, nullptr);
    if (needed <= 0) throw std::runtime_error("MCP path could not be encoded as UTF-8.");
    std::string utf8(static_cast<std::size_t>(needed), '\0');
    if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wide.data(),
                            static_cast<int>(wide.size()), utf8.data(), needed, nullptr, nullptr) != needed)
        throw std::runtime_error("MCP path could not be encoded as UTF-8.");
    return utf8;
}

constexpr std::size_t MaxServers = 24;
constexpr std::size_t MaxArguments = 32;
constexpr std::size_t MaxArgumentBytes = 2048;
constexpr std::size_t MaxEnvironmentEntries = 32;
constexpr std::size_t MaxEnvironmentValueChars = 1200;
constexpr std::size_t MaxHttpHeaders = 16;
constexpr std::size_t MaxHttpHeaderNameChars = 64;
constexpr std::size_t MaxManifestBytes = 256 * 1024;
constexpr std::size_t MaxCredentialTargetChars = 256;
inline constexpr char ProtocolLatest[] = "2026-07-28";
inline constexpr char LegacyProtocols[][11] = {"2025-11-25", "2025-06-18", "2025-03-26", "2024-11-05"};

class Client
{
public:
    virtual ~Client() = default;
    virtual std::vector<Json> ListTools(const std::atomic_bool &cancelled) = 0;
    virtual Json CallTool(const std::string &name, const Json &arguments, const std::atomic_bool &cancelled) = 0;
    virtual void Shutdown() noexcept = 0;
    virtual const Json &Configuration() const noexcept = 0;
};

struct ImportedSecret
{
    std::wstring target;
    std::wstring value;
    ImportedSecret() = default;
    ImportedSecret(std::wstring t, std::wstring v) : target(std::move(t)), value(std::move(v)) {}
    ImportedSecret(const ImportedSecret &) = delete;
    ImportedSecret &operator=(const ImportedSecret &) = delete;
    ImportedSecret(ImportedSecret &&other) noexcept : target(std::move(other.target)), value(std::move(other.value)) {}
    ImportedSecret &operator=(ImportedSecret &&other) noexcept
    {
        if (this != &other)
        {
            if (!value.empty()) SecureZeroMemory(value.data(), value.size() * sizeof(wchar_t));
            target = std::move(other.target);
            value = std::move(other.value);
        }
        return *this;
    }
    ~ImportedSecret()
    {
        if (!value.empty()) SecureZeroMemory(value.data(), value.size() * sizeof(wchar_t));
    }
};

struct ImportPlan
{
    Json servers = Json::array();
    std::vector<ImportedSecret> secrets;
    std::vector<std::string> ids;
};

inline bool ValidServerId(const std::string &id)
{
    if (id.empty() || id.size() > 16) return false;
    return std::all_of(id.begin(), id.end(), [](unsigned char ch) {
        return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
               (ch >= '0' && ch <= '9') || ch == '_' || ch == '-';
    });
}

inline std::string NormalizeServerId(std::string id)
{
    if (!ValidServerId(id)) return {};
    std::transform(id.begin(), id.end(), id.begin(), [](unsigned char ch) {
        return static_cast<char>((ch >= 'A' && ch <= 'Z') ? ch - 'A' + 'a' : ch);
    });
    return id;
}

inline bool ValidEnvironmentName(const std::string &name)
{
    if (name.empty() || name.size() > 64) return false;
    const auto first = static_cast<unsigned char>(name.front());
    if (!((first >= 'A' && first <= 'Z') || (first >= 'a' && first <= 'z') || first == '_')) return false;
    return std::all_of(name.begin() + 1, name.end(), [](unsigned char ch) {
        return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
               (ch >= '0' && ch <= '9') || ch == '_';
    });
}

inline std::string UpperAscii(std::string value)
{
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
        return static_cast<char>((ch >= 'a' && ch <= 'z') ? ch - 'a' + 'A' : ch);
    });
    return value;
}

inline bool ReservedEnvironmentName(const std::string &name)
{
    static const std::set<std::string> reserved = {
        "APPDATA", "COMSPEC", "HOMEDRIVE", "HOMEPATH", "LOCALAPPDATA", "PATH", "PATHEXT",
        "PROGRAMDATA", "SYSTEMROOT", "TEMP", "TMP", "USERPROFILE", "WINDIR"
    };
    return reserved.find(UpperAscii(name)) != reserved.end();
}

inline std::wstring CredentialTarget(const std::string &serverId, const std::string &environmentName)
{
    return L"MayaXS.WinManager.MCP." + Wide(serverId) + L"." + Wide(environmentName);
}

inline bool WriteCredential(const std::wstring &target, const std::wstring &value)
{
    if (target.empty() || target.size() > MaxCredentialTargetChars || value.empty() ||
        value.size() * sizeof(wchar_t) > CRED_MAX_CREDENTIAL_BLOB_SIZE ||
        value.find(L'\0') != std::wstring::npos || value.find_first_of(L"\r\n") != std::wstring::npos)
        return false;
    CREDENTIALW credential{};
    credential.Type = CRED_TYPE_GENERIC;
    credential.TargetName = const_cast<LPWSTR>(target.c_str());
    credential.Persist = CRED_PERSIST_LOCAL_MACHINE;
    credential.UserName = const_cast<LPWSTR>(L"Maya Win-Manager MCP connector");
    credential.CredentialBlob = reinterpret_cast<LPBYTE>(const_cast<wchar_t *>(value.data()));
    credential.CredentialBlobSize = static_cast<DWORD>(value.size() * sizeof(wchar_t));
    return CredWriteW(&credential, 0) != FALSE;
}

inline bool ReadCredential(const std::wstring &target, std::wstring &value)
{
    value.clear();
    PCREDENTIALW credential = nullptr;
    if (!CredReadW(target.c_str(), CRED_TYPE_GENERIC, 0, &credential)) return false;
    bool valid = false;
    try
    {
        if (credential->CredentialBlob && credential->CredentialBlobSize &&
            credential->CredentialBlobSize <= CRED_MAX_CREDENTIAL_BLOB_SIZE &&
            credential->CredentialBlobSize % sizeof(wchar_t) == 0)
        {
            value.assign(reinterpret_cast<const wchar_t *>(credential->CredentialBlob),
                         credential->CredentialBlobSize / sizeof(wchar_t));
            valid = value.size() <= MaxEnvironmentValueChars &&
                    value.find(L'\0') == std::wstring::npos &&
                    value.find_first_of(L"\r\n") == std::wstring::npos;
        }
    }
    catch (...)
    {
        SecureZeroMemory(credential->CredentialBlob, credential->CredentialBlobSize);
        CredFree(credential);
        if (!value.empty()) SecureZeroMemory(value.data(), value.size() * sizeof(wchar_t));
        throw;
    }
    if (credential->CredentialBlob && credential->CredentialBlobSize)
        SecureZeroMemory(credential->CredentialBlob, credential->CredentialBlobSize);
    CredFree(credential);
    if (!valid && !value.empty())
    {
        SecureZeroMemory(value.data(), value.size() * sizeof(wchar_t));
        value.clear();
    }
    return valid;
}

inline bool ValidHttpHeaderName(const std::string &name)
{
    if (name.empty() || name.size() > MaxHttpHeaderNameChars) return false;
    static const std::string punctuation = "!#$%&'*+-.^_`|~";
    return std::all_of(name.begin(), name.end(), [&](unsigned char ch) {
        return (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
               (ch >= '0' && ch <= '9') || punctuation.find(static_cast<char>(ch)) != std::string::npos;
    });
}

inline bool ValidHttpHeaderValue(const std::string &value)
{
    if (value.empty() || value.size() > MaxEnvironmentValueChars ||
        value.front() == ' ' || value.front() == '\t' || value.back() == ' ' || value.back() == '\t') return false;
    return std::all_of(value.begin(), value.end(), [](unsigned char ch) {
        return ch == '\t' || (ch >= 0x20 && ch <= 0x7e);
    });
}

inline std::wstring HeaderCredentialTarget(const std::string &serverId, const std::string &headerName)
{
    static constexpr wchar_t hex[] = L"0123456789ABCDEF";
    std::wstring result = L"MayaXS.WinManager.MCP." + Wide(serverId) + L".HTTP.";
    for (const auto ch : headerName)
    {
        const auto value = static_cast<unsigned char>(ch);
        result.push_back(hex[value >> 4]);
        result.push_back(hex[value & 15]);
    }
    return result;
}

inline bool ValidStreamableHttpUrl(const std::string &url)
{
    if (url.empty() || url.size() > 2048 || url.find('\0') != std::string::npos) return false;
    std::wstring wide;
    try { wide = Wide(url); } catch (...) { return false; }
    URL_COMPONENTS parts{};
    parts.dwStructSize = sizeof(parts);
    parts.dwSchemeLength = parts.dwHostNameLength = parts.dwUserNameLength =
        parts.dwPasswordLength = parts.dwUrlPathLength = parts.dwExtraInfoLength = static_cast<DWORD>(-1);
    if (!WinHttpCrackUrl(wide.c_str(), static_cast<DWORD>(wide.size()), 0, &parts) ||
        !parts.lpszHostName || !parts.dwHostNameLength || parts.dwUserNameLength || parts.dwPasswordLength)
        return false;
    const bool https = parts.nScheme == INTERNET_SCHEME_HTTPS;
    if (!https && parts.nScheme != INTERNET_SCHEME_HTTP) return false;
    std::wstring host(parts.lpszHostName, parts.dwHostNameLength);
    std::transform(host.begin(), host.end(), host.begin(), [](wchar_t ch) { return static_cast<wchar_t>(towlower(ch)); });
    const bool loopback = host == L"localhost" || host == L"127.0.0.1" || host == L"::1";
    if (!https && !loopback) return false;
    if (parts.dwExtraInfoLength)
    {
        const std::wstring extra(parts.lpszExtraInfo, parts.dwExtraInfoLength);
        if (extra.find(L'#') != std::wstring::npos || extra.find(L'?') != std::wstring::npos) return false;
    }
    return true;
}

inline bool ValidCommandPath(const fs::path &path)
{
    return path.is_absolute() && !path.extension().empty() &&
           _wcsicmp(path.extension().c_str(), L".exe") == 0;
}

inline bool ExecutableExists(const fs::path &path)
{
    std::error_code ec;
    return ValidCommandPath(path) && fs::is_regular_file(path, ec) && !ec;
}

inline bool ResolveExecutableCommand(const std::string &text, fs::path &resolved)
{
    resolved.clear();
    if (text.empty() || text.size() > 32767 || text.find('\0') != std::string::npos) return false;
    fs::path source;
    try { source = fs::path(Wide(text)); } catch (...) { return false; }
    if (source.is_absolute())
    {
        if (!ValidCommandPath(source)) return false;
        resolved = source.lexically_normal();
        return true;
    }
    if (source.has_root_name() || source.has_root_directory() || source.has_parent_path()) return false;
    const auto name = source.filename().wstring();
    if (name.empty() || name.size() > 128) return false;
    for (const auto ch : name)
        if (!((ch >= L'a' && ch <= L'z') || (ch >= L'A' && ch <= L'Z') ||
              (ch >= L'0' && ch <= L'9') || ch == L'.' || ch == L'_' || ch == L'-')) return false;
    const auto extension = source.extension().wstring();
    if (!extension.empty() && _wcsicmp(extension.c_str(), L".exe") != 0) return false;
    const DWORD pathChars = GetEnvironmentVariableW(L"PATH", nullptr, 0);
    if (!pathChars || pathChars > 32767) return false;
    std::vector<wchar_t> path(pathChars, L'\0');
    const DWORD pathLength = GetEnvironmentVariableW(L"PATH", path.data(), pathChars);
    if (!pathLength || pathLength >= pathChars) return false;
    std::vector<wchar_t> output(32768, L'\0');
    const DWORD required = SearchPathW(path.data(), name.c_str(), L".exe",
                                       static_cast<DWORD>(output.size()), output.data(), nullptr);
    if (!required || required >= output.size()) return false;
    fs::path candidate(std::wstring(output.data(), required));
    if (!ValidCommandPath(candidate)) return false;
    resolved = std::move(candidate);
    return true;
}

inline bool ValidArgument(const std::string &argument)
{
    if (argument.size() > MaxArgumentBytes || argument.find('\0') != std::string::npos) return false;
    return std::none_of(argument.begin(), argument.end(), [](unsigned char ch) { return ch < 0x20; });
}

inline bool ValidateServerObject(const Json &server, const std::string &id, Json &normalized,
                                 std::string *failure = nullptr)
{
    const auto fail = [&](const char *why) { if (failure) *failure = why; return false; };
    const auto safeId = NormalizeServerId(id);
    if (safeId.empty()) return fail("MCP server names must use up to 16 letters, numbers, underscores, or hyphens.");
    if (server.is_object() && server.contains("transport") &&
        (!server["transport"].is_string() ||
         (server["transport"].get<std::string>() != "stdio" && server["transport"].get<std::string>() != "streamable-http")))
        return fail("MCP transport must be stdio or streamable-http.");
    if (server.is_object() && server.contains("url"))
    {
        if (server.contains("transport") && server["transport"] != "streamable-http")
            return fail("An MCP URL requires the streamable-http transport.");
        if (!server["url"].is_string() || !ValidStreamableHttpUrl(server["url"].get<std::string>()))
            return fail("MCP HTTP URL must be HTTPS, or HTTP on localhost/loopback, without embedded credentials or query strings.");
        if (server.contains("command") || server.contains("args") || server.contains("cwd") || server.contains("env") || server.contains("env_names"))
            return fail("A Streamable HTTP MCP connector cannot also define a local executable or environment.");
        Json headerNames = Json::array();
        if (server.contains("headers"))
        {
            if (!server["headers"].is_object() || server["headers"].size() > MaxHttpHeaders)
                return fail("MCP HTTP headers must contain at most 16 named values.");
            std::set<std::string> seen;
            for (auto it = server["headers"].begin(); it != server["headers"].end(); ++it)
            {
                const auto lower = [](std::string s) {
                    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char ch) {
                        return static_cast<char>((ch >= 'A' && ch <= 'Z') ? ch - 'A' + 'a' : ch);
                    });
                    return s;
                };
                const auto headerLower = lower(it.key());
                static const std::set<std::string> reservedHeaders = {
                    "accept", "connection", "content-length", "content-type", "host",
                    "mcp-method", "mcp-name", "mcp-protocol-version", "mcp-session-id",
                    "transfer-encoding"
                };
                if (!ValidHttpHeaderName(it.key()) || !ValidHttpHeaderValue(it.value().is_string() ? it.value().get<std::string>() : std::string()) ||
                    reservedHeaders.find(headerLower) != reservedHeaders.end() || headerLower.rfind("mcp-param-", 0) == 0 ||
                    !seen.insert(headerLower).second)
                    return fail("MCP HTTP header names or values are invalid, duplicated, or unsafe.");
                headerNames.push_back(it.key());
            }
        }
        else if (server.contains("header_names"))
        {
            if (!server["header_names"].is_array() || server["header_names"].size() > MaxHttpHeaders)
                return fail("MCP HTTP header_names must be an array with at most 16 names.");
            std::set<std::string> seen;
            for (const auto &name : server["header_names"])
            {
                if (!name.is_string() || !ValidHttpHeaderName(name.get<std::string>()))
                    return fail("MCP HTTP header names are invalid.");
                std::string lower = name.get<std::string>();
                std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char ch) {
                    return static_cast<char>((ch >= 'A' && ch <= 'Z') ? ch - 'A' + 'a' : ch);
                });
                static const std::set<std::string> reservedHeaders = {
                    "accept", "connection", "content-length", "content-type", "host",
                    "mcp-method", "mcp-name", "mcp-protocol-version", "mcp-session-id",
                    "transfer-encoding"
                };
                if (reservedHeaders.find(lower) != reservedHeaders.end() || lower.rfind("mcp-param-", 0) == 0 ||
                    !seen.insert(lower).second)
                    return fail("MCP HTTP header names are reserved or duplicated.");
                headerNames.push_back(name);
            }
        }
        const bool enabled = server.contains("enabled") && server["enabled"].is_boolean() && server["enabled"].get<bool>();
        normalized = Json{{"id", safeId}, {"transport", "streamable-http"}, {"url", server["url"]},
                          {"header_names", std::move(headerNames)}, {"enabled", enabled}};
        if (failure) failure->clear();
        return true;
    }
    if (server.is_object() && server.contains("transport") && server["transport"] == "streamable-http")
        return fail("The streamable-http transport requires a URL.");
    if (server.is_object() && server.contains("headers"))
        return fail("MCP HTTP credential headers require a Streamable HTTP URL connector.");
    if (!server.is_object() || !server.contains("command") || !server["command"].is_string())
        return fail("Each MCP server must have an absolute executable command.");
    const auto commandText = server["command"].get<std::string>();
    if (commandText.empty() || commandText.size() > 32767 || commandText.find('\0') != std::string::npos)
        return fail("MCP server command is empty or too long.");
    fs::path command;
    if (!ResolveExecutableCommand(commandText, command))
        return fail("MCP server command must resolve to an installed .exe; batch files, scripts, and shell commands are not accepted.");

    Json args = Json::array();
    if (server.contains("args"))
    {
        if (!server["args"].is_array() || server["args"].size() > MaxArguments)
            return fail("MCP server args must be an array of at most 32 strings.");
        std::size_t total = 0;
        for (const auto &arg : server["args"])
        {
            if (!arg.is_string() || !ValidArgument(arg.get_ref<const std::string &>()))
                return fail("MCP server arguments must be short strings without control characters.");
            total += arg.get_ref<const std::string &>().size();
            if (total > 8192) return fail("MCP server arguments exceed 8 KiB in total.");
            args.push_back(arg);
        }
    }

    fs::path cwd = command.parent_path();
    if (server.contains("cwd"))
    {
        if (!server["cwd"].is_string()) return fail("MCP server cwd must be an absolute folder path.");
        const auto cwdText = server["cwd"].get<std::string>();
        if (cwdText.size() > 32767 || cwdText.find('\0') != std::string::npos)
            return fail("MCP server cwd is too long or contains a NUL byte.");
        cwd = fs::path(Wide(cwdText));
        std::error_code ec;
        if (!cwd.is_absolute()) return fail("MCP server cwd must be an absolute folder.");
    }

    Json envNames = Json::array();
    if (server.contains("env"))
    {
        if (!server["env"].is_object() || server["env"].size() > MaxEnvironmentEntries)
            return fail("MCP server env must be an object with at most 32 entries.");
        std::set<std::string> seen;
        for (auto it = server["env"].begin(); it != server["env"].end(); ++it)
        {
            if (!ValidEnvironmentName(it.key()) || ReservedEnvironmentName(it.key()) ||
                !it.value().is_string() || seen.find(UpperAscii(it.key())) != seen.end())
                return fail("MCP environment names are invalid, duplicate, reserved, or have a non-string value.");
            const auto &value = it.value().get_ref<const std::string &>();
            if (value.empty() || value.size() > MaxEnvironmentValueChars || value.find('\0') != std::string::npos ||
                value.find_first_of("\r\n") != std::string::npos)
                return fail("MCP environment values must be non-empty and at most 1,200 characters.");
            seen.insert(UpperAscii(it.key()));
            envNames.push_back(it.key());
        }
    }
    else if (server.contains("env_names"))
    {
        if (!server["env_names"].is_array() || server["env_names"].size() > MaxEnvironmentEntries)
            return fail("MCP server env_names must be an array with at most 32 entries.");
        std::set<std::string> seen;
        for (const auto &name : server["env_names"])
        {
            if (!name.is_string() || !ValidEnvironmentName(name.get_ref<const std::string &>()) ||
                ReservedEnvironmentName(name.get_ref<const std::string &>()) ||
                !seen.insert(UpperAscii(name.get<std::string>())).second)
                return fail("MCP server environment credential names are invalid or duplicated.");
            envNames.push_back(name);
        }
    }

    const bool enabled = server.contains("enabled") && server["enabled"].is_boolean() &&
                         server["enabled"].get<bool>();
    normalized = Json{{"id", safeId}, {"transport", "stdio"}, {"command", PathUtf8(command)}, {"args", std::move(args)},
                      {"cwd", PathUtf8(cwd)}, {"env_names", std::move(envNames)},
                      {"enabled", enabled}};
    if (failure) failure->clear();
    return true;
}

inline Json NormalizeServerSettings(const Json &settings)
{
    Json result = Json::array();
    if (!settings.is_array()) return result;
    std::set<std::string> ids;
    for (const auto &item : settings)
    {
        if (result.size() >= MaxServers || !item.is_object() || !item.contains("id") || !item["id"].is_string()) continue;
        const auto id = item["id"].get<std::string>();
        Json candidate;
        if (!ValidateServerObject(item, id, candidate) || ids.find(candidate["id"].get<std::string>()) != ids.end()) continue;
        ids.insert(candidate["id"].get<std::string>());
        result.push_back(std::move(candidate));
    }
    return result;
}

inline bool ParseImportManifest(const Json &document, ImportPlan &plan, std::string *failure = nullptr)
{
    const auto fail = [&](const char *why) { if (failure) *failure = why; return false; };
    if (!document.is_object() || !document.contains("mcpServers") || !document["mcpServers"].is_object())
        return fail("Choose a standard JSON file with an mcpServers object.");
    const auto &servers = document["mcpServers"];
    if (servers.empty() || servers.size() > MaxServers)
        return fail("The MCP manifest must contain 1–24 servers.");
    Json normalized = Json::array();
    std::set<std::string> ids;
    ImportPlan candidate;
    for (auto it = servers.begin(); it != servers.end(); ++it)
    {
        const auto id = NormalizeServerId(it.key());
        if (id.empty() || ids.find(id) != ids.end()) return fail("The MCP manifest has an invalid or duplicate server name.");
        Json server = it.value();
        Json safe;
        std::string detail;
        if (!ValidateServerObject(server, id, safe, &detail))
        {
            if (failure) *failure = "MCP server '" + id + "': " + detail;
            return false;
        }
        if (safe.value("transport", std::string("stdio")) == "stdio")
        {
            const auto command = fs::path(Wide(safe["command"].get<std::string>()));
            const auto cwd = fs::path(Wide(safe["cwd"].get<std::string>()));
            std::error_code ec;
            if (!ExecutableExists(command) || !fs::is_directory(cwd, ec) || ec)
            {
                if (failure) *failure = "MCP server '" + id + "' needs an installed .exe and an existing working folder.";
                return false;
            }
        }
        if (server.contains("env") && server["env"].is_object())
        {
            for (auto env = server["env"].begin(); env != server["env"].end(); ++env)
            {
                const auto target = CredentialTarget(id, env.key());
                if (target.size() > MaxCredentialTargetChars)
                    return fail("An MCP environment credential target is too long.");
                candidate.secrets.emplace_back(target, Wide(env.value().get<std::string>()));
            }
        }
        if (server.contains("headers") && server["headers"].is_object())
        {
            for (auto header = server["headers"].begin(); header != server["headers"].end(); ++header)
                candidate.secrets.emplace_back(HeaderCredentialTarget(id, header.key()), Wide(header.value().get<std::string>()));
        }
        safe["enabled"] = false;
        normalized.push_back(std::move(safe));
        candidate.ids.push_back(id);
        ids.insert(id);
    }
    candidate.servers = std::move(normalized);
    plan = std::move(candidate);
    if (failure) failure->clear();
    return true;
}

inline bool PersistImportedSecrets(ImportPlan &plan, std::string *failure = nullptr)
{
    for (const auto &entry : plan.secrets)
    {
        if (!WriteCredential(entry.target, entry.value))
        {
            if (failure) *failure = "Windows Credential Manager could not save an imported MCP secret. Imported connectors remain disabled.";
            return false;
        }
    }
    plan.secrets.clear();
    if (failure) failure->clear();
    return true;
}

inline bool ReadEnvironmentCredential(const std::string &serverId, const std::string &name,
                                      std::wstring &value)
{
    if (!ValidEnvironmentName(name) || ReservedEnvironmentName(name)) return false;
    return ReadCredential(CredentialTarget(serverId, name), value);
}

} // namespace maya_agent_mcp_config
