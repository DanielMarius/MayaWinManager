#pragma once

#include <algorithm>
#include <cwctype>
#include <filesystem>

inline bool NativeMayaInstallPathEndsWithProductFolder(const std::filesystem::path &path)
{
    auto name = path.filename().wstring();
    std::transform(name.begin(), name.end(), name.begin(), [](wchar_t ch) { return std::towlower(ch); });
    return name == L"maya-xs";
}

inline std::filesystem::path NativeMayaInstallTargetFromParent(const std::filesystem::path &selected)
{
    const auto normalized = selected.lexically_normal();
    return NativeMayaInstallPathEndsWithProductFolder(normalized) ? normalized : normalized / L"Maya-XS";
}
