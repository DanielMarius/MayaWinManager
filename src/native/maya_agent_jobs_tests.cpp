#include <winsock2.h>
#include "maya_agent_jobs.h"
#include "maya_agent_catalog.h"
#include <thread>
#include <iostream>

static void Check(bool ok, const char *why) { if (!ok) throw std::runtime_error(why); }
template<class F> void Reject(F f, const char *why) {
    try { f(); } catch (const std::exception &) { return; }
    throw std::runtime_error(why);
}
int wmain(int argc, wchar_t **argv)
{
    try {
        using namespace maya_agent_jobs;
        Check(argc == 2, "fresh fixture path required");
        const fs::path root(argv[1]);
        const auto workspace = Utf8(root.wstring());
        const auto legacy = root / L"legacy-store", destination = root / L"new-store";
        Check(fs::create_directory(legacy) && fs::create_directory(destination), "fresh migration fixtures");
        const Json initial{{"memory", {{"units", "Celsius"}}}, {"events", Json::array()}, {"reminders", Json::array()}};
        maya_agent_local::Save(legacy, initial);
        maya_agent_local::MigrateAgentStore(legacy, destination);
        Check(maya_agent_local::Load(destination) == initial, "encrypted store copied and readable");
        Check(fs::exists(destination / L".local-store-migrated-v1"), "migration recorded");
        auto changed = initial; changed["memory"]["units"] = "Fahrenheit";
        maya_agent_local::Save(destination, changed);
        maya_agent_local::MigrateAgentStore(legacy, destination);
        Check(maya_agent_local::Load(destination) == changed && maya_agent_local::Load(legacy) == initial,
              "migration preserves both newer and legacy stores");
        HANDLE file = CreateFileW((root / L"log.txt").c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
        Check(file != INVALID_HANDLE_VALUE, "fixture file");
        const std::string text = "The scheduled job observed this line.\n"; DWORD n = 0;
        const bool ok = WriteFile(file, text.data(), static_cast<DWORD>(text.size()), &n, nullptr) && n == text.size();
        CloseHandle(file); Check(ok, "write fixture");
        maya_agent_catalog::Registry registry;
        Check(registry.AddOpenAi(Schema(), maya_agent_catalog::Kind::local), "schema");
        Check(maya_agent_catalog::RequiresApprovalForAccess(maya_agent_catalog::Kind::local, "scheduled_task", "normal"), "approval");
        Reject([] { Validate(Json{{"action","schedule"},{"steps",Json::array({Json{{"operation","shell"},{"path","log.txt"}}})}}); }, "shell rejection");
        Reject([] { Validate(Json{{"action","schedule"},{"steps",Json::array({Json{{"operation","read"},{"path","../secret"}}})}}); }, "traversal");
        Reject([] { Validate(Json{{"action","schedule"},{"steps",Json::array({Json{{"operation","search"},{"path",""},{"query",std::string("ab\0cd",5)}}})}}); }, "null query");
        const auto scheduled = Json::parse(Execute(Json{{"action","schedule"},{"steps",Json::array({
            Json{{"operation","read"},{"path","log.txt"}}, Json{{"operation","tail"},{"path","log.txt"},{"lines",1}}
        })}}, workspace, root));
        const auto id = scheduled.at("id").get<std::string>();
        Poll(root, "different-workspace");
        Check(Json::parse(Execute(Json{{"action","result"},{"id",id}}, workspace, root)).at("state") == "pending", "workspace boundary");
        Json result;
        for (int i = 0; i < 50; ++i) {
            Poll(root, workspace);
            result = Json::parse(Execute(Json{{"action","result"},{"id",id}}, workspace, root));
            if (result.at("state") != "pending" && result.at("state") != "running") break;
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        }
        Check(result.at("state") == "completed" && result.at("result").get<std::string>().find("observed this line") != std::string::npos, "completed read");
        Reject([&] { Validate(Json{{"action","annotate"},{"id",id},{"note",std::string(1025,'x')}}); }, "note limit");
        Execute(Json{{"action","annotate"},{"id",id},{"note","Reviewed"}}, workspace, root);
        const auto annotated = Json::parse(Execute(Json{{"action","result"},{"id",id}}, workspace, root));
        Check(annotated.at("state") == "completed" && annotated.at("notes").size() == 1, "runner state preserved");
        Check(Json::parse(Execute(Json{{"action","list"}}, Utf8(root.parent_path().wstring()), root)).empty(), "job isolation");
        const auto delayed = Json::parse(Execute(Json{{"action","schedule"},{"delay_seconds",3600},{"repeat_seconds",60},
            {"steps",Json::array({Json{{"operation","read"},{"path","log.txt"}}})}}, workspace, root));
        const auto cancel = delayed.at("id").get<std::string>();
        Execute(Json{{"action","cancel"},{"id",cancel}}, workspace, root);
        Check(Json::parse(Execute(Json{{"action","result"},{"id",cancel}}, workspace, root)).at("state") == "cancelled", "cancel");
        Check(Json::parse(Execute(Json{{"action","list"}}, workspace, root)).size() == 2, "list");
        Execute(Json{{"action","forget"},{"id",id}}, workspace, root);
        Check(Json::parse(Execute(Json{{"action","list"}}, workspace, root)).size() == 1, "forget");
        std::cout << "Durable read-only jobs, boundaries, cancellation and result passed.\n";
        return 0;
    } catch (const std::exception &e) { std::cerr << e.what() << "\n"; return 1; }
}
