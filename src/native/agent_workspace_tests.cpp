#include "agent_workspace.h"
#include "agent_sqlite.h"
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
    assert(schemas.is_array() && schemas.size() == 14);
    assert(maya_agent_workspace::ToolArgumentsValid("workspace_video_frames", Json{{"path", "clip.mp4"}, {"count", 4}, {"start_seconds", 1.0}, {"end_seconds", 5.0}}));
    assert(!maya_agent_workspace::ToolArgumentsValid("workspace_video_frames", Json{{"path", "../clip.mp4"}}));
    assert(!maya_agent_workspace::ToolArgumentsValid("workspace_video_frames", Json{{"path", "clip.mp4"}, {"count", 9}}));
    assert(!maya_agent_workspace::ToolArgumentsValid("workspace_video_frames", Json{{"path", "clip.mp4"}, {"start_seconds", 5}, {"end_seconds", 2}}));
    assert(maya_agent_workspace::ToolArgumentsValid("workspace_semantic", Json{{"action","search"},{"account","test"},{"model","test/model"},{"query","fixture"}}));
    assert(!maya_agent_workspace::ToolArgumentsValid("workspace_semantic", Json{{"action","index"},{"account","test"},{"model","test/model"},{"paths",{"../outside.txt"}}}));
    assert(maya_agent_workspace::ToolArgumentsValid("workspace_sqlite", Json{{"path", "test.db"}, {"query", "SELECT 1"}}));
    assert(!maya_agent_workspace::ToolArgumentsValid("workspace_sqlite", Json{{"path", "../test.db"}, {"query", "SELECT 1"}}));
    {
        const auto databasePath = root / "fixture.sqlite";
        assert(!fs::exists(databasePath));
        HMODULE library = LoadLibraryExW(L"winsqlite3.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        assert(library);
        const auto open = reinterpret_cast<decltype(&sqlite3_open_v2)>(GetProcAddress(library, "sqlite3_open_v2"));
        const auto execute = reinterpret_cast<decltype(&sqlite3_exec)>(GetProcAddress(library, "sqlite3_exec"));
        const auto close = reinterpret_cast<decltype(&sqlite3_close)>(GetProcAddress(library, "sqlite3_close"));
        assert(open && execute && close);
        const auto filename = databasePath.u8string();
        sqlite3 *database = nullptr;
        assert(open(filename.c_str(), &database, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, nullptr) == SQLITE_OK);
        assert(execute(database, "CREATE TABLE items(name TEXT, count INTEGER); INSERT INTO items VALUES('alpha', 7);",
                       nullptr, nullptr, nullptr) == SQLITE_OK);
        assert(close(database) == SQLITE_OK);
        FreeLibrary(library);
        assert(maya_agent_sqlite::Query(databasePath, "SELECT name, count FROM items").find("alpha | 7") != std::string::npos);
        for (const auto *query : {"DELETE FROM items", "PRAGMA user_version", "SELECT 1; SELECT 2", "ATTACH 'other.db' AS other"}) {
            bool rejected = false;
            try { (void)maya_agent_sqlite::Query(databasePath, query); } catch (const std::exception &) { rejected = true; }
            assert(rejected);
        }
    }
    assert(maya_agent_workspace::ExecuteTool("workspace_info", Json::object(), root.string())
               .find("Selected workspace:") != std::string::npos);
    assert(!maya_agent_workspace::ToolArgumentsValid("workspace_info", Json{{"path", "other"}}));
    const auto listing = maya_agent_workspace::ExecuteTool("workspace_list", Json::object(), root.string());
    assert(listing.find("README.md") != std::string::npos);
    assert(listing.find("src/") != std::string::npos);
    assert(listing.find(".env") == std::string::npos);
    assert(listing.find("credentials.json") == std::string::npos);
    assert(listing.find("image.png") != std::string::npos);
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
