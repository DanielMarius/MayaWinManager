#pragma once
#include "maya_agent_local.h"
#include <future>
#include <chrono>

namespace maya_agent_jobs
{
namespace fs = std::filesystem;
inline bool IsTool(const std::string &name) { return name == "scheduled_task"; }
inline Json Schema()
{
    const Json step{{"type","object"},{"properties", {
        {"operation", {{"type","string"},{"enum",Json::array({"read","tail","search"})}}},
        {"path", {{"type","string"},{"maxLength",512}}},
        {"query", {{"type","string"},{"maxLength",256}}},
        {"lines", {{"type","integer"},{"minimum",1},{"maximum",200}}}}},
        {"required",Json::array({"operation","path"})},{"additionalProperties",false}};
    return Json{{"type","function"},{"function",{
        {"name","scheduled_task"},
        {"description","Schedule durable, read-only workspace jobs. Steps read, tail or search selected workspace files. Jobs run while Manager is open; results survive restarts. Annotate results with a bounded note; the runner controls actual state. Changes require approval."},
        {"parameters",{{"type","object"},{"properties",{
            {"action",{{"type","string"},{"enum",Json::array({"schedule","list","result","cancel","forget","annotate"})}}},
            {"id",{{"type","string"},{"maxLength",64}}},
            {"note",{{"type","string"},{"minLength",1},{"maxLength",1024}}},
            {"delay_seconds",{{"type","integer"},{"minimum",0},{"maximum",31536000}}},
            {"repeat_seconds",{{"type","integer"},{"minimum",60},{"maximum",31536000}}},
            {"steps",{{"type","array"},{"minItems",1},{"maxItems",5},{"items",step}}}}},
            {"required",Json::array({"action"})},{"additionalProperties",false}}}}}};
}
inline void Validate(const Json &args)
{
    if (!args.is_object() || !args.contains("action") || !args["action"].is_string())
        throw std::runtime_error("Choose schedule, list, result or cancel.");
    const auto action = args["action"].get<std::string>();
    if (action == "list" && args.size() == 1) return;
    if (action == "annotate" && args.size() == 3 && args.contains("id") && args["id"].is_string() &&
        maya_agent_local::SafeKey(args["id"].get<std::string>()) && args.contains("note") && args["note"].is_string()) {
        const auto note = args["note"].get<std::string>();
        if (!note.empty() && note.size() <= 1024 && note.find('\0') == std::string::npos) return;
        throw std::runtime_error("Provide a note of 1 to 1024 bytes.");
    }
    if ((action == "result" || action == "cancel" || action == "forget") && args.size() == 2 && args.contains("id") &&
        args["id"].is_string() && maya_agent_local::SafeKey(args["id"].get<std::string>())) return;
    if (action != "schedule" || args.size() > 4 || !args.contains("steps") ||
        !args["steps"].is_array() || args["steps"].empty() || args["steps"].size() > 5)
        throw std::runtime_error("Provide one to five read-only steps or a valid job ID.");
    for (auto it = args.begin(); it != args.end(); ++it) {
        if (it.key() == "action" || it.key() == "steps") continue;
        if ((it.key() != "delay_seconds" && it.key() != "repeat_seconds") || !it.value().is_number_integer() ||
            it.value().get<int64_t>() < (it.key() == "repeat_seconds" ? 60 : 0) || it.value().get<int64_t>() > 31536000)
            throw std::runtime_error("Invalid job timing or parameter.");
    }
    for (const auto &step : args["steps"]) {
        if (!step.is_object() || step.size() < 2 || step.size() > 3 || !step.contains("operation") ||
            !step["operation"].is_string() || !step.contains("path") || !step["path"].is_string())
            throw std::runtime_error("Each step needs an operation and a relative path.");
        const auto op = step["operation"].get<std::string>(), path = step["path"].get<std::string>();
        if (op != "read" && op != "tail" && op != "search") throw std::runtime_error("Only read, tail and search are allowed.");
        if (!maya_agent_workspace::SafeRelativePath(path, op == "search")) throw std::runtime_error("Invalid job path.");
        if (op == "search") {
            if (step.size() != 3 || !step.contains("query") || !step["query"].is_string() ||
                step["query"].get_ref<const std::string &>().size() < 2 ||
                step["query"].get_ref<const std::string &>().size() > 256 ||
                step["query"].get_ref<const std::string &>().find('\0') != std::string::npos)
                throw std::runtime_error("Search requires a bounded query.");
        } else if (step.size() == 3 && (op != "tail" || !step.contains("lines") ||
                   !step["lines"].is_number_integer() || step["lines"] < 1 || step["lines"] > 200))
            throw std::runtime_error("Unexpected step parameters.");
    }
}
inline Json Load(const fs::path &directory)
{
    auto doc = maya_agent_local::Load(directory);
    if (!doc.contains("jobs")) doc["jobs"] = Json::array();
    if (!doc["jobs"].is_array() || doc["jobs"].size() > 20) throw std::runtime_error("Invalid job store.");
    return doc;
}
inline std::string Execute(const Json &args, const std::string &workspace, const fs::path &directory)
{
    Validate(args);
    const auto action = args.at("action").get<std::string>();
    if (action == "schedule") (void)maya_agent_workspace::CanonicalWorkspaceRoot(workspace);
    std::lock_guard<std::mutex> lock(maya_agent_local::storeMutex);
    auto doc = Load(directory); auto &jobs = doc["jobs"];
    if (action == "list") {
        Json list = Json::array();
        for (const auto &job : jobs) {
            if (job.value("workspace",std::string()) != workspace) continue;
            auto item = job; item.erase("result"); item.erase("workspace"); list.push_back(item);
        }
        return list.dump();
    }
    if (action == "schedule") {
        if (jobs.size() >= 20) throw std::runtime_error("The job queue is full.");
        const auto id = maya_agent_local::Id();
        const auto now = static_cast<int64_t>(std::time(nullptr));
        jobs.push_back(Json{{"id",id},{"state","pending"},{"workspace",workspace},{"steps",args.at("steps")},
            {"due",now + args.value("delay_seconds",int64_t(0))},{"repeat_seconds",args.value("repeat_seconds",int64_t(0))}});
        maya_agent_local::Save(directory, doc);
        return Json{{"id",id},{"state","pending"}}.dump();
    }
    const auto id = args.at("id").get<std::string>();
    for (auto &job : jobs) if (job.value("id",std::string()) == id && job.value("workspace",std::string()) == workspace) {
        if (action == "annotate") {
            if (!job.contains("notes")) job["notes"] = Json::array();
            if (!job["notes"].is_array() || job["notes"].size() >= 8) throw std::runtime_error("This job already has the maximum number of notes.");
            job["notes"].push_back(Json{{"time",static_cast<int64_t>(std::time(nullptr))},{"note",args.at("note")}});
            maya_agent_local::Save(directory, doc);
            return "Note added to the job. Runner state was unchanged.";
        }
        if (action == "result") {
            auto result = job; result.erase("workspace"); return result.dump();
        }
        if (action == "forget") {
            const auto state = job.value("state", std::string());
            if (state != "completed" && state != "failed" && state != "cancelled")
                throw std::runtime_error("Cancel the job before forgetting it.");
            jobs.erase(std::remove_if(jobs.begin(), jobs.end(), [&](const Json &entry) {
                return entry.value("id", std::string()) == id;
            }), jobs.end());
            maya_agent_local::Save(directory, doc);
            return "Finished job removed from the queue.";
        }
        job["state"] = "cancelled"; maya_agent_local::Save(directory, doc);
        return "Job cancelled. An already-running read may finish without publishing its result.";
    }
    throw std::runtime_error("Job ID not found.");
}
inline std::string Run(const std::string &workspace, const Json &steps)
{
    const auto root = maya_agent_workspace::CanonicalWorkspaceRoot(workspace);
    std::string output;
    for (const auto &step : steps) {
        const auto op = step.at("operation").get<std::string>();
        Json params{{"path",step.at("path")}};
        if (op == "search") params["query"] = step.at("query");
        if (op == "tail" && step.contains("lines")) params["lines"] = step.at("lines");
        const auto tool = op == "read" ? "workspace_read" : op == "tail" ? "workspace_tail" : "workspace_search";
        auto text = maya_agent_workspace::ExecuteTool(tool, params, Utf8(root.wstring()));
        if (text.size() > 3000) text.resize(3000);
        text = Json::parse(Json(text).dump(-1, ' ', false, Json::error_handler_t::replace)).get<std::string>();
        output += op + " " + step.at("path").get<std::string>() + "\n" + text + "\n";
    }
    return output;
}
struct Runner {
    std::future<std::string> future;
    std::string id;
    HANDLE ownership = nullptr;
    void Release() { if (ownership) { ReleaseMutex(ownership); CloseHandle(ownership); ownership = nullptr; } }
};
inline Runner &Current() { static Runner runner; return runner; }
// Called by the Manager timer only. At most one bounded read-only job runs at a time.
inline void Poll(const fs::path &directory, const std::string &currentWorkspace)
{
    auto &runner = Current();
    if (GetFileAttributesW((directory / L"preferences.dat").c_str()) == INVALID_FILE_ATTRIBUTES) return;
    if (!runner.ownership) {
        HANDLE h = CreateMutexW(nullptr, FALSE, L"Local\\MayaWinManager.AgentJobs");
        if (!h) return;
        const DWORD wait = WaitForSingleObject(h, 0);
        if (wait != WAIT_OBJECT_0 && wait != WAIT_ABANDONED) { CloseHandle(h); return; }
        runner.ownership = h;
    }
    struct ReleaseIdle {
        Runner &runner;
        ~ReleaseIdle() { if (!runner.future.valid()) runner.Release(); }
    } releaseIdle{runner};
    std::lock_guard<std::mutex> lock(maya_agent_local::storeMutex);
    auto doc = Load(directory); auto &jobs = doc["jobs"]; bool changed = false;
    const auto now = static_cast<int64_t>(std::time(nullptr));
    if (runner.future.valid()) {
        if (runner.future.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return;
        std::string output; bool success = true;
        try { output = runner.future.get(); } catch (const std::exception &e) { output = e.what(); success = false; }
        for (auto &job : jobs) if (job.value("id",std::string()) == runner.id && job.value("state",std::string()) == "running") {
            job["result"] = output; job["last_finished"] = now; job["last_success"] = success;
            const auto next = maya_agent_local::NextRecurringDue(job.value("due",int64_t(0)), now, job.value("repeat_seconds",int64_t(0)));
            if (next) { job["due"] = next; job["state"] = "pending"; }
            else job["state"] = success ? "completed" : "failed";
            changed = true; break;
        }
        runner.id.clear();
        if (changed) maya_agent_local::Save(directory, doc);
        runner.Release();
        return;
    }
    // A previous Manager instance may have exited during a read. Read-only steps can be retried.
    for (auto &job : jobs) if (job.value("state",std::string()) == "running") { job["state"] = "pending"; changed = true; }
    for (auto &job : jobs) if (job.value("state",std::string()) == "pending" && job.value("due",int64_t(0)) <= now) {
        const auto workspace = job.at("workspace").get<std::string>();
        const auto steps = job.at("steps");
        // A changed workspace requires selecting the original folder again.
        if (currentWorkspace.empty() || workspace != currentWorkspace) continue;
        Validate(Json{{"action","schedule"},{"steps",steps}});
        job["state"] = "running"; changed = true;
        maya_agent_local::Save(directory, doc); changed = false;
        runner.id = job.at("id").get<std::string>();
        try { runner.future = std::async(std::launch::async, [workspace, steps] { return Run(workspace, steps); }); }
        catch (...) { job["state"] = "pending"; maya_agent_local::Save(directory, doc); runner.Release(); throw; }
        break;
    }
    if (changed) maya_agent_local::Save(directory, doc);
}
} // namespace maya_agent_jobs
