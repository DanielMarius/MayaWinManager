#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>

inline bool NativeThoughtIsStreaming(bool streaming, bool currentChat, std::size_t messageIndex,
                                     std::size_t messageCount, bool answerStarted) noexcept
{
    return streaming && currentChat && messageIndex == messageCount && !answerStarted;
}

inline bool NativeThoughtRefreshOnAnswerStart(bool firstText, bool hasReasoning) noexcept
{
    return firstText && hasReasoning;
}

inline std::wstring ThoughtSummaryLabel(double seconds)
{
    if (!std::isfinite(seconds) || seconds <= 0.0) return L"Thoughts";
    std::wostringstream text;
    text << L"Thoughts · " << std::fixed << std::setprecision(1) << seconds << L" s";
    return text.str();
}

inline std::wstring ThoughtHeadingLabel(double seconds, bool live)
{
    return live ? L"Thinking · live" : ThoughtSummaryLabel(seconds);
}

inline std::wstring ThoughtDisclosureLabel(double seconds, bool live, bool expanded)
{
    if (expanded) return L"▾  Hide thoughts";
    (void)seconds;
    (void)live;
    return L"▸ Show thoughts";
}

inline bool ThoughtIsExpanded(const std::set<std::string> &expanded, const std::set<std::string> &collapsed,
                              const std::string &key, bool autoExpand)
{
    if (expanded.count(key)) return true;
    if (collapsed.count(key)) return false;
    return autoExpand;
}

inline bool ToggleThoughtExpansion(std::set<std::string> &expanded, std::set<std::string> &collapsed,
                                   const std::string &key, bool wasExpanded)
{
    expanded.erase(key);
    collapsed.erase(key);
    if (wasExpanded)
    {
        collapsed.insert(key);
        return false;
    }
    return expanded.insert(key).second;
}

inline void SetThoughtExpansion(std::set<std::string> &expanded, std::set<std::string> &collapsed,
                                const std::string &key, bool shouldExpand)
{
    expanded.erase(key);
    collapsed.erase(key);
    if (shouldExpand) expanded.insert(key);
    else collapsed.insert(key);
}

inline void ShiftThoughtRangeAfterInsert(long &start, long &end, long at, long count)
{
    if (start >= at) start += count;
    if (end >= at) end += count;
}

inline long ShiftThoughtPositionAfterReplace(long position, long oldStart, long oldEnd,
                                             long replacementLength) noexcept
{
    if (position <= oldStart) return position;
    const long oldLength = std::max(0L, oldEnd - oldStart);
    const long newLength = std::max(0L, replacementLength);
    if (position >= oldEnd) return position + newLength - oldLength;
    return oldStart + std::min(position - oldStart, newLength);
}

inline void ShiftThoughtRangeAfterReplace(long &start, long &end, long oldStart, long oldEnd,
                                          long replacementLength) noexcept
{
    start = ShiftThoughtPositionAfterReplace(start, oldStart, oldEnd, replacementLength);
    end = ShiftThoughtPositionAfterReplace(end, oldStart, oldEnd, replacementLength);
    if (end < start) end = start;
}

inline bool ThoughtLinkHit(long linkMin, long linkMax, long clickMin, long clickMax)
{
    if (clickMin > clickMax) std::swap(clickMin, clickMax);
    return clickMin == clickMax ? clickMin >= linkMin && clickMin < linkMax
                                : clickMin < linkMax && clickMax > linkMin;
}

inline bool ThoughtLinkRequestsCollapse(bool expanded) noexcept
{
    return expanded;
}

inline bool ThoughtLinkEventIsDuplicate(bool previousValid, std::uint32_t previousMessageTime,
                                        std::string_view previousKey, std::uint32_t messageTime,
                                        std::string_view key) noexcept
{
    return previousValid && previousMessageTime == messageTime && previousKey == key;
}

inline long NativeThoughtInsertedLength(long insertionStart, long insertionEnd) noexcept
{
    return std::max(0L, insertionEnd - insertionStart);
}
