#pragma once

#include <filesystem>
#include <utility>

namespace maya_manager {

template <typename IsRegularFile>
std::filesystem::path DiscoverManagerRoot(const std::filesystem::path &workerExecutable,
                                          IsRegularFile isRegularFile) {
    const auto executableDirectory = workerExecutable.parent_path();
    if (workerExecutable.empty() || executableDirectory.empty())
        return executableDirectory;

    for (auto candidate = executableDirectory; !candidate.empty();) {
        if (isRegularFile(candidate / L"VERSION") &&
            isRegularFile(candidate / L"CHANNEL") &&
            isRegularFile(candidate / L"MayaNative.exe") &&
            isRegularFile(candidate / L"MayaManagerWorker.exe"))
            return candidate;

        const auto parent = candidate.parent_path();
        if (parent == candidate) break;
        candidate = parent;
    }

    return executableDirectory;
}

} // namespace maya_manager
