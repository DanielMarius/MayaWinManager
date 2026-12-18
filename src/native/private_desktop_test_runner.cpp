#include <windows.h>
#include <cstdio>
#include <string>

// Run the UI Automation fixture on a desktop that is never switched into view.
// The job contains only the process created here and its children.
int wmain(int argc, wchar_t **argv)
{
    if (argc != 2 || GetFileAttributesW(argv[1]) == INVALID_FILE_ATTRIBUTES) return 2;
    const auto name = L"MayaAgentFixture-" + std::to_wstring(GetCurrentProcessId()) + L"-" +
                      std::to_wstring(GetTickCount64());
    HDESK desktop = CreateDesktopW(name.c_str(), nullptr, nullptr, 0, GENERIC_ALL, nullptr);
    if (!desktop) { std::printf("Private desktop creation failed: %lu\n", GetLastError()); return 3; }
    HANDLE job = CreateJobObjectW(nullptr, nullptr);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
    limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if (!job || !SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits, sizeof(limits)))
    {
        std::puts("Private fixture job setup failed.");
        if (job) CloseHandle(job);
        CloseDesktop(desktop);
        return 4;
    }
    auto station = L"WinSta0\\" + name;
    auto command = L"\"" + std::wstring(argv[1]) + L"\"";
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    startup.lpDesktop = station.data();
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    startup.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
    startup.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(argv[1], command.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW | CREATE_SUSPENDED,
                        nullptr, nullptr, &startup, &process))
    {
        std::printf("Private fixture start failed: %lu\n", GetLastError());
        CloseHandle(job);
        CloseDesktop(desktop);
        return 5;
    }
    DWORD code = 6;
    if (!AssignProcessToJobObject(job, process.hProcess))
    {
        std::printf("Private fixture job assignment failed: %lu\n", GetLastError());
        TerminateProcess(process.hProcess, code); // Only the suspended child created above.
    }
    else if (ResumeThread(process.hThread) == static_cast<DWORD>(-1))
    {
        std::puts("Private fixture could not resume.");
    }
    else if (WaitForSingleObject(process.hProcess, 60000) == WAIT_OBJECT_0)
    {
        if (!GetExitCodeProcess(process.hProcess, &code)) code = 7;
    }
    else
    {
        std::puts("Private fixture timed out.");
        code = 124;
    }
    CloseHandle(job);
    WaitForSingleObject(process.hProcess, 5000);
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    CloseDesktop(desktop);
    std::printf("Private desktop fixture exit: %lu\n", code);
    return static_cast<int>(code);
}
