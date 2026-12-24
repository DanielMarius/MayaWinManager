#pragma once
#include <algorithm>
#include <climits>
#include <filesystem>
#include <iterator>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include <windows.h>

inline std::vector<std::string> MayaUpdatePathList(const std::string &output)
{
    std::vector<std::string> paths;
    for (size_t at = 0; at < output.size();)
    {
        const auto end = output.find('\0', at);
        const auto count = (end == std::string::npos ? output.size() : end) - at;
        if (count) paths.emplace_back(output, at, count);
        if (end == std::string::npos) break;
        at = end + 1;
    }
    return paths;
}

inline bool MayaUpdatePathToWide(const std::string &path, std::wstring &wide)
{
    if (path.empty() || path.size() > static_cast<size_t>(INT_MAX)) return false;
    const int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path.data(),
                                           static_cast<int>(path.size()), nullptr, 0);
    if (length <= 0) return false;
    wide.resize(length);
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path.data(), static_cast<int>(path.size()),
                            wide.data(), length) != length)
    {
        wide.clear();
        return false;
    }
    for (auto &c : wide) if (c == L'/') c = L'\\';
    while (!wide.empty() && wide.back() == L'\\') wide.pop_back();
    return !wide.empty();
}

inline bool MayaUpdatePathsCollide(const std::wstring &a, const std::wstring &b)
{
    auto equal = [](std::wstring_view x, std::wstring_view y) {
        if (x.size() > static_cast<size_t>(INT_MAX) || y.size() > static_cast<size_t>(INT_MAX)) return true;
        const int result = CompareStringOrdinal(x.data(), static_cast<int>(x.size()), y.data(),
                                                static_cast<int>(y.size()), TRUE);
        return result == CSTR_EQUAL || result == 0;
    };
    auto contains = [&](const std::wstring &parent, const std::wstring &child) {
        return child.size() > parent.size() && child[parent.size()] == L'\\' &&
               equal(parent, std::wstring_view(child.data(), parent.size()));
    };
    return equal(a, b) || contains(a, b) || contains(b, a);
}

inline bool MayaUpdatePathsCollide(const std::string &a, const std::string &b)
{
    std::wstring left, right;
    return !MayaUpdatePathToWide(a, left) || !MayaUpdatePathToWide(b, right) ||
           MayaUpdatePathsCollide(left, right);
}

inline std::string MayaUpdatePathConflict(const std::vector<std::string> &tracked,
                                          const std::vector<std::string> &untracked,
                                          const std::vector<std::string> &incoming)
{
    auto decode = [](const std::vector<std::string> &paths, std::vector<std::wstring> &widePaths) {
        widePaths.reserve(paths.size());
        for (const auto &path : paths)
        {
            std::wstring wide;
            if (!MayaUpdatePathToWide(path, wide)) return false;
            widePaths.push_back(std::move(wide));
        }
        return true;
    };
    std::vector<std::wstring> trackedWide, untrackedWide, incomingWide;
    if (!decode(tracked, trackedWide) || !decode(untracked, untrackedWide) || !decode(incoming, incomingWide))
        return "Git reported a path that is not valid UTF-8; refusing the update.";
    for (size_t i = 0; i < tracked.size(); ++i)
        for (const auto &remote : incomingWide)
            if (MayaUpdatePathsCollide(trackedWide[i], remote))
                return "A locally changed file overlaps the release: " + tracked[i];
    for (size_t i = 0; i < untracked.size(); ++i)
        for (const auto &remote : incomingWide)
            if (MayaUpdatePathsCollide(untrackedWide[i], remote))
                return "An untracked file would be overwritten by the release: " + untracked[i];
    return {};
}

inline bool MayaUpdateSafeRelativePath(const std::string &name)
{
    std::wstring wide;
    if (!MayaUpdatePathToWide(name, wide) || wide.find(L':') != std::wstring::npos) return false;
    const std::filesystem::path relative(wide);
    if (relative.empty() || relative.has_root_path()) return false;
    for (const auto &part : relative)
    {
        const auto component = part.wstring();
        if (component.empty() || component == L"." || component == L".." ||
            component.back() == L'.' || component.back() == L' ' ||
            CompareStringOrdinal(component.c_str(), -1, L".git", -1, TRUE) == CSTR_EQUAL)
            return false;
    }
    return true;
}

// Parse Git's NUL-delimited merge-tree output, accepting only ordinary
// single-file content conflicts. Other conflict types need manual review.
inline bool MayaUpdateContentConflicts(const std::string &output, std::vector<std::string> &paths)
{
    size_t at = 0;
    auto next = [&](std::string &field) {
        const auto end = output.find('\0', at);
        if (end == std::string::npos) return false;
        field = output.substr(at, end - at);
        at = end + 1;
        return true;
    };
    std::string field;
    if (!next(field) || (field.size() != 40 && field.size() != 64) ||
        !std::all_of(field.begin(), field.end(), [](char c) {
            return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
        })) return false;
    std::vector<std::string> listed, messages;
    while (true)
    {
        if (!next(field)) return false;
        if (field.empty()) break;
        if (!MayaUpdateSafeRelativePath(field)) return false;
        listed.push_back(field);
    }
    while (at < output.size())
    {
        if (!next(field) || field.empty() || field.size() > 2 ||
            !std::all_of(field.begin(), field.end(), [](char c) { return c >= '0' && c <= '9'; })) return false;
        const unsigned count = static_cast<unsigned>(std::stoul(field));
        if (count > 32) return false;
        std::vector<std::string> affected;
        for (unsigned i = 0; i < count; ++i) { if (!next(field)) return false; affected.push_back(field); }
        std::string type, message;
        if (!next(type) || !next(message)) return false;
        if (type.rfind("CONFLICT", 0) != 0) continue;
        if (type != "CONFLICT (contents)" || affected.size() != 1 ||
            !MayaUpdateSafeRelativePath(affected[0])) return false;
        messages.push_back(affected[0]);
    }
    if (listed.empty() || listed.size() != messages.size()) return false;
    for (const auto &path : listed)
        if (std::find(messages.begin(), messages.end(), path) == messages.end()) return false;
    paths = std::move(listed);
    return true;
}

inline bool MayaUpdateSamePath(const std::string &a, const std::string &b)
{
    std::wstring left, right;
    return MayaUpdatePathToWide(a, left) && MayaUpdatePathToWide(b, right) &&
           left.size() == right.size() && MayaUpdatePathsCollide(left, right);
}

// Windows resolves case-only renames to the existing tracked file. Regular
// untracked files can be preserved by the caller before Git writes the release.
inline std::string MayaUpdateExistingPathConflict(
    const std::filesystem::path &root, const std::vector<std::string> &incomingAdds,
    const std::vector<std::string> &removed = {}, std::vector<std::string> *preserve = nullptr)
{
    auto trackedRemoval = [&](const std::string &name) {
        return std::any_of(removed.begin(), removed.end(), [&](const auto &old) { return MayaUpdateSamePath(name, old); });
    };
    for (const auto &name : incomingAdds)
    {
        std::wstring wide;
        if (!MayaUpdateSafeRelativePath(name) || !MayaUpdatePathToWide(name, wide))
            return "The release contains an unsafe file path.";
        const std::filesystem::path relative(wide);
        auto path = root;
        std::filesystem::path prefix;
        for (auto part = relative.begin(); part != relative.end(); ++part)
        {
            if (*part == L".." || *part == L"." || part->empty()) return "The release contains an unsafe file path.";
            prefix /= *part;
            path /= *part;
            const DWORD attributes = GetFileAttributesW(path.c_str());
            if (attributes == INVALID_FILE_ATTRIBUTES)
            {
                const DWORD error = GetLastError();
                if (error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND) break;
                return "Could not verify existing files before the update: " + name;
            }
            if (attributes & FILE_ATTRIBUTE_REPARSE_POINT)
                return "A release path crosses a link or junction; the update was not started: " + name;
            const bool last = std::next(part) == relative.end();
            const bool directory = (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
            if (directory && !last) continue;
            const auto utf8 = prefix.generic_u8string();
            if (!directory && trackedRemoval(utf8)) break;
            if (directory || !preserve)
                return "An existing local file or directory would be overwritten by the release: " + name;
            if (std::none_of(preserve->begin(), preserve->end(),
                [&](const auto &other) { return MayaUpdateSamePath(other, utf8); }))
                preserve->push_back(utf8);
            break;
        }
    }
    return {};
}
