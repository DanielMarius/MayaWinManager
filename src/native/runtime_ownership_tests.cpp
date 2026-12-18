#include "runtime_ownership.h"
#include <cassert>
#include <filesystem>
#include <iostream>

namespace fs = std::filesystem;

std::wstring Quote(const fs::path &path)
{
    return L"\"" + path.wstring() + L"\"";
}

std::wstring ScriptCommand(const fs::path &exe, const fs::path &script, const fs::path *config = nullptr)
{
    auto command = Quote(exe) + L" -u " + Quote(script);
    if (config) command += L" --config " + Quote(*config);
    return command;
}

Process FakeProcess(const fs::path &exe, std::wstring command)
{
    return {1, 0, 1, exe.wstring(), std::move(command), false};
}

struct FixtureProcess
{
    PROCESS_INFORMATION process{};
    explicit FixtureProcess(bool wait)
    {
        wchar_t exe[32768]{};
        assert(GetModuleFileNameW(nullptr, exe, static_cast<DWORD>(std::size(exe))) > 0);
        std::wstring command = L"\"" + std::wstring(exe) + (wait ? L"\" --wait" : L"\" --exit");
        STARTUPINFOW startup{}; startup.cb = sizeof(startup);
        const BOOL started = CreateProcessW(exe, command.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW,
                                             nullptr, nullptr, &startup, &process);
        if (!started) throw std::runtime_error("Could not start the owned process fixture.");
        CloseHandle(process.hThread);
    }
    ~FixtureProcess()
    {
        if (!process.hProcess) return;
        if (WaitForSingleObject(process.hProcess, 0) == WAIT_TIMEOUT)
        {
            TerminateProcess(process.hProcess, 1);
            WaitForSingleObject(process.hProcess, 5000);
        }
        CloseHandle(process.hProcess);
    }
};

int main(int argc, char **argv)
{
    if (argc == 2 && std::string(argv[1]) == "--wait") { Sleep(10000); return 0; }
    if (argc == 2 && std::string(argv[1]) == "--exit") return 0;
    {
        FixtureProcess exited(false);
        if (WaitForSingleObject(exited.process.hProcess, 5000) != WAIT_OBJECT_0)
            throw std::runtime_error("The owned exit fixture did not finish.");
        MayaStopVerifiedProcess(exited.process.hProcess);
    }
    {
        FixtureProcess running(true);
        HANDLE limited = nullptr;
        if (!DuplicateHandle(GetCurrentProcess(), running.process.hProcess, GetCurrentProcess(), &limited,
                             SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, 0))
            throw std::runtime_error("Could not create the limited fixture handle.");
        bool denied = false;
        try { MayaStopVerifiedProcess(limited, 100); }
        catch (const std::runtime_error&) { denied = true; }
        CloseHandle(limited);
        if (!denied || WaitForSingleObject(running.process.hProcess, 0) != WAIT_TIMEOUT)
            throw std::runtime_error("A genuine termination denial must remain an error.");
        MayaStopVerifiedProcess(running.process.hProcess);
        if (WaitForSingleObject(running.process.hProcess, 5000) != WAIT_OBJECT_0)
            throw std::runtime_error("The owned running fixture did not stop.");
    }
    const fs::path root = L"C:\\Fixture\\Maya";
    const fs::path venvPython = root / L".venv" / L"Scripts" / L"python.exe";
    const fs::path basePython = L"C:\\Python311\\python.exe";
    const fs::path server = root / L"serve" / L"server.py";
    const fs::path supervisor = root / L"maya.py";
    const fs::path telemetry = root / L"serve" / L"telemetry.py";
    const fs::path standardProfile = root / L"maya-ds4.json";
    const fs::path abliteratedProfile = root / L"maya-ds4-abliterated.json";
    const fs::path brokerProfile = root / L"WinManager" / L"Broker" / L"runtime" / L"maya-ds4-abliterated.json";
    const fs::path otherProfile = root / L"other.json";

    assert(MayaRuntimeIsServer(root, basePython, standardProfile, FakeProcess(venvPython, ScriptCommand(venvPython, server, &standardProfile))));
    assert(MayaRuntimeIsServer(root, basePython, abliteratedProfile, FakeProcess(basePython, ScriptCommand(basePython, server, &abliteratedProfile))));
    assert(MayaRuntimeIsServer(root, basePython, brokerProfile, FakeProcess(basePython, ScriptCommand(basePython, server, &brokerProfile))));
    assert(!MayaRuntimeIsServer(root, basePython, standardProfile, FakeProcess(root / L"elsewhere" / L"python.exe",
                                                               ScriptCommand(venvPython, server, &standardProfile))));
    assert(!MayaRuntimeIsServer(root, basePython, standardProfile, FakeProcess(venvPython,
        ScriptCommand(venvPython, root / L"elsewhere" / L"server.py", &standardProfile))));
    auto duplicateConfig = ScriptCommand(venvPython, server, &standardProfile) + L" --config " + Quote(otherProfile);
    assert(!MayaRuntimeIsServer(root, basePython, standardProfile, FakeProcess(venvPython, duplicateConfig)));
    assert(!MayaRuntimeIsServer(root, basePython, standardProfile, FakeProcess(venvPython, ScriptCommand(venvPython, server, &otherProfile))));

    assert(MayaRuntimeIsSupervisor(root, basePython, standardProfile, FakeProcess(basePython, ScriptCommand(basePython, supervisor, &standardProfile))));
    assert(MayaRuntimeIsSupervisor(root, basePython, abliteratedProfile,
        FakeProcess(venvPython, ScriptCommand(venvPython, supervisor, &abliteratedProfile))));
    assert(MayaRuntimeIsSupervisor(root, basePython, brokerProfile,
        FakeProcess(basePython, ScriptCommand(basePython, supervisor, &brokerProfile))));
    assert(!MayaRuntimeIsSupervisor(root, basePython, standardProfile,
        FakeProcess(basePython, ScriptCommand(basePython, root / L"elsewhere" / L"maya.py", &standardProfile))));
    assert(!MayaRuntimeIsSupervisor(root, basePython, standardProfile,
        FakeProcess(basePython, ScriptCommand(basePython, supervisor, &otherProfile))));

    assert(MayaRuntimeIsChild(root, basePython, FakeProcess(root / L"build" / L"maya-ds4.exe", L"engine child")));
    assert(MayaRuntimeIsChild(root, basePython, FakeProcess(venvPython, ScriptCommand(venvPython, telemetry))));
    assert(MayaRuntimeIsChild(root, basePython, FakeProcess(basePython, ScriptCommand(basePython, telemetry))));
    assert(!MayaRuntimeIsChild(root, basePython,
        FakeProcess(root / L"elsewhere" / L"maya-ds4.exe", L"unrelated engine")));
    assert(!MayaRuntimeIsChild(root, basePython,
        FakeProcess(root / L"elsewhere" / L"python.exe", ScriptCommand(venvPython, telemetry))));

    const Process expected{7, 0, 100, L"C:\\Maya\\python.exe", L"", true};
    assert(MayaRuntimeProcessIdentityMatches(expected, true, 100, L"c:\\maya\\PYTHON.exe"));
    assert(MayaRuntimeProcessIdentityMatches(expected, true, 109, L"C:\\Maya\\python.exe"));
    assert(MayaRuntimeProcessIdentityMatches(expected, true, 91, L"C:\\Maya\\python.exe"));
    assert(!MayaRuntimeProcessIdentityMatches(expected, true, 110, L"C:\\Maya\\python.exe"));
    assert(!MayaRuntimeProcessIdentityMatches(expected, true, 90, L"C:\\Maya\\python.exe"));
    assert(!MayaRuntimeProcessIdentityMatches(expected, true, 100, L"C:\\Other\\python.exe"));
    assert(!MayaRuntimeProcessIdentityMatches(expected, false, 100, nullptr));

    const Json health={{"model","fixture"},{"unloaded",false}};
    const Json idle={{"busy",false},{"queued",0}};
    assert(MayaRuntimeUnloadNeeded(health,idle,"fixture"));
    assert(!MayaRuntimeUnloadNeeded(Json{{"model","fixture"},{"unloaded",true}},idle,"fixture"));
    const auto rejectedUnload=[](const Json& h,const Json& s,const std::string& model) {
        try { MayaRuntimeUnloadNeeded(h,s,model); return false; }
        catch(const std::runtime_error&) { return true; }
    };
    assert(rejectedUnload(health,idle,"other"));
    assert(rejectedUnload(health,Json{{"busy",true},{"queued",0}},"fixture"));
    assert(rejectedUnload(health,Json{{"busy",false},{"queued",1}},"fixture"));
    assert(rejectedUnload(health,Json{{"busy",nullptr},{"queued",0}},"fixture"));
    assert(rejectedUnload(Json{{"model","fixture"},{"unloaded",nullptr}},idle,"fixture"));

    std::cout << "Runtime ownership and identity guard fixtures passed\n";
}
