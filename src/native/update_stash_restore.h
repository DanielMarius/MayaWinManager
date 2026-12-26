#pragma once
#include <algorithm>
#include <stdexcept>
#include <string>

// Git's indexed stash application can reject a patch even when its three-way
// merge is clean. Restore the worktree and the original staging separately.
inline std::string MayaUpdateObjectId(std::string value)
{
    while (!value.empty() && (value.back() == '\n' || value.back() == '\r')) value.pop_back();
    if ((value.size() != 40 && value.size() != 64) ||
        !std::all_of(value.begin(), value.end(), [](char c) {
            return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
        }))
        throw std::runtime_error("Git returned an invalid recovery object ID.");
    return value;
}

template<class GitCommand>
void MayaUpdateRestoreCleanStash(GitCommand git, const std::string &stash)
{
    const auto id = MayaUpdateObjectId(stash);
    const std::wstring wide(id.begin(), id.end());
    // An unsuccessful --index application must have left both trees clean.
    if (!git(L"diff --name-only -z --").empty() ||
        !git(L"diff --cached --name-only -z --").empty())
        throw std::runtime_error("The failed restore changed the working tree or index.");

    // Check both merges before touching the checkout. The stash's second
    // parent is its saved index, which may differ from its worktree.
    const auto work = MayaUpdateObjectId(git(L"merge-tree --write-tree HEAD " + wide));
    const auto index = MayaUpdateObjectId(git(L"merge-tree --write-tree HEAD " + wide + L"^2"));
    const std::wstring workWide(work.begin(), work.end()), indexWide(index.begin(), index.end());
    git(L"stash apply " + wide);
    if (!git(L"diff --name-only -z --diff-filter=U --").empty() ||
        !git(L"diff --name-only -z " + workWide + L" --").empty())
        throw std::runtime_error("The three-way worktree restore could not be verified.");

    // read-tree without -u changes only the index. The merged index retains
    // staged local changes while leaving the restored working files untouched.
    git(L"read-tree " + indexWide);
    if (!git(L"diff --cached --name-only -z " + indexWide + L" --").empty() ||
        !git(L"diff --name-only -z " + workWide + L" --").empty())
        throw std::runtime_error("The restored Git index or worktree failed verification.");
}
