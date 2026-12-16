#include "model_profile_discovery.h"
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

    std::cout << "Local profile discovery and seven provider marks passed\n";
    return 0;
}
