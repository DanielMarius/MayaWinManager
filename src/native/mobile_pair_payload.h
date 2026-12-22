#pragma once
#include <string>

namespace maya_pair_qr
{
inline bool ValidIpv4(const std::wstring &host)
{
    size_t pos = 0;
    for (int part = 0; part < 4; ++part)
    {
        const auto end = host.find(L'.', pos);
        const auto n = (end == std::wstring::npos ? host.size() : end) - pos;
        if (!n || n > 3 || (n > 1 && host[pos] == L'0')) return false;
        int value = 0;
        for (size_t i = pos; i < pos + n; ++i)
        {
            if (host[i] < L'0' || host[i] > L'9') return false;
            value = value * 10 + host[i] - L'0';
        }
        if (value > 255 || (part == 3) != (end == std::wstring::npos)) return false;
        pos = end == std::wstring::npos ? host.size() : end + 1;
    }
    return true;
}
inline bool LanIpv4(const std::wstring &host)
{
    if (!ValidIpv4(host)) return false;
    const auto first = std::stoi(host.substr(0, host.find(L'.')));
    const auto start = host.find(L'.') + 1;
    const auto second = std::stoi(host.substr(start, host.find(L'.', start) - start));
    return first == 10 || (first == 172 && second >= 16 && second <= 31) ||
           (first == 192 && second == 168);
}
inline std::string Payload(const std::wstring &host, int port, const std::wstring &pin, const std::wstring &code)
{
    const auto hex = [](const std::wstring &s) {
        return s.find_first_not_of(L"0123456789abcdefABCDEF") == std::wstring::npos;
    };
    if (!LanIpv4(host) || port < 1 || port > 65535 || pin.size() != 64 || code.size() != 32 ||
        !hex(pin) || !hex(code)) return {};
    const auto uri = L"maya-mobile://pair?host=" + host + L"&port=" + std::to_wstring(port) +
                     L"&pin=" + pin + L"&code=" + code;
    std::string ascii;
    ascii.reserve(uri.size());
    for (wchar_t ch : uri) ascii.push_back(static_cast<char>(ch));
    return ascii;
}
}
