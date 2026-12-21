#include "agent_workspace.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace fs = std::filesystem;

static void Write(const fs::path &path, const std::string &value)
{
    fs::create_directories(path.parent_path());
    std::ofstream out(path, std::ios::binary);
    assert(out && out.write(value.data(), static_cast<std::streamsize>(value.size())));
}

int main(int argc, char **argv)
{
    assert(argc == 2);
    const fs::path root = fs::absolute(argv[1]);
    fs::create_directories(root / "src");
    fs::create_directories(root / "docs");
    Write(root / "README.md", "Project root\n");
    Write(root / "src" / "main.cpp", "int main() {\n  const char *needle = \"WorkspaceMagic\";\n  const char *api_key = \"NeverSendThisValue\";\n  return 0;\n}\n");
    Write(root / "src" / "tokenizer.cpp", "// ordinary tokenizer source should remain visible\n");
    Write(root / "docs" / "guide.md", "Workspace search fixture\n-----BEGIN PRIVATE KEY-----\nFakeKeyContentNeverReturn\n-----END PRIVATE KEY-----\n");
    Write(root / ".env", "SECRET_VALUE=must-not-be-listed\n");
    Write(root / "credentials.json", "{\"token\":\"must-not-be-listed\"}\n");
    Write(root / "image.png", std::string("\x89PNG\0binary", 11));

    const auto schemas = maya_agent_workspace::ToolSchemas();
    assert(schemas.is_array() && schemas.size() == 10);
    assert(maya_agent_workspace::ExecuteTool("workspace_info", Json::object(), root.string())
               .find("Selected workspace:") != std::string::npos);
    assert(!maya_agent_workspace::ToolArgumentsValid("workspace_info", Json{{"path", "other"}}));
    const auto listing = maya_agent_workspace::ExecuteTool("workspace_list", Json::object(), root.string());
    assert(listing.find("README.md") != std::string::npos);
    assert(listing.find("src/") != std::string::npos);
    assert(listing.find(".env") == std::string::npos);
    assert(listing.find("credentials.json") == std::string::npos);
    assert(listing.find("image.png") == std::string::npos);
    const auto sourceListing = maya_agent_workspace::ExecuteTool("workspace_list",
        Json{{"path", "src"}}, root.string());
    assert(sourceListing.find("tokenizer.cpp") != std::string::npos);

    const auto search = maya_agent_workspace::ExecuteTool("workspace_search",
        Json{{"query", "WorkspaceMagic"}}, root.string());
    assert(search.find("src/main.cpp:2:") != std::string::npos);
    assert(search.find("WorkspaceMagic") != std::string::npos);

    const auto read = maya_agent_workspace::ExecuteTool("workspace_read",
        Json{{"path", "src/main.cpp"}}, root.string());
    assert(read.find("Workspace file: src/main.cpp") != std::string::npos);
    assert(read.find("WorkspaceMagic") != std::string::npos);
    assert(read.find("NeverSendThisValue") == std::string::npos);
    assert(read.find("[credential-like line redacted]") != std::string::npos);
    const auto secretSearch = maya_agent_workspace::ExecuteTool("workspace_search",
        Json{{"query", "NeverSendThisValue"}}, root.string());
    assert(secretSearch.find("NeverSendThisValue") == std::string::npos);
    assert(secretSearch.find("No matching text lines found") != std::string::npos);
    const auto keyRead = maya_agent_workspace::ExecuteTool("workspace_read",
        Json{{"path", "docs/guide.md"}}, root.string());
    assert(keyRead.find("FakeKeyContentNeverReturn") == std::string::npos);
    assert(keyRead.find("[private key material redacted]") != std::string::npos);
    const auto keySearch = maya_agent_workspace::ExecuteTool("workspace_search",
        Json{{"query", "FakeKeyContentNeverReturn"}}, root.string());
    assert(keySearch.find("FakeKeyContentNeverReturn") == std::string::npos);
    assert(keySearch.find("No matching text lines found") != std::string::npos);

    const auto created = maya_agent_workspace::ExecuteTool("workspace_create",
        Json{{"path", "src/new.cpp"}, {"text", "int value = 1;\n"}}, root.string());
    assert(created.find("Created") != std::string::npos);
    const auto edited = maya_agent_workspace::ExecuteTool("workspace_edit",
        Json{{"path", "src/new.cpp"}, {"old_text", "value = 1"}, {"new_text", "value = 2"}}, root.string());
    assert(edited.find("Verified backup:") != std::string::npos);
    assert(maya_agent_workspace::ExecuteTool("workspace_read", Json{{"path", "src/new.cpp"}}, root.string())
           .find("value = 2") != std::string::npos);
    Write(root / "app.log", "first\napi_key=NeverSendThisValue\nlast\n");
    const auto tail = maya_agent_workspace::ExecuteTool("workspace_tail", Json{{"path", "app.log"}, {"lines", 2}}, root.string());
    assert(tail.find("last") != std::string::npos && tail.find("NeverSendThisValue") == std::string::npos);
    assert(!maya_agent_workspace::ToolArgumentsValid("workspace_tail", Json{{"path", "../app.log"}}));
    assert(!maya_agent_workspace::ToolArgumentsValid("workspace_git", Json{{"action", "push"}, {"remote", "--all"}}));
    assert(maya_agent_workspace::ToolArgumentsValid("workspace_shell", Json{{"command", "Write-Output fixture"}}));
    assert(!maya_agent_workspace::ToolArgumentsValid("workspace_shell", Json{{"command", "test"}, {"cwd", "../outside"}}));
    assert(maya_agent_workspace::ExecuteTool("workspace_shell", Json{{"command", "Write-Output fixture-shell"}}, root.string())
        .find("fixture-shell") != std::string::npos);
    // Fast commands can exit between the first pipe check and the process wait.
    for (int attempt = 0; attempt < 3; ++attempt)
    {
        const auto command = maya_agent_workspace::ExecuteTool("workspace_run",
            Json{{"program", "git"}, {"args", Json::array({"--version"})}}, root.string());
        assert(command.find("Exit code: 0") != std::string::npos);
        assert(command.find("git version ") != std::string::npos);
    }
    bool duplicateRejected = false;
    try { (void)maya_agent_workspace::ExecuteTool("workspace_create",
        Json{{"path", "src/new.cpp"}, {"text", "overwrite"}}, root.string()); }
    catch (const std::exception &) { duplicateRejected = true; }
    assert(duplicateRejected);
    assert(!maya_agent_workspace::ToolArgumentsValid("workspace_run",
        Json{{"program", "powershell"}, {"args", Json::array()}}));
    assert(!maya_agent_workspace::ToolArgumentsValid("workspace_edit",
        Json{{"path", "../escape.cpp"}, {"old_text", "a"}, {"new_text", "b"}}));
    std::string failure;
    assert(!maya_agent_workspace::ToolArgumentsValid("workspace_read", Json{{"path", "../outside.txt"}}, &failure));
    assert(!failure.empty());
    assert(!maya_agent_workspace::ToolArgumentsValid("workspace_search", Json{{"query", "x"}}, &failure));
    assert(!maya_agent_workspace::ToolArgumentsValid("workspace_list", Json{{"path", "C:/outside"}}, &failure));
    bool traversalRejected = false;
    try { (void)maya_agent_workspace::ExecuteTool("workspace_read", Json{{"path", "../outside.txt"}}, root.string()); }
    catch (const std::exception &) { traversalRejected = true; }
    assert(traversalRejected);
    bool unsetWorkspaceRejected = false;
    try { (void)maya_agent_workspace::ExecuteTool("workspace_list", Json::object(), {}); }
    catch (const std::exception &) { unsetWorkspaceRejected = true; }
    assert(unsetWorkspaceRejected);

    std::cout << "Maya Agent workspace smoke passed: bounded list/search/read, sensitive and binary exclusions, and traversal rejection.\n";
    return 0;
}
