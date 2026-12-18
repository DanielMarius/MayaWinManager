#include "harness_chat.h"
#include <functional>
#include <iostream>
#include <stdexcept>

static void Expect(bool condition, const char *message)
{
    if (!condition) throw std::runtime_error(message);
}

static void ExpectInvalid(const std::function<void()> &fn, const char *message)
{
    bool threw = false;
    try { fn(); } catch (const std::exception &) { threw = true; }
    Expect(threw, message);
}

int main()
{
    try
    {
        const auto open = HarnessRemoteEventStreamOpen("events-1");
        Expect(open["type"] == "open" && open["streamId"] == "events-1" && open["endpoint"] == "$events" &&
                   open["payload"] == Json{{"args", Json::object()}},
               "Remote Event stream open shape changed");

        const auto ready = ParseHarnessRemoteEventFrame(
            Json{{"type", "ready"}, {"clientId", "client-1"}, {"host", {{"home", "C:\\Users\\Test"}}}});
        Expect(ready.kind == HarnessRemoteEventKind::READY && ready.clientId == "client-1" &&
                   ready.hostHome == "C:\\Users\\Test",
               "Remote Event ready frame was not parsed");

        const auto emit = ParseHarnessRemoteEventFrame(
            Json{{"type", "emit"}, {"event", "session/changed"}, {"args", Json::array({Json{{"id", "s1"}}})}});
        Expect(emit.kind == HarnessRemoteEventKind::EMIT && emit.event == "session/changed" &&
                   emit.args.size() == 1 && emit.args[0]["id"] == "s1",
               "Remote Event notification data was not preserved");

        const auto approval = ParseHarnessRemoteEventFrame(
            Json{{"type", "waterfall"}, {"event", "approval/request"}, {"eventId", "event-1"},
                 {"agentId", "agent-1"}, {"request", {{"sessionId", "session-1"}, {"toolName", "read_file"},
                                                      {"callId", "call-1"}, {"reason", "Read a workspace file"}}}});
        Expect(approval.kind == HarnessRemoteEventKind::WATERFALL && approval.event == "approval/request" &&
                   approval.eventId == "event-1" && approval.agentId == "agent-1" &&
                   approval.request["callId"] == "call-1",
               "Remote approval request was not preserved for exact session/call correlation");

        const auto cancel = ParseHarnessRemoteEventFrame(Json{{"type", "cancel"}, {"eventId", "event-1"}});
        Expect(cancel.kind == HarnessRemoteEventKind::CANCEL && cancel.eventId == "event-1",
               "Remote Event cancellation was not parsed");

        const auto allowOnce = HarnessApprovalResultPayload(
            "client-1", "event-1", HarnessApprovalDecision::ALLOW_ONCE);
        Expect(allowOnce["args"]["clientId"] == "client-1" && allowOnce["args"]["eventId"] == "event-1" &&
                   allowOnce["args"]["outcome"] == Json{{"kind", "result"}, {"value", "allowed-once"}},
               "one-shot approval result envelope changed");

        const auto reject = HarnessApprovalResultPayload(
            "client-1", "event-2", HarnessApprovalDecision::REJECT);
        Expect(reject["args"]["outcome"] == Json{{"kind", "result"}, {"value", "rejected"}},
               "approval denial result was not preserved");
        const auto cancelApproval = HarnessApprovalResultPayload(
            "client-1", "event-2a", HarnessApprovalDecision::CANCEL);
        const auto unavailableApproval = HarnessApprovalResultPayload(
            "client-1", "event-2b", HarnessApprovalDecision::UNAVAILABLE);
        Expect(cancelApproval["args"]["outcome"]["value"] == "cancelled" &&
                   unavailableApproval["args"]["outcome"]["value"] == "unavailable",
               "approval cancellation or fail-closed result changed");
        const auto next = HarnessRemoteEventResultPayload("client-1", "event-3", Json{{"kind", "next"}});
        Expect(next["args"]["outcome"] == Json{{"kind", "next"}}, "waterfall delegation outcome changed");

        const Json userQuestionRequest{{"questions", Json::array({
            Json{{"id", "choice"}, {"header", "Mode"}, {"question", "Choose one"},
                 {"detail", "A single choice"}, {"options", Json::array({
                     Json{{"label", "Fast"}, {"description", "Lower resource use"}},
                     Json{{"label", "Accurate"}}})}},
            Json{{"id", "multi"}, {"question", "Choose any"}, {"multiSelect", true},
                 {"options", Json::array({Json{{"label", "A"}}, Json{{"label", "B"}}})}},
            Json{{"id", "open"}, {"question", "Add a note"}}
        })}};
        ValidateHarnessUserQuestionsRequest(userQuestionRequest);
        const Json userQuestionAnswer{{"answers", Json::array({
            Json{{"id", "choice"}, {"selected", Json::array({"Accurate"})}},
            Json{{"id", "multi"}, {"selected", Json::array({"A"})}, {"custom", "and a note"}},
            Json{{"id", "open"}, {"selected", Json::array()}, {"custom", "free text"}}
        })}};
        ValidateHarnessUserQuestionsAnswer(userQuestionRequest, userQuestionAnswer);
        const Json skippedQuestions{{"answers", Json::array({
            Json{{"id", "choice"}, {"selected", Json::array()}},
            Json{{"id", "multi"}, {"selected", Json::array()}},
            Json{{"id", "open"}, {"selected", Json::array()}}
        })}};
        ValidateHarnessUserQuestionsAnswer(userQuestionRequest, skippedQuestions);
        const Json customSingle{{"answers", Json::array({
            Json{{"id", "choice"}, {"selected", Json::array()}, {"custom", "custom choice"}},
            Json{{"id", "multi"}, {"selected", Json::array()}},
            Json{{"id", "open"}, {"selected", Json::array()}}
        })}};
        ValidateHarnessUserQuestionsAnswer(userQuestionRequest, customSingle);

        const Json recommendedQuestion{{"id", "recommended"}, {"question", "Pick"},
            {"options", Json::array({Json{{"label", "Fast (Recommended)"}}, Json{{"label", "Slow"}}})}};
        Expect(HarnessQuestionSubmittedOptionLabel(recommendedQuestion, "Fast (Recommended)") == "Fast",
               "Harness recommended suffix was not removed from the submitted answer");
        const Json recommendedRequest{{"questions", Json::array({recommendedQuestion})}};
        const Json recommendedAnswer{{"answers", Json::array({Json{{"id", "recommended"},
            {"selected", Json::array({"Fast"})}}})}};
        ValidateHarnessUserQuestionsAnswer(recommendedRequest, recommendedAnswer);

        const Json collidingRecommendedQuestion{{"id", "collision"}, {"question", "Pick"},
            {"options", Json::array({Json{{"label", "Fast (Recommended)"}}, Json{{"label", "Fast"}}})}};
        Expect(HarnessQuestionSubmittedOptionLabel(collidingRecommendedQuestion, "Fast (Recommended)") ==
                   "Fast (Recommended)",
               "Harness recommended suffix removal collided with an existing option value");
        const Json collidingRecommendedRequest{{"questions", Json::array({collidingRecommendedQuestion})}};
        const Json collidingRecommendedAnswer{{"answers", Json::array({Json{{"id", "collision"},
            {"selected", Json::array({"Fast (Recommended)"})}}})}};
        ValidateHarnessUserQuestionsAnswer(collidingRecommendedRequest, collidingRecommendedAnswer);

        const Json oneQuestion{{"questions", Json::array({
            Json{{"id", "choose"}, {"question", "Choose A"},
                 {"options", Json::array({Json{{"label", "A"}}, Json{{"label", "B"}}})}}
        })}};
        const Json oneAnswer{{"answers", Json::array({Json{{"id", "choose"},
                                                           {"selected", Json::array({"A"})}}})}};
        const auto makeQuestionEvent = [&](const std::string &session) {
            return ParseHarnessRemoteEventFrame(Json{
                {"type", "waterfall"}, {"event", "user-questions/request"},
                {"eventId", "question-event"}, {"agentId", "agent-1"},
                {"request", {{"sessionId", session}, {"questions", oneQuestion["questions"]}}}
            });
        };
        bool questionCallbackCalled = false;
        HarnessChatCallbacks questionCallbacks;
        questionCallbacks.answerQuestions = [&](const HarnessRemoteEventFrame &) -> std::optional<Json> {
            questionCallbackCalled = true;
            return oneAnswer;
        };
        const auto questionOutcome = HarnessRemoteEventOutcome(makeQuestionEvent("session-1"),
                                                                "session-1", questionCallbacks);
        Expect(questionCallbackCalled && questionOutcome &&
                   *questionOutcome == Json{{"kind", "result"}, {"value", oneAnswer}},
               "valid Harness question answer was not returned in the expected waterfall outcome");

        HarnessChatCallbacks invalidQuestionCallbacks;
        invalidQuestionCallbacks.answerQuestions = [](const HarnessRemoteEventFrame &) -> std::optional<Json> {
            return Json{{"answers", Json::array({Json{{"id", "choose"},
                {"selected", Json::array({"not-an-option"})}}})}};
        };
        const auto invalidAnswerOutcome = HarnessRemoteEventOutcome(makeQuestionEvent("session-1"),
            "session-1", invalidQuestionCallbacks);
        Expect(invalidAnswerOutcome && (*invalidAnswerOutcome)["kind"] == "rejected" &&
                   (*invalidAnswerOutcome)["error"]["code"] == "INVALID_ANSWER",
               "invalid native Harness question answer was not rejected");

        const auto cancelledQuestionOutcome = HarnessRemoteEventOutcome(makeQuestionEvent("session-1"),
            "session-1", HarnessChatCallbacks{});
        Expect(cancelledQuestionOutcome && (*cancelledQuestionOutcome)["kind"] == "rejected" &&
                   (*cancelledQuestionOutcome)["error"]["code"] == "UNSUPPORTED_QUESTION",
               "missing Harness question UI did not fail closed");
        HarnessChatCallbacks declinedQuestionCallbacks;
        declinedQuestionCallbacks.answerQuestions = [](const HarnessRemoteEventFrame &) -> std::optional<Json> {
            return std::nullopt;
        };
        const auto declinedQuestionOutcome = HarnessRemoteEventOutcome(makeQuestionEvent("session-1"),
            "session-1", declinedQuestionCallbacks);
        Expect(declinedQuestionOutcome && (*declinedQuestionOutcome)["error"]["code"] == "ASK_ABORTED",
               "cancelled Harness question was not reported as aborted");

        questionCallbackCalled = false;
        const auto unrelatedQuestionOutcome = HarnessRemoteEventOutcome(makeQuestionEvent("other-session"),
            "session-1", questionCallbacks);
        Expect(unrelatedQuestionOutcome && (*unrelatedQuestionOutcome)["kind"] == "next" &&
                   !questionCallbackCalled,
               "Harness question for another session was not delegated");

        const auto badQuestionEvent = ParseHarnessRemoteEventFrame(Json{
            {"type", "waterfall"}, {"event", "user-questions/request"},
            {"eventId", "bad-question"}, {"agentId", "agent-1"},
            {"request", {{"sessionId", "session-1"}, {"questions", Json::array()}}}
        });
        const auto badQuestionOutcome = HarnessRemoteEventOutcome(badQuestionEvent, "session-1", questionCallbacks);
        Expect(badQuestionOutcome && (*badQuestionOutcome)["error"]["code"] == "INVALID_QUESTION",
               "malformed Harness question request was not rejected");

        bool remoteCancelReceived = false;
        HarnessChatCallbacks remoteCancelCallbacks;
        remoteCancelCallbacks.remoteCancel = [&] { remoteCancelReceived = true; };
        const auto remoteCancelEvent = ParseHarnessRemoteEventFrame(Json{{"type", "cancel"}, {"eventId", "cancel-1"}});
        Expect(!HarnessRemoteEventOutcome(remoteCancelEvent, "session-1", remoteCancelCallbacks) &&
                   remoteCancelReceived,
               "Harness remote cancellation did not reach the active chat callback");

        const auto makeApprovalEvent = [](const std::string &session) {
            return ParseHarnessRemoteEventFrame(Json{
                {"type", "waterfall"}, {"event", "approval/request"},
                {"eventId", "approval-event"}, {"agentId", "agent-1"},
                {"request", {{"sessionId", session}, {"toolName", "write_file"},
                              {"callId", "tool-call-1"}, {"reason", "Write a test fixture"}}}
            });
        };
        Expect(HarnessRemoteEventNeedsAsyncUi(makeApprovalEvent("session-1"), "session-1") &&
                   HarnessRemoteEventNeedsAsyncUi(makeQuestionEvent("session-1"), "session-1") &&
                   !HarnessRemoteEventNeedsAsyncUi(makeApprovalEvent("other-session"), "session-1") &&
                   !HarnessRemoteEventNeedsAsyncUi(remoteCancelEvent, "session-1"),
               "Only active-session UI approval and question events should be queued off the stream reader");
        bool approvalCallbackCalled = false;
        HarnessChatCallbacks allowToolCallbacks;
        allowToolCallbacks.approve = [&](const HarnessRemoteEventFrame &event) {
            approvalCallbackCalled = event.request.value("callId", std::string()) == "tool-call-1";
            return true;
        };
        const auto allowedToolOutcome = HarnessRemoteEventOutcome(makeApprovalEvent("session-1"),
            "session-1", allowToolCallbacks);
        Expect(approvalCallbackCalled && allowedToolOutcome &&
                   *allowedToolOutcome == Json{{"kind", "result"}, {"value", "allowed-once"}},
               "Harness one-time tool approval did not return the exact allowed outcome");
        HarnessChatCallbacks denyToolCallbacks;
        denyToolCallbacks.approve = [](const HarnessRemoteEventFrame &) { return false; };
        const auto deniedToolOutcome = HarnessRemoteEventOutcome(makeApprovalEvent("session-1"),
            "session-1", denyToolCallbacks);
        Expect(deniedToolOutcome && *deniedToolOutcome == Json{{"kind", "result"}, {"value", "rejected"}},
               "Harness denied tool approval did not return the exact rejected outcome");

        const auto error = HarnessRemoteEventResultPayload(
            "client-1", "event-4", Json{{"kind", "rejected"},
                {"error", {{"name", "Error"}, {"message", "No approval handler is available"},
                           {"code", "UNAVAILABLE"}, {"details", {{"retryable", false}}}}}});
        Expect(error["args"]["outcome"]["error"]["code"] == "UNAVAILABLE",
               "rejected event details were not preserved");

        const auto rpcPayload = HarnessApprovalResultPayload(
            "client-1", "event-5", HarnessApprovalDecision::ALLOW_ONCE);
        const auto rpcRequest = HarnessApiRpcRequest("rpc-1", "$events/result", rpcPayload);
        Expect(HarnessApiRpcPath("$events/result") == "/api/$events/result" &&
                   rpcRequest == Json{{"type", "client-request"}, {"rpcId", "rpc-1"},
                                      {"method", "$events/result"}, {"payload", rpcPayload}},
               "unary Harness API request envelope changed");
        const auto rpcSuccess = ParseHarnessApiRpcResponse(
            Json{{"type", "server-response"}, {"rpcId", "rpc-1"},
                 {"result", {{"ok", true}, {"value", nullptr}}}}, "rpc-1");
        Expect(rpcSuccess.ok && rpcSuccess.value.is_null(), "Harness API success response was not parsed");
        const auto rpcError = ParseHarnessApiRpcResponse(
            Json{{"type", "server-response"}, {"rpcId", "rpc-2"},
                 {"result", {{"ok", false}, {"error", {{"code", "gateway/internal"},
                      {"message", "Unavailable"}, {"details", Json::object()}}}}}}, "rpc-2");
        Expect(!rpcError.ok && rpcError.errorCode == "gateway/internal" && rpcError.errorMessage == "Unavailable",
               "Harness API failure response was not preserved");

        ExpectInvalid([] { ParseHarnessRemoteEventFrame(Json{{"type", "ready"}, {"clientId", "c"},
                                                           {"host", {{"home", "C:\\"}, {"extra", true}}}}); },
                      "ready frame with extra host fields was accepted");
        ExpectInvalid([] { ParseHarnessRemoteEventFrame(Json{{"type", "waterfall"}, {"event", "approval/request"},
            {"eventId", "e"}, {"agentId", "a"}, {"request", {{"agent", "forged"}}}}); },
            "waterfall request with a transport-owned agent field was accepted");
        ExpectInvalid([] { ParseHarnessRemoteEventFrame(Json{{"type", "waterfall"}, {"event", "approval/request"},
            {"eventId", "e"}, {"agentId", "a"}, {"request", {{"signal", "forged"}}}}); },
            "waterfall request with a transport-owned signal field was accepted");
        ExpectInvalid([] { ParseHarnessRemoteEventFrame(Json{{"type", "cancel"}, {"eventId", ""}}); },
                      "empty cancellation identity was accepted");
        ExpectInvalid([] { HarnessRemoteEventResultPayload("", "e", Json{{"kind", "next"}}); },
                      "empty response client identity was accepted");
        ExpectInvalid([] { HarnessRemoteEventResultPayload("c", "e", Json{{"kind", "allow"}}); },
                      "unsupported event decision was accepted");
        ExpectInvalid([] { HarnessRemoteEventResultPayload("c", "e", Json{{"kind", "rejected"},
            {"error", {{"name", "Error"}, {"message", "no"}, {"unexpected", true}}}}); },
            "rejection with unsupported fields was accepted");
        ExpectInvalid([&] {
            auto answer = userQuestionAnswer;
            answer["answers"][0]["selected"] = Json::array({"Missing"});
            ValidateHarnessUserQuestionsAnswer(userQuestionRequest, answer);
        }, "unknown Harness question option was accepted");
        ExpectInvalid([&] {
            auto answer = userQuestionAnswer;
            answer["answers"][0]["selected"] = Json::array({"Fast", "Accurate"});
            ValidateHarnessUserQuestionsAnswer(userQuestionRequest, answer);
        }, "multiple choices for a single-select Harness question were accepted");
        ExpectInvalid([&] {
            auto answer = userQuestionAnswer;
            answer["answers"][1]["selected"] = Json::array({"A", "A"});
            ValidateHarnessUserQuestionsAnswer(userQuestionRequest, answer);
        }, "duplicate selection for a multi-select Harness question was accepted");
        ExpectInvalid([&] {
            auto answer = userQuestionAnswer;
            answer["answers"][0]["selected"] = Json::array({"Fast"});
            answer["answers"][0]["custom"] = "conflicting custom value";
            ValidateHarnessUserQuestionsAnswer(userQuestionRequest, answer);
        }, "single-select answer with conflicting custom text was accepted");
        ExpectInvalid([&] {
            auto answer = userQuestionAnswer;
            answer["answers"][1]["id"] = "unknown";
            ValidateHarnessUserQuestionsAnswer(userQuestionRequest, answer);
        }, "unknown Harness question ID was accepted");
        ExpectInvalid([&] {
            auto answer = userQuestionAnswer;
            answer["answers"][2]["id"] = "multi";
            ValidateHarnessUserQuestionsAnswer(userQuestionRequest, answer);
        }, "duplicate Harness answer ID was accepted");
        ExpectInvalid([&] {
            auto answer = userQuestionAnswer;
            answer["answers"].erase(answer["answers"].begin());
            ValidateHarnessUserQuestionsAnswer(userQuestionRequest, answer);
        }, "incomplete Harness question answers were accepted");
        ExpectInvalid([] {
            ValidateHarnessUserQuestionsRequest(Json{{"questions", Json::array({
                Json{{"id", "dup"}, {"question", "one"}}, Json{{"id", "dup"}, {"question", "two"}}
            })}});
        }, "duplicate Harness question IDs were accepted");
        ExpectInvalid([] {
            ValidateHarnessUserQuestionsRequest(Json{{"questions", Json::array({
                Json{{"id", "q"}, {"question", "choose"}, {"options", Json::array({
                    Json{{"label", "same"}}, Json{{"label", "same"}}
                })}}
            })}});
        }, "duplicate Harness option labels were accepted");
        ExpectInvalid([] {
            ValidateHarnessUserQuestionsRequest(Json{{"questions", Json::array({
                Json{{"id", "q"}, {"question", "choose"}, {"options", Json::array({
                    Json{{"label", "Fast (Recommended)"}}, Json{{"label", "Fast (recommended)"}}
                })}}
            })}});
        }, "ambiguous recommended Harness option values were accepted");
        ExpectInvalid([] { HarnessApiRpcPath("$events/../other"); }, "path traversal API endpoint was accepted");
        ExpectInvalid([] { HarnessApiRpcPath("$events//result"); }, "empty API endpoint segment was accepted");
        ExpectInvalid([] { ParseHarnessApiRpcResponse(Json{{"type", "server-response"}, {"rpcId", "wrong"},
            {"result", {{"ok", true}}}}, "expected"); }, "mismatched API response id was accepted");

        std::cout << "Harness Remote MUX event, approval, and structured question fixtures passed.\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
