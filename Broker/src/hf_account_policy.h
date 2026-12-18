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

inline bool IsTrustedHfStorageOrigin(bool https, unsigned port, std::wstring_view host) noexcept
{
    if (!https || port != 443 || host.empty()) return false;
    const auto equalsAsciiInsensitive = [](std::wstring_view left, std::wstring_view right) {
        return left.size() == right.size() && std::equal(left.begin(), left.end(), right.begin(),
            [](wchar_t a, wchar_t b) {
                if (a >= L'A' && a <= L'Z') a = static_cast<wchar_t>(a - L'A' + L'a');
                if (b >= L'A' && b <= L'Z') b = static_cast<wchar_t>(b - L'A' + L'a');
                return a == b;
            });
    };
    constexpr std::wstring_view hf = L"huggingface.co";
    constexpr std::wstring_view shortHf = L"hf.co";
    const auto hasSuffix = [&](std::wstring_view suffix) {
        return host.size() > suffix.size() && host[host.size() - suffix.size() - 1] == L'.' &&
               equalsAsciiInsensitive(host.substr(host.size() - suffix.size()), suffix);
    };
    return equalsAsciiInsensitive(host, hf) || equalsAsciiInsensitive(host, shortHf) ||
           hasSuffix(hf) || hasSuffix(shortHf);
}

inline bool CanForwardHfToken(bool tokenPresent, std::wstring_view currentHost,
                              std::wstring_view nextHost) noexcept
{
    return tokenPresent && IsHfTokenOriginHost(currentHost) && IsHfTokenOriginHost(nextHost);
}

} // namespace maya_broker
