#pragma once

#include "../config.h"
#include <algorithm>
#include <cwctype>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <set>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

constexpr bool NativeModelListCanUseLocalProfiles(unsigned httpStatus) noexcept
{
    return httpStatus == 423u;
}

inline bool NativeModelProfileName(const std::filesystem::path& path)
{
    return MayaModelProfileFilename(path.filename().wstring());
}

struct NativeModelProfileChoice
{
    std::wstring file;
    std::wstring label;
};

inline std::vector<NativeModelProfileChoice> NativeDiscoverModelProfiles(const std::filesystem::path& root)
{
    std::vector<NativeModelProfileChoice> choices;
    std::error_code ec;
    std::filesystem::directory_iterator it(root, std::filesystem::directory_options::skip_permission_denied, ec), end;
    for (; !ec && it != end; it.increment(ec))
    {
        const auto path = it->path();
        if (!NativeModelProfileName(path)) continue;
        std::error_code statusError;
        if (!std::filesystem::is_regular_file(std::filesystem::symlink_status(path, statusError)) || statusError)
            continue;
        const auto size = std::filesystem::file_size(path, statusError);
        if (statusError || size > 4 * 1024 * 1024) continue;

        std::ifstream input(path, std::ios::binary);
        if (!input) continue;
        std::string bytes((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
        if (input.bad() || bytes.size() > 4 * 1024 * 1024) continue;
        const auto profile = Json::parse(bytes, nullptr, false);
        if (!profile.is_object()) continue;

        const auto filename = path.filename().wstring();
        const auto model = profile.contains("model_name") && profile["model_name"].is_string()
            ? Wide(profile["model_name"].get<std::string>()) : path.stem().wstring();
        std::wstring label = model.empty() ? path.stem().wstring() : model;
        auto lowerLabel = label;
        std::transform(lowerLabel.begin(), lowerLabel.end(), lowerLabel.begin(),
            [](wchar_t ch) { return static_cast<wchar_t>(std::towlower(ch)); });
        auto lowerFile = filename;
        std::transform(lowerFile.begin(), lowerFile.end(), lowerFile.begin(),
            [](wchar_t ch) { return static_cast<wchar_t>(std::towlower(ch)); });
        if (lowerFile.find(L"abliterated") != std::wstring::npos &&
            lowerLabel.find(L"abliterated") == std::wstring::npos)
            label += L" (Abliterated)";
        choices.push_back({filename, std::move(label)});
    }
    std::sort(choices.begin(), choices.end(), [](const auto& left, const auto& right) {
        return left.file < right.file;
    });
    for (size_t i = 0; i < choices.size(); ++i)
        for (size_t j = i + 1; j < choices.size(); ++j)
            if (choices[i].label == choices[j].label)
            {
                choices[i].label += L" [" + std::filesystem::path(choices[i].file).stem().wstring() + L"]";
                choices[j].label += L" [" + std::filesystem::path(choices[j].file).stem().wstring() + L"]";
            }
    return choices;
}

inline std::string NativeRunningModelProfileFile(const Json& data)
{
    if (!data.is_object() || !data.contains("models") || !data["models"].is_array()) return {};
    std::string runningFile;
    for (const auto& model : data["models"])
    {
        if (!model.is_object() || !model.contains("running") || !model["running"].is_boolean() ||
            !model["running"].get<bool>())
            continue;
        if (!model.contains("file") || !model["file"].is_string()) return {};
        const auto file = model["file"].get<std::string>();
        const std::filesystem::path path(file);
        if (file.empty() || path.filename().string() != file || !NativeModelProfileName(path)) return {};
        if (!runningFile.empty() && runningFile != file) return {};
        runningFile = file;
    }
    return runningFile;
}

inline std::string NativeModelProfilePack(const Json& profile)
{
    if (!profile.is_object() || !profile.contains("args") || !profile["args"].is_array()) return {};
    const char* flags[] = {"--pack", "--glm-pack", "--model", "--gguf"};
    const auto& args = profile["args"];
    for (size_t i = 0; i + 1 < args.size(); ++i)
    {
        if (!args[i].is_string() || !args[i + 1].is_string()) continue;
        const auto flag = args[i].get<std::string>();
        if (std::find(std::begin(flags), std::end(flags), flag) != std::end(flags))
            return args[i + 1].get<std::string>();
    }
    return {};
}

inline Json NativeLocalModelProfileRecord(const std::filesystem::path& path, const Json& profile,
                                          const std::string& runningProfile, bool packAvailable)
{
    if (!NativeModelProfileName(path) || !profile.is_object()) return Json();
    const auto file = path.filename().string();
    const auto model = profile.contains("model_name") && profile["model_name"].is_string()
        ? profile["model_name"].get<std::string>() : std::string();
    const auto exe = profile.contains("exe") && profile["exe"].is_string()
        ? profile["exe"].get<std::string>() : std::string();
    const auto pack = NativeModelProfilePack(profile);
    if (model.empty()) return Json();

    const bool ready = !exe.empty() && !pack.empty() && packAvailable;
    std::string missing;
    if (exe.empty()) missing = "The engine executable is not configured in this Maya profile.";
    else if (pack.empty()) missing = "The profile does not name its model pack.";
    else if (!packAvailable) missing = "The model pack is not available at the path in this profile.";

    return Json{{"file", file}, {"path", Utf8(path.wstring())}, {"model", model},
                {"family", model.find("deepseek") != std::string::npos ? "deepseek" : ""},
                {"source", "Local Maya profile"}, {"folder", pack}, {"quant", ""},
                {"ok", ready}, {"missing", missing}, {"running", file == runningProfile},
                {"broker_external_profile", true}};
}

inline Json NativeMergeModelProfileRecords(Json data, const std::vector<Json>& records)
{
    if (!data.is_object()) data = Json::object();
    if (!data.contains("models") || !data["models"].is_array()) data["models"] = Json::array();
    std::set<std::string> present;
    for (const auto& model : data["models"])
        if (model.is_object() && model.contains("file") && model["file"].is_string())
            present.insert(model["file"].get<std::string>());
    for (const auto& record : records)
    {
        if (!record.is_object() || !record.contains("file") || !record["file"].is_string()) continue;
        const auto file = record["file"].get<std::string>();
        if (file.empty() || !present.insert(file).second) continue;
        data["models"].push_back(record);
    }
    return data;
}

inline Json NativeMergeLocalModelProfiles(Json data, const std::filesystem::path& root,
                                          const std::string& runningProfile)
{
    std::vector<Json> records;

    std::error_code ec;
    std::filesystem::directory_iterator it(root, std::filesystem::directory_options::skip_permission_denied, ec), end;
    for (; !ec && it != end; it.increment(ec))
    {
        const auto path = it->path();
        if (!NativeModelProfileName(path)) continue;
        const auto file = path.filename().string();
        std::error_code statusError;
        const auto status = std::filesystem::symlink_status(path, statusError);
        if (statusError || !std::filesystem::is_regular_file(status)) continue;
        const auto size = std::filesystem::file_size(path, statusError);
        if (statusError || size > 4 * 1024 * 1024) continue;

        std::ifstream input(path, std::ios::binary);
        if (!input) continue;
        std::string bytes((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
        if (input.bad() || bytes.size() > 4 * 1024 * 1024) continue;
        const auto profile = Json::parse(bytes, nullptr, false);
        if (profile.is_discarded()) continue;

        const auto pack = NativeModelProfilePack(profile);
        std::error_code packError;
        const bool packAvailable = !pack.empty() &&
            std::filesystem::is_directory(std::filesystem::path(Wide(pack)), packError) && !packError;
        auto record = NativeLocalModelProfileRecord(path, profile, runningProfile, packAvailable);
        if (!record.is_object()) continue;
        records.push_back(std::move(record));
    }
    return NativeMergeModelProfileRecords(std::move(data), records);
}
