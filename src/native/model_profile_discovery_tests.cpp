#include "model_profile_discovery.h"
#include "model_file_metadata.h"
#include "model_brand.h"

#include <array>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace fs = std::filesystem;

static void WriteJson(const fs::path &path, const Json &value)
{
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    assert(output.good());
    output << value.dump(2) << '\n';
    output.flush();
    assert(output.good());
}

static void WriteProfile(const fs::path &root, const fs::path &pack, const char *filename,
                         const char *modelName)
{
    WriteJson(root / filename, Json{{"model_name", modelName}, {"exe", "maya-ds4.exe"},
                                   {"args", Json::array({"--pack", pack.string()})}});
}

int main(int argc, char **argv)
{
    assert(argc == 2 && "pass the isolated regression fixture root");
    const fs::path fixtureRoot(argv[1]);
    const fs::path root = fixtureRoot / "model-profile-discovery";
    const fs::path packs = root / "packs";
    const fs::path regularPack = packs / "regular";
    const fs::path abliteratedPack = packs / "abliterated";
    fs::create_directories(regularPack);
    fs::create_directories(abliteratedPack);
    WriteProfile(root, regularPack, "maya-ds4.json", "deepseek-v4.1-flash");
    WriteProfile(root, abliteratedPack, "maya-ds4-abliterated.json", "deepseek-v4.1-flash-abliterated");
    WriteJson(root / "maya-ds4.shared-settings.json", Json{{"model_name", "must-not-be-listed"}});

    const auto choices = NativeDiscoverModelProfiles(root);
    assert(choices.size() == 2);
    std::set<std::string> choiceFiles;
    for (const auto &choice : choices) choiceFiles.insert(fs::path(choice.file).string());
    assert(choiceFiles.count("maya-ds4.json") == 1);
    assert(choiceFiles.count("maya-ds4-abliterated.json") == 1);

    // Maya may create a profile after Win-Manager's first discovery pass. A
    // fresh pass must expose it so a model-switch response can select it.
    const fs::path flash1214Pack = packs / "flash1214";
    fs::create_directories(flash1214Pack);
    WriteProfile(root, flash1214Pack, "maya-deepseek-1214-maya-xs.json", "deepseek-v4.1-flash-1214");
    const auto refreshedChoices = NativeDiscoverModelProfiles(root);
    assert(refreshedChoices.size() == 3);
    assert(std::any_of(refreshedChoices.begin(), refreshedChoices.end(), [](const auto &choice) {
        return choice.file == L"maya-deepseek-1214-maya-xs.json";
    }));

    // Maya's live /api/models shape contains the loaded profile and its ready/running flags.
    Json mayaResponse{{"models", Json::array({Json{{"file", "maya-ds4-abliterated.json"},
                                                  {"model", "deepseek-v4.1-flash-abliterated"},
                                                  {"ok", true}, {"running", true}}})}};
    const auto merged = NativeMergeLocalModelProfiles(std::move(mayaResponse), root,
                                                       "maya-ds4-abliterated.json");
    assert(merged.contains("models") && merged["models"].is_array() && merged["models"].size() == 3);
    assert(NativeRunningModelProfileFile(merged) == "maya-ds4-abliterated.json");
    const Json ambiguousRunning{{"models", Json::array({
        Json{{"file", "maya-ds4.json"}, {"running", true}},
        Json{{"file", "maya-ds4-abliterated.json"}, {"running", true}}})}};
    assert(NativeRunningModelProfileFile(ambiguousRunning).empty());
    assert(NativeRunningModelProfileFile(Json{{"models", Json::array({
        Json{{"file", "../maya-ds4.json"}, {"running", true}}})}}).empty());

    bool regularSeen = false;
    bool abliteratedSeen = false;
    bool flash1214Seen = false;
    for (const auto &model : merged["models"])
    {
        const auto file = model.value("file", std::string());
        const auto name = model.value("model", std::string());
        assert(model.value("ok", false));
        assert(NativeModelBrandIconIndex(NativeModelBrandIdentity(name, model)) == 0);
        if (file == "maya-ds4.json")
        {
            regularSeen = true;
            assert(!model.value("running", true));
        }
        else if (file == "maya-ds4-abliterated.json")
        {
            abliteratedSeen = true;
            assert(model.value("running", false));
        }
        else if (file == "maya-deepseek-1214-maya-xs.json")
        {
            flash1214Seen = true;
            assert(!model.value("running", true));
            assert(name == "deepseek-v4.1-flash-1214");
        }
        else
            assert(false && "unexpected profile in merged model list");
        std::cout << file << " | " << name << " | pack=available | brand=DeepSeek\n";
    }
    assert(regularSeen && abliteratedSeen && flash1214Seen);

    const std::array<std::pair<const char *, int>, 7> brands = {{{"DeepSeek V4.1 Flash", 0},
        {"Qwen3.8 Flash Next / CYBER-FROST", 1}, {"Z.ai GLM-5.3-Flash", 2}, {"MiniMax M2", 3},
        {"Tencent Hunyuan / Hy4", 4}, {"InclusionAI Ling 2", 5}, {"Thinking Machines Inkling 2", 6}}};
    for (const auto &[name, index] : brands) assert(NativeModelBrandIconIndex(name) == index);
    assert(NativeModelBrandIconIndex("unbranded-local-model") == -1);

    const fs::path iconRoot = fs::path("src") / "assets" / "provider-icons";
    const std::array<const char *, 7> icons = {"logo-deepseek.png", "logo-qwen.png", "logo-glm.png",
        "logo-minimax.png", "logo-hy4.png", "logo-inclusionai.png", "logo-thinkingmachines.png"};
    for (const auto *icon : icons)
    {
        std::error_code ec;
        assert(fs::is_regular_file(iconRoot / icon, ec) && !ec);
        assert(fs::file_size(iconRoot / icon, ec) > 0 && !ec);
    }

    // Qwen's PLE replaces the final split. Its other files live in separate folders.
    const auto qwen = root / "qwen4";
    fs::create_directories(qwen / "UD-Q8");
    fs::create_directories(qwen / "engram");
    auto writeBytes = [](const fs::path &path, size_t count) {
        std::ofstream out(path, std::ios::binary);
        out << std::string(count, 'x');
        assert(out.good());
    };
    const auto first = qwen / "UD-Q8" / "model-00001-of-00002.gguf";
    const auto second = qwen / "UD-Q8" / "model-00002-of-00002.gguf";
    const auto table = qwen / "engram" / "table.gguf_file";
    const auto mtp = qwen / "mtp.gguf";
    const auto vision = qwen / "vision.gguf";
    writeBytes(first, 11); writeBytes(second, 13); writeBytes(table, 17);
    writeBytes(mtp, 19); writeBytes(vision, 23);
    const Json qargs = Json::array({"--model", Utf8(first.wstring()), "--ple", Utf8(table.wstring()),
        "--mtp", Utf8(mtp.wstring()), "--mmproj", Utf8(vision.wstring())});
    assert(NativeQwen4FileBytes(qargs) == 70);
    assert(NativeQwen4FileBytes(Json::array({"--model", Utf8(first.wstring())})) == 24);
    assert(NativeQwen4FileBytes(Json::array({"--model", Utf8(first.wstring()), "--ple",
        Utf8((qwen / "missing").wstring())})) == 0);
    const Json qmanifest{{"repo", "publisher/model"}, {"files", {{"UD-Q8/model-00001-of-00002.gguf", {uint64_t(11), "hash"}}}}};
    assert(NativeModelCatalogSource(qmanifest, "UD-Q8/model-00001-of-00002.gguf", 11) ==
           "Maya catalog · Hugging Face · publisher/model");
    assert(NativeModelCatalogSource(qmanifest, "UD-Q8/model-00001-of-00002.gguf", 12).empty());

    const auto ds = root / "deepseek";
    fs::create_directories(ds / "pack");
    writeBytes(ds / "model-a.gguf", 31); writeBytes(ds / "model-b.gguf", 37);
    std::ofstream(ds / "pack" / "ds4.txt") << "model_dir " << Utf8(ds.wstring()) << "\n";
    assert(NativeDeepSeekWeightBytes(Json::array({"--pack", Utf8((ds / "pack").wstring())})) == 68);
    const Json dsmanifest{{"repo", "publisher/deepseek"}, {"quants", {{"XS", {{"files",
        {{"deepseek/model-a.gguf", {uint64_t(31), "a"}}, {"deepseek/model-b.gguf", {uint64_t(37), "b"}}}}}}}}};
    assert(NativeDeepSeekCatalogSource(dsmanifest, ds) == "Maya catalog · Hugging Face · publisher/deepseek");
    assert(NativeDeepSeekCatalogSource(dsmanifest, qwen).empty());
    std::cout << "Local profile discovery, model file metadata and seven provider marks passed\n";
    return 0;
}
