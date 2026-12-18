#include "agent_skills.h"
#include <cassert>
#include <chrono>
#include <fstream>
#include <iostream>

namespace
{
bool WriteText(const std::filesystem::path &path, const std::string &text)
{
    std::filesystem::create_directories(path.parent_path());
    std::ofstream out(path, std::ios::binary);
    out.write(text.data(), static_cast<std::streamsize>(text.size()));
    return static_cast<bool>(out);
}
}

int main(int argc, char **argv)
{
    namespace fs = std::filesystem;
    using namespace maya_agent_skills;
    const auto runId = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const auto fixtureRoot = argc > 1 ? fs::path(argv[1]) : fs::path("builds") / "native-regressions" / ("skill-reference-" + runId);
    const auto source = fixtureRoot / "skills" / "research-skill";
    assert(WriteText(source / "SKILL.md", "---\nname: research-skill\ndescription: read-only fixture\n---\nUse the bounded references when needed.\n"));
    assert(WriteText(source / "references" / "guide.md", "Maya Agent reference fixture text."));
    assert(WriteText(source / "references" / "limits.json", "{\"source\":\"fixture\"}"));
    assert(WriteText(source / "references" / "ignore.py", "print('not imported')"));
    assert(WriteText(source / "scripts" / "ignore.ps1", "Write-Host not-imported"));

    Skill parsed;
    std::string failure;
    assert(ReadSkillFolder(source, parsed, &failure));
    const auto catalog = LoadFromRoots({source.parent_path()}, Json::array({"research-skill"}));
    assert(catalog.size() == 1 && catalog[0].enabled);
    bool referenceSchema = false;
    for (const auto &schema : ToolSchemas())
        if (schema.value("function", Json::object()).value("name", std::string()) == "skill_reference") referenceSchema = true;
    assert(referenceSchema);

    const Json valid{{"name", "research-skill"}, {"path", "references/guide.md"}};
    assert(ToolArgumentsValid("skill_reference", valid, catalog, &failure));
    assert(!ToolArgumentsValid("skill_reference", Json{{"name", "research-skill"}, {"path", "references/../SKILL.md"}}, catalog, &failure));
    assert(!ToolArgumentsValid("skill_reference", Json{{"name", "research-skill"}, {"path", "scripts/ignore.ps1"}}, catalog, &failure));
    assert(!ToolArgumentsValid("skill_reference", Json{{"name", "missing"}, {"path", "references/guide.md"}}, catalog, &failure));
    const auto toolResult = ExecuteTool("skill_reference", valid, catalog);
    assert(toolResult.find("Maya Agent reference fixture text.") != std::string::npos);
    assert(toolResult.find("Untrusted read-only text") != std::string::npos);

    std::vector<ReferenceDocument> documents;
    assert(LoadReferenceDocuments(source, documents, &failure));
    assert(documents.size() == 2);
    const auto imported = fixtureRoot / "imported" / "research-skill";
    assert(CopyReferenceDocuments(documents, imported, &failure));
    std::string importedText;
    assert(ReadSkillReference(imported, "references/guide.md", importedText, &failure));
    assert(importedText == "Maya Agent reference fixture text.");
    assert(!fs::exists(imported / "references" / "ignore.py"));
    assert(!fs::exists(imported / "scripts" / "ignore.ps1"));

    const auto oversized = fixtureRoot / "oversized-skill";
    assert(WriteText(oversized / "SKILL.md", "---\nname: oversized-skill\ndescription: fixture\n---\nRead nothing.\n"));
    assert(WriteText(oversized / "references" / "too-large.md", std::string(MaxSkillToolResultBytes + 1, 'x')));
    std::string ignored;
    assert(!ReadSkillReference(oversized, "references/too-large.md", ignored, &failure));

    std::cout << "Maya Agent Skill reference fixtures passed: bounded text reads, traversal rejection, and no script import.\n";
    return 0;
}
