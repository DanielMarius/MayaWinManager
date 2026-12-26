#include "maya_continuity.h"
#include <cassert>
#include <iostream>
using namespace maya_continuity;
int main()
{
    Checkpoint c;
    assert(CompactThrough(c, 4) == 0 && CompactThrough(c, 9) == 5);
    assert(!NeedsCompact(74, 100, 9) && NeedsCompact(75, 100, 9));
    assert(!NeedsCompact(90, 100, 4) && !NeedsCompact(90, 0, 9));
    c = {5, 1, "The user chose a local workspace. Evidence: test A passed."};
    assert(DecodeCheckpoint(Encode(c), 9).summary == c.summary);
    assert(DecodeCheckpoint(Encode(c), 4).count == 0);
    assert(CompactThrough(c, 9) == 0 && CompactThrough(c, 15) == 11);
    c = {11, 2, "Preserved decision and test A; test B remains."};
    assert(DecodeCheckpoint(Encode(c), 15).count == 2);
    InvalidateAfterTruncate(c, 8);
    assert(!c.through && c.summary.empty() && DecodeCheckpoint(Encode(c), 8).count == 2);
    assert(DecodeCheckpoint(Json{{"through", -1}, {"count", 1}, {"summary", "bad"}}, 15).count == 0);
    auto batches = SummaryBatches({"1234", "5678", "90"}, 6);
    assert(batches.size() == 2 && batches[0] == "1234" && batches[1] == "567890");
    bool rejected = false; try { SummaryBatches({"1234567"}, 6); } catch (const std::runtime_error &) { rejected = true; }
    assert(rejected);
    for (const auto &objective : {"Verify a workspace build", "Research a release", "Audit a tool"})
    {
        Goal g; g.objective = objective; g.state = "active";
        assert(g.Running() && ContextNote(c, g).find(objective) != std::string::npos);
        assert(!ApplyGoal(g, Json{{"state", "complete"}, {"evidence", ""}}));
        for (unsigned turn = 0; turn < 5; ++turn)
        {
            assert(ApplyGoal(g, Json{{"state", "working"}, {"evidence", "Verified step " + std::to_string(turn)}}));
            FinishTurn(g, true);
            g = DecodeGoal(Encode(g));
            assert(g.Running() && g.turns == turn + 1);
        }
        assert(ApplyGoal(g, Json{{"state", "complete"}, {"evidence", "All five checks passed"}}));
        assert(!g.Running() && DecodeGoal(Encode(g)).state == "complete");
        assert(!ApplyGoal(g, Json{{"state", "working"}, {"evidence", "late"}}));
    }
    Goal limit; limit.objective = "Bounded work"; limit.state = "active";
    for (unsigned i = 0; i < Goal::MaxTurns; ++i) FinishTurn(limit, true);
    assert(limit.state == "paused" && limit.turns == Goal::MaxTurns);
    Goal failure; failure.objective = "Failure recovery"; failure.state = "active";
    FinishTurn(failure, false); assert(failure.state == "paused" && failure.turns == 0);
    failure.state = "active";
    assert(ApplyGoal(failure, Json{{"state", "blocked"}, {"evidence", "Missing permission"}}));
    assert(DecodeGoal(Encode(failure)).state == "blocked");
    std::cout << "Continuity passed: checkpoint thresholds, batches, persistence, three five-turn goals, blockers and limits.\n";
}
