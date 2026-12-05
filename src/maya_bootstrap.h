#pragma once

#include <windows.h>
#include <winhttp.h>
#include <aclapi.h>
#include <accctrl.h>
#include <shellapi.h>
#include <filesystem>
#include <fstream>
#include <functional>
#include <string>
#include <vector>
#include <algorithm>
#include <array>
#include <cwctype>
#include <stdexcept>
#include <shlobj.h>
#include "runtime.h"
#include "native/update_preflight.h"
#include "native/maya_install_policy.h"

struct MayaBootstrapRelease
{
    std::string tag;
    std::filesystem::path staging;
    std::filesystem::path source;
    std::string report;
    bool ready = false;
};

struct MayaBootstrapInstallResult
{
    std::string status;
    std::string profile;
    std::string model;
};

struct MayaBootstrapHttpHandle
{
    HINTERNET value = nullptr;
    MayaBootstrapHttpHandle() = default;
    explicit MayaBootstrapHttpHandle(HINTERNET handle) : value(handle) {}
    MayaBootstrapHttpHandle(const MayaBootstrapHttpHandle &) = delete;
    MayaBootstrapHttpHandle &operator=(const MayaBootstrapHttpHandle &) = delete;
    ~MayaBootstrapHttpHandle() { if (value) WinHttpCloseHandle(value); }
};

inline std::wstring MayaBootstrapQuote(const std::wstring &value)
{
    std::wstring out = L"\"";
    size_t slashes = 0;
    for (wchar_t ch : value)
    {
        if (ch == L'\\') { ++slashes; continue; }
        if (ch == L'\"') out.append(slashes * 2 + 1, L'\\');
        else out.append(slashes, L'\\');
        out += ch;
        slashes = 0;
    }
    out.append(slashes * 2, L'\\');
    out += L'\"';
    return out;
}

inline std::string MayaBootstrapUtf8(const std::wstring &value)
{
    if (value.empty()) return {};
    const int size = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value.data(),
                                         static_cast<int>(value.size()), nullptr, 0, nullptr, nullptr);
    if (size <= 0) return {};
    std::string result(static_cast<size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value.data(), static_cast<int>(value.size()),
                        result.data(), size, nullptr, nullptr);
    return result;
}

inline std::wstring MayaBootstrapWide(const std::string &value)
{
    if (value.empty()) return {};
    const int size = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(),
                                         static_cast<int>(value.size()), nullptr, 0);
    if (size <= 0) return {};
    std::wstring result(static_cast<size_t>(size), L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(), static_cast<int>(value.size()),
                        result.data(), size);
    return result;
}

inline DWORD MayaBootstrapHttp(const wchar_t *host, const std::wstring &path,
                               const std::function<bool(const char *, DWORD)> &consume)
{
    MayaBootstrapHttpHandle session(WinHttpOpen(L"Maya Win-Manager installer",
        WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0));
    if (!session.value) throw std::runtime_error("Cannot open the Windows HTTPS client.");
    WinHttpSetTimeouts(session.value, 15000, 15000, 60000, 60000);
    MayaBootstrapHttpHandle connection(WinHttpConnect(session.value, host, INTERNET_DEFAULT_HTTPS_PORT, 0));
    if (!connection.value) throw std::runtime_error("Cannot connect to the Project Maya download host.");
    MayaBootstrapHttpHandle request(WinHttpOpenRequest(connection.value, L"GET", path.c_str(), nullptr,
        WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE));
    if (!request.value) throw std::runtime_error("Cannot create the Project Maya download request.");
    const wchar_t headers[] = L"User-Agent: MayaWinManager/0.0.4\r\nAccept: application/vnd.github+json\r\n";
    if (!WinHttpAddRequestHeaders(request.value, headers, static_cast<DWORD>(-1L), WINHTTP_ADDREQ_FLAG_ADD) ||
        !WinHttpSendRequest(request.value, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) ||
        !WinHttpReceiveResponse(request.value, nullptr))
        throw std::runtime_error("Could not reach GitHub. Check the internet connection and try again.");

    DWORD status = 0, statusSize = sizeof(status);
    if (!WinHttpQueryHeaders(request.value, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                             WINHTTP_HEADER_NAME_BY_INDEX, &status, &statusSize, WINHTTP_NO_HEADER_INDEX))
        throw std::runtime_error("GitHub returned no HTTP status for the Maya download.");
    if (status != 200)
        throw std::runtime_error("GitHub returned HTTP " + std::to_string(status) + " for the Maya download.");

    char buffer[65536];
    for (;;)
    {
        DWORD received = 0;
        if (!WinHttpReadData(request.value, buffer, sizeof(buffer), &received))
            throw std::runtime_error("The Maya download was interrupted while reading its response.");
        if (!received) break;
        if (!consume(buffer, received))
            throw std::runtime_error("The Maya download exceeded a safety limit or could not be written.");
    }
    return status;
}

inline std::filesystem::path MayaBootstrapLocalDataRoot()
{
    wchar_t local[32768]{};
    const DWORD count = GetEnvironmentVariableW(L"LOCALAPPDATA", local, static_cast<DWORD>(std::size(local)));
    if (!count || count >= std::size(local))
        throw std::runtime_error("Windows did not provide a usable LOCALAPPDATA path for install staging.");
    return std::filesystem::path(local) / L"MayaXS" / L"WinManager" / L"InstallStaging";
}

inline std::string MayaBootstrapLatestTag()
{
    std::string response;
    MayaBootstrapHttp(L"api.github.com", L"/repos/mw00/project-maya/releases/latest",
        [&](const char *bytes, DWORD count) {
            if (response.size() + count > 2 * 1024 * 1024) return false;
            response.append(bytes, count);
            return true;
        });
    const auto release = Json::parse(response, nullptr, false);
    if (!release.is_object() || !release.contains("tag_name") || !release["tag_name"].is_string())
        throw std::runtime_error("GitHub's latest Project Maya release response is invalid.");
    const auto tag = release["tag_name"].get<std::string>();
    if (tag.empty() || tag.size() > 80 || !std::all_of(tag.begin(), tag.end(), [](unsigned char ch) {
            return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
                   (ch >= '0' && ch <= '9') || ch == '.' || ch == '_' || ch == '-';
        }))
        throw std::runtime_error("GitHub returned an unsafe Project Maya release tag.");
    return tag;
}

inline std::filesystem::path MayaBootstrapFindSource(const std::filesystem::path &root)
{
    std::error_code error;
    if (std::filesystem::is_regular_file(root / L"maya.py", error) &&
        std::filesystem::is_regular_file(root / L"START-MAYA.bat", error)) return root;
    for (std::filesystem::directory_iterator item(root, error), end; !error && item != end; item.increment(error))
    {
        if (!item->is_directory(error) || error) continue;
        const auto candidate = item->path();
        if (std::filesystem::is_regular_file(candidate / L"maya.py", error) &&
            std::filesystem::is_regular_file(candidate / L"START-MAYA.bat", error)) return candidate;
    }
    return {};
}

inline DWORD MayaBootstrapRunTar(const std::filesystem::path &archive,
                                 const std::filesystem::path &destination)
{
    std::array<wchar_t, MAX_PATH> system{};
    const UINT count = GetSystemDirectoryW(system.data(), static_cast<UINT>(system.size()));
    if (!count || count >= system.size())
        throw std::runtime_error("Windows tar.exe is missing. Install the Windows 10/11 command-line tools, then retry.");
    const auto tar = std::filesystem::path(system.data()) / L"tar.exe";
    if (!std::filesystem::is_regular_file(tar))
        throw std::runtime_error("Windows tar.exe is missing. Install the Windows 10/11 command-line tools, then retry.");
    std::wstring command = MayaBootstrapQuote(tar.wstring()) + L" -xf " + MayaBootstrapQuote(archive.wstring()) +
                          L" -C " + MayaBootstrapQuote(destination.wstring());
    STARTUPINFOW startup{sizeof(startup)};
    startup.dwFlags = STARTF_USESHOWWINDOW;
    startup.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(tar.c_str(), command.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW,
                        nullptr, destination.c_str(), &startup, &process))
        throw std::runtime_error("Could not start Windows tar.exe to extract Project Maya.");
    CloseHandle(process.hThread);
    const DWORD wait = WaitForSingleObject(process.hProcess, 15U * 60U * 1000U);
    DWORD exitCode = 1;
    if (wait == WAIT_OBJECT_0) GetExitCodeProcess(process.hProcess, &exitCode);
    else TerminateProcess(process.hProcess, ERROR_TIMEOUT);
    CloseHandle(process.hProcess);
    if (wait != WAIT_OBJECT_0) throw std::runtime_error("Project Maya source extraction timed out after 15 minutes.");
    if (exitCode != 0) throw std::runtime_error("Windows tar.exe could not extract the Project Maya release archive.");
    return exitCode;
}

inline void MayaBootstrapDownloadArchive(const std::string &tag, const std::filesystem::path &archive)
{
    HANDLE file = CreateFileW(archive.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
                              FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        throw std::runtime_error("Cannot create the Maya source archive in the install staging folder.");
    unsigned long long bytesWritten = 0;
    try
    {
        const auto path = L"/mw00/project-maya/zip/refs/tags/" + MayaBootstrapWide(tag);
        MayaBootstrapHttp(L"codeload.github.com", path, [&](const char *bytes, DWORD count) {
            constexpr unsigned long long maxArchiveBytes = 2ULL * 1024ULL * 1024ULL * 1024ULL;
            if (bytesWritten + count > maxArchiveBytes) return false;
            DWORD offset = 0;
            while (offset < count)
            {
                DWORD written = 0;
                if (!WriteFile(file, bytes + offset, count - offset, &written, nullptr) || !written) return false;
                offset += written;
            }
            bytesWritten += count;
            return true;
        });
    }
    catch (...)
    {
        CloseHandle(file);
        throw;
    }
    CloseHandle(file);
    if (bytesWritten < 1024 * 1024)
        throw std::runtime_error("The Project Maya release archive was unexpectedly small; refusing to extract it.");
}

inline MayaBootstrapRelease MayaBootstrapPrepare(const std::function<std::string(const std::filesystem::path &)> &check)
{
    MayaBootstrapRelease result;
    result.tag = MayaBootstrapLatestTag();
    result.staging = MayaBootstrapLocalDataRoot() / MayaBootstrapWide(result.tag);
    std::error_code error;
    std::filesystem::create_directories(result.staging, error);
    if (error) throw std::runtime_error("Cannot create Maya's per-user install staging folder: " + error.message());

    result.source = MayaBootstrapFindSource(result.staging);
    if (result.source.empty())
    {
        const auto serial = std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount64());
        const auto archive = result.staging / (L"project-maya-" + MayaBootstrapWide(result.tag) + L"-" + serial + L".zip");
        MayaBootstrapDownloadArchive(result.tag, archive);
        const auto extracted = result.staging / (L"extract-" + serial);
        std::filesystem::create_directory(extracted, error);
        if (error) throw std::runtime_error("Cannot create a fresh Maya source extraction folder: " + error.message());
        MayaBootstrapRunTar(archive, extracted);
        result.source = MayaBootstrapFindSource(extracted);
        if (result.source.empty()) throw std::runtime_error("The downloaded Project Maya release did not contain maya.py and START-MAYA.bat.");
    }

    result.report = "Project Maya release: " + result.tag + "\r\nSource staged under: " +
                    MayaBootstrapUtf8(result.source.wstring()) + "\r\n\r\n" + check(result.source);
    result.ready = result.report.find("Fresh-install prerequisites: PASS") != std::string::npos;
    return result;
}

inline bool MayaBootstrapFileIdentical(const std::filesystem::path &a, const std::filesystem::path &b)
{
    std::error_code error;
    const auto leftSize = std::filesystem::file_size(a, error);
    if (error) return false;
    const auto rightSize = std::filesystem::file_size(b, error);
    if (error || leftSize != rightSize) return false;
    std::ifstream left(a, std::ios::binary), right(b, std::ios::binary);
    if (!left || !right) return false;
    char first[65536], second[65536];
    for (;;)
    {
        left.read(first, sizeof(first));
        right.read(second, sizeof(second));
        const auto n1 = left.gcount(), n2 = right.gcount();
        if (n1 != n2 || !std::equal(first, first + n1, second)) return false;
        if (left.eof() || right.eof()) return left.eof() && right.eof();
        if (!left || !right) return false;
    }
}

inline void MayaBootstrapCopyTree(const std::filesystem::path &source, const std::filesystem::path &target)
{
    std::error_code error;
    const auto status = std::filesystem::symlink_status(source, error);
    if (error) throw std::runtime_error("Cannot inspect staged Maya file: " + error.message());
    if (std::filesystem::is_directory(status))
    {
        std::filesystem::create_directories(target, error);
        if (error) throw std::runtime_error("Cannot create Maya install directory: " + MayaBootstrapUtf8(target.wstring()) + " (" + error.message() + ")");
        for (std::filesystem::directory_iterator item(source, error), end; !error && item != end; item.increment(error))
        {
            if (item->path().filename() == L".git" || item->path().filename() == L"__pycache__") continue;
            MayaBootstrapCopyTree(item->path(), target / item->path().filename());
        }
        if (error) throw std::runtime_error("Cannot read staged Maya source: " + error.message());
        return;
    }
    if (!std::filesystem::is_regular_file(status))
        throw std::runtime_error("The Project Maya archive contains an unsupported file type: " + MayaBootstrapUtf8(source.wstring()));
    if (std::filesystem::exists(target, error))
    {
        if (!error && MayaBootstrapFileIdentical(source, target)) return;
        throw std::runtime_error("A different file already exists at the Maya install destination: " + MayaBootstrapUtf8(target.wstring()));
    }
    std::filesystem::copy_file(source, target, std::filesystem::copy_options::none, error);
    if (error) throw std::runtime_error("Could not copy Maya file to " + MayaBootstrapUtf8(target.wstring()) + ": " + error.message());
}

inline std::wstring MayaBootstrapLower(std::wstring value)
{
    std::transform(value.begin(), value.end(), value.begin(), [](wchar_t ch) { return static_cast<wchar_t>(towlower(ch)); });
    return value;
}

inline bool MayaBootstrapPathUnderProgramFiles(const std::filesystem::path &path)
{
    PWSTR programFiles = nullptr;
    if (FAILED(SHGetKnownFolderPath(FOLDERID_ProgramFiles, KF_FLAG_DEFAULT, nullptr, &programFiles)) || !programFiles)
        return false;
    auto root = std::filesystem::path(programFiles).lexically_normal().wstring();
    CoTaskMemFree(programFiles);
    auto candidate = path.lexically_normal().wstring();
    if (candidate.size() < root.size()) return false;
    const auto prefix = MayaBootstrapLower(candidate.substr(0, root.size()));
    root = MayaBootstrapLower(root);
    return prefix == root && candidate.size() > root.size() && candidate[root.size()] == L'\\';
}

inline bool MayaBootstrapGrantUserAccess(const std::filesystem::path &path)
{
    PACL oldDacl = nullptr;
    PSECURITY_DESCRIPTOR descriptor = nullptr;
    const DWORD query = GetNamedSecurityInfoW(const_cast<LPWSTR>(path.c_str()), SE_FILE_OBJECT,
        DACL_SECURITY_INFORMATION, nullptr, nullptr, &oldDacl, nullptr, &descriptor);
    if (query != ERROR_SUCCESS) return false;
    HANDLE token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) { LocalFree(descriptor); return false; }
    DWORD bytes = 0;
    GetTokenInformation(token, TokenUser, nullptr, 0, &bytes);
    std::vector<unsigned char> tokenData(bytes);
    if (!bytes || !GetTokenInformation(token, TokenUser, tokenData.data(), bytes, &bytes))
    {
        CloseHandle(token); LocalFree(descriptor); return false;
    }
    const auto user = reinterpret_cast<TOKEN_USER *>(tokenData.data());
    EXPLICIT_ACCESSW access{};
    access.grfAccessPermissions = FILE_ALL_ACCESS;
    access.grfAccessMode = GRANT_ACCESS;
    access.grfInheritance = OBJECT_INHERIT_ACE | CONTAINER_INHERIT_ACE;
    access.Trustee.TrusteeForm = TRUSTEE_IS_SID;
    access.Trustee.TrusteeType = TRUSTEE_IS_USER;
    access.Trustee.ptstrName = static_cast<LPWSTR>(user->User.Sid);
    PACL updatedDacl = nullptr;
    const DWORD merge = SetEntriesInAclW(1, &access, oldDacl, &updatedDacl);
    CloseHandle(token);
    if (merge != ERROR_SUCCESS) { LocalFree(descriptor); return false; }
    const DWORD applied = SetNamedSecurityInfoW(const_cast<LPWSTR>(path.c_str()), SE_FILE_OBJECT,
        DACL_SECURITY_INFORMATION, nullptr, nullptr, updatedDacl, nullptr);
    LocalFree(updatedDacl);
    LocalFree(descriptor);
    return applied == ERROR_SUCCESS;
}

inline bool MayaBootstrapProvisionRoot(const std::filesystem::path &root)
{
    if (!MayaBootstrapPathUnderProgramFiles(root)) return false;
    std::error_code error;
    std::filesystem::create_directories(root, error);
    return !error && MayaBootstrapGrantUserAccess(root);
}

inline bool MayaBootstrapProvisionRootElevated(const std::filesystem::path &root,
                                               const std::filesystem::path &worker)
{
    if (!MayaBootstrapPathUnderProgramFiles(root)) return false;
    SHELLEXECUTEINFOW execute{sizeof(execute)};
    execute.fMask = SEE_MASK_NOCLOSEPROCESS;
    execute.lpVerb = L"runas";
    execute.lpFile = worker.c_str();
    const auto parameters = L"--provision-maya-root " + MayaBootstrapQuote(root.wstring());
    execute.lpParameters = parameters.c_str();
    execute.nShow = SW_HIDE;
    if (!ShellExecuteExW(&execute) || !execute.hProcess)
    {
        if (GetLastError() == ERROR_CANCELLED)
            throw std::runtime_error("Program Files needs one-time folder permission. The Maya install was not started because UAC was cancelled.");
        throw std::runtime_error("Windows could not start the temporary Maya folder-permission helper.");
    }
    const DWORD wait = WaitForSingleObject(execute.hProcess, 60000);
    DWORD exitCode = 1;
    if (wait == WAIT_OBJECT_0) GetExitCodeProcess(execute.hProcess, &exitCode);
    else TerminateProcess(execute.hProcess, ERROR_TIMEOUT);
    CloseHandle(execute.hProcess);
    if (wait != WAIT_OBJECT_0 || exitCode != 0)
        throw std::runtime_error("The elevated Maya folder-permission helper failed; Maya was not installed.");
    return true;
}

inline void MayaBootstrapPrepareTarget(const std::filesystem::path &root,
                                       const std::filesystem::path &worker)
{
    if (MayaBootstrapPathUnderProgramFiles(root))
    {
        MayaBootstrapProvisionRootElevated(root, worker);
        return;
    }
    std::error_code error;
    std::filesystem::create_directories(root, error);
    if (error) throw std::runtime_error("Cannot create the selected Maya folder. Choose a folder writable by this Windows account: " + error.message());
}

inline void MayaBootstrapCopyManagerPackage(const std::filesystem::path &source,
                                            const std::filesystem::path &targetRoot)
{
    const auto destination = NativeMayaManagerDirectory(targetRoot);
    if (MayaBootstrapLower(std::filesystem::absolute(source).lexically_normal().wstring()) ==
        MayaBootstrapLower(std::filesystem::absolute(destination).lexically_normal().wstring())) return;
    if (std::filesystem::exists(destination / L"MayaNative.exe"))
        throw std::runtime_error("The selected Maya folder already contains a Win-Manager installation; choose a fresh Maya folder instead of overwriting it.");

    std::filesystem::create_directories(destination);
    for (const auto *name : {L"MayaNative.exe", L"MayaManagerWorker.exe", L"VERSION", L"LICENSE",
                             L"README.md", L"CHANGELOG.md", L"REQUIREMENTS.md"})
    {
        const auto file = source / name;
        if (!std::filesystem::is_regular_file(file))
        {
            if (wcscmp(name, L"README.md") == 0 || wcscmp(name, L"CHANGELOG.md") == 0 ||
                wcscmp(name, L"REQUIREMENTS.md") == 0 || wcscmp(name, L"LICENSE") == 0) continue;
            throw std::runtime_error("The Win-Manager release package is missing " + MayaBootstrapUtf8(name) + ".");
        }
        MayaBootstrapCopyTree(file, destination / name);
    }
    const auto managerSources = source / L"src";
    if (!std::filesystem::is_directory(managerSources))
        throw std::runtime_error("The Win-Manager release package is missing its native source and Broker build dependencies.");
    MayaBootstrapCopyTree(managerSources, destination / L"src");

    const auto brokerSources = source / L"Broker" / L"src";
    if (!std::filesystem::is_directory(brokerSources))
        throw std::runtime_error("The Win-Manager release package is missing the native Broker source.");
    MayaBootstrapCopyTree(brokerSources, destination / L"Broker" / L"src");
    for (const auto *name : {L"build.ps1", L"build-media.ps1"})
    {
        const auto file = source / L"Broker" / name;
        if (std::filesystem::is_regular_file(file)) MayaBootstrapCopyTree(file, destination / L"Broker" / name);
    }
}

inline bool MayaBootstrapTargetHasOnlyManager(const std::filesystem::path &root)
{
    std::error_code error;
    if (!std::filesystem::exists(root, error)) return !error;
    bool managerFound = false;
    for (std::filesystem::directory_iterator item(root, error), end; !error && item != end; item.increment(error))
    {
        if (!NativeMayaManagerDirectoryName(item->path()) || managerFound) return false;
        managerFound = true;
    }
    return !error;
}

inline std::filesystem::path MayaBootstrapFirstProfile(const std::filesystem::path &root)
{
    std::vector<std::filesystem::path> profiles;
    std::error_code error;
    for (std::filesystem::directory_iterator item(root, error), end; !error && item != end; item.increment(error))
        if (item->is_regular_file(error) && !error && MayaInstalledModelConfigName(item->path().filename().wstring()))
            profiles.push_back(item->path().filename());
    if (error) throw std::runtime_error("Cannot find the model profile created by Maya setup: " + error.message());
    std::sort(profiles.begin(), profiles.end());
    if (profiles.empty()) throw std::runtime_error("Maya setup completed but did not create a loadable maya-*.json model profile.");
    return profiles.front();
}

inline MayaBootstrapInstallResult MayaBootstrapInstallAndStart(
    const std::filesystem::path &root, const std::filesystem::path &managerSource,
    const std::filesystem::path &worker, const MayaBootstrapRelease &release,
    const std::function<std::string(const std::filesystem::path &)> &check)
{
    if (!release.ready || release.source.empty())
        throw std::runtime_error("Project Maya's source/dependency preflight did not pass; no installation was started.");
    if (!MayaBootstrapTargetHasOnlyManager(root))
        throw std::runtime_error("The selected folder is not empty. Maya setup will not overwrite files; choose a new Maya folder.");
    const auto managerDestination = NativeMayaManagerDirectory(root);
    if (MayaBootstrapLower(std::filesystem::absolute(managerSource).lexically_normal().wstring()) !=
            MayaBootstrapLower(std::filesystem::absolute(managerDestination).lexically_normal().wstring()) &&
        std::filesystem::exists(managerDestination / L"MayaNative.exe"))
        throw std::runtime_error("A different Win-Manager already exists in the selected Maya folder. Start the Manager from that folder or choose a fresh Maya destination.");

    MayaBootstrapPrepareTarget(root, worker);
    MayaBootstrapCopyTree(release.source, root);
    MayaBootstrapCopyManagerPackage(managerSource, root);
    const auto localCheck = check(root);
    if (localCheck.find("Fresh-install prerequisites: PASS") == std::string::npos)
        throw std::runtime_error("The selected Maya destination failed its own hardware/toolchain check after source copy. Review this report and retry:\r\n" + localCheck);

    const auto launcher = root / L"START-MAYA.bat";
    const auto modelFolder = root / L"models";
    const auto args = L"--setup --models-dir " + MayaBootstrapQuote(modelFolder.wstring());
    SHELLEXECUTEINFOW execute{sizeof(execute)};
    execute.fMask = SEE_MASK_NOCLOSEPROCESS;
    execute.lpVerb = L"open";
    execute.lpFile = launcher.c_str();
    execute.lpParameters = args.c_str();
    execute.lpDirectory = root.c_str();
    execute.nShow = SW_SHOWNORMAL;
    if (!ShellExecuteExW(&execute) || !execute.hProcess)
        throw std::runtime_error("Windows could not open Maya's interactive setup from the installed checkout.");

    const DWORD wait = WaitForSingleObject(execute.hProcess, 8U * 60U * 60U * 1000U);
    DWORD exitCode = 1;
    if (wait == WAIT_OBJECT_0) GetExitCodeProcess(execute.hProcess, &exitCode);
    else TerminateProcess(execute.hProcess, ERROR_TIMEOUT);
    CloseHandle(execute.hProcess);
    if (wait != WAIT_OBJECT_0)
        throw std::runtime_error("Maya setup exceeded eight hours. Its files remain in place; check the setup window/log before retrying.");
    if (exitCode != 0)
        throw std::runtime_error("Maya setup exited with code " + std::to_string(exitCode) + ". The source and logs remain available for diagnosis.");

    const auto profile = MayaBootstrapFirstProfile(root);
    Configuration configuration(root, profile);
    MayaRuntime runtime(root, configuration.port, profile);
    const auto startStatus = runtime.Start();
    return {"Maya " + release.tag + " setup completed and the selected model is running. " + MayaBootstrapUtf8(startStatus),
            MayaBootstrapUtf8(profile.wstring()), MayaBootstrapUtf8(configuration.model)};
}
