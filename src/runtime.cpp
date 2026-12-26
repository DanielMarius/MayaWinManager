#include "runtime.h"
#include "native/http.h"
#include <wbemidl.h>
#include <wrl/client.h>
#include <shellapi.h>
#include <iphlpapi.h>
#include <winhttp.h>
#include <algorithm>
#include <array>
#include <fstream>
#include <stdexcept>
#include <cwctype>
using Microsoft::WRL::ComPtr;
namespace fs = std::filesystem;
namespace {
void Check(HRESULT hr) { if (FAILED(hr)) throw std::runtime_error("Windows management operation failed."); }
struct BString {
    BSTR value;
    explicit BString(const wchar_t* s) : value(SysAllocString(s)) {}
    ~BString() { SysFreeString(value); }
    operator BSTR() const { return value; }
};
ComPtr<IWbemServices> Management() {
    ComPtr<IWbemLocator> locator;
    Check(CoCreateInstance(CLSID_WbemLocator, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&locator)));
    ComPtr<IWbemServices> service;
    Check(locator->ConnectServer(BString(L"ROOT\\CIMV2"), nullptr, nullptr, nullptr, 0, nullptr, nullptr, &service));
    Check(CoSetProxyBlanket(service.Get(), RPC_C_AUTHN_WINNT, RPC_C_AUTHZ_NONE, nullptr,
        RPC_C_AUTHN_LEVEL_CALL, RPC_C_IMP_LEVEL_IMPERSONATE, nullptr, EOAC_NONE));
    return service;
}
std::wstring Property(IWbemClassObject* object, const wchar_t* name) {
    VARIANT v; VariantInit(&v);
    Check(object->Get(name, 0, &v, nullptr, nullptr));
    std::wstring result;
    if (v.vt == VT_BSTR && v.bstrVal) result = v.bstrVal;
    else if (v.vt == VT_I4) result = std::to_wstring(v.lVal);
    else if (v.vt == VT_UI4) result = std::to_wstring(v.ulVal);
    VariantClear(&v); return result;
}
std::wstring ProcessImagePath(DWORD id) {
    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, id);
    if (!process) return {};
    std::array<wchar_t, 32768> buffer{};
    DWORD length = static_cast<DWORD>(buffer.size());
    const bool ok = QueryFullProcessImageNameW(process, 0, buffer.data(), &length) != FALSE;
    CloseHandle(process);
    return ok ? std::wstring(buffer.data(), length) : std::wstring();
}
std::wstring ProcessCommandLine(DWORD id) {
    using QueryInformation = LONG (NTAPI*)(HANDLE, int, PVOID, ULONG, PULONG);
    const auto ntdll = GetModuleHandleW(L"ntdll.dll");
    const auto query = ntdll ? reinterpret_cast<QueryInformation>(GetProcAddress(ntdll, "NtQueryInformationProcess")) : nullptr;
    if (!query) return {};
    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, id);
    if (!process) return {};
    constexpr ULONG capacity = 128 * 1024;
    std::vector<BYTE> response(capacity);
    ULONG returned = 0;
    const LONG status = query(process, 60, response.data(), capacity, &returned); // ProcessCommandLineInformation
    CloseHandle(process);
    struct CommandLineValue { USHORT Length; USHORT MaximumLength; PWSTR Buffer; };
    if (status < 0 || returned < sizeof(CommandLineValue)) return {};
    const auto value = reinterpret_cast<const CommandLineValue*>(response.data());
    const auto begin = reinterpret_cast<ULONG_PTR>(response.data());
    const auto end = begin + std::min<ULONG>(returned, capacity);
    const auto text = reinterpret_cast<ULONG_PTR>(value->Buffer);
    if (!value->Length || value->Length % sizeof(wchar_t) || value->Length > value->MaximumLength ||
        text < begin || text > end || value->Length > end - text)
        return {};
    return std::wstring(value->Buffer, value->Length / sizeof(wchar_t));
}
unsigned long long Creation(const std::wstring& date) {
    if (date.size() != 25 || date[14] != L'.') throw std::runtime_error("Cannot verify process creation time.");
    auto number = [&](size_t at, size_t n) { return static_cast<WORD>(std::stoul(date.substr(at, n))); };
    SYSTEMTIME s{};
    s.wYear=number(0,4); s.wMonth=number(4,2); s.wDay=number(6,2);
    s.wHour=number(8,2); s.wMinute=number(10,2); s.wSecond=number(12,2);
    auto micro=std::stoul(date.substr(15,6)); s.wMilliseconds=static_cast<WORD>(micro/1000);
    FILETIME f{}; if (!SystemTimeToFileTime(&s,&f)) throw std::runtime_error("Invalid process time.");
    ULARGE_INTEGER ticks{}; ticks.LowPart=f.dwLowDateTime; ticks.HighPart=f.dwHighDateTime;
    auto offset=static_cast<long long>(std::stol(date.substr(22,3)))*600000000LL;
    return ticks.QuadPart + (micro%1000)*10 - (date[21]==L'+' ? offset : -offset);
}
std::vector<Process> Snapshot() {
    auto service=Management(); ComPtr<IEnumWbemClassObject> entries;
    Check(service->ExecQuery(BString(L"WQL"), BString(L"SELECT ProcessId,ParentProcessId,ExecutablePath,CommandLine,CreationDate FROM Win32_Process WHERE Name='python.exe' OR Name='pythonw.exe' OR Name='maya-ds4.exe'"),
        WBEM_FLAG_FORWARD_ONLY|WBEM_FLAG_RETURN_IMMEDIATELY, nullptr, &entries));
    std::vector<Process> result;
    for (;;) {
        ComPtr<IWbemClassObject> item; ULONG count=0;
        Check(entries->Next(10000,1,&item,&count)); if (!count) break;
        const auto id=std::stoul(Property(item.Get(),L"ProcessId"));
        auto exe=Property(item.Get(),L"ExecutablePath");
        if (exe.empty()) exe=ProcessImagePath(static_cast<DWORD>(id));
        if (exe.empty()) continue;
        Process p; p.id=static_cast<DWORD>(id);
        p.parent=std::stoul(Property(item.Get(),L"ParentProcessId")); p.exe=std::move(exe);
        p.command=Property(item.Get(),L"CommandLine");
        if (p.command.empty()) p.command=ProcessCommandLine(p.id);
        p.created=Creation(Property(item.Get(),L"CreationDate"));
        result.push_back(p);
    }
    return result;
}
bool PortBusy(unsigned short port) {
    if (!port) return false;
    DWORD size=0; GetExtendedTcpTable(nullptr,&size,FALSE,AF_INET,TCP_TABLE_OWNER_PID_LISTENER,0);
    std::vector<BYTE> bytes(size);
    if (GetExtendedTcpTable(bytes.data(),&size,FALSE,AF_INET,TCP_TABLE_OWNER_PID_LISTENER,0)!=NO_ERROR)
        throw std::runtime_error("Cannot check Maya's port safely.");
    auto table=reinterpret_cast<MIB_TCPTABLE_OWNER_PID*>(bytes.data());
    for (DWORD i=0;i<table->dwNumEntries;++i) {
        DWORD p=table->table[i].dwLocalPort;
        if (static_cast<unsigned short>(((p&255)<<8)|((p>>8)&255))==port) return true;
    }
    return false;
}
bool PortOwnedByServer(unsigned short port, const std::vector<Process>& owned) {
    DWORD size=0; GetExtendedTcpTable(nullptr,&size,FALSE,AF_INET,TCP_TABLE_OWNER_PID_LISTENER,0);
    std::vector<BYTE> bytes(size);
    if(GetExtendedTcpTable(bytes.data(),&size,FALSE,AF_INET,TCP_TABLE_OWNER_PID_LISTENER,0)!=NO_ERROR)
        throw std::runtime_error("Cannot verify Maya's listening process; nothing was stopped.");
    auto table=reinterpret_cast<MIB_TCPTABLE_OWNER_PID*>(bytes.data());
    bool found=false;
    for(DWORD i=0;i<table->dwNumEntries;++i) {
        const auto& row=table->table[i]; const DWORD p=row.dwLocalPort;
        if(static_cast<unsigned short>(((p&255)<<8)|((p>>8)&255))!=port) continue;
        if(!std::any_of(owned.begin(),owned.end(),[&](const Process& process) {
            return process.server && process.id==row.dwOwningPid;
        })) throw std::runtime_error("Maya's port has an unverified listener; nothing was stopped.");
        found=true;
    }
    return found;
}
struct Held {
    HANDLE handle{}; Process process;
    ~Held() { if(handle) CloseHandle(handle); }
};
HANDLE Verify(const Process& p) {
    HANDLE h=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_TERMINATE|SYNCHRONIZE,FALSE,p.id);
    if (!h) {
        const DWORD error = GetLastError();
        if (error == ERROR_ACCESS_DENIED)
            throw std::runtime_error("Windows denied this Manager access to a Maya process. Run Maya and Broker under the same non-elevated user token before enabling Broker; no Maya state was changed.");
        throw std::runtime_error("A Maya process changed or cannot be accessed. Nothing was stopped; retry.");
    }
    FILETIME created{},exit{},kernel{},user{}; wchar_t exe[32768]{}; DWORD length=32768;
    bool valid=GetProcessTimes(h,&created,&exit,&kernel,&user) && QueryFullProcessImageNameW(h,0,exe,&length);
    ULARGE_INTEGER time{}; time.LowPart=created.dwLowDateTime; time.HighPart=created.dwHighDateTime;
    if (!MayaRuntimeProcessIdentityMatches(p, valid, time.QuadPart, exe)) {
        CloseHandle(h); throw std::runtime_error("Process identity changed. Nothing was stopped; retry.");
    }
    return h;
}
}
void InitializeCOM() {
    Check(CoInitializeEx(nullptr,COINIT_MULTITHREADED));
    HRESULT hr=CoInitializeSecurity(nullptr,-1,nullptr,nullptr,RPC_C_AUTHN_LEVEL_DEFAULT,
        RPC_C_IMP_LEVEL_IMPERSONATE,nullptr,EOAC_NONE,nullptr);
    if (hr!=RPC_E_TOO_LATE) Check(hr);
}
MayaRuntime::MayaRuntime(fs::path directory,unsigned short port,fs::path profile,std::wstring loopbackHostOverride,
    fs::path mcpConfig,fs::path privateRuntimeDirectory)
    : root(std::move(directory)),configPath(profile.is_absolute()?std::move(profile):root/profile),
      privateRuntimeDirectory(std::move(privateRuntimeDirectory)),port(port),mcpConfigPath(std::move(mcpConfig)) {
    Configuration config(root,configPath,true,this->privateRuntimeDirectory);
    configPath=ResolveMayaProfilePath(root,configPath,this->privateRuntimeDirectory);
    if(!loopbackHostOverride.empty() && loopbackHostOverride!=L"127.0.0.1")
        throw std::runtime_error("A Maya runtime host override must be loopback.");
    if(loopbackHostOverride.empty()) { listenHost=config.host; host=config.ConnectHost(); }
    else { listenHost=std::move(loopbackHostOverride); host=listenHost; }
    if(this->port==65535) this->port=config.port;
    if(!mcpConfigPath.empty() && !fs::is_regular_file(mcpConfigPath))
        throw std::runtime_error("Maya Broker's MCP config is missing or is not a regular file.");
    std::wifstream file(root/L".venv"/L"pyvenv.cfg"); std::wstring line;
    while (std::getline(file,line)) if (line.rfind(L"home = ",0)==0) {
        if (!line.empty() && line.back()==L'\r') line.pop_back();
        python=(fs::path(line.substr(7))/L"python.exe").wstring(); break;
    }
    if (python.empty()) throw std::runtime_error("Maya's Python environment is missing.");
}
bool MayaRuntime::IsServer(const Process& p) const {
    return MayaRuntimeIsServer(root, python, configPath, p);
}
bool MayaRuntime::IsChild(const Process& p) const {
    return MayaRuntimeIsChild(root, python, p);
}
bool MayaRuntime::IsSupervisor(const Process& p) const {
    return MayaRuntimeIsSupervisor(root, python, configPath, p);
}
std::vector<Process> MayaRuntime::Owned() {
    auto all=Snapshot(); std::vector<Process> owned;
    for (auto p:all) if (IsServer(p)) { p.server=true; owned.push_back(p); }
    for (auto p:all) if (IsSupervisor(p) &&
        std::none_of(owned.begin(),owned.end(),[&](auto& q){return q.id==p.id;})) owned.push_back(p);
    bool changed;
    do {
        changed=false;
        for (auto p:all) if (IsChild(p) &&
            std::none_of(owned.begin(),owned.end(),[&](auto& q){return q.id==p.id;}) &&
            std::any_of(owned.begin(),owned.end(),[&](auto& q){return q.id==p.parent && p.created>=q.created;})) {
            owned.push_back(p); changed=true;
        }
    } while(changed);
    return owned;
}
void MayaRuntime::CheckStopAccess() {
    const auto owned = Owned();
    if (owned.size() > MAXIMUM_WAIT_OBJECTS)
        throw std::runtime_error("Unexpected Maya process count; Broker did not change Maya.");
    std::vector<std::unique_ptr<Held>> handles;
    handles.reserve(owned.size());
    for (const auto& process : owned) {
        auto held = std::make_unique<Held>();
        held->process = process;
        held->handle = Verify(process);
        handles.push_back(std::move(held));
    }
}
bool MayaRuntime::PortAvailable() const {
    return !PortBusy(port);
}
bool MayaRuntime::ListenerOwned() {
    return port && PortOwnedByServer(port, Owned());
}
bool MayaRuntime::Ready() {
    if (!port) return false;
    HINTERNET session=WinHttpOpen(L"Maya Control",WINHTTP_ACCESS_TYPE_NO_PROXY,nullptr,nullptr,0);
    if(!session) return false;
    WinHttpSetTimeouts(session,500,500,500,500);
    auto connection=WinHttpConnect(session,host.c_str(),port,0);
    auto request=connection ? WinHttpOpenRequest(connection,L"GET",L"/health",nullptr,nullptr,nullptr,0) : nullptr;
    DWORD status=0,size=sizeof(status);
    if(request && WinHttpSendRequest(request,nullptr,0,nullptr,0,0,0) && WinHttpReceiveResponse(request,nullptr))
        WinHttpQueryHeaders(request,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,nullptr,&status,&size,nullptr);
    if(request) WinHttpCloseHandle(request); if(connection) WinHttpCloseHandle(connection);
    WinHttpCloseHandle(session); return status==200;
}
bool MayaRuntime::OnlyStartedProcessesRemain() { return StartedProcessesMatch(Owned()); }
bool MayaRuntime::StartedProcessesMatch(const std::vector<Process> &owned) {
    if (!startedPid || !startedCreated) return false;
    const auto all=Snapshot();
    for (const auto &process:owned) {
        auto current=process;
        bool found=false;
        for (size_t depth=0;depth<=all.size();++depth) {
            if (current.id==startedPid && current.created>=startedCreated-9 && current.created<=startedCreated+9) { found=true; break; }
            const auto parent=std::find_if(all.begin(),all.end(),[&](const Process &p) {
                return p.id==current.parent && p.created<=current.created;
            });
            if (parent==all.end()) break;
            current=*parent;
        }
        if (!found) return false;
    }
    return true;
}
std::wstring MayaRuntime::Start() {
    if(!Owned().empty()) return Ready() ? L"Maya is running." : L"Maya is already starting.";
    if(parentPipe!=INVALID_HANDLE_VALUE) { CloseHandle(parentPipe); parentPipe=INVALID_HANDLE_VALUE; }
    for(auto& p:Snapshot()) if(SamePath(p.exe,(root/L"build"/L"maya-ds4.exe").wstring()))
        throw std::runtime_error("A Maya engine exists without a verified server. Inspect it before starting another.");
    if(PortBusy(port)) throw std::runtime_error("The configured port belongs to another process. It was left untouched.");
    const auto pythonExe=root/L".venv"/L"Scripts"/L"python.exe";
    const auto launcher=root/L"maya.py";
    if(!fs::exists(pythonExe) || !fs::exists(launcher)) throw std::runtime_error("Maya's private Python launcher is missing.");
    Configuration config(root,configPath,true,privateRuntimeDirectory);
    auto quote=[](const fs::path& path) { return L"\""+path.wstring()+L"\""; };
    std::wstring command;
    if(mcpConfigPath.empty()) {
        command=L"\""+pythonExe.wstring()+L"\" -u \""+launcher.wstring()+L"\" --config \""+
            configPath.wstring()+L"\" --host \""+listenHost+L"\" --port "+std::to_wstring(port);
    } else {
        const auto server= root/L"serve"/L"server.py";
        if(!fs::is_regular_file(server)) throw std::runtime_error("Maya's API server script is missing.");
        command=quote(pythonExe)+L" -u "+quote(server)+L" --engine maya --config "+quote(configPath)+
            L" --host "+quote(listenHost)+L" --port "+std::to_wstring(port)+L" --mcp-config "+quote(mcpConfigPath)+
            L" --parent-pipe";
    }
    const auto compilerTemp=root/L"build"/L"manager-compiler-tmp";
    std::error_code tempError;
    fs::create_directories(compilerTemp,tempError);
    if(tempError || !fs::is_directory(compilerTemp)) throw std::runtime_error("Maya's compiler temp directory is unavailable.");
    if(!SetEnvironmentVariableW(L"TEMP",compilerTemp.c_str()) || !SetEnvironmentVariableW(L"TMP",compilerTemp.c_str()))
        throw std::runtime_error("Windows could not set Maya's compiler temp directory (error "+std::to_string(GetLastError())+").");
    SetEnvironmentVariableW(L"PYTHONIOENCODING",L"utf-8");
    STARTUPINFOW startup{}; startup.cb=sizeof(startup); startup.dwFlags=STARTF_USESHOWWINDOW; startup.wShowWindow=SW_HIDE;
    PROCESS_INFORMATION process{};
    if(mcpConfigPath.empty()) {
        if(!CreateProcessW(pythonExe.c_str(),command.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,root.c_str(),&startup,&process))
            throw std::runtime_error("Windows could not start Maya (CreateProcess error "+std::to_string(GetLastError())+").");
    } else {
        SECURITY_ATTRIBUTES inherit{sizeof(inherit),nullptr,TRUE};
        HANDLE childInput=INVALID_HANDLE_VALUE, parentInput=INVALID_HANDLE_VALUE;
        if(!CreatePipe(&childInput,&parentInput,&inherit,0))
            throw std::runtime_error("Windows could not create Maya's private parent pipe.");
        if(!SetHandleInformation(parentInput,HANDLE_FLAG_INHERIT,0)) {
            CloseHandle(childInput); CloseHandle(parentInput);
            throw std::runtime_error("Windows could not protect Maya's parent pipe.");
        }
        HANDLE nullOutput=CreateFileW(L"NUL",GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,&inherit,
            OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(nullOutput==INVALID_HANDLE_VALUE) {
            CloseHandle(childInput); CloseHandle(parentInput);
            throw std::runtime_error("Windows could not open a hidden output handle for Maya.");
        }
        SIZE_T attributeBytes=0;
        InitializeProcThreadAttributeList(nullptr,1,0,&attributeBytes);
        std::vector<unsigned char> attributeStorage(attributeBytes);
        auto* attributes=reinterpret_cast<PPROC_THREAD_ATTRIBUTE_LIST>(attributeStorage.data());
        if(!InitializeProcThreadAttributeList(attributes,1,0,&attributeBytes)) {
            CloseHandle(childInput); CloseHandle(parentInput); CloseHandle(nullOutput);
            throw std::runtime_error("Windows could not prepare Maya's private launch handles.");
        }
        HANDLE inheritedHandles[]{childInput,nullOutput};
        const BOOL updated=UpdateProcThreadAttribute(attributes,0,PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
            inheritedHandles,sizeof(inheritedHandles),nullptr,nullptr);
        STARTUPINFOEXW extended{};
        extended.StartupInfo.cb=sizeof(extended);
        extended.StartupInfo.dwFlags=STARTF_USESHOWWINDOW|STARTF_USESTDHANDLES;
        extended.StartupInfo.wShowWindow=SW_HIDE;
        extended.StartupInfo.hStdInput=childInput;
        extended.StartupInfo.hStdOutput=nullOutput;
        extended.StartupInfo.hStdError=nullOutput;
        extended.lpAttributeList=attributes;
        const BOOL started=updated && CreateProcessW(pythonExe.c_str(),command.data(),nullptr,nullptr,TRUE,
            CREATE_NO_WINDOW|EXTENDED_STARTUPINFO_PRESENT,nullptr,root.c_str(),
            reinterpret_cast<LPSTARTUPINFOW>(&extended),&process);
        const DWORD startError=started?ERROR_SUCCESS:GetLastError();
        DeleteProcThreadAttributeList(attributes);
        CloseHandle(childInput); CloseHandle(nullOutput);
        if(!started) {
            CloseHandle(parentInput);
            throw std::runtime_error("Windows could not start Maya's Broker-owned API server (CreateProcess error "+
                std::to_string(startError)+").");
        }
        parentPipe=parentInput;
    }
    FILETIME created{}, exited{}, kernel{}, user{};
    if (GetProcessTimes(process.hProcess,&created,&exited,&kernel,&user)) {
        ULARGE_INTEGER time{}; time.LowPart=created.dwLowDateTime; time.HighPart=created.dwHighDateTime;
        startedPid=process.dwProcessId; startedCreated=time.QuadPart;
    }
    CloseHandle(process.hThread); CloseHandle(process.hProcess);
    return L"Maya is starting hidden. Allow 1-2 minutes to load.";
}
std::wstring MayaRuntime::Stop(bool onlyStarted) {
    auto owned=Owned();
    if (onlyStarted && !StartedProcessesMatch(owned))
        throw std::runtime_error("Runtime ownership changed; nothing was stopped.");
    if(owned.empty()) {
        if(parentPipe!=INVALID_HANDLE_VALUE) { CloseHandle(parentPipe); parentPipe=INVALID_HANDLE_VALUE; }
        return L"Maya is not running.";
    }
    if(owned.size()>MAXIMUM_WAIT_OBJECTS) throw std::runtime_error("Unexpected Maya process count; nothing was stopped.");
    std::vector<std::unique_ptr<Held>> handles;
    for(auto& p:owned) { auto h=std::make_unique<Held>(); h->process=p; h->handle=Verify(p); handles.push_back(std::move(h)); }
    // Hold verified handles before stopping anything; PID reuse cannot redirect a stop.
    std::vector<HANDLE> wait; for(auto& h:handles) wait.push_back(h->handle);
    if(parentPipe!=INVALID_HANDLE_VALUE) {
        CloseHandle(parentPipe); parentPipe=INVALID_HANDLE_VALUE;
        if(WaitForMultipleObjects(static_cast<DWORD>(wait.size()),wait.data(),TRUE,150000)==WAIT_OBJECT_0)
            return L"Maya stopped gracefully.";
    } else if(PortOwnedByServer(port,owned)) {
        // Terminating the supervisor first can kill the engine while it writes its KV slots.
        Configuration config(root,configPath,true,privateRuntimeDirectory);
        config.host=host; config.port=port;
        MayaHttp api(config);
        const auto health=api.Get(L"/health",5000);
        const auto status=api.Get(L"/status",5000);
        if(MayaRuntimeUnloadNeeded(health,status,Utf8(config.model))) {
            const Json body=Json::object();
            const auto reply=api.Request(L"POST",L"/models/unload",&body,15*60*1000);
            const auto result=Json::parse(reply.body,nullptr,false);
            if(reply.status!=200 || !result.is_object() || !result.contains("status") ||
               !result["status"].is_object() || result["status"].value("value",std::string())!="unloaded")
                throw std::runtime_error("Maya did not confirm a graceful unload; it was left running.");
            const auto after=api.Get(L"/health",5000);
            if(!after.contains("unloaded") || !after["unloaded"].is_boolean() || !after["unloaded"].get<bool>())
                throw std::runtime_error("Maya's unloaded state could not be verified; it was left running.");
        }
    }
    // Windows venv launchers and job objects can stop several processes together.
    // Stop the deepest server first, and wait for each handle to signal before continuing.
    const auto depth = [&](const Process &process) {
        size_t result=0;
        DWORD parent=process.parent;
        while(result<owned.size()) {
            const auto found=std::find_if(owned.begin(),owned.end(),[&](const Process &p){return p.id==parent;});
            if(found==owned.end()) break;
            ++result; parent=found->parent;
        }
        return result;
    };
    std::stable_sort(handles.begin(),handles.end(),[&](const auto &a,const auto &b) {
        if(a->process.server!=b->process.server) return a->process.server;
        return depth(a->process)>depth(b->process);
    });
    for(auto& h:handles) {
        try { MayaStopVerifiedProcess(h->handle); }
        catch(const std::exception &error) {
            throw std::runtime_error(std::string(error.what())+" PID "+std::to_string(h->process.id)+".");
        }
    }
    if(WaitForMultipleObjects(static_cast<DWORD>(wait.size()),wait.data(),TRUE,10000)!=WAIT_OBJECT_0)
        throw std::runtime_error("Maya has not finished stopping. Restart was cancelled.");
    return L"Maya stopped.";
}
