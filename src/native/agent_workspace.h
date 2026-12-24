#pragma once

#include <winsock2.h>
#include "../config.h"
#include "maya_agent_mcp_stdio.h"
#include "agent_document.h"
#include <atomic>
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

namespace maya_agent_workspace
{
namespace fs = std::filesystem;

constexpr std::size_t MaxRelativePathBytes = 512;
constexpr std::size_t MaxReadBytes = 128 * 1024;
constexpr std::size_t MaxSearchFiles = 500;
constexpr std::size_t MaxSearchBytes = 16 * 1024 * 1024;
constexpr std::size_t MaxSearchMatches = 40;
constexpr std::size_t MaxListEntries = 120;
constexpr std::size_t MaxListEntriesScanned = 2000;
constexpr std::size_t MaxSearchEntriesScanned = 5000;
constexpr std::size_t MaxToolResultBytes = 24 * 1024;
constexpr int MaxSearchDepth = 5;

inline std::string LowerAscii(std::string value)
{
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return value;
}

inline bool IsSensitiveName(const fs::path &path)
{
    const auto name = LowerAscii(path.filename().string());
    if (name == ".env" || name.rfind(".env.", 0) == 0 || name == "hf.txt" || name == "pp.txt") return true;
    for (const auto *term : {"secret", "secrets", "credential", "credentials", "password", "passwd",
                             "api_key", "apikey", "access_token", "refresh_token", "private_key"})
    {
        const auto at = name.find(term);
        if (at == std::string::npos) continue;
        const auto isWord = [](unsigned char ch) { return std::isalnum(ch) != 0; };
        const bool left = at == 0 || !isWord(static_cast<unsigned char>(name[at - 1]));
        const auto after = at + std::char_traits<char>::length(term);
        const bool right = after == name.size() || !isWord(static_cast<unsigned char>(name[after]));
        if (left && right) return true;
    }
    for (const auto *extension : {".pem", ".pfx", ".p12", ".key", ".ppk"})
        if (name.size() >= std::char_traits<char>::length(extension) &&
            name.compare(name.size() - std::char_traits<char>::length(extension),
                         std::char_traits<char>::length(extension), extension) == 0) return true;
    return false;
}

inline bool IsSkippedDirectory(const fs::path &path)
{
    const auto name = LowerAscii(path.filename().string());
    static const std::set<std::string> skipped = {
        ".git", ".hg", ".svn", ".venv", "venv", "node_modules", "build", "builds",
        "target", "dist", "models", "cache", ".codex", "__pycache__"
    };
    return skipped.count(name) != 0 || IsSensitiveName(path);
}

inline bool IsTextFile(const fs::path &path)
{
    if (IsSensitiveName(path)) return false;
    const auto ext = LowerAscii(path.extension().string());
    static const std::set<std::string> allowed = {
        ".c", ".cc", ".cpp", ".cxx", ".h", ".hh", ".hpp", ".hxx", ".cs", ".go", ".java",
        ".js", ".jsx", ".ts", ".tsx", ".py", ".rs", ".ps1", ".bat", ".cmd", ".sh", ".sql",
        ".md", ".rst", ".txt", ".json", ".yaml", ".yml", ".toml", ".ini", ".cfg", ".conf",
        ".xml", ".html", ".htm", ".css", ".scss", ".less", ".csv", ".log", ".cmake", ".make",
        ".sln", ".vcxproj", ".filters", ".props", ".targets"
    };
    return allowed.count(ext) != 0;
}

inline bool IsSqliteFile(const fs::path &path)
{
    const auto ext = LowerAscii(path.extension().string());
    return !IsSensitiveName(path) && (ext == ".sqlite" || ext == ".sqlite3" || ext == ".db");
}

inline bool IsReparsePoint(const fs::path &path)
{
    const DWORD attributes = GetFileAttributesW(path.c_str());
    return attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0;
}

inline bool PathEqualsIgnoreCase(const std::wstring &left, const std::wstring &right)
{
    return left.size() == right.size() && CompareStringOrdinal(left.data(), static_cast<int>(left.size()),
        right.data(), static_cast<int>(right.size()), TRUE) == CSTR_EQUAL;
}

inline bool IsWithinRoot(const fs::path &root, const fs::path &target, bool allowRoot)
{
    const auto rootText = root.lexically_normal().wstring();
    const auto targetText = target.lexically_normal().wstring();
    if (PathEqualsIgnoreCase(rootText, targetText)) return allowRoot;
    std::wstring prefix = rootText;
    if (prefix.empty() || (prefix.back() != L'\\' && prefix.back() != L'/')) prefix.push_back(L'\\');
    return targetText.size() > prefix.size() &&
        CompareStringOrdinal(targetText.data(), static_cast<int>(prefix.size()), prefix.data(),
                             static_cast<int>(prefix.size()), TRUE) == CSTR_EQUAL;
}

inline fs::path CanonicalWorkspaceRoot(const std::string &workspace)
{
    if (workspace.empty() || workspace.size() > 32767 || workspace.find('\0') != std::string::npos)
        throw std::runtime_error("Choose a workspace folder before using workspace tools.");
    const fs::path requested(Wide(workspace));
    if (!requested.is_absolute()) throw std::runtime_error("The selected workspace must be an absolute path.");
    const DWORD attributes = GetFileAttributesW(requested.c_str());
    if (attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0)
        throw std::runtime_error("The selected workspace folder is unavailable.");
    if ((attributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0)
        throw std::runtime_error("Workspace tools do not follow a reparse-point workspace root.");
    std::error_code ec;
    const auto root = fs::canonical(requested, ec);
    if (ec || !fs::is_directory(root, ec) || ec)
        throw std::runtime_error("The selected workspace folder could not be resolved safely.");
    return root;
}

inline bool SafeRelativePath(const std::string &value, bool allowEmpty)
{
    if (value.empty()) return allowEmpty;
    if (value.size() > MaxRelativePathBytes || value.find('\0') != std::string::npos) return false;
    const fs::path relative(Wide(value));
    if (relative.is_absolute() || relative.has_root_name() || relative.has_root_directory()) return false;
    for (const auto &part : relative)
    {
        const auto text = part.wstring();
        if (text.empty() || text == L"." || text == L".." || text.find(L':') != std::wstring::npos ||
            text.find(L'\0') != std::wstring::npos || text.back() == L'.' || text.back() == L' ')
            return false;
    }
    return true;
}

inline fs::path ResolveWorkspacePath(const fs::path &root, const std::string &relativeText, bool allowRoot)
{
    if (!SafeRelativePath(relativeText, allowRoot))
        throw std::runtime_error("Workspace paths must be relative to the selected workspace.");
    if (relativeText.empty()) return root;
    const fs::path relative(Wide(relativeText));
    fs::path current = root;
    for (const auto &part : relative)
    {
        current /= part;
        const DWORD attributes = GetFileAttributesW(current.c_str());
        if (attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0)
            throw std::runtime_error("Workspace path is missing or crosses a reparse point.");
        if (IsSensitiveName(part) || ((attributes & FILE_ATTRIBUTE_DIRECTORY) && IsSkippedDirectory(part)))
            throw std::runtime_error("This workspace path is protected.");
    }
    std::error_code ec;
    const auto target = fs::canonical(current, ec);
    if (ec || !IsWithinRoot(root, target, allowRoot))
        throw std::runtime_error("Workspace path resolves outside the selected folder.");
    return target;
}

inline Json ToolSchemas()
{
    Json schemas = Json::array();
    const auto addSchema = [&schemas](const std::string &name, const std::string &description,
                                      Json properties, Json required) {
        Json parameters = Json::object();
        parameters["type"] = "object";
        parameters["properties"] = std::move(properties);
        parameters["required"] = std::move(required);
        parameters["additionalProperties"] = false;
        Json function = Json::object();
        function["name"] = name;
        function["description"] = description;
        function["parameters"] = std::move(parameters);
        Json schema = Json::object();
        schema["type"] = "function";
        schema["function"] = std::move(function);
        schemas.push_back(std::move(schema));
    };
    const Json pathProperty{{"type", "string"}, {"maxLength", MaxRelativePathBytes},
                            {"description", "Optional path relative to the selected workspace."}};
    Json listProperties = Json::object();
    addSchema("workspace_info",
        "Identify the selected local project folder and check that it is available. Use this when asked which workspace is active.",
        Json::object(), Json::array());
    listProperties["path"] = pathProperty;
    addSchema("workspace_list",
        "Use first to inspect or review a user-selected local project and discover its files. Lists safe readable entries directly inside the selected workspace or a relative subfolder; generated folders, credential-like files, hidden control directories, and reparse points are omitted.",
        std::move(listProperties), Json::array());

    Json searchProperties = Json::object();
    searchProperties["query"] = Json{{"type", "string"}, {"minLength", 2}, {"maxLength", 256}};
    searchProperties["path"] = pathProperty;
    addSchema("workspace_search",
        "Use to find a function, symbol, phrase, or setting in the user-selected local project. Searches readable text files only within the chosen folder and skips generated, hidden control, credential-like, and reparse-point paths.",
        std::move(searchProperties), Json::array({"query"}));

    Json readProperties = Json::object();
    readProperties["path"] = Json{{"type", "string"}, {"minLength", 1}, {"maxLength", MaxRelativePathBytes},
                                   {"description", "File path relative to the selected workspace."}};
    addSchema("workspace_read",
        "Use to inspect source, configuration, documentation, PDF, DOCX, XLSX, CSV, PPTX, or text in PNG/JPEG/BMP images in the selected workspace. Office files use Windows XML support; PDFs and images can use Windows OCR. Read is bounded and credential-like lines are redacted.",
        std::move(readProperties), Json::array({"path"}));
    addSchema("workspace_sqlite",
        "Query an existing SQLite database in the selected workspace. Only one read-only SELECT is allowed. Results are limited to 100 rows and credential-like lines are redacted. Requires approval.",
        Json{{"path", {{"type", "string"}, {"maxLength", MaxRelativePathBytes}}},
             {"query", {{"type", "string"}, {"minLength", 1}, {"maxLength", 4000}}}}, Json::array({"path", "query"}));
    addSchema("workspace_video_frames",
        "Inspect a local video in the selected workspace using CPU FFmpeg. Returns timestamped images for visual analysis. Use at_seconds for an exact requested time, or count and a time range for sampling. Requires Vision. Audio is not analyzed. Requires approval.",
        Json{{"path", {{"type", "string"}, {"maxLength", MaxRelativePathBytes}}},
             {"count", {{"type", "integer"}, {"minimum", 1}, {"maximum", 8}}},
             {"start_seconds", {{"type", "number"}, {"minimum", 0}}},
             {"end_seconds", {{"type", "number"}, {"minimum", 0}}},
             {"at_seconds", {{"type", "number"}, {"minimum", 0}}}}, Json::array({"path"}));
    addSchema("workspace_transcribe",
        "Transcribe a local 16 kHz mono 16-bit PCM WAV of up to 120 seconds using the configured local Whisper executable and model. Requires approval.",
        Json{{"path", {{"type", "string"}, {"maxLength", MaxRelativePathBytes}}}}, Json::array({"path"}));
    addSchema("workspace_semantic",
        "Index up to 20 selected workspace text files or search their encrypted local semantic index. Requires a saved Hugging Face account and embedding model. Sends redacted excerpts or the query to Hugging Face and may incur charges. Use action index with paths, or search with query. Rebuild after files change.",
        Json{{"action", {{"type", "string"}, {"enum", Json::array({"index", "search"})}}},
             {"account", {{"type", "string"}, {"maxLength", 48}}},
             {"model", {{"type", "string"}, {"maxLength", 128}}},
             {"paths", {{"type", "array"}, {"minItems", 1}, {"maxItems", 20}, {"items", {{"type", "string"}, {"maxLength", MaxRelativePathBytes}}}}},
             {"query", {{"type", "string"}, {"maxLength", 1000}}}}, Json::array({"action", "account", "model"}));
    addSchema("workspace_tail", "Read the last lines of a workspace log or text file. Large files are read from the end. Credential-like lines are redacted.",
        Json{{"path", {{"type", "string"}, {"maxLength", MaxRelativePathBytes}}},
             {"lines", {{"type", "integer"}, {"minimum", 1}, {"maximum", 200}}}}, Json::array({"path"}));
    Json editProperties = Json::object();
    editProperties["path"] = Json{{"type", "string"}, {"minLength", 1}, {"maxLength", MaxRelativePathBytes}};
    editProperties["old_text"] = Json{{"type", "string"}, {"minLength", 1}, {"maxLength", MaxReadBytes}};
    editProperties["new_text"] = Json{{"type", "string"}, {"maxLength", MaxReadBytes}};
    addSchema("workspace_edit",
        "Replace one exact, unique text occurrence in an existing source file in the selected workspace. Read the file first. The user must approve the change; a verified backup is saved before writing.",
        std::move(editProperties), Json::array({"path", "old_text", "new_text"}));
    Json createProperties = Json::object();
    createProperties["path"] = Json{{"type", "string"}, {"minLength", 1}, {"maxLength", MaxRelativePathBytes}};
    createProperties["text"] = Json{{"type", "string"}, {"maxLength", MaxReadBytes}};
    addSchema("workspace_create",
        "Create a new source or text file in an existing directory of the selected workspace. Requires user approval and never overwrites an existing file.",
        std::move(createProperties), Json::array({"path", "text"}));
    Json runProperties = Json::object();
    runProperties["program"] = Json{{"type", "string"}, {"enum", Json::array({"python", "node", "cmake", "ctest", "dotnet", "git"})}};
    runProperties["args"] = Json{{"type", "array"}, {"items", {{"type", "string"}}}, {"maxItems", 32}};
    runProperties["cwd"] = Json{{"type", "string"}, {"maxLength", MaxRelativePathBytes}};
    addSchema("workspace_run",
        "Run a development command in the selected workspace after explicit user approval. Provide a program name and separate arguments. The process runs hidden, without a shell, with a 60-second limit. Use it for builds and tests.",
        std::move(runProperties), Json::array({"program", "args"}));
    addSchema("workspace_shell",
        "Run a PowerShell command on Windows in the selected workspace. This can access the wider system and network. Review the complete command before approval. Runs hidden with a 60-second limit.",
        Json{{"command", {{"type", "string"}, {"minLength", 1}, {"maxLength", 16000}}},
             {"cwd", {{"type", "string"}, {"maxLength", MaxRelativePathBytes}}}}, Json::array({"command"}));
    addSchema("workspace_git", "Inspect Git status, commit selected files, push an explicit remote and branch, or create a GitHub pull request using the configured GitHub token. Writes require approval.",
        Json{{"action", {{"type", "string"}, {"enum", Json::array({"status", "commit", "push", "pull_request"})}}},
             {"paths", {{"type", "array"}, {"items", {{"type", "string"}}}, {"maxItems", 32}}},
             {"message", {{"type", "string"}, {"maxLength", 1000}}},
             {"remote", {{"type", "string"}, {"maxLength", 80}}},
             {"branch", {{"type", "string"}, {"maxLength", 160}}},
             {"repository", {{"type", "string"}, {"maxLength", 160}}},
             {"base", {{"type", "string"}, {"maxLength", 160}}},
             {"body", {{"type", "string"}, {"maxLength", 8000}}}}, Json::array({"action"}));
    return schemas;
}

inline bool ToolArgumentsValid(const std::string &name, const Json &arguments, std::string *failure = nullptr)
{
    const auto fail = [&](const char *why) { if (failure) *failure = why; return false; };
    if (!arguments.is_object()) return fail("Workspace tool arguments must be a JSON object.");
    const auto validPath = [&](bool allowEmpty) {
        if (!arguments.contains("path")) return allowEmpty;
        if (!arguments["path"].is_string()) return false;
        return SafeRelativePath(arguments["path"].get<std::string>(), allowEmpty);
    };
    if (name == "workspace_info") return arguments.empty() ? true : fail("workspace_info takes no arguments.");
    if (name == "workspace_git")
    {
        if (!arguments.contains("action") || !arguments["action"].is_string()) return fail("Git action is required.");
        const auto action = arguments["action"].get<std::string>();
        const auto text = [&](const char *key, size_t max) {
            return arguments.contains(key) && arguments[key].is_string() &&
                !arguments[key].get_ref<const std::string &>().empty() &&
                arguments[key].get_ref<const std::string &>().size() <= max &&
                arguments[key].get_ref<const std::string &>().find('\0') == std::string::npos;
        };
        const auto ref = [&](const char *key) {
            if (!text(key, 160)) return false;
            const auto v = arguments[key].get<std::string>();
            return v.front() != '-' && v.find("..") == std::string::npos &&
                v.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._/-") == std::string::npos;
        };
        if (action == "status") return arguments.size() == 1;
        if (action == "push") return arguments.size() == 3 && ref("remote") && ref("branch");
        if (action == "pull_request") return arguments.size() == 6 && ref("base") && ref("branch") &&
            text("repository", 160) && text("message", 1000) && text("body", 8000);
        if (action == "commit" && arguments.size() == 3 && text("message", 1000) &&
            arguments.contains("paths") && arguments["paths"].is_array() &&
            !arguments["paths"].empty() && arguments["paths"].size() <= 32)
        {
            for (const auto &path : arguments["paths"])
                if (!path.is_string() || !SafeRelativePath(path.get<std::string>(), false) ||
                    IsSensitiveName(fs::path(Wide(path.get<std::string>())))) return false;
            return true;
        }
        return fail("Git action requires explicit valid paths, remote/branch, or pull-request fields.");
    }
    if (name == "workspace_list")
        return arguments.size() <= 1 && validPath(true) ? true : fail("workspace_list accepts only an optional relative path.");
    if (name == "workspace_video_frames")
    {
        if (!arguments.contains("path") || !validPath(false) || arguments.size() > 4 ||
            (arguments.contains("at_seconds") && arguments.size() != 2))
            return fail("Provide a safe relative video path and either a timestamp or sampling settings.");
        for (auto it = arguments.begin(); it != arguments.end(); ++it)
        {
            if (it.key() == "path") continue;
            if (it.key() == "count") {
                if (!it.value().is_number_integer() || it.value() < 1 || it.value() > 8) return false;
            } else if (it.key() == "start_seconds" || it.key() == "end_seconds" || it.key() == "at_seconds") {
                if (!it.value().is_number() || it.value().get<double>() < 0 || it.value().get<double>() > 1e9) return false;
            } else return false;
        }
        return !arguments.contains("end_seconds") || arguments["end_seconds"].get<double>() > arguments.value("start_seconds", 0.0);
    }
    if (name == "workspace_read" || name == "workspace_transcribe")
        return arguments.size() == 1 && arguments.contains("path") && arguments["path"].is_string() &&
            SafeRelativePath(arguments["path"].get<std::string>(), false)
            ? true : fail("workspace_read requires one safe relative file path.");
    if (name == "workspace_sqlite")
    {
        if (arguments.size() != 2 || !arguments.contains("path") || !validPath(false) ||
            !arguments.contains("query") || !arguments["query"].is_string())
            return fail("Provide a safe relative database path and a read-only SQL query.");
        const auto &query = arguments["query"].get_ref<const std::string &>();
        return (!query.empty() && query.size() <= 4000 && query.find('\0') == std::string::npos) ||
            fail("SQL must be a nonempty string of at most 4000 bytes.");
    }
    if (name == "workspace_semantic")
    {
        if (arguments.size() != 4 || !arguments.contains("action") || !arguments["action"].is_string() ||
            !arguments.contains("account") || !arguments["account"].is_string() ||
            !arguments.contains("model") || !arguments["model"].is_string())
            return fail("Provide action, account, model, and either paths or query.");
        const auto &account = arguments["account"].get_ref<const std::string &>();
        const auto &model = arguments["model"].get_ref<const std::string &>();
        if (account.empty() || account.size() > 48 || model.empty() || model.size() > 128 ||
            account.find_first_of("\r\n") != std::string::npos || model.find_first_of("\r\n") != std::string::npos)
            return fail("Invalid account or embedding model.");
        if (arguments["action"] == "search")
            return (arguments.contains("query") && arguments["query"].is_string() &&
                !arguments["query"].get_ref<const std::string &>().empty() &&
                arguments["query"].get_ref<const std::string &>().size() <= 1000) || fail("Provide a bounded search query.");
        if (arguments["action"] != "index" || !arguments.contains("paths") || !arguments["paths"].is_array() ||
            arguments["paths"].empty() || arguments["paths"].size() > 20) return fail("Provide one to twenty paths for indexing.");
        for (const auto &path : arguments["paths"])
            if (!path.is_string() || !SafeRelativePath(path.get<std::string>(), false)) return fail("Invalid workspace path.");
        return true;
    }
    if (name == "workspace_tail")
        return (arguments.size() >= 1 && arguments.size() <= 2 && arguments.contains("path") && validPath(false) &&
            (arguments.size() == 1 || (arguments.contains("lines") && arguments["lines"].is_number_integer() &&
             arguments["lines"] >= 1 && arguments["lines"] <= 200))) || fail("Use a relative path and 1-200 lines.");
    if (name == "workspace_shell")
    {
        if (arguments.size() < 1 || arguments.size() > 2 || !arguments.contains("command") ||
            !arguments["command"].is_string() || (arguments.size() == 2 && !arguments.contains("cwd")))
            return fail("Provide a PowerShell command and optional workspace-relative cwd.");
        const auto &command = arguments["command"].get_ref<const std::string &>();
        if (command.empty() || command.size() > 16000 || command.find('\0') != std::string::npos ||
            (arguments.contains("cwd") && (!arguments["cwd"].is_string() ||
                !SafeRelativePath(arguments["cwd"].get<std::string>(), true))))
            return fail("Invalid PowerShell command or workspace directory.");
        return true;
    }
    if (name == "workspace_run")
    {
        if (arguments.size() < 2 || arguments.size() > 3 || !arguments.contains("program") ||
            !arguments["program"].is_string() || !arguments.contains("args") || !arguments["args"].is_array() ||
            arguments["args"].size() > 32 || (arguments.size() == 3 && !arguments.contains("cwd")))
            return fail("workspace_run requires a program, an argument array, and optional relative cwd.");
        const auto program = arguments["program"].get<std::string>();
        static const std::set<std::string> allowed = {"python", "node", "cmake", "ctest", "dotnet", "git"};
        if (!allowed.count(program) || !validPath(true)) return fail("Invalid program or workspace directory.");
        for (const auto &arg : arguments["args"])
            if (!arg.is_string() || arg.get_ref<const std::string &>().size() > 2048 ||
                arg.get_ref<const std::string &>().find('\0') != std::string::npos)
                return fail("Command arguments must be bounded strings without NUL characters.");
        return true;
    }
    if (name == "workspace_edit" || name == "workspace_create")
    {
        const bool edit = name == "workspace_edit";
        if (arguments.size() != (edit ? 3u : 2u) || !arguments.contains("path") ||
            !arguments["path"].is_string() || !SafeRelativePath(arguments["path"].get<std::string>(), false))
            return fail("Workspace changes require a safe relative file path.");
        for (const char *key : (edit ? std::vector<const char *>{"old_text", "new_text"} :
                                       std::vector<const char *>{"text"}))
            if (!arguments.contains(key) || !arguments[key].is_string() ||
                arguments[key].get_ref<const std::string &>().size() > MaxReadBytes ||
                arguments[key].get_ref<const std::string &>().find('\0') != std::string::npos)
                return fail("Workspace change text is invalid or too large.");
        if (edit && arguments["old_text"].get_ref<const std::string &>().empty())
            return fail("workspace_edit requires nonempty old_text.");
        return true;
    }
    if (name == "workspace_search")
    {
        if (arguments.size() < 1 || arguments.size() > 2 || !arguments.contains("query") ||
            !arguments["query"].is_string()) return fail("workspace_search requires a query and optional relative path.");
        const auto query = arguments["query"].get<std::string>();
        if (query.size() < 2 || query.size() > 256 || query.find('\0') != std::string::npos)
            return fail("workspace_search query must be 2–256 characters.");
        if (!validPath(true)) return fail("workspace_search path must be relative to the selected workspace.");
        return true;
    }
    return fail("Workspace tool is not registered.");
}

inline std::string RelativeName(const fs::path &root, const fs::path &path)
{
    const auto relative = path.lexically_relative(root).generic_wstring();
    if (relative.empty()) return {};
    const int size = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, relative.data(),
                                         static_cast<int>(relative.size()), nullptr, 0, nullptr, nullptr);
    if (size <= 0) throw std::runtime_error("Workspace path could not be encoded as UTF-8.");
    std::string result(static_cast<std::size_t>(size), '\0');
    if (!WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, relative.data(),
                             static_cast<int>(relative.size()), result.data(), size, nullptr, nullptr))
        throw std::runtime_error("Workspace path could not be encoded as UTF-8.");
    return result;
}

inline bool IsCredentialContentLine(const std::string &line)
{
    const auto lower = LowerAscii(line);
    for (const auto *term : {"api_key", "api-key", "apikey", "api_token", "access_token", "refresh_token",
                             "auth_token", "authorization", "password", "passwd", "client_secret",
                             "client-secret", "private_key", "secret_key", "hf_token", "github_token",
                             "\"token\"", "token:", "token=", "credential"})
        if (lower.find(term) != std::string::npos) return true;
    for (const auto *prefix : {"ghp_", "github_pat_", "hf_", "xoxb-", "xoxp-", "sk-"})
    {
        auto at = lower.find(prefix);
        while (at != std::string::npos)
        {
            const auto begin = at + std::char_traits<char>::length(prefix);
            std::size_t length = 0;
            while (begin + length < lower.size() &&
                   (std::isalnum(static_cast<unsigned char>(lower[begin + length])) ||
                    lower[begin + length] == '-' || lower[begin + length] == '_')) ++length;
            if (length >= 16) return true;
            at = lower.find(prefix, at + 1);
        }
    }
    return false;
}

inline std::string RedactCredentialLines(const std::string &contents)
{
    std::istringstream input(contents);
    std::ostringstream output;
    std::string line;
    bool insidePrivateKey = false;
    while (std::getline(input, line))
    {
        const auto lower = LowerAscii(line);
        const bool privateKeyStart = lower.find("-----begin ") != std::string::npos &&
            (lower.find("private key") != std::string::npos || lower.find("rsa private") != std::string::npos ||
             lower.find("ec private") != std::string::npos || lower.find("openssh private") != std::string::npos);
        if (insidePrivateKey || privateKeyStart)
        {
            output << "[private key material redacted]\n";
            if (privateKeyStart) insidePrivateKey = true;
            if (lower.find("-----end ") != std::string::npos) insidePrivateKey = false;
        }
        else if (IsCredentialContentLine(line))
            output << "[credential-like line redacted]\n";
        else
            output << line << '\n';
    }
    if (contents.empty()) return {};
    auto safe = output.str();
    if (!contents.empty() && contents.back() != '\n' && !safe.empty()) safe.pop_back();
    return safe;
}

inline std::string ListFiles(const fs::path &root, const std::string &pathText)
{
    const auto folder = ResolveWorkspacePath(root, pathText, true);
    std::error_code ec;
    if (!fs::is_directory(folder, ec) || ec) throw std::runtime_error("workspace_list path is not a directory.");
    std::vector<std::string> entries;
    std::size_t visited = 0;
    fs::directory_iterator it(folder, fs::directory_options::skip_permission_denied, ec), end;
    for (; !ec && it != end && entries.size() < MaxListEntries && visited < MaxListEntriesScanned;
         it.increment(ec), ++visited)
    {
        const auto item = it->path();
        const auto name = item.filename().string();
        if (IsSensitiveName(item) || IsReparsePoint(item)) continue;
        std::error_code itemError;
        if (it->is_directory(itemError))
        {
            if (!itemError && !IsSkippedDirectory(item)) entries.push_back(RelativeName(root, item) + "/");
            continue;
        }
        if (!itemError && it->is_regular_file(itemError) && !itemError && (IsTextFile(item) || IsSqliteFile(item) ||
            LowerAscii(item.extension().string()) == ".wav" || maya_agent_document::Supported(item)))
        {
            const auto size = it->file_size(itemError);
            if (!itemError && size <= (maya_agent_document::Supported(item) ? 16 * 1024 * 1024 : MaxReadBytes)) entries.push_back(RelativeName(root, item));
        }
        (void)name;
    }
    std::sort(entries.begin(), entries.end());
    std::ostringstream result;
    result << "Workspace entries in '" << RelativeName(root, folder) << "' (" << entries.size() << "):\n";
    std::size_t resultBytes = static_cast<std::size_t>(result.tellp());
    for (const auto &entry : entries)
    {
        const auto line = "- " + entry + "\n";
        if (resultBytes + line.size() > MaxToolResultBytes) break;
        result << line;
        resultBytes += line.size();
    }
    if (entries.size() == MaxListEntries || visited >= MaxListEntriesScanned || resultBytes >= MaxToolResultBytes - 80)
        result << "Further entries were omitted at the safety limit.\n";
    return result.str();
}

inline std::string ReadTextFile(const fs::path &root, const std::string &pathText)
{
    const auto file = ResolveWorkspacePath(root, pathText, false);
    std::error_code ec;
    if (!fs::is_regular_file(file, ec) || ec || !IsTextFile(file))
        throw std::runtime_error("workspace_read accepts only recognized text and source files.");
    const auto size = fs::file_size(file, ec);
    if (ec || size > MaxReadBytes) throw std::runtime_error("Workspace file exceeds the 128 KiB read limit.");
    std::ifstream input(file, std::ios::binary);
    if (!input) throw std::runtime_error("Could not read the selected workspace file.");
    std::string contents(static_cast<std::size_t>(size), '\0');
    if (size && !input.read(contents.data(), static_cast<std::streamsize>(size)))
        throw std::runtime_error("Workspace file could not be read completely.");
    if (contents.find('\0') != std::string::npos)
        throw std::runtime_error("Workspace file contains binary data and was not returned.");
    return "Workspace file: " + RelativeName(root, file) + "\n---\n" + RedactCredentialLines(contents);
}

inline std::string TailTextFile(const fs::path &root, const std::string &pathText, int lines)
{
    const auto file = ResolveWorkspacePath(root, pathText, false);
    std::error_code ec;
    if (!fs::is_regular_file(file, ec) || ec || !IsTextFile(file) || lines < 1 || lines > 200)
        throw std::runtime_error("Tail requires a recognized workspace text file and 1-200 lines.");
    std::ifstream input(file, std::ios::binary | std::ios::ate);
    if (!input) throw std::runtime_error("Could not open the log.");
    const auto end = input.tellg();
    if (end < 0) throw std::runtime_error("Could not read the log size.");
    const auto count = static_cast<std::streamoff>(std::min<std::streamoff>(end, MaxReadBytes));
    input.seekg(end - count);
    std::string contents(static_cast<size_t>(count), '\0');
    if (count && !input.read(contents.data(), count)) throw std::runtime_error("Could not read the log.");
    if (contents.find('\0') != std::string::npos) throw std::runtime_error("The log is binary.");
    // Drop a partial first line when the bounded read starts inside the file.
    if (end > count) {
        const auto first = contents.find('\n');
        contents = first == std::string::npos ? std::string() : contents.substr(first + 1);
        // A private key block may have begun before the window. Fail closed if its end is present.
        const auto endKey = LowerAscii(contents).find("-----end ");
        const auto startKey = LowerAscii(contents).find("-----begin ");
        if (endKey != std::string::npos && (startKey == std::string::npos || endKey < startKey))
        {
            const auto newline = contents.find('\n', endKey);
            contents.erase(0, newline == std::string::npos ? contents.size() : newline + 1);
        }
    }
    auto safe = RedactCredentialLines(contents);
    size_t pos = safe.size();
    if (pos && safe.back() == '\n') --pos;
    for (int n = 0; n < lines && pos; ++n) {
        const auto previous = safe.rfind('\n', pos - 1);
        if (previous == std::string::npos) { pos = 0; break; }
        pos = previous;
    }
    if (pos && safe[pos] == '\n') ++pos;
    auto tail = safe.substr(pos);
    if (tail.size() > MaxToolResultBytes - 512) tail = tail.substr(tail.size() - (MaxToolResultBytes - 512));
    return "Workspace tail: " + pathText + "\n" + tail;
}

inline std::string SearchFiles(const fs::path &root, const std::string &query, const std::string &pathText)
{
    const auto start = ResolveWorkspacePath(root, pathText, true);
    std::error_code ec;
    if (!fs::is_directory(start, ec) || ec) throw std::runtime_error("workspace_search path is not a directory.");
    if (query.find_first_of("\r\n") != std::string::npos)
        throw std::runtime_error("Workspace search query must be a single line.");
    const auto needle = LowerAscii(query);
    std::vector<std::pair<fs::path, int>> pending{{start, 0}};
    std::size_t scanned = 0, bytesRead = 0, matches = 0, visited = 0, resultBytes = 0;
    std::ostringstream result;
    result << "Workspace search results:\n";
    resultBytes = static_cast<std::size_t>(result.tellp());
    bool resultLimit = false;
    while (!pending.empty() && scanned < MaxSearchFiles && bytesRead < MaxSearchBytes &&
           matches < MaxSearchMatches && visited < MaxSearchEntriesScanned && !resultLimit)
    {
        auto current = std::move(pending.back());
        pending.pop_back();
        fs::directory_iterator it(current.first, fs::directory_options::skip_permission_denied, ec), end;
        for (; !ec && it != end && scanned < MaxSearchFiles && bytesRead < MaxSearchBytes &&
               matches < MaxSearchMatches && visited < MaxSearchEntriesScanned && !resultLimit;
             it.increment(ec), ++visited)
        {
            const auto item = it->path();
            if (IsSensitiveName(item) || IsReparsePoint(item)) continue;
            std::error_code itemError;
            if (it->is_directory(itemError))
            {
                if (!itemError && current.second < MaxSearchDepth && !IsSkippedDirectory(item))
                    pending.emplace_back(item, current.second + 1);
                continue;
            }
            if (itemError || !it->is_regular_file(itemError) || itemError || !IsTextFile(item)) continue;
            ++scanned;
            const auto size = it->file_size(itemError);
            if (itemError || size > MaxReadBytes || size > MaxSearchBytes - bytesRead) continue;
            std::ifstream input(item, std::ios::binary);
            if (!input) continue;
            std::string contents(static_cast<std::size_t>(size), '\0');
            if (size && !input.read(contents.data(), static_cast<std::streamsize>(size))) continue;
            bytesRead += static_cast<std::size_t>(size);
            if (contents.find('\0') != std::string::npos) continue;
            std::istringstream lines(contents);
            std::string line;
            std::size_t lineNumber = 0;
            bool insidePrivateKey = false;
            while (std::getline(lines, line) && matches < MaxSearchMatches)
            {
                ++lineNumber;
                const auto lower = LowerAscii(line);
                const bool privateKeyStart = lower.find("-----begin ") != std::string::npos &&
                    (lower.find("private key") != std::string::npos || lower.find("rsa private") != std::string::npos ||
                     lower.find("ec private") != std::string::npos || lower.find("openssh private") != std::string::npos);
                if (insidePrivateKey || privateKeyStart)
                {
                    if (lower.find("-----end ") != std::string::npos) insidePrivateKey = false;
                    else if (privateKeyStart) insidePrivateKey = true;
                    continue;
                }
                if (IsCredentialContentLine(line)) continue;
                if (LowerAscii(line).find(needle) == std::string::npos) continue;
                if (line.size() > 400) line.resize(400);
                const auto match = RelativeName(root, item) + ':' + std::to_string(lineNumber) + ": " + line + '\n';
                if (resultBytes + match.size() > MaxToolResultBytes)
                {
                    resultLimit = true;
                    break;
                }
                result << match;
                resultBytes += match.size();
                ++matches;
            }
        }
    }
    if (matches == 0) result << "No matching text lines found in the selected workspace.\n";
    if (scanned == MaxSearchFiles || bytesRead >= MaxSearchBytes || matches == MaxSearchMatches ||
        visited >= MaxSearchEntriesScanned || resultLimit)
        result << "Search stopped at a safety limit; narrow the folder or query for more results.\n";
    return result.str();
}

inline std::string ChangeTextFile(const fs::path &root, const Json &arguments, bool create)
{
    const auto relative = arguments.at("path").get<std::string>();
    const fs::path rel(Wide(relative));
    if (!IsTextFile(rel) || IsSensitiveName(rel))
        throw std::runtime_error("Only recognized non-credential text files may be changed.");
    for (const auto &part : rel.parent_path())
        if (IsSkippedDirectory(part)) throw std::runtime_error("This workspace directory is protected.");
    const auto parent = rel.has_parent_path()
        ? ResolveWorkspacePath(root, Utf8(rel.parent_path().generic_wstring()), true) : root;
    const auto file = parent / rel.filename();
    if (!IsWithinRoot(root, file, false)) throw std::runtime_error("File is outside the workspace.");
    if (!create) (void)ResolveWorkspacePath(root, relative, false);
    HANDLE handle = CreateFileW(file.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr,
        create ? CREATE_NEW : OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (handle == INVALID_HANDLE_VALUE) throw std::runtime_error("Could not open the file exclusively; it may already exist.");
    struct Close { HANDLE h; ~Close() { if (h != INVALID_HANDLE_VALUE) CloseHandle(h); } } close{handle};
    BY_HANDLE_FILE_INFORMATION info{};
    if (!GetFileInformationByHandle(handle, &info) ||
        (info.dwFileAttributes & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY)) || info.nNumberOfLinks != 1)
        throw std::runtime_error("Workspace changes do not follow links or modify linked files.");
    const auto writeAll = [](HANDLE h, const std::string &text) {
        LARGE_INTEGER zero{};
        if (!SetFilePointerEx(h, zero, nullptr, FILE_BEGIN)) return false;
        DWORD written = 0;
        return (text.empty() || (WriteFile(h, text.data(), static_cast<DWORD>(text.size()), &written, nullptr) &&
                written == text.size())) && SetEndOfFile(h) && FlushFileBuffers(h);
    };
    if (create)
    {
        if (!writeAll(handle, arguments.at("text").get<std::string>()))
            throw std::runtime_error("New file could not be written completely.");
        return "Created " + relative + ".";
    }
    LARGE_INTEGER size{};
    if (!GetFileSizeEx(handle, &size) || size.QuadPart < 0 || size.QuadPart > MaxReadBytes)
        throw std::runtime_error("File exceeds the workspace edit limit.");
    std::string original(static_cast<size_t>(size.QuadPart), '\0');
    DWORD read = 0;
    if (!original.empty() && (!ReadFile(handle, original.data(), static_cast<DWORD>(original.size()), &read, nullptr) ||
        read != original.size())) throw std::runtime_error("Could not read the file completely.");
    if (original.find('\0') != std::string::npos) throw std::runtime_error("Cannot edit binary data.");
    const auto oldText = arguments.at("old_text").get<std::string>();
    const auto at = original.find(oldText);
    if (at == std::string::npos || original.find(oldText, at + oldText.size()) != std::string::npos)
        throw std::runtime_error("old_text must match exactly once. Read the file again.");
    auto changed = original;
    changed.replace(at, oldText.size(), arguments.at("new_text").get<std::string>());
    if (changed.size() > MaxReadBytes) throw std::runtime_error("Edited file exceeds the workspace edit limit.");

    wchar_t temp[MAX_PATH + 1]{};
    if (!GetTempPathW(MAX_PATH, temp)) throw std::runtime_error("Cannot locate a backup directory.");
    SYSTEMTIME now{};
    GetSystemTime(&now);
    wchar_t timestamp[32]{};
    swprintf_s(timestamp, L"%04u%02u%02u-%02u%02u%02u-%03u", now.wYear, now.wMonth, now.wDay,
               now.wHour, now.wMinute, now.wSecond, now.wMilliseconds);
    const auto stamp = std::wstring(timestamp) + L"-" + std::to_wstring(GetCurrentProcessId()) +
        L"-" + std::to_wstring(GetCurrentThreadId());
    const fs::path backup = fs::path(temp) / (L"maya-workspace-" + stamp + L".bak");
    if (IsWithinRoot(root, backup.lexically_normal(), true))
        throw std::runtime_error("The backup directory must be outside the workspace.");
    HANDLE saved = CreateFileW(backup.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, CREATE_NEW,
                               FILE_ATTRIBUTE_NORMAL, nullptr);
    if (saved == INVALID_HANDLE_VALUE) throw std::runtime_error("Cannot create a unique workspace backup.");
    Close closeSaved{saved};
    if (!writeAll(saved, original)) throw std::runtime_error("Cannot write the workspace backup.");
    LARGE_INTEGER zero{};
    std::string verified(original.size(), '\0');
    if (!SetFilePointerEx(saved, zero, nullptr, FILE_BEGIN) ||
        (!verified.empty() && (!ReadFile(saved, verified.data(), static_cast<DWORD>(verified.size()), &read, nullptr) ||
                              read != verified.size())) || verified != original)
        throw std::runtime_error("Workspace backup verification failed; original was not changed.");
    if (!writeAll(handle, changed))
    {
        const bool restored = writeAll(handle, original);
        throw std::runtime_error(std::string("Edit failed. ") + (restored ? "Original restored. " : "Restore failed. ") +
                                 "Backup: " + Utf8(backup.wstring()));
    }
    return "Updated " + relative + ". Verified backup: " + Utf8(backup.wstring());
}

inline fs::path FindDevelopmentProgram(const std::string &program)
{
    if (program == "powershell")
    {
        wchar_t system[MAX_PATH]{};
        const auto size = GetSystemDirectoryW(system, MAX_PATH);
        if (!size || size >= MAX_PATH) throw std::runtime_error("Windows system directory is unavailable.");
        const auto exe = fs::path(system) / L"WindowsPowerShell" / L"v1.0" / L"powershell.exe";
        DWORD type = 0;
        if (!GetBinaryTypeW(exe.c_str(), &type)) throw std::runtime_error("Windows PowerShell is unavailable.");
        return exe;
    }
    const DWORD length = GetEnvironmentVariableW(L"PATH", nullptr, 0);
    if (!length || length > 32767) throw std::runtime_error("The development program PATH is unavailable.");
    std::wstring path(length, L'\0');
    if (!GetEnvironmentVariableW(L"PATH", path.data(), length)) throw std::runtime_error("Could not read PATH.");
    path.resize(wcslen(path.c_str()));
    std::wistringstream directories(path);
    std::wstring directory;
    while (std::getline(directories, directory, L';'))
    {
        if (directory.size() > 1 && directory.front() == L'"' && directory.back() == L'"')
            directory = directory.substr(1, directory.size() - 2);
        const fs::path folder(directory);
        if (!folder.is_absolute()) continue;
        const auto exe = folder / (Wide(program) + L".exe");
        DWORD type = 0;
        if (GetBinaryTypeW(exe.c_str(), &type) && (type == SCS_64BIT_BINARY || type == SCS_32BIT_BINARY))
            return exe;
    }
    throw std::runtime_error("The requested development program was not found on the absolute PATH.");
}

inline std::string RunDevelopmentTool(const fs::path &root, const Json &arguments, const std::atomic_bool *cancelled,
                                      const fs::path &executableOverride = {},
                                      const std::map<std::wstring, std::wstring> &environment = {},
                                      const std::string &inputText = {}, DWORD timeoutMs = 60000)
{
    const auto cwd = ResolveWorkspacePath(root, arguments.value("cwd", std::string()), true);
    std::error_code ec;
    if (!fs::is_directory(cwd, ec) || ec) throw std::runtime_error("Command directory is unavailable.");
    const auto exe = executableOverride.empty() ? FindDevelopmentProgram(arguments.at("program").get<std::string>()) : executableOverride;
    std::wstring command = maya_agent_mcp_stdio::QuoteWindowsArgument(exe.wstring());
    for (const auto &arg : arguments.at("args"))
        command += L" " + maya_agent_mcp_stdio::QuoteWindowsArgument(Wide(arg.get<std::string>()));
    if (command.size() > 30000) throw std::runtime_error("Command line is too long.");

    SECURITY_ATTRIBUTES security{sizeof(security), nullptr, TRUE};
    HANDLE readPipe = nullptr, writePipe = nullptr;
    if (!CreatePipe(&readPipe, &writePipe, &security, 0))
        throw std::runtime_error("Could not create command output pipe.");
    struct Handle { HANDLE h; ~Handle() { if (h && h != INVALID_HANDLE_VALUE) CloseHandle(h); } } read{readPipe}, write{writePipe};
    if (!SetHandleInformation(readPipe, HANDLE_FLAG_INHERIT, 0))
        throw std::runtime_error("Could not protect the command output pipe.");
    HANDLE inputRead = nullptr, inputWrite = nullptr;
    if (!inputText.empty()) {
        if (inputText.size() > 4096 || !CreatePipe(&inputRead, &inputWrite, &security, 0))
            throw std::runtime_error("Could not create the command input pipe.");
        if (!SetHandleInformation(inputWrite, HANDLE_FLAG_INHERIT, 0)) {
            CloseHandle(inputRead); CloseHandle(inputWrite);
            throw std::runtime_error("Could not protect the command input pipe.");
        }
    } else inputRead = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &security, OPEN_EXISTING, 0, nullptr);
    Handle input{inputRead}, inputWriter{inputWrite};
    Handle job{CreateJobObjectW(nullptr, nullptr)};
    if (input.h == INVALID_HANDLE_VALUE || !job.h) throw std::runtime_error("Could not create the command job.");
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
    limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if (!SetInformationJobObject(job.h, JobObjectExtendedLimitInformation, &limits, sizeof(limits)))
        throw std::runtime_error("Could not configure the command job.");
    SIZE_T attributeBytes = 0;
    InitializeProcThreadAttributeList(nullptr, 1, 0, &attributeBytes);
    std::vector<unsigned char> attributeStorage(attributeBytes);
    auto attributes = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(attributeStorage.data());
    if (!attributeBytes || !InitializeProcThreadAttributeList(attributes, 1, 0, &attributeBytes))
        throw std::runtime_error("Could not initialize the command handle list.");
    struct Attributes { LPPROC_THREAD_ATTRIBUTE_LIST p; ~Attributes() { DeleteProcThreadAttributeList(p); } } cleanup{attributes};
    HANDLE inherited[] = {input.h, writePipe};
    if (!UpdateProcThreadAttribute(attributes, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
                                   inherited, sizeof(inherited), nullptr, nullptr))
        throw std::runtime_error("Could not restrict command handle inheritance.");
    STARTUPINFOEXW startup{};
    startup.StartupInfo.cb = sizeof(startup);
    startup.StartupInfo.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    startup.StartupInfo.wShowWindow = SW_HIDE;
    startup.StartupInfo.hStdInput = input.h;
    startup.StartupInfo.hStdOutput = writePipe;
    startup.StartupInfo.hStdError = writePipe;
    startup.lpAttributeList = attributes;
    std::vector<std::wstring> envEntries;
    std::vector<wchar_t> envBlock;
    if (!environment.empty()) {
        LPWCH current = GetEnvironmentStringsW();
        if (!current) throw std::runtime_error("Could not read the command environment.");
        for (const wchar_t *entry = current; *entry; entry += wcslen(entry) + 1) {
            std::wstring item(entry);
            bool overridden = false;
            for (const auto &kv : environment)
                if (item.size() > kv.first.size() && item[kv.first.size()] == L'=' &&
                    _wcsnicmp(item.c_str(), kv.first.c_str(), kv.first.size()) == 0) { overridden = true; break; }
            if (!overridden) envEntries.push_back(std::move(item));
        }
        FreeEnvironmentStringsW(current);
        for (const auto &kv : environment) envEntries.push_back(kv.first + L"=" + kv.second);
        std::sort(envEntries.begin(), envEntries.end(), [](const auto &a, const auto &b) { return _wcsicmp(a.c_str(), b.c_str()) < 0; });
        for (const auto &entry : envEntries) { envBlock.insert(envBlock.end(), entry.begin(), entry.end()); envBlock.push_back(0); }
        envBlock.push_back(0);
    }
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(exe.c_str(), command.data(), nullptr, nullptr, TRUE,
                        CREATE_NO_WINDOW | CREATE_SUSPENDED | EXTENDED_STARTUPINFO_PRESENT | CREATE_UNICODE_ENVIRONMENT,
                        envBlock.empty() ? nullptr : envBlock.data(), cwd.c_str(), &startup.StartupInfo, &process))
        throw std::runtime_error("Could not start the approved development command.");
    Handle processHandle{process.hProcess}, threadHandle{process.hThread};
    if (!AssignProcessToJobObject(job.h, process.hProcess))
    {
        TerminateProcess(process.hProcess, 1); // Only the child created above, still suspended.
        throw std::runtime_error("Could not contain the development command.");
    }
    if (ResumeThread(process.hThread) == static_cast<DWORD>(-1))
        throw std::runtime_error("Could not resume the contained development command.");
    CloseHandle(write.h); write.h = nullptr;
    if (inputWriter.h) {
        DWORD written = 0;
        const BOOL sent = WriteFile(inputWriter.h, inputText.data(), static_cast<DWORD>(inputText.size()), &written, nullptr);
        CloseHandle(inputWriter.h); inputWriter.h = nullptr;
        if (!sent || written != inputText.size()) throw std::runtime_error("Could not send command input.");
    }
    CloseHandle(input.h); input.h = nullptr;
    const auto deadline = GetTickCount64() + timeoutMs;
    std::string output;
    char buffer[4096];
    bool truncated = false, interrupted = false, processExited = false;
    for (;;)
    {
        DWORD available = 0;
        if (PeekNamedPipe(read.h, nullptr, 0, nullptr, &available, nullptr) && available)
        {
            DWORD received = 0;
            if (ReadFile(read.h, buffer, std::min<DWORD>(available, sizeof(buffer)), &received, nullptr))
            {
                const auto keep = std::min<std::size_t>(received, MaxToolResultBytes - output.size());
                output.append(buffer, keep);
                truncated = truncated || keep < received;
            }
        }
        else if (processExited) break;
        else if (WaitForSingleObject(process.hProcess, 20) == WAIT_OBJECT_0)
        {
            // The child can write between PeekNamedPipe and the wait returning.
            // Check the pipe again after exit before declaring the output complete.
            processExited = true;
            continue;
        }
        if ((cancelled && cancelled->load()) || GetTickCount64() >= deadline)
        {
            interrupted = true;
            TerminateJobObject(job.h, ERROR_TIMEOUT);
            WaitForSingleObject(process.hProcess, 5000);
            break;
        }
    }
    DWORD code = 1;
    GetExitCodeProcess(process.hProcess, &code);
    return "Program: " + Utf8(exe.wstring()) + "\nExit code: " + std::to_string(code) +
        (interrupted ? "\nCommand cancelled or timed out." : "") +
        (truncated ? "\nOutput truncated." : "") + "\n" + RedactCredentialLines(output);
}

inline std::string ExecuteTool(const std::string &name, const Json &arguments, const std::string &workspace,
                               const std::atomic_bool *cancelled = nullptr)
{
    std::string failure;
    if (!ToolArgumentsValid(name, arguments, &failure)) throw std::runtime_error(failure);
    const auto root = CanonicalWorkspaceRoot(workspace);
    if (name == "workspace_info") return "Selected workspace: " + Utf8(root.wstring());
    if (name == "workspace_git")
    {
        const auto action = arguments.at("action").get<std::string>();
        if (action == "pull_request") throw std::runtime_error("Pull requests require the GitHub service handler.");
        Json cmd{{"program", "git"}, {"args", Json::array()}};
        auto &args = cmd["args"];
        if (action == "status") args = Json::array({"status", "--short", "--branch"});
        else if (action == "commit") {
            Json stage{{"program", "git"}, {"args", Json::array({"add", "--"})}};
            for (const auto &path : arguments.at("paths")) {
                const auto resolved = ResolveWorkspacePath(root, path.get<std::string>(), false);
                std::error_code ec;
                if (!fs::is_regular_file(resolved, ec) || ec)
                    throw std::runtime_error("Git commits require individual existing files.");
                stage["args"].push_back(path);
            }
            const auto staged = RunDevelopmentTool(root, stage, cancelled);
            if (staged.find("Exit code: 0\n") == std::string::npos) return "Git staging failed:\n" + staged;
            args = Json::array({"commit", "--only", "-m", arguments.at("message"), "--"});
            for (const auto &path : arguments.at("paths")) args.push_back(path);
        } else if (action == "push")
            args = Json::array({"push", "--", arguments.at("remote"), arguments.at("branch")});
        const auto result = RunDevelopmentTool(root, cmd, cancelled);
        return action == "commit" && result.find("Exit code: 0\n") == std::string::npos
            ? result + "\nSelected files remain staged if the commit failed." : result;
    }
    if (name == "workspace_list")
        return ListFiles(root, arguments.value("path", std::string()));
    if (name == "workspace_read")
        return ReadTextFile(root, arguments.value("path", std::string()));
    if (name == "workspace_tail")
        return TailTextFile(root, arguments.at("path").get<std::string>(), arguments.value("lines", 50));
    if (name == "workspace_search")
        return SearchFiles(root, arguments.value("query", std::string()), arguments.value("path", std::string()));
    if (name == "workspace_edit" || name == "workspace_create")
        return ChangeTextFile(root, arguments, name == "workspace_create");
    if (name == "workspace_run") return RunDevelopmentTool(root, arguments, cancelled);
    if (name == "workspace_shell")
        return RunDevelopmentTool(root, Json{{"program", "powershell"}, {"cwd", arguments.value("cwd", std::string())},
            {"args", Json::array({"-NoLogo", "-NoProfile", "-NonInteractive", "-Command", arguments.at("command")})}}, cancelled);
    throw std::runtime_error("Workspace tool is not registered.");
}

} // namespace maya_agent_workspace
