#include <winsock2.h>
#include "maya_agent.h"
#include "agent_plugin_settings.h"
#include "chat_attachments.h"
#include "maya_agent_public_catalog.h"
#include "maya_agent_mail_archive.h"
#include "maya_agent_messaging.h"
#include "maya_voice.h"
#include "maya_mobile.h"
#include "maya_mobile_overview.h"
#include "maya_mobile_approval.h"
#include "maya_mobile_skills.h"
#include "maya_mobile_intervention.h"
#include "maya_mobile_text.h"
#include <cassert>
#include <iostream>

int wmain(int argc, wchar_t **argv)
{
    assert(maya_agent_messaging::ValidCredential("slack", "https://hooks.slack.com/services/T123/B123/abc_123"));
    assert(!maya_agent_messaging::ValidCredential("slack", "https://hooks.slack.com.evil/services/a/b/c"));
    assert(maya_agent_messaging::ValidCredential("discord", "https://discord.com/api/webhooks/123456789012345678/abcdefghijklmnopqrstuvwxyz"));
    assert(maya_agent_messaging::ValidCredential("telegram", "123456789:abcdefghijklmnopqrstuvwxyz"));
    assert(maya_agent_messaging::ValidChat("-1001234567890") && !maya_agent_messaging::ValidChat("https://example.com"));
    maya_agent_messaging::Validate(Json{{"provider","slack"},{"text","fixture"}});
    assert(maya_agent_catalog::RequiresPerCallApproval(maya_agent_catalog::Kind::catalog, "message_send"));
    assert(argc == 4);
    using namespace maya_agent_skills;
    const auto initial = LoadFromRoots({std::filesystem::path(argv[1])}, Json::array());
    assert(initial.size() >= 30);
    Json names = Json::array();
    for (const auto &s : initial) names.push_back(s.name);
    const auto catalog = LoadFromRoots({std::filesystem::path(argv[1])}, names);
    assert(catalog.size() == initial.size());
    const auto enabled = Enabled(catalog);
    assert(enabled.size() == catalog.size());
    for (const auto &s : enabled)
    {
        Json args = {{"name", s.name}};
        assert(ToolArgumentsValid("skill_view", args, enabled));
        assert(ExecuteTool("skill_view", args, enabled).find(s.name) != std::string::npos);
    }
    assert(!ToolArgumentsValid("skill_view", Json{{"name", "../secret"}}, enabled));
    assert(!ToolArgumentsValid("skill_view", Json{{"name", "unknown"}}, enabled));
    auto prefs = NormalizeHarnessChatSettings();
    auto savedPrefs = NormalizeHarnessChatSettings(Json{
        {"mobile_approval", true}, {"mail_archive", true}, {"companion", {{"enabled", true}, {"floating", true}}},
        {"voice", {{"exe", "fixture"}}}, {"agent_skills", Json::array({catalog.front().name})}});
    const auto merged = MergeHarnessChatControls(savedPrefs, Json{{"web_search", false}});
    assert(merged["mobile_approval"] == true && merged["mail_archive"] == true && merged["web_search"] == false);
    assert(merged["companion"]["floating"] == true && merged["voice"]["exe"] == "fixture");
    const auto placement = NormalizeHarnessChatSettings(Json{{"companion", {
        {"placement", {{"device", "display-fixture"}, {"x", 140}, {"y", 52}}}}}});
    assert(placement["companion"]["placement"]["device"] == "display-fixture");
    assert(placement["companion"]["placement"]["x"] == 140 && placement["companion"]["placement"]["y"] == 52);
    const auto invalidPlacement = NormalizeHarnessChatSettings(Json{{"companion", {
        {"placement", {{"device", std::string("bad\0device", 10)}, {"x", 99999}, {"y", "wrong"}}}}}});
    assert(invalidPlacement["companion"]["placement"]["device"] == "");
    assert(invalidPlacement["companion"]["placement"]["x"] == 0 && invalidPlacement["companion"]["placement"]["y"] == 0);
    const auto scheduled = NormalizeHarnessChatSettings(Json{{"companion", {
        {"schedule_minutes", 240}, {"schedule_prompt", "Review the checklist"}}}});
    assert(scheduled["companion"]["schedule_minutes"] == 240);
    assert(scheduled["companion"]["schedule_prompt"] == "Review the checklist");
    const auto invalidSchedule = NormalizeHarnessChatSettings(Json{{"companion", {
        {"schedule_minutes", 1}, {"schedule_prompt", "unsafe\nprompt"}}}});
    assert(invalidSchedule["companion"]["schedule_minutes"] == 0);
    assert(invalidSchedule["companion"]["schedule_prompt"] != "unsafe\nprompt");
    assert(merged["agent_skills"].size() == 1);
    auto mobileCards = maya_mobile::SkillsView(savedPrefs, catalog);
    assert(mobileCards["cards"].size() >= catalog.size());
    Json selection;
    assert(maya_mobile::SetSkillSelection(savedPrefs, catalog, catalog.front().name, false, selection) && selection.empty());
    assert(maya_mobile::SetSkillSelection(savedPrefs, catalog, catalog.front().name, true, selection) && selection.size() == 1);
    assert(!maya_mobile::SetSkillSelection(savedPrefs, catalog, "../bad", true, selection));
    assert(!maya_mobile::SetSkillSelection(savedPrefs, catalog, "unavailable-skill", true, selection));
    auto cards = maya_plugin_settings::Cards(prefs, catalog);
    assert(cards.size() >= catalog.size() + 4);
    {
        const auto catalogRoot = std::filesystem::path(argv[3]) / L"catalog-fixture";
        const auto pluginRoot = catalogRoot / L"plugins" / L"demo";
        std::filesystem::create_directories(pluginRoot);
        std::ofstream manifest(pluginRoot / L"plugin.json", std::ios::binary);
        manifest << R"({"id":"maya.catalog.demo","kind":"mcp","title":"Demo","description":"Test connector","url":"https://example.com/mcp"})";
        manifest.close();
        auto configured = prefs;
        configured["mcp_servers"] = Json::array({Json{{"id", "cat-demo"}, {"enabled", true}, {"url", "https://example.com/mcp"}}});
        const auto found = maya_plugin_settings::Cards(configured, catalog, catalogRoot);
        assert(std::count_if(found.begin(), found.end(), [](const auto &c) { return c.id == "maya.catalog.demo" && c.enabled; }) == 1);
        assert(std::none_of(found.begin(), found.end(), [](const auto &c) { return c.id == "cat-demo"; }));
    }
    prefs = maya_plugin_settings::SetAllowed(prefs, "maya.public-catalog", false);
    assert(!maya_plugin_settings::Allowed(prefs, "maya.public-catalog"));
    prefs = maya_plugin_settings::SetAllowed(prefs, "maya.public-catalog", true);
    assert(maya_plugin_settings::Allowed(prefs, "maya.public-catalog"));
    const Json vision{{"images", true}, {"videos", true}};
    auto visionOff = maya_plugin_settings::SetAllowed(prefs, "maya.vision", false);
    const auto offHealth = maya_plugin_settings::VisionHealth(vision, true, visionOff);
    assert(offHealth["images"] == false && offHealth["videos"] == false && offHealth["agent_vision_disabled"] == true);
    assert(maya_plugin_settings::VisionHealth(vision, false, visionOff) == vision);
    assert(maya_plugin_settings::VisionHealth(vision, true,
        maya_plugin_settings::SetAllowed(visionOff, "maya.vision", true)) == vision);
    assert(!MayaAttachmentSizeError(MayaAttachmentKind::IMAGE, 10, offHealth).empty());
    assert(!MayaAttachmentSizeError(MayaAttachmentKind::VIDEO, 10, offHealth).empty());
    const auto visionCards = maya_plugin_settings::Cards(visionOff, catalog);
    const auto visionCard = std::find_if(visionCards.begin(), visionCards.end(),
        [](const auto &card) { return card.id == "maya.vision"; });
    assert(visionCard != visionCards.end() && !visionCard->enabled);
    assert(maya_agent_mail_archive::ToolSchemas().size() == 3);
    std::string mailFailure;
    assert(maya_agent_mail_archive::ArgumentsValid("mail_archive_list", Json::object(), &mailFailure));
    assert(!maya_agent_mail_archive::ArgumentsValid("mail_archive_read", Json{{"path", "../mail.eml"}}, &mailFailure));
    assert(!maya_agent_mail_archive::ArgumentsValid("mail_archive_read", Json{{"path", "file.txt"}}, &mailFailure));
    assert(maya_agent_catalog::RequiresPerCallApproval(maya_agent_catalog::Kind::workspace, "mail_archive_read"));
    const auto mail = maya_agent_mail_archive::Parse("From: Alice\r\nSubject: Test\r\nContent-Type: text/plain\r\nContent-Transfer-Encoding: base64\r\n\r\nSGVsbG8=");
    assert(mail.from == "Alice" && mail.subject == "Test" && mail.body == "Hello");
    const auto multipart = maya_agent_mail_archive::Parse("Content-Type: multipart/mixed; boundary=\"abc\"\r\n\r\n--abc\r\nContent-Type: text/plain\r\n\r\nHello\r\n--abc--");
    assert(multipart.body == "Hello");
    const std::filesystem::path mailRoot(argv[3]);
    const auto mailPath = mailRoot / L"fixture-message.eml";
    HANDLE mailFile = CreateFileW(mailPath.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    assert(mailFile != INVALID_HANDLE_VALUE);
    const char message[] = "From: Alice\r\nSubject: Schedule\r\n\r\nMeeting tomorrow";
    DWORD written = 0;
    assert(WriteFile(mailFile, message, sizeof(message) - 1, &written, nullptr) && written == sizeof(message) - 1);
    CloseHandle(mailFile);
    const auto rootText = Utf8(mailRoot.wstring());
    assert(maya_agent_mail_archive::Execute("mail_archive_list", Json::object(), rootText).find("Schedule") != std::string::npos);
    assert(maya_agent_mail_archive::Execute("mail_archive_search", Json{{"query", "tomorrow"}}, rootText).find("Schedule") != std::string::npos);
    assert(maya_agent_mail_archive::Execute("mail_archive_read", Json{{"path", "fixture-message.eml"}}, rootText).find("Meeting tomorrow") != std::string::npos);
    const auto schemas = maya_agent_public_catalog::ToolSchemas();
    assert(schemas.size() == 31);
    auto allOff = prefs;
    for (const auto &schema : schemas)
    {
        const auto name = schema.at("function").at("name").get<std::string>();
        const auto id = maya_plugin_settings::PublicToolId(name);
        assert(maya_plugin_settings::PublicToolEnabled(prefs, name));
        allOff = maya_plugin_settings::SetAllowed(allOff, id, false);
        assert(!maya_plugin_settings::PublicToolEnabled(allOff, name));
    }
    for (const auto &group : {"maya.web-research", "maya.github", "maya.huggingface"})
    {
        const auto names = maya_plugin_settings::GroupTools(group);
        assert(!names.empty());
        auto selected = maya_plugin_settings::SetAllowed(prefs, group, true);
        if (std::string(group) == "maya.web-research") selected["web_search"] = true;
        selected = maya_plugin_settings::SetAllowed(selected, maya_plugin_settings::PublicToolId(names.front()), false);
        assert(!maya_plugin_settings::GroupToolEnabled(selected, group, names.front()));
        assert(maya_plugin_settings::GroupToolEnabled(selected, group, names.back()));
        assert(!maya_plugin_settings::GroupToolEnabled(selected, group, "unknown"));
        selected = maya_plugin_settings::SetAllowed(selected, group, false);
        assert(!maya_plugin_settings::GroupToolEnabled(selected, group, names.back()));
    }
    assert(maya_plugin_settings::GroupTools("maya.web-research").size() == 11);
    const auto toolCards = maya_plugin_settings::Cards(allOff, catalog);
    assert(std::none_of(toolCards.begin(), toolCards.end(), [](const auto &c) { return c.kind == "Tool"; }));
    auto githubOff = maya_plugin_settings::SetAllowed(prefs, "maya.github", false);
    auto hfOff = maya_plugin_settings::SetAllowed(prefs, "maya.huggingface", false);
    assert(!maya_plugin_settings::PublicToolEnabled(githubOff, "github_readme"));
    assert(maya_plugin_settings::PublicToolEnabled(githubOff, "huggingface_model_search"));
    assert(!maya_plugin_settings::PublicToolEnabled(hfOff, "huggingface_model_search"));
    assert(maya_plugin_settings::PublicToolEnabled(hfOff, "github_readme"));
    assert(!maya_plugin_settings::PublicToolEnabled(maya_plugin_settings::SetAllowed(prefs, "maya.public-catalog", false), "github_readme"));
    assert(!maya_plugin_settings::PublicToolEnabled(prefs, "github_unknown"));
    maya_agent_catalog::Registry registry;
    for (const auto &schema : schemas)
    {
        assert(registry.AddOpenAi(schema, maya_agent_catalog::Kind::catalog, "public-catalog"));
        const auto name = schema["function"]["name"].get<std::string>();
        const bool search = name.find("_search") != std::string::npos;
        const bool numbered = name == "github_issue_read" || name == "github_pull_request_read" || name == "github_issue_comments";
        Json arguments = {{search ? "query" : "repository", search ? "test" : "owner/repo"}};
        if (numbered) arguments["number"] = 3;
        if (name == "github_file_read") arguments["path"] = "src/main.cpp";
        assert(maya_agent_public_catalog::ArgumentsValid(name, arguments));
        assert(!maya_agent_public_catalog::Path(name, arguments).empty());
    }
    assert(maya_agent_catalog::Deferred(maya_agent_catalog::Kind::catalog));
    assert(MayaAgentInitialToolNames(registry).empty());
    assert(!MayaAgentRelevantDeferredToolNames(registry, "Read the GitHub repository README", {}).empty());
    const auto compact = maya_agent_public_catalog::Compact("github_issue_search",
        Json{{"items", Json::array({Json{{"title", "test"}, {"html_url", "https://example.com"}, {"secret", "omitted"}}})}});
    assert(compact.size() == 1 && compact[0]["title"] == "test" && !compact[0].contains("secret"));
    Json releases = Json::array();
    for (int i = 0; i < 10; ++i) releases.push_back(Json{{"tag_name", std::to_string(i)}, {"body", std::string(3500, 'x')}});
    const auto releaseRows = maya_agent_public_catalog::Compact("github_releases", releases);
    assert(releaseRows.is_array() && releaseRows.size() == 10);
    const auto readme = maya_agent_public_catalog::Compact("github_readme",
        Json{{"encoding", "base64"}, {"content", "SGVsbG8="}});
    assert(readme["content"] == "Hello");
    assert(!maya_agent_public_catalog::ArgumentsValid("github_file_read",
        Json{{"repository", "owner/repo"}, {"path", "../private"}}));
    assert(maya_agent_public_catalog::ArgumentsValid("github_issue_read", Json{{"repository", "owner/repo"}, {"number", 3}}));
    assert(!maya_agent_public_catalog::ArgumentsValid("github_issue_read", Json{{"repository", "../repo"}, {"number", 3}}));
    assert(!maya_agent_public_catalog::ArgumentsValid("github_issue_read", Json{{"repository", "owner/repo"}, {"number", -1}}));
    assert(!maya_agent_public_catalog::ArgumentsValid("huggingface_model_search", Json{{"query", "x"}, {"url", "http://localhost"}}));
    assert(maya_agent_public_catalog::Path("github_issue_read", Json{{"repository", "owner/repo"}, {"number", 3}}) == L"/repos/owner/repo/issues/3");
    std::vector<int16_t> pcm(4000, -1234);
    auto wav = maya_voice::Wav(pcm);
    DWORD size = 0;
    assert(CryptBinaryToStringA(wav.data(), static_cast<DWORD>(wav.size()), CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF, nullptr, &size));
    std::string encoded(size, '\0');
    assert(CryptBinaryToStringA(wav.data(), static_cast<DWORD>(wav.size()), CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF, encoded.data(), &size));
    encoded.resize(size);
    std::vector<int16_t> decoded;
    assert(maya_mobile::AudioSamples(encoded, decoded) && decoded == pcm);
    assert(!maya_mobile::AudioSamples("invalid!", decoded));
    wav[24] = 0;
    DWORD badSize = 0;
    assert(CryptBinaryToStringA(wav.data(), static_cast<DWORD>(wav.size()), CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF, nullptr, &badSize));
    std::string bad(badSize, '\0');
    assert(CryptBinaryToStringA(wav.data(), static_cast<DWORD>(wav.size()), CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF, bad.data(), &badSize));
    bad.resize(badSize);
    assert(!maya_mobile::AudioSamples(bad, decoded));
    {
        // A message-only window verifies decisions without opening a dialog.
        HWND target = CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr);
        assert(target);
        bool current = true;
        maya_mobile::ApprovalTicket ticket;
        ticket.chat = "chat-1"; ticket.nonce = "one-time"; ticket.tool = "workspace_run";
        ticket.arguments = "{\"program\":\"test\"}"; ticket.dialog = target; ticket.current = [&] { return current; };
        assert(ticket.Review("other").contains("error"));
        assert(ticket.Review("chat-1")["arguments"] == ticket.arguments);
        assert(!ticket.Decide(Json{{"id", "chat-1"}, {"nonce", "wrong"}, {"allow", true}}));
        current = false;
        assert(!ticket.Decide(Json{{"id", "chat-1"}, {"nonce", "one-time"}, {"allow", true}}));
        current = true;
        assert(ticket.Decide(Json{{"id", "chat-1"}, {"nonce", "one-time"}, {"allow", false}}));
        assert(!ticket.Decide(Json{{"id", "chat-1"}, {"nonce", "one-time"}, {"allow", true}}));
        DestroyWindow(target);
    }
    const Json metrics = Json::parse(R"({"live":{"state":"generating","tok_s":10},"hardware":{"gpu_power":200,"ram_used":123},"tiers":{"now":{"ram_gb":42}}})");
    const Json models = Json::parse(R"({"models":[{"model":"DeepSeek","file":"private-path","running":true}],"gpus":[{"index":0,"name":"GPU"}]})");
    const Json overview = maya_mobile::MobileOverview(
        Json{{"model_label", "DeepSeek"}, {"api_key", "not-for-mobile"}, {"max_context", 272000}}, metrics, models,
        Json{{"totals", {{"read", 20}}}}, Json{{"usd", 2.5}}, true, "today");
    assert(overview["context"] == 272000 && overview["models"][0]["running"] == true && overview["gpus"][0]["power_w"] == 200);
    assert(overview["memory"]["used_bytes"] == 123 && overview["memory"]["expert_ram_gb"] == 42);
    assert(overview.dump().find("not-for-mobile") == std::string::npos && overview.dump().find("private-path") == std::string::npos);
    assert(maya_mobile::MobileReasoningAllowed("high", {"none", "high"}));
    assert(!maya_mobile::MobileReasoningAllowed("invalid", {"none", "high"}));
    const Json run = {{"run", uint64_t(7)}};
    assert(maya_mobile::MobileFileNameValid("notes.md"));
    assert(maya_mobile::MobileFileNameValid("report.pdf"));
    assert(!maya_mobile::MobileFileNameValid("../secret"));
    assert(!maya_mobile::MobileFileNameValid("CON.txt"));
    assert(!maya_mobile::MobileFileNameValid("LPT9.txt"));
    assert(!maya_mobile::MobileFileNameValid("name."));
    assert(!maya_mobile::MobileFileNameValid("C:\\path"));
    assert(maya_mobile::MobileInterventionReady(true, true, 7, run, "run", false));
    assert(!maya_mobile::MobileInterventionReady(false, true, 7, run, "run", false));
    assert(!maya_mobile::MobileInterventionReady(true, false, 7, run, "run", false));
    assert(!maya_mobile::MobileInterventionReady(true, true, 8, run, "run", false));
    assert(!maya_mobile::MobileInterventionReady(true, true, 7, run, "run", true));
    assert(!maya_mobile::MobileRunMatches(Json{{"run", "7"}}, "run", true, 7));
    const std::string longText = std::string(24000, 'a') + "\xf0\x9f\x8c\x8d" + std::string(25000, 'b');
    const std::string thought(27000, 'r');
    const auto preview = maya_mobile::MobileTextPreview(longText, thought, true);
    assert(preview["text_size"] == longText.size() && preview.contains("text_tail"));
    assert(maya_mobile::TextBoundary(longText, 24002) == 24000);
    Json range = {{"text_size", longText.size()}, {"reasoning_size", thought.size()}, {"text_offset", 0}, {"reasoning_offset", 0}};
    const auto firstPage = maya_mobile::MobileTextPage(longText, thought, range);
    std::string fullText = firstPage["text"], fullReasoning = firstPage["reasoning"];
    range["text_offset"] = firstPage["text_offset"]; range["reasoning_offset"] = firstPage["reasoning_offset"];
    range["revision"] = firstPage["revision"];
    const auto secondPage = maya_mobile::MobileTextPage(longText + " appended", thought, range);
    range["text_offset"] = secondPage["text_offset"]; range["reasoning_offset"] = secondPage["reasoning_offset"];
    fullText += secondPage["text"].get<std::string>(); fullReasoning += secondPage["reasoning"].get<std::string>();
    auto page = secondPage;
    while (page["text_offset"].get<size_t>() < longText.size() || page["reasoning_offset"].get<size_t>() < thought.size())
    {
        range["text_offset"] = page["text_offset"]; range["reasoning_offset"] = page["reasoning_offset"];
        page = maya_mobile::MobileTextPage(longText + " appended", thought, range);
        assert(!page.contains("error"));
        fullText += page["text"].get<std::string>(); fullReasoning += page["reasoning"].get<std::string>();
    }
    assert(fullText == longText && fullReasoning == thought);
    range["text_offset"] = firstPage["text_offset"]; range["reasoning_offset"] = firstPage["reasoning_offset"];
    auto changed = longText; changed[0] = 'z';
    assert(maya_mobile::MobileTextPage(changed, thought, range).contains("error"));
    range["text_offset"] = 24001;
    assert(maya_mobile::MobileTextPage(longText, thought, range).contains("error"));
    Json cursor = {{"text_offset", 0}, {"reasoning_offset", 0}};
    std::string streamedText, streamedThought;
    for (int i = 0; i < 30; ++i)
    {
        const auto frame = maya_mobile::MobileStreamDelta(longText, thought, cursor, true);
        assert(!frame.contains("error"));
        streamedText += frame["text"].get<std::string>();
        streamedThought += frame["reasoning"].get<std::string>();
        cursor["text_offset"] = frame["text_offset"]; cursor["reasoning_offset"] = frame["reasoning_offset"];
        if (frame["done"].get<bool>()) break;
    }
    assert(streamedText == longText && streamedThought == thought);
    assert(maya_mobile::MobileStreamDelta("", "", Json{{"text_offset", 1}, {"reasoning_offset", 0}}, false).contains("error"));
    assert(maya_mobile::MobileStreamDelta(longText, thought, Json{{"text_offset", 24001}, {"reasoning_offset", 0}}, false).contains("error"));
    std::atomic_bool cancel{false};
    const auto transcript = maya_voice::Transcribe(argv[2], argv[2], pcm, cancel);
    assert(transcript.error.empty() && transcript.text == "Fixture transcription");
    std::wcout << L"Plugin, " << catalog.size() << L" skill, public schema and audio validation fixtures passed.\n";
}
