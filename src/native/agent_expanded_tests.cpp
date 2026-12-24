#include "maya_agent_huggingface.h"
#include "agent_semantic.h"
#include "agent_audio.h"
#include "maya_agent_local.h"
#include "maya_agent_outlook.h"
#include "maya_agent_services.h"
#include "maya_agent_desktop.h"
#include "maya_agent_catalog.h"
#include <cassert>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iostream>

template <typename F> static bool Rejects(F operation)
{
    try { operation(); return false; }
    catch (const std::exception &) { return true; }
}

int main(int argc, char **argv)
{
    namespace hf = maya_agent_huggingface;
    namespace local = maya_agent_local;
    namespace svc = maya_agent_services;
    using maya_agent_catalog::Kind;
    if (argc == 3 && std::string(argv[1]) == "--live-public")
    {
        try {
            const auto root = std::filesystem::absolute(argv[2]);
            if (!std::filesystem::create_directory(root)) throw std::runtime_error("Live fixture directory already exists.");
            std::atomic<HINTERNET> active{nullptr};
            const std::atomic_bool cancelled{false};
            const auto weather = MayaAgentOpenMeteoForecast("Timisoara, Romania", 2, active, cancelled);
            if (weather.find("Timi") == std::string::npos) throw std::runtime_error("Timisoara weather was not resolved.");
            std::cout << weather << '\n';
            const auto card = hf::Execute("huggingface_model_card", Json{{"repository","google-bert/bert-base-uncased"}}, "", active, cancelled);
            if (card.text.size() < 100) throw std::runtime_error("Public model card was empty.");
            std::cout << "Public model card: " << card.text.size() << " characters\n";
            const auto downloaded = hf::Execute("huggingface_file_download",
                Json{{"repository","google-bert/bert-base-uncased"},{"repo_type","model"},{"path","config.json"},
                     {"destination","config.json"}}, Utf8(root.native()), active, cancelled);
            if (std::filesystem::file_size(root / "config.json") == 0) throw std::runtime_error("Public download was empty.");
            std::cout << downloaded.text << '\n';
            const auto papers = hf::Execute("huggingface_papers_search", Json{{"query","attention"}}, "", active, cancelled);
            if (papers.text.size() < 50) throw std::runtime_error("Public paper search was empty.");
            std::cout << "Public paper search: " << papers.text.size() << " characters\n";
            return 0;
        } catch (const std::exception &error) {
            std::cerr << "Public integration failed: " << error.what() << '\n'; return 1;
        }
    }
    assert(argc == 2);
    const std::filesystem::path root = std::filesystem::absolute(argv[1]);
    std::filesystem::create_directories(root);
    {
        const auto vector = maya_agent_semantic::Vector(Json{{"data", {{{"embedding", {1.0, 0.0}}}}}});
        assert(vector.size() == 2 && maya_agent_semantic::Similarity(vector, {1, 0}) == 1.0);
        assert(maya_agent_semantic::Similarity(vector, {0, 1}) == 0.0);
        bool invalid = false;
        try { (void)maya_agent_semantic::Similarity(vector, {0, 0}); } catch (const std::exception &) { invalid = true; }
        assert(invalid);
        const auto key = maya_agent_semantic::Key("fixture identity");
        const Json index = Json::array({Json{{"path", "fixture.txt"}, {"text", "sample"}, {"vector", {1.0, 0.0}}}});
        maya_agent_semantic::SaveIndex(key, index, root);
        assert(maya_agent_semantic::LoadIndex(key, root) == index);
        const auto wav = maya_voice::Wav({1, -2, 3});
        const auto path = root / L"fixture-voice.wav";
        assert(!std::filesystem::exists(path));
        std::ofstream out(path, std::ios::binary);
        out.write(reinterpret_cast<const char *>(wav.data()), wav.size()); out.close();
        const auto samples = maya_agent_audio::ReadPcmWave(path);
        assert(samples.size() == 3 && samples[1] == -2);
    }
    assert(hf::ToolSchemas().size() == 11 && local::ToolSchemas().size() == 8 && svc::ToolSchemas().size() == 6);
    namespace outlook = maya_agent_outlook;
    assert(outlook::ToolSchemas().size() == 6);
    for (const auto &schema : outlook::ToolSchemas()) {
        const auto name = schema.at("function").at("name").get<std::string>();
        maya_agent_catalog::Registry registry;
        std::string failure;
        assert(outlook::IsTool(name) && registry.AddOpenAi(schema, Kind::outlook, "outlook", {}, &failure));
        assert(maya_agent_catalog::RequiresPerCallApproval(Kind::outlook, name));
    }
    assert(outlook::ArgumentsValid("outlook_mail_list", Json{{"limit", 5}}));
    assert(!outlook::ArgumentsValid("outlook_mail_list", Json{{"limit", 26}}));
    assert(outlook::ArgumentsValid("outlook_mail_send", Json{{"to","test@example.org"},{"subject","Test"},{"body","Hello"}}));
    assert(!outlook::ArgumentsValid("outlook_mail_send", Json{{"to","test@example.org\r\nBcc: other"},{"subject","Test"},{"body","Hello"}}));
    assert(outlook::ArgumentsValid("outlook_calendar_create", Json{{"subject","Test"},{"start","2030-01-02T10:00"},{"end","2030-01-02T11:00"}}));
    assert(!outlook::ArgumentsValid("outlook_calendar_create", Json{{"subject","Test"},{"start","2030-02-30T10:00"},{"end","2030-03-01T11:00"}}));
    assert(!outlook::ArgumentsValid("outlook_calendar_create", Json{{"subject","Test"},{"start","2030-01-02T11:00"},{"end","2030-01-02T10:00"}}));
    for (const auto &schema : hf::ToolSchemas()) {
        const auto name = schema.at("function").at("name").get<std::string>();
        assert(hf::IsTool(name));
        maya_agent_catalog::Registry catalog;
        std::string failure;
        assert(catalog.AddOpenAi(schema, Kind::catalog, "huggingface", {}, &failure));
    }
    assert(hf::RepositoryId("google-bert/bert-base-uncased"));
    assert(hf::AbsoluteHubLocation("/api/resolve-cache/example", L"huggingface.co") ==
           "https://huggingface.co/api/resolve-cache/example");
    assert(Rejects([] { hf::AbsoluteHubLocation("//evil.example/file", L"huggingface.co"); }));
    assert(hf::ParseStorageUrl("https://huggingface.co/test", true).host == L"huggingface.co");
    assert(Rejects([] { hf::ParseStorageUrl("https://huggingface.co.evil.example/test", true); }));
    assert(Rejects([] { hf::ParseStorageUrl("http://huggingface.co/test", false); }));
    assert(Rejects([] { hf::ParseStorageUrl("https://user:pass@huggingface.co/test", false); }));
    {
        std::ofstream fixture(root / "hash-input.txt", std::ios::binary);
        fixture << "abc";
    }
    {
        hf::UploadFile file(root / "hash-input.txt");
        const std::atomic_bool cancelled{false};
        assert(file.Sha256(cancelled) == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    }
    assert(!hf::RepositoryId("../escape") && !hf::RepoPath("a/../secret") && !hf::RepoPath("/absolute"));
    hf::ValidateArguments("huggingface_file_read", Json{{"repository","org/model"},{"repo_type","model"},{"path","config.json"}});
    assert(Rejects([] { hf::ValidateArguments("huggingface_file_read", Json{{"repository","org/model"},{"repo_type","model"},{"path","../secret"}}); }));
    assert(Rejects([] { hf::ValidateArguments("huggingface_space_action", Json{{"account","@public"},{"repository","org/space"},{"action","restart"}}); }));
    assert(Rejects([] { hf::ValidateArguments("huggingface_space_action", Json{{"account","account"},{"repository","org/space"},{"action","delete"}}); }));
    assert(Rejects([] { hf::ValidateArguments("huggingface_repo_create", Json{{"account","account"},{"repository","org/space"},{"repo_type","space"},{"private",true}}); }));
    assert(maya_agent_catalog::RequiresPerCallApproval(Kind::catalog, "huggingface_space_action"));
    assert(maya_agent_catalog::RequiresPerCallApproval(Kind::catalog, "adguard_rule_add"));
    assert(maya_agent_catalog::RequiresPerCallApproval(Kind::desktop, "desktop_screenshot"));
    assert(!maya_agent_catalog::RequiresPerCallApproval(Kind::local, "local_clock"));
    assert(maya_agent_catalog::RequiresPerCallApproval(Kind::local, "memory_set"));
    assert(svc::ParseAddress("http://192.168.1.1:3000").port == 3000);
    assert(svc::ParseAddress("https://127.0.0.1").secure);
    assert(Rejects([] { svc::ParseAddress("http://8.8.8.8"); }));
    assert(Rejects([] { svc::ParseAddress("http://localhost:3000"); }));
    assert(Rejects([] { svc::ParseAddress("http://user:pass@192.168.1.1"); }));
    assert(Rejects([] { svc::ParseAddress("http://192.168.1.1/path"); }));
    svc::Validate("adguard_rule_add", Json{{"rule","||example.com^"}});
    assert(Rejects([] { svc::Validate("adguard_rule_add", Json{{"rule","one\ntwo"}}); }));
    svc::Validate("adguard_filter_add", Json{{"url","https://example.org/filter.txt"},{"name","Example"},{"whitelist",false}});
    svc::Validate("adguard_filter_set_enabled", Json{{"url","https://example.org/filter.txt"},{"enabled",false},{"whitelist",true}});
    assert(Rejects([] { svc::Validate("adguard_filter_add", Json{{"url","file:///etc/hosts"},{"name","Bad"},{"whitelist",false}}); }));
    assert(Rejects([] { svc::Validate("adguard_filter_set_enabled", Json{{"url","https://127.0.0.1/list"},{"enabled",true},{"whitelist",false}}); }));
    assert(maya_agent_desktop::ArgumentsValid("desktop_screenshot", Json::object()));
    assert(!maya_agent_desktop::ArgumentsValid("desktop_screenshot", Json{{"extra",1}}));
    const DWORD pixels[4] = {0xff0000ff, 0xff00ff00, 0xffff0000, 0xffffffff};
    HBITMAP bitmap = CreateBitmap(2, 2, 1, 32, pixels);
    assert(bitmap);
    const auto png = maya_agent_desktop::BitmapPng(bitmap);
    DeleteObject(bitmap);
    assert(maya_agent_images::ImageExtension(png) == "png");
    assert(local::Execute("local_clock", Json::object(), nullptr, root).find("unix_seconds") != std::string::npos);
    local::Execute("memory_set", Json{{"key","city"},{"value","Timisoara"}}, nullptr, root);
    local::Execute("memory_set", Json{{"key","units"},{"value","Celsius"}}, nullptr, root);
    assert(local::Execute("memory_get", Json{{"key","city"}}, nullptr, root).find("Timisoara") != std::string::npos);
    std::ifstream encrypted(root / "preferences.dat", std::ios::binary);
    const std::string bytes((std::istreambuf_iterator<char>(encrypted)), {});
    encrypted.close();
    assert(bytes.find("Timisoara") == std::string::npos);
    Json messages = Json::array({Json{{"role","system"},{"content","policy"}}});
    local::AppendMemoryContext(messages, root);
    assert(messages.size() == 1 && messages[0]["content"].get<std::string>().find("policy") == 0 &&
           messages[0]["content"].get<std::string>().find("Timisoara") != std::string::npos);
    const auto memoryPolicy = messages;
    local::AppendMemoryContext(messages, root);
    assert(messages == memoryPolicy);
    assert(Rejects([&] { local::Execute("memory_set", Json{{"key","token"},{"value","api_key=secret"}}, nullptr, root); }));
    const auto reminder = local::Execute("reminder_create", Json{{"message","Fixture reminder"},{"delay_seconds",3600}}, nullptr, root);
    const auto list = Json::parse(local::Execute("calendar_list", Json::object(), nullptr, root));
    const auto id = list.at("reminders").at(0).at("id").get<std::string>();
    assert(reminder.find(id) != std::string::npos);
    local::Execute("reminder_cancel", Json{{"id",id}}, nullptr, root);
    local::Execute("calendar_create", Json{{"title","Fixture event"},{"start",static_cast<int64_t>(std::time(nullptr))+7200}}, nullptr, root);
    const auto after = Json::parse(local::Execute("calendar_list", Json::object(), nullptr, root));
    assert(after.at("reminders").at(0).at("state") == "cancelled" && after.at("events").size() == 1);
    assert(local::NextRecurringDue(1000, 1000, 60) == 1060);
    assert(local::NextRecurringDue(1000, 1181, 60) == 1240);
    assert(local::NextRecurringDue(1000, 1181, 0) == 0);
    assert(Rejects([&] { local::Validate("reminder_create", Json{{"message","Test"},{"delay_seconds",1},{"repeat_seconds",59}}); }));
    local::Execute("reminder_create", Json{{"message","Weekly"},{"delay_seconds",3600},{"repeat_seconds",604800}}, nullptr, root);
    const auto recurring = Json::parse(local::Execute("calendar_list", Json::object(), nullptr, root));
    assert(recurring.at("reminders").back().at("repeat_seconds") == 604800);
    std::cout << "Expanded tool fixtures passed: schemas, permissions, path validation, PNG encoding, DPAPI, memory and calendar.\n";
}
