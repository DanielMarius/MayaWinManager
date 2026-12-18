#pragma once

#include <array>
#include <string>

// Release tags contain only the version. The version range and prerelease
// flag identify the channel, so a Dev tag never needs a suffix.
inline bool MayaManagerReleaseMatchesChannel(const std::string &tag, const std::string &channel, bool prerelease)
{
    if (tag.size() < 6 || tag[0] != 'v') return false;
    std::array<unsigned, 3> parts{};
    size_t pos = 1;
    for (size_t i = 0; i < parts.size(); ++i)
    {
        const auto start = pos;
        while (pos < tag.size() && tag[pos] >= '0' && tag[pos] <= '9')
        {
            parts[i] = parts[i] * 10 + static_cast<unsigned>(tag[pos++] - '0');
            if (parts[i] > 65535) return false;
        }
        if (pos == start || (pos - start > 1 && tag[start] == '0')) return false;
        if (i < 2 && (pos >= tag.size() || tag[pos++] != '.')) return false;
    }
    if (pos != tag.size() || (parts[0] == 0 && parts[1] == 0 && parts[2] == 0)) return false;
    if (channel == "dev") return prerelease && parts[0] == 0 && parts[1] == 0;
    if (channel == "beta") return prerelease && parts[0] == 0 && parts[1] > 0;
    return channel == "main" && !prerelease && parts[0] > 0;
}
