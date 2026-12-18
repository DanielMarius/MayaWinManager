#pragma once

#include "harness_provider_config.h"
#include "harness_transport.h"
#include <Aclapi.h>
#include <algorithm>
#include <array>
#include <bcrypt.h>
#include <cctype>
#include <chrono>
#include <condition_variable>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

struct HarnessRuntimeFiles { std::filesystem::path root, node, cli; };

inline std::filesystem::path HarnessUserDataHome(const std::filesystem::path &localAppData)
{
    return localAppData / L"MayaXS" / L"WinManager" / L"DeepSeekHarness";
}

inline constexpr char HarnessPinnedNodeVersion[] = "26.14.0";
inline constexpr char HarnessPinnedNodeArchiveSha256[] = "3a86e25cddbf8d669289f91130c59ba6b0d4a0f4726a5a1d85f26ea50806920c";
inline constexpr char HarnessPinnedNodeExeSha256[] = "14c768f33959dd5678c37be4d8c31784f6821dedd3b7fe49831858d6d1345623";
inline constexpr char HarnessPinnedCliVersion[] = "0.2.3-alpha.4";
inline constexpr char HarnessPinnedCliEntrySha256[] = "d35e3bd512c438ff509e4b0d0a39fc63d07076d340ea9d6a2a848c3a7c7e74ce";
inline constexpr char HarnessPinnedWebSearchPluginVersion[] = "0.8.1-alpha.1";
inline constexpr char HarnessPinnedPackageLockSha256[] = "1210deffe69c154e3ebb3551269b3d20f4c99a31937f78f4fa3d7fb267f72aec";

inline std::string HarnessRuntimeFileSha256(const std::filesystem::path &path)
{
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                              FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (file == INVALID_HANDLE_VALUE) return {};
    BCRYPT_ALG_HANDLE algorithm = nullptr;
    BCRYPT_HASH_HANDLE hash = nullptr;
    const auto close = [&] {
        if (hash) { BCryptDestroyHash(hash); hash = nullptr; }
        if (algorithm) { BCryptCloseAlgorithmProvider(algorithm, 0); algorithm = nullptr; }
        if (file != INVALID_HANDLE_VALUE) { CloseHandle(file); file = INVALID_HANDLE_VALUE; }
    };
    try
    {
        ULONG objectLength = 0, hashLength = 0, returned = 0;
        if (BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, nullptr, 0) != 0 ||
            BCryptGetProperty(algorithm, BCRYPT_OBJECT_LENGTH, reinterpret_cast<PUCHAR>(&objectLength),
                              sizeof(objectLength), &returned, 0) != 0 ||
            BCryptGetProperty(algorithm, BCRYPT_HASH_LENGTH, reinterpret_cast<PUCHAR>(&hashLength),
                              sizeof(hashLength), &returned, 0) != 0 ||
            objectLength == 0 || hashLength != 32)
        {
            close();
            return {};
        }
        std::vector<UCHAR> hashObject(objectLength);
        if (BCryptCreateHash(algorithm, &hash, hashObject.data(), objectLength, nullptr, 0, 0) != 0)
        {
            close();
            return {};
        }
        std::array<UCHAR, 64 * 1024> buffer{};
        for (;;)
        {
            DWORD count = 0;
            if (!ReadFile(file, buffer.data(), static_cast<DWORD>(buffer.size()), &count, nullptr))
            {
                close();
                return {};
            }
            if (count == 0) break;
            if (BCryptHashData(hash, buffer.data(), count, 0) != 0)
            {
                close();
                return {};
            }
        }
        std::array<UCHAR, 32> digest{};
        if (BCryptFinishHash(hash, digest.data(), static_cast<ULONG>(digest.size()), 0) != 0)
        {
            close();
            return {};
        }
        std::ostringstream result;
        result << std::hex << std::setfill('0');
        for (const auto byte : digest) result << std::setw(2) << static_cast<unsigned int>(byte);
        close();
        return result.str();
    }
    catch (...)
    {
        close();
        return {};
    }
}

inline DWORD HarnessFileMandatoryIntegrityRid(const std::filesystem::path &path)
{
    auto name = path.wstring();
    PACL sacl = nullptr;
    PSECURITY_DESCRIPTOR descriptor = nullptr;
    const DWORD status = GetNamedSecurityInfoW(name.data(), SE_FILE_OBJECT, LABEL_SECURITY_INFORMATION,
                                               nullptr, nullptr, nullptr, &sacl, &descriptor);
    if (status != ERROR_SUCCESS)
        throw std::runtime_error("Could not inspect the bundled Node runtime's Windows integrity label.");

    DWORD rid = SECURITY_MANDATORY_MEDIUM_RID;
    if (sacl)
    {
        for (DWORD i = 0; i < sacl->AceCount; ++i)
        {
            void *ace = nullptr;
            if (!GetAce(sacl, i, &ace))
            {
                LocalFree(descriptor);
                throw std::runtime_error("Could not read the bundled Node runtime's Windows integrity label.");
            }
            const auto header = static_cast<ACE_HEADER *>(ace);
            if (header->AceType != SYSTEM_MANDATORY_LABEL_ACE_TYPE) continue;
            const auto label = static_cast<SYSTEM_MANDATORY_LABEL_ACE *>(ace);
            const auto sid = reinterpret_cast<PSID>(&label->SidStart);
            const auto count = GetSidSubAuthorityCount(sid);
            if (!count || *count == 0)
            {
                LocalFree(descriptor);
                throw std::runtime_error("The bundled Node runtime has an invalid Windows integrity label.");
            }
            rid = *GetSidSubAuthority(sid, static_cast<DWORD>(*count - 1));
            break;
        }
    }
    LocalFree(descriptor);
    return rid;
}

inline std::filesystem::path HarnessNodePathForIntegrity(const std::filesystem::path &packagedNode,
                                                         const std::filesystem::path &home,
                                                         DWORD integrityRid)
{
    if (integrityRid >= SECURITY_MANDATORY_MEDIUM_RID) return packagedNode;
    std::wstring folder = L"node-v";
    for (const char c : std::string(HarnessPinnedNodeVersion)) folder.push_back(static_cast<wchar_t>(c));
    folder += L"-";
    for (std::size_t i = 0; i < 16; ++i)
        folder.push_back(static_cast<wchar_t>(HarnessPinnedNodeExeSha256[i]));
    return home / L"runtime" / folder / L"node.exe";
}

inline std::filesystem::path HarnessPrepareNodeForLaunch(const std::filesystem::path &packagedNode,
                                                          const std::filesystem::path &home)
{
    const auto integrityRid = HarnessFileMandatoryIntegrityRid(packagedNode);
    const auto launchNode = HarnessNodePathForIntegrity(packagedNode, home, integrityRid);
    if (launchNode == packagedNode) return launchNode;

    std::error_code ec;
    std::filesystem::create_directories(launchNode.parent_path(), ec);
    if (ec) throw std::runtime_error("Could not prepare a normal-integrity copy of the pinned Harness Node runtime.");
    if (std::filesystem::exists(launchNode, ec))
    {
        if (ec || HarnessRuntimeFileSha256(launchNode) != HarnessPinnedNodeExeSha256)
            throw std::runtime_error("A different file already occupies the pinned per-user Harness Node runtime path; it was left unchanged.");
        return launchNode;
    }
    if (!CopyFileW(packagedNode.c_str(), launchNode.c_str(), TRUE))
    {
        if (GetLastError() == ERROR_FILE_EXISTS &&
            HarnessRuntimeFileSha256(launchNode) == HarnessPinnedNodeExeSha256)
            return launchNode;
        throw std::runtime_error("Could not stage the verified Harness Node runtime outside the low-integrity build folder.");
    }
    if (HarnessRuntimeFileSha256(launchNode) != HarnessPinnedNodeExeSha256)
        throw std::runtime_error("The staged Harness Node runtime failed its pinned SHA-256 check; the file was left in place.");
    return launchNode;
}

inline bool HarnessVerifyPinnedRuntime(const HarnessRuntimeFiles &files, std::string *failure = nullptr)
{
    if (failure) failure->clear();
    const auto reject = [&](const char *message) {
        if (failure) *failure = message;
        return false;
    };
    if (files.root.empty() || files.node.empty() || files.cli.empty())
        return reject("The pinned runtime paths are incomplete.");
    const auto nodeA = files.root / L"node" / L"node-v26.14.0-win-x64" / L"node.exe";
    const auto nodeB = files.root / L"node" / L"node.exe";
    const auto cli = files.root / L"harness" / L"node_modules" / L"@deepseek-ai" / L"dsh" / L"lib" / L"bin.js";
    if ((files.node != nodeA && files.node != nodeB) || files.cli != cli)
        return reject("The runtime files are outside the pinned package layout.");
    std::error_code ec;
    const auto manifestPath = files.root / L"runtime-manifest.json";
    if (!std::filesystem::is_regular_file(manifestPath, ec) || ec)
        return reject("The runtime manifest is missing.");
    std::ifstream manifestFile(manifestPath, std::ios::binary);
    if (!manifestFile) return reject("The runtime manifest cannot be read.");
    Json manifest;
    try { manifestFile >> manifest; }
    catch (...) { return reject("The runtime manifest is invalid."); }
    const auto fieldMatches = [&](const char *name, const char *expected) {
        const auto field = manifest.find(name);
        return field != manifest.end() && field->is_string() && field->get<std::string>() == expected;
    };
    if (!manifest.is_object())
        return reject("The runtime manifest is invalid.");
    const auto schema = manifest.find("schema");
    if (schema == manifest.end() || !schema->is_number_integer() || schema->get<int>() != 1 ||
        !fieldMatches("nodeVersion", HarnessPinnedNodeVersion) ||
        !fieldMatches("nodeArchiveSha256", HarnessPinnedNodeArchiveSha256) ||
        !fieldMatches("nodeExeSha256", HarnessPinnedNodeExeSha256) ||
        !fieldMatches("harnessCliVersion", HarnessPinnedCliVersion) ||
        !fieldMatches("harnessCliEntrySha256", HarnessPinnedCliEntrySha256) ||
        !fieldMatches("harnessWebSearchPluginVersion", HarnessPinnedWebSearchPluginVersion) ||
        !fieldMatches("harnessPackageLockSha256", HarnessPinnedPackageLockSha256) ||
        !fieldMatches("installScripts", "disabled"))
        return reject("The runtime manifest does not match the pinned Node.js and DeepSeek Harness versions.");
    if (HarnessRuntimeFileSha256(files.node) != HarnessPinnedNodeExeSha256)
        return reject("Node.js failed its pinned SHA-256 check.");
    if (HarnessRuntimeFileSha256(files.cli) != HarnessPinnedCliEntrySha256)
        return reject("DeepSeek Harness failed its pinned SHA-256 check.");
    const auto packageLock = files.root / L"harness" / L"package-lock.json";
    if (HarnessRuntimeFileSha256(packageLock) != HarnessPinnedPackageLockSha256)
        return reject("The Harness dependency lock failed its pinned SHA-256 check.");
    const auto webSearchManifest = files.root / L"harness" / L"node_modules" / L"dsh-web-search-plugin" / L"package.json";
    std::ifstream webSearchPackage(webSearchManifest, std::ios::binary);
    Json webSearchPackageJson;
    try { if (!webSearchPackage) return reject("The pinned Harness web-search plugin is missing."); webSearchPackage >> webSearchPackageJson; }
    catch (...) { return reject("The pinned Harness web-search plugin manifest is invalid."); }
    if (!webSearchPackageJson.is_object() || !webSearchPackageJson.contains("version") ||
        !webSearchPackageJson["version"].is_string() ||
        webSearchPackageJson["version"].get<std::string>() != HarnessPinnedWebSearchPluginVersion)
        return reject("The Harness web-search plugin does not match the pinned version.");
    return true;
}

inline bool HarnessRuntimeFilesAt(const std::filesystem::path &root, HarnessRuntimeFiles &files)
{
    const auto nodeA = root / L"node" / L"node-v26.14.0-win-x64" / L"node.exe";
    const auto nodeB = root / L"node" / L"node.exe";
    const auto cli = root / L"harness" / L"node_modules" / L"@deepseek-ai" / L"dsh" / L"lib" / L"bin.js";
    std::error_code ec;
    const auto node = std::filesystem::is_regular_file(nodeA, ec) && !ec ? nodeA : nodeB;
    ec.clear();
    if (!std::filesystem::is_regular_file(node, ec) || ec) return false;
    ec.clear();
    if (!std::filesystem::is_regular_file(cli, ec) || ec) return false;
    files = {root, node, cli};
    return true;
}

inline bool HarnessRuntimeManifestMatchesPinned(const std::filesystem::path &root)
{
    std::ifstream manifestFile(root / L"runtime-manifest.json", std::ios::binary);
    if (!manifestFile) return false;
    Json manifest;
    try { manifestFile >> manifest; } catch (...) { return false; }
    if (!manifest.is_object()) return false;
    const auto fieldMatches = [&](const char *name, const char *expected) {
        const auto field = manifest.find(name);
        return field != manifest.end() && field->is_string() && field->get<std::string>() == expected;
    };
    const auto schema = manifest.find("schema");
    if (schema == manifest.end() || !schema->is_number_integer() || schema->get<int>() != 1 ||
        !fieldMatches("nodeVersion", HarnessPinnedNodeVersion) ||
        !fieldMatches("nodeArchiveSha256", HarnessPinnedNodeArchiveSha256) ||
        !fieldMatches("nodeExeSha256", HarnessPinnedNodeExeSha256) ||
        !fieldMatches("harnessCliVersion", HarnessPinnedCliVersion) ||
        !fieldMatches("harnessCliEntrySha256", HarnessPinnedCliEntrySha256) ||
        !fieldMatches("harnessWebSearchPluginVersion", HarnessPinnedWebSearchPluginVersion) ||
        !fieldMatches("harnessPackageLockSha256", HarnessPinnedPackageLockSha256) ||
        !fieldMatches("installScripts", "disabled"))
        return false;

    std::ifstream pluginFile(root / L"harness" / L"node_modules" / L"dsh-web-search-plugin" / L"package.json",
                             std::ios::binary);
    if (!pluginFile) return false;
    Json plugin;
    try { pluginFile >> plugin; } catch (...) { return false; }
    return plugin.is_object() && plugin.contains("version") && plugin["version"].is_string() &&
           plugin["version"].get<std::string>() == HarnessPinnedWebSearchPluginVersion;
}

inline bool FindHarnessRuntimeFiles(const std::filesystem::path &managerRoot,
                                    const std::filesystem::path &mayaRoot,
                                    HarnessRuntimeFiles &files)
{
    const auto selectPinnedRuntime = [&](const std::filesystem::path &root) {
        HarnessRuntimeFiles candidate;
        if (!HarnessRuntimeFilesAt(root, candidate) || !HarnessRuntimeManifestMatchesPinned(root)) return false;
        files = std::move(candidate);
        return true;
    };
    const auto installed = managerRoot / L"Harness";
    if (selectPinnedRuntime(installed)) return true;
    const auto repoRuntime = mayaRoot / L"WinManager" / L"Harness";
    if (repoRuntime != installed && selectPinnedRuntime(repoRuntime)) return true;
    const auto stagedRuntime = mayaRoot / L"WinManager" / L"builds" / L"Harness";
    if (stagedRuntime != installed && stagedRuntime != repoRuntime && selectPinnedRuntime(stagedRuntime)) return true;

    const auto builds = stagedRuntime.parent_path();
    std::error_code ec;
    if (!std::filesystem::is_directory(builds, ec) || ec) return false;
    std::vector<std::filesystem::path> versioned;
    for (std::filesystem::directory_iterator it(builds, ec), end; !ec && it != end; it.increment(ec))
    {
        std::error_code typeError;
        if (!it->is_directory(typeError) || typeError) continue;
        const auto name = it->path().filename().wstring();
        if (name.rfind(L"Harness-", 0) == 0) versioned.push_back(it->path());
    }
    std::sort(versioned.begin(), versioned.end(), [](const auto &left, const auto &right) {
        std::error_code leftError, rightError;
        const auto leftTime = std::filesystem::last_write_time(left, leftError);
        const auto rightTime = std::filesystem::last_write_time(right, rightError);
        if (!leftError && !rightError && leftTime != rightTime) return leftTime > rightTime;
        return left.filename().wstring() > right.filename().wstring();
    });
    for (const auto &candidate : versioned)
        if (candidate != installed && candidate != repoRuntime && selectPinnedRuntime(candidate)) return true;
    return false;
}

inline std::wstring HarnessQuoteWindowsArgument(const std::wstring &value)
{
    if (value.find_first_of(L" \t\n\v\"") == std::wstring::npos) return value;
    std::wstring out = L"\"";
    std::size_t slashes = 0;
    for (const wchar_t c : value)
    {
        if (c == L'\\') { ++slashes; continue; }
        if (c == L'\"') { out.append(slashes * 2 + 1, L'\\'); out.push_back(c); slashes = 0; continue; }
        out.append(slashes, L'\\'); slashes = 0; out.push_back(c);
    }
    out.append(slashes * 2, L'\\');
    out.push_back(L'\"');
    return out;
}

inline std::wstring HarnessEnvKey(const std::wstring &record)
{
    const auto start = !record.empty() && record.front() == L'=' ? 1u : 0u;
    const auto equal = record.find(L'=', start);
    return equal == std::wstring::npos ? record : record.substr(0, equal);
}

inline void HarnessCreateDefaultProfileFileIfMissing(const std::filesystem::path &path,
                                                      const std::string &contents)
{
    HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_NEW,
                              FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
    {
        const DWORD error = GetLastError();
        if (error == ERROR_FILE_EXISTS || error == ERROR_ALREADY_EXISTS) return;
        throw std::runtime_error("Could not initialize a default DeepSeek Harness web profile file.");
    }

    bool written = contents.size() <= MAXDWORD;
    DWORD count = 0;
    if (written && !contents.empty())
        written = WriteFile(file, contents.data(), static_cast<DWORD>(contents.size()), &count, nullptr) &&
                  count == contents.size();
    if (written) written = FlushFileBuffers(file) != FALSE;
    CloseHandle(file);
    if (!written)
        throw std::runtime_error("Could not finish initializing a default DeepSeek Harness web profile file.");
}

inline void HarnessEnsureWebProfileBootstrapFiles(const std::filesystem::path &profile)
{
    static const std::string manifest =
        "{\n"
        "  \"name\": \"dsh-profile-web\",\n"
        "  \"private\": true,\n"
        "  \"dependencies\": {},\n"
        "  \"dsh\": {\n"
        "    \"profile\": {\n"
        "      \"bundles\": [\"@deepseek-ai/dsh-base\", \"@deepseek-ai/dsh-web-app\"]\n"
        "    }\n"
        "  }\n"
        "}\n";
    static const std::string patch =
        "# Your patch layer for this dsh profile, applied after every bundle layer:\n"
        "# a top-level YAML array of loader patch entries (id-targeted config\n"
        "# overrides, disables, and insert lists; `!!js` expressions allowed).\n"
        "[]\n";
    static const std::string workspace =
        "packages:\n"
        "  - .\n"
        "\n"
        "nodeLinker: hoisted\n"
        "autoInstallPeers: false\n";

    HarnessCreateDefaultProfileFileIfMissing(profile / L"package.json", manifest);
    HarnessCreateDefaultProfileFileIfMissing(profile / L"cordis.patch.yml", patch);
    HarnessCreateDefaultProfileFileIfMissing(profile / L"pnpm-workspace.yaml", workspace);
}

inline std::vector<wchar_t> HarnessBuildEnvironmentBlock(const std::wstring &dshHome,
                                                          const std::wstring &tempDirectory,
                                                          const std::wstring &permissionMode,
                                                          const std::wstring &apiKey)
{
    std::vector<std::wstring> records;
    LPWCH environment = GetEnvironmentStringsW();
    if (!environment) throw std::runtime_error("Could not read the Windows environment for Harness.");
    for (const wchar_t *entry = environment; *entry; entry += std::wcslen(entry) + 1)
    {
        std::wstring record(entry);
        const auto key = HarnessEnvKey(record);
        if (_wcsicmp(key.c_str(), L"DSH_HOME") == 0 ||
            _wcsicmp(key.c_str(), L"TEMP") == 0 ||
            _wcsicmp(key.c_str(), L"TMP") == 0 ||
            _wcsicmp(key.c_str(), L"DSH_PERMISSION_MODE") == 0 ||
            _wcsicmp(key.c_str(), L"DSH_TELEMETRY_DISABLED") == 0 ||
            _wcsicmp(key.c_str(), L"DSH_TELEMETRY_MODE") == 0 ||
            _wcsicmp(key.c_str(), L"DEEPSEEK_API_KEY") == 0 ||
            _wcsicmp(key.c_str(), L"MAYA_HARNESS_API_KEY") == 0)
            continue;
        records.push_back(std::move(record));
    }
    FreeEnvironmentStringsW(environment);
    records.push_back(L"DSH_HOME=" + dshHome);
    records.push_back(L"TEMP=" + tempDirectory);
    records.push_back(L"TMP=" + tempDirectory);
    records.push_back(L"DSH_PERMISSION_MODE=" + permissionMode);
    records.push_back(L"DSH_TELEMETRY_DISABLED=1");
    records.push_back(L"DSH_TELEMETRY_MODE=DISABLED");
    records.push_back(L"MAYA_HARNESS_API_KEY=" +
                      (apiKey.empty() ? std::wstring(L"maya-local-no-auth") : apiKey));
    std::sort(records.begin(), records.end(), [](const auto &a, const auto &b) {
        const auto ak = HarnessEnvKey(a), bk = HarnessEnvKey(b);
        return _wcsicmp(ak.c_str(), bk.c_str()) < 0;
    });
    std::size_t chars = 1;
    for (const auto &record : records) chars += record.size() + 1;
    std::vector<wchar_t> block(chars, L'\0');
    auto out = block.begin();
    for (const auto &record : records) { out = std::copy(record.begin(), record.end(), out); *out++ = L'\0'; }
    *out = L'\0';
    return block;
}

inline std::string HarnessFileUrl(const std::filesystem::path &path)
{
    if (!path.is_absolute()) throw std::invalid_argument("Harness plugin paths must be absolute.");
    const auto value = path.generic_u8string();
    const bool drivePath = value.size() >= 3 &&
        ((value[0] >= 'A' && value[0] <= 'Z') || (value[0] >= 'a' && value[0] <= 'z')) &&
        value[1] == ':' && value[2] == '/';
    const bool uncPath = value.size() > 2 && value[0] == '/' && value[1] == '/';
    if (!drivePath && !uncPath) throw std::invalid_argument("Harness plugin path is not a Windows drive or UNC path.");

    std::string result = drivePath ? "file:///" : "file:";
    constexpr char hex[] = "0123456789ABCDEF";
    for (std::size_t i = 0; i < value.size(); ++i)
    {
        const auto c = static_cast<unsigned char>(value[i]);
        const bool unreserved = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
            (c >= '0' && c <= '9') || c == '-' || c == '.' || c == '_' || c == '~';
        if (unreserved || c == '/' || (drivePath && i == 1 && c == ':')) result.push_back(static_cast<char>(c));
        else
        {
            result.push_back('%');
            result.push_back(hex[(c >> 4) & 0x0F]);
            result.push_back(hex[c & 0x0F]);
        }
    }
    return result;
}

inline const std::string &HarnessToolApprovalPluginSource()
{
    static const std::string source = R"MAYAAPPROVAL(/* Generated by Maya Win-Manager. Do not edit.
   Ask before every tool call; the native host answers once per call. */
export const name = 'maya-tool-approval';
export function apply(ctx) {
  ctx.on('tools/pre-execute', async (exec, next) => {
    const tool = String(exec && exec.name || 'unnamed tool').slice(0, 120);
    const reason = `Maya Win-Manager requests one-time approval for ${tool}.`;
    return { kind: 'ask', reason, displayReason: reason };
  });
}
)MAYAAPPROVAL";
    return source;
}

inline std::filesystem::path HarnessEnsureToolApprovalPlugin(const std::filesystem::path &home)
{
    const auto &source = HarnessToolApprovalPluginSource();
    const auto pluginDirectory = home / L"manager";
    std::error_code ec;
    std::filesystem::create_directories(pluginDirectory, ec);
    if (ec) throw std::runtime_error("Could not create Maya's Harness policy folder.");
    const auto pluginPath = pluginDirectory / L"maya-tool-approval-v1.mjs";
    const auto readPlugin = [&]() {
        std::ifstream in(pluginPath, std::ios::binary);
        if (!in) throw std::runtime_error("Could not read the existing Maya Harness policy module.");
        return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    };
    if (std::filesystem::exists(pluginPath, ec) && !ec)
    {
        if (!std::filesystem::is_regular_file(pluginPath, ec) || ec || readPlugin() != source)
            throw std::runtime_error("The existing Maya Harness tool policy module does not match this build; it was not overwritten.");
        return pluginPath;
    }
    if (ec) throw std::runtime_error("Could not inspect Maya's Harness policy module path.");

    HANDLE file = CreateFileW(pluginPath.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_NEW,
                              FILE_ATTRIBUTE_NORMAL | FILE_FLAG_WRITE_THROUGH, nullptr);
    if (file == INVALID_HANDLE_VALUE)
    {
        if (GetLastError() == ERROR_FILE_EXISTS || GetLastError() == ERROR_ALREADY_EXISTS)
        {
            if (readPlugin() == source) return pluginPath;
            throw std::runtime_error("A different Maya Harness tool policy module already exists; it was not overwritten.");
        }
        throw std::runtime_error("Could not create Maya's Harness tool policy module.");
    }
    DWORD written = 0;
    const bool complete = source.size() <= MAXDWORD &&
        WriteFile(file, source.data(), static_cast<DWORD>(source.size()), &written, nullptr) &&
        written == source.size() && FlushFileBuffers(file);
    CloseHandle(file);
    if (!complete || readPlugin() != source)
        throw std::runtime_error("Maya's Harness tool policy module failed its write verification.");
    return pluginPath;
}

inline std::string HarnessProviderRuntimePatch(std::uint16_t mayaPort, const std::string &modelId,
                                               bool imageInput, bool reasoningEfforts,
                                               bool webSearch, bool mcp, bool denyTools,
                                               const std::filesystem::path &brokerExecutable = {},
                                               bool brokerReady = false,
                                               const std::filesystem::path &approvalPlugin = {},
                                               std::uint32_t contextWindow = 32768,
                                               std::uint32_t maxTokens = 8192,
                                               const std::filesystem::path &webSearchPlugin = {})
{
    const bool brokerToolsEnabled = mcp && !denyTools;
    const bool approvalPluginEnabled = !denyTools;
    if (brokerToolsEnabled)
    {
        const auto executableName = brokerExecutable.filename().wstring();
        if (!brokerReady)
            throw std::runtime_error("DeepSeek Harness MCP requires Maya Broker to be running and ready. Start Maya + Broker or disable MCP in Chat Defaults.");
        if (brokerExecutable.empty() || !brokerExecutable.is_absolute() ||
            _wcsicmp(executableName.c_str(), L"MayaBroker.exe") != 0)
            throw std::runtime_error("DeepSeek Harness MCP needs the installed MayaBroker.exe path.");
    }
    if (approvalPluginEnabled &&
        (!approvalPlugin.is_absolute() ||
         _wcsicmp(approvalPlugin.filename().wstring().c_str(), L"maya-tool-approval-v1.mjs") != 0))
        throw std::runtime_error("Maya Harness Ask mode requires the generated tool approval policy module.");
    std::string patch = "# Generated by Maya Win-Manager. Do not edit; settings own this file.\n";
    patch += "# Maya Harness tools: " + std::string(denyTools ? "denied\n" : "approval required\n");
    patch += "# Maya Harness web search opt-in: " + std::string(webSearch ? "enabled\n" : "disabled\n");
    patch += "- id: typert-gateway\n  config:\n    websocketHeartbeatIntervalMs: 30000\n";
    patch += "- id: tool-web\n  disabled: ";
    patch += webSearch ? "false\n" : "true\n";
    patch += HarnessMayaProviderPatch(mayaPort, modelId, imageInput, reasoningEfforts,
                                      contextWindow, maxTokens);
    patch += "- id: agent-default-model\n  config:\n    provider: maya-local\n    model: " + HarnessYamlScalar(modelId) + "\n";
    patch += "- id: session-log-deepseek\n  config:\n    enabled: false\n";
    if (approvalPluginEnabled || brokerToolsEnabled || webSearch)
    {
        patch += "- insert:\n";
        if (webSearch)
        {
            const auto webSearchPluginName = webSearchPlugin.empty()
                ? std::string("dsh-web-search-plugin")
                : HarnessYamlScalar(HarnessFileUrl(webSearchPlugin));
            patch += "    - id: web\n"
                     "      name: '@deepseek-ai/dsh-web'\n"
                     "      config:\n"
                     "        searchProvider: dsh-web-search\n"
                     "        fetchProvider: http\n"
                     "    - id: dsh-web-search-plugin\n"
                     "      name: " + webSearchPluginName + "\n"
                     "      config:\n"
                     "        provider: tavily\n"
                     "        tavilyMode: keyless\n";
        }
        if (approvalPluginEnabled)
            patch += "    - id: maya-tool-approval\n"
                     "      name: " + HarnessYamlScalar(HarnessFileUrl(approvalPlugin)) + "\n";
        if (brokerToolsEnabled)
            patch += "    - id: maya-broker-mcp\n"
                 "      name: '@deepseek-ai/dsh-mcp-client'\n"
                 "      config:\n"
                 "        serverName: maya-broker\n"
                 "        transport: stdio\n"
                 "        command: " + HarnessYamlScalar(Utf8(brokerExecutable.wstring())) + "\n"
                 "        args:\n"
                 "          - --mcp-stdio\n"
                 "          - " + HarnessYamlScalar(std::to_string(mayaPort)) + "\n"
                 "        env: {}\n"
                 "        cwd: " + HarnessYamlScalar(Utf8(brokerExecutable.parent_path().wstring())) + "\n"
                 "        toolCallTimeoutMs: 10800000\n"
                 "        startupTimeoutMs: 30000\n"
                 "        closeTimeoutMs: 5000\n"
                 "        expandTemplates: false\n"
                 "        failOnStartupError: true\n"
                 "        toolLoading: eager\n";
    }
    if (denyTools)
        patch += "- insert:\n"
                 "    - id: preset-maya-no-tools\n"
                 "      name: '@deepseek-ai/dsh-agent-preset'\n"
                 "      config:\n"
                 "        id: maya-no-tools\n"
                 "        name: Maya (no tools)\n"
                 "        description: Chat with Maya's selected model without any tool plugins.\n"
                 "        order: 5\n"
                 "        plugins: []\n";
    return patch;
}

inline bool HarnessBrokerMcpReady(const Json &brokerStatus, bool brokerProcessPresent)
{
    if (!brokerProcessPresent || !brokerStatus.is_object()) return false;
    const auto state = brokerStatus.find("state");
    const auto lease = brokerStatus.find("media_lease");
    return state != brokerStatus.end() && state->is_string() && state->get<std::string>() == "ready" &&
           lease != brokerStatus.end() && lease->is_boolean() && !lease->get<bool>();
}

inline std::string HarnessSafeStartupDiagnostic(const std::string &line)
{
    std::string safe;
    safe.reserve(std::min<std::size_t>(line.size(), 512));
    for (const unsigned char c : line)
    {
        if (c == '\r' || c == '\n') continue;
        if (c < 0x20 && c != '\t') continue;
        safe.push_back(static_cast<char>(c));
        if (safe.size() >= 512) break;
    }
    while (!safe.empty() && std::isspace(static_cast<unsigned char>(safe.back()))) safe.pop_back();
    const auto first = safe.find_first_not_of(" \t");
    if (first == std::string::npos) return {};
    safe.erase(0, first);

    // The local launch URL is a bearer credential; suppress its whole line.
    if (!HarnessFindLaunchUrl(safe).empty()) return {};

    std::string lower = safe;
    std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    for (const auto *sensitive : {"token", "authorization", "bearer", "api_key", "api-key", "api key",
                                  "password", "secret", "cookie", "credential"})
        if (lower.find(sensitive) != std::string::npos) return {};
    return safe;
}

class HarnessOwnedSidecar
{
public:
    HarnessOwnedSidecar() = default;
    HarnessOwnedSidecar(const HarnessOwnedSidecar &) = delete;
    HarnessOwnedSidecar &operator=(const HarnessOwnedSidecar &) = delete;
    ~HarnessOwnedSidecar() { Stop(); }

    std::string EnsureStarted(const HarnessRuntimeFiles &files, const std::filesystem::path &home,
                              std::uint16_t mayaPort, const std::string &modelId,
                              std::uint32_t contextWindow, std::uint32_t maxTokens, bool imageInput,
                              bool reasoningEfforts, bool webSearch, bool mcp, bool denyTools,
                              const std::filesystem::path &brokerExecutable, bool brokerReady,
                              const std::wstring &apiKey)
    {
        std::lock_guard<std::mutex> startLock(startMutex_);
        if (files.node.empty() || files.cli.empty())
            throw std::runtime_error("The pinned DeepSeek Harness Windows runtime is not installed for Maya Win-Manager.");
        std::error_code ec;
        std::filesystem::create_directories(home, ec);
        if (ec) throw std::runtime_error("Could not create Maya's per-user Harness data folder.");
        const auto tempDirectory = home / L"tmp";
        ec.clear();
        std::filesystem::create_directories(tempDirectory, ec);
        if (ec) throw std::runtime_error("Could not create Harness's temporary folder under Maya user data.");
        ec.clear();
        const auto webProfile = home / L"profiles" / L"web";
        std::filesystem::create_directories(webProfile, ec);
        if (ec) throw std::runtime_error("Could not prepare Harness's web profile folder under Maya user data.");
        HarnessEnsureWebProfileBootstrapFiles(webProfile);
        const auto patchPath = home / L"manager" / L"maya-provider.yml";
        const auto webSearchPlugin = files.root / L"harness" / L"node_modules" /
                                     L"dsh-web-search-plugin" / L"lib" / L"index.js";
        if (webSearch && !std::filesystem::is_regular_file(webSearchPlugin, ec))
            throw std::runtime_error("The pinned Harness web-search provider entry point is missing.");
        ec.clear();
        const bool approvalPluginEnabled = !denyTools;
        const auto approvalPlugin = approvalPluginEnabled ? HarnessEnsureToolApprovalPlugin(home)
                                                           : std::filesystem::path();
        const auto patch = HarnessProviderRuntimePatch(mayaPort, modelId, imageInput, reasoningEfforts,
                                                       webSearch, mcp, denyTools, brokerExecutable, brokerReady,
                                                       approvalPlugin, contextWindow, maxTokens, webSearchPlugin);
        if (mcp && !denyTools)
        {
            ec.clear();
            if (!std::filesystem::is_regular_file(brokerExecutable, ec) || ec)
                throw std::runtime_error("The Maya Broker MCP executable is missing. Build or repair Maya Broker before enabling its Harness tools.");
        }
        if (IsProcessAlive())
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (!launchUrl_.empty() && activePatch_ == patch && activeRoot_ == files.root) return launchUrl_;
        }
        std::string verificationFailure;
        if (!HarnessVerifyPinnedRuntime(files, &verificationFailure))
            throw std::runtime_error("DeepSeek Harness runtime verification failed: " + verificationFailure);
        const auto launchNode = HarnessPrepareNodeForLaunch(files.node, home);
        Stop();
        WriteManagerPatch(patchPath, patch);
        const auto permission = denyTools ? L"read-only" : L"workspace-write";
        auto environment = HarnessBuildEnvironmentBlock(home.wstring(), tempDirectory.wstring(), permission, apiKey);
        const auto command = HarnessQuoteWindowsArgument(launchNode.wstring()) + L" " +
            HarnessQuoteWindowsArgument(files.cli.wstring()) + L" --profile web --patch " +
            HarnessQuoteWindowsArgument(patchPath.wstring()) +
            L" --no-open --host 127.0.0.1 --port 0";
        StartProcess(command, files.root.wstring(), environment);
        if (!environment.empty()) SecureZeroMemory(environment.data(), environment.size() * sizeof(wchar_t));
        auto url = WaitForLaunchUrl();
        { std::lock_guard<std::mutex> lock(mutex_); activePatch_ = patch; activeRoot_ = files.root; }
        return url;
    }

    bool Running() const noexcept { return IsProcessAlive(); }

#if defined(MAYA_HARNESS_MCP_TEST_DIAGNOSTICS)
    std::string DiagnosticOutput() const
    {
        std::lock_guard<std::mutex> lock(mutex_);
        return diagnosticOutput_;
    }
#endif

    std::string LaunchUrl() const
    {
        std::lock_guard<std::mutex> lock(mutex_);
        return process_ && WaitForSingleObject(process_, 0) == WAIT_TIMEOUT ? launchUrl_ : std::string();
    }

    void Stop() noexcept
    {
        std::lock_guard<std::mutex> stopLock(stopMutex_);
        HANDLE process = nullptr, job = nullptr, pipe = nullptr;
        { std::lock_guard<std::mutex> lock(mutex_); process = process_; job = job_; pipe = outputRead_; }
        if (job) TerminateJobObject(job, 0xD5);
        else if (process && WaitForSingleObject(process, 0) == WAIT_TIMEOUT) TerminateProcess(process, 0xD5);
        if (process) WaitForSingleObject(process, 5000);
        if (reader_.joinable())
        {
            CancelSynchronousIo((HANDLE)reader_.native_handle());
            if (pipe) CloseHandle(pipe);
            reader_.join();
        }
        { std::lock_guard<std::mutex> lock(mutex_);
          if (process_) CloseHandle(process_); if (job_) CloseHandle(job_);
          process_ = nullptr; job_ = nullptr; outputRead_ = nullptr;
          if (!launchUrl_.empty()) SecureZeroMemory(launchUrl_.data(), launchUrl_.size());
          launchUrl_.clear(); launchError_.clear(); lineBuffer_.clear(); startupDiagnostics_.clear();
          activePatch_.clear(); activeRoot_.clear(); }
    }

private:
    mutable std::mutex mutex_;
    std::mutex startMutex_, stopMutex_;
    std::condition_variable ready_;
    HANDLE process_ = nullptr, job_ = nullptr, outputRead_ = nullptr;
    std::thread reader_;
    std::string launchUrl_, launchError_, lineBuffer_, startupDiagnostics_, activePatch_;
#if defined(MAYA_HARNESS_MCP_TEST_DIAGNOSTICS)
    std::string diagnosticOutput_;
#endif
    std::filesystem::path activeRoot_;

    bool IsProcessAlive() const noexcept
    { std::lock_guard<std::mutex> lock(mutex_); return process_ && WaitForSingleObject(process_, 0) == WAIT_TIMEOUT; }

    static void WriteManagerPatch(const std::filesystem::path &path, const std::string &bytes)
    {
        std::error_code ec;
        std::filesystem::create_directories(path.parent_path(), ec);
        if (ec) throw std::runtime_error("Could not create the Maya Harness provider configuration folder.");
        if (std::filesystem::exists(path, ec) && !ec)
        {
            std::ifstream in(path, std::ios::binary);
            const std::string prior((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
            if (prior == bytes) return;
            if (prior.find("# Generated by Maya Win-Manager.") == std::string::npos)
                throw std::runtime_error("The reserved Maya Harness provider file contains user data; it was not overwritten.");
            SYSTEMTIME now{}; GetSystemTime(&now);
            wchar_t stamp[96]{};
            swprintf_s(stamp, L".before-%04u%02u%02uT%02u%02u%02u%03u-%lu-%08lx",
                now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute, now.wSecond, now.wMilliseconds,
                GetCurrentProcessId(), GetTickCount());
            auto backup = path; backup += stamp;
            if (!CopyFileW(path.c_str(), backup.c_str(), TRUE))
                throw std::runtime_error("Could not create a non-overwriting backup of the Harness provider file.");
            std::ifstream check(backup, std::ios::binary);
            const std::string copied((std::istreambuf_iterator<char>(check)), std::istreambuf_iterator<char>());
            if (copied != prior) throw std::runtime_error("Harness provider backup verification failed; the prior file was left intact.");
        }
        const auto temp = path.wstring() + L"." + std::to_wstring(GetCurrentProcessId()) + L"-" +
                          std::to_wstring(GetTickCount64()) + L".tmp";
        if (std::filesystem::exists(temp, ec) && !ec)
            throw std::runtime_error("The unique temporary Harness provider file already exists.");
        { std::ofstream out(temp, std::ios::binary | std::ios::out);
          if (!out || !out.write(bytes.data(), static_cast<std::streamsize>(bytes.size())) || !out.flush())
              throw std::runtime_error("Could not write the Maya Harness provider configuration."); }
        if (!MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
            throw std::runtime_error("Could not activate the Maya Harness provider configuration.");
    }

    void StartProcess(const std::wstring &command, const std::wstring &workingDirectory,
                      const std::vector<wchar_t> &environment)
    {
        SECURITY_ATTRIBUTES sa{sizeof(sa), nullptr, TRUE};
        HANDLE readPipe = nullptr, writePipe = nullptr;
        if (!CreatePipe(&readPipe, &writePipe, &sa, 0) || !SetHandleInformation(readPipe, HANDLE_FLAG_INHERIT, 0))
        {
            if (readPipe) CloseHandle(readPipe); if (writePipe) CloseHandle(writePipe);
            throw std::runtime_error("Could not prepare hidden Harness output capture.");
        }
        HANDLE nullInput = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa,
                                       OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (nullInput == INVALID_HANDLE_VALUE)
        { CloseHandle(readPipe); CloseHandle(writePipe); throw std::runtime_error("Could not prepare hidden Harness input."); }
        STARTUPINFOW startup{}; startup.cb = sizeof(startup);
        startup.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
        startup.wShowWindow = SW_HIDE; startup.hStdInput = nullInput;
        startup.hStdOutput = writePipe; startup.hStdError = writePipe;
        PROCESS_INFORMATION pi{}; std::wstring mutableCommand = command;
        const BOOL created = CreateProcessW(nullptr, mutableCommand.data(), nullptr, nullptr, TRUE,
            CREATE_NO_WINDOW | CREATE_UNICODE_ENVIRONMENT, const_cast<wchar_t *>(environment.data()),
            workingDirectory.c_str(), &startup, &pi);
        CloseHandle(nullInput); CloseHandle(writePipe);
        if (!created) { CloseHandle(readPipe); throw std::runtime_error("Could not start the hidden DeepSeek Harness sidecar."); }
        HANDLE job = CreateJobObjectW(nullptr, nullptr);
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
        limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        const bool assigned = job && SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits, sizeof(limits)) &&
                              AssignProcessToJobObject(job, pi.hProcess);
        if (!assigned)
        {
            if (job) CloseHandle(job); TerminateProcess(pi.hProcess, 0xD5); WaitForSingleObject(pi.hProcess, 5000);
            CloseHandle(pi.hThread); CloseHandle(pi.hProcess); CloseHandle(readPipe);
            throw std::runtime_error("Could not attach the Harness sidecar to Maya Win-Manager's owned process job.");
        }
        CloseHandle(pi.hThread);
        { std::lock_guard<std::mutex> lock(mutex_); process_ = pi.hProcess; job_ = job; outputRead_ = readPipe;
          launchUrl_.clear(); launchError_.clear(); lineBuffer_.clear(); startupDiagnostics_.clear(); }
        reader_ = std::thread([this, readPipe] { ReadOutput(readPipe); });
    }

    void ReadOutput(HANDLE pipe)
    {
        char buffer[4096];
        for (;;)
        {
            DWORD received = 0;
            if (!ReadFile(pipe, buffer, sizeof(buffer), &received, nullptr) || received == 0) break;
            std::lock_guard<std::mutex> lock(mutex_);
#if defined(MAYA_HARNESS_MCP_TEST_DIAGNOSTICS)
            diagnosticOutput_.append(buffer, received);
            if (diagnosticOutput_.size() > 32768)
                diagnosticOutput_.erase(0, diagnosticOutput_.size() - 32768);
#endif
            lineBuffer_.append(buffer, received);
            for (;;)
            {
                const auto newline = lineBuffer_.find('\n'); if (newline == std::string::npos) break;
                const auto line = lineBuffer_.substr(0, newline + 1); lineBuffer_.erase(0, newline + 1);
                if (launchUrl_.empty())
                {
                    const auto url = HarnessFindLaunchUrl(line);
                    if (!url.empty()) { launchUrl_ = url; ready_.notify_all(); }
                    else
                    {
                        const auto safe = HarnessSafeStartupDiagnostic(line);
                        if (!safe.empty() && startupDiagnostics_.size() < 2048)
                        {
                            if (!startupDiagnostics_.empty()) startupDiagnostics_ += " | ";
                            startupDiagnostics_ += safe.substr(0, 2048 - startupDiagnostics_.size());
                        }
                    }
                }
            }
            if (lineBuffer_.size() > 8192) lineBuffer_.erase(0, lineBuffer_.size() - 4096);
        }
        std::lock_guard<std::mutex> lock(mutex_);
        if (launchUrl_.empty())
        {
            launchError_ = "The Harness sidecar exited before reporting its authenticated local endpoint.";
            if (!startupDiagnostics_.empty()) launchError_ += " Startup output: " + startupDiagnostics_;
        }
        ready_.notify_all();
    }

    std::string WaitForLaunchUrl()
    {
        std::unique_lock<std::mutex> lock(mutex_);
        const bool signaled = ready_.wait_for(lock, std::chrono::seconds(45), [this] {
            return !launchUrl_.empty() || !launchError_.empty();
        });
        if (!signaled) { lock.unlock(); Stop(); throw std::runtime_error("DeepSeek Harness did not become ready within 45 seconds."); }
        if (launchUrl_.empty())
        {
            const auto error = launchError_.empty() ? "DeepSeek Harness exited before it became ready." : launchError_;
            lock.unlock(); Stop(); throw std::runtime_error(error);
        }
        return launchUrl_;
    }
};
