#pragma once

#include "model_profile_discovery.h"
#include <cstdint>
#include <limits>
#include <regex>

// Maya's size field can describe only the tokenizer/pack directory for engines
// that read GGUF files in place. Count the files the selected profile actually opens.
inline std::string NativeModelArgument(const Json &args, const char *flag)
{
    if (!args.is_array()) return {};
    for (size_t i = 0; i + 1 < args.size(); ++i)
        if (args[i].is_string() && args[i].get<std::string>() == flag && args[i + 1].is_string())
            return args[i + 1].get<std::string>();
    return {};
}

inline uint64_t NativeQwen4FileBytes(const Json &args)
{
    const auto model = NativeModelArgument(args, "--model");
    if (model.empty()) return 0;
    const auto first = std::filesystem::path(Wide(model));
    std::vector<std::filesystem::path> files{first};
    const auto ple = NativeModelArgument(args, "--ple");
    static const std::wregex split(LR"(^(.*)-([0-9]{5})-of-([0-9]{5})\.gguf$)", std::regex_constants::icase);
    std::wsmatch match;
    const auto filename = first.filename().wstring();
    if (std::regex_match(filename, match, split))
    {
        const int part = std::stoi(match[2].str()), count = std::stoi(match[3].str());
        if (part != 1 || count < 1 || count > 256) return 0;
        // A separate PLE table replaces the final split in Maya's Qwen4 loader.
        for (int i = 2; i <= count - (ple.empty() ? 0 : 1); ++i)
        {
            wchar_t suffix[40]{};
            swprintf_s(suffix, L"-%05d-of-%05d.gguf", i, count);
            files.push_back(first.parent_path() / (match[1].str() + suffix));
        }
    }
    for (const char *flag : {"--ple", "--mtp", "--mmproj"})
    {
        const auto value = NativeModelArgument(args, flag);
        if (!value.empty()) files.emplace_back(Wide(value));
    }
    std::set<std::filesystem::path> counted;
    uint64_t total = 0;
    for (const auto &file : files)
    {
        if (!counted.insert(file.lexically_normal()).second) continue;
        std::error_code ec;
        if (!std::filesystem::is_regular_file(file, ec) || ec) return 0;
        const auto size = std::filesystem::file_size(file, ec);
        if (ec || size > std::numeric_limits<uint64_t>::max() - total) return 0;
        total += size;
    }
    return total;
}

inline uint64_t NativeDeepSeekWeightBytes(const Json &args)
{
    const auto pack = NativeModelArgument(args, "--pack");
    if (pack.empty()) return 0;
    std::ifstream input(std::filesystem::path(Wide(pack)) / L"ds4.txt");
    if (!input) return 0;
    std::string line, directory;
    for (int n = 0; n < 128 && std::getline(input, line); ++n)
        if (line.rfind("model_dir ", 0) == 0) { directory = line.substr(10); break; }
    if (directory.empty()) return 0;
    if (!directory.empty() && directory.back() == '\r') directory.pop_back();
    std::error_code ec;
    std::filesystem::directory_iterator it(std::filesystem::path(Wide(directory)), ec), end;
    uint64_t total = 0;
    for (; !ec && it != end; it.increment(ec))
    {
        auto ext = it->path().extension().wstring();
        std::transform(ext.begin(), ext.end(), ext.begin(), [](wchar_t c) { return std::towlower(c); });
        if (ext != L".gguf") continue;
        if (!it->is_regular_file(ec) || ec) return 0;
        const auto size = it->file_size(ec);
        if (ec || size > std::numeric_limits<uint64_t>::max() - total) return 0;
        total += size;
    }
    return ec ? 0 : total;
}

inline Json NativeReadModelManifest(const std::filesystem::path &path)
{
    std::error_code ec;
    const auto size = std::filesystem::file_size(path, ec);
    if (ec || size > 1024 * 1024) return Json();
    std::ifstream input(path, std::ios::binary);
    if (!input) return Json();
    const std::string data((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    return Json::parse(data, nullptr, false);
}

// Report a catalog match only when the first weight's name and size match its
// pinned manifest. The label describes the catalog source, not a provenance claim.
inline std::string NativeModelCatalogSource(const Json &manifest, const std::string &key, uint64_t bytes)
{
    if (!manifest.is_object() || !manifest.contains("repo") || !manifest["repo"].is_string() ||
        !manifest.contains("files") || !manifest["files"].is_object() || !manifest["files"].contains(key)) return {};
    const auto &pin = manifest["files"][key];
    if (!pin.is_array() || pin.empty() || !pin[0].is_number_unsigned() || pin[0].get<uint64_t>() != bytes) return {};
    const auto repo = manifest["repo"].get<std::string>();
    return repo.empty() ? std::string() : "Maya catalog · Hugging Face · " + repo;
}

inline std::string NativeDeepSeekCatalogSource(const Json &manifest, const std::filesystem::path &directory)
{
    if (!manifest.is_object() || !manifest.contains("repo") || !manifest["repo"].is_string() ||
        !manifest.contains("quants") || !manifest["quants"].is_object()) return {};
    const auto prefix = Utf8(directory.filename().wstring()) + "/";
    for (const auto &quant : manifest["quants"])
    {
        if (!quant.is_object() || !quant.contains("files") || !quant["files"].is_object()) continue;
        size_t matched = 0;
        bool valid = true;
        for (auto it = quant["files"].begin(); it != quant["files"].end(); ++it)
        {
            const auto &key = it.key();
            const auto &pin = it.value();
            if (key.rfind(prefix, 0) != 0) continue;
            const auto name = key.substr(prefix.size());
            if (name.empty() || name.find_first_of("/\\") != std::string::npos ||
                !pin.is_array() || pin.empty() || !pin[0].is_number_unsigned()) { valid = false; break; }
            std::error_code ec;
            const auto bytes = std::filesystem::file_size(directory / Wide(name), ec);
            if (ec || bytes != pin[0].get<uint64_t>()) { valid = false; break; }
            ++matched;
        }
        if (valid && matched) return "Maya catalog · Hugging Face · " + manifest["repo"].get<std::string>();
    }
    return {};
}

inline void NativeEnrichModelFiles(Json &data, const std::filesystem::path &mayaRoot)
{
    if (!data.is_object() || !data.contains("models") || !data["models"].is_array()) return;
    const auto qwenManifest = NativeReadModelManifest(mayaRoot / L"tools" / L"qwen4" / L"download.json");
    const auto deepSeekManifest = NativeReadModelManifest(mayaRoot / L"tools" / L"ds4" / L"download_1214.json");
    for (auto &model : data["models"])
    {
        if (!model.is_object() || !model.contains("command") || !model["command"].is_object() ||
            !model["command"].contains("args") || !model["command"]["args"].is_array()) continue;
        const auto &args = model["command"]["args"];
        const auto family = model.value("family", std::string());
        uint64_t size = 0;
        if (family == "qwen4moe")
        {
            size = NativeQwen4FileBytes(args);
            const auto first = NativeModelArgument(args, "--model");
            if (!first.empty())
            {
                const auto path = std::filesystem::path(Wide(first));
                std::error_code ec;
                const auto bytes = std::filesystem::file_size(path, ec);
                const auto key = Utf8(path.parent_path().filename().wstring()) + "/" + Utf8(path.filename().wstring());
                const auto source = ec ? std::string() : NativeModelCatalogSource(qwenManifest, key, bytes);
                if (!source.empty() && (!model.contains("source") || !model["source"].is_string() || model["source"].get<std::string>().empty())) model["source"] = source;
            }
        }
        else if (family == "deepseek")
        {
            if (!model.contains("size") || !model["size"].is_number() || model["size"].get<double>() < 1000000000.0)
                size = NativeDeepSeekWeightBytes(args);
            if (model.contains("folder") && model["folder"].is_string())
            {
                const auto source = NativeDeepSeekCatalogSource(deepSeekManifest, std::filesystem::path(Wide(model["folder"].get<std::string>())));
                if (!source.empty() && (!model.contains("source") || !model["source"].is_string() || model["source"].get<std::string>().empty()))
                    model["source"] = source;
            }
        }
        if (size) model["size"] = size;
    }
}
