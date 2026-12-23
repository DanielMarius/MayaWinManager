#pragma once

// SQLite is loaded from Windows, and untrusted queries run in the bounded Worker.
#include <windows.h>
#include <winsqlite/winsqlite3.h>
#include <filesystem>
#include <string>
#include <stdexcept>
#include <algorithm>
#include <set>
#include <cctype>

namespace maya_agent_sqlite
{
inline int CALLBACK Authorize(void *, int action, const char *, const char *name, const char *database, const char *)
{
    if (action == SQLITE_SELECT) return SQLITE_OK;
    if (action == SQLITE_READ && database && std::string(database) == "main") return SQLITE_OK;
    if (action == SQLITE_FUNCTION && name) {
        std::string function(name);
        std::transform(function.begin(), function.end(), function.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        static const std::set<std::string> allowed = {"abs", "avg", "coalesce", "count", "date", "datetime", "glob", "ifnull", "length", "like", "lower", "max", "min", "nullif", "round", "strftime", "substr", "sum", "total", "trim", "typeof", "upper"};
        if (allowed.count(function)) return SQLITE_OK;
    }
    return SQLITE_DENY;
}
inline int CALLBACK Progress(void *deadline) { return GetTickCount64() >= *static_cast<ULONGLONG *>(deadline); }

inline std::string Query(const std::filesystem::path &path, const std::string &sql)
{
    if (!path.is_absolute() || sql.empty() || sql.size() > 4000 || sql.find('\0') != std::string::npos)
        throw std::runtime_error("Provide one bounded read-only SQL query and a workspace database.");
    const DWORD attr = GetFileAttributesW(path.c_str());
    if (attr == INVALID_FILE_ATTRIBUTES || (attr & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)))
        throw std::runtime_error("The SQLite database is unavailable or unsafe.");
    // A read-only WAL connection can still create shared-memory files. Require a
    // checkpointed, rollback-journal database rather than modifying the workspace.
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                              nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (file == INVALID_HANDLE_VALUE) throw std::runtime_error("Could not inspect the SQLite database.");
    char header[20]{}; DWORD read = 0;
    const BOOL inspected = ReadFile(file, header, sizeof(header), &read, nullptr);
    CloseHandle(file);
    if (!inspected || read != sizeof(header) || std::string(header, 16) != std::string("SQLite format 3\0", 16))
        throw std::runtime_error("The selected file is not a SQLite database.");
    if (header[18] != 1 || header[19] != 1)
        throw std::runtime_error("Checkpoint the database and switch it out of WAL mode before reading it.");
    HMODULE library = LoadLibraryExW(L"winsqlite3.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!library) throw std::runtime_error("Windows SQLite is unavailable.");
    struct Module { HMODULE p; ~Module() { FreeLibrary(p); } } module{library};
    auto symbol = [&](const char *name) { auto p = GetProcAddress(library, name); if (!p) throw std::runtime_error("Windows SQLite lacks a required function."); return p; };
#define MAYA_SQLITE_FN(name) const auto name = reinterpret_cast<decltype(&::name)>(symbol(#name))
    MAYA_SQLITE_FN(sqlite3_open_v2); MAYA_SQLITE_FN(sqlite3_close); MAYA_SQLITE_FN(sqlite3_set_authorizer);
    MAYA_SQLITE_FN(sqlite3_progress_handler); MAYA_SQLITE_FN(sqlite3_limit); MAYA_SQLITE_FN(sqlite3_prepare_v2);
    MAYA_SQLITE_FN(sqlite3_stmt_readonly); MAYA_SQLITE_FN(sqlite3_finalize); MAYA_SQLITE_FN(sqlite3_step);
    MAYA_SQLITE_FN(sqlite3_column_count); MAYA_SQLITE_FN(sqlite3_column_name); MAYA_SQLITE_FN(sqlite3_column_type);
    MAYA_SQLITE_FN(sqlite3_column_text); MAYA_SQLITE_FN(sqlite3_column_bytes);
#undef MAYA_SQLITE_FN
    auto wide = path.wstring();
    int bytes = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wide.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (!bytes) throw std::runtime_error("Invalid SQLite path.");
    std::string filename(bytes, '\0');
    WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wide.c_str(), -1, filename.data(), bytes, nullptr, nullptr);
    sqlite3 *db = nullptr;
    const int opened = sqlite3_open_v2(filename.c_str(), &db, SQLITE_OPEN_READONLY | SQLITE_OPEN_NOMUTEX | SQLITE_OPEN_NOFOLLOW, nullptr);
    struct Database { sqlite3 *db; decltype(sqlite3_close) close; ~Database() { if (db) close(db); } } database{db, sqlite3_close};
    if (opened != SQLITE_OK || !db) throw std::runtime_error("The SQLite database could not be opened read-only.");
    sqlite3_limit(db, SQLITE_LIMIT_LENGTH, 1024 * 1024);
    sqlite3_limit(db, SQLITE_LIMIT_SQL_LENGTH, 4000);
    sqlite3_limit(db, SQLITE_LIMIT_COLUMN, 64);
    sqlite3_limit(db, SQLITE_LIMIT_EXPR_DEPTH, 64);
    sqlite3_limit(db, SQLITE_LIMIT_ATTACHED, 0);
    if (sqlite3_set_authorizer(db, Authorize, nullptr) != SQLITE_OK) throw std::runtime_error("Could not protect the SQLite connection.");
    ULONGLONG deadline = GetTickCount64() + 2000;
    sqlite3_progress_handler(db, 1000, Progress, &deadline);
    sqlite3_stmt *statement = nullptr; const char *tail = nullptr;
    const int prepared = sqlite3_prepare_v2(db, sql.c_str(), -1, &statement, &tail);
    struct Statement { sqlite3_stmt *p; decltype(sqlite3_finalize) finish; ~Statement() { if (p) finish(p); } } cleanup{statement, sqlite3_finalize};
    if (prepared != SQLITE_OK || !statement || !sqlite3_stmt_readonly(statement))
        throw std::runtime_error("Only a single read-only SELECT query is allowed.");
    while (tail && *tail && std::isspace(static_cast<unsigned char>(*tail))) ++tail;
    if (tail && *tail) throw std::runtime_error("Only one SQL statement is allowed.");
    const int columns = sqlite3_column_count(statement);
    if (columns < 1 || columns > 64) throw std::runtime_error("The query must return at most 64 columns.");
    std::string result;
    for (int c = 0; c < columns; ++c) { if (c) result += " | "; const char *name = sqlite3_column_name(statement, c); result += name ? name : ""; }
    result += '\n';
    int rows = 0, step = SQLITE_DONE;
    while (rows < 100 && result.size() < 20000 && (step = sqlite3_step(statement)) == SQLITE_ROW) {
        for (int c = 0; c < columns && result.size() < 20000; ++c) {
            if (c) result += " | ";
            if (sqlite3_column_type(statement, c) == SQLITE_BLOB) { result += "[binary]"; continue; }
            if (sqlite3_column_type(statement, c) == SQLITE_NULL) { result += "NULL"; continue; }
            const auto *value = sqlite3_column_text(statement, c);
            const int size = sqlite3_column_bytes(statement, c);
            if (value && size > 0) {
                size_t length = (std::min)({static_cast<size_t>(size), size_t(500), 20000 - result.size()});
                while (length < static_cast<size_t>(size) && length > 0 && (value[length] & 0xC0) == 0x80) --length;
                result.append(reinterpret_cast<const char *>(value), length);
            }
        }
        result += '\n'; ++rows;
    }
    if (step != SQLITE_DONE && step != SQLITE_ROW) throw std::runtime_error("The read-only query failed or exceeded its time limit.");
    return result + ((rows == 100 || result.size() >= 20000) ? "[Results limited]\n" : "");
}
} // namespace maya_agent_sqlite
