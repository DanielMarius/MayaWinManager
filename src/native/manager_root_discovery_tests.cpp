#include "manager_root_discovery.h"

#include <iostream>
#include <vector>

int main() {
    using path = std::filesystem::path;
    const path repoRoot = LR"(C:\Maya\WinManager)";
    const path stagedWorker = repoRoot / L"builds" / L"WinManager" / L".build-test" / L"MayaManagerWorker.exe";
    const std::vector<path> managerMarkers = {
        repoRoot / L"VERSION",
        repoRoot / L"CHANNEL",
        repoRoot / L"MayaNative.exe",
        repoRoot / L"MayaManagerWorker.exe"
    };

    const auto discovered = maya_manager::DiscoverManagerRoot(stagedWorker, [&](const path &candidate) {
        for (const auto &marker : managerMarkers)
            if (candidate == marker) return true;
        return false;
    });
    if (discovered != repoRoot) {
        std::cerr << "staged Worker resolved to " << discovered.string() << '\n';
        return 1;
    }

    const auto fallback = maya_manager::DiscoverManagerRoot(stagedWorker, [](const path &) { return false; });
    if (fallback != stagedWorker.parent_path()) {
        std::cerr << "fallback did not retain the Worker directory\n";
        return 2;
    }

    std::cout << "Manager root discovery passed (staged package and fallback).\n";
    return 0;
}
