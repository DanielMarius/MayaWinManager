#pragma once
#include "http.h"
#include <cstdint>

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
inline bool MobileInterventionReady(bool expectedState, bool sameChat, uint64_t run,
                                    const Json &input, const char *field, bool draftOpen)
{
    return expectedState && !draftOpen && MobileRunMatches(input, field, sameChat, run);
}
}
