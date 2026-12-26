#pragma once

#include "authenticode.h"
#include <windows.h>
#include <winhttp.h>
#include <aclapi.h>
#include <accctrl.h>
#include <sddl.h>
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
#include <map>
#include <cstdint>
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
    std::string mayaRoot;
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

inline std::wstring MayaBootstrapLower(std::wstring value);
inline bool MayaBootstrapPathHasNoReparsePoints(const std::filesystem::path &path);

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
    const wchar_t headers[] = L"User-Agent: MayaWinManager/0.0.6-dev\r\nAccept: application/vnd.github+json\r\n";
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

inline bool MayaBootstrapPathHasNoReparsePoints(const std::filesystem::path &path);

inline std::filesystem::path MayaBootstrapStagingRoot(const std::filesystem::path &writableDataRoot)
{
    if (writableDataRoot.empty() || !writableDataRoot.is_absolute())
        throw std::runtime_error("Maya install staging needs an absolute Win-Manager data path.");
    return writableDataRoot / L"builds" / L"install-staging";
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
    auto isSource = [](const std::filesystem::path &candidate)
    {
        std::error_code mayaError, launcherError;
        return std::filesystem::is_regular_file(candidate / L"maya.py", mayaError) &&
               std::filesystem::is_regular_file(candidate / L"START-MAYA.bat", launcherError);
    };
    if (isSource(root)) return root;
    for (std::filesystem::directory_iterator item(root, error), end; !error && item != end; item.increment(error))
    {
        const auto candidate = item->path();
        const DWORD attributes = GetFileAttributesW(candidate.c_str());
        if (attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_REPARSE_POINT)) continue;
        std::error_code directoryError;
        if (!std::filesystem::is_directory(candidate, directoryError) || directoryError) continue;
        if (isSource(candidate)) return candidate;
        std::error_code nestedError;
        for (std::filesystem::directory_iterator nested(candidate, nestedError), nestedEnd;
             !nestedError && nested != nestedEnd; nested.increment(nestedError))
        {
            const auto nestedCandidate = nested->path();
            const DWORD nestedAttributes = GetFileAttributesW(nestedCandidate.c_str());
            if (nestedAttributes == INVALID_FILE_ATTRIBUTES || (nestedAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) continue;
            std::error_code nestedDirectoryError;
            if (!std::filesystem::is_directory(nestedCandidate, nestedDirectoryError) || nestedDirectoryError) continue;
            if (isSource(nestedCandidate)) return nestedCandidate;
        }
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

inline MayaBootstrapRelease MayaBootstrapStageRelease(const std::string &tag,
                                                       const std::filesystem::path &stagingRoot)
{
    MayaBootstrapRelease result;
    result.tag = tag;
    if (tag.empty() || tag.size() > 80 || !std::all_of(tag.begin(), tag.end(), [](unsigned char ch) {
            return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
                   (ch >= '0' && ch <= '9') || ch == '.' || ch == '_' || ch == '-';
        }))
        throw std::runtime_error("GitHub returned an unsafe Project Maya release tag.");
    if (stagingRoot.empty() || !stagingRoot.is_absolute() ||
        !MayaBootstrapPathHasNoReparsePoints(stagingRoot))
        throw std::runtime_error("The Maya install staging path is invalid or crosses a reparse point.");
    result.staging = stagingRoot / MayaBootstrapWide(result.tag);
    std::error_code error;
    std::filesystem::create_directories(result.staging, error);
    if (error)
        throw std::runtime_error("Cannot create a Maya install staging folder under Win-Manager data: " + error.message());
    if (!MayaBootstrapPathHasNoReparsePoints(result.staging))
        throw std::runtime_error("The Maya install staging folder crosses a reparse point.");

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
    return result;
}

inline MayaBootstrapRelease MayaBootstrapPrepare(
    const std::filesystem::path &stagingRoot,
    const std::function<std::string(const std::filesystem::path &)> &check)
{
    auto result = MayaBootstrapStageRelease(MayaBootstrapLatestTag(), stagingRoot);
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

inline bool MayaBootstrapPreserveUpdatePath(const std::filesystem::path &relative)
{
    if (relative.empty() || relative.is_absolute() || relative.has_root_name() || relative.has_root_directory()) return true;
    const auto first = MayaBootstrapLower((*relative.begin()).wstring());
    for (const wchar_t *name : {L".git", L".venv", L"build", L"build-vision", L"third_party", L"models",
                                L"builds", L"mayaupdates"})
        if (first == name || NativeMayaManagerDirectoryName(*relative.begin())) return true;
    const auto filename = relative.filename();
    const auto lower = MayaBootstrapLower(filename.wstring());
    if (MayaInstalledModelConfigName(filename.wstring()) || lower == L".maya-switch.json" ||
        lower == L".maya-delete.json" || lower == L"maya-setup.log" || lower == L"maya-mtp-calibration.log" ||
        lower == L"build-maya.bat" || (lower.rfind(L"run-maya-", 0) == 0) ||
        (filename.has_extension() && MayaBootstrapLower(filename.extension().wstring()) == L".log")) return true;
    return false;
}

struct MayaBootstrapReleaseFile
{
    std::filesystem::path relative;
    std::filesystem::path full;
};

using MayaBootstrapReleaseFiles = std::map<std::wstring, MayaBootstrapReleaseFile>;

inline MayaBootstrapReleaseFiles MayaBootstrapCollectReleaseFiles(const std::filesystem::path &sourceRoot)
{
    std::error_code error;
    if (!std::filesystem::is_directory(sourceRoot, error) || error || !MayaBootstrapPathHasNoReparsePoints(sourceRoot))
        throw std::runtime_error("The staged Project Maya release folder is missing or crosses a reparse point.");
    MayaBootstrapReleaseFiles files;
    auto visit = [&](auto &&self, const std::filesystem::path &directory, const std::filesystem::path &relative) -> void {
        std::error_code iterationError;
        for (std::filesystem::directory_iterator item(directory, iterationError), end;
             !iterationError && item != end; item.increment(iterationError))
        {
            const auto childRelative = relative / item->path().filename();
            if (MayaBootstrapPreserveUpdatePath(childRelative)) continue;
            const auto attributes = GetFileAttributesW(item->path().c_str());
            if (attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_REPARSE_POINT))
                throw std::runtime_error("The staged Project Maya release contains an unreadable or reparse-point path: " +
                                         MayaBootstrapUtf8(item->path().wstring()));
            const auto status = item->symlink_status(iterationError);
            if (iterationError) throw std::runtime_error("Cannot inspect staged Maya source: " + iterationError.message());
            if (std::filesystem::is_directory(status)) self(self, item->path(), childRelative);
            else if (std::filesystem::is_regular_file(status))
            {
                const auto key = MayaBootstrapLower(childRelative.generic_wstring());
                if (!files.emplace(key, MayaBootstrapReleaseFile{childRelative, item->path()}).second)
                    throw std::runtime_error("The staged Project Maya release contains duplicate case-insensitive paths.");
            }
            else throw std::runtime_error("The staged Project Maya release contains an unsupported file type: " +
                                          MayaBootstrapUtf8(item->path().wstring()));
        }
        if (iterationError) throw std::runtime_error("Cannot read staged Maya source: " + iterationError.message());
    };
    visit(visit, sourceRoot, {});
    return files;
}

inline bool MayaBootstrapFileIdentical(const std::filesystem::path &a, const std::filesystem::path &b);

inline void MayaBootstrapCopyFileAtomic(const std::filesystem::path &source,
                                       const std::filesystem::path &target,
                                       bool replaceExisting)
{
    std::error_code error;
    std::filesystem::create_directories(target.parent_path(), error);
    if (error) throw std::runtime_error("Cannot create a Maya update directory: " + error.message());
    const auto serial = std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount64());
    const auto temporary = target.parent_path() / (target.filename().wstring() + L".maya-update-" + serial + L".tmp");
    if (std::filesystem::exists(temporary, error) || error)
        throw std::runtime_error("A Maya update temporary file already exists; refusing to overwrite it.");
    if (!std::filesystem::copy_file(source, temporary, std::filesystem::copy_options::none, error) || error)
        throw std::runtime_error("Could not stage an updated Maya source file: " + error.message());
    if (!MayaBootstrapFileIdentical(source, temporary))
    {
        DeleteFileW(temporary.c_str());
        throw std::runtime_error("A staged Maya source file did not match its release copy.");
    }
    const DWORD flags = MOVEFILE_WRITE_THROUGH | (replaceExisting ? MOVEFILE_REPLACE_EXISTING : 0);
    if (!MoveFileExW(temporary.c_str(), target.c_str(), flags))
    {
        const DWORD status = GetLastError();
        DeleteFileW(temporary.c_str());
        throw std::runtime_error("Windows could not publish an updated Maya source file (error " +
                                 std::to_string(status) + ").");
    }
    if (!MayaBootstrapFileIdentical(source, target))
        throw std::runtime_error("A published Maya source file failed its byte-for-byte verification.");
}

class MayaBootstrapArchiveUpdateFailure : public std::runtime_error
{
public:
    bool sourceRestored;
    MayaBootstrapArchiveUpdateFailure(const std::string &message, bool restored)
        : std::runtime_error(message), sourceRestored(restored) {}
};

struct MayaBootstrapArchiveUpdateResult
{
    std::filesystem::path backupRoot;
    size_t filesToChange = 0;
    size_t filesChanged = 0;
    size_t localFilesPreserved = 0;
    size_t filesBackedUp = 0;
    uint64_t bytesBackedUp = 0;
};

inline MayaBootstrapArchiveUpdateResult MayaBootstrapApplyArchiveUpdate(
    const std::filesystem::path &root, const std::filesystem::path &oldSource,
    const std::filesystem::path &newSource, const std::filesystem::path &backupRoot,
    bool dryRun = false, const std::function<void()> &beforeChange = {},
    const std::function<void()> &prepareChange = {})
{
    struct Change { std::filesystem::path relative, target, source, backup; bool existed = false; bool remove = false; };
    std::vector<Change> changes;
    MayaBootstrapArchiveUpdateResult result;
    result.backupRoot = backupRoot;
    try
    {
        if (!MayaBootstrapPathHasNoReparsePoints(root) || !MayaBootstrapPathHasNoReparsePoints(backupRoot.parent_path()))
            throw std::runtime_error("The Maya install or update-backup path crosses a reparse point.");
        const auto oldFiles = MayaBootstrapCollectReleaseFiles(oldSource);
        const auto newFiles = MayaBootstrapCollectReleaseFiles(newSource);
        if (oldFiles.empty() || newFiles.empty()) throw std::runtime_error("The staged Maya release has no source files.");
        const auto versionKey = MayaBootstrapLower(L"VERSION");
        for (const auto &[key, oldFile] : oldFiles)
        {
            if (key == versionKey) continue;
            const auto target = root / oldFile.relative;
            std::error_code error;
            const auto status = std::filesystem::symlink_status(target, error);
            if (error == std::errc::no_such_file_or_directory || status.type() == std::filesystem::file_type::not_found)
            {
                const auto newer = newFiles.find(key);
                if (newer != newFiles.end() && !MayaBootstrapFileIdentical(oldFile.full, newer->second.full))
                    ++result.localFilesPreserved;
                continue;
            }
            if (error) throw std::runtime_error("Cannot inspect installed Maya source: " + error.message());
            const DWORD attributes = GetFileAttributesW(target.c_str());
            if (!std::filesystem::is_regular_file(status) || attributes == INVALID_FILE_ATTRIBUTES ||
                (attributes & FILE_ATTRIBUTE_REPARSE_POINT))
                throw std::runtime_error("An installed Maya source path is not a regular file: " + MayaBootstrapUtf8(target.wstring()));
            if (!MayaBootstrapFileIdentical(oldFile.full, target))
            {
                ++result.localFilesPreserved;
                continue;
            }
            const auto newer = newFiles.find(key);
            if (newer == newFiles.end()) changes.push_back({oldFile.relative, target, {}, {}, true, true});
            else if (!MayaBootstrapFileIdentical(oldFile.full, newer->second.full))
                changes.push_back({oldFile.relative, target, newer->second.full, {}, true, false});
        }
        for (const auto &[key, newFile] : newFiles)
        {
            if (key == versionKey || oldFiles.find(key) != oldFiles.end()) continue;
            const auto target = root / newFile.relative;
            std::error_code error;
            const auto status = std::filesystem::symlink_status(target, error);
            if (error == std::errc::no_such_file_or_directory || status.type() == std::filesystem::file_type::not_found)
                changes.push_back({newFile.relative, target, newFile.full, {}, false, false});
            else if (error) throw std::runtime_error("Cannot inspect a Maya destination path: " + error.message());
            else
            {
                const DWORD attributes = GetFileAttributesW(target.c_str());
                if (!std::filesystem::is_regular_file(status) || attributes == INVALID_FILE_ATTRIBUTES ||
                    (attributes & FILE_ATTRIBUTE_REPARSE_POINT))
                    throw std::runtime_error("A local path conflicts with a new Maya release file: " + MayaBootstrapUtf8(target.wstring()));
                if (!MayaBootstrapFileIdentical(newFile.full, target))
                    throw std::runtime_error("A local file conflicts with a new Maya release file: " + MayaBootstrapUtf8(target.wstring()));
            }
        }
        const auto newVersion = newSource / L"VERSION";
        if (!std::filesystem::is_regular_file(newVersion))
            throw std::runtime_error("The selected Maya release does not contain its VERSION file.");
        const auto versionTarget = root / L"VERSION";
        std::error_code versionError;
        const auto versionStatus = std::filesystem::symlink_status(versionTarget, versionError);
        if (versionError == std::errc::no_such_file_or_directory || versionStatus.type() == std::filesystem::file_type::not_found)
            changes.push_back({L"VERSION", versionTarget, newVersion, {}, false, false});
        else if (versionError) throw std::runtime_error("Cannot inspect Maya's VERSION file: " + versionError.message());
        else if (!std::filesystem::is_regular_file(versionStatus) || (GetFileAttributesW(versionTarget.c_str()) & FILE_ATTRIBUTE_REPARSE_POINT))
            throw std::runtime_error("Maya's VERSION path is not a regular file.");
        else if (!MayaBootstrapFileIdentical(newVersion, versionTarget))
            changes.push_back({L"VERSION", versionTarget, newVersion, {}, true, false});

        for (auto &change : changes)
        {
            if (!MayaBootstrapPathHasNoReparsePoints(change.target.parent_path()))
                throw std::runtime_error("A Maya update destination crosses a reparse point: " + MayaBootstrapUtf8(change.target.wstring()));
            if (change.existed)
            {
                const DWORD attributes = GetFileAttributesW(change.target.c_str());
                if (attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_REPARSE_POINT) ||
                    (attributes & FILE_ATTRIBUTE_DIRECTORY))
                    throw std::runtime_error("A Maya update destination changed during preflight: " + MayaBootstrapUtf8(change.target.wstring()));
            }
        }

        result.filesToChange = changes.size();
        if (dryRun) return result;

        if (std::filesystem::exists(backupRoot))
            throw std::runtime_error("The timestamped Maya source backup already exists; refusing to overwrite it.");
        for (auto &change : changes)
        {
            if (!change.existed) continue;
            change.backup = backupRoot / change.relative;
            std::error_code error;
            std::filesystem::create_directories(change.backup.parent_path(), error);
            if (error) throw std::runtime_error("Cannot create the Maya source backup directory: " + error.message());
            if (!std::filesystem::copy_file(change.target, change.backup, std::filesystem::copy_options::none, error) || error ||
                !MayaBootstrapFileIdentical(change.target, change.backup))
                throw std::runtime_error("Could not make a verified backup of Maya source: " + MayaBootstrapUtf8(change.target.wstring()));
            result.bytesBackedUp += std::filesystem::file_size(change.backup, error);
            if (error) throw std::runtime_error("Could not verify the Maya source backup size: " + error.message());
            ++result.filesBackedUp;
        }
        for (const auto &change : changes)
            if (change.existed && !MayaBootstrapFileIdentical(change.target, change.backup))
                throw std::runtime_error("An installed Maya source file changed during update preflight; no source files were changed.");

        // Waiting for an idle engine may take time. Recheck before stopping it.
        if (prepareChange) prepareChange();
        for (const auto &change : changes)
            if (change.existed && !MayaBootstrapFileIdentical(change.target, change.backup))
                throw MayaBootstrapArchiveUpdateFailure("Maya source changed while waiting; no update files were applied.", true);

        if (beforeChange) beforeChange();
        std::vector<const Change *> applied;
        try
        {
            for (const auto &change : changes)
            {
                applied.push_back(&change);
                if (change.remove)
                {
                    if (!DeleteFileW(change.target.c_str()))
                        throw std::runtime_error("Windows could not remove an obsolete Maya source file (error " +
                                                 std::to_string(GetLastError()) + ").");
                }
                else MayaBootstrapCopyFileAtomic(change.source, change.target, change.existed);
                ++result.filesChanged;
            }
        }
        catch (const std::exception &updateError)
        {
            bool restored = true;
            for (auto item = applied.rbegin(); item != applied.rend(); ++item)
            {
                const auto &change = **item;
                if (!change.existed)
                {
                    if (std::filesystem::exists(change.target) &&
                        (!MayaBootstrapFileIdentical(change.source, change.target) || !DeleteFileW(change.target.c_str())))
                        restored = false;
                }
                else
                {
                    try
                    {
                        MayaBootstrapCopyFileAtomic(change.backup, change.target, true);
                        if (!MayaBootstrapFileIdentical(change.backup, change.target)) restored = false;
                    }
                    catch (...) { restored = false; }
                }
            }
            throw MayaBootstrapArchiveUpdateFailure(
                "Maya source update failed: " + std::string(updateError.what()) +
                (restored ? ". The previous source files were restored." : ". Rollback could not be fully verified; byte-for-byte backups remain at " + MayaBootstrapUtf8(backupRoot.wstring()) + "."),
                restored);
        }
        return result;
    }
    catch (const MayaBootstrapArchiveUpdateFailure &)
    {
        throw;
    }
    catch (const std::exception &error)
    {
        throw MayaBootstrapArchiveUpdateFailure(error.what(), true);
    }
}

inline std::wstring MayaBootstrapLower(std::wstring value)
{
    std::transform(value.begin(), value.end(), value.begin(), [](wchar_t ch) { return static_cast<wchar_t>(towlower(ch)); });
    return value;
}

inline bool MayaBootstrapPathUnderProgramFiles(const std::filesystem::path &path)
{
    auto candidate = path.lexically_normal().wstring();
    candidate = MayaBootstrapLower(std::move(candidate));
    const std::array<KNOWNFOLDERID, 2> protectedRoots{{FOLDERID_ProgramFiles, FOLDERID_ProgramFilesX86}};
    for (const auto &folder : protectedRoots)
    {
        PWSTR programFiles = nullptr;
        const HRESULT lookup = SHGetKnownFolderPath(folder, KF_FLAG_DEFAULT, nullptr, &programFiles);
        if (FAILED(lookup) || !programFiles)
        {
            if (programFiles) CoTaskMemFree(programFiles);
            continue;
        }
        auto root = MayaBootstrapLower(std::filesystem::path(programFiles).lexically_normal().wstring());
        CoTaskMemFree(programFiles);
        if (candidate.size() >= root.size() && candidate.compare(0, root.size(), root) == 0 &&
            candidate.size() > root.size() && candidate[root.size()] == L'\\') return true;
    }
    return false;
}

inline bool MayaBootstrapHasSource(const std::filesystem::path &root)
{
    std::error_code mayaError, launcherError;
    return std::filesystem::is_regular_file(root / L"maya.py", mayaError) &&
           std::filesystem::is_regular_file(root / L"START-MAYA.bat", launcherError);
}

inline std::filesystem::path MayaBootstrapInstallEngineRoot(const std::filesystem::path &root)
{
    if (NativeMayaEngineRootHasManagedLayout(root) || MayaBootstrapHasSource(root)) return root;
    return NativeMayaEngineRootForInstall(root, MayaBootstrapPathUnderProgramFiles(root));
}

inline bool MayaBootstrapPathHasNoReparsePoints(const std::filesystem::path &path)
{
    std::error_code error;
    const auto candidate = std::filesystem::absolute(path, error).lexically_normal();
    if (error || candidate.empty() || !candidate.is_absolute()) return false;
    auto current = candidate.root_path();
    if (current.empty()) return false;
    for (const auto &component : candidate.relative_path())
    {
        if (component.empty() || component == L".") continue;
        current /= component;
        const DWORD attributes = GetFileAttributesW(current.c_str());
        if (attributes == INVALID_FILE_ATTRIBUTES)
        {
            const DWORD status = GetLastError();
            if (status == ERROR_FILE_NOT_FOUND || status == ERROR_PATH_NOT_FOUND) return true;
            return false;
        }
        if ((attributes & FILE_ATTRIBUTE_REPARSE_POINT) || !(attributes & FILE_ATTRIBUTE_DIRECTORY))
            return false;
    }
    return true;
}

inline constexpr DWORD MayaBootstrapUserDataAccessMask =
    FILE_GENERIC_READ | FILE_GENERIC_WRITE | FILE_GENERIC_EXECUTE | DELETE | FILE_DELETE_CHILD;

inline std::wstring MayaBootstrapCurrentUserSidString()
{
    HANDLE token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) return {};
    DWORD bytes = 0;
    GetTokenInformation(token, TokenUser, nullptr, 0, &bytes);
    std::vector<unsigned char> tokenData(bytes);
    if (!bytes || !GetTokenInformation(token, TokenUser, tokenData.data(), bytes, &bytes))
    {
        CloseHandle(token);
        return {};
    }
    const auto user = reinterpret_cast<TOKEN_USER *>(tokenData.data());
    LPWSTR sidText = nullptr;
    const BOOL converted = ConvertSidToStringSidW(user->User.Sid, &sidText);
    CloseHandle(token);
    if (!converted || !sidText) return {};
    const std::wstring result(sidText);
    LocalFree(sidText);
    return result;
}

inline bool MayaBootstrapGrantUserAccess(const std::filesystem::path &path,
                                         const std::wstring &userSidText)
{
    PSID userSid = nullptr;
    if (userSidText.empty() || !ConvertStringSidToSidW(userSidText.c_str(), &userSid) ||
        !userSid || !IsValidSid(userSid))
    {
        if (userSid) LocalFree(userSid);
        return false;
    }
    PACL oldDacl = nullptr;
    PSECURITY_DESCRIPTOR descriptor = nullptr;
    const DWORD query = GetNamedSecurityInfoW(const_cast<LPWSTR>(path.c_str()), SE_FILE_OBJECT,
        DACL_SECURITY_INFORMATION, nullptr, nullptr, &oldDacl, nullptr, &descriptor);
    if (query != ERROR_SUCCESS) { LocalFree(userSid); return false; }
    EXPLICIT_ACCESSW access{};
    access.grfAccessPermissions = MayaBootstrapUserDataAccessMask;
    access.grfAccessMode = GRANT_ACCESS;
    access.grfInheritance = OBJECT_INHERIT_ACE | CONTAINER_INHERIT_ACE;
    access.Trustee.TrusteeForm = TRUSTEE_IS_SID;
    access.Trustee.TrusteeType = TRUSTEE_IS_USER;
    access.Trustee.ptstrName = static_cast<LPWSTR>(userSid);
    PACL updatedDacl = nullptr;
    const DWORD merge = SetEntriesInAclW(1, &access, oldDacl, &updatedDacl);
    if (merge != ERROR_SUCCESS) { LocalFree(descriptor); LocalFree(userSid); return false; }
    const DWORD applied = SetNamedSecurityInfoW(const_cast<LPWSTR>(path.c_str()), SE_FILE_OBJECT,
        DACL_SECURITY_INFORMATION, nullptr, nullptr, updatedDacl, nullptr);
    LocalFree(updatedDacl);
    LocalFree(descriptor);
    LocalFree(userSid);
    return applied == ERROR_SUCCESS;
}

inline bool MayaBootstrapProvisionUserDataRoot(const std::filesystem::path &managerRoot,
                                               const std::wstring &userSidText)
{
    if (!MayaBootstrapPathUnderProgramFiles(managerRoot) ||
        !MayaBootstrapPathHasNoReparsePoints(managerRoot) ||
        !NativeMayaManagerDirectoryName(managerRoot) ||
        !std::filesystem::is_regular_file(managerRoot / L"MayaNative.exe") ||
        !std::filesystem::is_regular_file(managerRoot / L"MayaManagerWorker.exe")) return false;
    const auto userDataRoot = NativeMayaUserDataDirectory(managerRoot);
    std::error_code error;
    std::filesystem::create_directories(userDataRoot, error);
    return !error && MayaBootstrapPathHasNoReparsePoints(userDataRoot) &&
           MayaBootstrapGrantUserAccess(userDataRoot, userSidText);
}

inline bool MayaBootstrapProvisionUserDataRootElevated(const std::filesystem::path &managerRoot,
                                                       const std::filesystem::path &worker)
{
    if (!MayaBootstrapPathUnderProgramFiles(managerRoot) ||
        !MayaBootstrapPathHasNoReparsePoints(managerRoot) ||
        !NativeMayaManagerDirectoryName(managerRoot)) return false;
    if (!MayaAuthenticodeValid(managerRoot / L"MayaNative.exe") || !MayaAuthenticodeValid(worker))
        throw std::runtime_error("The Manager or Worker signature is missing or untrusted; Windows elevation was not requested.");
    const auto userSidText = MayaBootstrapCurrentUserSidString();
    if (userSidText.empty())
        throw std::runtime_error("Windows could not identify the signed-in user for Maya's writable data folder.");
    SHELLEXECUTEINFOW execute{sizeof(execute)};
    execute.fMask = SEE_MASK_NOCLOSEPROCESS;
    execute.lpVerb = L"runas";
    execute.lpFile = worker.c_str();
    const auto parameters = L"--provision-maya-data " + MayaBootstrapQuote(managerRoot.wstring()) +
                           L" " + MayaBootstrapQuote(userSidText);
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

inline void MayaBootstrapPrepareTarget(const std::filesystem::path &engineRoot,
                                       const std::filesystem::path &managerSource,
                                       const std::filesystem::path &worker)
{
    if (MayaBootstrapPathUnderProgramFiles(engineRoot))
    {
        if (!NativeMayaEngineRootHasManagedLayout(engineRoot))
            throw std::runtime_error("A fresh Maya install under Program Files must keep its engine files in MayaWinManager\\UserData\\MayaEngine.");
        const auto containerRoot = NativeMayaInstallContainerRoot(engineRoot);
        const auto managerRoot = NativeMayaManagerDirectory(containerRoot);
        const auto sourcePath = MayaBootstrapLower(std::filesystem::absolute(managerSource).lexically_normal().wstring());
        const auto installedPath = MayaBootstrapLower(std::filesystem::absolute(managerRoot).lexically_normal().wstring());
        if (sourcePath != installedPath)
            throw std::runtime_error("For a Maya install under Program Files, start Win-Manager from that same Maya\\MayaWinManager folder so its protected files are not copied or replaced.");
        if (!MayaBootstrapProvisionUserDataRootElevated(managerRoot, worker))
            throw std::runtime_error("Windows could not prepare the Maya user-data folder under MayaWinManager\\UserData.");
        return;
    }
    std::error_code error;
    std::filesystem::create_directories(engineRoot, error);
    if (error) throw std::runtime_error("Cannot create the selected Maya folder. Choose a folder writable by this Windows account: " + error.message());
}

inline void MayaBootstrapCopyManagerPackage(const std::filesystem::path &source,
                                            const std::filesystem::path &targetRoot)
{
    const auto destination = NativeMayaManagerDirectory(targetRoot);
    if (MayaBootstrapLower(std::filesystem::absolute(source).lexically_normal().wstring()) ==
        MayaBootstrapLower(std::filesystem::absolute(destination).lexically_normal().wstring())) return;
    if (!MayaAuthenticodeValid(source / L"MayaNative.exe") ||
        !MayaAuthenticodeValid(source / L"MayaManagerWorker.exe") ||
        !MayaAuthenticodeValid(source / L"MayaMobileBridge.exe"))
        throw std::runtime_error("The Win-Manager package is unsigned or untrusted; it was not copied or started.");
    if (MayaBootstrapPathUnderProgramFiles(destination))
        throw std::runtime_error("Win-Manager cannot copy protected program files. Install Maya Win-Manager into the selected Program Files\\Maya folder with its installer first.");
    if (std::filesystem::exists(destination / L"MayaNative.exe"))
        throw std::runtime_error("The selected Maya folder already contains a Win-Manager installation; choose a fresh Maya folder instead of overwriting it.");

    std::filesystem::create_directories(destination);
    for (const auto *name : {L"MayaNative.exe", L"MayaManagerWorker.exe", L"MayaMobileBridge.exe", L"VERSION", L"LICENSE",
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
    const auto engineRoot = MayaBootstrapInstallEngineRoot(root);
    const auto containerRoot = NativeMayaInstallContainerRoot(engineRoot);
    if (!MayaBootstrapTargetHasOnlyManager(containerRoot))
        throw std::runtime_error("The selected folder is not empty. Maya setup will not overwrite files; choose a new Maya folder.");
    const auto managerDestination = NativeMayaManagerDirectory(containerRoot);
    if (MayaBootstrapLower(std::filesystem::absolute(managerSource).lexically_normal().wstring()) !=
            MayaBootstrapLower(std::filesystem::absolute(managerDestination).lexically_normal().wstring()) &&
        std::filesystem::exists(managerDestination / L"MayaNative.exe"))
        throw std::runtime_error("A different Win-Manager already exists in the selected Maya folder. Start the Manager from that folder or choose a fresh Maya destination.");

    MayaBootstrapPrepareTarget(engineRoot, managerSource, worker);
    MayaBootstrapCopyTree(release.source, engineRoot);
    MayaBootstrapCopyManagerPackage(managerSource, containerRoot);
    const auto localCheck = check(engineRoot);
    if (localCheck.find("Fresh-install prerequisites: PASS") == std::string::npos)
        throw std::runtime_error("The selected Maya destination failed its own hardware/toolchain check after source copy. Review this report and retry:\r\n" + localCheck);

    const auto launcher = engineRoot / L"START-MAYA.bat";
    const auto modelFolder = engineRoot / L"models";
    const auto args = L"--setup --models-dir " + MayaBootstrapQuote(modelFolder.wstring());
    SHELLEXECUTEINFOW execute{sizeof(execute)};
    execute.fMask = SEE_MASK_NOCLOSEPROCESS;
    execute.lpVerb = L"open";
    execute.lpFile = launcher.c_str();
    execute.lpParameters = args.c_str();
    execute.lpDirectory = engineRoot.c_str();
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

    const auto profile = MayaBootstrapFirstProfile(engineRoot);
    Configuration configuration(engineRoot, profile);
    MayaRuntime runtime(engineRoot, configuration.port, profile);
    const auto startStatus = runtime.Start();
    return {"Maya " + release.tag + " setup completed and the selected model is running. " + MayaBootstrapUtf8(startStatus),
            MayaBootstrapUtf8(profile.wstring()), MayaBootstrapUtf8(configuration.model),
            MayaBootstrapUtf8(engineRoot.wstring())};
}
