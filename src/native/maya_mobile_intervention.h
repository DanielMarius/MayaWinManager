#pragma once
#include "http.h"
#include <cstdint>
#include <algorithm>
#include <cctype>
#include <string>

namespace maya_mobile
{
// A paired client may interrupt only the exact turn it observed. A follow-up
// must not overtake another chat turn or overwrite a desktop draft.
inline bool MobileRunMatches(const Json &input, const char *field, bool sameChat, uint64_t run)
{
    if (!sameChat || !run || !input.is_object() || !input.contains(field)) return false;
    const auto &value = input[field];
    return value.is_number_integer() && value == Json(run);
}
// A mobile filename is only a display name. Never allow paths or Windows device names.
inline bool MobileFileNameValid(const std::string &name)
{
    if (name.empty() || name.size() > 160 || name.back() == '.' || name.back() == ' ') return false;
    for (unsigned char c : name) if (c < 32 || std::string("<>:\"/\\|?*").find(char(c)) != std::string::npos) return false;
    auto stem = name.substr(0, name.find('.'));
    while (!stem.empty() && stem.back() == ' ') stem.pop_back();
    std::transform(stem.begin(), stem.end(), stem.begin(), [](unsigned char c) { return char(std::toupper(c)); });
    if (stem == "CON" || stem == "PRN" || stem == "AUX" || stem == "NUL") return false;
    return !(stem.size() == 4 && (stem.substr(0, 3) == "COM" || stem.substr(0, 3) == "LPT") &&
             stem[3] >= '1' && stem[3] <= '9');
}

inline bool MobileInterventionReady(bool expectedState, bool sameChat, uint64_t run,
                                    const Json &input, const char *field, bool draftOpen)
{
    return expectedState && !draftOpen && MobileRunMatches(input, field, sameChat, run);
}
}
