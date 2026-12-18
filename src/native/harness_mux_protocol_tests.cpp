#include "harness_mux_protocol.h"
#include "harness_provider_config.h"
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
        const auto created = HarnessSessionCreateOpen("create-1", "C:\\Work", "manager-session", "standard");
        Expect(created["endpoint"] == "session/create", "create endpoint changed");
        Expect(created["payload"]["args"]["request"] == Json{{"cwd", "C:\\Work"},
                                                               {"sessionId", "manager-session"},
                                                               {"agentPreset", "standard"}},
               "create request shape changed");

        const auto content = Json::array({Json{{"type", "text"}, {"text", "inspect this image"}},
                                          Json{{"type", "image"}, {"mediaType", "image/png"},
                                               {"data", "AQID"}, {"name", "sample.png"}}});
        const auto prompt = HarnessSessionPromptOpen("prompt-1", "session-1", "request-1", content,
                                                     "steer", "Europe/Bucharest");
        Expect(prompt["endpoint"] == "session/prompt", "prompt endpoint changed");
        const auto &request = prompt["payload"]["args"]["request"];
        Expect(request["requestId"] == "request-1" && request["sessionId"] == "session-1" &&
                   request["mode"] == "steer" && request["clientTimeZone"] == "Europe/Bucharest" &&
                   request["content"] == content,
               "prompt request did not preserve ids, mode, timezone, and attachments");

        const auto cancel = HarnessSessionCancelOpen("cancel-1", "session-1");
        Expect(cancel["endpoint"] == "session/cancel" &&
                   cancel["payload"]["args"]["request"] == Json{{"sessionId", "session-1"}},
               "cancel request shape changed");

        const auto createdId = HarnessCreatedSessionId(ParseHarnessMuxFrame(
            Json{{"type", "item"}, {"streamId", "create-1"},
                 {"value", {{"sessionId", "session-1"}, {"agentPreset", "standard"}}}}));
        Expect(createdId == "session-1", "created session id was not parsed");
        ValidateHarnessPromptAccepted(ParseHarnessMuxFrame(
            Json{{"type", "item"}, {"streamId", "prompt-1"}, {"value", {{"accepted", true}}}}));

        const auto modelSelection = HarnessSessionSelectModelOpen(
            "select-1", "session-1", "maya-local", "deepseek-v4.1-flash", "max");
        Expect(modelSelection["endpoint"] == "session/selectModel" &&
                   modelSelection["payload"]["args"]["request"] ==
                       Json{{"sessionId", "session-1"}, {"provider", "maya-local"},
                            {"model", "deepseek-v4.1-flash"}, {"reasoningEffort", "max"}},
               "Harness did not receive Maya's selected model and reasoning level");
        ValidateHarnessModelSelectionAccepted(ParseHarnessMuxFrame(Json{
            {"type", "item"}, {"streamId", "select-1"},
            {"value", {{"selected", {{"provider", "maya-local"}, {"model", "deepseek-v4.1-flash"},
                                     {"reasoningEffort", "max"}}}}}}),
            "maya-local", "deepseek-v4.1-flash", "max");

        const auto noEffort = HarnessSessionSelectModelOpen("select-2", "session-1", "maya-local", "qwen-local");
        Expect(!noEffort["payload"]["args"]["request"].contains("reasoningEffort"),
               "model-default reasoning should not send an override");
        const auto providerPatch = HarnessMayaProviderPatch(8082, "deepseek-v4.1-flash", true, true);
        Expect(providerPatch.find("supportsDeveloperRole: false") != std::string::npos &&
                   providerPatch.find("maxTokensField: max_tokens") != std::string::npos &&
                   providerPatch.find("thinkingFormat: deepseek") != std::string::npos,
               "Maya-local Harness route omitted DeepSeek reasoning or OpenAI-compatibility fields");
        Expect(providerPatch.find("http://127.0.0.1:8082/v1") != std::string::npos &&
                   providerPatch.find("api: openai-completions") != std::string::npos &&
                   providerPatch.find("apiKeyEnv: MAYA_HARNESS_API_KEY") != std::string::npos &&
                   providerPatch.find("input: [text, image]") != std::string::npos &&
                   providerPatch.find("max: max") != std::string::npos &&
                   providerPatch.find("deepseek-v4.1-flash") != std::string::npos,
               "Maya-local Harness provider patch omitted the selected API/model capabilities");
        const auto escapedPatch = HarnessMayaProviderPatch(8082, "model\"\napi: external", false, false);
        Expect(escapedPatch.find("model\\\"\\napi: external") != std::string::npos &&
                   escapedPatch.find("input:") == std::string::npos &&
                   escapedPatch.find("reasoningEfforts:") == std::string::npos,
               "provider config did not quote the model id or honor disabled capabilities");

        const auto defaultWorkspace = HarnessSessionCreateOpen("create-2", "");
        Expect(defaultWorkspace["payload"]["args"]["request"].empty(),
               "empty workspace should leave the Harness default directory in effect");
        const auto continuation = HarnessSessionPromptOpen("p", "s", "r", Json::array(), "queue");
        Expect(continuation["payload"]["args"]["request"]["content"].empty(),
               "empty content continuation was not preserved");

        Expect(ParseHarnessAssistantChunk(Json{{"type", "block-start"}, {"index", 0}, {"blockType", "reasoning"}}) ==
                   HarnessAssistantChunkKind::BLOCK_START &&
                   ParseHarnessAssistantChunk(Json{{"type", "text-delta"}, {"index", 0}, {"text", "answer"}}) ==
                       HarnessAssistantChunkKind::TEXT_DELTA &&
                   ParseHarnessAssistantChunk(Json{{"type", "reasoning-delta"}, {"index", 1}, {"text", "think"}}) ==
                       HarnessAssistantChunkKind::REASONING_DELTA,
               "Harness text or reasoning chunks were not recognized");
        Expect(ParseHarnessAssistantChunk(Json{{"type", "tool-call-delta"}, {"index", 2}, {"id", "call-1"},
                                                {"name", "read_file"}, {"argumentsDelta", "{\"path\":"}}) ==
                   HarnessAssistantChunkKind::TOOL_CALL_DELTA &&
                   ParseHarnessAssistantChunk(Json{{"type", "block-end"}, {"index", 2},
                                                   {"block", {{"type", "tool-call"}, {"id", "call-1"}}}}) ==
                       HarnessAssistantChunkKind::BLOCK_END &&
                   ParseHarnessAssistantChunk(Json{{"type", "usage"}, {"usage", {{"inputTokens", 12},
                                                                                 {"outputTokens", 3},
                                                                                 {"cacheReadTokens", 5}}}}) ==
                       HarnessAssistantChunkKind::USAGE &&
                   ParseHarnessAssistantChunk(Json{{"type", "finish"}, {"reason", {{"kind", "stop"}}}}) ==
                       HarnessAssistantChunkKind::FINISH,
               "Harness tool, block, usage, or finish chunk was not recognized");
        const auto liveFollow = ParseHarnessSessionFollowValue(Json{
            {"type", "assistant-stream"},
            {"frame", {{"type", "chunk"}, {"attemptId", "attempt-1"}, {"revision", 4}, {"index", 0},
                       {"time", 12.5}, {"chunk", {{"type", "reasoning-delta"}, {"index", 0},
                                                  {"text", "private thought"}}}}}});
        Expect(liveFollow.kind == HarnessSessionFollowKind::ASSISTANT_STREAM &&
                   liveFollow.assistantFrame["chunk"]["type"] == "reasoning-delta",
               "live Harness reasoning frame was not preserved");

        ExpectInvalid([] { ParseHarnessAssistantChunk(Json{{"type", "text-delta"}, {"index", 0}}); },
                      "text delta without text was accepted");
        ExpectInvalid([] { ParseHarnessAssistantChunk(Json{{"type", "text-delta"}, {"index", -1}, {"text", "x"}}); },
                      "negative assistant chunk index was accepted");
        ExpectInvalid([] { ParseHarnessAssistantChunk(Json{{"type", "tool-call-delta"}, {"index", 0}, {"id", ""},
                                                            {"argumentsDelta", "{}"}}); },
                      "empty tool-call identity was accepted");
        ExpectInvalid([] { ParseHarnessAssistantChunk(Json{{"type", "usage"}, {"usage", {{"inputTokens", -1},
                                                                                          {"outputTokens", 0}}}}); },
                      "negative token usage was accepted");
        ExpectInvalid([] { ParseHarnessAssistantChunk(Json{{"type", "new-chunk-kind"}}); },
                      "unknown assistant chunk kind was accepted");
        ExpectInvalid([] { HarnessSessionPromptOpen("p", "s", "r", Json::array({Json{{"type", "text"}}}), "other"); },
                      "unsupported prompt mode was accepted");
        ExpectInvalid([] { HarnessSessionCancelOpen("c", ""); }, "empty session cancel id was accepted");
        ExpectInvalid([] { HarnessSessionSelectModelOpen("s", "id", "maya-local", ""); },
                      "empty Maya model id was accepted");
        ExpectInvalid([] { HarnessSessionSelectModelOpen("s", "id", "maya-local", "model", "xhigh"); },
                      "unsupported reasoning effort was accepted");
        ExpectInvalid([] { HarnessSessionSelectModelOpen("s", "id", "maya-local", std::string("bad\0id", 6)); },
                      "NUL-containing Maya model id was accepted");
        ExpectInvalid([] { HarnessMayaProviderPatch(0, "model", false, false); },
                      "zero Maya API port was accepted");
        ExpectInvalid([] { HarnessCreatedSessionId(ParseHarnessMuxFrame(
            Json{{"type", "item"}, {"streamId", "create-3"}, {"value", {{"sessionId", 7}}}})); },
            "malformed create response was accepted");
        ExpectInvalid([] { ValidateHarnessPromptAccepted(ParseHarnessMuxFrame(
            Json{{"type", "item"}, {"streamId", "p"}, {"value", {{"accepted", false}}}})); },
            "rejected prompt response was accepted");

        std::cout << "Harness Remote MUX session RPC fixtures passed.\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
