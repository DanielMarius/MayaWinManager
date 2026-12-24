#pragma once
#include "maya_agent_services.h"
#include "agent_workspace.h"
#include "agent_semantic.h"
#include "../authenticode.h"
#include <tlhelp32.h>
#include <sddl.h>

namespace maya_agent_host
{
namespace fs = std::filesystem;
inline std::wstring HttpCredential(const std::string &origin) { return L"MayaXS.WinManager.Agent.LocalHttp." + Wide(origin); }
inline std::wstring SshCredential(const std::string &target, int port = 22)
{
    return L"MayaXS.WinManager.Agent.SSH." + Wide(target) + (port == 22 ? L"" : L"#" + std::to_wstring(port));
}
inline bool ValidSshEndpoint(const std::string &target);
inline bool IsTool(const std::string &name)
{
    return name == "system_metrics" || name == "process_list" || name == "process_manage" || name == "local_semantic" || name == "ssh_connect" || name == "ssh_exec" || name == "http_request";
}
inline bool MutatesOrConnects(const std::string &name) { return name == "ssh_connect" || name == "ssh_exec" || name == "http_request" || name == "process_manage" || name == "local_semantic"; }
inline Json ToolSchemas()
{
    Json result = Json::array();
    const auto add = [&](const char *name, const char *description, Json props, Json required) {
        result.push_back(Json{{"type", "function"}, {"function", {{"name", name}, {"description", description},
            {"parameters", {{"type", "object"}, {"properties", props}, {"required", required}, {"additionalProperties", false}}}}}});
    };
    add("system_metrics", "Read Windows RAM, CPU, disk and available NVIDIA GPU metrics. No process changes.", Json::object(), Json::array());
    add("process_list", "List running Windows process names and IDs, optionally filtered by name. This is read-only.",
        Json{{"name", {{"type", "string"}, {"maxLength", 128}}}}, Json::array());
    add("process_manage", "Start, stop or restart only the verified Maya runtime through Win-Manager. Always requires explicit approval; this can interrupt active chats.",
        Json{{"action", {{"type", "string"}, {"enum", Json::array({"start", "stop", "restart"})}}}}, Json::array({"action"}));
    add("local_semantic", "Index selected workspace text or search its encrypted index using a configured local API's /v1/embeddings endpoint. Requires approval and a local embedding model.",
        Json{{"action", {{"type", "string"}, {"enum", Json::array({"index", "search"})}}},
             {"paths", {{"type", "array"}, {"minItems", 1}, {"maxItems", 20}, {"items", {{"type", "string"}, {"maxLength", 512}}}}},
             {"query", {{"type", "string"}, {"minLength", 1}, {"maxLength", 1000}}}}, Json::array({"action"}));
    add("ssh_connect", "Set up passwordless SSH to a user@hostname or user@IP. Detect the remote OS, create a dedicated local key, install its public key and verify login. The Manager securely prompts for a password if none is saved. First use pins the host key.",
        Json{{"target", {{"type", "string"}, {"maxLength", 220}}}, {"port", {{"type", "integer"}, {"minimum", 1}, {"maximum", 65535}}}}, Json::array({"target"}));
    add("ssh_exec", "Run one command on a previously connected SSH host. The remote OS is detected before execution. Use PowerShell commands for Windows and POSIX commands for Linux. Set sudo true only for authorized Linux root work.",
        Json{{"target", {{"type", "string"}, {"maxLength", 220}}}, {"port", {{"type", "integer"}, {"minimum", 1}, {"maximum", 65535}}},
             {"command", {{"type", "string"}, {"minLength", 1}, {"maxLength", 4096}}}, {"sudo", {{"type", "boolean"}}}}, Json::array({"target", "command"}));
    add("http_request", "Call the configured local or LAN HTTP API. The origin is fixed in settings. GET and POST are supported. Requires approval.",
        Json{{"method", {{"type", "string"}, {"enum", Json::array({"GET", "POST"})}}},
             {"path", {{"type", "string"}, {"maxLength", 2048}}},
             {"body", {{"type", "object"}}}}, Json::array({"method", "path"}));
    return result;
}
inline bool SafeTarget(const std::string &target) { return ValidSshEndpoint(target); }
inline bool SafeDirectory(const std::string &s)
{
    return !s.empty() && s.size() <= 512 && s[0] == '/' &&
           s.find_first_of("\r\n\0", 0, 3) == std::string::npos && s.find("..") == std::string::npos;
}
inline bool SafeWindowsDirectory(const std::string &s)
{
    return s.size() >= 3 && s.size() <= 512 && ((s[0] >= 'A' && s[0] <= 'Z') || (s[0] >= 'a' && s[0] <= 'z')) &&
           s[1] == ':' && (s[2] == '\\' || s[2] == '/') &&
           s.find_first_of("\r\n\0\"", 0, 4) == std::string::npos && s.find("..") == std::string::npos;
}
inline std::string PowerShellEncoded(const std::string &command, const std::string &directory)
{
    std::wstring dir = Wide(directory), escaped;
    for (wchar_t c : dir) { escaped += c; if (c == L'\'') escaped += c; }
    const auto script = L"$ErrorActionPreference='Stop'; Set-Location -LiteralPath '" + escaped + L"'; " + Wide(command);
    DWORD size = 0;
    if (!CryptBinaryToStringW(reinterpret_cast<const BYTE *>(script.data()), static_cast<DWORD>(script.size() * sizeof(wchar_t)),
                              CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF, nullptr, &size))
        throw std::runtime_error("Could not encode the Windows SSH command.");
    std::wstring encoded(size, L'\0');
    if (!CryptBinaryToStringW(reinterpret_cast<const BYTE *>(script.data()), static_cast<DWORD>(script.size() * sizeof(wchar_t)),
                              CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF, encoded.data(), &size))
        throw std::runtime_error("Could not encode the Windows SSH command.");
    encoded.resize(wcslen(encoded.c_str()));
    return "powershell.exe -NoLogo -NoProfile -NonInteractive -EncodedCommand " + Utf8(encoded);
}
inline std::wstring PosixQuote(const std::string &s)
{
    std::wstring out = L"'";
    for (wchar_t c : Wide(s)) { if (c == L'\'') out += L"'\\''"; else out += c; }
    return out + L"'";
}
// Included inside maya_agent_host after the SSH quoting helpers.

inline bool ValidSshEndpoint(const std::string &target)
{
    if (target.size() > 220) return false;
    const auto at = target.find('@');
    if (at == std::string::npos || !at || at > 32 || target.find('@', at + 1) != std::string::npos) return false;
    const auto user = target.substr(0, at), host = target.substr(at + 1);
    if (user.front() == '-' || user.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-") != std::string::npos ||
        host.empty() || host.size() > 180) return false;
    std::istringstream labels(host); std::string label;
    while (std::getline(labels, label, '.')) {
        if (label.empty() || label.size() > 63 || label.front() == '-' || label.back() == '-' ||
            label.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-") != std::string::npos) return false;
    }
    return host.back() != '.';
}
inline int SshPort(const Json &args)
{
    if (!args.contains("port")) return 22;
    if (!args["port"].is_number_integer()) throw std::runtime_error("SSH port must be an integer.");
    const auto port = args["port"].get<int64_t>();
    if (port < 1 || port > 65535) throw std::runtime_error("SSH port must be between 1 and 65535.");
    return static_cast<int>(port);
}
inline std::wstring SshId(const std::string &target, int port)
{
    const auto value = target + ":" + std::to_string(port);
    BYTE digest[32]{}; DWORD size = sizeof(digest);
    if (!CryptHashCertificate2(L"SHA256", 0, nullptr, reinterpret_cast<const BYTE *>(value.data()),
                               static_cast<DWORD>(value.size()), digest, &size) || size != sizeof(digest))
        throw std::runtime_error("Could not identify the SSH profile.");
    const wchar_t hex[] = L"0123456789abcdef"; std::wstring result;
    for (BYTE b : digest) { result += hex[b >> 4]; result += hex[b & 15]; }
    return result;
}
inline void PrivateSshDirectory(const fs::path &path)
{
    HANDLE token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) throw std::runtime_error("Cannot identify the Windows user.");
    struct TokenGuard { HANDLE h; ~TokenGuard() { CloseHandle(h); } } guard{token};
    DWORD size = 0; GetTokenInformation(token, TokenUser, nullptr, 0, &size);
    std::vector<BYTE> buffer(size);
    if (!size || !GetTokenInformation(token, TokenUser, buffer.data(), size, &size))
        throw std::runtime_error("Cannot read the Windows user SID.");
    LPWSTR sid = nullptr;
    if (!ConvertSidToStringSidW(reinterpret_cast<TOKEN_USER *>(buffer.data())->User.Sid, &sid))
        throw std::runtime_error("Cannot format the Windows user SID.");
    const std::wstring sddl = L"D:P(A;OICI;FA;;;" + std::wstring(sid) + L")(A;OICI;FA;;;SY)"; LocalFree(sid);
    PSECURITY_DESCRIPTOR descriptor = nullptr;
    if (!ConvertStringSecurityDescriptorToSecurityDescriptorW(sddl.c_str(), SDDL_REVISION_1, &descriptor, nullptr))
        throw std::runtime_error("Cannot protect the SSH directory.");
    SECURITY_ATTRIBUTES security{sizeof(security), descriptor, FALSE};
    const BOOL created = CreateDirectoryW(path.c_str(), &security); const DWORD error = GetLastError(); LocalFree(descriptor);
    if (!created && error != ERROR_ALREADY_EXISTS) throw std::runtime_error("Cannot create the private SSH directory.");
    const DWORD attr = GetFileAttributesW(path.c_str());
    if (attr == INVALID_FILE_ATTRIBUTES || !(attr & FILE_ATTRIBUTE_DIRECTORY) || (attr & FILE_ATTRIBUTE_REPARSE_POINT))
        throw std::runtime_error("The SSH directory must be a real local directory.");
}
inline fs::path SshProfileDirectory(const std::string &target, int port, bool create)
{
    if (!ValidSshEndpoint(target)) throw std::runtime_error("Use an SSH user@hostname or user@IPv4 address.");
    PWSTR local = nullptr;
    if (FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData, KF_FLAG_DEFAULT, nullptr, &local)) || !local)
        throw std::runtime_error("Cannot locate Windows user data.");
    const fs::path base(local); CoTaskMemFree(local);
    // Source-tree builds keep their private profiles in the ignored local-data directory.
    // Installed builds use the per-user Windows data directory.
    fs::path keys;
    wchar_t module[32768]{}; const DWORD length = GetModuleFileNameW(nullptr, module, 32768);
    if (length && length < 32768)
    {
        auto dir = fs::path(module).parent_path();
        while (!dir.empty() && dir != dir.root_path())
        {
            if (_wcsicmp(dir.filename().c_str(), L"WinManager") == 0 &&
                GetFileAttributesW((dir / L"src" / L"native" / L"maya_agent_host_tools.h").c_str()) != INVALID_FILE_ATTRIBUTES)
            {
                if (create) PrivateSshDirectory(dir / L"local-data");
                keys = dir / L"local-data" / L"ssh-keys";
                break;
            }
            dir = dir.parent_path();
        }
    }
    if (keys.empty()) keys = maya_broker::BrokerEnsureDirectories(base, {L"MayaXS", L"WinManager"}) / L"ssh-keys";
    if (create) PrivateSshDirectory(keys);
    const auto profile = keys / SshId(target, port);
    if (create) PrivateSshDirectory(profile);
    else for (const auto &p : {keys, profile}) {
        const DWORD a = GetFileAttributesW(p.c_str());
        if (a == INVALID_FILE_ATTRIBUTES || !(a & FILE_ATTRIBUTE_DIRECTORY) || (a & FILE_ATTRIBUTE_REPARSE_POINT))
            throw std::runtime_error("No SSH key profile. Call ssh_connect with the requested host first.");
    }
    return profile;
}
inline fs::path OpenSshProgram(const wchar_t *name)
{
    wchar_t sys[MAX_PATH]{}; const auto n = GetSystemDirectoryW(sys, MAX_PATH);
    if (!n || n >= MAX_PATH) throw std::runtime_error("Windows system directory is unavailable.");
    const auto exe = fs::path(sys) / L"OpenSSH" / name; DWORD type = 0;
    if (!GetBinaryTypeW(exe.c_str(), &type)) throw std::runtime_error("Windows OpenSSH is not installed.");
    return exe;
}
inline std::map<std::wstring, std::wstring> SshAskpass(const std::string &target, int port)
{
    wchar_t module[32768]{}; const DWORD n = GetModuleFileNameW(nullptr, module, static_cast<DWORD>(std::size(module)));
    if (!n || n >= std::size(module)) throw std::runtime_error("Cannot locate the signed SSH helper.");
    const auto helper = fs::path(module).parent_path() / L"MayaManagerWorker.exe";
    if (!MayaAuthenticodeValid(helper)) throw std::runtime_error("The SSH helper is not locally signed and trusted.");
    return {{L"SSH_ASKPASS", helper.wstring()}, {L"SSH_ASKPASS_REQUIRE", L"force"},
            {L"DISPLAY", L"maya"}, {L"MAYA_SSH_CREDENTIAL_TARGET", SshCredential(target, port)}};
}
inline std::string SshRun(const fs::path &root, const fs::path &profile, const std::string &target, int port,
                          const std::string &remote, bool password, const std::string &input,
                          const std::atomic_bool &cancelled, bool firstUse = false)
{
    auto known = (profile / L"known_hosts").generic_wstring();
    auto key = (profile / L"id_ed25519").wstring();
    Json args = Json::array({"-F", "NUL", "-T", "-p", std::to_string(port), "-o", "ConnectTimeout=10",
        "-o", "ClearAllForwardings=yes", "-o", "PermitLocalCommand=no", "-o", "ProxyCommand=none",
        "-o", firstUse ? "StrictHostKeyChecking=accept-new" : "StrictHostKeyChecking=yes",
        "-o", Utf8(L"UserKnownHostsFile=\"" + known + L"\"")});
    std::map<std::wstring, std::wstring> env;
    if (password) {
        env = SshAskpass(target, port);
        args.push_back("-o"); args.push_back("BatchMode=no");
        args.push_back("-o"); args.push_back("PreferredAuthentications=password,keyboard-interactive");
        args.push_back("-o"); args.push_back("PubkeyAuthentication=no");
        args.push_back("-o"); args.push_back("NumberOfPasswordPrompts=1");
    } else {
        args.push_back("-o"); args.push_back("BatchMode=yes");
        args.push_back("-o"); args.push_back("IdentitiesOnly=yes");
        args.push_back("-i"); args.push_back(Utf8(key));
    }
    args.push_back("--"); args.push_back(target); args.push_back(remote);
    return maya_agent_workspace::RunDevelopmentTool(root, Json{{"program","ssh"},{"args",args}}, &cancelled,
        OpenSshProgram(L"ssh.exe"), env, input, 180000);
}
inline bool SshSucceeded(const std::string &result) { return result.find("\nExit code: 0\n") != std::string::npos; }
inline std::string DetectSshOs(const fs::path &root, const fs::path &profile, const std::string &target, int port,
                               bool password, const std::atomic_bool &cancelled, bool firstUse)
{
    auto unix = SshRun(root, profile, target, port, "uname -s", password, {}, cancelled, firstUse);
    if (SshSucceeded(unix)) {
        std::istringstream lines(unix); std::string line;
        while (std::getline(lines, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (line == "Linux" || line == "Darwin" || line == "FreeBSD" || line == "OpenBSD") return line;
        }
    }
    auto win = SshRun(root, profile, target, port,
        "powershell.exe -NoLogo -NoProfile -NonInteractive -Command \"[Environment]::OSVersion.Platform.ToString()\"",
        password, {}, cancelled, firstUse);
    if (SshSucceeded(win) && win.find("Win32NT") != std::string::npos) return "Windows";
    throw std::runtime_error("Could not authenticate or identify the remote OS. Check the SSH host key, login and server. " +
                             unix.substr(0, 1000) + "\n" + win.substr(0, 1000));
}
inline std::string ConnectSsh(const Json &args, const fs::path &root, const std::atomic_bool &cancelled)
{
    const auto target = args.at("target").get<std::string>(); const int port = SshPort(args);
    const auto profile = SshProfileDirectory(target, port, true);
    std::wstring password;
    if (!maya_agent_mcp_config::ReadCredential(SshCredential(target, port), password))
        throw std::runtime_error("No SSH password is saved. Approve ssh_connect and enter it in the secure Windows prompt.");
    SecureZeroMemory(password.data(), password.size() * sizeof(wchar_t));
    // First use pins the presented host key. A changed key is always rejected.
    const auto os = DetectSshOs(root, profile, target, port, true, cancelled, true);
    const auto key = profile / L"id_ed25519", pub = profile / L"id_ed25519.pub";
    if (!fs::exists(key) && !fs::exists(pub)) {
        auto generated = maya_agent_workspace::RunDevelopmentTool(root, Json{{"program","ssh-keygen"},
            {"args",Json::array({"-t","ed25519","-N","","-C","maya-win-manager","-f",Utf8(key.wstring())})}},
            &cancelled, OpenSshProgram(L"ssh-keygen.exe"));
        if (!SshSucceeded(generated)) throw std::runtime_error("SSH key generation failed: " + generated);
    }
    if (!fs::is_regular_file(key) || !fs::is_regular_file(pub)) throw std::runtime_error("Incomplete SSH key pair; existing files were preserved.");
    std::ifstream input(pub, std::ios::binary);
    std::string publicKey((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    if (publicKey.size() > 1024 || publicKey.rfind("ssh-ed25519 ", 0) != 0)
        throw std::runtime_error("Invalid SSH public key.");
    while (!publicKey.empty() && (publicKey.back() == '\r' || publicKey.back() == '\n')) publicKey.pop_back();
    std::string remote;
    if (os == "Windows") {
        const std::string ps = R"PS($key=[Console]::In.ReadLine(); if ($key -notmatch '^ssh-ed25519 [A-Za-z0-9+/=]+( |$)') { throw 'Invalid key' }; $dir=Join-Path $env:USERPROFILE '.ssh'; [IO.Directory]::CreateDirectory($dir) | Out-Null; $file=Join-Path $dir 'authorized_keys'; if (Test-Path -LiteralPath $file) { $old=[IO.File]::ReadAllBytes($file); if (([IO.File]::ReadAllLines($file)) -contains $key) { exit 0 }; $backup=$file+'.maya-backup-'+[guid]::NewGuid().ToString('N'); [IO.File]::WriteAllBytes($backup,$old); if ([Convert]::ToBase64String([IO.File]::ReadAllBytes($backup)) -ne [Convert]::ToBase64String($old)) { throw 'Backup verification failed' } }; [IO.File]::AppendAllText($file,[Environment]::NewLine+$key+[Environment]::NewLine,[Text.UTF8Encoding]::new($false)))PS";
        remote = PowerShellEncoded(ps, "C:/");
    } else {
        const std::string sh = R"(umask 077; IFS= read -r key || exit 1; case "$key" in 'ssh-ed25519 '*) ;; *) exit 1;; esac; d="$HOME/.ssh"; f="$d/authorized_keys"; test ! -L "$d" && test ! -L "$f" || exit 1; mkdir -p "$d" || exit 1; if test -f "$f"; then grep -qxF -- "$key" "$f" && exit 0; b="$f.maya-backup-$(date -u +%Y%m%dT%H%M%SZ)-$$"; (set -C; cat "$f" > "$b") && cmp -s "$f" "$b" || exit 1; fi; printf '\n%s\n' "$key" >> "$f")";
        remote = "sh -c " + Utf8(PosixQuote(sh));
    }
    const auto installed = SshRun(root, profile, target, port, remote, true, publicKey + "\n", cancelled);
    if (!SshSucceeded(installed)) throw std::runtime_error("Could not install the public key. " + installed);
    const auto verified = SshRun(root, profile, target, port, os == "Windows" ? "whoami" : "id -un", false, {}, cancelled);
    if (!SshSucceeded(verified)) throw std::runtime_error("Public key was installed but passwordless login failed. Windows administrator accounts may require administrators_authorized_keys. " + verified);
    return "SSH connected with a new or existing dedicated key. Remote OS: " + os + ". Passwordless verification:\n" + verified +
           "\nHost key pinned in the dedicated known_hosts file. Verify its fingerprint through a trusted channel on first use.";
}
inline std::string ExecuteSshProfile(const Json &args, const fs::path &root, const std::atomic_bool &cancelled)
{
    const auto target = args.at("target").get<std::string>(); const int port = SshPort(args);
    const auto profile = SshProfileDirectory(target, port, false);
    const auto os = DetectSshOs(root, profile, target, port, false, cancelled, false);
    const auto command = args.at("command").get<std::string>();
    const bool sudo = args.value("sudo", false);
    if (sudo && os != "Linux") throw std::runtime_error("sudo is available only on Linux.");
    std::string input, remote;
    if (sudo) {
        std::wstring password;
        if (!maya_agent_mcp_config::ReadCredential(SshCredential(target, port), password)) throw std::runtime_error("No saved sudo password.");
        input = Utf8(password) + "\n"; SecureZeroMemory(password.data(), password.size() * sizeof(wchar_t));
    }
    struct Wipe { std::string &s; ~Wipe() { if (!s.empty()) SecureZeroMemory(s.data(), s.size()); } } wipe{input};
    if (os == "Windows") remote = PowerShellEncoded(command, "C:/");
    else if (sudo) remote = "sudo -S -p '' -- sh -c " + Utf8(PosixQuote("exec </dev/null; " + command));
    else remote = command;
    const auto result = SshRun(root, profile, target, port, remote, false, input, cancelled);
    if (!SshSucceeded(result)) throw std::runtime_error(result);
    return "Remote OS: " + os + "\n" + result;
}

inline void Validate(const std::string &name, const Json &args)
{
    if (!IsTool(name) || !args.is_object()) throw std::runtime_error("Invalid host tool request.");
    if (name == "system_metrics") { if (!args.empty()) throw std::runtime_error("Metrics takes no arguments."); return; }
    if (name == "process_list") {
        if (args.empty()) return;
        if (args.size() == 1 && args.contains("name") && args["name"].is_string() &&
            args["name"].get_ref<const std::string &>().size() <= 128) return;
        throw std::runtime_error("Invalid process name filter.");
    }
    if (name == "local_semantic") {
        if (!args.contains("action") || !args["action"].is_string()) throw std::runtime_error("Choose index or search.");
        if (args["action"] == "index" && args.size() == 2 && args.contains("paths") && args["paths"].is_array() &&
            !args["paths"].empty() && args["paths"].size() <= 20) {
            for (const auto &path : args["paths"]) if (!path.is_string() ||
                !maya_agent_workspace::SafeRelativePath(path.get<std::string>(), false))
                throw std::runtime_error("Invalid workspace path.");
            return;
        }
        if (args["action"] == "search" && args.size() == 2 && args.contains("query") && args["query"].is_string() &&
            !args["query"].get_ref<const std::string &>().empty() && args["query"].get_ref<const std::string &>().size() <= 1000 &&
            args["query"].get_ref<const std::string &>().find('\0') == std::string::npos) return;
        throw std::runtime_error("Invalid local semantic request.");
    }
    if (name == "process_manage") {
        if (args.size() == 1 && args.contains("action") && args["action"].is_string() &&
            (args["action"] == "start" || args["action"] == "stop" || args["action"] == "restart")) return;
        throw std::runtime_error("Choose start, stop or restart for Maya.");
    }
    const auto safeText = [](const Json &v, size_t max) {
        if (!v.is_string()) return false;
        const auto &s = v.get_ref<const std::string &>();
        return !s.empty() && s.size() <= max && s.find_first_of("\r\n\0", 0, 3) == std::string::npos;
    };
    if (name == "ssh_connect" || name == "ssh_exec") {
        if (!args.contains("target") || !safeText(args["target"], 220) || !SafeTarget(args["target"].get<std::string>()))
            throw std::runtime_error("Provide a valid SSH user@hostname or user@IP.");
        (void)SshPort(args);
        for (auto it = args.begin(); it != args.end(); ++it)
            if (it.key() != "target" && it.key() != "port" && (name != "ssh_exec" || (it.key() != "command" && it.key() != "sudo")))
                throw std::runtime_error("Unexpected SSH argument.");
        if (name == "ssh_exec" && (!args.contains("command") || !safeText(args["command"], 4096) ||
            (args.contains("sudo") && !args["sudo"].is_boolean())))
            throw std::runtime_error("Provide one bounded, single-line SSH command.");
        return;
    }
    if (args.size() < 2 || args.size() > 3 || !args.contains("method") || !args["method"].is_string() ||
        (args["method"] != "GET" && args["method"] != "POST") || !args.contains("path") || !safeText(args["path"], 2048))
        throw std::runtime_error("Provide a GET or POST method and relative API path.");
    const auto &path = args["path"].get_ref<const std::string &>();
    if (path[0] != '/' || path.find_first_of("\\%#") != std::string::npos ||
        path.find("//") != std::string::npos || path.find("..") != std::string::npos ||
        (args.contains("body") && (args["method"] != "POST" || !args["body"].is_object() || args["body"].dump().size() > 32768)))
        throw std::runtime_error("Unsafe API path or body.");
}
inline std::string Processes(const std::string &filter)
{
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) throw std::runtime_error("Could not inspect Windows processes.");
    struct Guard { HANDLE h; ~Guard() { CloseHandle(h); } } guard{snapshot};
    PROCESSENTRY32W p{}; p.dwSize = sizeof(p); Json rows = Json::array();
    const auto needle = maya_agent_workspace::LowerAscii(filter);
    if (Process32FirstW(snapshot, &p)) do {
        const auto name = Utf8(p.szExeFile);
        if (!needle.empty() && maya_agent_workspace::LowerAscii(name).find(needle) == std::string::npos) continue;
        rows.push_back(Json{{"pid", p.th32ProcessID}, {"parent_pid", p.th32ParentProcessID}, {"name", name}});
        if (rows.size() >= 128) break;
    } while (Process32NextW(snapshot, &p));
    return Json{{"processes", rows}, {"limit", 128}}.dump();
}
inline std::string Metrics(const fs::path &root, const std::atomic_bool &cancelled)
{
    MEMORYSTATUSEX m{}; m.dwLength = sizeof(m);
    if (!GlobalMemoryStatusEx(&m)) throw std::runtime_error("Could not read Windows memory metrics.");
    ULARGE_INTEGER available{}, total{}, free{};
    if (!GetDiskFreeSpaceExW(root.c_str(), &available, &total, &free)) throw std::runtime_error("Could not read project disk metrics.");
    auto ticks = [](FILETIME t) { return (static_cast<uint64_t>(t.dwHighDateTime) << 32) | t.dwLowDateTime; };
    FILETIME i1{}, k1{}, u1{}, i2{}, k2{}, u2{};
    double cpu = -1;
    if (GetSystemTimes(&i1, &k1, &u1)) {
        Sleep(100);
        if (GetSystemTimes(&i2, &k2, &u2)) {
            const auto dt = ticks(k2) - ticks(k1) + ticks(u2) - ticks(u1);
            const auto idle = ticks(i2) - ticks(i1);
            if (dt && idle <= dt) cpu = 100.0 * (dt - idle) / dt;
        }
    }
    Json result{{"cpu_percent", cpu}, {"ram_total_bytes", m.ullTotalPhys}, {"ram_available_bytes", m.ullAvailPhys},
                {"commit_limit_bytes", m.ullTotalPageFile}, {"commit_available_bytes", m.ullAvailPageFile},
                {"disk_available_bytes", available.QuadPart}, {"disk_total_bytes", total.QuadPart}};
    wchar_t system[MAX_PATH]{}; const auto n = GetSystemDirectoryW(system, MAX_PATH);
    if (n && n < MAX_PATH) {
        const auto exe = fs::path(system) / L"nvidia-smi.exe";
        std::error_code ec;
        if (fs::is_regular_file(exe, ec)) {
            try {
                Json cmd{{"program", "nvidia-smi"}, {"args", Json::array({
                    "--query-gpu=name,memory.total,memory.used,utilization.gpu,temperature.gpu,power.draw", "--format=csv,noheader,nounits"})}};
                result["nvidia_smi"] = maya_agent_workspace::RunDevelopmentTool(root, cmd, &cancelled, exe);
            } catch (const std::exception &) { result["nvidia_smi"] = "Unavailable"; }
        } else result["nvidia_smi"] = "Not installed";
    }
    return result.dump(2);
}
inline std::string Http(const Json &args, const std::string &origin, std::atomic<HINTERNET> &active,
                        const std::atomic_bool &cancelled)
{
    const auto addr = maya_agent_services::ParseAddress(origin);
    MayaAgentWebHandle session(WinHttpOpen(L"Maya Win-Manager Agent", WINHTTP_ACCESS_TYPE_NO_PROXY,
                                          WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0));
    if (!session.Get() || !WinHttpSetTimeouts(session.Get(), 5000, 5000, 10000, 15000))
        throw std::runtime_error("Could not initialize the local API client.");
    MayaAgentWebHandle conn(WinHttpConnect(session.Get(), addr.host.c_str(), addr.port, 0));
    if (!conn.Get()) throw std::runtime_error("Could not connect to the configured API.");
    const auto method = Wide(args.at("method").get<std::string>()), path = Wide(args.at("path").get<std::string>());
    HINTERNET raw = WinHttpOpenRequest(conn.Get(), method.c_str(), path.c_str(), nullptr, WINHTTP_NO_REFERER,
                                      WINHTTP_DEFAULT_ACCEPT_TYPES, addr.secure ? WINHTTP_FLAG_SECURE : 0);
    if (!raw) throw std::runtime_error("Could not open the local API request.");
    MayaAgentWebRequest request(raw, active);
    DWORD disable = WINHTTP_DISABLE_REDIRECTS;
    if (!WinHttpSetOption(request.Get(), WINHTTP_OPTION_DISABLE_FEATURE, &disable, sizeof(disable)))
        throw std::runtime_error("Could not disable API redirects.");
    std::wstring headers = L"Content-Type: application/json\r\n", secret;
    struct Wipe { std::wstring &a, &b; ~Wipe() { if (!a.empty()) SecureZeroMemory(a.data(), a.size()*sizeof(wchar_t)); if (!b.empty()) SecureZeroMemory(b.data(), b.size()*sizeof(wchar_t)); } } wipe{headers, secret};
    if (maya_agent_mcp_config::ReadCredential(HttpCredential(origin), secret) && !secret.empty())
        headers += L"Authorization: Bearer " + secret + L"\r\n";
    std::string body = args.contains("body") ? args.at("body").dump() : std::string();
    if (cancelled.load() || !WinHttpSendRequest(request.Get(), headers.c_str(), static_cast<DWORD>(headers.size()),
        body.empty() ? WINHTTP_NO_REQUEST_DATA : body.data(), static_cast<DWORD>(body.size()), static_cast<DWORD>(body.size()), 0) ||
        !WinHttpReceiveResponse(request.Get(), nullptr)) throw std::runtime_error("Local API request failed or was cancelled.");
    DWORD status = 0, size = sizeof(status);
    if (!WinHttpQueryHeaders(request.Get(), WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
        WINHTTP_HEADER_NAME_BY_INDEX, &status, &size, WINHTTP_NO_HEADER_INDEX)) throw std::runtime_error("No API status.");
    std::string output; char buf[8192];
    for (;;) {
        DWORD n = 0;
        if (cancelled.load() || !WinHttpReadData(request.Get(), buf, sizeof(buf), &n)) throw std::runtime_error("API response failed.");
        if (!n) break;
        if (output.size() + n > 128 * 1024) throw std::runtime_error("API response exceeds 128 KiB.");
        output.append(buf, n);
    }
    return "HTTP " + std::to_string(status) + "\n" + maya_agent_workspace::RedactCredentialLines(output);
}
inline std::string LocalSemantic(const Json &args, const Json &settings, std::atomic<HINTERNET> &active,
                                 const std::atomic_bool &cancelled, const fs::path &testDirectory = {})
{
    const auto root = maya_agent_workspace::CanonicalWorkspaceRoot(settings.value("workspace", std::string()));
    const auto origin = settings.value("host_http_origin", std::string());
    const auto model = settings.value("host_embedding_model", std::string());
    if (origin.empty() || model.empty()) throw std::runtime_error("Configure a local API origin and embedding model first.");
    const auto embed = [&](const std::string &text) {
        const auto response = Http(Json{{"method", "POST"}, {"path", "/v1/embeddings"},
            {"body", {{"model", model}, {"input", text}}}}, origin, active, cancelled);
        const auto newline = response.find('\n');
        if (response.rfind("HTTP 2", 0) != 0 || newline == std::string::npos)
            throw std::runtime_error("Local embedding request failed.");
        return maya_agent_semantic::Vector(Json::parse(response.substr(newline + 1)));
    };
    const auto key = maya_agent_semantic::Key(Json::array({Utf8(root.wstring()), origin, model, "local"}).dump());
    const auto directory = testDirectory.empty() ? maya_agent_local::DataDirectory() : testDirectory;
    if (args.at("action") == "index") {
        Json index = Json::array();
        for (const auto &entry : args.at("paths")) {
            if (cancelled.load()) throw std::runtime_error("Local indexing cancelled.");
            const auto path = entry.get<std::string>();
            auto text = maya_agent_workspace::ReadTextFile(root, path);
            if (text.size() > 8192) text.resize(8192);
            text = Json::parse(Json(text).dump(-1, ' ', false, Json::error_handler_t::replace)).get<std::string>();
            index.push_back({{"path", path}, {"text", text}, {"vector", embed(text)}});
        }
        maya_agent_semantic::SaveIndex(key, index, directory);
        return "Encrypted local index saved for " + std::to_string(index.size()) + " selected files.";
    }
    const auto query = embed(args.at("query").get<std::string>());
    const auto index = maya_agent_semantic::LoadIndex(key, directory);
    struct Match { double score; std::string path, text; };
    std::vector<Match> matches;
    for (const auto &entry : index)
        matches.push_back({maya_agent_semantic::Similarity(query, entry.at("vector").get<std::vector<double>>()),
                           entry.at("path").get<std::string>(), entry.at("text").get<std::string>()});
    std::sort(matches.begin(), matches.end(), [](const auto &a, const auto &b) { return a.score > b.score; });
    std::string result = "Local semantic matches, indexed text may be stale:\n";
    for (size_t i = 0; i < (std::min)(matches.size(), size_t(5)); ++i)
        result += matches[i].path + " (" + std::to_string(matches[i].score) + ") " + matches[i].text.substr(0, 1000) + "\n";
    return result;
}
inline std::string Execute(const std::string &name, const Json &args, const Json &settings, const fs::path &root,
                           std::atomic<HINTERNET> &active, const std::atomic_bool &cancelled)
{
    Validate(name, args);
    if (name == "system_metrics") return Metrics(root, cancelled);
    if (name == "process_list") return Processes(args.value("name", std::string()));
    if (name == "http_request") return Http(args, settings.value("host_http_origin", std::string()), active, cancelled);
    if (name == "local_semantic") return LocalSemantic(args, settings, active, cancelled);
    if (name == "process_manage") throw std::runtime_error("Maya lifecycle actions must use the Manager Worker.");
    if (name == "ssh_connect") return ConnectSsh(args, root, cancelled);
    if (name == "ssh_exec") return ExecuteSshProfile(args, root, cancelled);
    throw std::runtime_error("Unknown host tool.");
}
} // namespace maya_agent_host
