#pragma once
#include <windows.h>
#include <filesystem>
#include <string>
#include <vector>
#include "config.h"
#include "native/runtime_ownership.h"
void InitializeCOM();
class MayaRuntime {
public:
    explicit MayaRuntime(std::filesystem::path directory, unsigned short port = 65535,
        std::filesystem::path profile=L"maya-ds4.json", std::wstring loopbackHostOverride={},
        std::filesystem::path mcpConfig={}, std::filesystem::path privateRuntimeDirectory={});
    std::vector<Process> Owned();
    void CheckStopAccess();
    bool PortAvailable() const;
    bool ListenerOwned();
    bool OnlyStartedProcessesRemain();
    std::wstring Start();
    std::wstring Stop(bool onlyStarted = false);
    bool Ready();
    bool IsServer(const Process& p) const;
    bool IsChild(const Process& p) const;
    bool IsSupervisor(const Process& p) const;
private:
    bool StartedProcessesMatch(const std::vector<Process> &owned);
    std::filesystem::path root;
    std::filesystem::path configPath;
    std::filesystem::path privateRuntimeDirectory;
    std::wstring python;
    unsigned short port;
    std::wstring host;
    std::wstring listenHost;
    std::filesystem::path mcpConfigPath;
    DWORD startedPid = 0;
    unsigned long long startedCreated = 0;
    HANDLE parentPipe = INVALID_HANDLE_VALUE;
};
