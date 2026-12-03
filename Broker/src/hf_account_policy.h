#pragma once

#include <algorithm>
#include <string_view>

namespace maya_broker {

inline constexpr wchar_t HfPublicAccountId[] = L"@public";
inline constexpr wchar_t HfPublicAccountLabel[] = L"Public repositories (no token)";

inline bool IsValidHfAccountAlias(std::wstring_view id) noexcept
{
    return !id.empty() && id.size() <= 48 &&
        std::all_of(id.begin(), id.end(), [](wchar_t c) {
            return (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z') ||
                   (c >= L'0' && c <= L'9') || c == L'-' || c == L'_';
        });
}

} // namespace maya_broker
