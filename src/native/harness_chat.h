#pragma once

#include "harness_mux_events.h"
#include "harness_transport.h"
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <exception>
#include <functional>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

struct HarnessChatRequest
{
    std::string sessionId;
    std::string agentPreset;
    std::string modelId;
    std::string reasoningEffort;
    std::string requestId;
    std::string workspace;
    Json content = Json::array();
};

struct HarnessChatCallbacks
{
    std::function<void(const std::string &)> sessionCreated;
    std::function<void(bool, const std::string &)> delta;
    std::function<void(const std::string &)> tool;
    std::function<void(const std::string &, const std::string &, const std::string &, bool)> toolCallDelta;
    std::function<bool(const HarnessRemoteEventFrame &)> approve;
    std::function<std::optional<Json>(const HarnessRemoteEventFrame &)> answerQuestions;
    std::function<void()> remoteCancel;
    std::function<void(const std::string &)> cancelSession;
    std::function<bool()> cancelled;
};

inline Json HarnessChatHealthSnapshot(const Json &health)
{
    Json snapshot = health.is_object() ? health : Json::object();
    auto stringField = [&](const char *key) {
        if (!snapshot.contains(key) || !snapshot[key].is_string()) snapshot[key] = "";
    };
    auto boolField = [&](const char *key) {
        if (!snapshot.contains(key) || !snapshot[key].is_boolean()) snapshot[key] = false;
    };
    stringField("model");
    stringField("model_label");
    stringField("version");
    stringField("status");
    boolField("api_key");
    boolField("images");
    boolField("videos");
    boolField("update_available");
    if (!snapshot.contains("max_context") || !snapshot["max_context"].is_number())
        snapshot["max_context"] = 0;

    Json defaults = Json::object();
    if (snapshot.contains("defaults") && snapshot["defaults"].is_object())
    {
        const auto &source = snapshot["defaults"];
        for (const auto *key : {"temperature", "top_p", "top_k", "min_p"})
            if (source.contains(key) && source[key].is_number()) defaults[key] = source[key];
        if (source.contains("reasoning_effort") && source["reasoning_effort"].is_string())
            defaults["reasoning_effort"] = source["reasoning_effort"];
    }
    snapshot["defaults"] = std::move(defaults);
    return snapshot;
}

inline std::string HarnessChatModelFromHealth(const Json &health)
{
    if (!health.is_object()) return {};
    const auto model = health.find("model");
    return model != health.end() && model->is_string() ? model->get<std::string>() : std::string();
}

inline std::string HarnessNextStreamId(const char *prefix)
{
    static std::atomic<std::uint64_t> next{1};
    return std::string("maya-win-manager-") + std::to_string(GetCurrentProcessId()) + "-" + prefix + "-" +
           std::to_string(next.fetch_add(1, std::memory_order_relaxed));
}

inline HarnessMuxFrame HarnessCheckedApi(HarnessRemoteMuxConnection &connection, const std::string &endpoint,
                                         const Json &payload)
{
    const auto response = connection.CallApi(endpoint, payload);
    if (!response.ok)
    {
        const auto code = response.errorCode.empty() ? std::string("unknown") : response.errorCode;
        std::string detail = response.errorMessage;
        if (detail.size() > 512)
        {
            detail.resize(512);
            detail += "...";
        }
        for (auto &character : detail)
            if (static_cast<unsigned char>(character) < 0x20 || character == 0x7f) character = ' ';
        throw std::runtime_error("DeepSeek Harness " + endpoint + " failed (" + code + ")" +
                                 (detail.empty() ? std::string(".") : std::string(": ") + detail));
    }
    HarnessMuxFrame frame;
    frame.kind = HarnessMuxFrameKind::FRAME_ITEM;
    frame.value = response.value;
    return frame;
}

inline std::string HarnessReadSessionId(HarnessRemoteMuxConnection &connection, const std::string &workspace,
                                        const std::string &agentPreset = {})
{
    const auto open = HarnessSessionCreateOpen(HarnessNextStreamId("create"), workspace, {}, agentPreset);
    const auto frame = HarnessCheckedApi(connection, "session/create", open["payload"]);
    return HarnessCreatedSessionId(frame);
}

inline void HarnessSelectSessionModel(HarnessRemoteMuxConnection &connection, const std::string &sessionId,
                                      const std::string &modelId, const std::string &reasoningEffort)
{
    const auto open = HarnessSessionSelectModelOpen(HarnessNextStreamId("model"), sessionId,
                                                     "maya-local", modelId, reasoningEffort);
    const auto frame = HarnessCheckedApi(connection, "session/selectModel", open["payload"]);
    ValidateHarnessModelSelectionAccepted(frame, "maya-local", modelId, reasoningEffort);
}

inline bool HarnessEventBelongsToSession(const HarnessRemoteEventFrame &event, const std::string &sessionId)
{
    if (event.agentId == sessionId) return true;
    return event.request.is_object() && event.request.contains("sessionId") &&
           event.request["sessionId"].is_string() && event.request["sessionId"] == sessionId;
}

inline bool HarnessRemoteEventNeedsAsyncUi(const HarnessRemoteEventFrame &event, const std::string &sessionId)
{
    return event.kind == HarnessRemoteEventKind::WATERFALL && HarnessEventBelongsToSession(event, sessionId) &&
           (event.event == "approval/request" || event.event == "user-questions/request");
}

inline void HarnessReplyRemoteEvent(HarnessRemoteMuxConnection &connection, const std::string &clientId,
                                    const HarnessRemoteEventFrame &event, const Json &outcome)
{
    const auto payload = HarnessRemoteEventResultPayload(clientId, event.eventId, outcome);
    HarnessCheckedApi(connection, "$events/result", payload);
}

inline void HarnessCancelSession(HarnessRemoteMuxConnection &connection, const std::string &sessionId)
{
    const auto request = HarnessSessionCancelOpen(HarnessNextStreamId("cancel"), sessionId);
    const auto result = HarnessCheckedApi(connection, "session/cancel", request["payload"]);
    if (!result.value.is_object() || !result.value.contains("accepted") ||
        !result.value["accepted"].is_boolean() || !result.value["accepted"].get<bool>())
        throw std::runtime_error("DeepSeek Harness did not accept the session cancellation.");
}

inline std::optional<Json> HarnessRemoteEventOutcome(const HarnessRemoteEventFrame &event,
                                                      const std::string &sessionId,
                                                      const HarnessChatCallbacks &callbacks)
{
    if (event.kind == HarnessRemoteEventKind::CANCEL)
    {
        if (callbacks.remoteCancel) callbacks.remoteCancel();
        return std::nullopt;
    }
    if (event.kind != HarnessRemoteEventKind::WATERFALL) return std::nullopt;
    if (!HarnessEventBelongsToSession(event, sessionId))
        return Json{{"kind", "next"}};
    if (event.event == "approval/request")
    {
        const bool allow = callbacks.approve && callbacks.approve(event);
        return Json{{"kind", "result"}, {"value", allow ? "allowed-once" : "rejected"}};
    }
    if (event.event == "user-questions/request")
    {
        try
        {
            ValidateHarnessUserQuestionsRequest(event.request);
        }
        catch (const std::exception &)
        {
            return Json{{"kind", "rejected"},
                        {"error", {{"name", "TypeError"},
                                   {"message", "DeepSeek Harness sent an invalid user-question request."},
                                   {"code", "INVALID_QUESTION"}}}};
        }
        if (!callbacks.answerQuestions)
            return Json{{"kind", "rejected"},
                        {"error", {{"name", "NotSupportedError"},
                                   {"message", "Maya Win-Manager has no handler for Harness user questions."},
                                   {"code", "UNSUPPORTED_QUESTION"}}}};
        const auto answer = callbacks.answerQuestions(event);
        if (!answer)
            return Json{{"kind", "rejected"},
                        {"error", {{"name", "AbortError"},
                                   {"message", "The Harness user-question request was cancelled."},
                                   {"code", "ASK_ABORTED"}}}};
        try
        {
            ValidateHarnessUserQuestionsAnswer(event.request, *answer);
        }
        catch (const std::exception &)
        {
            return Json{{"kind", "rejected"},
                        {"error", {{"name", "TypeError"},
                                   {"message", "Maya Win-Manager produced an invalid Harness user-question answer."},
                                   {"code", "INVALID_ANSWER"}}}};
        }
        return Json{{"kind", "result"}, {"value", *answer}};
    }
    return Json{{"kind", "rejected"},
                {"error", {{"name", "NotSupportedError"},
                           {"message", "This DeepSeek Harness event is not implemented in Maya Win-Manager."},
                           {"code", "UNSUPPORTED_EVENT"}}}};
}

inline void HarnessHandleRemoteEvent(HarnessRemoteMuxConnection &connection, const std::string &clientId,
                                     const HarnessRemoteEventFrame &event, const std::string &sessionId,
                                     const HarnessChatCallbacks &callbacks)
{
    const auto outcome = HarnessRemoteEventOutcome(event, sessionId, callbacks);
    if (outcome) HarnessReplyRemoteEvent(connection, clientId, event, *outcome);
}

inline void HarnessRunChat(HarnessRemoteMuxConnection &connection, HarnessChatRequest request,
                           const HarnessChatCallbacks &callbacks)
{
    if (request.modelId.empty() || request.requestId.empty() || request.content.empty() || !request.content.is_array() ||
        request.workspace.empty())
        throw std::invalid_argument("Harness Chat requires the selected Maya model, a user message, and a workspace.");
    if (!request.reasoningEffort.empty() && request.reasoningEffort != "low" &&
        request.reasoningEffort != "high" && request.reasoningEffort != "max")
        throw std::invalid_argument("Harness Chat received an unsupported reasoning effort.");

    if (request.sessionId.empty())
    {
        request.sessionId = HarnessReadSessionId(connection, request.workspace, request.agentPreset);
        if (callbacks.sessionCreated) callbacks.sessionCreated(request.sessionId);
    }
    std::atomic_bool cancelSent{false}, cancelFailed{false}, stopCancelWatcher{false};
    std::thread cancelWatcher;
    struct CancelWatcherJoin
    {
        std::atomic_bool &stop;
        std::thread &worker;
        ~CancelWatcherJoin()
        {
            stop.store(true, std::memory_order_relaxed);
            if (worker.joinable()) worker.join();
        }
    } cancelWatcherJoin{stopCancelWatcher, cancelWatcher};
    auto sendCancellation = [&] {
        if (cancelSent.exchange(true, std::memory_order_acq_rel)) return;
        try
        {
            if (callbacks.cancelSession) callbacks.cancelSession(request.sessionId);
            else HarnessCancelSession(connection, request.sessionId);
        }
        catch (...) { cancelFailed.store(true, std::memory_order_release); }
    };
    std::mutex remoteEventMutex;
    std::condition_variable remoteEventReady;
    std::deque<HarnessRemoteEventFrame> pendingRemoteEvents;
    std::exception_ptr remoteEventFailure;
    std::size_t remoteEventCount = 0;
    bool stopRemoteEventWorker = false;
    std::thread remoteEventWorker;
    struct RemoteEventWorkerJoin
    {
        std::thread &worker;
        std::mutex &mutex;
        std::condition_variable &ready;
        bool &stopping;
        void Stop() noexcept
        {
            { std::lock_guard<std::mutex> lock(mutex); stopping = true; }
            ready.notify_all();
            if (worker.joinable()) worker.join();
        }
        ~RemoteEventWorkerJoin() { Stop(); }
    } remoteEventWorkerJoin{remoteEventWorker, remoteEventMutex, remoteEventReady, stopRemoteEventWorker};
    auto throwRemoteEventFailure = [&] {
        std::exception_ptr failure;
        { std::lock_guard<std::mutex> lock(remoteEventMutex); failure = remoteEventFailure; }
        if (failure) std::rethrow_exception(failure);
    };
    auto stopIfCancelled = [&] {
        if (callbacks.cancelled && callbacks.cancelled())
        {
            sendCancellation();
            if (cancelFailed.load(std::memory_order_acquire))
                throw std::runtime_error("DeepSeek Harness could not cancel the active chat session.");
            throw std::runtime_error("Harness Chat was cancelled.");
        }
    };
    stopIfCancelled();
    HarnessSelectSessionModel(connection, request.sessionId, request.modelId, request.reasoningEffort);
    stopIfCancelled();

    const auto followId = HarnessNextStreamId("follow");
    const auto eventId = HarnessNextStreamId("events");
    connection.SendText(HarnessSessionFollowOpen(followId, request.sessionId).dump());
    connection.SendText(HarnessRemoteEventStreamOpen(eventId).dump());

    std::string clientId;
    bool gotSnapshot = false;
    std::uint64_t followCursor = 0;
    for (unsigned int count = 0; count < 100 && (!gotSnapshot || clientId.empty()); ++count)
    {
        stopIfCancelled();
        std::string wire;
        if (!connection.ReceiveText(wire)) throw std::runtime_error("Harness closed the session stream before Chat started.");
        const auto frame = ParseHarnessMuxFrame(wire);
        if (frame.kind == HarnessMuxFrameKind::FRAME_ERROR)
            throw std::runtime_error("Harness could not open the native Chat session stream (" + frame.errorCode + ").");
        if (frame.kind != HarnessMuxFrameKind::FRAME_ITEM) continue;
        if (frame.streamId == followId)
        {
            const auto follow = ParseHarnessSessionFollowValue(frame.value);
            gotSnapshot = follow.kind == HarnessSessionFollowKind::SNAPSHOT;
            if (gotSnapshot) followCursor = follow.value["cursor"].get<std::uint64_t>();
        }
        else if (frame.streamId == eventId)
        {
            const auto event = ParseHarnessRemoteEventFrame(frame.value);
            if (event.kind == HarnessRemoteEventKind::READY) clientId = event.clientId;
        }
    }
    if (!gotSnapshot || clientId.empty())
        throw std::runtime_error("Harness did not establish both authenticated Chat and approval streams.");

    const auto prompt = HarnessSessionPromptOpen(HarnessNextStreamId("prompt"), request.sessionId,
        request.requestId, request.content);
    stopIfCancelled();
    const auto accepted = HarnessCheckedApi(connection, "session/prompt", prompt["payload"]);
    ValidateHarnessPromptAccepted(accepted);
    if (callbacks.cancelled && callbacks.cancelSession)
    {
        cancelWatcher = std::thread([&] {
            while (!stopCancelWatcher.load(std::memory_order_relaxed))
            {
                if (callbacks.cancelled())
                {
                    sendCancellation();
                    return;
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(50));
            }
        });
    }

    remoteEventWorker = std::thread([&] {
        for (;;)
        {
            HarnessRemoteEventFrame event;
            {
                std::unique_lock<std::mutex> lock(remoteEventMutex);
                remoteEventReady.wait(lock, [&] { return stopRemoteEventWorker || !pendingRemoteEvents.empty(); });
                if (pendingRemoteEvents.empty())
                {
                    if (stopRemoteEventWorker) return;
                    continue;
                }
                event = std::move(pendingRemoteEvents.front());
                pendingRemoteEvents.pop_front();
            }
            try
            {
                HarnessHandleRemoteEvent(connection, clientId, event, request.sessionId, callbacks);
            }
            catch (...)
            {
                {
                    std::lock_guard<std::mutex> lock(remoteEventMutex);
                    if (!remoteEventFailure) remoteEventFailure = std::current_exception();
                    stopRemoteEventWorker = true;
                    pendingRemoteEvents.clear();
                }
                if (callbacks.remoteCancel) callbacks.remoteCancel();
                sendCancellation();
                remoteEventReady.notify_all();
                return;
            }
        }
    });

    bool done = false;
    std::unordered_set<std::string> announcedTools;
    std::unordered_map<std::string, std::size_t> toolArgumentBytes;
    std::unordered_set<std::string> oversizedToolArguments;
    try
    {
        while (!done)
        {
            throwRemoteEventFailure();
            stopIfCancelled();
            std::string wire;
            if (!connection.ReceiveText(wire)) throw std::runtime_error("Harness closed the live Chat stream.");
            throwRemoteEventFailure();
            const auto frame = ParseHarnessMuxFrame(wire);
            if (frame.kind == HarnessMuxFrameKind::FRAME_ERROR)
            {
                if (frame.streamId == followId || frame.streamId == eventId)
                    throw std::runtime_error("Harness live Chat stream failed (" + frame.errorCode + ").");
                continue;
            }
            if (frame.kind != HarnessMuxFrameKind::FRAME_ITEM) continue;
            if (frame.streamId == eventId)
            {
                const auto event = ParseHarnessRemoteEventFrame(frame.value);
                if (HarnessRemoteEventNeedsAsyncUi(event, request.sessionId))
                {
                    {
                        std::lock_guard<std::mutex> lock(remoteEventMutex);
                        if (remoteEventCount >= 64)
                            throw std::runtime_error("DeepSeek Harness produced more than 64 approval or question prompts in one chat turn.");
                        if (stopRemoteEventWorker)
                        {
                            if (remoteEventFailure) std::rethrow_exception(remoteEventFailure);
                            throw std::runtime_error("DeepSeek Harness event handling is no longer available.");
                        }
                        ++remoteEventCount;
                        pendingRemoteEvents.push_back(event);
                    }
                    remoteEventReady.notify_one();
                }
                else HarnessHandleRemoteEvent(connection, clientId, event, request.sessionId, callbacks);
                continue;
            }
            if (frame.streamId != followId) continue;
            const auto follow = ParseHarnessSessionFollowValue(frame.value);
            if (follow.kind == HarnessSessionFollowKind::DURABLE_EVENT)
            {
                const auto &event = follow.value["event"];
                if (!event.is_object() || !event.contains("seq") || !HarnessMuxNonNegativeInteger(event["seq"]))
                    throw std::runtime_error("Harness session follow event has no valid sequence number.");
                const auto sequence = event["seq"].get<std::uint64_t>();
                if (sequence <= followCursor) continue;
                followCursor = sequence;
                if (event.contains("type") && event["type"].is_string() && event["type"] == "turn/end") done = true;
                continue;
            }
            if (follow.kind != HarnessSessionFollowKind::ASSISTANT_STREAM) continue;
            const auto &assistant = follow.assistantFrame;
            if (assistant["type"] == "end") continue;
            if (assistant["type"] != "chunk") continue;
            const auto &chunk = assistant["chunk"];
            const auto kind = ParseHarnessAssistantChunk(chunk);
            if (kind == HarnessAssistantChunkKind::TEXT_DELTA || kind == HarnessAssistantChunkKind::REASONING_DELTA)
            {
                if (callbacks.delta) callbacks.delta(kind == HarnessAssistantChunkKind::REASONING_DELTA,
                                                      chunk.value("text", std::string()));
            }
            else if (kind == HarnessAssistantChunkKind::TOOL_CALL_DELTA)
            {
                const auto id = chunk.value("id", std::string());
                const auto name = chunk.value("name", std::string());
                const bool firstToolChunk = announcedTools.insert(id).second;
                if (firstToolChunk && announcedTools.size() > 64)
                    throw std::runtime_error("DeepSeek Harness produced more than 64 tool calls in one chat turn.");
                if (firstToolChunk && callbacks.tool)
                    callbacks.tool(name.empty() ? std::string("Harness tool") : name);
                if (callbacks.toolCallDelta && !oversizedToolArguments.count(id))
                {
                    const auto &argumentsDelta = chunk["argumentsDelta"].get_ref<const std::string &>();
                    auto &totalBytes = toolArgumentBytes[id];
                    if (totalBytes > HarnessToolArgumentCaptureLimit ||
                        argumentsDelta.size() > HarnessToolArgumentCaptureLimit - totalBytes)
                    {
                        oversizedToolArguments.insert(id);
                        callbacks.toolCallDelta(id, name, {}, true);
                    }
                    else
                    {
                        totalBytes += argumentsDelta.size();
                        callbacks.toolCallDelta(id, name, argumentsDelta, false);
                    }
                }
            }
        }
    }
    catch (...)
    {
        if (callbacks.remoteCancel) callbacks.remoteCancel();
        throw;
    }
    remoteEventWorkerJoin.Stop();
    throwRemoteEventFailure();
}
