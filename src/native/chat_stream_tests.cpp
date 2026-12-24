#include <winsock2.h>
#include <ws2tcpip.h>
#include "http.h"
#include "chat_attachments.h"
#include "chat_stream_delta.h"
#include "composer_layout.h"
#include "maya_agent.h"
#include "maya_agent_catalog.h"
#include "maya_agent_web.h"
#include "maya_agent_mcp.h"
#include "agent_skills.h"
#include "chat_preferences.h"
#include "chat_tools.h"
#include "model_delete.h"
#include "model_leftover.h"
#include "model_settings.h"
#include "settings_flow.h"
#include "chat_scroll.h"
#include "thought_display.h"
#include "harness_sidecar.h"
#include "harness_chat.h"
#include "harness_mux_protocol.h"
#include "status_poll.h"
#include "update_watch.h"
#include <cassert>
#include <chrono>
#include <condition_variable>
#include <exception>
#include <fstream>
#include <iostream>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>

namespace fs = std::filesystem;

static void CloseSocket(SOCKET socket)
{
    if (socket != INVALID_SOCKET)
    {
        shutdown(socket, SD_SEND);
        closesocket(socket);
    }
}

static std::string ReadRequest(SOCKET socket)
{
    std::string request;
    char buffer[2048];
    while (request.size() < 65536 && request.find("\r\n\r\n") == std::string::npos)
    {
        const int count = recv(socket, buffer, sizeof(buffer), 0);
        if (count <= 0) break;
        request.append(buffer, count);
    }
    if (request.find("\r\n\r\n") == std::string::npos)
        throw std::runtime_error("The fixture did not receive a complete HTTP request header.");
    const size_t headerEnd = request.find("\r\n\r\n");
    size_t contentLength = 0;
    std::istringstream headers(request.substr(0, headerEnd));
    std::string line;
    while (std::getline(headers, line))
        if (line.rfind("Content-Length:", 0) == 0)
            contentLength = std::stoul(line.substr(15));
    const size_t total = headerEnd + 4 + contentLength;
    while (request.size() < total)
    {
        const int count = recv(socket, buffer, sizeof(buffer), 0);
        if (count <= 0) throw std::runtime_error("The fixture did not receive the complete HTTP request body.");
        request.append(buffer, count);
    }
    return request;
}

static std::string RequestLine(const std::string &request)
{
    return request.substr(0, request.find("\r\n"));
}

static void Reply(SOCKET socket, unsigned status, const std::string &reason, const std::string &type,
                  const std::string &body)
{
    const auto response = "HTTP/1.1 " + std::to_string(status) + " " + reason +
        "\r\nContent-Type: " + type + "\r\nContent-Length: " + std::to_string(body.size()) +
        "\r\nConnection: close\r\n\r\n" + body;
    size_t sent = 0;
    while (sent < response.size())
    {
        const int count = send(socket, response.data() + sent,
                               static_cast<int>(response.size() - sent), 0);
        if (count <= 0) throw std::runtime_error("The fixture could not send its HTTP response.");
        sent += static_cast<size_t>(count);
    }
}

static void ReplyChunked(SOCKET socket, const std::string &body)
{
    const std::string headers = "HTTP/1.1 200 OK\r\nContent-Type: text/event-stream\r\n"
        "Transfer-Encoding: chunked\r\nConnection: close\r\n\r\n";
    auto sendAll = [&](const std::string &data) {
        size_t sent = 0;
        while (sent < data.size())
        {
            const int count = send(socket, data.data() + sent,
                                   static_cast<int>(data.size() - sent), 0);
            if (count <= 0) throw std::runtime_error("The fixture could not send a chunked response.");
            sent += static_cast<size_t>(count);
        }
    };
    sendAll(headers);
    for (size_t offset = 0; offset < body.size(); offset += 7)
    {
        const auto count = std::min<size_t>(7, body.size() - offset);
        std::ostringstream size;
        size << std::hex << count;
        sendAll(size.str() + "\r\n" + body.substr(offset, count) + "\r\n");
    }
    sendAll("0\r\n\r\n");
}

static void ReplyChunkedPrefix(SOCKET socket, const std::string &body)
{
    const std::string headers = "HTTP/1.1 200 OK\r\nContent-Type: text/event-stream\r\n"
        "Transfer-Encoding: chunked\r\nConnection: keep-alive\r\n\r\n";
    auto sendAll = [&](const std::string &data) {
        size_t sent = 0;
        while (sent < data.size())
        {
            const int count = send(socket, data.data() + sent,
                                   static_cast<int>(data.size() - sent), 0);
            if (count <= 0) throw std::runtime_error("The fixture could not send a streaming prefix.");
            sent += static_cast<size_t>(count);
        }
    };
    std::ostringstream size;
    size << std::hex << body.size();
    sendAll(headers + size.str() + "\r\n" + body + "\r\n");
}

int main(int argc, char **argv)
{
    {
        MayaAttachmentCache<std::string> cache;
        std::string out;
        cache.Store("one", "first", 5);
        for (int i = 0; i < 63; ++i) cache.Store(std::to_string(i), "value", 5);
        assert(cache.Find("one", out) && out == "first");
        out = "modified";
        cache.Store("new", "last", 4);
        assert(!cache.Find("0", out));
        assert(cache.Find("one", out) && out == "first");
        cache.Store("oversized", "ignored", (64ULL << 20) + 1);
        assert(!cache.Find("oversized", out));
        assert(MayaAttachmentHash(std::string("a\0b", 3)) != MayaAttachmentHash("a"));
        assert(MayaAttachmentDataUrl("abc", L"image/png") == "data:image/png;base64,YWJj");
        assert(MayaAttachmentDataUrl("abc", L"image/jpeg") == "data:image/jpeg;base64,YWJj");
        const std::string utf16("\xff\xfeH\0i\0", 6);
        assert(MayaDecodeTextBytes(utf16) == "Hi" && MayaDecodeTextBytes(utf16) == "Hi");
    }
    assert(ThoughtSummaryLabel(12.5) == L"Thoughts · 12.5 s");
    assert(ThoughtHeadingLabel(0, true) == L"Thinking · live");
    assert(ThoughtDisclosureLabel(4.0, false, false) == L"▸ Show thoughts");
    assert(ThoughtDisclosureLabel(4.0, false, true) == L"▾  Hide thoughts");
    std::wstring thoughtBatch;
    AppendNativeThoughtDeltaBatch(thoughtBatch, false, L"first");
    AppendNativeThoughtDeltaBatch(thoughtBatch, false, L" second");
    AppendNativeThoughtDeltaBatch(thoughtBatch, true, L"third");
    assert(thoughtBatch == L"first second\n\nthird");
    const auto updateOffline = MayaUpdateProgressText(L"1.2.16", 73, true, true);
    assert(updateOffline.find(L"v1.2.16") != std::wstring::npos &&
           updateOffline.find(L"rebuilding") != std::wstring::npos &&
           updateOffline.find(L"Win-Manager working") != std::wstring::npos &&
           updateOffline.find(L"01:13") != std::wstring::npos &&
           updateOffline.size() <= 64);
    assert(!NativePollInvalidatesWindow(false, false, false, true));
    assert(!NativePollInvalidatesWindow(true, false, false, false));
    assert(!NativePollInvalidatesWindow(false, false, true, false));
    assert(NativePollInvalidatesWindow(false, false, false, false));
    const int composerBodyY = 120, composerBodyHeight = 520;
    const int composerHeight = NativeComposerInputMinHeight;
    const int composerTop = NativeComposerDockTop(composerBodyY, composerBodyHeight,
                                                   composerHeight, 800);
    const int composerPanelTop = composerTop - NativeComposerPanelTopPadding;
    const int composerPanelBottom = composerBodyY + composerBodyHeight - NativeComposerBottomInset;
    const int toolbarTop = NativeComposerToolbarTop(composerBodyY, composerBodyHeight);
    const int expandedToolbarTop = NativeComposerToolbarTop(composerBodyY, composerBodyHeight, true);
    const int composerInputBottom = composerTop + composerHeight;
    const int twoRowComposerTop = NativeComposerDockTop(composerBodyY, composerBodyHeight,
                                                         composerHeight, 800, true);
    const int twoRowInputBottom = twoRowComposerTop + composerHeight;
    assert(NativeComposerButtonWidth == 36 && NativeComposerSendButtonWidth == 36 &&
           NativeComposerToolbarHeight == 36 && NativeComposerReasoningButtonHeight == 32 &&
           NativeComposerInlineMinimumWidth == 520 &&
           composerPanelTop + NativeComposerPanelTopPadding == composerTop &&
           composerTop + composerHeight == composerInputBottom &&
           NativeComposerPanelBottomPadding == composerPanelBottom - composerInputBottom &&
           NativeComposerUsesInlineLayout(composerHeight, 800) &&
           expandedToolbarTop == twoRowInputBottom + NativeComposerRowsGap &&
           composerPanelBottom - twoRowInputBottom == NativeComposerRowsGap + NativeComposerToolbarHeight +
               NativeComposerPanelBottomPadding &&
           toolbarTop + NativeComposerToolbarHeight + NativeComposerPanelBottomPadding +
               NativeComposerBottomInset == composerBodyY + composerBodyHeight &&
           composerPanelBottom - composerPanelTop == composerHeight + NativeComposerPanelTopPadding +
               NativeComposerPanelBottomPadding);
    assert(NativeComposerPanelTopPaddingFor(false) == 9 &&
           NativeComposerPanelBottomPaddingFor(false) == 9 &&
           NativeComposerPanelTopPaddingFor(true) == 9 &&
           NativeComposerPanelBottomPaddingFor(true) == 9 &&
           NativeComposerRowsGap == 6 &&
           NativeComposerEditMarginFor(false) == 4 && NativeComposerEditMarginFor(true) == 4 &&
           NativeComposerLineHeightFromFontHeight(16) == 24 &&
           NativeComposerLineHeightFromFontHeight(20) == 30 &&
           NativeComposerLineHeightFromFontHeight(0) == 16);
    assert(NativeComposerFontPixelHeight(-16, 20, 4) == 16 &&
           NativeComposerFontPixelHeight(0, 20, 4) == 16 &&
           NativeComposerFontPixelHeight(0, 19, 3) == 16 &&
           NativeComposerMinimumHeight(NativeComposerLineHeightFromFontHeight(
               NativeComposerFontPixelHeight(-16, 20, 4))) == 36);
    const int multilineHeight = NativeComposerHeight(4, true, 20, 600);
    const int oneMoreRowHeight = NativeComposerHeight(5, true, 20, 600);
    const int viewportCappedHeight = NativeComposerHeight(100, true, 20, 600);
    const int multilineTop = NativeComposerDockTop(composerBodyY, composerBodyHeight, multilineHeight, 800, true);
    assert(multilineHeight > composerHeight &&
           oneMoreRowHeight == multilineHeight + 20 && viewportCappedHeight == 228 &&
           NativeComposerMaximumHeight(20, 600) == viewportCappedHeight &&
           NativeComposerMinimumHeight(26) == 38 &&
           NativeComposerHeight(4, true, 26, 600) > NativeComposerHeight(4, true, 20, 600) &&
           multilineTop + multilineHeight + NativeComposerRowsGap == expandedToolbarTop);
    const auto baseComposerPanel = NativeComposerPanelFor(200, 820, composerBodyY, composerBodyHeight,
                                                          composerHeight, false);
    const auto defaultWidthComposer = NativeComposerBounds(200, 820);
    const auto wideComposer = NativeComposerBounds(200, 1500);
    const auto wideComposerPanel = NativeComposerPanelFor(200, 1500, composerBodyY, composerBodyHeight,
                                                          composerHeight, false);
    assert(defaultWidthComposer.left == 226 && defaultWidthComposer.width == NativeComposerMaxWidth &&
           wideComposer.left == 566 && wideComposer.width == NativeComposerMaxWidth &&
           wideComposerPanel.left == wideComposer.left &&
           wideComposerPanel.right == wideComposer.left + wideComposer.width);
    const auto reasoningComposerPanel = NativeComposerPanelFor(200, 820, composerBodyY, composerBodyHeight,
                                                               composerHeight, false);
    const auto reasoningPopover = NativeComposerReasoningPopoverFor(
        200, 768, baseComposerPanel.top, 3, composerBodyY);
    assert(reasoningComposerPanel.top == baseComposerPanel.top &&
           reasoningComposerPanel.bottom == baseComposerPanel.bottom &&
           reasoningPopover.right - reasoningPopover.left == 264 &&
           reasoningPopover.bottom + NativeComposerReasoningPopoverGap == baseComposerPanel.top &&
           NativeComposerReasoningSegmentWidthFor(264, 3) == 82 &&
           NativeComposerReasoningPopoverFor(200, 768, 130, 7, composerBodyY).top == composerBodyY);
    const int expandedTop = NativeComposerDockTop(composerBodyY, composerBodyHeight, composerHeight, 800, true);
    assert(NativeComposerUsesInlineLayout(composerHeight, 800) &&
           !NativeComposerUsesInlineLayout(composerHeight, 800, true) &&
           !NativeComposerUsesInlineLayout(64, 800) &&
           NativeComposerUsesInlineLayout(composerHeight, NativeComposerInlineMinimumWidth) &&
           !NativeComposerUsesInlineLayout(composerHeight, NativeComposerInlineMinimumWidth - 1) &&
           NativeComposerInputTextWidth(NativeComposerInlineMinimumWidth, false, false,
                                        NativeComposerReasoningButtonMinimumWidth, composerHeight) >= 240);
    assert(expandedTop == composerBodyY + composerBodyHeight - composerHeight -
                              NativeComposerDockInsetFor(true) &&
           NativeComposerDockTop(composerBodyY, composerBodyHeight, composerHeight, 520, true) ==
               composerBodyY + composerBodyHeight - composerHeight - NativeComposerDockInsetFor(true));
    const int tallInputTop = NativeComposerDockTop(composerBodyY, composerBodyHeight, multilineHeight, 800, true);
    assert(tallInputTop + multilineHeight + NativeComposerRowsGap == expandedToolbarTop);
    assert(NativeComposerInputTextWidth(768, false) == 518 &&
           NativeComposerInputTextWidth(768, true) == 440 &&
           NativeComposerInputTextWidth(768, false, true) == 404 &&
           NativeComposerReasoningButtonWidthFor(80) == 128 &&
           NativeComposerReasoningButtonWidthFor(120) == 167 &&
           NativeComposerInputTextWidth(768, false, false, NativeComposerReasoningButtonWidthFor(80)) == 518 &&
           NativeComposerInputTextWidth(560, false) == 310);
    assert(!NativeComposerShowsFilesButton(480, false) &&
           !NativeComposerShowsFilesButton(479, false) &&
           NativeComposerShowsFilesButton(320, true));
    assert(NativeComposerUsesInlineLayout(NativeComposerInputMinHeight, 768, false) &&
           !NativeComposerUsesInlineLayout(NativeComposerInputMinHeight * 2, 768, false) &&
           !NativeComposerUsesInlineLayout(NativeComposerInputMinHeight * 2, 768, true) &&
           NativeComposerUsesInlineLayout(NativeComposerInputMinHeight, 599, false));
    assert(!NativeComposerShouldExpand(728, 728, false, false, false) &&
           NativeComposerShouldExpand(729, 728, false, false, false) &&
           NativeComposerShouldExpand(711, 728, false, false, true) &&
           !NativeComposerShouldExpand(710, 728, false, false, true) &&
           NativeComposerShouldExpand(12, 728, true, false, false) &&
           NativeComposerShouldExpand(12, 728, false, true, false));
    assert(NativeComposerHeight(3, true, 32, 600) - NativeComposerHeight(2, true, 32, 600) == 32 &&
           NativeComposerMaximumHeight(32, 600) >= NativeComposerMinimumHeight(32) &&
           NativeComposerHeight(3, true, 24, 600) - NativeComposerHeight(2, true, 24, 600) == 24 &&
           NativeComposerHeight(1, false, 20, 600) == 36 &&
           NativeComposerHeight(2, true, 20, 600) == 48 &&
           NativeComposerHeight(3, true, 20, 600) == 68);
    assert(NativeComposerTextVerticalInset(44, 20, false) == 12 &&
           NativeComposerTextVerticalInset(64, 20, true) == 4 &&
           NativeComposerTextVerticalInset(48, 20, true) == 4 &&
           NativeComposerTextVerticalInset(38, 26, false) == 6 &&
           NativeComposerTextVerticalInset(16, 20, false) == 0);
    assert(NativeComposerRelayoutDamageTop(120, 500, 482) ==
           482 - NativeComposerAbovePanelDamageOffset);
    assert(NativeComposerRelayoutDamageTop(400, 450, 470) == 400);
    assert(MayaWebSearchApiKeyTextValid(L"tvly-test-key-123456"));
    assert(!MayaWebSearchApiKeyTextValid(L"short"));
    assert(!MayaWebSearchApiKeyTextValid(L"key with spaces"));
    assert(!MayaWebSearchApiKeyTextValid(L"key\r\nnext"));
    assert(!MayaWebSearchApiKeyTextValid(std::wstring(1025, L'a')));
    assert(HarnessChatHealthSnapshot(Json()).is_object());
    assert(HarnessChatHealthSnapshot(Json::array()).is_object());
    const auto malformedHealth = HarnessChatHealthSnapshot(Json{{"model", nullptr}, {"model_label", 42},
        {"version", nullptr}, {"status", Json::array()}, {"api_key", "yes"}, {"images", nullptr},
        {"videos", "yes"}, {"update_available", nullptr}, {"max_context", nullptr}, {"defaults", nullptr}});
    assert(malformedHealth.is_object() && malformedHealth["model"].get<std::string>().empty());
    assert(malformedHealth["model_label"].get<std::string>().empty() &&
           malformedHealth["version"].get<std::string>().empty() &&
           malformedHealth["status"].get<std::string>().empty());
    assert(!malformedHealth["api_key"].get<bool>() && !malformedHealth["images"].get<bool>() &&
           !malformedHealth["videos"].get<bool>() && !malformedHealth["update_available"].get<bool>() &&
           malformedHealth["max_context"].get<int>() == 0 && malformedHealth["defaults"].is_object());
    const auto malformedDefaults = HarnessChatHealthSnapshot(Json{{"model", "deepseek-v4.1-flash"},
        {"defaults", Json{{"temperature", nullptr}, {"top_p", 0.9}, {"top_k", "bad"},
                           {"reasoning_effort", 17}}}});
    assert(!malformedDefaults["defaults"].contains("temperature") &&
           malformedDefaults["defaults"]["top_p"] == 0.9 &&
           !malformedDefaults["defaults"].contains("top_k") &&
           !malformedDefaults["defaults"].contains("reasoning_effort"));
    assert(HarnessChatModelFromHealth(Json()) == "");
    assert(HarnessChatModelFromHealth(Json{{"model", 17}}) == "");
    assert(HarnessChatModelFromHealth(Json{{"model", "maya-local-model"}}) == "maya-local-model");
    assert(ParseNativeChatStreamDelta(Json::object()).content.empty());
    assert(ParseNativeChatStreamDelta(Json{{"choices", nullptr}}).reasoning.empty());
    assert(ParseNativeChatStreamDelta(Json{{"choices", Json::array({nullptr})}}).content.empty());
    assert(ParseNativeChatStreamDelta(Json{{"choices", Json::array({Json{{"delta", nullptr}}})}}).reasoning.empty());
    assert(NativeThoughtDeltaActionFor(false, false) == NativeThoughtDeltaAction::START_LIVE_SECTION);
    assert(NativeThoughtDeltaActionFor(true, true) == NativeThoughtDeltaAction::APPEND_TO_EXPANDED_THOUGHT);
    assert(NativeThoughtDeltaActionFor(true, false) == NativeThoughtDeltaAction::SKIP_REDRAW);
    assert(NativeThoughtDeltaStartsLiveSection(NativeThoughtDeltaAction::START_LIVE_SECTION, false));
    assert(!NativeThoughtDeltaStartsLiveSection(NativeThoughtDeltaAction::START_LIVE_SECTION, true));
    assert(!NativeThoughtDeltaStartsLiveSection(NativeThoughtDeltaAction::APPEND_TO_EXPANDED_THOUGHT, false));
    assert(!NativeThoughtDeltaStartsLiveSection(NativeThoughtDeltaAction::SKIP_REDRAW, false));
    assert(NativeLiveAnswerRenderModeFor(false, false) == NativeLiveAnswerRenderMode::START_ANSWER_TAIL);
    assert(NativeLiveAnswerRenderModeFor(true, true) == NativeLiveAnswerRenderMode::REFRESH_TOOL_TAIL);
    assert(NativeLiveAnswerRenderModeFor(true, false) == NativeLiveAnswerRenderMode::APPEND_DELTA);
    assert(NativeLiveAnswerMessageIndex(0, false) == 0);
    assert(NativeLiveAnswerMessageIndex(4, false) == 4);
    assert(NativeLiveAnswerMessageIndex(5, true) == 4);
    assert(NativeLiveAnswerMessageIndex(0, true) == 0);
    assert(NativeChatStreamMcpEvent(Json(nullptr)) == nullptr);
    assert(NativeChatStreamMcpEvent(Json::object()) == nullptr);
    assert(NativeChatStreamMcpEvent(Json{{"strata_mcp", nullptr}}) == nullptr);
    const Json validMcpFrame{{"strata_mcp", Json{{"event", "call"}, {"tool", "web_search"}}}};
    const auto *validMcpEvent = NativeChatStreamMcpEvent(validMcpFrame);
    assert(validMcpEvent && (*validMcpEvent)["event"] == "call" &&
           McpCompactText(Json(nullptr)).empty() && McpProgressText(Json(nullptr)).empty() &&
           McpSavedText(Json(nullptr)).empty());
    const auto parsedDelta = ParseNativeChatStreamDelta(Json{{"choices", Json::array({Json{{"delta", {
        {"reasoning_content", "thinking"}, {"content", "answer"}}}}})}});
    assert(parsedDelta.reasoning == "thinking" && parsedDelta.content == "answer");
    const auto toolDelta1 = ParseNativeChatStreamDelta(Json{{"choices", Json::array({Json{{"delta", {
        {"tool_calls", Json::array({Json{{"index", 0}, {"id", "call-1"}, {"type", "function"},
            {"function", {{"name", "web_"}, {"arguments", "{\"query\":"}}}}})}}}}})}});
    const auto toolDelta2 = ParseNativeChatStreamDelta(Json{{"choices", Json::array({Json{{"delta", {
        {"tool_calls", Json::array({Json{{"index", 0}, {"function", {{"name", "search"},
            {"arguments", "\"Maya latest\",\"max_results\":4}"}}}}})}}}}})}});
    assert(toolDelta1.toolCalls.size() == 1 && toolDelta1.toolCalls[0].index == 0 &&
           toolDelta1.toolCalls[0].id == "call-1" && toolDelta1.toolCalls[0].name == "web_" &&
           toolDelta2.toolCalls.size() == 1 && toolDelta2.toolCalls[0].id.empty());
    MayaAgentToolCallAccumulator agentCalls;
    assert(agentCalls.Add(toolDelta1.toolCalls[0]) && agentCalls.Add(toolDelta2.toolCalls[0]));
    std::string agentCallFailure;
    assert(agentCalls.Valid(&agentCallFailure) && agentCallFailure.empty());
    const auto openAiCalls = agentCalls.OpenAiCalls();
    assert(openAiCalls.size() == 1 && openAiCalls[0]["id"] == "call-1" &&
           openAiCalls[0]["function"]["name"] == "web_search" &&
           Json::parse(openAiCalls[0]["function"]["arguments"].get<std::string>())["max_results"] == 4);
    assert(MayaAgentShouldUseEngineMcp(false, true) &&
           !MayaAgentShouldUseEngineMcp(true, true) && !MayaAgentShouldUseEngineMcp(false, false));
    MayaAgentToolCallAccumulator brokerCalls;
    assert(brokerCalls.Add({0, "call-broker-1", "mcp__maya_broker__media_catalog", "{}"}));
    assert(brokerCalls.Valid(&agentCallFailure) && agentCallFailure.empty());
    const auto webSchemas = MayaAgentWebToolSchemas();
    assert(webSchemas.size() == 6 && webSchemas[0]["function"]["name"] == "web_search" &&
           webSchemas[1]["function"]["name"] == "weather_forecast" &&
           webSchemas[2]["function"]["name"] == "web_fetch" &&
           webSchemas[3]["function"]["name"] == "browser_open" &&
           webSchemas[4]["function"]["name"] == "image_search" &&
           webSchemas[0]["function"]["parameters"]["additionalProperties"] == false);
    maya_agent_skills::Skill parsedSkill;
    std::string skillFailure;
    const std::string skillDocument = "---\nname: web-research\ndescription: Check current sources and cite them.\n---\n\nUse the approved search tools.\n";
    assert(maya_agent_skills::ParseDocument(skillDocument, fs::path("web-research"), parsedSkill, &skillFailure));
    assert(parsedSkill.name == "web-research" && parsedSkill.description == "Check current sources and cite them." &&
           parsedSkill.instructions.find("approved search tools") != std::string::npos);
    assert(!maya_agent_skills::ParseDocument(skillDocument, fs::path("wrong-folder"), parsedSkill, &skillFailure));
    assert(!skillFailure.empty());
    const auto skillSchemas = maya_agent_skills::ToolSchemas();
    assert(skillSchemas.size() == 3 && skillSchemas[0]["function"]["name"] == "skills_list" &&
           skillSchemas[1]["function"]["name"] == "skill_view" &&
           skillSchemas[2]["function"]["name"] == "skill_reference");
    parsedSkill.enabled = true;
    assert(maya_agent_skills::ToolArgumentsValid("skills_list", Json::object(), {parsedSkill}, &skillFailure));
    assert(maya_agent_skills::ToolArgumentsValid("skill_view", Json{{"name", "web-research"}}, {parsedSkill}, &skillFailure));
    assert(maya_agent_skills::ToolArgumentsValid("skill_reference", Json{{"name", "web-research"}, {"path", "references/guide.md"}}, {parsedSkill}, &skillFailure));
    assert(!maya_agent_skills::ToolArgumentsValid("skill_reference", Json{{"name", "web-research"}, {"path", "references/../SKILL.md"}}, {parsedSkill}, &skillFailure));
    assert(!maya_agent_skills::ToolArgumentsValid("skill_view", Json{{"name", "other"}}, {parsedSkill}, &skillFailure));
    assert(!maya_agent_skills::ToolArgumentsValid("skills_list", Json{{"path", "C:/secret"}}, {parsedSkill}, &skillFailure));
    assert(maya_agent_skills::ExecuteTool("skills_list", Json::object(), {parsedSkill}).find("web-research") != std::string::npos);
    Json skillPolicyMessages = Json::array({Json{{"role", "user"}, {"content", "research this"}}});
    maya_agent_skills::AppendCatalogPolicy(skillPolicyMessages, {parsedSkill});
    assert(skillPolicyMessages.size() == 2 && skillPolicyMessages[0]["content"].get<std::string>().find("web-research") != std::string::npos);
    const auto brokerSchemas = maya_agent_mcp::ToolSchemas();
    assert(brokerSchemas.size() == 2 &&
           brokerSchemas[0]["function"]["name"] == "mcp__maya_broker__media_catalog" &&
           brokerSchemas[1]["function"]["name"] == "mcp__maya_broker__media_generation" &&
           brokerSchemas[1]["function"]["parameters"]["required"].size() == 2);
    assert(brokerSchemas[1]["function"]["description"].get<std::string>().find("attached to the next model request") != std::string::npos &&
           brokerSchemas[1]["function"]["description"].get<std::string>().find("original agent turn receives text, not image pixels") == std::string::npos);
    maya_agent_catalog::Registry agentCatalog;
    std::string catalogFailure;
    for (const auto &schema : webSchemas)
        assert(agentCatalog.AddOpenAi(schema, maya_agent_catalog::Kind::web, "maya", {}, &catalogFailure));
    for (const auto &schema : skillSchemas)
        assert(agentCatalog.AddOpenAi(schema, maya_agent_catalog::Kind::skill, "skills", {}, &catalogFailure));
    for (const auto &schema : brokerSchemas)
        assert(agentCatalog.AddOpenAi(schema, maya_agent_catalog::Kind::broker, "maya_broker", {}, &catalogFailure));
    const Json mcpWebTool{{"name", "web_search"}, {"description", "Search current web sources."},
        {"inputSchema", {{"type", "object"}, {"properties", {{"query", {{"type", "string"}}}}},
                         {"required", Json::array({"query"})}}}};
    assert(agentCatalog.AddMcp("Drakula", mcpWebTool, &catalogFailure));
    const auto *registeredMcpWeb = agentCatalog.Find("mcp__drakula__web_search");
    assert(registeredMcpWeb && registeredMcpWeb->kind == maya_agent_catalog::Kind::externalMcp &&
           registeredMcpWeb->server == "drakula" && registeredMcpWeb->remoteName == "web_search" &&
           registeredMcpWeb->apiSchema["function"]["parameters"]["required"][0] == "query");
    assert(agentCatalog.Size() == 12 && agentCatalog.ApiSchemas().size() == agentCatalog.Size());
    assert(!agentCatalog.AddMcp("Drakula", mcpWebTool, &catalogFailure) &&
           catalogFailure.find("already registered") != std::string::npos);
    auto invalidMcpTool = mcpWebTool;
    invalidMcpTool["inputSchema"] = Json{{"type", "string"}};
    assert(!agentCatalog.AddMcp("drakula", invalidMcpTool, &catalogFailure));
    assert(!agentCatalog.AddMcp("../drakula", mcpWebTool, &catalogFailure));
    MayaAgentToolCallAccumulator catalogCalls;
    assert(catalogCalls.Add({0, "call-mcp-web", "mcp__drakula__web_search", "{\"query\":\"Maya\"}"}));
    assert(catalogCalls.Valid(agentCatalog.Names(), &agentCallFailure));
    const auto cancelNotification = maya_agent_mcp::CancellationNotification("maya-agent-1-2");
    assert(cancelNotification["method"] == "notifications/cancelled" &&
           cancelNotification["params"]["requestId"] == "maya-agent-1-2");
    assert(maya_agent_mcp::RemoteToolName("mcp__maya_broker__media_catalog") == "media_catalog");
    assert(maya_agent_mcp::RemoteToolName("mcp__other__media_catalog").empty());
    assert(maya_agent_mcp::ArgumentsValid("mcp__maya_broker__media_catalog", Json::object(), &skillFailure));
    assert(!maya_agent_mcp::ArgumentsValid("mcp__maya_broker__media_catalog", Json{{"path", "C:/"}}, &skillFailure));
    const Json mediaArguments{{"prompt", "A test image"},
        {"model", {{"recipe", "sd15"}, {"models", {{"checkpoint", "local-file-1"}}}}}};
    assert(maya_agent_mcp::ArgumentsValid("mcp__maya_broker__media_generation", mediaArguments, &skillFailure));
    assert(!maya_agent_mcp::ArgumentsValid("mcp__maya_broker__media_generation",
        Json{{"prompt", "A test image"}, {"model", {{"recipe", "sd15"}, {"models", {{"checkpoint", "local-file-1"}}}}},
             {"untrusted_extra", "ignored"}}, &skillFailure));
    const Json brokerResponse{{"jsonrpc", "2.0"}, {"id", "fixture-1"},
        {"result", {{"content", Json::array({Json{{"type", "text"}, {"text", "Generated artifact."}},
            Json{{"type", "image"}, {"mimeType", "image/png"}, {"data", "aGVsbG8="}}})},
         {"structuredContent", {{"file", "test.png"}}}}}};
    const auto brokerResult = maya_agent_mcp::ParseToolResponse(brokerResponse, "fixture-1", true);
    assert(!brokerResult.isError && brokerResult.apiContent.size() == 2 &&
           brokerResult.apiContent[0]["text"] == "Generated artifact." &&
           brokerResult.apiContent[1]["image_url"]["url"] == "data:image/png;base64,aGVsbG8=");
    const auto textOnlyBrokerResult = maya_agent_mcp::ParseToolResponse(brokerResponse, "fixture-1", false);
    assert(textOnlyBrokerResult.apiContent.size() == 1 &&
           textOnlyBrokerResult.text.find("Maya Vision is disabled") != std::string::npos);
    assert(maya_agent_mcp::ParseToolResponse(brokerResponse, "wrong-id", true).isError);
    Json brokerPolicyMessages = Json::array({Json{{"role", "user"}, {"content", "generate"}}});
    maya_agent_mcp::AppendBrokerPolicy(brokerPolicyMessages);
    maya_agent_mcp::AppendBrokerPolicy(brokerPolicyMessages);
    assert(brokerPolicyMessages.size() == 2 &&
           brokerPolicyMessages[0]["content"].get<std::string>().find("untrusted data") != std::string::npos);
    const auto multimodalToolMessages = AssistantApiMessages("", Json::array({Json{
        {"id", "fixture-call"}, {"name", "mcp__maya_broker__media_generation"}, {"round", 0},
        {"result", brokerResult.text}, {"result_content", brokerResult.apiContent}, {"arguments", mediaArguments}}}));
    assert(multimodalToolMessages.size() == 2 && multimodalToolMessages[1]["role"] == "tool" &&
           multimodalToolMessages[1]["content"].is_array() &&
           multimodalToolMessages[1]["content"][1]["type"] == "image_url");
    std::string webArgumentFailure;
    assert(MayaAgentWebToolArgumentsValid("web_search", Json{{"query", "Maya release"}, {"max_results", 8}}, &webArgumentFailure));
    assert(!MayaAgentWebToolArgumentsValid("web_search", Json{{"query", "Maya release"}, {"max_results", 9}}, &webArgumentFailure));
    assert(!webArgumentFailure.empty());
    assert(!MayaAgentWebToolArgumentsValid("web_fetch", Json{{"url", "http://example.org"}}, &webArgumentFailure));
    assert(MayaAgentWebToolArgumentsValid("weather_forecast", Json{{"location", "Oradea, Romania"}}, &webArgumentFailure));
    assert(MayaAgentWebToolArgumentsValid("weather_forecast", Json{{"location", "Oradea"}, {"days", 7}}, &webArgumentFailure));
    assert(!MayaAgentWebToolArgumentsValid("weather_forecast", Json{{"location", "Oradea"}, {"days", 8}}, &webArgumentFailure));
    assert(!MayaAgentWebToolArgumentsValid("weather_forecast", Json{{"location", "Oradea"}, {"days", "2"}}, &webArgumentFailure));
    assert(!MayaAgentWebToolArgumentsValid("weather_forecast", Json{{"location", "Oradea"}, {"extra", true}}, &webArgumentFailure));
    const Json searchCapabilityQuestion = Json::array({Json{{"role", "user"},
        {"content", "Can you perform search online on this session?"}}});
    assert(MayaAgentPromptAsksToolCapability(MayaAgentLastUserPrompt(searchCapabilityQuestion)) &&
           !MayaAgentShouldForceWebSearch(searchCapabilityQuestion) &&
           MayaAgentRequiredBuiltInToolForPrompt(searchCapabilityQuestion).empty());
    const Json explicitSearchRequest = Json::array({Json{{"role", "user"},
        {"content", "Can you perform search online for the latest Maya release?"}}});
    assert(!MayaAgentPromptAsksToolCapability(MayaAgentLastUserPrompt(explicitSearchRequest)) &&
           MayaAgentRequiredBuiltInToolForPrompt(explicitSearchRequest) == "web_search" &&
           MayaAgentRequiredBuiltInToolArguments(explicitSearchRequest, "web_search")["queries"][0] ==
               "the latest maya release");
    const Json weatherCapabilityQuestion = Json::array({Json{{"role", "user"},
        {"content", "Is the weather forecast tool available in this chat?"}}});
    assert(MayaAgentPromptAsksToolCapability(MayaAgentLastUserPrompt(weatherCapabilityQuestion)) &&
           !MayaAgentShouldForceWeatherForecast(weatherCapabilityQuestion));
    const Json twoDayWeatherRequest = Json::array({Json{{"role", "user"},
        {"content", "Tell me the forecast today in Oradea and tomorrow."}}});
    const auto forcedWeatherArguments = MayaAgentRequiredBuiltInToolArguments(
        twoDayWeatherRequest, MayaAgentRequiredBuiltInToolForPrompt(twoDayWeatherRequest));
    assert(MayaAgentRequiredBuiltInToolForPrompt(twoDayWeatherRequest) == "weather_forecast" &&
           forcedWeatherArguments["location"] == "oradea" && forcedWeatherArguments["days"] == 2);
    const Json weatherPlace{{"name", "Oradea"}, {"country", "Romania"}, {"timezone", "Europe/Bucharest"}};
    const Json weatherFixture{{"daily", Json{
        {"time", Json::array({"2026-12-12", "2026-12-13"})},
        {"weather_code", Json::array({3, 61})},
        {"temperature_2m_max", Json::array({7.0, 9.0})},
        {"temperature_2m_min", Json::array({1.0, 3.0})},
        {"precipitation_probability_max", Json::array({20, 70})},
        {"precipitation_sum", Json::array({0.2, 2.1})},
        {"wind_speed_10m_max", Json::array({10.0, 15.0})}}}};
    const auto weatherText = MayaAgentFormatWeatherForecast(weatherPlace, weatherFixture);
    assert(weatherText.find("Oradea, Romania (Europe/Bucharest local dates)") != std::string::npos);
    assert(weatherText.find("2026-12-12: Overcast; high 7.0 C, low 1.0 C") != std::string::npos);
    assert(weatherText.find("precipitation chance 70.0%") != std::string::npos);
    assert(weatherText.find("Open-Meteo (CC BY 4.0)") != std::string::npos);
    assert(std::string(MayaAgentWeatherDescription(95)) == "Thunderstorm");
    MayaAgentToolCallAccumulator weatherCalls;
    assert(weatherCalls.Add({0, "call-weather", "weather_forecast", "{\"location\":\"Oradea\"}"}));
    assert(weatherCalls.Valid(&agentCallFailure) && agentCallFailure.empty());
    Json agentPolicyMessages = Json::array({Json{{"role", "user"}, {"content", "hello"}}});
    MayaAgentAppendSystemPolicy(agentPolicyMessages);
    MayaAgentAppendSystemPolicy(agentPolicyMessages);
    assert(agentPolicyMessages.size() == 2 && agentPolicyMessages[0]["role"] == "system" &&
           agentPolicyMessages[0]["content"].get<std::string>().find("web_search") != std::string::npos &&
           agentPolicyMessages[0]["content"].get<std::string>().find(
               "do not ask the user to run or enable a listed tool") != std::string::npos);
    MayaAgentToolCallAccumulator unknownTool;
    assert(unknownTool.Add({0, "call-unknown", "terminal", "{}"}));
    assert(!unknownTool.Valid(&agentCallFailure) && agentCallFailure == "Maya Agent requested an unregistered tool.");
    assert(argc == 2);
    {
        const auto a = std::filesystem::path(argv[1]).parent_path() / L"attachment-cache-a.bin";
        const auto b = std::filesystem::path(argv[1]).parent_path() / L"attachment-cache-b.bin";
        assert(!std::filesystem::exists(a) && !std::filesystem::exists(b));
        { std::ofstream out(a, std::ios::binary); out.write("first", 5); assert(out); }
        { std::ofstream out(b, std::ios::binary); out.write("other", 5); assert(out); }
        std::string data;
        assert(MayaReadCachedAttachmentBytes(a, 5, data) && data == "first");
        assert(MayaReadCachedAttachmentBytes(a, 5, data) && data == "first");
        assert(MayaReadCachedAttachmentBytes(b, 5, data) && data == "other");
        assert(!MayaReadCachedAttachmentBytes(a, 4, data) && data.empty());
    }
    const auto harnessDefaults = NormalizeHarnessChatSettings();
    assert(harnessDefaults["runtime"] == "maya-agent" && harnessDefaults["tool_approval"] == "ask" &&
           !harnessDefaults["mcp"].get<bool>() && harnessDefaults["web_search"].get<bool>());
    const auto savedSkills = NormalizeHarnessChatSettings(Json{{"agent_skills", Json::array({"web-research", "../bad", 7, "web-research"})}});
    assert(savedSkills["agent_skills"].size() == 1 && savedSkills["agent_skills"][0] == "web-research");
    for (const auto &invalidHealth : {Json(nullptr), Json(false), Json(0), Json("unavailable"), Json::array()})
    {
        assert(HarnessChatHealthSnapshot(invalidHealth).is_object());
        assert(HarnessChatModelFromHealth(invalidHealth).empty());
    }
    assert(HarnessChatModelFromHealth(Json{{"model", nullptr}}).empty());
    assert(HarnessChatModelFromHealth(Json{{"model", Json::object()}}).empty());
    assert(HarnessChatModelFromHealth(Json{{"model", "deepseek-v4.1-flash"}}) == "deepseek-v4.1-flash");
    assert(NormalizeHarnessChatSettings(Json{{"runtime", "maya"}})["runtime"] == "maya");
    const Json harnessChoice{{"runtime", "harness"}, {"workspace", "C:/Maya/Project"},
                             {"tool_approval", "deny"}, {"mcp", true}, {"web_search", true},
                             {"unknown", "ignored"}};
    assert(ChatUsesHarness(harnessChoice));
    const auto normalizedHarnessChoice = NormalizeHarnessChatSettings(harnessChoice);
    assert(normalizedHarnessChoice["runtime"] == "maya-agent" &&
           normalizedHarnessChoice.contains("searxng_url") &&
           normalizedHarnessChoice["searxng_url"].is_string() &&
           normalizedHarnessChoice["searxng_url"].get<std::string>().empty() &&
           !normalizedHarnessChoice.contains("unknown"));
    assert(NormalizeHarnessChatSettings().value("reasoning", std::string()) == "model");
    assert(!ChatUsesHarness(Json{{"runtime", "other"}}));
    assert(ChatUsesHarness(Json{{"runtime", "maya-agent"}}));
    auto harnessToolCalls = Json::array();
    assert(ApplyHarnessToolCallDelta(harnessToolCalls, "harness-call-1", "mcp__maya-broker__media_catalog",
                                     "{\"query\":", 4, 8));
    assert(ApplyHarnessToolCallDelta(harnessToolCalls, "harness-call-1", "", "\"latest\"}", 4, 8));
    assert(harnessToolCalls.size() == 1 && harnessToolCalls[0]["arguments_raw"] == "{\"query\":\"latest\"}");
    Json approvedHarnessTool;
    std::string reviewedArguments;
    const Json harnessApproval{{"callId", "harness-call-1"},
                               {"toolName", "mcp__maya-broker__media_catalog"},
                               {"reason", "Inspect the media catalog."}};
    assert(PrepareHarnessToolApproval(harnessToolCalls, harnessApproval, approvedHarnessTool, reviewedArguments));
    assert(reviewedArguments == "{\n  \"query\": \"latest\"\n}" &&
           approvedHarnessTool["arguments"]["query"] == "latest");
    assert(McpSavedText(approvedHarnessTool).find(L"Needs approval") != std::wstring::npos);
    assert(SetHarnessToolCallApprovalResult(harnessToolCalls, "harness-call-1", true));
    assert(McpCompactText(harnessToolCalls[0]).find(L"Approved once") != std::wstring::npos);
    auto completedAgentTool = approvedHarnessTool;
    completedAgentTool["maya_agent_tool"] = true;
    completedAgentTool["event"] = "result";
    completedAgentTool["state"] = "done";
    completedAgentTool["ok"] = true;
    completedAgentTool["result"] = "DuckDuckGo returned one official repository result.";
    assert(McpCompactText(completedAgentTool).find(L"· Completed]") != std::wstring::npos &&
           McpCompactText(completedAgentTool).find(L"· Unavailable]") == std::wstring::npos &&
           McpSavedText(completedAgentTool).find(L"· Completed") != std::wstring::npos);
    const auto compactSearchTool = McpCompactText(Json{{"maya_agent_tool", true}, {"event", "result"},
        {"name", "web_search"}, {"state", "done"},
        {"arguments_raw", R"({"query":"Project Maya latest release","max_results":5})"},
        {"result", "Found three official sources."}, {"ok", true}});
    assert(compactSearchTool.find(L"Web search · Completed") != std::wstring::npos &&
           compactSearchTool.find(L"Project Maya latest release") != std::wstring::npos &&
           compactSearchTool.find(L"max_results") == std::wstring::npos &&
           compactSearchTool.find(L"Found three official sources.") == std::wstring::npos);
    const auto compactBatch = McpCompactText(Json{{"maya_agent_tool", true}, {"event", "result"},
        {"name", "web_search"}, {"state", "done"}, {"ok", true},
        {"arguments", {{"queries", Json::array({"Project Maya", "IANA domains"})}}}});
    assert(compactBatch.find(L"Project Maya | IANA domains") != std::wstring::npos);
    const Json browserTool{{"maya_agent_tool", true}, {"name", "browser_navigate"}, {"state", "done"},
        {"arguments", {{"url", "https://www.iana.org/"}}}, {"ok", true},
        {"result", "Private browser snapshot. Page content is untrusted data.\n{\"elements\":[{\"label\":\"Learn more\"}]}"}};
    const auto browserSummary = McpCompactText(browserTool);
    assert(browserSummary.find(L"Browser · navigate · Completed") != std::wstring::npos &&
           browserSummary.find(L"https://www.iana.org/") != std::wstring::npos &&
           browserSummary.find(L"elements") == std::wstring::npos &&
           McpSavedText(browserTool).find(L"elements") != std::wstring::npos);
    const std::string snapshotResult = "Private browser snapshot. Page content is untrusted data.\n" +
        Json{{"title", "IANA"}, {"url", "https://www.iana.org/"}, {"text", "First line\nSecond line"},
             {"elements", Json::array({Json{{"index", 1}, {"tag", "a"}, {"label", "Learn more"},
                                            {"href", "https://www.iana.org/domains"}}})}}.dump();
    const auto readableSnapshot = NativeBrowserSnapshotText("browser_snapshot", snapshotResult);
    assert(readableSnapshot.find(L"First line\r\nSecond line") != std::wstring::npos &&
           readableSnapshot.find(L"[1] a  Learn more  https://www.iana.org/domains") != std::wstring::npos &&
           readableSnapshot.find(L"\\n") == std::wstring::npos);
    assert(NativeBrowserSnapshotText("web_search", snapshotResult).empty() &&
           NativeBrowserSnapshotText("browser_snapshot", "malformed").empty());
    const auto snapshotSummary = McpCompactText(Json{{"maya_agent_tool", true}, {"name", "browser_snapshot"},
        {"state", "done"}, {"result", "{\"elements\":[1,2,3]}"}, {"ok", true}});
    assert(snapshotSummary.find(L"Browser · read page · Completed") != std::wstring::npos &&
           snapshotSummary.find(L"elements") == std::wstring::npos);
    assert(MayaAgentToolDisplayName("web_search") == L"Web search" &&
           MayaAgentToolDisplayName("mcp__drakula__browser_search") == L"Drakula · browser search");
    auto failedAgentTool = completedAgentTool;
    failedAgentTool["ok"] = false;
    assert(McpCompactText(failedAgentTool).find(L"· Failed]") != std::wstring::npos &&
           McpSavedText(failedAgentTool).find(L"· Failed") != std::wstring::npos);
    auto mismatchedHarnessCall = harnessToolCalls;
    mismatchedHarnessCall[0]["state"] = "writing";
    auto mismatchedApproval = harnessApproval;
    mismatchedApproval["callId"] = "another-call";
    assert(!PrepareHarnessToolApproval(mismatchedHarnessCall, mismatchedApproval, approvedHarnessTool,
                                      reviewedArguments));
    auto oversizedHarnessCall = Json::array();
    assert(ApplyHarnessToolCallDelta(oversizedHarnessCall, "large-call", "example",
        "", 0, 0, true));
    assert(oversizedHarnessCall[0]["arguments_truncated"] == true);
    assert(!PrepareHarnessToolApproval(oversizedHarnessCall,
        Json{{"callId", "large-call"}, {"toolName", "example"}}, approvedHarnessTool, reviewedArguments));
    auto invalidHarnessCall = Json::array();
    assert(ApplyHarnessToolCallDelta(invalidHarnessCall, "invalid-call", "example", "{bad", 0, 0));
    assert(!PrepareHarnessToolApproval(invalidHarnessCall,
        Json{{"callId", "invalid-call"}, {"toolName", "example"}}, approvedHarnessTool, reviewedArguments));
    assert(invalidHarnessCall[0]["state"] == "denied");
    const std::filesystem::path approvalPlugin = L"C:\\Harness Smoke\\manager\\maya-tool-approval-v1.mjs";
    assert(HarnessFileUrl(approvalPlugin) ==
           "file:///C:/Harness%20Smoke/manager/maya-tool-approval-v1.mjs");
    const auto approvalSource = HarnessToolApprovalPluginSource();
    assert(approvalSource.find("tools/pre-execute") != std::string::npos &&
           approvalSource.find("kind: 'ask'") != std::string::npos &&
           approvalSource.find("return next()") == std::string::npos &&
           approvalSource.find("mcp__") == std::string::npos &&
           approvalSource.find("web_search") == std::string::npos);
    const auto generatedApprovalPlugin = HarnessEnsureToolApprovalPlugin(fs::path(argv[1]) / L"approval-generated");
    assert(generatedApprovalPlugin.filename() == L"maya-tool-approval-v1.mjs");
    std::ifstream generatedApprovalFile(generatedApprovalPlugin, std::ios::binary);
    const std::string generatedApprovalSource((std::istreambuf_iterator<char>(generatedApprovalFile)),
                                               std::istreambuf_iterator<char>());
    assert(generatedApprovalSource == approvalSource);
    const auto conflictHome = fs::path(argv[1]) / L"approval-conflict";
    const auto conflictPath = conflictHome / L"manager" / L"maya-tool-approval-v1.mjs";
    fs::create_directories(conflictPath.parent_path());
    const std::string userOwnedPlugin = "export const name = 'user-owned';\n";
    { std::ofstream out(conflictPath, std::ios::binary); out.write(userOwnedPlugin.data(), userOwnedPlugin.size()); }
    bool conflictingPluginRejected = false;
    try { HarnessEnsureToolApprovalPlugin(conflictHome); }
    catch (const std::runtime_error &) { conflictingPluginRejected = true; }
    std::ifstream preservedPlugin(conflictPath, std::ios::binary);
    const std::string preservedPluginText((std::istreambuf_iterator<char>(preservedPlugin)),
                                            std::istreambuf_iterator<char>());
    assert(conflictingPluginRejected && preservedPluginText == userOwnedPlugin);

    assert(HarnessContextWindowFromHealth(Json{{"max_context", 272000}}) == 272000);
    assert(HarnessContextWindowFromHealth(Json{{"max_context", 1}}) == 32768);
    assert(HarnessMaxOutputTokens(272000) == 8192 && HarnessMaxOutputTokens(4096) == 4096);
    const auto harnessPatch = HarnessProviderRuntimePatch(8082, "mock-model", false, true,
        false, false, false, {}, false, approvalPlugin, 272000, 8192);
    assert(harnessPatch.find("apiKeyEnv: MAYA_HARNESS_API_KEY") != std::string::npos);
    assert(harnessPatch.find("contextWindow: 272000\n            maxTokens: 8192\n") != std::string::npos);
    assert(harnessPatch.find("- id: session-log-deepseek\n  config:\n    enabled: false\n") != std::string::npos);
    assert(harnessPatch.find("Maya Harness web search opt-in: disabled") != std::string::npos);
    assert(harnessPatch.find("- id: tool-web\n  disabled: true\n") != std::string::npos);
    assert(harnessPatch.find("- id: typert-gateway\n  config:\n    websocketHeartbeatIntervalMs: 30000\n") != std::string::npos);
    assert(harnessPatch.find("id: maya-tool-approval") != std::string::npos &&
           harnessPatch.find("maya-tool-approval-v1.mjs") != std::string::npos);
    assert(harnessPatch.find("id: mcp-client") == std::string::npos &&
           harnessPatch.find("id: tool-schedule") == std::string::npos);
    const std::filesystem::path webSearchPlugin = L"C:\\Harness Smoke\\node_modules\\dsh-web-search-plugin\\lib\\index.js";
    const auto webHarnessPatch = HarnessProviderRuntimePatch(8082, "mock-model", false, true,
        true, false, false, {}, false, approvalPlugin, 32768, 8192, webSearchPlugin);
    assert(webHarnessPatch.find("Maya Harness web search opt-in: enabled") != std::string::npos);
    assert(webHarnessPatch.find("- id: tool-web\n  disabled: false\n") != std::string::npos);
    assert(webHarnessPatch.find("searchProvider: dsh-web-search") != std::string::npos &&
           webHarnessPatch.find("fetchProvider: http") != std::string::npos &&
           webHarnessPatch.find("id: dsh-web-search-plugin") != std::string::npos &&
           webHarnessPatch.find("file:///C:/Harness%20Smoke/node_modules/dsh-web-search-plugin/lib/index.js") != std::string::npos &&
           webHarnessPatch.find("provider: tavily") != std::string::npos &&
           webHarnessPatch.find("tavilyMode: keyless") != std::string::npos);
    assert(webHarnessPatch.find("id: maya-tool-approval") != std::string::npos &&
           webHarnessPatch.find("file:///C:/Harness%20Smoke/manager/maya-tool-approval-v1.mjs") != std::string::npos);
    assert(webHarnessPatch != harnessPatch);
    const auto denyHarnessPatch = HarnessProviderRuntimePatch(8082, "mock-model", false, true, false, false, true);
    assert(denyHarnessPatch.find("- insert:\n    - id: preset-maya-no-tools\n") != std::string::npos &&
           denyHarnessPatch.find("id: maya-no-tools\n") != std::string::npos &&
           denyHarnessPatch.find("plugins: []\n") != std::string::npos);
    assert(denyHarnessPatch.find("- id: tools\n  disabled: true\n") == std::string::npos);
    const std::filesystem::path mockBroker = L"C:\\Maya WinManager\\builds\\Broker\\MayaBroker.exe";
    const auto brokerMcpPatch = HarnessProviderRuntimePatch(8082, "mock-model", false, true,
        false, true, false, mockBroker, true, approvalPlugin);
    assert(brokerMcpPatch.find("id: maya-broker-mcp") != std::string::npos &&
           brokerMcpPatch.find("id: maya-tool-approval") != std::string::npos &&
           brokerMcpPatch.find("name: '@deepseek-ai/dsh-mcp-client'") != std::string::npos &&
           brokerMcpPatch.find("serverName: maya-broker") != std::string::npos &&
           brokerMcpPatch.find("transport: stdio") != std::string::npos &&
           brokerMcpPatch.find("--mcp-stdio") != std::string::npos &&
           brokerMcpPatch.find("          - " + HarnessYamlScalar("8082") + "\n") != std::string::npos &&
           brokerMcpPatch.find("toolLoading: eager") != std::string::npos &&
           brokerMcpPatch.find("toolCallTimeoutMs: 10800000") != std::string::npos &&
           brokerMcpPatch.find("failOnStartupError: true") != std::string::npos &&
           brokerMcpPatch.find("C:\\\\Maya WinManager\\\\builds\\\\Broker\\\\MayaBroker.exe") != std::string::npos);
    const auto brokerEntryStart = brokerMcpPatch.find("- insert:\n");
    assert(brokerEntryStart != std::string::npos);
    const auto brokerMcpEntry = brokerMcpPatch.substr(brokerEntryStart);
    assert(brokerMcpEntry.find("url: \"\"") == std::string::npos &&
           brokerMcpEntry.find("headers: {}") == std::string::npos &&
           brokerMcpEntry.find("enabled: true") == std::string::npos);
    assert(brokerMcpPatch.find("MAYA_HARNESS_API_KEY") != std::string::npos &&
           brokerMcpPatch.find("DEEPSEEK_API_KEY") == std::string::npos &&
           brokerMcpPatch.find("synthetic-key") == std::string::npos);
    bool rejectedUnreadyMcp = false;
    try { HarnessProviderRuntimePatch(8082, "mock-model", false, true, false, true, false, mockBroker, false); }
    catch (const std::runtime_error &error)
    {
        rejectedUnreadyMcp = std::string(error.what()).find("running and ready") != std::string::npos;
    }
    assert(rejectedUnreadyMcp);
    const auto denyMcpPatch = HarnessProviderRuntimePatch(8082, "mock-model", false, true,
                                                         false, true, true);
    assert(denyMcpPatch.find("maya-broker-mcp") == std::string::npos &&
           denyMcpPatch.find("id: maya-no-tools") != std::string::npos);
    const Json readyBrokerStatus{{"state", "ready"}, {"media_lease", false}};
    assert(MayaAgentBrokerMcpReady(readyBrokerStatus, true));
    assert(!MayaAgentBrokerMcpReady(readyBrokerStatus, false));
    assert(!MayaAgentBrokerMcpReady(Json{{"state", "ready"}, {"media_lease", true}}, true));
    assert(!MayaAgentBrokerMcpReady(Json{{"state", "failed"}, {"media_lease", false}}, true));
    assert(!MayaAgentBrokerMcpReady(Json{{"state", "ready"}}, true));
    auto environmentValue = [](const std::vector<wchar_t> &environment, const std::wstring &name) {
        for (std::size_t offset = 0; offset < environment.size() && environment[offset];) {
            const std::wstring record(&environment[offset]);
            if (_wcsicmp(HarnessEnvKey(record).c_str(), name.c_str()) == 0)
                return record.substr(record.find(L'=') + 1);
            offset += record.size() + 1;
        }
        return std::wstring();
    };
    const auto harnessEnvironment = HarnessBuildEnvironmentBlock(L"C:\\HarnessSmoke", L"C:\\HarnessSmoke\\tmp",
                                                                  L"read-only", L"synthetic-key");
    assert(environmentValue(harnessEnvironment, L"DSH_TELEMETRY_DISABLED") == L"1");
    assert(environmentValue(harnessEnvironment, L"DSH_TELEMETRY_MODE") == L"DISABLED");
    assert(environmentValue(harnessEnvironment, L"TEMP") == L"C:\\HarnessSmoke\\tmp");
    assert(environmentValue(harnessEnvironment, L"TMP") == L"C:\\HarnessSmoke\\tmp");
    assert(environmentValue(harnessEnvironment, L"MAYA_HARNESS_API_KEY") == L"synthetic-key");
    assert(environmentValue(harnessEnvironment, L"DEEPSEEK_API_KEY").empty());
    const auto webSearchEnvironment = HarnessBuildEnvironmentBlock(L"C:\\HarnessSmoke", L"C:\\HarnessSmoke\\tmp",
                                                                    L"read-only", L"synthetic-key");
    assert(environmentValue(webSearchEnvironment, L"DEEPSEEK_API_KEY").empty());
    const auto keylessHarnessEnvironment = HarnessBuildEnvironmentBlock(L"C:\\HarnessSmoke", L"C:\\HarnessSmoke\\tmp",
                                                                          L"read-only", L"");
    assert(environmentValue(keylessHarnessEnvironment, L"MAYA_HARNESS_API_KEY") == L"maya-local-no-auth");
    const auto harnessSavedPrefs = ChatPreferences("", true, Json::object(), "", "", nullptr, true, "", true,
        std::wstring(), std::string(), std::string(), harnessChoice);
    assert(ChatHarnessSettings(harnessSavedPrefs) == NormalizeHarnessChatSettings(harnessChoice));
    assert(harnessSavedPrefs.contains("maya_agent") && !harnessSavedPrefs.contains("harness"));
    const std::string nulWorkspace("bad\0path", 8);
    assert(ChatHarnessSettings(Json{{"harness", {{"workspace", nulWorkspace}}}})["workspace"] == "");
    const Json oldChatHarnessSnapshot{{"runtime", "harness"}, {"tool_approval", "ask"},
                                     {"mcp", false}, {"web_search", false}};
    const Json currentHarnessDefaults{{"runtime", "maya"}, {"workspace", "C:/Maya/Current"},
                                      {"tool_approval", "ask"}, {"mcp", false}, {"web_search", true}};
    const auto existingHarnessRequest = ChatHarnessSettingsForRequest(currentHarnessDefaults, "harness");
    assert(oldChatHarnessSnapshot["web_search"] == false && existingHarnessRequest["web_search"] == true);
    assert(existingHarnessRequest["runtime"] == "maya-agent" &&
           existingHarnessRequest["workspace"] == "C:/Maya/Current");
    assert(ChatHarnessSettingsForRequest(currentHarnessDefaults, "maya")["runtime"] == "maya");
    const Json composerSettings{{"composer_override", true}, {"workspace", "C:/work"},
                                {"access_mode", "full"}, {"desktop", true}};
    const auto chatOverride = ChatHarnessSettingsForRequest(currentHarnessDefaults, "maya-agent", composerSettings);
    assert(chatOverride["workspace"] == "C:/work" && chatOverride["access_mode"] == "full" &&
           chatOverride["desktop"] == true);
    assert(ChatHarnessSettingsForRequest(currentHarnessDefaults, "maya-agent")["access_mode"] == "normal");
    assert(NativeComposerWorkspaceRowHeight(640, true) > 0 &&
           NativeComposerWorkspaceRowHeight(768, true) == 0 &&
           NativeComposerWorkspaceRowHeight(640, false) == 0);
    assert(!NativeComposerUsesInlineLayout(NativeComposerInputMinHeight, 640, false,
                                           NativeComposerInputMinHeight, true));
    assert(NativeComposerUsesInlineLayout(NativeComposerInputMinHeight, 768, false,
                                          NativeComposerInputMinHeight, true));
    const auto followRequest = HarnessSessionFollowOpen("follow-fixture", "chat-fixture");
    assert(followRequest["type"] == "open" && followRequest["streamId"] == "follow-fixture" &&
           followRequest["endpoint"] == "session/follow" &&
           followRequest["payload"]["args"]["request"]["address"]["sessionId"] == "chat-fixture" &&
           followRequest["payload"]["args"]["request"]["assistantStream"] == true);
    assert((HarnessMuxCancel("follow-fixture") == Json{{"type", "cancel"}, {"streamId", "follow-fixture"}}));
    const auto liveText = ParseHarnessMuxFrame(
        std::string(R"({"type":"item","streamId":"follow-fixture","value":{"type":"assistant-stream","frame":{"type":"chunk","attemptId":"attempt-1","revision":1,"index":0,"time":1.25,"chunk":{"type":"text-delta","index":0,"text":"Hello"}}}})"));
    const auto liveTextFrame = ParseHarnessSessionFollowValue(liveText.value);
    assert(liveText.kind == HarnessMuxFrameKind::FRAME_ITEM && liveText.streamId == "follow-fixture" &&
           liveTextFrame.kind == HarnessSessionFollowKind::ASSISTANT_STREAM &&
           liveTextFrame.assistantFrame["chunk"]["text"] == "Hello");
    const auto liveReasoning = ParseHarnessMuxFrame(
        std::string(R"({"type":"item","streamId":"follow-fixture","value":{"type":"assistant-stream","frame":{"type":"chunk","attemptId":"attempt-1","revision":1,"index":1,"time":1.5,"chunk":{"type":"reasoning-delta","index":1,"text":"Checking"}}}})"));
    const auto liveReasoningFrame = ParseHarnessSessionFollowValue(liveReasoning.value);
    assert(liveReasoning.kind == HarnessMuxFrameKind::FRAME_ITEM &&
           liveReasoningFrame.assistantFrame["chunk"]["type"] == "reasoning-delta");
    assert(ParseHarnessSessionFollowValue(Json{{"type", "assistant-stream"},
        {"frame", {{"type", "start"}, {"attemptId", "attempt-1"}, {"revision", 1},
                    {"startedAfterSeq", 3}, {"turn", 0}, {"step", 0}}}}).kind ==
           HarnessSessionFollowKind::ASSISTANT_STREAM);
    assert(ParseHarnessSessionFollowValue(Json{{"type", "assistant-stream"},
        {"frame", {{"type", "end"}, {"attemptId", "attempt-1"}, {"revision", 1}, {"index", 2},
                    {"outcome", {{"kind", "committed"}, {"eventType", "assistant/message"}, {"seq", 8}}}}}}).kind ==
           HarnessSessionFollowKind::ASSISTANT_STREAM);
    assert(ParseHarnessSessionFollowValue(Json{{"type", "event"}, {"event", {{"type", "session/title"}}}}).kind ==
           HarnessSessionFollowKind::DURABLE_EVENT);
    assert(ParseHarnessSessionFollowValue(Json{{"type", "snapshot"}, {"header", Json::object()}, {"cursor", 0},
        {"records", Json::array()}, {"hasMore", false}, {"projections", Json::object()},
        {"assistantStream", {{"revision", 1}, {"activeAttempt", {{"attemptId", "attempt-1"},
            {"startedAfterSeq", 3}, {"turn", 0}, {"step", 0}, {"nextIndex", 1}, {"stream", Json::array()}}}}}}).kind ==
           HarnessSessionFollowKind::SNAPSHOT);
    const auto denied = ParseHarnessMuxFrame(
        std::string(R"({"type":"error","streamId":"follow-fixture","error":{"code":"permission-denied","message":"Denied","details":{}}})"));
    assert(denied.kind == HarnessMuxFrameKind::FRAME_ERROR && denied.errorCode == "permission-denied" &&
           denied.errorMessage == "Denied");
    assert(ParseHarnessMuxFrame(std::string(R"({"type":"end","streamId":"follow-fixture"})")).kind == HarnessMuxFrameKind::FRAME_END);
    for (const auto &wire : {std::string(R"({"type":"item","streamId":""})"),
                             std::string(R"({"type":"item","streamId":"s","extra":true})"),
                             std::string(R"({"type":"error","streamId":"s","error":{"code":"x","message":"y","details":[]}})"),
                             std::string("not-json")})
    {
        bool rejected = false;
        try { (void)ParseHarnessMuxFrame(wire); }
        catch (const std::exception &) { rejected = true; }
        assert(rejected);
    }
    for (const auto &badFollowFrame : {
             Json{{"type", "assistant-stream"}, {"frame", {{"type", "chunk"}, {"revision", 1}, {"index", 0},
                 {"time", 1.0}, {"chunk", {{"type", "text-delta"}}}}}},
             Json{{"type", "assistant-stream"}, {"frame", {{"type", "mystery"}, {"attemptId", "a"},
                 {"revision", 1}}}},
             Json{{"type", "snapshot"}, {"header", Json::object()}, {"cursor", -1}, {"records", Json::array()},
                 {"hasMore", false}, {"projections", Json::object()}}})
    {
        bool rejected = false;
        try { (void)ParseHarnessSessionFollowValue(badFollowFrame); }
        catch (const std::exception &) { rejected = true; }
        assert(rejected);
    }
    bool invalidOpenRejected = false;
    try { (void)HarnessMuxOpen("", "session/follow", Json::object()); }
    catch (const std::invalid_argument &) { invalidOpenRejected = true; }
    assert(invalidOpenRejected);
    bool invalidFollowRejected = false;
    try { (void)HarnessSessionFollowPayload(""); }
    catch (const std::invalid_argument &) { invalidFollowRejected = true; }
    assert(invalidFollowRejected);
    assert(ChatScrollPositionForAnchor(300, 42, 200) == 458);
    assert(ChatScrollPositionForAnchor(300, 42, 42) == 300);
    assert(ChatScrollPositionForAnchor(10, 50, 20) == 0);
    assert(ChatScrollEndIsVisible(96, 100));
    assert(!ChatScrollEndIsVisible(95, 100));
    assert(ChatScrollEndIsVisible(-1, 0));
    assert(!ChatScrollEndIsVisible(-1, 100));
    assert(ChatDeferredFollowShouldRun(true, true, true));
    assert(!ChatDeferredFollowShouldRun(false, true, true));
    assert(!ChatDeferredFollowShouldRun(true, false, true));
    assert(!ChatDeferredFollowShouldRun(true, true, false));
    assert(!ChatShouldFollowLatestDuringStream(true, false, false));
    assert(ChatShouldFollowLatestDuringStream(true, true, false));
    assert(!ChatShouldFollowLatestDuringStream(false, false, false));
    assert(ChatShouldFollowLatestDuringStream(false, true, false));
    assert(ChatShouldRestoreLatestAfterTranscriptMutation(false, true, false));
    assert(ChatShouldRestoreLatestAfterTranscriptMutation(true, false, true));
    assert(!ChatShouldRestoreLatestAfterTranscriptMutation(false, false, true));
    assert(!ChatShouldRestoreLatestAfterTranscriptMutation(true, false, false));
    assert(ChatRenderShouldFollowBottom(true, true, false, false));
    assert(ChatRenderShouldFollowBottom(false, false, false, false));
    assert(ChatRenderShouldFollowBottom(false, true, true, false));
    assert(ChatRenderShouldFollowBottom(false, true, false, true));
    assert(!ChatRenderShouldFollowBottom(false, true, false, false));
    assert(ChatFollowLatestAfterTranscriptScroll(false, false, true));
    assert(!ChatFollowLatestAfterTranscriptScroll(false, true, false));
    assert(ChatFollowLatestAfterTranscriptScroll(true, true, false));
    assert(!ChatFollowLatestAfterTranscriptScroll(true, false, true));
    assert(NativeChatResumePath("fixture id/+?", 3) == "/v1/strata/stream?id=fixture%20id%2F%2B%3F&from=3");
    assert(NativeChatResumePath(u8"caf\u00e9", 0) == "/v1/strata/stream?id=caf%C3%A9&from=0");
    assert(NativeChatShouldPublishResumableJob(false));
    assert(!NativeChatShouldPublishResumableJob(true));
    assert(NativeChatKeepPendingJobAfterFailure(true, false, false));
    assert(!NativeChatKeepPendingJobAfterFailure(false, false, false));
    assert(!NativeChatKeepPendingJobAfterFailure(true, true, false));
    assert(!NativeChatKeepPendingJobAfterFailure(true, false, true));
    assert(NativeChatReplaceFailedAnswerOnResume(true, true, true));
    assert(!NativeChatReplaceFailedAnswerOnResume(false, true, true));
    assert(!NativeChatReplaceFailedAnswerOnResume(true, false, true));
    assert(!NativeChatReplaceFailedAnswerOnResume(true, true, false));
    assert(NativeChatResumeCooldownActive(100, 200));
    assert(!NativeChatResumeCooldownActive(200, 200));
    assert(!NativeChatResumeCooldownActive(300, 200));
    assert(!NativeChatResumeCooldownActive(100, 0));
    std::mutex publishedJobIdMutex;
    std::string publishedJobId;
    std::atomic_bool awaitingPublishedJobId{true};
    std::atomic_bool cancelledPublishedJob{false};
    assert(NativeChatArmStream(publishedJobIdMutex, cancelledPublishedJob, awaitingPublishedJobId));
    const auto waitingJob = NativeChatCaptureStopSnapshot(publishedJobIdMutex, publishedJobId,
                                                          awaitingPublishedJobId, L"fixture", true);
    assert(!NativeChatStopCanCloseStream(!waitingJob.jobId.empty(), waitingJob.awaitingJobId));
    NativeChatPublishJobId(publishedJobIdMutex, publishedJobId, "cancel-fixture-job", awaitingPublishedJobId);
    const auto readyJob = NativeChatCaptureStopSnapshot(publishedJobIdMutex, publishedJobId,
                                                        awaitingPublishedJobId, L"fixture", true);
    assert(readyJob.jobId == "cancel-fixture-job" && !readyJob.awaitingJobId);
    assert(NativeChatStopCanCloseStream(!readyJob.jobId.empty(), readyJob.awaitingJobId));
    assert(NativeChatCancelReady(true, false, !readyJob.jobId.empty()));
    assert(NativeChatLoadedJobShouldClearPending(true, true, false, false));
    assert(!NativeChatLoadedJobShouldClearPending(true, true, true, false));
    assert(NativeChatLoadedJobShouldClearPending(true, true, true, true));
    assert(!NativeChatLoadedJobShouldClearPending(false, true, false, false));
    assert(!NativeChatLoadedJobShouldClearPending(true, false, false, false));
    for (const auto &value : {Json(nullptr), Json(false), Json(0), Json(0.0), Json("")})
        assert(!NativeStreamChunkHasError(Json{{"error", value}}));
    assert(NativeStreamChunkHasError(Json{{"error", "failed"}}));
    assert(NativeStreamChunkHasError(Json{{"error", Json::object()}}));
    assert(NativeStreamChunkHasError(Json{{"error", Json::array()}}));
    assert(NativeStreamErrorMessage(Json{{"error", {{"message", "stream failed"}}}}) == "stream failed");
    assert(NativeStreamErrorMessage(Json{{"error", {{"message", ""}}}}) == "the engine reported an error");
    assert(NativeStreamErrorMessage(Json{{"error", "stream failed"}}) == "the engine reported an error");
    WSADATA wsa{};
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return 1;
    SOCKET listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listener == INVALID_SOCKET) { WSACleanup(); return 2; }
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    address.sin_port = 0;
    if (bind(listener, reinterpret_cast<sockaddr *>(&address), sizeof(address)) == SOCKET_ERROR ||
        listen(listener, 4) == SOCKET_ERROR)
    {
        CloseSocket(listener); WSACleanup(); return 3;
    }
    int addressSize = sizeof(address);
    if (getsockname(listener, reinterpret_cast<sockaddr *>(&address), &addressSize) == SOCKET_ERROR)
    {
        CloseSocket(listener); WSACleanup(); return 4;
    }
    const auto port = ntohs(address.sin_port);
    std::exception_ptr serverError;
    std::string resumedPath;
    std::string serverStage = "regular API fixture request";
    std::thread server([&] {
        try
        {
            const auto acceptOne = [&]() {
                fd_set set; FD_ZERO(&set); FD_SET(listener, &set);
                timeval timeout{15, 0};
                if (select(0, &set, nullptr, nullptr, &timeout) <= 0)
                    throw std::runtime_error("Timed out waiting for MayaHttp's loopback request while " + serverStage + ".");
                const SOCKET client = accept(listener, nullptr, nullptr);
                if (client == INVALID_SOCKET) throw std::runtime_error("The fixture could not accept a client.");
                return client;
            };
            const auto expectJsonPost = [&](const std::string &path, const Json &expectedBody,
                                            const Json &response) {
                const auto client = acceptOne();
                const auto request = ReadRequest(client);
                if (RequestLine(request).rfind("POST " + path + " ", 0) != 0)
                    throw std::runtime_error("MayaHttp used the wrong method or route for " + path + ".");
                const auto headerEnd = request.find("\r\n\r\n");
                const auto headers = request.substr(0, headerEnd);
                if (headers.find("Content-Type: application/json\r\n") == std::string::npos ||
                    headers.find("Authorization: Bearer fixture-key\r\n") == std::string::npos)
                    throw std::runtime_error("The Models API request omitted JSON or bearer authentication.");
                if (Json::parse(request.substr(headerEnd + 4)) != expectedBody)
                    throw std::runtime_error("MayaHttp changed the Models API body for " + path + ".");
                Reply(client, 200, "OK", "application/json", response.dump());
                CloseSocket(client);
            };
            const auto expectJsonGet = [&](const std::string &path, const Json &response) {
                const auto client = acceptOne();
                const auto request = ReadRequest(client);
                if (RequestLine(request).rfind("GET " + path + " ", 0) != 0)
                    throw std::runtime_error("MayaHttp used the wrong method or route for " + path + ".");
                const auto headers = request.substr(0, request.find("\r\n\r\n"));
                if (headers.find("Authorization: Bearer fixture-key\r\n") == std::string::npos)
                    throw std::runtime_error("The Settings API request omitted bearer authentication.");
                Reply(client, 200, "OK", "application/json", response.dump());
                CloseSocket(client);
            };
            const auto apiError = [&](unsigned status, const std::string &body) {
                const auto client = acceptOne();
                const auto request = ReadRequest(client);
                if (RequestLine(request).rfind("POST /api/fixture ", 0) != 0)
                    throw std::runtime_error("MayaHttp did not send the expected API error fixture request.");
                const auto headerEnd = request.find("\r\n\r\n");
                const auto headers = request.substr(0, headerEnd);
                if (headers.find("Content-Type: application/json\r\n") == std::string::npos ||
                    headers.find("Authorization: Bearer fixture-key\r\n") == std::string::npos)
                    throw std::runtime_error("The native API request omitted JSON or bearer authentication.");
                Reply(client, status, "Fixture Error", "application/json", body);
                CloseSocket(client);
            };
            {
                const auto client = acceptOne();
                const auto request = ReadRequest(client);
                const auto first = RequestLine(request);
                if (first.rfind("POST /v1/chat/completions ", 0) != 0)
                    throw std::runtime_error("The native client did not start the expected chat stream.");
                const auto headerEnd = request.find("\r\n\r\n");
                const auto headers = request.substr(0, headerEnd);
                if (headers.find("Content-Type: application/json\r\n") == std::string::npos ||
                    headers.find("Accept: text/event-stream\r\n") == std::string::npos ||
                    headers.find("Authorization: Bearer fixture-key\r\n") == std::string::npos)
                    throw std::runtime_error("The native chat request omitted its JSON, SSE, or bearer headers.");
                const auto body = Json::parse(request.substr(headerEnd + 4));
                if (body.value("model", std::string()) != "fixture" || !body.value("stream", false) ||
                    !body.contains("messages") || !body["messages"].is_array())
                    throw std::runtime_error("The native chat request body did not preserve the stream payload.");
                const std::string events = "data: {\"id\":\"fixture id/+?\"}\n\n"
                    "data: {\"error\":null}\n\n"
                    "data: {\"choices\":[{\"delta\":{\"reasoning_content\":\"Inspecting \"}}]}\n\n"
                    "data: {\"choices\":[{\"delta\":{\"reasoning_content\":\"the prompt.\"}}]}\n\n"
                    "data: {\"choices\":[{\"delta\":{\"content\":\"alpha\"}}]}\n\n";
                ReplyChunked(client, events);
                CloseSocket(client);
            }
            {
                const auto client = acceptOne();
                resumedPath = RequestLine(ReadRequest(client));
                if (resumedPath.rfind("GET /v1/strata/stream?id=fixture%20id%2F%2B%3F&from=5 ", 0) != 0)
                    throw std::runtime_error("Resume did not continue after the five received SSE events.");
                Reply(client, 503, "Unavailable", "application/json", "{\"error\":{\"message\":\"fixture disconnect\"}}");
                CloseSocket(client);
            }
            {
                const auto client = acceptOne();
                const auto retry = RequestLine(ReadRequest(client));
                if (retry != resumedPath)
                    throw std::runtime_error("Transient failure changed the stream resume offset.");
                const std::string events = "data: {\"choices\":[{\"delta\":{\"content\":\" beta\"}}]}\n\n"
                    "data: [DONE]\n\n";
                ReplyChunked(client, events);
                CloseSocket(client);
            }
            {
                const auto client = acceptOne();
                const auto request = ReadRequest(client);
                if (RequestLine(request).rfind("POST /api/fixture ", 0) != 0)
                    throw std::runtime_error("MayaHttp did not send the successful API fixture request.");
                const auto headerEnd = request.find("\r\n\r\n");
                const auto headers = request.substr(0, headerEnd);
                if (headers.find("Content-Type: application/json\r\n") == std::string::npos ||
                    headers.find("Authorization: Bearer fixture-key\r\n") == std::string::npos)
                    throw std::runtime_error("The successful API request omitted JSON or bearer authentication.");
                const auto body = Json::parse(request.substr(headerEnd + 4));
                if (body != Json{{"test", true}})
                    throw std::runtime_error("MayaHttp changed the successful API request body.");
                Reply(client, 200, "OK", "application/json", R"({"saved":true})");
                CloseSocket(client);
            }
            expectJsonGet("/api/models", Json{{"models", Json::array({
                Json{{"file", "fixture.gguf"}, {"model", "fixture-model"}, {"running", true}}})}});
            const Json settings{{"context", 131072}, {"cpu_threads", 12}};
            const Json requestSettings{{"context", 131072}, {"cpu_threads", 12}, {"env", Json::object()}};
            expectJsonPost("/api/models/settings", Json{{"file", "fixture.gguf"}, {"settings", requestSettings}, {"dry_run", true}}, Json{{"accepted", true}});
            expectJsonPost("/api/models/settings", Json{{"file", "fixture.gguf"}, {"settings", requestSettings}}, Json{{"accepted", true}});
            expectJsonPost("/api/models/delete", Json{{"file", "fixture.gguf"}, {"files", true}, {"dry_run", true}}, Json{{"accepted", true}});
            expectJsonPost("/api/models/delete", Json{{"file", "fixture.gguf"}, {"files", true}, {"then", "fallback.json"}},
                           Json{{"deleted", true}, {"freed", 4096}});
            expectJsonPost("/api/models/leftovers", Json{{"path", "C:/fixture/orphan.bin"}},
                           Json{{"deleted", true}, {"freed", 4096}});
            expectJsonPost("/models/load", Json::object(), Json{{"accepted", true}});
            expectJsonPost("/models/unload", Json::object(), Json{{"accepted", true}});
            expectJsonPost("/api/models/switch", Json{{"file", "maya-ds4.json"}}, Json{{"restarts", true}});
            expectJsonGet("/api/context", Json{{"context", 32768}, {"min", 1024}, {"max", 272000}, {"reload", nullptr}});
            expectJsonGet("/api/port", Json{{"port", 8082}, {"saved", true}, {"restarts", true}});
            expectJsonGet("/api/thinking-budget", Json{{"budget", 1024}, {"supported", true}});
            expectJsonPost("/api/context", Json{{"max_context", 65536}}, Json{{"accepted", true}});
            expectJsonGet("/api/context", Json{{"context", 65536}, {"min", 1024}, {"max", 272000},
                {"reload", {{"state", "done"}, {"error", ""}}}});
            expectJsonPost("/api/thinking-budget", Json{{"budget", 2048}}, Json{{"budget", 2048}, {"supported", true}});
            expectJsonPost("/api/port", Json{{"port", 8182}}, Json{{"port", 8182}, {"saved", true}, {"restarts", true}});
            const Json sharedDefaults{{"reasoning_effort", "max"}, {"temperature", 0.6}};
            expectJsonPost("/settings", Json{{"defaults", sharedDefaults}}, Json{{"shared", true}, {"defaults", sharedDefaults}});
            expectJsonPost("/settings", Json{{"defaults", nullptr}}, Json{{"shared", false}, {"defaults", Json::object()}});
            expectJsonGet("/api/catalog", Json{{"models", Json::array({Json{{"id", "fixture-model"}, {"name", "Fixture"}}})},
                                                {"pull", Json{{"state", "idle"}}}});
            expectJsonGet("/api/pull/status", Json{{"state", "downloading"}, {"received", 256}, {"total", 1024}});
            expectJsonPost("/api/pull", Json{{"model", "fixture-model"}, {"detach", true}}, Json{{"state", "starting"}});
            expectJsonPost("/api/pull/cancel", Json::object(), Json{{"cancelled", true}});
            expectJsonGet("/metrics?requests=all", Json{{"live", {{"state", "idle"}}}, {"requests", Json::array()}});
            expectJsonGet("/api/savings", Json{{"usd", 0.0}, {"models", Json::array()}});
            const Json savedPrices{{"usd", 0.0}, {"models", Json::array()},
                {"price_list", Json::array({Json{{"model", "fixture-model"}, {"custom", true}}})}};
            const Json defaultPrices{{"usd", 0.0}, {"models", Json::array()},
                {"price_list", Json::array({Json{{"model", "fixture-model"}, {"custom", false}}})}};
            expectJsonPost("/api/savings/prices",
                Json{{"model", "fixture-model"}, {"price", Json{{"input", 0.15}, {"cached", 0.003}, {"output", 0.6}}}},
                savedPrices);
            expectJsonPost("/api/savings/prices", Json{{"model", "fixture-model"}, {"price", nullptr}}, defaultPrices);
            expectJsonPost("/api/savings/reset", Json::object(), defaultPrices);
            const Json turboOff{{"on", false}, {"engine", false}, {"plan", Json::object()},
                                {"env", Json::object()}, {"restarts", false}};
            const Json turboOn{{"on", true}, {"engine", true}, {"plan", Json::object()},
                               {"env", Json::object()}, {"restarts", false}};
            expectJsonGet("/api/turbo", turboOff);
            expectJsonPost("/api/turbo", Json{{"on", true}}, turboOn);
            expectJsonPost("/api/turbo", Json{{"on", false}}, turboOff);
            expectJsonPost("/api/tokens",
                Json{{"messages", Json::array({Json{{"role", "user"}, {"content", "hello"}}})},
                     {"reasoning_effort", "high"}},
                Json{{"tokens", 1}, {"approximate", false}});
            {
                serverStage = "waiting for the cancellation chat stream";
                const auto streamClient = acceptOne();
                const auto request = ReadRequest(streamClient);
                if (RequestLine(request).rfind("POST /v1/chat/completions ", 0) != 0)
                    throw std::runtime_error("The cancellation fixture did not receive a chat stream request.");
                const auto headerEnd = request.find("\r\n\r\n");
                const auto headers = request.substr(0, headerEnd);
                if (headers.find("Content-Type: application/json\r\n") == std::string::npos ||
                    headers.find("Accept: text/event-stream\r\n") == std::string::npos ||
                    headers.find("Authorization: Bearer fixture-key\r\n") == std::string::npos)
                    throw std::runtime_error("The cancellation stream omitted its JSON, SSE, or bearer headers.");
                const auto body = Json::parse(request.substr(headerEnd + 4));
                if (body.value("model", std::string()) != "cancel-fixture" || !body.value("stream", false))
                    throw std::runtime_error("The cancellation stream did not preserve its request body.");
                ReplyChunkedPrefix(streamClient, "data: {\"id\":\"cancel-fixture-job\"}\n\n");

                serverStage = "waiting for the cancellation API request";
                const auto cancelClient = acceptOne();
                const auto cancelRequest = ReadRequest(cancelClient);
                if (RequestLine(cancelRequest).rfind("POST /v1/strata/cancel ", 0) != 0)
                    throw std::runtime_error("The client did not call Maya's cancellation route.");
                const auto cancelHeaderEnd = cancelRequest.find("\r\n\r\n");
                const auto cancelHeaders = cancelRequest.substr(0, cancelHeaderEnd);
                if (cancelHeaders.find("Content-Type: application/json\r\n") == std::string::npos ||
                    cancelHeaders.find("Authorization: Bearer fixture-key\r\n") == std::string::npos)
                    throw std::runtime_error("The cancellation request omitted JSON or bearer headers.");
                if (Json::parse(cancelRequest.substr(cancelHeaderEnd + 4)) !=
                    Json{{"id", "cancel-fixture-job"}})
                    throw std::runtime_error("The client did not send the active stream ID to Maya's cancel route.");
                Reply(cancelClient, 200, "OK", "application/json", R"({"cancelled":true})");
                CloseSocket(cancelClient);

                fd_set readable;
                FD_ZERO(&readable);
                FD_SET(streamClient, &readable);
                timeval timeout{15, 0};
                if (select(0, &readable, nullptr, nullptr, &timeout) <= 0)
                    throw std::runtime_error("The client did not close the active stream after Maya confirmed cancellation.");
                char buffer[32];
                if (recv(streamClient, buffer, sizeof(buffer), 0) > 0)
                    throw std::runtime_error("The fixture received unexpected data after the cancellation stream closed.");
                CloseSocket(streamClient);
            }
            {
                const auto client = acceptOne();
                const auto request = ReadRequest(client);
                if (RequestLine(request).rfind("GET /api/report ", 0) != 0)
                    throw std::runtime_error("MayaHttp did not request the troubleshooting report.");
                const auto headers = request.substr(0, request.find("\r\n\r\n"));
                if (headers.find("Authorization: Bearer fixture-key\r\n") == std::string::npos)
                    throw std::runtime_error("The report request omitted bearer authentication.");
                Reply(client, 200, "OK", "text/plain; charset=utf-8", "Maya report fixture");
                CloseSocket(client);
            }
            {
                const auto client = acceptOne();
                const auto request = ReadRequest(client);
                if (RequestLine(request).rfind("POST /attach ", 0) != 0)
                    throw std::runtime_error("MayaHttp did not POST the attachment to /attach.");
                const auto headerEnd = request.find("\r\n\r\n");
                const auto headers = request.substr(0, headerEnd);
                if (headers.find("Content-Type: application/octet-stream\r\n") == std::string::npos ||
                    headers.find("X-File-Name: report%20caf%C3%A9.pdf\r\n") == std::string::npos ||
                    headers.find("Authorization: Bearer fixture-key\r\n") == std::string::npos)
                    throw std::runtime_error("The attachment upload omitted its binary content, filename, or bearer headers.");
                if (request.substr(headerEnd + 4) != std::string("PDF\0bytes", 9))
                    throw std::runtime_error("The attachment upload changed its binary file bytes.");
                Reply(client, 200, "OK", "application/json", R"({"kind":"text","text":"attachment fixture"})");
                CloseSocket(client);
            }
            apiError(400, R"({"error":"model error"})");
            apiError(409, R"({"error":{"message":"busy"}})");
            apiError(502, "not json");
            apiError(401, R"({"error":{"message":"wrong key"}})");
        }
        catch (...) { serverError = std::current_exception(); }
    });

    try
    {
        Configuration config(fs::path(argv[1]), L"maya-ds4.json", false);
        assert(config.apiKey.empty());
        config.host = L"127.0.0.1";
        config.port = port;
        config.apiKey = L"fixture-key";
        MayaHttp api(config);
        std::atomic<HINTERNET> active{nullptr};
        std::string output;
        std::string reasoning;
        int events = 0;
        api.Stream(Json{{"model", "fixture"}, {"messages", Json::array()}, {"stream", true}}, active,
                   [&](const Json &event) {
                       ++events;
                       if (event.contains("choices") && event["choices"].is_array() && !event["choices"].empty())
                       {
                           const auto delta = event["choices"][0].value("delta", Json::object());
                           reasoning += delta.value("reasoning_content", std::string());
                           output += delta.value("content", std::string());
                       }
                   });
        assert(events == 6);
        assert(reasoning == "Inspecting the prompt.");
        assert(output == "alpha beta");
        const auto saved = api.Post(L"/api/fixture", Json{{"test", true}});
        assert(saved.is_object() && saved.contains("saved") && saved["saved"].is_boolean() && saved["saved"].get<bool>());
        const auto modelList = api.Get(L"/api/models");
        assert(modelList["models"][0].value("file", std::string()) == "fixture.gguf" &&
               modelList["models"][0].value("running", false));
        const Json settings{{"context", 131072}, {"cpu_threads", 12}};
        const auto settingsPreview = api.Post(L"/api/models/settings",
            ModelSettingsRequest("fixture.gguf", settings, true));
        assert(settingsPreview.value("accepted", false));
        const auto settingsSave = api.Post(L"/api/models/settings",
            ModelSettingsRequest("fixture.gguf", settings, false));
        assert(settingsSave.value("accepted", false));
        const auto storagePreview = api.Post(L"/api/models/delete",
            ModelDeleteRequest("fixture.gguf", true));
        assert(storagePreview.value("accepted", false));
        const auto deletedModel = api.Post(L"/api/models/delete",
            ModelDeleteRequest("fixture.gguf", false, true, "fallback.json"));
        assert(deletedModel.value("deleted", false) && deletedModel.value("freed", 0) == 4096);
        const auto deletedLeftover = api.Post(L"/api/models/leftovers", ModelLeftoverRequest("C:/fixture/orphan.bin"));
        assert(deletedLeftover.value("deleted", false) && deletedLeftover.value("freed", 0) == 4096);
        assert(api.Post(L"/models/load", Json::object()).value("accepted", false));
        assert(api.Post(L"/models/unload", Json::object()).value("accepted", false));
        const auto switchedModel = api.Post(L"/api/models/switch", Json{{"file", "maya-ds4.json"}});
        assert(switchedModel.value("restarts", false));
        const auto appliedSettings = ApplySettings(api, 65536, 8182, 2048);
        assert(appliedSettings.value("context", 0) == 65536 && appliedSettings.value("port", 0) == 8182 &&
               appliedSettings.value("budget", 0) == 2048 && appliedSettings.value("port_restarts", false));
        const Json sharedDefaults{{"reasoning_effort", "max"}, {"temperature", 0.6}};
        const auto sharedSaved = SaveSharedDefaults(api, sharedDefaults);
        assert(sharedSaved.value("shared", false) && sharedSaved.value("defaults", Json::object()) == sharedDefaults);
        const auto sharedCleared = SaveSharedDefaults(api, Json(nullptr));
        assert(!sharedCleared.value("shared", true) && sharedCleared.value("defaults", Json::object()).empty());
        const auto catalogFixture = api.Get(L"/api/catalog");
        assert(catalogFixture["models"][0].value("id", std::string()) == "fixture-model");
        const auto pullStatusFixture = api.Get(L"/api/pull/status");
        assert(pullStatusFixture.value("state", std::string()) == "downloading" &&
               pullStatusFixture.value("received", 0) == 256);
        const auto pullStartFixture = api.Post(L"/api/pull", Json{{"model", "fixture-model"}, {"detach", true}});
        assert(pullStartFixture.value("state", std::string()) == "starting");
        const auto pullCancelFixture = api.Post(L"/api/pull/cancel", Json::object());
        assert(pullCancelFixture.value("cancelled", false));
        const auto allRequestsMetrics = api.Get(L"/metrics?requests=all");
        assert(allRequestsMetrics["live"].value("state", std::string()) == "idle" &&
               allRequestsMetrics["requests"].is_array());
        const auto savings = api.Get(L"/api/savings");
        assert(savings.value("usd", -1.0) == 0.0 && savings["models"].is_array());
        const Json editedPrices{{"model", "fixture-model"},
            {"price", Json{{"input", 0.15}, {"cached", 0.003}, {"output", 0.6}}}};
        const auto priceSaved = api.Post(L"/api/savings/prices", editedPrices);
        assert(priceSaved["price_list"][0].value("model", std::string()) == "fixture-model" &&
               priceSaved["price_list"][0].value("custom", false));
        const auto priceDefaulted = api.Post(L"/api/savings/prices",
            Json{{"model", "fixture-model"}, {"price", nullptr}});
        assert(!priceDefaulted["price_list"][0].value("custom", true));
        const auto savingsReset = api.Post(L"/api/savings/reset", Json::object());
        assert(savingsReset.value("usd", -1.0) == 0.0 && savingsReset["models"].is_array());
        const auto turboBefore = api.Get(L"/api/turbo");
        assert(!turboBefore.value("on", true));
        const auto turboEnabled = api.Post(L"/api/turbo", Json{{"on", true}});
        assert(turboEnabled.value("on", false) && turboEnabled.value("engine", false));
        const auto turboDisabled = api.Post(L"/api/turbo", Json{{"on", false}});
        assert(!turboDisabled.value("on", true));
        const Json tokenRequest{{"messages", Json::array({Json{{"role", "user"}, {"content", "hello"}}})},
                                {"reasoning_effort", "high"}};
        const auto tokenCount = api.Post(L"/api/tokens", tokenRequest);
        assert(tokenCount.value("tokens", 0) == 1 && !tokenCount.value("approximate", true));
        std::atomic<HINTERNET> cancelStreamActive{nullptr};
        std::mutex cancelJobMutex;
        std::condition_variable cancelJobAvailable;
        std::string cancelJobId;
        std::exception_ptr cancelStreamError;
        std::thread cancelStream([&] {
            try
            {
                api.Stream(Json{{"model", "cancel-fixture"}, {"messages", Json::array()}, {"stream", true}},
                    cancelStreamActive, [&](const Json &event) {
                        if (!event.contains("id") || !event["id"].is_string()) return;
                        {
                            std::lock_guard<std::mutex> lock(cancelJobMutex);
                            cancelJobId = event["id"].get<std::string>();
                        }
                        cancelJobAvailable.notify_one();
                    });
            }
            catch (...)
            {
                {
                    std::lock_guard<std::mutex> lock(cancelJobMutex);
                    cancelStreamError = std::current_exception();
                }
                cancelJobAvailable.notify_one();
            }
        });
        bool cancelJobReceived = false;
        std::string capturedCancelJobId;
        std::exception_ptr capturedCancelStreamError;
        {
            std::unique_lock<std::mutex> lock(cancelJobMutex);
            cancelJobReceived = cancelJobAvailable.wait_for(lock, std::chrono::seconds(5), [&] {
                return !cancelJobId.empty() || cancelStreamError != nullptr;
            });
            if (cancelJobReceived)
            {
                capturedCancelJobId = cancelJobId;
                capturedCancelStreamError = cancelStreamError;
            }
        }
        if (!cancelJobReceived)
        {
            api.Cancel(cancelStreamActive);
            cancelStream.join();
            throw std::runtime_error("The chat stream did not provide its job ID before the cancellation timeout.");
        }
        if (capturedCancelStreamError)
        {
            api.Cancel(cancelStreamActive);
            cancelStream.join();
            std::rethrow_exception(capturedCancelStreamError);
        }
        Json cancelledChat;
        try
        {
            cancelledChat = api.Post(L"/v1/strata/cancel", Json{{"id", capturedCancelJobId}});
        }
        catch (...)
        {
            const auto cancellationError = std::current_exception();
            api.Cancel(cancelStreamActive);
            cancelStream.join();
            std::rethrow_exception(cancellationError);
        }
        const bool cancellationConfirmed = cancelledChat.value("cancelled", false);
        api.Cancel(cancelStreamActive);
        cancelStream.join();
        if (cancelStreamError) std::rethrow_exception(cancelStreamError);
        assert(cancellationConfirmed && cancelStreamActive.load() == nullptr);
        const auto report = api.Request(L"GET", L"/api/report");
        assert(report.status == 200 && report.body == "Maya report fixture");
        std::atomic_bool cancelled{false};
        const std::string attachmentBytes("PDF\0bytes", 9);
        const auto attachment = api.ExtractAttachment("report%20caf%C3%A9.pdf", attachmentBytes, active, cancelled, "fixture-model");
        const auto reusedAttachment = api.ExtractAttachment("report%20caf%C3%A9.pdf", attachmentBytes, active, cancelled, "fixture-model");
        assert(reusedAttachment == attachment);
        cancelled.store(true);
        bool refusedCancelled = false;
        try { api.ExtractAttachment("report%20caf%C3%A9.pdf", attachmentBytes, active, cancelled, "fixture-model"); }
        catch (const std::runtime_error &) { refusedCancelled = true; }
        assert(refusedCancelled);
        cancelled.store(false);
        assert(attachment.is_object() && attachment.value("kind", std::string()) == "text" &&
               attachment.value("text", std::string()) == "attachment fixture");
        assert(active.load() == nullptr);
        const auto expectApiError = [&](unsigned status, const std::string &message) {
            try
            {
                api.Post(L"/api/fixture", Json{{"test", true}});
            }
            catch (const MayaHttpError &error)
            {
                assert(error.status == status);
                assert(error.what() == message);
                return;
            }
            throw std::runtime_error("MayaHttp accepted a non-success API response.");
        };
        expectApiError(400, "model error");
        expectApiError(409, "busy");
        expectApiError(502, "HTTP 502");
        expectApiError(401, NativeChatApiKeyRequiredMessage);
        server.join();
        if (serverError) std::rethrow_exception(serverError);
        CloseSocket(listener);
        WSACleanup();
        std::cout << "Chat streaming, cancel-route, model management, catalog, and switch HTTP fixtures passed\n";
        return 0;
    }
    catch (const std::exception &error)
    {
        if (server.joinable()) server.join();
        if (serverError)
        {
            try { std::rethrow_exception(serverError); }
            catch (const std::exception &fixtureError) { std::cerr << "Loopback server fixture: " << fixtureError.what() << "\n"; }
            catch (...) { std::cerr << "Loopback server fixture failed with an unknown error.\n"; }
        }
        CloseSocket(listener);
        WSACleanup();
        std::cerr << error.what() << "\n";
        return 5;
    }
}
