#pragma once

#include <windows.h>
#include <KnownFolders.h>
#include <objbase.h>
#include <shlobj.h>
#include <filesystem>
#include <initializer_list>
#include <stdexcept>
#include <string>

namespace maya_broker {
namespace broker_fs = std::filesystem;

inline bool BrokerPathUnderRoot(const broker_fs::path& path, const broker_fs::path& root) {
    if (path.empty() || root.empty()) return false;
    auto candidate = path.lexically_normal().wstring();
    auto prefix = root.lexically_normal().wstring();
    auto trimTrailingSeparators = [](std::wstring& value) {
        while (value.size() > 1 && (value.back() == L'\\' || value.back() == L'/')) {
            if (value.size() == 3 && value[1] == L':') break;
            value.pop_back();
        }
    };
    trimTrailingSeparators(candidate);
    trimTrailingSeparators(prefix);
    if (candidate.size() < prefix.size() ||
        CompareStringOrdinal(candidate.c_str(), static_cast<int>(prefix.size()),
                             prefix.c_str(), static_cast<int>(prefix.size()), TRUE) != CSTR_EQUAL)
        return false;
    if (candidate.size() == prefix.size()) return true;
    if (prefix.back() == L'\\' || prefix.back() == L'/') return true;
    return candidate[prefix.size()] == L'\\' || candidate[prefix.size()] == L'/';
}

inline broker_fs::path BrokerWritableDataRootFor(const broker_fs::path& managerRoot,
                                                 const broker_fs::path& programFiles,
                                                 const broker_fs::path& programFilesX86) {
    if (managerRoot.empty() || !managerRoot.is_absolute())
        throw std::runtime_error("Maya Win-Manager root must be an absolute path.");
    const auto manager = managerRoot.lexically_normal();
    if (!BrokerPathUnderRoot(manager, programFiles) &&
        !BrokerPathUnderRoot(manager, programFilesX86))
        return manager;
    return manager / L"UserData";
}

inline broker_fs::path BrokerPrivateRuntimeProfilePathFor(const broker_fs::path& dataRoot,
                                                          const broker_fs::path& profileFilename) {
    const auto filename = profileFilename.filename();
    if (dataRoot.empty() || !dataRoot.is_absolute() || profileFilename.empty() ||
        profileFilename.has_root_path() || profileFilename != filename ||
        filename == L"." || filename == L"..")
        throw std::runtime_error("The Maya Broker profile path must contain a safe filename.");
    return dataRoot / L"Broker" / L"runtime" / filename;
}

inline broker_fs::path BrokerWritableDataRoot(const broker_fs::path& managerRoot) {
    PWSTR programFiles = nullptr;
    PWSTR programFilesX86 = nullptr;
    const HRESULT pfResult = SHGetKnownFolderPath(FOLDERID_ProgramFiles, KF_FLAG_DEFAULT, nullptr, &programFiles);
    const HRESULT x86Result = SHGetKnownFolderPath(FOLDERID_ProgramFilesX86, KF_FLAG_DEFAULT, nullptr, &programFilesX86);
    if (FAILED(pfResult) || !programFiles) {
        if (programFiles) CoTaskMemFree(programFiles);
        if (programFilesX86) CoTaskMemFree(programFilesX86);
        throw std::runtime_error("Windows could not determine the Maya installation data location.");
    }
    const broker_fs::path pf(programFiles);
    const broker_fs::path x86 = SUCCEEDED(x86Result) && programFilesX86 ? broker_fs::path(programFilesX86) : broker_fs::path();
    CoTaskMemFree(programFiles);
    if (programFilesX86) CoTaskMemFree(programFilesX86);
    return BrokerWritableDataRootFor(managerRoot, pf, x86);
}

inline void BrokerRequireSafeDirectoryChain(const broker_fs::path& directory) {
    auto requireDirectory = [](const broker_fs::path& path) {
        const DWORD attributes = GetFileAttributesW(path.c_str());
        if (attributes == INVALID_FILE_ATTRIBUTES || !(attributes & FILE_ATTRIBUTE_DIRECTORY) ||
            (attributes & FILE_ATTRIBUTE_REPARSE_POINT))
            throw std::runtime_error("The Maya Broker data path contains a missing, unsafe, or non-directory component.");
    };

    if (directory.empty() || !directory.is_absolute())
        throw std::runtime_error("The Maya Broker data root must be an absolute path.");
    const auto root = directory.lexically_normal();
    auto current = root.root_path();
    if (current.empty())
        throw std::runtime_error("The Maya Broker data root has no filesystem root.");
    requireDirectory(current);
    for (const auto& component : root.relative_path()) {
        if (component.empty() || component == L"." || component == L".." || component.has_root_name())
            throw std::runtime_error("The Maya Broker data root contains an invalid path component.");
        current /= component;
        requireDirectory(current);
    }
}

inline broker_fs::path BrokerEnsureDirectories(const broker_fs::path& dataRoot,
                                               std::initializer_list<std::wstring> relativeComponents) {
    auto requireDirectory = [](const broker_fs::path& path, bool mayCreate) {
        DWORD attributes = GetFileAttributesW(path.c_str());
        if (attributes == INVALID_FILE_ATTRIBUTES && mayCreate) {
            const DWORD inspectError = GetLastError();
            if (inspectError != ERROR_FILE_NOT_FOUND && inspectError != ERROR_PATH_NOT_FOUND)
                throw std::runtime_error("The Maya Broker data path could not be inspected safely.");
            if (!CreateDirectoryW(path.c_str(), nullptr)) {
                const DWORD createError = GetLastError();
                if (createError != ERROR_ALREADY_EXISTS && createError != ERROR_FILE_EXISTS)
                    throw std::runtime_error("The Maya Broker data directory could not be created safely.");
            }
            attributes = GetFileAttributesW(path.c_str());
        }
        if (attributes == INVALID_FILE_ATTRIBUTES || !(attributes & FILE_ATTRIBUTE_DIRECTORY) ||
            (attributes & FILE_ATTRIBUTE_REPARSE_POINT))
            throw std::runtime_error("The Maya Broker data path contains a missing, unsafe, or non-directory component.");
    };

    if (dataRoot.empty() || !dataRoot.is_absolute())
        throw std::runtime_error("The Maya Broker data root must be an absolute path.");
    const auto root = dataRoot.lexically_normal();

    // Checking only `root` misses a junction in a parent because Win32 reports
    // the target's attributes for a child reached through that junction.
    BrokerRequireSafeDirectoryChain(root);

    auto current = root;
    for (const auto& component : relativeComponents) {
        if (component.empty() || component == L"." || component == L".." ||
            component.find_first_of(L"/\\:") != std::wstring::npos)
            throw std::runtime_error("The Maya Broker data path contains an invalid component.");
        current /= component;
        requireDirectory(current, true);
    }
    return current;
}

inline broker_fs::path BrokerGalleryFile(const broker_fs::path& dataRoot, const std::wstring& filename) {
    if (dataRoot.empty() || !dataRoot.is_absolute() || filename.empty() || filename == L"." || filename == L".." ||
        filename.find_first_of(L"/\\:") != std::wstring::npos)
        return {};
    return dataRoot / L"Broker" / L"gallery" / filename;
}

inline broker_fs::path BrokerExistingGalleryFile(const broker_fs::path& dataRoot, const std::wstring& filename) {
    const auto file = BrokerGalleryFile(dataRoot, filename);
    if (file.empty()) return {};
    try {
        BrokerRequireSafeDirectoryChain(file.parent_path());
    } catch (...) {
        return {};
    }
    const DWORD attributes = GetFileAttributesW(file.c_str());
    if (attributes == INVALID_FILE_ATTRIBUTES ||
        (attributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)))
        return {};
    return file;
}

} // namespace maya_broker
