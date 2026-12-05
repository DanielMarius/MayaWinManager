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

inline std::filesystem::path NativeMayaInstallTargetFromParent(const std::filesystem::path &selected)
{
    const auto normalized = selected.lexically_normal();
    return NativeMayaInstallPathEndsWithProductFolder(normalized) ? normalized : normalized / L"Maya";
}
