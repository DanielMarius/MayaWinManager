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

inline bool IsHfTokenOriginHost(std::wstring_view host) noexcept
{
    constexpr std::wstring_view allowed = L"huggingface.co";
    if (host.size() != allowed.size()) return false;
    return std::equal(host.begin(), host.end(), allowed.begin(), [](wchar_t left, wchar_t right) {
        if (left >= L'A' && left <= L'Z') left = static_cast<wchar_t>(left - L'A' + L'a');
        if (right >= L'A' && right <= L'Z') right = static_cast<wchar_t>(right - L'A' + L'a');
        return left == right;
    });
}

} // namespace maya_broker
