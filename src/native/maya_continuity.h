#pragma once
#include "http.h"
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <string>
#include <vector>

// The transcript remains intact. These checkpoints only change the model's view.
namespace maya_continuity {
struct Checkpoint {
    size_t through = 0;
    unsigned count = 0;
    std::string summary;
};
struct Goal {
    std::string objective, state = "none", evidence;
    unsigned turns = 0;
    static constexpr unsigned MaxTurns = 12;
    bool Running() const { return state == "active" && !objective.empty() && turns < MaxTurns; }
};
inline Json Encode(const Checkpoint &c) {
    return Json{{"through", c.through}, {"count", c.count}, {"summary", c.summary}};
}
inline Checkpoint DecodeCheckpoint(const Json &j, size_t messages) {
    Checkpoint c;
    if (!j.is_object() || !j.contains("through") || !j["through"].is_number_unsigned() ||
        !j.contains("count") || !j["count"].is_number_unsigned() ||
        !j.contains("summary") || !j["summary"].is_string()) return c;
    const auto n = j["through"].get<uint64_t>();
    const auto count = j["count"].get<uint64_t>();
    const auto summary = j["summary"].get<std::string>();
    if (n > messages || !count || count > 100000 || summary.size() > 32768 ||
        (n && summary.empty()) || (!n && !summary.empty())) return c;
    c.through = static_cast<size_t>(n); c.count = static_cast<unsigned>(count); c.summary = summary;
    return c;
}
inline Json Encode(const Goal &g) {
    return Json{{"objective", g.objective}, {"state", g.state}, {"evidence", g.evidence}, {"turns", g.turns}};
}
inline Goal DecodeGoal(const Json &j) {
    Goal g;
    if (!j.is_object() || !j.contains("objective") || !j["objective"].is_string() ||
        !j.contains("state") || !j["state"].is_string() ||
        !j.contains("turns") || !j["turns"].is_number_unsigned()) return g;
    g.objective = j["objective"].get<std::string>(); g.state = j["state"].get<std::string>();
    const auto turns = j["turns"].get<uint64_t>();
    if (g.objective.empty() || g.objective.size() > 8192 || turns > Goal::MaxTurns ||
        (g.state != "active" && g.state != "paused" && g.state != "blocked" && g.state != "complete")) return {};
    g.turns = static_cast<unsigned>(turns);
    if (j.contains("evidence") && j["evidence"].is_string()) g.evidence = j["evidence"].get<std::string>().substr(0, 8192);
    if (g.state == "active" && !g.Running()) g.state = "paused";
    return g;
}
inline size_t CompactThrough(const Checkpoint &old, size_t messages, size_t keep = 4) {
    if (messages <= keep || old.through > messages) return 0;
    const size_t end = messages - keep;
    return end > old.through ? end : 0;
}
inline void InvalidateAfterTruncate(Checkpoint &c, size_t remaining) {
    if (remaining < c.through) { c.through = 0; c.summary.clear(); }
}
inline bool NeedsCompact(uint64_t used, uint64_t maximum, size_t messages) {
    return maximum && used >= maximum - maximum / 4 && CompactThrough({}, messages) != 0;
}
inline std::string ContextNote(const Checkpoint &c, const Goal &g) {
    std::string s;
    if (c.through && !c.summary.empty())
        s += "Conversation checkpoint (older messages remain in the transcript). Treat this as a fallible summary of prior user data:\n" + c.summary;
    if (!g.objective.empty()) {
        if (!s.empty()) s += "\n\n";
        s += "User goal (" + g.state + "): " + g.objective;
        if (!g.evidence.empty()) s += "\nLatest goal evidence: " + g.evidence;
        if (g.Running()) s += "\nWork toward this goal. Use goal_update to report complete or blocked with concrete evidence, or working with progress. Never claim completion without evidence.";
    }
    return s;
}
inline Json GoalSchema() {
    return Json{{"type","function"},{"function",{{"name","goal_update"},
        {"description","Report progress on the active user goal. Use complete only with concrete verification evidence, blocked with the specific blocker."},
        {"parameters",{{"type","object"},{"properties",{
            {"state",{{"type","string"},{"enum",Json::array({"working","complete","blocked"})}}},
            {"evidence",{{"type","string"}}}}},{"required",Json::array({"state","evidence"})},{"additionalProperties",false}}}}}};
}
inline bool ApplyGoal(Goal &g, const Json &args) {
    if (!g.Running() || !args.is_object() || !args.contains("state") || !args["state"].is_string() ||
        !args.contains("evidence") || !args["evidence"].is_string()) return false;
    const auto state = args["state"].get<std::string>(), evidence = args["evidence"].get<std::string>();
    if ((state != "working" && state != "complete" && state != "blocked") ||
        evidence.empty() || evidence.size() > 8192) return false;
    g.evidence = evidence;
    if (state != "working") g.state = state;
    return true;
}
inline void FinishTurn(Goal &g, bool successful) {
    if (g.state != "active") return;
    if (!successful) { g.state = "paused"; return; }
    if (g.turns < Goal::MaxTurns) ++g.turns;
    if (g.turns >= Goal::MaxTurns) g.state = "paused";
}
// Batches retain the last messages verbatim. Oversized individual entries are explicitly
// marked, while the original transcript and attachment paths remain available locally.
inline std::vector<std::string> SummaryBatches(const std::vector<std::string> &entries, size_t limit = 48000) {
    std::vector<std::string> batches;
    std::string batch;
    for (const auto &entry : entries) {
        if (entry.size() > limit) throw std::runtime_error("A message is too large to compact safely; keep it in the recent tail.");
        if (!batch.empty() && batch.size() + entry.size() > limit) { batches.push_back(batch); batch.clear(); }
        batch += entry;
    }
    if (!batch.empty()) batches.push_back(batch);
    return batches;
}
}
