#pragma once
#include "../config.h"
#include <algorithm>
#include <cwctype>
#include <shellapi.h>
#include <stdexcept>
#include <string>

struct Process {
    DWORD id{}, parent{};
    unsigned long long created{};
    std::wstring exe, command;
    bool server{};
};

inline bool MayaRuntimeUnloadNeeded(const Json &health, const Json &status, const std::string &model)
{
    if (!health.is_object() || !health.contains("model") || !health["model"].is_string() ||
        health["model"].get<std::string>() != model || !health.contains("unloaded") || !health["unloaded"].is_boolean() ||
        !status.is_object() || !status.contains("busy") || !status["busy"].is_boolean() ||
        !status.contains("queued") || !status["queued"].is_number_integer())
        throw std::runtime_error("Maya's identity or request status could not be verified; nothing was stopped.");
    if (status["busy"].get<bool>() || status["queued"].get<int64_t>() != 0)
        throw std::runtime_error("Maya is busy or has queued work; nothing was stopped. Retry when idle.");
    return !health["unloaded"].get<bool>();
}

inline bool MayaProcessRunsScript(const std::wstring &command, const std::filesystem::path &script,
                                 const std::filesystem::path *config = nullptr)
{
    int count = 0;
    auto args = CommandLineToArgvW(command.c_str(), &count);
    if (!args) return false;
    int i = 1;
    while (i < count && (wcscmp(args[i], L"-u") == 0 || wcscmp(args[i], L"-I") == 0)) ++i;
    bool match = i < count && SamePath(args[i], script.wstring());
    if (match && config)
    {
        int matches = 0, options = 0;
        for (++i; i < count; ++i) if (wcscmp(args[i], L"--config") == 0)
        {
            ++options;
            if (i + 1 < count && SamePath(args[i + 1], config->wstring())) ++matches;
        }
        match = matches == 1 && options == 1;
    }
    LocalFree(args);
    return match;
}

inline bool MayaRuntimeIsServer(const std::filesystem::path &root, const std::filesystem::path &python,
                                const std::filesystem::path &config, const Process &process)
{
    const auto venvPython = root / L".venv" / L"Scripts" / L"python.exe";
    return (SamePath(process.exe, venvPython.wstring()) || SamePath(process.exe, python.wstring())) &&
           MayaProcessRunsScript(process.command, root / L"serve" / L"server.py", &config);
}

inline bool MayaRuntimeIsChild(const std::filesystem::path &root, const std::filesystem::path &python,
                               const Process &process)
{
    const auto venvPython = root / L".venv" / L"Scripts" / L"python.exe";
    return SamePath(process.exe, (root / L"build" / L"maya-ds4.exe").wstring()) ||
           ((SamePath(process.exe, python.wstring()) || SamePath(process.exe, venvPython.wstring())) &&
            MayaProcessRunsScript(process.command, root / L"serve" / L"telemetry.py"));
}

inline bool MayaRuntimeIsSupervisor(const std::filesystem::path &root, const std::filesystem::path &python,
                                    const std::filesystem::path &config, const Process &process)
{
    const auto venvPython = root / L".venv" / L"Scripts" / L"python.exe";
    return (SamePath(process.exe, python.wstring()) || SamePath(process.exe, venvPython.wstring())) &&
           MayaProcessRunsScript(process.command, root / L"maya.py", &config);
}

inline void MayaStopVerifiedProcess(HANDLE process, DWORD timeoutMs = 150000)
{
    const DWORD state = WaitForSingleObject(process, 0);
    if (state == WAIT_OBJECT_0) return;
    if (state != WAIT_TIMEOUT)
        throw std::runtime_error("Windows could not inspect a verified Maya process.");
    const BOOL requested = TerminateProcess(process, 0);
    const DWORD error = requested ? ERROR_SUCCESS : GetLastError();
    if (!requested && error != ERROR_ACCESS_DENIED)
        throw std::runtime_error("Windows could not stop a verified Maya process (error " + std::to_string(error) + ").");
    // A redirector or job can be terminating while its handle is still unsignaled.
    // Wait for completion before attempting to terminate another member of the tree.
    if (WaitForSingleObject(process, timeoutMs) == WAIT_OBJECT_0) return;
    throw std::runtime_error("A verified Maya process did not stop (Windows error " + std::to_string(error) + ").");
}

inline bool MayaRuntimeProcessIdentityMatches(const Process &expected, bool observationValid,
                                              unsigned long long actualCreated, const wchar_t *actualExe)
{
    if (!observationValid) return false;
    const auto difference = actualCreated > expected.created ? actualCreated - expected.created
                                                              : expected.created - actualCreated;
    return difference < 10 && SamePath(actualExe, expected.exe);
}
