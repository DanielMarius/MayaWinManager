#pragma once

#include <winsock2.h>
#include <iphlpapi.h>
#include <windows.h>
#include <tlhelp32.h>
#include <filesystem>
#include <sstream>
#include <string>
#include <vector>

// Read-only process monitoring. No process is terminated or modified here.
class MayaEngineDiagnostics
{
    HANDLE process_{};
    DWORD pid_{};
    HANDLE engine_{};
    DWORD enginePid_{};
    bool wasOnline_{}, initialized_{};
    std::filesystem::path file_;

    void CheckExit(HANDLE &process, DWORD &pid, const char *label)
    {
        if (!process || WaitForSingleObject(process, 0) != WAIT_OBJECT_0) return;
        DWORD code = 0;
        std::ostringstream line;
        line << label << " process " << pid << " exited";
        if (GetExitCodeProcess(process, &code)) line << " (exit " << code << ", 0x" << std::hex << code << ")";
        Record(line.str());
        CloseHandle(process); process = nullptr; pid = 0;
    }
    void ObserveEngine(const std::filesystem::path &root)
    {
        if (!pid_ || engine_) return;
        const auto snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snapshot == INVALID_HANDLE_VALUE) return;
        PROCESSENTRY32W e{}; e.dwSize = sizeof(e);
        if (Process32FirstW(snapshot, &e)) do
        {
            if (e.th32ParentProcessID != pid_ || _wcsicmp(e.szExeFile, L"maya-ds4.exe") != 0) continue;
            HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | SYNCHRONIZE, FALSE, e.th32ProcessID);
            if (!h) continue;
            wchar_t path[32768]{}; DWORD size = 32768;
            if (!QueryFullProcessImageNameW(h, 0, path, &size) ||
                _wcsicmp(path, (root / L"build" / L"maya-ds4.exe").c_str()) != 0) { CloseHandle(h); continue; }
            engine_ = h; enginePid_ = e.th32ProcessID;
            Record("Observing Maya engine process " + std::to_string(enginePid_) + ".");
            break;
        } while (Process32NextW(snapshot, &e));
        CloseHandle(snapshot);
    }
public:
    ~MayaEngineDiagnostics() { if (process_) CloseHandle(process_); if (engine_) CloseHandle(engine_); }
    bool Initialize(const std::filesystem::path &directory)
    {
        SYSTEMTIME t{}; GetLocalTime(&t);
        wchar_t name[96]{};
        swprintf_s(name, L"maya-%04u%02u%02u-%02u%02u%02u-%03u-%lu.log", t.wYear, t.wMonth, t.wDay,
                   t.wHour, t.wMinute, t.wSecond, t.wMilliseconds, GetCurrentProcessId());
        std::error_code error;
        std::filesystem::create_directories(directory, error);
        if (error) return false;
        const auto candidate = directory / name;
        HANDLE f = CreateFileW(candidate.c_str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                               CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (f == INVALID_HANDLE_VALUE) return false;
        CloseHandle(f); file_ = candidate;
        Record("Manager started. Records contain lifecycle metadata only.");
        return true;
    }
    const std::filesystem::path &File() const { return file_; }
    void Record(const std::string &message) const
    {
        if (file_.empty()) return;
        SYSTEMTIME t{}; GetLocalTime(&t);
        char stamp[40]{};
        sprintf_s(stamp, "%04u-%02u-%02u %02u:%02u:%02u ", t.wYear, t.wMonth, t.wDay,
                  t.wHour, t.wMinute, t.wSecond);
        const auto line = std::string(stamp) + message + "\r\n";
        HANDLE f = CreateFileW(file_.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                               OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (f == INVALID_HANDLE_VALUE) return;
        DWORD written{}; WriteFile(f, line.data(), static_cast<DWORD>(line.size()), &written, nullptr); CloseHandle(f);
    }
    void Observe(bool online, unsigned short port, const std::filesystem::path &root)
    {
        CheckExit(engine_, enginePid_, "Maya engine");
        CheckExit(process_, pid_, "Maya API");
        if (initialized_ && wasOnline_ != online) Record(online ? "Maya API became reachable." : "Maya API became unreachable.");
        initialized_ = true; wasOnline_ = online;
        if (process_) { ObserveEngine(root); return; }
        if (!online) return;
        DWORD size = 0;
        GetExtendedTcpTable(nullptr, &size, FALSE, AF_INET, TCP_TABLE_OWNER_PID_LISTENER, 0);
        std::vector<unsigned char> data(size);
        if (!size || GetExtendedTcpTable(data.data(), &size, FALSE, AF_INET, TCP_TABLE_OWNER_PID_LISTENER, 0) != NO_ERROR) return;
        const auto table = reinterpret_cast<const MIB_TCPTABLE_OWNER_PID *>(data.data());
        for (DWORD i = 0; i < table->dwNumEntries; ++i)
        {
            const auto &row = table->table[i];
            if (ntohs(static_cast<u_short>(row.dwLocalPort)) != port) continue;
            HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | SYNCHRONIZE, FALSE, row.dwOwningPid);
            if (!h) return;
            wchar_t path[32768]{}; DWORD length = 32768;
            const bool imageOk = QueryFullProcessImageNameW(h, 0, path, &length) != FALSE;
            const auto venv = root / L".venv" / L"Scripts" / L"python.exe";
            const auto runtime = root / L"runtime" / L"Python311" / L"python.exe";
            const bool expected = imageOk && (_wcsicmp(path, venv.c_str()) == 0 || _wcsicmp(path, runtime.c_str()) == 0);
            if (!expected) { CloseHandle(h); return; }
            process_ = h; pid_ = row.dwOwningPid;
            Record("Observing Maya API process " + std::to_string(pid_) + " on port " + std::to_string(port) + ".");
            ObserveEngine(root);
            return;
        }
    }
};
