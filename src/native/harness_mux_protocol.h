#pragma once

#include "../config.h"
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

enum class HarnessMuxFrameKind
{
    FRAME_ITEM,
    FRAME_ERROR,
    FRAME_END
};

enum class HarnessSessionFollowKind
{
    SNAPSHOT,
    DURABLE_EVENT,
    ASSISTANT_STREAM
};

struct HarnessMuxFrame
{
    HarnessMuxFrameKind kind = HarnessMuxFrameKind::FRAME_END;
    std::string streamId;
    Json value;
    std::string errorCode;
    std::string errorMessage;
    Json errorDetails = Json::object();
};

struct HarnessSessionFollowFrame
{
    HarnessSessionFollowKind kind = HarnessSessionFollowKind::DURABLE_EVENT;
    Json value;
    Json assistantFrame;
};

inline bool HarnessMuxHasExactKeys(const Json &value, std::initializer_list<const char *> keys)
{
    if (!value.is_object() || value.size() != keys.size()) return false;
    for (const auto *key : keys)
        if (!value.contains(key)) return false;
    return true;
}

inline Json HarnessMuxOpen(std::string streamId, std::string endpoint, Json payload)
{
    if (streamId.empty() || endpoint.empty())
        throw std::invalid_argument("Harness Remote MUX requires a stream id and endpoint.");
    return Json{{"type", "open"}, {"streamId", std::move(streamId)},
                {"endpoint", std::move(endpoint)}, {"payload", std::move(payload)}};
}

inline Json HarnessMuxCancel(std::string streamId)
{
    if (streamId.empty()) throw std::invalid_argument("Harness Remote MUX requires a stream id to cancel.");
    return Json{{"type", "cancel"}, {"streamId", std::move(streamId)}};
}

inline Json HarnessSessionFollowPayload(const std::string &sessionId)
{
    if (sessionId.empty()) throw std::invalid_argument("Harness session follow requires a session id.");
    return Json{{"address", {{"kind", "session"}, {"sessionId", sessionId}}},
                {"assistantStream", true}};
}

inline Json HarnessSessionFollowOpen(const std::string &streamId, const std::string &sessionId)
{
    return HarnessMuxOpen(streamId, "session/follow",
                          Json{{"args", {{"request", HarnessSessionFollowPayload(sessionId)}}}});
}

inline Json HarnessSessionCreateOpen(const std::string &streamId, const std::string &cwd,
                                     const std::string &sessionId = {}, const std::string &agentPreset = {})
{
    Json request = Json::object();
    if (!cwd.empty()) request["cwd"] = cwd;
    if (!sessionId.empty()) request["sessionId"] = sessionId;
    if (!agentPreset.empty()) request["agentPreset"] = agentPreset;
    return HarnessMuxOpen(streamId, "session/create", Json{{"args", {{"request", std::move(request)}}}});
}

inline Json HarnessSessionSelectModelOpen(const std::string &streamId, const std::string &sessionId,
                                          const std::string &provider, const std::string &model,
                                          const std::string &reasoningEffort = {})
{
    const auto validIdentity = [](const std::string &value, std::size_t maximum) {
        return !value.empty() && value.size() <= maximum && value.find('\0') == std::string::npos;
    };
    if (!validIdentity(streamId, 512) || !validIdentity(sessionId, 512) ||
        !validIdentity(provider, 256) || !validIdentity(model, 512))
        throw std::invalid_argument("Harness model selection requires bounded session, provider, and model ids.");
    if (!reasoningEffort.empty() && reasoningEffort != "low" && reasoningEffort != "high" && reasoningEffort != "max")
        throw std::invalid_argument("Harness reasoning effort must be model default, low, high, or max.");

    Json request{{"sessionId", sessionId}, {"provider", provider}, {"model", model}};
    if (!reasoningEffort.empty()) request["reasoningEffort"] = reasoningEffort;
    return HarnessMuxOpen(streamId, "session/selectModel",
                          Json{{"args", {{"request", std::move(request)}}}});
}

inline void ValidateHarnessModelSelectionAccepted(const HarnessMuxFrame &frame, const std::string &provider,
                                                  const std::string &model, const std::string &reasoningEffort = {})
{
    if (frame.kind != HarnessMuxFrameKind::FRAME_ITEM ||
        !HarnessMuxHasExactKeys(frame.value, {"selected"}) || !frame.value["selected"].is_object())
        throw std::runtime_error("Harness did not return a valid selected model.");
    const auto &selected = frame.value["selected"];
    const bool withEffort = HarnessMuxHasExactKeys(selected, {"provider", "model", "reasoningEffort"});
    const bool withoutEffort = HarnessMuxHasExactKeys(selected, {"provider", "model"});
    if ((!withEffort && !withoutEffort) || !selected["provider"].is_string() || !selected["model"].is_string() ||
        selected["provider"] != provider || selected["model"] != model ||
        (!reasoningEffort.empty() && (!withEffort || !selected["reasoningEffort"].is_string() ||
                                      selected["reasoningEffort"] != reasoningEffort)))
        throw std::runtime_error("Harness selected a different model or reasoning level than Maya Chat requested.");
}

inline Json HarnessSessionPromptOpen(const std::string &streamId, const std::string &sessionId,
                                     const std::string &requestId, const Json &content,
                                     const std::string &mode = "queue", const std::string &clientTimeZone = {})
{
    if (sessionId.empty() || requestId.empty())
        throw std::invalid_argument("Harness prompts require a session id and a fresh request id.");
    if (mode != "queue" && mode != "steer")
        throw std::invalid_argument("Harness prompt mode must be queue or steer.");
    if (!content.is_array())
        throw std::invalid_argument("Harness prompt content must be an array.");

    Json request{{"requestId", requestId}, {"sessionId", sessionId}, {"mode", mode}, {"content", content}};
    if (!clientTimeZone.empty()) request["clientTimeZone"] = clientTimeZone;
    return HarnessMuxOpen(streamId, "session/prompt", Json{{"args", {{"request", std::move(request)}}}});
}

inline Json HarnessSessionCancelOpen(const std::string &streamId, const std::string &sessionId)
{
    if (sessionId.empty()) throw std::invalid_argument("Harness cancellation requires a session id.");
    return HarnessMuxOpen(streamId, "session/cancel", Json{{"args", {{"request", {{"sessionId", sessionId}}}}}});
}

inline bool HarnessMuxNonNegativeInteger(const Json &value)
{
    if (value.is_number_unsigned()) return true;
    return value.is_number_integer() && value.get<std::int64_t>() >= 0;
}

enum class HarnessAssistantChunkKind
{
    BLOCK_START,
    TEXT_DELTA,
    REASONING_DELTA,
    TOOL_CALL_DELTA,
    BLOCK_END,
    USAGE,
    FINISH
};

constexpr std::size_t HarnessToolArgumentCaptureLimit = 32 * 1024;
constexpr std::size_t HarnessToolArgumentDeltaMaxBytes = 256 * 1024;

inline bool HarnessAssistantCount(const Json &value)
{
    if (value.is_number_unsigned()) return true;
    if (value.is_number_integer()) return value.get<std::int64_t>() >= 0;
    return value.is_number_float() && std::isfinite(value.get<double>()) && value.get<double>() >= 0.0;
}

inline bool HarnessAssistantString(const Json &value, std::size_t maximum, bool nonempty = false)
{
    return value.is_string() && value.get_ref<const std::string &>().size() <= maximum &&
           (!nonempty || !value.get_ref<const std::string &>().empty()) &&
           value.get_ref<const std::string &>().find('\0') == std::string::npos;
}

inline HarnessAssistantChunkKind ParseHarnessAssistantChunk(const Json &chunk)
{
    if (!chunk.is_object() || !chunk.contains("type") || !chunk["type"].is_string())
        throw std::runtime_error("Harness assistant stream chunk is malformed.");
    const auto type = chunk["type"].get<std::string>();
    if (type == "block-start")
    {
        if (!HarnessMuxHasExactKeys(chunk, {"type", "index", "blockType"}) ||
            !HarnessMuxNonNegativeInteger(chunk["index"]) || !HarnessAssistantString(chunk["blockType"], 128, true))
            throw std::runtime_error("Harness assistant block-start chunk is malformed.");
        return HarnessAssistantChunkKind::BLOCK_START;
    }
    if (type == "text-delta" || type == "reasoning-delta")
    {
        if (!HarnessMuxHasExactKeys(chunk, {"type", "index", "text"}) ||
            !HarnessMuxNonNegativeInteger(chunk["index"]) || !HarnessAssistantString(chunk["text"], 32 * 1024 * 1024))
            throw std::runtime_error("Harness assistant text chunk is malformed.");
        return type == "text-delta" ? HarnessAssistantChunkKind::TEXT_DELTA
                                      : HarnessAssistantChunkKind::REASONING_DELTA;
    }
    if (type == "tool-call-delta")
    {
        const bool withName = HarnessMuxHasExactKeys(chunk, {"type", "index", "id", "name", "argumentsDelta"});
        const bool withoutName = HarnessMuxHasExactKeys(chunk, {"type", "index", "id", "argumentsDelta"});
        if ((!withName && !withoutName) || !HarnessMuxNonNegativeInteger(chunk.value("index", Json())) ||
            !HarnessAssistantString(chunk.value("id", Json()), 512, true) ||
            (withName && !HarnessAssistantString(chunk["name"], 512)) ||
            !HarnessAssistantString(chunk.value("argumentsDelta", Json()), HarnessToolArgumentDeltaMaxBytes))
            throw std::runtime_error("Harness assistant tool-call chunk is malformed.");
        return HarnessAssistantChunkKind::TOOL_CALL_DELTA;
    }
    if (type == "block-end")
    {
        if (!HarnessMuxHasExactKeys(chunk, {"type", "index", "block"}) ||
            !HarnessMuxNonNegativeInteger(chunk["index"]) || !chunk["block"].is_object() ||
            !chunk["block"].contains("type") || !HarnessAssistantString(chunk["block"]["type"], 128, true))
            throw std::runtime_error("Harness assistant block-end chunk is malformed.");
        return HarnessAssistantChunkKind::BLOCK_END;
    }
    if (type == "usage")
    {
        if (!HarnessMuxHasExactKeys(chunk, {"type", "usage"}) || !chunk["usage"].is_object() ||
            !chunk["usage"].contains("inputTokens") || !chunk["usage"].contains("outputTokens"))
            throw std::runtime_error("Harness assistant usage chunk is malformed.");
        const auto &usage = chunk["usage"];
        for (auto it = usage.begin(); it != usage.end(); ++it)
        {
            const auto key = it.key();
            if (key != "inputTokens" && key != "outputTokens" && key != "totalTokens" &&
                key != "cacheReadTokens" && key != "cacheWriteTokens" && key != "reasoningTokens")
                throw std::runtime_error("Harness assistant usage chunk has an unsupported field.");
            if (!HarnessAssistantCount(it.value()))
                throw std::runtime_error("Harness assistant usage count is invalid.");
        }
        if (!HarnessAssistantCount(usage["inputTokens"]) || !HarnessAssistantCount(usage["outputTokens"]))
            throw std::runtime_error("Harness assistant usage chunk is missing token counts.");
        return HarnessAssistantChunkKind::USAGE;
    }
    if (type == "finish")
    {
        if ((!HarnessMuxHasExactKeys(chunk, {"type", "reason"}) &&
             !HarnessMuxHasExactKeys(chunk, {"type", "reason", "replayState"})) ||
            !chunk["reason"].is_object() || !chunk["reason"].contains("kind") ||
            !HarnessAssistantString(chunk["reason"]["kind"], 128, true))
            throw std::runtime_error("Harness assistant finish chunk is malformed.");
        if (chunk.contains("replayState"))
        {
            const auto &state = chunk["replayState"];
            if ((!HarnessMuxHasExactKeys(state, {"response"}) &&
                 !HarnessMuxHasExactKeys(state, {"response", "blocks"})) ||
                (state.contains("blocks") && !state["blocks"].is_array()))
                throw std::runtime_error("Harness assistant replay state is malformed.");
        }
        return HarnessAssistantChunkKind::FINISH;
    }
    throw std::runtime_error("Harness assistant stream chunk has an unsupported type.");
}

inline void ValidateHarnessAssistantStreamFrame(const Json &frame)
{
    if (!frame.is_object() || !frame.contains("type") || !frame["type"].is_string() ||
        !frame.contains("attemptId") || !frame["attemptId"].is_string() ||
        frame["attemptId"].get<std::string>().empty() || !frame.contains("revision") ||
        !HarnessMuxNonNegativeInteger(frame["revision"]))
        throw std::runtime_error("Harness assistant stream frame is malformed.");

    const auto type = frame["type"].get<std::string>();
    if (type == "start")
    {
        if (!HarnessMuxHasExactKeys(frame, {"type", "attemptId", "revision", "startedAfterSeq", "turn", "step"}) ||
            !HarnessMuxNonNegativeInteger(frame["turn"]) || !HarnessMuxNonNegativeInteger(frame["step"]))
            throw std::runtime_error("Harness assistant stream start frame is malformed.");
        return;
    }
    if (type == "chunk")
    {
        if (!HarnessMuxHasExactKeys(frame, {"type", "attemptId", "revision", "index", "time", "chunk"}) ||
            !HarnessMuxNonNegativeInteger(frame["index"]) || !frame["time"].is_number() ||
            !std::isfinite(frame["time"].get<double>()) || !frame["chunk"].is_object())
            throw std::runtime_error("Harness assistant stream chunk frame is malformed.");
        ParseHarnessAssistantChunk(frame["chunk"]);
        return;
    }
    if (type == "end")
    {
        if (!HarnessMuxHasExactKeys(frame, {"type", "attemptId", "revision", "index", "outcome"}) ||
            !HarnessMuxNonNegativeInteger(frame["index"]) || !frame["outcome"].is_object() ||
            !frame["outcome"].contains("kind") || !frame["outcome"]["kind"].is_string())
            throw std::runtime_error("Harness assistant stream end frame is malformed.");
        const auto kind = frame["outcome"]["kind"].get<std::string>();
        if (kind == "abandoned" && HarnessMuxHasExactKeys(frame["outcome"], {"kind"})) return;
        if (kind == "committed" &&
            HarnessMuxHasExactKeys(frame["outcome"], {"kind", "eventType", "seq"}) &&
            frame["outcome"]["eventType"].is_string() &&
            (frame["outcome"]["eventType"] == "assistant/message" ||
             frame["outcome"]["eventType"] == "assistant/attempt") &&
            HarnessMuxNonNegativeInteger(frame["outcome"]["seq"]))
            return;
    }
    throw std::runtime_error("Harness assistant stream frame has an unsupported type.");
}

inline HarnessSessionFollowFrame ParseHarnessSessionFollowValue(const Json &value)
{
    if (!value.is_object() || !value.contains("type") || !value["type"].is_string())
        throw std::runtime_error("Harness session follow returned a malformed value.");

    HarnessSessionFollowFrame result;
    result.value = value;
    const auto type = value["type"].get<std::string>();
    if (type == "snapshot")
    {
        if ((!HarnessMuxHasExactKeys(value, {"type", "header", "cursor", "records", "hasMore", "projections"}) &&
             !HarnessMuxHasExactKeys(value, {"type", "header", "cursor", "records", "hasMore", "projections", "assistantStream"})) ||
            !value["header"].is_object() || !HarnessMuxNonNegativeInteger(value["cursor"]) ||
            !value["records"].is_array() || !value["hasMore"].is_boolean() || !value["projections"].is_object())
            throw std::runtime_error("Harness session follow snapshot is malformed.");
        if (value.contains("assistantStream"))
        {
            const auto &baseline = value["assistantStream"];
            if ((!HarnessMuxHasExactKeys(baseline, {"revision"}) &&
                 !HarnessMuxHasExactKeys(baseline, {"revision", "activeAttempt"})) ||
                !HarnessMuxNonNegativeInteger(baseline["revision"]))
                throw std::runtime_error("Harness assistant stream baseline is malformed.");
            if (baseline.contains("activeAttempt"))
            {
                const auto &attempt = baseline["activeAttempt"];
                if (!HarnessMuxHasExactKeys(attempt, {"attemptId", "startedAfterSeq", "turn", "step", "nextIndex", "stream"}) ||
                    !attempt.contains("attemptId") || !attempt["attemptId"].is_string() ||
                    attempt["attemptId"].get<std::string>().empty() || !attempt.contains("nextIndex") ||
                    !HarnessMuxNonNegativeInteger(attempt["turn"]) || !HarnessMuxNonNegativeInteger(attempt["step"]) ||
                    !HarnessMuxNonNegativeInteger(attempt["nextIndex"]) || !attempt["stream"].is_array())
                    throw std::runtime_error("Harness active assistant stream baseline is malformed.");
            }
        }
        result.kind = HarnessSessionFollowKind::SNAPSHOT;
        return result;
    }
    if (type == "event")
    {
        if (!HarnessMuxHasExactKeys(value, {"type", "event"}) || !value["event"].is_object())
            throw std::runtime_error("Harness session follow event is malformed.");
        result.kind = HarnessSessionFollowKind::DURABLE_EVENT;
        return result;
    }
    if (type == "assistant-stream")
    {
        if (!HarnessMuxHasExactKeys(value, {"type", "frame"}))
            throw std::runtime_error("Harness assistant stream envelope is malformed.");
        ValidateHarnessAssistantStreamFrame(value["frame"]);
        result.kind = HarnessSessionFollowKind::ASSISTANT_STREAM;
        result.assistantFrame = value["frame"];
        return result;
    }
    throw std::runtime_error("Harness session follow returned an unsupported frame type.");
}

inline HarnessMuxFrame ParseHarnessMuxFrame(const Json &value)
{
    if (!value.is_object() || !value.contains("type") || !value["type"].is_string() ||
        !value.contains("streamId") || !value["streamId"].is_string() || value["streamId"].get<std::string>().empty())
        throw std::runtime_error("Harness Remote MUX returned an invalid frame envelope.");

    HarnessMuxFrame frame;
    frame.streamId = value["streamId"].get<std::string>();
    const auto type = value["type"].get<std::string>();
    if (type == "item" &&
        (HarnessMuxHasExactKeys(value, {"type", "streamId"}) ||
         HarnessMuxHasExactKeys(value, {"type", "streamId", "value"})))
    {
        frame.kind = HarnessMuxFrameKind::FRAME_ITEM;
        if (value.contains("value")) frame.value = value["value"];
        return frame;
    }
    if (type == "end" && HarnessMuxHasExactKeys(value, {"type", "streamId"}))
    {
        frame.kind = HarnessMuxFrameKind::FRAME_END;
        return frame;
    }
    if (type == "error" && HarnessMuxHasExactKeys(value, {"type", "streamId", "error"}) &&
        HarnessMuxHasExactKeys(value["error"], {"code", "message", "details"}) &&
        value["error"]["code"].is_string() && value["error"]["message"].is_string() &&
        value["error"]["details"].is_object())
    {
        frame.kind = HarnessMuxFrameKind::FRAME_ERROR;
        frame.errorCode = value["error"]["code"].get<std::string>();
        frame.errorMessage = value["error"]["message"].get<std::string>();
        frame.errorDetails = value["error"]["details"];
        return frame;
    }
    throw std::runtime_error("Harness Remote MUX returned an unsupported or malformed frame.");
}

inline HarnessMuxFrame ParseHarnessMuxFrame(const std::string &wireText)
{
    const auto value = Json::parse(wireText, nullptr, false);
    if (value.is_discarded()) throw std::runtime_error("Harness Remote MUX returned invalid JSON.");
    return ParseHarnessMuxFrame(value);
}

inline std::string HarnessCreatedSessionId(const HarnessMuxFrame &frame)
{
    if (frame.kind != HarnessMuxFrameKind::FRAME_ITEM || !frame.value.is_object() ||
        (!HarnessMuxHasExactKeys(frame.value, {"sessionId"}) &&
         !HarnessMuxHasExactKeys(frame.value, {"sessionId", "agentPreset"})) ||
        !frame.value["sessionId"].is_string() || frame.value["sessionId"].get<std::string>().empty() ||
        (frame.value.contains("agentPreset") && !frame.value["agentPreset"].is_string()))
        throw std::runtime_error("Harness session/create returned an invalid session identity.");
    return frame.value["sessionId"].get<std::string>();
}

inline void ValidateHarnessPromptAccepted(const HarnessMuxFrame &frame)
{
    if (frame.kind != HarnessMuxFrameKind::FRAME_ITEM || !HarnessMuxHasExactKeys(frame.value, {"accepted"}) ||
        !frame.value["accepted"].is_boolean() || !frame.value["accepted"].get<bool>())
        throw std::runtime_error("Harness session/prompt did not accept the message.");
}
