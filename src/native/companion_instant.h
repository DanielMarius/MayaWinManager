#pragma once

// Optional local, CPU-only companion server. The Manager owns only the process it creates.
#include "http.h"
#include <bcrypt.h>
#include <iphlpapi.h>
#include <winsock2.h>
#include <chrono>
#include <filesystem>
#include <mutex>
#include <thread>

namespace maya_companion_instant
{
constexpr unsigned short Port = 18083;
inline bool OwnsListener(DWORD pid)
{
    ULONG size = 0;
    GetExtendedTcpTable(nullptr, &size, FALSE, AF_INET, TCP_TABLE_OWNER_PID_LISTENER, 0);
    if (!size) return false;
    std::vector<BYTE> buffer(size);
    if (GetExtendedTcpTable(buffer.data(), &size, FALSE, AF_INET, TCP_TABLE_OWNER_PID_LISTENER, 0) != NO_ERROR) return false;
    const auto table = reinterpret_cast<const MIB_TCPTABLE_OWNER_PID *>(buffer.data());
    for (DWORD i = 0; i < table->dwNumEntries; ++i)
        if (table->table[i].dwOwningPid == pid && ntohs(static_cast<u_short>(table->table[i].dwLocalPort)) == Port &&
            table->table[i].dwLocalAddr == htonl(INADDR_LOOPBACK)) return true;
    return false;
}

class Server
{
    std::mutex mutex_;
    HANDLE process_ = nullptr;
    HANDLE job_ = nullptr;
    DWORD pid_ = 0;
    std::wstring key_;
public:
    Server() = default;
    Server(const Server &) = delete;
    Server &operator=(const Server &) = delete;
    ~Server() { Stop(); }

    void Stop()
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (process_)
        {
            if (WaitForSingleObject(process_, 0) == WAIT_TIMEOUT)
            {
                TerminateProcess(process_, 0);
                WaitForSingleObject(process_, 3000);
            }
            CloseHandle(process_); process_ = nullptr;
        }
        if (job_) { CloseHandle(job_); job_ = nullptr; }
        key_.clear();
    }

    Configuration Ensure(const std::filesystem::path &runtime, const std::atomic_bool &cancelled)
    {
        std::unique_lock<std::mutex> lock(mutex_);
        const auto exe = runtime / L"llama-server.exe";
        const auto model = runtime / L"Qwen3-4B-Instruct-2507-Q4_K_M.gguf";
        if (process_ && WaitForSingleObject(process_, 0) != WAIT_TIMEOUT)
        {
            CloseHandle(process_); process_ = nullptr; key_.clear();
            if (job_) { CloseHandle(job_); job_ = nullptr; }
        }
        if (!process_)
        {
            if (!std::filesystem::is_regular_file(exe) || !std::filesystem::is_regular_file(model))
                throw std::runtime_error("Install the optional Instant companion runtime and model first.");
            UCHAR random[24]{};
            if (BCryptGenRandom(nullptr, random, sizeof(random), BCRYPT_USE_SYSTEM_PREFERRED_RNG) < 0)
                throw std::runtime_error("Could not create the local companion access key.");
            constexpr wchar_t hex[] = L"0123456789abcdef";
            for (const auto byte : random) { key_ += hex[byte >> 4]; key_ += hex[byte & 15]; }
            std::wstring command = L"\"" + exe.wstring() + L"\" --model \"" + model.wstring() +
                L"\" --host 127.0.0.1 --port 18083 --ctx-size 4096 --n-gpu-layers 0 --threads 4 --parallel 1 --alias maya-companion --jinja --no-ui";
            // Pass the ephemeral key to this child only. It never appears in its command line.
            LPWCH environment = GetEnvironmentStringsW();
            if (!environment) throw std::runtime_error("Could not read the process environment.");
            std::vector<std::wstring> entries;
            for (const wchar_t *p = environment; *p; p += wcslen(p) + 1)
            {
                std::wstring entry(p);
                if (_wcsnicmp(entry.c_str(), L"LLAMA_API_KEY=", 14) != 0) entries.push_back(std::move(entry));
            }
            FreeEnvironmentStringsW(environment);
            entries.push_back(L"LLAMA_API_KEY=" + key_);
            std::sort(entries.begin(), entries.end(), [](const auto &a, const auto &b) { return _wcsicmp(a.c_str(), b.c_str()) < 0; });
            std::vector<wchar_t> block;
            for (const auto &entry : entries) { block.insert(block.end(), entry.begin(), entry.end()); block.push_back(0); }
            block.push_back(0);
            STARTUPINFOW startup{}; startup.cb = sizeof(startup);
            PROCESS_INFORMATION info{};
            job_ = CreateJobObjectW(nullptr, nullptr);
            JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
            limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
            if (!job_ || !SetInformationJobObject(job_, JobObjectExtendedLimitInformation, &limits, sizeof(limits)))
            {
                if (job_) CloseHandle(job_); job_ = nullptr; key_.clear();
                throw std::runtime_error("Could not create the companion process job.");
            }
            if (!CreateProcessW(exe.c_str(), command.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW | CREATE_UNICODE_ENVIRONMENT | CREATE_SUSPENDED,
                                block.data(), runtime.c_str(), &startup, &info))
            {
                CloseHandle(job_); job_ = nullptr; key_.clear();
                throw std::runtime_error("Could not launch the local Instant companion.");
            }
            if (!AssignProcessToJobObject(job_, info.hProcess) || ResumeThread(info.hThread) == (DWORD)-1)
            {
                TerminateProcess(info.hProcess, 1); WaitForSingleObject(info.hProcess, 3000);
                CloseHandle(info.hThread); CloseHandle(info.hProcess);
                CloseHandle(job_); job_ = nullptr; key_.clear();
                throw std::runtime_error("Could not contain the companion process.");
            }
            CloseHandle(info.hThread); process_ = info.hProcess; pid_ = info.dwProcessId;
        }
        Configuration config(Port, L"maya-companion");
        config.apiKey = key_;
        config.resumable = false;
        MayaHttp api(config);
        const auto deadline = GetTickCount64() + 120000;
        while (!cancelled.load() && GetTickCount64() < deadline)
        {
            if (WaitForSingleObject(process_, 0) != WAIT_TIMEOUT)
                throw std::runtime_error("Instant companion exited. Check its runtime files and port 18083.");
            if (!OwnsListener(pid_)) { Sleep(250); continue; }
            try
            {
                const auto models = api.Get(L"/v1/models", 1000);
                if (models.is_object() && models.contains("data") && models["data"].is_array())
                    for (const auto &item : models["data"])
                        if (item.is_object() && item.value("id", std::string()) == "maya-companion") return config;
            }
            catch (const std::exception &) {}
            Sleep(250);
        }
        throw std::runtime_error(cancelled.load() ? "Instant companion request cancelled." :
                                                   "Instant companion did not become ready.");
    }
};

inline Json TrimMessages(Json messages)
{
    if (!messages.is_array()) return messages;
    std::size_t start = messages.size(), turns = 0;
    for (std::size_t i = messages.size(); i > 0; --i)
        if (messages[i-1].is_object() && messages[i-1].value("role", std::string()) == "user")
        {
            if (++turns > 3) break;
            start = i - 1;
        }
    if (start == messages.size() || start == 0) return messages;
    Json result = Json::array();
    for (std::size_t i = 0; i < start; ++i)
        if (messages[i].is_object() && messages[i].value("role", std::string()) == "system") result.push_back(messages[i]);
    for (std::size_t i = start; i < messages.size(); ++i) result.push_back(messages[i]);
    return result;
}
}
