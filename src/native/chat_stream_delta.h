#pragma once
#include "http.h"
#include <cstddef>
#include <string>
#include <vector>

struct NativeChatToolCallDelta
{
    int index = -1;
    std::string id;
    std::string name;
    std::string arguments;
};

struct NativeChatStreamDelta
{
    std::string reasoning;
    std::string content;
    std::vector<NativeChatToolCallDelta> toolCalls;
};

enum class NativeThoughtDeltaAction
{
    START_LIVE_SECTION,
    APPEND_TO_EXPANDED_THOUGHT,
    SKIP_REDRAW
};

enum class NativeLiveAnswerRenderMode
{
    START_ANSWER_TAIL,
    REFRESH_TOOL_TAIL,
    APPEND_DELTA
};

inline constexpr NativeLiveAnswerRenderMode NativeLiveAnswerRenderModeFor(bool liveAnswerActive,
                                                                           bool toolSummaryChanged) noexcept
{
    if (!liveAnswerActive) return NativeLiveAnswerRenderMode::START_ANSWER_TAIL;
    return toolSummaryChanged ? NativeLiveAnswerRenderMode::REFRESH_TOOL_TAIL
                              : NativeLiveAnswerRenderMode::APPEND_DELTA;
}

inline std::size_t NativeLiveAnswerMessageIndex(std::size_t storedMessages,
                                                 bool answerAlreadyStored) noexcept
{
    return answerAlreadyStored && storedMessages ? storedMessages - 1 : storedMessages;
}

inline NativeThoughtDeltaAction NativeThoughtDeltaActionFor(bool liveThoughtActive,
                                                            bool liveThoughtExpanded) noexcept
{
    if (!liveThoughtActive) return NativeThoughtDeltaAction::START_LIVE_SECTION;
    return liveThoughtExpanded ? NativeThoughtDeltaAction::APPEND_TO_EXPANDED_THOUGHT
                                : NativeThoughtDeltaAction::SKIP_REDRAW;
}

inline constexpr bool NativeThoughtDeltaStartsLiveSection(NativeThoughtDeltaAction action,
                                                           bool answerStarted) noexcept
{
    return action == NativeThoughtDeltaAction::START_LIVE_SECTION && !answerStarted;
}

inline void AppendNativeThoughtDeltaBatch(std::wstring &batch, bool separator,
                                          const std::wstring &text)
{
    if (separator) batch += L"\n\n";
    batch += text;
}

inline const Json *NativeChatStreamMcpEvent(const Json &frame) noexcept
{
    if (!frame.is_object()) return nullptr;
    const auto event = frame.find("strata_mcp");
    return event != frame.end() && event->is_object() ? &*event : nullptr;
}

inline NativeChatStreamDelta ParseNativeChatStreamDelta(const Json &frame)
{
    if (!frame.is_object()) return {};
    const auto choices = frame.find("choices");
    if (choices == frame.end() || !choices->is_array() || choices->empty() || !(*choices)[0].is_object())
        return {};
    const auto delta = (*choices)[0].find("delta");
    if (delta == (*choices)[0].end() || !delta->is_object()) return {};
    NativeChatStreamDelta result;
    const auto reasoning = delta->find("reasoning_content");
    if (reasoning != delta->end() && reasoning->is_string()) result.reasoning = reasoning->get<std::string>();
    const auto content = delta->find("content");
    if (content != delta->end() && content->is_string()) result.content = content->get<std::string>();
    const auto toolCalls = delta->find("tool_calls");
    if (toolCalls != delta->end() && toolCalls->is_array())
    {
        result.toolCalls.reserve(toolCalls->size());
        for (const auto &call : *toolCalls)
        {
            if (!call.is_object()) continue;
            const auto index = call.find("index");
            if (index == call.end() || !index->is_number_integer()) continue;
            NativeChatToolCallDelta parsed;
            parsed.index = index->get<int>();
            const auto id = call.find("id");
            if (id != call.end() && id->is_string()) parsed.id = id->get<std::string>();
            const auto function = call.find("function");
            if (function != call.end() && function->is_object())
            {
                const auto name = function->find("name");
                if (name != function->end() && name->is_string()) parsed.name = name->get<std::string>();
                const auto arguments = function->find("arguments");
                if (arguments != function->end() && arguments->is_string())
                    parsed.arguments = arguments->get<std::string>();
            }
            result.toolCalls.push_back(std::move(parsed));
        }
    }
    return result;
}
