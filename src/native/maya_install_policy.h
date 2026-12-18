#pragma once

#include <algorithm>
#include <cwctype>
#include <filesystem>

inline bool NativeMayaInstallPathEndsWithProductFolder(const std::filesystem::path &path)
{
    auto name = path.filename().wstring();
    std::transform(name.begin(), name.end(), name.begin(), [](wchar_t ch) { return std::towlower(ch); });
    return name == L"maya" || name == L"maya-xs";
}

inline bool NativeMayaManagerDirectoryName(const std::filesystem::path &path)
{
    auto name = path.filename().wstring();
    std::transform(name.begin(), name.end(), name.begin(), [](wchar_t ch) { return std::towlower(ch); });
    return name == L"mayawinmanager" || name == L"winmanager";
}

inline std::filesystem::path NativeMayaManagerDirectory(const std::filesystem::path &root,
                                                        bool currentExists, bool legacyExists)
{
    return currentExists || !legacyExists ? root / L"MayaWinManager" : root / L"WinManager";
}

inline std::filesystem::path NativeMayaManagerDirectory(const std::filesystem::path &root)
{
    std::error_code error;
    const bool currentExists = std::filesystem::exists(root / L"MayaWinManager", error);
    error.clear();
    const bool legacyExists = std::filesystem::exists(root / L"WinManager", error);
    return NativeMayaManagerDirectory(root, currentExists, legacyExists);
}

inline std::filesystem::path NativeMayaUserDataDirectory(const std::filesystem::path &managerDirectory)
{
    return managerDirectory / L"UserData";
}

inline std::filesystem::path NativeMayaManagedEngineDirectory(const std::filesystem::path &managerDirectory)
{
    return NativeMayaUserDataDirectory(managerDirectory) / L"MayaEngine";
}

inline bool NativeMayaEngineRootHasManagedLayout(const std::filesystem::path &engineRoot)
{
    auto engineName = engineRoot.filename().wstring();
    auto dataName = engineRoot.parent_path().filename().wstring();
    std::transform(engineName.begin(), engineName.end(), engineName.begin(), [](wchar_t ch) { return std::towlower(ch); });
    std::transform(dataName.begin(), dataName.end(), dataName.begin(), [](wchar_t ch) { return std::towlower(ch); });
    return engineName == L"mayaengine" && dataName == L"userdata" &&
           NativeMayaManagerDirectoryName(engineRoot.parent_path().parent_path());
}

inline std::filesystem::path NativeMayaInstallContainerRoot(const std::filesystem::path &engineOrContainerRoot)
{
    if (!NativeMayaEngineRootHasManagedLayout(engineOrContainerRoot)) return engineOrContainerRoot;
    return engineOrContainerRoot.parent_path().parent_path().parent_path();
}

inline std::filesystem::path NativeMayaEngineRootForInstall(const std::filesystem::path &root,
                                                             bool underProgramFiles)
{
    if (NativeMayaEngineRootHasManagedLayout(root)) return root;
    return underProgramFiles ? NativeMayaManagedEngineDirectory(NativeMayaManagerDirectory(root)) : root;
}

inline std::filesystem::path NativeMayaInstallTargetFromParent(const std::filesystem::path &selected)
{
    const auto normalized = selected.lexically_normal();
    return NativeMayaInstallPathEndsWithProductFolder(normalized) ? normalized : normalized / L"Maya";
}
