#include <winsock2.h>
#include "runtime.h"
#include "authenticode.h"
#include "manager_release_policy.h"
#include "native/update_endpoint.h"
#include "native/startup_watch.h"
#include "native/update_preflight.h"
#include "native/update_preserve.h"
#include "native/update_stash_restore.h"
#include "native/github_repo.h"
#include "native/broker_process.h"
#include "native/broker_update_policy.h"
#include "native/manager_root_discovery.h"
#include "native/agent_workspace.h"
#include "native/maya_agent_host_tools.h"
#include "native/agent_document.h"
#include "native/agent_sqlite.h"
#include "../Broker/src/broker_paths.h"
#include "../Broker/src/broker_policy.h"
#include "../Broker/src/stale_recovery_policy.h"
#include "comfy_package.h"
#include "maya_bootstrap.h"
#include "agent_video_install.h"
#include <dxgi.h>
#include <iphlpapi.h>
#include <tlhelp32.h>
#include <winhttp.h>
#include <wincrypt.h>
#include <urlmon.h>
#include <wrl/client.h>
#include <iostream>
#include <thread>
#include <chrono>
#include <vector>
#include <algorithm>
#include <array>
#include <fstream>
#include <iterator>
#include <cctype>
#pragma comment(lib, "dxgi.lib")
#ifdef MAYA_WORKER_INSTALL_LAUNCH_TEST
extern "C" HINSTANCE WINAPI MayaWorkerInstallLaunchTestShellExecute(HWND, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR, INT);
#define MAYA_WORKER_INSTALL_SHELL_EXECUTE MayaWorkerInstallLaunchTestShellExecute
#else
#define MAYA_WORKER_INSTALL_SHELL_EXECUTE ShellExecuteW
#endif
std::filesystem::path WorkerManagerDirectory() {
    std::wstring module(32768, L'\0');
    const DWORD length = GetModuleFileNameW(nullptr, module.data(), static_cast<DWORD>(module.size()));
    if (!length || length >= module.size())
        throw std::runtime_error("Could not locate Maya Manager's Worker directory.");
    module.resize(length);
    const auto directory = maya_manager::DiscoverManagerRoot(
        std::filesystem::path(module),
        [](const std::filesystem::path &path) { return std::filesystem::is_regular_file(path); });
    if (directory.empty()) throw std::runtime_error("Maya Manager's Worker directory is invalid.");
    return directory;
}
Json JsonEndpoint(const Configuration& config, const wchar_t *path) {
    HINTERNET session=WinHttpOpen(L"Maya Control",WINHTTP_ACCESS_TYPE_NO_PROXY,nullptr,nullptr,0);
    if(!session) return {};
    WinHttpSetTimeouts(session,750,750,750,750);
    auto connection=WinHttpConnect(session,config.ConnectHost().c_str(),config.port,0);
    auto request=connection?WinHttpOpenRequest(connection,L"GET",path,nullptr,nullptr,nullptr,0):nullptr;
    std::string body; DWORD status=0,size=sizeof(status);
    if(request && WinHttpSendRequest(request,nullptr,0,nullptr,0,0,0) && WinHttpReceiveResponse(request,nullptr)) {
        WinHttpQueryHeaders(request,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,nullptr,&status,&size,nullptr);
        char buffer[4096]; DWORD count=0;
        while(body.size()<65536 && WinHttpReadData(request,buffer,sizeof(buffer),&count) && count) body.append(buffer,count);
    }
    if(request) WinHttpCloseHandle(request); if(connection) WinHttpCloseHandle(connection); WinHttpCloseHandle(session);
    if(status!=200) return {};
    return Json::parse(body,nullptr,false);
}
Json Health(const Configuration& config) { return JsonEndpoint(config,L"/health"); }
Json ServerStatus(const Configuration& config) { return JsonEndpoint(config,L"/status"); }
bool HealthHasModel(const Json& health) {
    return health.is_object() && health.contains("model") && health["model"].is_string() &&
        !health["model"].get<std::string>().empty();
}
bool HealthModelReady(const Json& health) {
    return MayaHealthModelReady(health);
}
void WaitForMayaIdle(const Configuration &config, DWORD timeoutMs=1800000) {
    const auto deadline=GetTickCount64()+timeoutMs;
    int idleSamples=0;
    while(GetTickCount64()<deadline) {
        const auto status=ServerStatus(config);
        const bool verified=status.is_object() && status.contains("busy") && status["busy"].is_boolean() &&
            !status["busy"].get<bool>() && status.contains("queued") && status["queued"].is_number_integer() &&
            status["queued"].get<int64_t>()==0;
        if(verified) {
            if(++idleSamples>=2) return;
        } else idleSamples=0;
        Sleep(1000);
    }
    throw std::runtime_error("Maya's request queue did not become verifiably idle within 30 minutes; the update was not started.");
}
bool WaitForHealthyModel(const Configuration &config, const std::string &version, DWORD timeoutMs) {
    const auto deadline=GetTickCount64()+timeoutMs;
    while(GetTickCount64()<deadline) {
        const auto health=Health(config);
        if(HealthModelReady(health) && (version.empty() || health.value("version",std::string())==version)) return true;
        Sleep(1000);
    }
    return false;
}
Json UpdateRequest(const Configuration& config,bool post,bool force=false) {
    HINTERNET session=WinHttpOpen(L"Maya Control",WINHTTP_ACCESS_TYPE_NO_PROXY,nullptr,nullptr,0);
    if(!session) throw std::runtime_error("Cannot open Maya's update endpoint.");
    WinHttpSetTimeouts(session,3000,3000,5000,5000);
    auto connection=WinHttpConnect(session,config.ConnectHost().c_str(),config.port,0);
    auto request=connection?WinHttpOpenRequest(connection,post?L"POST":L"GET",MayaUpdateEndpointPath(post,force),nullptr,nullptr,nullptr,0):nullptr;
    std::string body; DWORD status=0,size=sizeof(status);
    std::wstring headers=L"Content-Type: application/json\r\n";
    if(!config.apiKey.empty()) {
        if(config.apiKey.find_first_of(L"\r\n")!=std::wstring::npos) {
            if(request) WinHttpCloseHandle(request); if(connection) WinHttpCloseHandle(connection); WinHttpCloseHandle(session);
            throw std::runtime_error("The configured API key contains invalid header characters.");
        }
        headers+=L"Authorization: Bearer "+config.apiKey+L"\r\n";
    }
    BOOL sent=request && WinHttpAddRequestHeaders(request,headers.c_str(),static_cast<DWORD>(headers.size()),WINHTTP_ADDREQ_FLAG_ADD) &&
        WinHttpSendRequest(request,nullptr,0,post?const_cast<char*>("{}"):nullptr,post?2:0,post?2:0,0) &&
        WinHttpReceiveResponse(request,nullptr);
    if(sent) {
        WinHttpQueryHeaders(request,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,nullptr,&status,&size,nullptr);
        char buffer[4096]; DWORD count=0;
        while(body.size()<65536 && WinHttpReadData(request,buffer,sizeof(buffer),&count) && count) body.append(buffer,count);
    }
    if(request) WinHttpCloseHandle(request); if(connection) WinHttpCloseHandle(connection); WinHttpCloseHandle(session);
    if(!sent) throw std::runtime_error("Maya's update endpoint could not be reached.");
    auto json=Json::parse(body,nullptr,false);
    if(json.is_discarded()) throw std::runtime_error("Maya returned an invalid update response.");
    if(status!=200 && status!=202) {
        std::string message="Maya rejected the update request.";
        if(json.contains("error") && json["error"].is_string()) message=json["error"].get<std::string>();
        else if(json.contains("error") && json["error"].is_object() && json["error"].contains("message") && json["error"]["message"].is_string()) message=json["error"]["message"].get<std::string>();
        throw std::runtime_error(message);
    }
    return json;
}
std::wstring Quote(const std::wstring& value) {
    std::wstring out=L"\""; size_t slashes=0;
    for(wchar_t c:value) {
        if(c==L'\\') { ++slashes; continue; }
        if(c==L'\"') out.append(slashes*2+1,L'\\'); else out.append(slashes,L'\\');
        out+=c; slashes=0;
    }
    out.append(slashes*2,L'\\'); out+=L'\"'; return out;
}
std::string Utf8Output(const std::string& value) {
    if(value.empty()) return {};
    int size=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,value.data(),static_cast<int>(value.size()),nullptr,0);
    if(size) return value;
    size=MultiByteToWideChar(CP_ACP,0,value.data(),static_cast<int>(value.size()),nullptr,0);
    if(!size) return "Dependency output could not be decoded using the Windows code page.";
    std::wstring wide(size,L' ');
    MultiByteToWideChar(CP_ACP,0,value.data(),static_cast<int>(value.size()),wide.data(),size);
    return Utf8(wide);
}
std::pair<bool,std::string> DependencyCheck(const std::filesystem::path& root,const std::filesystem::path& profile) {
    auto config=profile.is_absolute()?profile:root/profile;
    auto python=root/L".venv"/L"Scripts"/L"python.exe";
    if(!std::filesystem::exists(python)) return {false,"Maya's private Python environment is missing."};
    std::ifstream configFile(config, std::ios::binary);
    if (!configFile) return {false, "The selected Maya model config could not be read."};
    const auto modelConfig = Json::parse(configFile, nullptr, false);
    if (modelConfig.is_discarded() || !modelConfig.is_object())
        return {false, "The selected Maya model config is invalid JSON."};
    const auto model = MayaDependencyCheckModel(modelConfig);
    SECURITY_ATTRIBUTES security{sizeof(security),nullptr,TRUE}; HANDLE read=nullptr,write=nullptr;
    HANDLE nullFile=CreateFileW(L"NUL",GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,&security,OPEN_EXISTING,0,nullptr);
    if(nullFile==INVALID_HANDLE_VALUE || !CreatePipe(&read,&write,&security,0) || !SetHandleInformation(read,HANDLE_FLAG_INHERIT,0)) {
        if(read) CloseHandle(read); if(write) CloseHandle(write); if(nullFile!=INVALID_HANDLE_VALUE) CloseHandle(nullFile);
        return {false,"Cannot start Maya's read-only dependency check."};
    }
    STARTUPINFOW startup{sizeof(startup)}; startup.dwFlags=STARTF_USESTDHANDLES|STARTF_USESHOWWINDOW;
    startup.wShowWindow=SW_HIDE; startup.hStdOutput=write; startup.hStdError=write; startup.hStdInput=nullFile;
    PROCESS_INFORMATION process{};
    std::wstring command=Quote(python.wstring())+L" "+Quote((root/L"maya.py").wstring())+L" --check"+
        (model.empty() ? L"" : L" --model "+model)+L" --config "+Quote(config.wstring());
    BOOL created=CreateProcessW(python.c_str(),command.data(),nullptr,nullptr,TRUE,CREATE_NO_WINDOW,nullptr,root.c_str(),&startup,&process);
    CloseHandle(write); CloseHandle(nullFile); write=nullptr;
    if(!created) { CloseHandle(read); return {false,"Maya's read-only dependency check could not start."}; }
    std::string output; DWORD exitCode=STILL_ACTIVE; ULONGLONG began=GetTickCount64(); bool timeout=false;
    for(;;) {
        DWORD available=0;
        if(PeekNamedPipe(read,nullptr,0,nullptr,&available,nullptr) && available) {
            char buffer[2048]; DWORD count=0;
            if(ReadFile(read,buffer,std::min<DWORD>(available,sizeof(buffer)),&count,nullptr) && count) {
                if(output.size()<30000) output.append(buffer,std::min<size_t>(count,30000-output.size()));
            }
        }
        if(WaitForSingleObject(process.hProcess,100)==WAIT_OBJECT_0) {
            DWORD available=0; if(PeekNamedPipe(read,nullptr,0,nullptr,&available,nullptr) && available) continue;
            GetExitCodeProcess(process.hProcess,&exitCode); break;
        }
        if(GetTickCount64()-began>120000) { timeout=true; TerminateProcess(process.hProcess,1); WaitForSingleObject(process.hProcess,2000); break; }
    }
    CloseHandle(read); CloseHandle(process.hThread); CloseHandle(process.hProcess);
    bool ok=!timeout && exitCode==0 && output.find("This PC can run Maya.")!=std::string::npos;
    if(timeout) output="Dependency check timed out after 2 minutes.\n"+output;
    return {ok,Utf8Output(output)};
}
bool RunCheck(const std::filesystem::path& root,const std::filesystem::path& python,const std::wstring& prefix,
    std::string& output) {
    SECURITY_ATTRIBUTES security{sizeof(security),nullptr,TRUE}; HANDLE read=nullptr,write=nullptr;
    HANDLE nullFile=CreateFileW(L"NUL",GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,&security,OPEN_EXISTING,0,nullptr);
    if(nullFile==INVALID_HANDLE_VALUE || !CreatePipe(&read,&write,&security,0) || !SetHandleInformation(read,HANDLE_FLAG_INHERIT,0)) {
        if(read) CloseHandle(read); if(write) CloseHandle(write); if(nullFile!=INVALID_HANDLE_VALUE) CloseHandle(nullFile);
        output="Cannot start Maya's read-only dependency check."; return false;
    }
    STARTUPINFOW startup{sizeof(startup)}; startup.dwFlags=STARTF_USESTDHANDLES|STARTF_USESHOWWINDOW;
    startup.wShowWindow=SW_HIDE; startup.hStdOutput=write; startup.hStdError=write; startup.hStdInput=nullFile;
    PROCESS_INFORMATION process{};
    std::wstring command=Quote(python.wstring())+MayaPythonSelectorArgument(prefix)+L" "+Quote((root/L"maya.py").wstring())+
        L" --check";
    BOOL created=CreateProcessW(python.c_str(),command.data(),nullptr,nullptr,TRUE,CREATE_NO_WINDOW,nullptr,root.c_str(),&startup,&process);
    CloseHandle(write); CloseHandle(nullFile);
    if(!created) { CloseHandle(read); output="Maya's read-only dependency check could not start."; return false; }
    DWORD exitCode=STILL_ACTIVE; ULONGLONG began=GetTickCount64(); bool timeout=false;
    for(;;) {
        DWORD available=0;
        if(PeekNamedPipe(read,nullptr,0,nullptr,&available,nullptr) && available) {
            char buffer[2048]; DWORD count=0;
            if(ReadFile(read,buffer,std::min<DWORD>(available,sizeof(buffer)),&count,nullptr) && count && output.size()<30000)
                output.append(buffer,std::min<size_t>(count,30000-output.size()));
        }
        if(WaitForSingleObject(process.hProcess,100)==WAIT_OBJECT_0) {
            DWORD available=0; if(PeekNamedPipe(read,nullptr,0,nullptr,&available,nullptr) && available) continue;
            GetExitCodeProcess(process.hProcess,&exitCode); break;
        }
        if(GetTickCount64()-began>120000) { timeout=true; TerminateProcess(process.hProcess,1); WaitForSingleObject(process.hProcess,2000); break; }
    }
    CloseHandle(read); CloseHandle(process.hThread); CloseHandle(process.hProcess);
    if(timeout) output="Dependency check timed out after 2 minutes.\n"+output;
    return !timeout && exitCode==0 && output.find("This PC can run Maya.")!=std::string::npos;
}
struct MayaHostGpuAdapter {
    std::string name;
    ULONGLONG dedicatedMemory;
    ULONGLONG sharedMemory;
};
std::vector<MayaHostGpuAdapter> MayaHostGpuAdapters() {
    std::vector<MayaHostGpuAdapter> adapters;
    Microsoft::WRL::ComPtr<IDXGIFactory1> factory;
    if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory)))) return adapters;
    for (UINT index=0; index<32; ++index) {
        Microsoft::WRL::ComPtr<IDXGIAdapter1> adapter;
        const HRESULT enumerated=factory->EnumAdapters1(index,&adapter);
        if (enumerated==DXGI_ERROR_NOT_FOUND) break;
        if (FAILED(enumerated) || !adapter) continue;
        DXGI_ADAPTER_DESC1 description{};
        if (FAILED(adapter->GetDesc1(&description)) || (description.Flags&DXGI_ADAPTER_FLAG_SOFTWARE)) continue;
        auto name=Utf8(description.Description);
        if (!name.empty()) adapters.push_back({std::move(name),
            static_cast<ULONGLONG>(description.DedicatedVideoMemory),
            static_cast<ULONGLONG>(description.SharedSystemMemory)});
    }
    return adapters;
}
std::string MayaHostHardwareReport(const std::filesystem::path& root) {
    constexpr ULONGLONG gib=1024ULL*1024ULL*1024ULL;
    auto formatGiB=[=](ULONGLONG bytes) {
        return std::to_string(bytes/gib)+"."+std::to_string((bytes%gib)/(gib/10))+" GiB";
    };
    auto registryString=[](const wchar_t* key,const wchar_t* name) {
        std::array<wchar_t,256> value{};
        DWORD bytes=static_cast<DWORD>(sizeof(value));
        if(RegGetValueW(HKEY_LOCAL_MACHINE,key,name,RRF_RT_REG_SZ,nullptr,value.data(),&bytes)!=ERROR_SUCCESS)
            return std::wstring();
        return std::wstring(value.data());
    };
    std::string report="\r\nHost hardware snapshot (read-only)\r\n";
    const auto windowsName=registryString(L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion",L"ProductName");
    const auto windowsRelease=registryString(L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion",L"DisplayVersion");
    const auto windowsBuild=registryString(L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion",L"CurrentBuildNumber");
    report+="Windows: "+(windowsName.empty()?std::string("version unavailable"):Utf8(windowsName));
    if(!windowsRelease.empty()) report+=" "+Utf8(windowsRelease);
    if(!windowsBuild.empty()) report+=" (build "+Utf8(windowsBuild)+")";
    report+="\r\n";
    SYSTEM_INFO system{}; GetNativeSystemInfo(&system);
    const char* architecture="unknown";
    if(system.wProcessorArchitecture==PROCESSOR_ARCHITECTURE_AMD64) architecture="x64";
    else if(system.wProcessorArchitecture==PROCESSOR_ARCHITECTURE_INTEL) architecture="x86";
#ifdef PROCESSOR_ARCHITECTURE_ARM64
    else if(system.wProcessorArchitecture==PROCESSOR_ARCHITECTURE_ARM64) architecture="ARM64";
#endif
    const auto cpuModel=registryString(L"HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0",L"ProcessorNameString");
    report+="CPU: "+(cpuModel.empty()?std::string("model unavailable"):Utf8(cpuModel))+" ("+
        architecture+std::string(", ")+std::to_string(system.dwNumberOfProcessors)+" logical processors)\r\n";

    MEMORYSTATUSEX memory{}; memory.dwLength=sizeof(memory);
    if(GlobalMemoryStatusEx(&memory))
        report+="Physical memory: "+formatGiB(memory.ullTotalPhys)+" total, "+formatGiB(memory.ullAvailPhys)+" available\r\n";
    else report+="Physical memory: Windows could not report it\r\n";

    auto volume=root.root_path();
    if(volume.empty()) volume=std::filesystem::current_path().root_path();
    ULARGE_INTEGER available{},total{},free{};
    if(!volume.empty() && GetDiskFreeSpaceExW(volume.c_str(),&available,&total,&free))
        report+="Install volume: "+formatGiB(available.QuadPart)+" available\r\n";
    else report+="Install volume: free space could not be read\r\n";

    report+="GPU inventory (DXGI):\r\n";
    const auto gpuAdapters=MayaHostGpuAdapters();
    if(gpuAdapters.empty()) {
        report+="  Dedicated VRAM capacity unavailable (DXGI could not enumerate a hardware adapter).\r\n";
    } else {
        const auto shown=std::min<size_t>(gpuAdapters.size(),6);
        for(size_t i=0;i<shown;++i) {
            const auto& gpu=gpuAdapters[i];
            report+="  "+gpu.name+": "+formatGiB(gpu.dedicatedMemory)+" dedicated VRAM capacity, "+
                formatGiB(gpu.sharedMemory)+" shared system memory capacity\r\n";
        }
        if(gpuAdapters.size()>shown) report+="  and "+std::to_string(gpuAdapters.size()-shown)+" more GPU adapters\r\n";
    }

    std::vector<std::string> adapters;
    for(DWORD index=0;index<16;++index) {
        DISPLAY_DEVICEW device{}; device.cb=sizeof(device);
        if(!EnumDisplayDevicesW(nullptr,index,&device,0)) break;
        if(device.StateFlags&DISPLAY_DEVICE_MIRRORING_DRIVER) continue;
        auto name=Utf8(device.DeviceString);
        if(!name.empty() && std::find(adapters.begin(),adapters.end(),name)==adapters.end()) adapters.push_back(std::move(name));
    }
    report+="Windows display adapters: ";
    if(adapters.empty()) report+="not reported\r\n";
    else {
        const auto shown=std::min<size_t>(adapters.size(),6);
        for(size_t i=0;i<shown;++i) {
            if(i) report+="; ";
            report+=adapters[i];
        }
        if(adapters.size()>shown) report+="; and "+std::to_string(adapters.size()-shown)+" more";
        report+="\r\n";
    }
    report+="DXGI memory values are total capacity, not currently free VRAM; compute capability and CUDA/compiler compatibility are not inferred. Maya's own dependency check remains the install gate.\r\n";
    return report;
}
std::string FreshCheck(const std::filesystem::path& root) {
    auto validPython=[](const std::filesystem::path& path,const std::wstring& prefix) {
        std::wstring args=prefix+L" -c \"import sys,venv,ensurepip; sys.exit(0 if sys.version_info >= (3,10) and sys.maxsize > 2**32 else 1)\"";
        SHELLEXECUTEINFOW info{sizeof(info)}; info.fMask=SEE_MASK_NOCLOSEPROCESS; info.lpVerb=L"open";
        info.lpFile=path.c_str(); info.lpParameters=args.c_str(); info.nShow=SW_HIDE;
        if(!ShellExecuteExW(&info) || !info.hProcess) return false;
        bool ok=WaitForSingleObject(info.hProcess,15000)==WAIT_OBJECT_0; DWORD code=1;
        if(ok) GetExitCodeProcess(info.hProcess,&code); CloseHandle(info.hProcess); return ok && code==0;
    };
    std::filesystem::path python=root/L"runtime"/L"Python311"/L"python.exe"; std::wstring prefix;
    if(!std::filesystem::exists(python) || !validPython(python,L"")) python.clear();
    std::array<std::pair<std::filesystem::path,std::wstring>,2> commands{{
        {L"py.exe",L"-3"},{L"python.exe",L""}}};
    if(python.empty()) {
        for(auto& [name,args]:commands) {
            std::array<wchar_t,32768> found{}; DWORD n=SearchPathW(nullptr,name.c_str(),nullptr,static_cast<DWORD>(found.size()),found.data(),nullptr);
            if(n && n<found.size() && validPython(found.data(),args)) { python=found.data(); prefix=args; break; }
        }
    }
    if(python.empty()) {
        wchar_t* local=nullptr; size_t length=0;
        if(_wdupenv_s(&local,&length,L"LOCALAPPDATA")==0 && local) {
            for(const wchar_t* version:{L"313",L"312",L"311",L"310"}) {
                auto candidate=std::filesystem::path(local)/L"Programs"/L"Python"/(L"Python"+std::wstring(version))/L"python.exe";
                if(std::filesystem::exists(candidate) && validPython(candidate,L"")) { python=candidate; break; }
            }
            free(local);
        }
    }
    std::string report="Fresh install preflight\r\n"+MayaHostHardwareReport(root);
    if(python.empty()) return report+"\r\nMaya-bundled or system Python 3.10+ x64 with venv and ensurepip was not found.\r\nRepair Maya's runtime or install Python, then check again. Maya setup will create its private .venv.";
    std::string check; bool ready=RunCheck(root,python,prefix,check);
    report+="\r\nPython runtime: "+Utf8(python.wstring())+"\r\n";
    report+=Utf8Output(check);
    return report+"\r\nFresh-install prerequisites: "+std::string(ready?"PASS":"BLOCKED")+
        "\r\nMaya setup will create the private .venv and ask about model download.";
}
std::pair<DWORD,std::string> RunHidden(const std::filesystem::path& exe,const std::wstring& args,
    const std::filesystem::path& cwd,DWORD timeout,const std::string& input={},size_t outputLimit=65536,
    bool allowOutputTruncation=false) {
    SECURITY_ATTRIBUTES sa{sizeof(sa),nullptr,TRUE};
    HANDLE rd=nullptr,wr=nullptr,inputRead=nullptr,inputWrite=nullptr,nul=INVALID_HANDLE_VALUE;
    auto close=[&]{if(rd)CloseHandle(rd);if(wr)CloseHandle(wr);if(inputRead)CloseHandle(inputRead);if(inputWrite)CloseHandle(inputWrite);if(nul!=INVALID_HANDLE_VALUE)CloseHandle(nul);};
    if(!CreatePipe(&rd,&wr,&sa,0)||!SetHandleInformation(rd,HANDLE_FLAG_INHERIT,0))throw std::runtime_error("Cannot create updater output pipe.");
    if(input.empty()) nul=CreateFileW(L"NUL",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,&sa,OPEN_EXISTING,0,nullptr);
    else if(input.size()>131072||!CreatePipe(&inputRead,&inputWrite,&sa,0)||!SetHandleInformation(inputWrite,HANDLE_FLAG_INHERIT,0)){
        close();throw std::runtime_error("Cannot create the secure updater input pipe.");
    }
    if(input.empty()&&nul==INVALID_HANDLE_VALUE){close();throw std::runtime_error("Cannot open the hidden command input.");}
    STARTUPINFOW si{sizeof(si)};si.dwFlags=STARTF_USESTDHANDLES|STARTF_USESHOWWINDOW;si.wShowWindow=SW_HIDE;
    si.hStdOutput=wr;si.hStdError=wr;si.hStdInput=input.empty()?nul:inputRead;
    PROCESS_INFORMATION pi{};std::wstring cmd=Quote(exe.wstring())+L" "+args;
    BOOL ok=CreateProcessW(exe.c_str(),cmd.data(),nullptr,nullptr,TRUE,CREATE_NO_WINDOW,nullptr,cwd.c_str(),&si,&pi);
    if(wr){CloseHandle(wr);wr=nullptr;}
    if(inputRead){CloseHandle(inputRead);inputRead=nullptr;}
    if(!ok){close();throw std::runtime_error("Could not start the Maya updater command.");}
    if(!outputLimit) outputLimit=65536;
    const size_t tailLimit=std::min<size_t>(8192,outputLimit);
    const size_t headLimit=outputLimit-tailLimit;
    std::string out,tail;
    out.reserve(headLimit);
    size_t outputBytes=0;
    auto appendOutput=[&](const char* data,DWORD bytes){
        const size_t count=static_cast<size_t>(bytes);
        size_t offset=0;
        if(out.size()<headLimit){
            const size_t keep=std::min(count,headLimit-out.size());
            out.append(data,keep);offset=keep;
        }
        if(offset<count){
            tail.append(data+offset,count-offset);
            if(tail.size()>tailLimit)tail.erase(0,tail.size()-tailLimit);
        }
        outputBytes+=count;
    };
    if(inputWrite){size_t offset=0;while(offset<input.size()){DWORD sent=0;const DWORD chunk=static_cast<DWORD>(std::min<size_t>(input.size()-offset,32768));if(!WriteFile(inputWrite,input.data()+offset,chunk,&sent,nullptr)||!sent){CloseHandle(inputWrite);inputWrite=nullptr;TerminateProcess(pi.hProcess,1);WaitForSingleObject(pi.hProcess,1000);CloseHandle(pi.hThread);CloseHandle(pi.hProcess);close();throw std::runtime_error("Could not send the secure updater input.");}offset+=sent;}CloseHandle(inputWrite);inputWrite=nullptr;}
    ULONGLONG end=GetTickCount64()+timeout;char b[4096];
    while(WaitForSingleObject(pi.hProcess,50)!=WAIT_OBJECT_0&&GetTickCount64()<end){DWORD n=0;if(PeekNamedPipe(rd,nullptr,0,nullptr,&n,nullptr)&&n){DWORD got=0;if(ReadFile(rd,b,std::min<DWORD>(n,sizeof(b)),&got,nullptr)&&got)appendOutput(b,got);}}
    DWORD code=1;
    if(WaitForSingleObject(pi.hProcess,0)==WAIT_OBJECT_0){DWORD n=0;while(PeekNamedPipe(rd,nullptr,0,nullptr,&n,nullptr)&&n){DWORD got=0;if(!ReadFile(rd,b,std::min<DWORD>(n,sizeof(b)),&got,nullptr)||!got)break;appendOutput(b,got);}GetExitCodeProcess(pi.hProcess,&code);}
    else {TerminateProcess(pi.hProcess,ERROR_TIMEOUT);WaitForSingleObject(pi.hProcess,5000);code=ERROR_TIMEOUT;}
    if(outputBytes>outputLimit){
        out+="\r\n[Command output truncated; showing its beginning and ending.]\r\n";
        if(code==0&&!allowOutputTruncation)code=ERROR_BUFFER_OVERFLOW;
    }
    out+=tail;
    CloseHandle(pi.hThread);CloseHandle(pi.hProcess);close();return {code,out};
}

std::filesystem::path FindExecutable(const wchar_t* name) {
    std::array<wchar_t,32768> path{};
    const DWORD count=SearchPathW(nullptr,name,nullptr,static_cast<DWORD>(path.size()),path.data(),nullptr);
    if(!count||count>=path.size())throw std::runtime_error("Required Windows command was not found: "+Utf8(name));
    return path.data();
}

std::filesystem::path BrokerExecutable(const std::filesystem::path& managerRoot) {
    const auto exe=maya_broker::BrokerWritableDataRoot(managerRoot)/L"builds"/L"Broker"/L"MayaBroker.exe";
    if(!std::filesystem::is_regular_file(exe))throw std::runtime_error("The native Maya Broker has not been compiled yet.");
    if(!MayaAuthenticodeValid(exe))throw std::runtime_error("Maya Broker was blocked because its local Authenticode signature is missing or untrusted.");
    return exe;
}

Json RunBrokerCommand(const std::filesystem::path& managerRoot,const std::wstring& args,
    DWORD timeout=120000,const std::string& input={}) {
    const auto exe=BrokerExecutable(managerRoot);
    const size_t outputLimit=(args.find(L"--hf-tree")!=std::wstring::npos ||
        args.find(L"--hf-repositories")!=std::wstring::npos)?16*1024*1024:65536;
    auto run=RunHidden(exe,args,managerRoot,timeout,input,outputLimit);
    auto parsed=Json::parse(run.second,nullptr,false);
    if(args.find(L"--broker-access-key")!=std::wstring::npos && !run.second.empty())
        SecureZeroMemory(run.second.data(),run.second.size());
    if(run.first!=0) {
        std::string detail;
        if(parsed.is_object()) {
            detail=parsed.value("error",std::string());
            if(detail.empty())detail=parsed.value("status",std::string());
        }
        throw std::runtime_error(detail.empty()?"Maya Broker command failed: "+run.second:detail);
    }
    if(!parsed.is_object())throw std::runtime_error("Maya Broker returned invalid JSON.");
    return parsed;
}

std::pair<DWORD,std::string> RunPowerShellFile(const std::filesystem::path& script,
    const std::wstring& extraArgs,const std::filesystem::path& cwd,DWORD timeout,
    size_t outputLimit=65536,bool allowOutputTruncation=false) {
    const auto powershell=FindExecutable(L"powershell.exe");
    const auto args=L"-NoLogo -NoProfile -NonInteractive -ExecutionPolicy Bypass -File "+
        Quote(script.wstring())+(extraArgs.empty()?L"":L" "+extraArgs);
    return RunHidden(powershell,args,cwd,timeout,{},outputLimit,allowOutputTruncation);
}

Json BrokerPreflight(const std::filesystem::path& mayaRoot,const std::filesystem::path& profile,
    const Configuration& config) {
    const auto managerRoot=WorkerManagerDirectory();
    const auto dataRoot=maya_broker::BrokerWritableDataRoot(managerRoot);
    Json report={{"ready",false},{"maya_api_address",Utf8(config.Address())},
        {"checks",Json::array()},{"scope","read-only local checks and Maya status; no processes or configuration were changed"}};
    auto add=[&](const std::string& name,bool passed,const std::string& detail){
        report["checks"].push_back(Json{{"name",name},{"passed",passed},{"detail",detail}});
    };
    const bool mayaFiles=std::filesystem::is_regular_file(mayaRoot/L"maya.py")&&
        std::filesystem::is_directory(mayaRoot/L"serve"/L"web");
    add("Maya installation",mayaFiles,mayaFiles?"Maya files found":"Maya installation files are missing");
    const bool privatePython=std::filesystem::is_regular_file(mayaRoot/L".venv"/L"Scripts"/L"python.exe");
    add("Maya private runtime",privatePython,privatePython?"Existing Maya .venv found":"Maya .venv is missing; Broker will not install or alter it");
    const auto health=Health(config);
    const bool modelMatches=maya_broker::BrokerHealthMatchesProfile(health,Utf8(config.model));
    add("Maya model/profile",modelMatches,modelMatches
        ?"Maya's running model matches the selected profile"
        :"Maya's running model does not match the selected profile; Broker would change models during handoff");
    if(!HealthHasModel(health))
        add("Maya workload",true,"Maya does not report a loaded model; Broker will verify process ownership before changing anything");
    else {
        const auto server=ServerStatus(config);
        const bool idle=server.contains("busy")&&server["busy"].is_boolean()&&!server["busy"].get<bool>()&&
            server.contains("queued")&&server["queued"].is_number_integer()&&server["queued"].get<int64_t>()==0;
        add("Maya workload",idle,idle?"Maya reports idle with no queued requests":"Maya is busy, queued, or its idle state cannot be verified");
    }
    const auto buildScript=managerRoot/L"Broker"/L"build.ps1";
    const auto mediaScript=managerRoot/L"Broker"/L"build-media.ps1";
    const bool scripts=std::filesystem::is_regular_file(buildScript)&&std::filesystem::is_regular_file(mediaScript);
    add("Native source",scripts,scripts?"Broker and media build scripts found":"Broker build scripts are missing");
    if(scripts) {
        try {
            auto command=RunPowerShellFile(mediaScript,L"-PreflightOnly -DataRoot "+Quote(dataRoot.wstring()),managerRoot,60000);
            const bool passed=command.first==0&&command.second.find("PREFLIGHT PASS")!=std::string::npos;
            add("CUDA media toolchain",passed,command.second.empty()?"Media build preflight returned no details":command.second);
        } catch(const std::exception& e) { add("CUDA media toolchain",false,e.what()); }
    }
    report["ready"]=std::all_of(report["checks"].begin(),report["checks"].end(),[](const Json& check){return check.value("passed",false);});
    return report;
}

void StartBrokerDetached(const std::filesystem::path& exe,const std::filesystem::path& mayaRoot,
    const std::filesystem::path& managerRoot,const std::filesystem::path& profile) {
    if(!MayaAuthenticodeValid(exe))throw std::runtime_error("Maya Broker was blocked because its local Authenticode signature is missing or untrusted.");
    std::wstring command=Quote(exe.wstring())+L" --serve "+Quote(mayaRoot.wstring())+L" "+
        Quote(managerRoot.wstring())+L" "+Quote(profile.wstring());
    STARTUPINFOW startup{sizeof(startup)};startup.dwFlags=STARTF_USESHOWWINDOW;startup.wShowWindow=SW_HIDE;
    PROCESS_INFORMATION process{};
    const auto dataRoot=maya_broker::BrokerWritableDataRoot(managerRoot);
    if(!CreateProcessW(exe.c_str(),command.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,
        dataRoot.c_str(),&startup,&process))
        throw std::runtime_error("Windows could not start the hidden Maya Broker service (error "+std::to_string(GetLastError())+").");
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
}

DWORD BrokerListenerOwnerPid(unsigned short port) {
    ULONG bytes = 0;
    DWORD result = GetExtendedTcpTable(nullptr, &bytes, FALSE, AF_INET, TCP_TABLE_OWNER_PID_LISTENER, 0);
    if (result != ERROR_INSUFFICIENT_BUFFER && result != NO_ERROR)
        throw std::runtime_error("Windows could not verify the Broker listener owner.");
    std::vector<BYTE> storage(std::max<ULONG>(bytes, sizeof(MIB_TCPTABLE_OWNER_PID)));
    for (int attempt = 0; attempt < 3; ++attempt) {
        ULONG capacity = static_cast<ULONG>(storage.size());
        result = GetExtendedTcpTable(storage.data(), &capacity, FALSE, AF_INET, TCP_TABLE_OWNER_PID_LISTENER, 0);
        if (result == NO_ERROR) break;
        if (result != ERROR_INSUFFICIENT_BUFFER || attempt == 2)
            throw std::runtime_error("The Broker listener table changed while recovery was being checked.");
        storage.resize(capacity);
    }
    const auto* table = reinterpret_cast<const MIB_TCPTABLE_OWNER_PID*>(storage.data());
    DWORD owner = 0;
    for (DWORD i = 0; i < table->dwNumEntries; ++i) {
        const DWORD rawPort = table->table[i].dwLocalPort;
        const auto localPort = static_cast<unsigned short>(((rawPort & 255) << 8) | ((rawPort >> 8) & 255));
        if (localPort != port) continue;
        if (owner && owner != table->table[i].dwOwningPid)
            throw std::runtime_error("Multiple processes claim Maya's configured port; stale Broker recovery was refused.");
        owner = table->table[i].dwOwningPid;
    }
    return owner;
}

struct WorkerProcessHandle {
    HANDLE value = nullptr;
    explicit WorkerProcessHandle(HANDLE handle = nullptr) : value(handle) {}
    WorkerProcessHandle(const WorkerProcessHandle&) = delete;
    WorkerProcessHandle& operator=(const WorkerProcessHandle&) = delete;
    WorkerProcessHandle(WorkerProcessHandle&& other) noexcept : value(other.value) { other.value = nullptr; }
    WorkerProcessHandle& operator=(WorkerProcessHandle&& other) noexcept {
        if (this != &other) {
            if (value) CloseHandle(value);
            value = other.value;
            other.value = nullptr;
        }
        return *this;
    }
    ~WorkerProcessHandle() { if (value) CloseHandle(value); }
};

WorkerProcessHandle OpenVerifiedBrokerService(DWORD pid, const std::filesystem::path& executable) {
    WorkerProcessHandle process(OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_TERMINATE | SYNCHRONIZE,
                                             FALSE, pid));
    if (!process.value)
        throw std::runtime_error("Windows denied access to the verified Maya Broker listener; it was left running.");
    wchar_t image[32768]{};
    DWORD length = static_cast<DWORD>(std::size(image));
    if (!QueryFullProcessImageNameW(process.value, 0, image, &length) ||
        !SamePath(image, executable.wstring()) || WaitForSingleObject(process.value, 0) != WAIT_TIMEOUT)
        throw std::runtime_error("The 8082 listener is not the expected Maya Broker service; recovery was refused.");
    return process;
}

bool BrokerExecutableProcessPresent(const std::filesystem::path& executable) {
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE)
        throw std::runtime_error("Windows could not verify that Maya Broker helper processes exited.");
    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    bool present = false;
    if (Process32FirstW(snapshot, &entry)) {
        do {
            if (_wcsicmp(entry.szExeFile, L"MayaBroker.exe") != 0) continue;
            WorkerProcessHandle process(OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | SYNCHRONIZE,
                                                     FALSE, entry.th32ProcessID));
            if (!process.value) {
                const DWORD error = GetLastError();
                if (error == ERROR_INVALID_PARAMETER) continue;
                CloseHandle(snapshot);
                throw std::runtime_error("Windows could not verify a Maya Broker helper process; recovery stopped.");
            }
            wchar_t image[32768]{};
            DWORD length = static_cast<DWORD>(std::size(image));
            if (!QueryFullProcessImageNameW(process.value, 0, image, &length)) {
                const DWORD error = GetLastError();
                if (error == ERROR_INVALID_PARAMETER) continue;
                CloseHandle(snapshot);
                throw std::runtime_error("Windows could not verify a Maya Broker helper image; recovery stopped.");
            }
            if (SamePath(image, executable.wstring()) && WaitForSingleObject(process.value, 0) == WAIT_TIMEOUT) {
                present = true;
                break;
            }
        } while (Process32NextW(snapshot, &entry));
    }
    CloseHandle(snapshot);
    return present;
}

void RecoverStaleBrokerForRestart(const std::filesystem::path& mayaRoot,
                                  const std::filesystem::path& profile,
                                  const std::filesystem::path& managerRoot,
                                  const Configuration& config) {
    const auto brokerStatus = RunBrokerCommand(managerRoot,
        L"--broker-status " + Quote(mayaRoot.wstring()) + L" " + Quote(profile.wstring()), 10000);
    const auto recoveryError = brokerStatus.value("media_recovery_error", std::string());
    const bool mediaServerStopped = recoveryError.rfind(
        "The media server stopped, but Broker could not verify its private Maya process.", 0) == 0;
    const auto publicStatus = ServerStatus(config);
    const auto health = Health(config);
    const bool queueKnown = publicStatus.is_object() && publicStatus.contains("busy") &&
        publicStatus["busy"].is_boolean() && publicStatus.contains("queued") &&
        publicStatus["queued"].is_number_integer();
    const bool mayaIdle = queueKnown && !publicStatus["busy"].get<bool>() &&
        publicStatus["queued"].get<int64_t>() == 0;
    const bool healthKnown = HealthHasModel(health) && health.contains("status") &&
        health["status"].is_string() && health["status"] == "ok" &&
        health.contains("unloaded") && health["unloaded"].is_boolean();

    const auto profileName = Utf8(profile.filename().wstring());
    const auto privateProfile = maya_broker::BrokerPrivateRuntimeProfilePathFor(
        maya_broker::BrokerWritableDataRoot(managerRoot), profile.filename());
    if (!std::filesystem::is_regular_file(privateProfile))
        throw std::runtime_error("The Broker's private Maya profile is missing; stale recovery was refused.");
    MayaRuntime privateRuntime(mayaRoot, 65535, privateProfile, std::wstring{}, std::filesystem::path{},
                               privateProfile.parent_path());
    InitializeCOM();
    struct ComCleanup { ~ComCleanup() { CoUninitialize(); } } comCleanup;
    const auto privateProcesses = privateRuntime.Owned();
    const bool privateOwned = !privateProcesses.empty();
    if (privateOwned) privateRuntime.CheckStopAccess();

    const auto brokerExe = BrokerExecutable(managerRoot);
    const DWORD listenerPid = BrokerListenerOwnerPid(config.port);
    const bool listenerVerified = listenerPid != 0 && MayaBrokerProcessPresent() &&
        brokerStatus.value("profile", std::string()) == profileName &&
        brokerStatus.value("maya_private", false);
    const BrokerStaleRecoveryEvidence evidence{
        brokerStatus.value("state", std::string()) == "failed",
        brokerStatus.value("media_lease", false),
        brokerStatus.value("media_recovery_available", false),
        brokerStatus.value("stop_failed", false),
        mediaServerStopped,
        queueKnown,
        mayaIdle,
        healthKnown,
        privateOwned,
        listenerVerified
    };
    if (!BrokerStaleLeaseRecoveryAllowed(evidence))
        throw std::runtime_error("The Broker does not match the narrowly allowed stale-media recovery state; no process was changed.");

    auto service = OpenVerifiedBrokerService(listenerPid, brokerExe);
    const auto freshStatus = ServerStatus(config);
    if (!freshStatus.is_object() || !freshStatus.contains("busy") || !freshStatus["busy"].is_boolean() ||
        freshStatus["busy"].get<bool>() || !freshStatus.contains("queued") ||
        !freshStatus["queued"].is_number_integer() || freshStatus["queued"].get<int64_t>() != 0 ||
        BrokerListenerOwnerPid(config.port) != listenerPid)
        throw std::runtime_error("Maya or its listener changed during recovery checks; the Broker was left running.");

    // Closing this verified service closes its Maya parent-pipe handle. Maya
    // must exit through that handoff before the Manager starts a replacement.
    if (!TerminateProcess(service.value, 0))
        throw std::runtime_error("Windows could not close the verified stale Broker service.");
    if (WaitForSingleObject(service.value, 10000) != WAIT_OBJECT_0)
        throw std::runtime_error("The stale Broker service did not exit; no replacement was started.");

    const ULONGLONG deadline = GetTickCount64() + 150000;
    while (GetTickCount64() < deadline) {
        if (privateRuntime.Owned().empty() && !BrokerExecutableProcessPresent(brokerExe) &&
            BrokerListenerOwnerPid(config.port) == 0 && !MayaBrokerProcessPresent())
            return;
        Sleep(500);
    }
    throw std::runtime_error("The stale Broker closed, but Maya's private server or Broker bridge did not exit through its parent-pipe handoff. No new runtime was started.");
}

Json BrokerAction(const std::filesystem::path& mayaRoot,const std::filesystem::path& profile,
    Json& request,const Configuration& config) {
    const auto managerRoot=WorkerManagerDirectory();
    const auto dataRoot=maya_broker::BrokerWritableDataRoot(managerRoot);
    const std::string operation=request.value("operation",std::string());
    const auto managerText=Quote(managerRoot.wstring());
    const auto mayaText=Quote(mayaRoot.wstring());
    const auto profileText=Quote(profile.wstring());
    const auto brokerPath=dataRoot/L"builds"/L"Broker"/L"MayaBroker.exe";
    if(operation=="snapshot") {
        const bool built=std::filesystem::is_regular_file(brokerPath);
        const bool processPresent=MayaBrokerProcessPresent();
        Json broker{{"broker_enabled",processPresent},
            {"state",!built?"not_built":processPresent?"unknown":"disabled"},
            {"status",!built?"Maya Broker is not compiled yet.":processPresent
                ?"Broker process detected; reading service status.":"Maya Broker is not running."}};
        if(built&&processPresent) {
            try {
                broker=RunBrokerCommand(managerRoot,L"--broker-status "+mayaText+L" "+profileText,10000);
                if(broker.value("state",std::string())=="disabled") {
                    broker["broker_enabled"]=true;
                    broker["state"]="unknown";
                    broker["status"]="Broker process exists but its status endpoint is unavailable. Lifecycle controls remain locked.";
                }
            } catch(const std::exception& e) {
                broker=Json{{"broker_enabled",true},{"state","unknown"},
                    {"status","Broker process exists but its status could not be read. Lifecycle controls remain locked."},
                    {"detail",e.what()}};
            }
        }
        Json snapshot{{"broker",std::move(broker)}};
        if(std::filesystem::is_regular_file(brokerPath)) {
            snapshot["accounts"]=RunBrokerCommand(managerRoot,L"--hf-accounts",60000).value("accounts",Json::array());
            snapshot["roots"]=RunBrokerCommand(managerRoot,L"--media-roots "+managerText,60000).value("roots",Json::array());
            snapshot["gallery"]=RunBrokerCommand(managerRoot,L"--gallery-list "+managerText,60000).value("artifacts",Json::array());
        } else {
            snapshot["accounts"]=Json::array();
            snapshot["roots"]=Json::array({Utf8((dataRoot/L"Broker"/L"assets").wstring())});
            snapshot["gallery"]=Json::array();
        }
        return snapshot;
    }
    if(operation=="preflight") return BrokerPreflight(mayaRoot,profile,config);
    if(operation=="enable") {
        if(MayaBrokerProcessPresent()) {
            return Json{{"ok",false},{"state","unknown"},
                {"status","A Maya Broker process already owns the engine. Refresh Broker status; a second enable was refused."}};
        }
        auto preflight=BrokerPreflight(mayaRoot,profile,config);
        if(!preflight.value("ready",false))return Json{{"ok",false},{"status","Preflight blocked; Maya was not changed."},{"preflight",preflight}};
        auto build=RunPowerShellFile(managerRoot/L"Broker"/L"build.ps1",L"-DataRoot "+Quote(dataRoot.wstring()),managerRoot,60*60*1000);
        if(build.first!=0)throw std::runtime_error("Native Broker compilation failed. "+build.second);
        auto media=RunPowerShellFile(managerRoot/L"Broker"/L"build-media.ps1",L"-DataRoot "+Quote(dataRoot.wstring()),
            managerRoot,3*60*60*1000,65536,true);
        if(media.first!=0)throw std::runtime_error("CUDA media runtime compilation failed. "+media.second);
        auto ready=RunBrokerCommand(managerRoot,L"--preflight "+mayaText+L" "+profileText,60000);
        if(!ready.value("ready",false))throw std::runtime_error(ready.value("error",std::string("Broker installation preflight failed.")));
        try {
            auto status=RunBrokerCommand(managerRoot,L"--broker-status "+mayaText+L" "+profileText,10000);
            if(status.value("state",std::string())=="ready")return Json{{"ok",true},{"status","Maya Broker is already ready."},{"broker",status}};
        } catch(...) {}
        StartBrokerDetached(brokerPath,mayaRoot,managerRoot,profile);
        const ULONGLONG deadline=GetTickCount64()+15ULL*60*1000;
        while(GetTickCount64()<deadline) {
            try {
                auto status=RunBrokerCommand(managerRoot,L"--broker-status "+mayaText+L" "+profileText,10000);
                if(status.value("state",std::string())=="ready")return Json{{"ok",true},{"status","Maya Broker is ready; Maya is running behind its broker endpoint."},{"broker",status}};
                if(status.value("state",std::string())=="failed") {
                    const bool brokerPresent=MayaBrokerProcessPresent();
                    const auto failure=status.value("stop_error",status.value("status",
                        std::string("Maya Broker failed during startup; check Broker/logs/latest.log.")));
                    return Json{{"ok",false},{"broker_enabled",brokerPresent},{"state","failed"},
                        {"status",failure},{"broker",status}};
                }
                if(status.value("state",std::string())=="disabled" && !MayaBrokerProcessPresent()) {
                    const auto health=Health(config);
                    if(HealthHasModel(health) && health.value("status",std::string())=="ok")
                        return Json{{"ok",false},{"broker_enabled",false},{"state","failed"},
                            {"maya_running",true},
                            {"maya_model_loaded",!health.value("unloaded",true)},
                            {"status","Maya Broker exited during startup. Maya is healthy on its configured API; see Broker/logs/latest.log for the startup error."},
                            {"broker",status}};
                }
            } catch(...) {}
            Sleep(1000);
        }
        return Json{{"ok",false},{"state","starting"},{"status","Broker startup is taking longer than 15 minutes. Maya Broker was left running; refresh its status before retrying."}};
    }
    if(operation=="recover-enable") {
        RecoverStaleBrokerForRestart(mayaRoot,profile,managerRoot,config);
        Json enableRequest{{"operation","enable"}};
        auto restarted=BrokerAction(mayaRoot,profile,enableRequest,config);
        if(restarted.is_object())
            restarted["recovery"]="The verified stale Broker service closed through Win-Manager; Maya's private parent-pipe runtime exited before Broker was reloaded.";
        return restarted;
    }
    if(operation=="status") {
        if(!std::filesystem::is_regular_file(brokerPath))return Json{{"broker_enabled",false},{"state","not_built"},{"status","Maya Broker is not compiled yet."}};
        return RunBrokerCommand(managerRoot,L"--broker-status "+mayaText+L" "+profileText,10000);
    }
    // StopBroker has sequential 15-minute Broker-release and Maya-restoration waits.
    // Keep this child alive for both windows plus one minute of command overhead.
    if(operation=="disable")return RunBrokerCommand(managerRoot,L"--broker-stop "+mayaText+L" "+profileText,31*60*1000);
    if(operation=="switch-to-maya")return RunBrokerCommand(managerRoot,L"--broker-switch-maya "+mayaText+L" "+profileText,31*60*1000);
    if(operation=="access-key") {
        const auto status=RunBrokerCommand(managerRoot,L"--broker-status "+mayaText+L" "+profileText,10000);
        if(status.value("state",std::string())!="ready")throw std::runtime_error("Enable Maya Broker before copying its MCP access key.");
        return RunBrokerCommand(managerRoot,L"--broker-access-key",60000);
    }
    if(operation=="accounts")return RunBrokerCommand(managerRoot,L"--hf-accounts",60000);
    if(operation=="repositories") {
        const auto id=Wide(request.value("id",std::string()));
        return RunBrokerCommand(managerRoot,L"--hf-repositories "+Quote(id),120000);
    }
    if(operation=="account-remove") {
        const auto id=Wide(request.value("id",std::string()));
        return RunBrokerCommand(managerRoot,L"--hf-account-remove "+Quote(id),60000);
    }
    if(operation=="account-add") {
        if(!request.contains("token")||!request["token"].is_string())throw std::runtime_error("Enter a Hugging Face token.");
        std::string token;
        {
            auto& requestToken=request["token"].get_ref<std::string&>();
            struct WipeOnExit {
                std::string& value;
                ~WipeOnExit() noexcept {
                    if(!value.empty()) SecureZeroMemory(value.data(),value.size());
                }
            } wipeRequestToken{requestToken};
            token=requestToken;
        }
        struct WipeOnExit {
            std::string& value;
            ~WipeOnExit() noexcept {
                if(!value.empty()) SecureZeroMemory(value.data(),value.size());
            }
        } wipeToken{token};
        request.erase("token");
        if(token.empty()||token.size()>4096||std::any_of(token.begin(),token.end(),[](unsigned char c){return c<0x21||c>0x7e;})){
            throw std::runtime_error("Hugging Face tokens must contain only printable ASCII and be no longer than 4096 characters.");
        }
        const auto id=Wide(request.value("id",std::string()));
        if(id.empty()||id.size()>64)throw std::runtime_error("Choose an account label up to 64 characters.");
        std::string tokenInput;
        WipeOnExit wipeTokenInput{tokenInput};
        tokenInput.reserve(token.size()+1);
        tokenInput.append(token);
        SecureZeroMemory(token.data(),token.size());
        token.clear();
        tokenInput.push_back('\n');
        return RunBrokerCommand(managerRoot,L"--hf-account-add "+Quote(id)+L" "+Quote(id),60000,tokenInput);
    }
    if(operation=="tree") {
        const auto id=Wide(request.value("id",std::string()));
        const auto repo=Wide(request.value("repository",std::string()));
        const auto revision=Wide(request.value("revision",std::string("main")));
        return RunBrokerCommand(managerRoot,L"--hf-tree "+Quote(id)+L" "+Quote(repo)+L" "+Quote(revision),120000);
    }
    if(operation=="download") {
        const auto id=Wide(request.value("id",std::string()));
        const auto repo=Wide(request.value("repository",std::string()));
        const auto path=Wide(request.value("path",std::string()));
        const auto category=Wide(request.value("category",std::string()));
        const auto revision=Wide(request.value("revision",std::string("main")));
        return RunBrokerCommand(managerRoot,L"--hf-download "+managerText+L" "+Quote(id)+L" "+Quote(repo)+L" "+Quote(path)+L" "+Quote(category)+L" "+Quote(revision),3*60*60*1000);
    }
    if(operation=="media-roots")return RunBrokerCommand(managerRoot,L"--media-roots "+managerText,60000);
    if(operation=="media-roots-save") {
        if(!request.contains("roots")||!request["roots"].is_array())throw std::runtime_error("Media model folders are invalid.");
        return RunBrokerCommand(managerRoot,L"--media-roots-save "+managerText,60000,request.dump());
    }
    if(operation=="gallery")return RunBrokerCommand(managerRoot,L"--gallery-list "+managerText,60000);
    throw std::runtime_error("Unknown Maya Broker operation.");
}

std::string ReadBrokerInput() {
    std::string input((std::istreambuf_iterator<char>(std::cin)),std::istreambuf_iterator<char>());
    if(input.size()>131072)throw std::runtime_error("Broker request exceeds the input limit.");
    return input;
}

std::filesystem::path GitPath(){std::array<wchar_t,32768> p{};DWORD n=SearchPathW(nullptr,L"git.exe",nullptr,(DWORD)p.size(),p.data(),nullptr);if(!n||n>=p.size())throw std::runtime_error("Git for Windows is required for an offline upgrade.");return p.data();}
std::string Git(const std::filesystem::path& root,const std::wstring& args,DWORD timeout=60000){auto r=RunHidden(GitPath(),L"-C "+Quote(root.wstring())+L" "+args,root,timeout);if(r.first){const auto reason=r.first==ERROR_TIMEOUT?std::string("timed out"):"exited with code "+std::to_string(r.first);throw std::runtime_error("Git "+reason+" while running '"+Utf8(args)+"'. "+(r.second.empty()?std::string("Git returned no error text."):r.second));}return r.second;}
std::string TrimVersionText(std::string value)
{
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return {};
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}
std::vector<int> VersionParts(std::string v)
{
    v = TrimVersionText(std::move(v));
    if(!v.empty()&&(v[0]=='v'||v[0]=='V'))v.erase(0,1);
    std::vector<int> p;size_t n=0;while(n<v.size()){size_t e=v.find('.',n);auto s=v.substr(n,e==std::string::npos?e:e-n);if(s.empty()||s.find_first_not_of("0123456789")!=std::string::npos)return {};p.push_back(std::stoi(s));if(e==std::string::npos)break;n=e+1;}return p.size()==3?p:std::vector<int>{};
}
Json LatestRelease(const std::string& repo){auto s=WinHttpOpen(L"Maya Win Manager",WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,nullptr,nullptr,0);if(!s)throw std::runtime_error("Cannot open a connection to GitHub.");WinHttpSetTimeouts(s,3000,3000,8000,8000);auto c=WinHttpConnect(s,L"api.github.com",INTERNET_DEFAULT_HTTPS_PORT,0);auto path=Wide("/repos/"+repo+"/releases/latest");auto q=c?WinHttpOpenRequest(c,L"GET",path.c_str(),nullptr,WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES,WINHTTP_FLAG_SECURE):nullptr;std::wstring h=L"Accept: application/vnd.github+json\r\nUser-Agent: Maya-Win-Manager\r\n";BOOL sent=q&&WinHttpAddRequestHeaders(q,h.c_str(),(DWORD)h.size(),WINHTTP_ADDREQ_FLAG_ADD)&&WinHttpSendRequest(q,WINHTTP_NO_ADDITIONAL_HEADERS,0,WINHTTP_NO_REQUEST_DATA,0,0,0)&&WinHttpReceiveResponse(q,nullptr);DWORD status=0,z=sizeof(status);std::string body;if(sent){WinHttpQueryHeaders(q,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,nullptr,&status,&z,nullptr);char b[4096];DWORD n=0;while(body.size()<65536&&WinHttpReadData(q,b,sizeof(b),&n)&&n)body.append(b,n);}if(q)WinHttpCloseHandle(q);if(c)WinHttpCloseHandle(c);WinHttpCloseHandle(s);if(!sent||status!=200)throw std::runtime_error("GitHub release check failed (HTTP "+std::to_string(status)+").");auto j=Json::parse(body,nullptr,false);if(j.is_discarded())throw std::runtime_error("GitHub returned invalid release metadata.");return j;}
std::filesystem::path ManagerMetadataRoot()
{
    auto current = WorkerManagerDirectory();
    for (int depth = 0; depth < 10 && !current.empty(); ++depth)
    {
        if (std::filesystem::is_regular_file(current / L"VERSION") &&
            std::filesystem::is_regular_file(current / L"CHANNEL"))
            return current;
        const auto parent = current.parent_path();
        if (parent == current) break;
        current = parent;
    }
    throw std::runtime_error("Could not find Maya Win-Manager's VERSION and CHANNEL files.");
}
std::string ReadManagerTextFile(const std::filesystem::path &path)
{
    std::ifstream input(path, std::ios::binary);
    std::string value;
    if (!input || !std::getline(input, value))
        throw std::runtime_error("Could not read Maya Win-Manager's release identity.");
    return TrimVersionText(std::move(value));
}
bool ValidManagerChannel(const std::string &channel)
{
    return channel == "main" || channel == "dev";
}
Json ManagerReleaseList()
{
    auto session=WinHttpOpen(L"Maya Win-Manager updater",WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,nullptr,nullptr,0);
    if(!session) throw std::runtime_error("Cannot open a connection to GitHub.");
    WinHttpSetTimeouts(session,3000,3000,8000,8000);
    auto connection=WinHttpConnect(session,L"api.github.com",INTERNET_DEFAULT_HTTPS_PORT,0);
    auto requestPath=Wide("/repos/DanielMarius/MayaWinManager/releases?per_page=100");
    auto request=connection?WinHttpOpenRequest(connection,L"GET",requestPath.c_str(),nullptr,WINHTTP_NO_REFERER,
        WINHTTP_DEFAULT_ACCEPT_TYPES,WINHTTP_FLAG_SECURE):nullptr;
    const std::wstring headers=L"Accept: application/vnd.github+json\r\nUser-Agent: Maya-Win-Manager\r\n";
    const BOOL sent=request&&WinHttpAddRequestHeaders(request,headers.c_str(),static_cast<DWORD>(headers.size()),WINHTTP_ADDREQ_FLAG_ADD)&&
        WinHttpSendRequest(request,WINHTTP_NO_ADDITIONAL_HEADERS,0,WINHTTP_NO_REQUEST_DATA,0,0,0)&&WinHttpReceiveResponse(request,nullptr);
    DWORD status=0,statusBytes=sizeof(status);std::string body;
    if(sent){WinHttpQueryHeaders(request,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,nullptr,&status,&statusBytes,nullptr);
        char buffer[8192];DWORD received=0;while(body.size()<4*1024*1024&&WinHttpReadData(request,buffer,sizeof(buffer),&received)&&received){
            if(body.size()+received>4*1024*1024){body.clear();break;}body.append(buffer,received);}}
    if(request)WinHttpCloseHandle(request);if(connection)WinHttpCloseHandle(connection);WinHttpCloseHandle(session);
    if(!sent||status!=200)throw std::runtime_error("GitHub release check failed (HTTP "+std::to_string(status)+").");
    auto releases=Json::parse(body,nullptr,false);
    if(!releases.is_array())throw std::runtime_error("GitHub returned invalid Win-Manager release metadata.");
    return releases;
}
Json ManagerReleaseForChannel(const std::string &channel)
{
    Json newest=Json::object();
    std::vector<int> newestVersion;
    for(const auto &release:ManagerReleaseList())
    {
        if(!release.is_object()||release.value("draft",true))continue;
        const auto tag=release.value("tag_name",std::string());
        if(!MayaManagerReleaseMatchesChannel(tag,channel,release.value("prerelease",false)))continue;
        const auto parts=VersionParts(tag);
        if(parts.empty())continue;
        if(newest.empty()||std::lexicographical_compare(newestVersion.begin(),newestVersion.end(),parts.begin(),parts.end()))
        {
            newest=release;
            newestVersion=parts;
        }
    }
    if(!newest.empty())return newest;
    throw std::runtime_error("No published "+channel+" release was found on GitHub.");
}
std::string ManagerSha256(const std::filesystem::path &path)
{
    HCRYPTPROV provider{};HCRYPTHASH hash{};
    if(!CryptAcquireContextW(&provider,nullptr,nullptr,PROV_RSA_AES,CRYPT_VERIFYCONTEXT))
        throw std::runtime_error("Windows could not create the updater's SHA-256 verifier.");
    if(!CryptCreateHash(provider,CALG_SHA_256,0,0,&hash))
    {CryptReleaseContext(provider,0);throw std::runtime_error("Windows could not initialize SHA-256 verification.");}
    std::ifstream input(path,std::ios::binary);std::array<char,64*1024> buffer{};
    if(!input){CryptDestroyHash(hash);CryptReleaseContext(provider,0);throw std::runtime_error("The staged installer could not be opened for verification.");}
    while(input){input.read(buffer.data(),static_cast<std::streamsize>(buffer.size()));const auto count=input.gcount();
        if(count>0&&!CryptHashData(hash,reinterpret_cast<const BYTE*>(buffer.data()),static_cast<DWORD>(count),0))
        {CryptDestroyHash(hash);CryptReleaseContext(provider,0);throw std::runtime_error("Windows could not hash the staged installer.");}}
    if(!input.eof()){CryptDestroyHash(hash);CryptReleaseContext(provider,0);throw std::runtime_error("The staged installer could not be read completely.");}
    std::array<BYTE,32> bytes{};DWORD byteCount=static_cast<DWORD>(bytes.size());
    const bool got=CryptGetHashParam(hash,HP_HASHVAL,bytes.data(),&byteCount,0)!=FALSE;
    CryptDestroyHash(hash);CryptReleaseContext(provider,0);
    if(!got||byteCount!=bytes.size())throw std::runtime_error("Windows returned an invalid SHA-256 digest.");
    static constexpr char hex[]="0123456789abcdef";std::string result;result.reserve(64);
    for(const auto byte:bytes){result.push_back(hex[byte>>4]);result.push_back(hex[byte&0x0f]);}
    return result;
}
Json ManagerUpdateCheck(const std::string &channel)
{
    if(!ValidManagerChannel(channel))throw std::runtime_error("Choose Main or Dev for the Win-Manager update channel.");
    const auto managerRoot=ManagerMetadataRoot();
    const auto currentVersion=ReadManagerTextFile(managerRoot/L"VERSION");
    const auto currentChannel=ReadManagerTextFile(managerRoot/L"CHANNEL");
    if(VersionParts(currentVersion).empty()||!ValidManagerChannel(currentChannel))
        throw std::runtime_error("The installed Win-Manager VERSION or CHANNEL file is invalid.");
    const auto release=ManagerReleaseForChannel(channel);
    const auto tag=release.value("tag_name",std::string());
    if(!MayaManagerReleaseMatchesChannel(tag,channel,release.value("prerelease",false)))
        throw std::runtime_error("GitHub returned a release tag that does not match the selected channel.");
    const auto version=tag.substr(1);
    if(VersionParts(version).empty())throw std::runtime_error("GitHub returned an invalid Win-Manager release version.");
    const auto currentTag="v"+currentVersion;
    const auto currentParts=VersionParts(currentVersion),targetParts=VersionParts(version);
    const int compare=std::lexicographical_compare(currentParts.begin(),currentParts.end(),targetParts.begin(),targetParts.end())?-1:
        std::lexicographical_compare(targetParts.begin(),targetParts.end(),currentParts.begin(),currentParts.end())?1:0;
    const bool channelSwitch=channel!=currentChannel;
    bool available=tag!=currentTag;
    if(!channelSwitch&&compare>=0)available=false;
    const bool downgrade=compare>0;
    const auto expectedAsset="MayaWinManager-"+version+"-Setup-x64-unsigned.exe";
    Json asset=Json::object();
    if(release.contains("assets")&&release["assets"].is_array())
        for(const auto &candidate:release["assets"])
            if(candidate.is_object()&&candidate.value("name",std::string())==expectedAsset){asset=candidate;break;}
    const auto downloadUrl=asset.value("browser_download_url",std::string());
    auto digest=asset.value("digest",std::string());
    if(digest.rfind("sha256:",0)==0)digest.erase(0,7);
    const auto assetBytes=asset.value("size",uint64_t(0));
    const std::string allowedPrefix="https://github.com/DanielMarius/MayaWinManager/releases/download/";
    const bool assetVerified=downloadUrl.rfind(allowedPrefix,0)==0&&digest.size()==64&&
        std::all_of(digest.begin(),digest.end(),[](unsigned char ch){return std::isxdigit(ch)!=0;})&&
        assetBytes>=1024*1024&&assetBytes<=1024ULL*1024ULL*1024ULL;
    const bool installedRelease=WorkerManagerDirectory().filename()==L"MayaWinManager";
    std::string blocker;
    if(!available)blocker=compare>0?"The selected channel is older than this installed Win-Manager; no downgrade is offered.":"Win-Manager is already current on the selected channel.";
    else if(!installedRelease)blocker="This source or development build is left in place. Self-update is available after installing a release under Maya\\MayaWinManager.";
    else if(!assetVerified)blocker="The selected release has no supported x64 installer and SHA-256 digest; it was not offered for installation.";
    return Json{{"channel",channel},{"current",{{"version",currentVersion},{"channel",currentChannel},{"tag",currentTag}}},
        {"latest",{{"version",version},{"tag",tag},{"url",release.value("html_url",std::string())},
                    {"body",MayaUpdateStringOr(release,"body",std::string())},{"installer_url",downloadUrl},
                    {"installer_digest",digest},{"installer_size",assetBytes}}},
        {"available",available},{"channel_switch",channelSwitch},{"downgrade",downgrade},
        {"can_install",available&&installedRelease&&assetVerified},{"blocker",blocker}};
}
Json ManagerUpdateStage(const std::string &channel)
{
    const auto check=ManagerUpdateCheck(channel);
    if(!check.value("available",false))throw std::runtime_error(MayaUpdateStringOr(check, "blocker", "No Win-Manager update is available."));
    if(!check.value("can_install",false))throw std::runtime_error(MayaUpdateStringOr(check, "blocker", "Win-Manager update preflight did not pass."));
    const auto latest=check.value("latest",Json::object());
    const auto tag=latest.value("tag",std::string());
    const auto version=latest.value("version",std::string());
    const auto url=latest.value("installer_url",std::string());
    const auto digest=latest.value("installer_digest",std::string());
    const auto expectedBytes=latest.value("installer_size",uint64_t(0));
    const auto prefix="https://github.com/DanielMarius/MayaWinManager/releases/download/";
    if(url.rfind(prefix,0)!=0||tag.empty()||version.empty()||digest.size()!=64||expectedBytes<1024*1024)
        throw std::runtime_error("Win-Manager release metadata changed or failed validation; check again before installation.");
    auto staging=MayaBootstrapStagingRoot(maya_broker::BrokerWritableDataRoot(ManagerMetadataRoot()))/L"manager-update"/Wide(tag);
    if(!MayaBootstrapPathHasNoReparsePoints(staging))throw std::runtime_error("Win-Manager update staging crosses a reparse point.");
    std::error_code error;std::filesystem::create_directories(staging,error);
    if(error||!MayaBootstrapPathHasNoReparsePoints(staging))throw std::runtime_error("Could not safely create Win-Manager update staging.");
    const auto installer=staging/Wide("MayaWinManager-"+version+"-Setup-x64-unsigned.exe");
    if(!std::filesystem::exists(installer,error))
    {
        if(error)throw std::runtime_error("Could not inspect the Win-Manager installer staging path.");
        const auto partial=staging/(L"setup-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64())+L".download");
        const auto wideUrl=Wide(url);
        const HRESULT downloaded=URLDownloadToFileW(nullptr,wideUrl.c_str(),partial.c_str(),0,nullptr);
        if(FAILED(downloaded))throw std::runtime_error("The Win-Manager installer download failed (HRESULT "+std::to_string(static_cast<unsigned long>(downloaded))+"). Any partial file was retained for diagnosis.");
        const auto actualBytes=std::filesystem::file_size(partial,error);
        if(error||actualBytes!=expectedBytes)throw std::runtime_error("The downloaded Win-Manager installer size did not match GitHub's release metadata; it was not opened.");
        const auto actualDigest=ManagerSha256(partial);
        if(actualDigest!=digest)throw std::runtime_error("The Win-Manager installer SHA-256 did not match GitHub's release digest; it was not opened.");
        if(!MoveFileExW(partial.c_str(),installer.c_str(),MOVEFILE_WRITE_THROUGH))
            throw std::runtime_error("Windows could not stage the verified Win-Manager installer (error "+std::to_string(GetLastError())+").");
    }
    else
    {
        const auto actualBytes=std::filesystem::file_size(installer,error);
        if(error||actualBytes!=expectedBytes||ManagerSha256(installer)!=digest)
            throw std::runtime_error("An existing staged Win-Manager installer failed verification; it was not replaced.");
    }
    return Json{{"staged",true},{"channel",channel},{"tag",tag},{"version",version},
        {"installer_path",Utf8(installer.wstring())},{"installer_digest",digest},
        {"maya_root",Utf8(ManagerMetadataRoot().parent_path().wstring())},
        {"status","The x64 installer passed size and SHA-256 checks. Windows will ask before applying it."}};
}
std::string MayaTagForVersion(std::string version)
{
    version = TrimVersionText(std::move(version));
    if (!version.empty() && (version.front() == 'v' || version.front() == 'V')) version.erase(version.begin());
    if (VersionParts(version).empty()) throw std::runtime_error("The installed Maya VERSION is not a valid release version.");
    return "v" + version;
}
std::string MayaSourceVersion(const std::filesystem::path &source)
{
    std::ifstream input(source / L"VERSION");
    std::string version;
    if (!input || !std::getline(input, version)) throw std::runtime_error("A staged Maya release is missing VERSION.");
    version = TrimVersionText(std::move(version));
    if (VersionParts(version).empty()) throw std::runtime_error("A staged Maya release contains an invalid VERSION.");
    return version;
}
std::filesystem::path MayaArchiveStagingRoot()
{
    const auto managerRoot = WorkerManagerDirectory();
    return MayaBootstrapStagingRoot(maya_broker::BrokerWritableDataRoot(managerRoot));
}
std::filesystem::path MayaArchiveUpdateBackupRoot()
{
    const auto serial = std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount64());
    return MayaArchiveStagingRoot().parent_path() / L"update-backups" / (L"update-" + serial);
}
struct MayaArchiveReleasePair
{
    MayaBootstrapRelease current;
    MayaBootstrapRelease latest;
};
MayaArchiveReleasePair StageMayaArchiveReleasePair(const std::filesystem::path &root,
                                                    const std::string &current,
                                                    const std::string &latestTag,
                                                    const std::string &latestVersion)
{
    if (!MayaBootstrapPathHasNoReparsePoints(root))
        throw std::runtime_error("The Maya install path contains a reparse point; archive updates are blocked.");
    const auto stagingRoot = MayaArchiveStagingRoot();
    MayaArchiveReleasePair pair{MayaBootstrapStageRelease(MayaTagForVersion(current), stagingRoot),
                                MayaBootstrapStageRelease(latestTag, stagingRoot)};
    if (VersionParts(MayaSourceVersion(pair.current.source)) != VersionParts(current))
        throw std::runtime_error("The installed VERSION does not match the corresponding Project Maya release archive.");
    if (VersionParts(MayaSourceVersion(pair.latest.source)) != VersionParts(latestVersion))
        throw std::runtime_error("The downloaded Project Maya archive does not match GitHub's release metadata.");
    return pair;
}
Json OfflineUpdate(const std::filesystem::path &root, const Configuration &cfg, const std::filesystem::path &profile,
                   bool allowRunning=false)
{
    const bool gitCheckout = std::filesystem::exists(root / L".git");
    const auto repo = gitCheckout ? MayaGitHubRepo(Git(root, L"remote get-url origin", 10000)) : std::string("mw00/project-maya");
    if (repo.empty()) throw std::runtime_error("The Maya origin is not a GitHub repository.");
    const auto release = LatestRelease(repo);
    const auto tag = release.value("tag_name", std::string());
    std::ifstream versionFile(root / L"VERSION");
    std::string current;
    std::getline(versionFile, current);
    current = TrimVersionText(std::move(current));
    const auto currentParts = VersionParts(current), latestParts = VersionParts(tag);
    if (currentParts.empty() || latestParts.empty()) throw std::runtime_error("Could not compare Maya release versions.");
    Json update = {{"current", current},
                   {"latest", {{"version", tag.size() && tag[0] == 'v' ? tag.substr(1) : tag},
                                {"tag", tag}, {"url", release.value("html_url", std::string())}}},
                   {"newer", latestParts > currentParts}, {"can_update", false}, {"blocker", nullptr}};
    if (!update["newer"].get<bool>())
    {
        update["blocker"] = "Maya is already at the latest release.";
        return update;
    }

    std::string blocker;
    if (!MayaBootstrapPathHasNoReparsePoints(root))
        blocker = "The Maya folder crosses a link or junction; the update was not started.";
    InitializeCOM();
    try
    {
        MayaRuntime runtime(root, cfg.port, profile);
        if (!allowRunning && !runtime.Owned().empty()) blocker = "Maya is running or starting. Stop Maya before an offline upgrade.";
    }
    catch (...)
    {
        CoUninitialize();
        throw;
    }
    CoUninitialize();

    std::vector<std::string> tracked;
    if (blocker.empty() && gitCheckout)
    {
        Git(root, L"fetch --tags origin", 600000);
        tracked = MayaUpdatePathList(Git(root, L"-c core.quotepath=false diff --name-only -z --no-renames HEAD", 20000));
        const auto additions = MayaUpdatePathList(
            Git(root, L"-c core.quotepath=false diff --name-only -z --no-renames --diff-filter=A HEAD refs/tags/" + Wide(tag), 30000));
        const auto removals = MayaUpdatePathList(
            Git(root, L"-c core.quotepath=false diff --name-only -z --no-renames --diff-filter=D HEAD refs/tags/" + Wide(tag), 30000));
        std::vector<std::string> collisions;
        // Only inspect release additions; scanning all model/cache files can be enormous.
        blocker = MayaUpdateExistingPathConflict(root, additions, removals, &collisions);
        update["local_collision_files"] = collisions.size();
        if (blocker.empty())
        {
            if (!tracked.empty())
            {
                auto snapshot = Git(root, L"stash create", 120000);
                snapshot.erase(std::remove_if(snapshot.begin(), snapshot.end(), [](unsigned char c) { return std::isspace(c); }), snapshot.end());
                if (snapshot.empty())
                    blocker = "Git could not snapshot the tracked local changes for a three-way merge check.";
                else
                {
                    const auto simulated = RunHidden(GitPath(), L"-C " + Quote(root.wstring()) +
                        L" -c core.quotepath=false merge-tree --write-tree --name-only -z --messages " +
                        Quote(L"refs/tags/" + Wide(tag)) + L" " + Quote(Wide(snapshot)), root, 120000);
                    std::vector<std::string> conflicts;
                    if (simulated.first != 0)
                    {
                        if (simulated.first != 1 || !MayaUpdateContentConflicts(simulated.second, conflicts))
                            blocker = "Git could not safely resolve the local changes for Maya " + tag + "; the source was not changed.";
                        else
                            update["local_merge_conflicts"] = conflicts;
                    }
                    else
                    {
                        const auto indexMerge = RunHidden(GitPath(), L"-C " + Quote(root.wstring()) +
                            L" merge-tree --write-tree " + Quote(L"refs/tags/" + Wide(tag)) +
                            L" " + Quote(Wide(snapshot) + L"^2"), root, 120000);
                        if (indexMerge.first != 0)
                            blocker = "The saved Git index cannot be safely merged into Maya " + tag +
                                      "; the source was not changed.";
                    }
                }
            }
        }
        if (blocker.empty())
        {
            std::string currentHead, mergeBase;
            try
            {
                currentHead = Git(root, L"rev-parse HEAD", 10000);
                mergeBase = Git(root, L"merge-base HEAD refs/tags/" + Wide(tag), 30000);
            }
            catch (const std::exception &)
            {
                // Fail closed when Git cannot prove a fast-forward update.
            }
            if (!MayaUpdateCanFastForward(currentHead, mergeBase))
                blocker = "The current Maya checkout cannot be fast-forwarded to this release.";
        }
    }
    else if (blocker.empty())
    {
        try
        {
            const auto pair = StageMayaArchiveReleasePair(root, current, tag, update["latest"]["version"].get<std::string>());
            const auto plan = MayaBootstrapApplyArchiveUpdate(root, pair.current.source, pair.latest.source,
                                                               MayaArchiveUpdateBackupRoot(), true);
            update["archive_update"] = true;
            update["preserve_tracked_changes"] = plan.localFilesPreserved != 0;
            update["preserve_source_files_in_place"] = true;
            update["preserved_paths"] = plan.localFilesPreserved;
            update["archive_files_to_change"] = plan.filesToChange;
        }
        catch (const std::exception &error)
        {
            blocker = "Archive update preflight failed: " + std::string(error.what());
        }
    }

    const auto dependencies = DependencyCheck(root, profile);
    update["dependency_ok"] = dependencies.first;
    update["dependency_report"] = dependencies.second;
    const bool localVersion = std::find(tracked.begin(), tracked.end(), "VERSION") != tracked.end();
    const auto preservedPaths = tracked.size() - (localVersion ? 1u : 0u);
    update["preserve_tracked_changes"] = blocker.empty() && preservedPaths != 0;
    update["preserved_paths"] = preservedPaths;
    update["normalized_version"] = blocker.empty() && localVersion;
    if (blocker.empty() && !dependencies.first) blocker = "Maya's build/dependency preflight failed.";
    if (update.contains("local_merge_conflicts") && !update["local_merge_conflicts"].empty())
    {
        // Older Manager windows already display dependency_report in the confirmation.
        std::string notice = "Local files below will be backed up in update-backups and retained in the Git stash. "
                             "The release versions will be installed for these files:\n";
        for (const auto &path : update["local_merge_conflicts"])
            if (path.is_string()) notice += "  " + path.get<std::string>() + "\n";
        update["dependency_report"] = notice + "\n" + dependencies.second;
    }
    update["blocker"] = blocker.empty() ? Json(nullptr) : Json(blocker);
    update["can_update"] = blocker.empty();
    return update;
}

struct OfflineUpdateBackups
{
    std::filesystem::path bundle, patch;
    std::filesystem::path sourceFiles;
    std::filesystem::path oldArchiveSource, newArchiveSource;
    std::string originalHead, targetHead, originalRef, originalSnapshot, expectedWork, expectedIndex;
    std::vector<std::string> displacedPaths;
    bool archiveUpdate=false;
    size_t sourceFileCount=0;
    uint64_t sourceBytes=0;
};

struct MayaUpdateReceipt {
    OfflineUpdateBackups backup;
    std::string previous, installed;
};
std::filesystem::path MayaUpdateHistoryRoot() {
    const auto path=MayaArchiveStagingRoot().parent_path()/L"update-history";
    if(!MayaBootstrapPathHasNoReparsePoints(path)) throw std::runtime_error("Maya update history crosses a link.");
    return path;
}
Json MayaUpdateReceiptJson(const std::filesystem::path &root,const OfflineUpdateBackups &b,
                           const std::string &previous,const std::string &installed) {
    return {{"root",Utf8(root.wstring())},{"previous",previous},{"installed",installed},
        {"archive",b.archiveUpdate},{"source_files",Utf8(b.sourceFiles.wstring())},
        {"old_source",Utf8(b.oldArchiveSource.wstring())},{"new_source",Utf8(b.newArchiveSource.wstring())},
        {"original_head",b.originalHead},{"target_head",b.targetHead},{"original_ref",b.originalRef},
        {"original_snapshot",b.originalSnapshot},{"expected_index",b.expectedIndex},{"expected_work",b.expectedWork},
        {"displaced",b.displacedPaths}};
}
// Immutable, user-scoped receipts allow an explicit revert after a successful update.
std::string SaveMayaUpdateReceipt(const std::filesystem::path &root,const OfflineUpdateBackups &b,
                                  const std::string &previous,const std::string &installed) {
    try {
        const auto dir=MayaUpdateHistoryRoot(); std::filesystem::create_directories(dir);
        const auto text=MayaUpdateReceiptJson(root,b,previous,installed).dump();
        DATA_BLOB input{static_cast<DWORD>(text.size()),reinterpret_cast<BYTE *>(const_cast<char *>(text.data()))}, out{};
        if(!CryptProtectData(&input,L"Maya update receipt",nullptr,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&out))
            throw std::runtime_error("Cannot protect the update receipt.");
        GUID guid{}; wchar_t id[40]{};
        if(FAILED(CoCreateGuid(&guid)) || !StringFromGUID2(guid,id,40)) {
            LocalFree(out.pbData); throw std::runtime_error("Cannot create the update receipt ID.");
        }
        const auto path=dir/(std::wstring(L"update-")+id+L".dpapi");
        HANDLE f=CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
        DWORD written=0; const bool ok=f!=INVALID_HANDLE_VALUE && WriteFile(f,out.pbData,out.cbData,&written,nullptr) &&
            written==out.cbData && FlushFileBuffers(f);
        if(f!=INVALID_HANDLE_VALUE) CloseHandle(f); LocalFree(out.pbData);
        if(!ok) throw std::runtime_error("Cannot write the update receipt.");
        return {};
    } catch(const std::exception &e) { return " Manual revert unavailable: "+std::string(e.what()); }
}
bool MayaUpdatePathWithin(const std::filesystem::path &path,const std::filesystem::path &base) {
    if(!path.is_absolute() || !base.is_absolute() || !MayaBootstrapPathHasNoReparsePoints(path)) return false;
    auto p=path.lexically_normal(), b=base.lexically_normal();
    auto i=p.begin(), j=b.begin();
    for(;j!=b.end();++j,++i)
        if(i==p.end() || CompareStringOrdinal(i->c_str(),-1,j->c_str(),-1,TRUE)!=CSTR_EQUAL) return false;
    return i!=p.end();
}
MayaUpdateReceipt LoadMayaUpdateReceipt(const std::filesystem::path &root) {
    const auto dir=MayaUpdateHistoryRoot(); std::filesystem::path newest;
    std::filesystem::file_time_type latest=std::filesystem::file_time_type::min();
    if(std::filesystem::is_directory(dir))
        for(const auto &item:std::filesystem::directory_iterator(dir)) {
            const DWORD attributes=GetFileAttributesW(item.path().c_str());
            if(item.path().extension()!=L".dpapi" || !item.is_regular_file() || attributes==INVALID_FILE_ATTRIBUTES ||
               (attributes&FILE_ATTRIBUTE_REPARSE_POINT)) continue;
            const auto time=item.last_write_time();
            if(newest.empty() || time>latest) { newest=item.path(); latest=time; }
        }
    if(newest.empty()) throw std::runtime_error("No Manager update receipt is available for this installation.");
    const auto size=std::filesystem::file_size(newest);
    if(!size || size>1024*1024 || std::filesystem::hard_link_count(newest)!=1)
        throw std::runtime_error("The update receipt is invalid.");
    std::ifstream f(newest,std::ios::binary); std::string bytes(size,'\0');
    if(!f.read(bytes.data(),static_cast<std::streamsize>(size))) throw std::runtime_error("Cannot read the update receipt.");
    DATA_BLOB input{static_cast<DWORD>(size),reinterpret_cast<BYTE *>(bytes.data())},plain{};
    if(!CryptUnprotectData(&input,nullptr,nullptr,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&plain))
        throw std::runtime_error("Cannot decrypt the update receipt.");
    const auto j=Json::parse(plain.pbData,plain.pbData+plain.cbData,nullptr,false);
    SecureZeroMemory(plain.pbData,plain.cbData); LocalFree(plain.pbData);
    if(!j.is_object() || j.value("root",std::string())!=Utf8(root.wstring()))
        throw std::runtime_error("The latest update receipt belongs to a different Maya installation.");
    MayaUpdateReceipt r; r.previous=j.at("previous").get<std::string>(); r.installed=j.at("installed").get<std::string>();
    if(VersionParts(r.previous).empty() || VersionParts(r.installed).empty()) throw std::runtime_error("Invalid receipt versions.");
    auto &b=r.backup; b.archiveUpdate=j.at("archive").get<bool>();
    b.sourceFiles=std::filesystem::u8path(j.at("source_files").get<std::string>());
    b.oldArchiveSource=std::filesystem::u8path(j.at("old_source").get<std::string>());
    b.newArchiveSource=std::filesystem::u8path(j.at("new_source").get<std::string>());
    b.originalHead=j.at("original_head").get<std::string>(); b.targetHead=j.at("target_head").get<std::string>();
    b.originalRef=j.at("original_ref").get<std::string>(); b.originalSnapshot=j.at("original_snapshot").get<std::string>();
    b.expectedIndex=j.at("expected_index").get<std::string>(); b.expectedWork=j.at("expected_work").get<std::string>();
    b.displacedPaths=j.at("displaced").get<std::vector<std::string>>();
    if(b.archiveUpdate) {
        const auto stage=MayaArchiveStagingRoot();
        if(!MayaUpdatePathWithin(b.oldArchiveSource,stage) || !MayaUpdatePathWithin(b.newArchiveSource,stage) ||
           VersionParts(MayaSourceVersion(b.oldArchiveSource))!=VersionParts(r.previous) ||
           VersionParts(MayaSourceVersion(b.newArchiveSource))!=VersionParts(r.installed))
            throw std::runtime_error("The staged releases needed for rollback cannot be verified.");
    } else {
        for(auto *id:{&b.originalHead,&b.targetHead,&b.expectedIndex,&b.expectedWork}) *id=MayaUpdateObjectId(*id);
        if(!b.originalSnapshot.empty()) b.originalSnapshot=MayaUpdateObjectId(b.originalSnapshot);
        if(!MayaUpdatePathWithin(b.sourceFiles,root/L"update-backups"))
            throw std::runtime_error("The source backup path is unsafe.");
        for(const auto &path:b.displacedPaths) if(!MayaUpdateSafeRelativePath(path)) throw std::runtime_error("Unsafe saved path.");
    }
    return r;
}
void CheckMayaGitRollbackCheckpoint(const std::filesystem::path &root,const OfflineUpdateBackups &b) {
    if(MayaUpdateObjectId(Git(root,L"rev-parse HEAD"))!=b.targetHead ||
       Git(root,L"rev-parse --symbolic-full-name HEAD")!=b.originalRef)
        throw std::runtime_error("The checkout changed since the update; Maya was left untouched.");
    const auto index=MayaUpdateObjectId(Git(root,L"write-tree"));
    const auto snapshot=Git(root,L"stash create",120000);
    const auto work=MayaUpdateObjectId(Git(root,L"rev-parse "+
        (snapshot.find_first_not_of(" \r\n\t")==std::string::npos ? L"HEAD^{tree}" : Wide(MayaUpdateObjectId(snapshot))+L"^{tree}")));
    if(index!=b.expectedIndex || work!=b.expectedWork)
        throw std::runtime_error("Local files changed since the update; Maya was left untouched.");
}

OfflineUpdateBackups ApplyMayaArchiveUpdate(const std::filesystem::path &root,
                                           const std::string &current,
                                           const std::string &tag)
{
    const auto tagVersion = tag.size() && (tag.front() == 'v' || tag.front() == 'V') ? tag.substr(1) : tag;
    const auto pair = StageMayaArchiveReleasePair(root, current, tag, tagVersion);
    const auto backupRoot = MayaArchiveUpdateBackupRoot();
    const auto applied = MayaBootstrapApplyArchiveUpdate(root, pair.current.source, pair.latest.source, backupRoot);
    OfflineUpdateBackups result;
    result.archiveUpdate = true;
    result.sourceFiles = backupRoot;
    result.oldArchiveSource = pair.current.source;
    result.newArchiveSource = pair.latest.source;
    result.sourceFileCount = applied.filesBackedUp;
    result.sourceBytes = applied.bytesBackedUp;
    return result;
}

bool ByteFilesEqual(const std::filesystem::path &left, const std::filesystem::path &right)
{
    std::error_code error;
    const auto leftSize=std::filesystem::file_size(left,error);
    if(error) return false;
    const auto rightSize=std::filesystem::file_size(right,error);
    if(error || leftSize!=rightSize) return false;
    std::ifstream a(left,std::ios::binary), b(right,std::ios::binary);
    if(!a || !b) return false;
    std::array<char,65536> x{},y{};
    for(;;) {
        a.read(x.data(),static_cast<std::streamsize>(x.size()));
        b.read(y.data(),static_cast<std::streamsize>(y.size()));
        const auto an=a.gcount(), bn=b.gcount();
        if(an!=bn || !std::equal(x.begin(),x.begin()+an,y.begin())) return false;
        if(an==0) return a.eof() && b.eof();
    }
}

std::pair<size_t,uint64_t> BackupSourceFiles(const std::filesystem::path &root,
                                            const std::vector<std::string> &tracked,
                                            const std::vector<std::string> &incoming,
                                            const std::filesystem::path &backupRoot)
{
    if(std::filesystem::exists(backupRoot))
        throw std::runtime_error("The timestamped source-file backup already exists; refusing to overwrite it.");
    std::vector<std::string> paths=incoming;
    for(const auto &name:tracked)
        if(std::none_of(paths.begin(),paths.end(),[&](const auto &other){ return MayaUpdateSamePath(name,other); })) paths.push_back(name);
    std::vector<std::string> unique;
    for(const auto &name:paths)
        if(std::none_of(unique.begin(),unique.end(),[&](const auto &other){ return MayaUpdateSamePath(name,other); })) unique.push_back(name);
    paths=std::move(unique);
    struct Copy { std::filesystem::path source, destination; };
    std::vector<Copy> copies;
    for(const auto &name:paths) {
        if(name.empty() || name.find('\\')!=std::string::npos || name.find(':')!=std::string::npos)
            throw std::runtime_error("A Maya source path is unsafe for a Windows backup: "+name);
        const auto relative=std::filesystem::u8path(name);
        if(relative.is_absolute() || relative.has_root_name() || relative.has_root_directory())
            throw std::runtime_error("A Maya source path is not relative: "+name);
        auto source=root;
        for(const auto &part:relative) {
            if(part==L"." || part==L"..") throw std::runtime_error("A Maya source path escapes the project folder: "+name);
            source/=part;
            const DWORD attributes=GetFileAttributesW(source.c_str());
            if(attributes!=INVALID_FILE_ATTRIBUTES && (attributes&FILE_ATTRIBUTE_REPARSE_POINT))
                throw std::runtime_error("A Maya source path crosses a reparse point; refusing the update: "+name);
        }
        std::error_code error;
        const auto status=std::filesystem::symlink_status(source,error);
        if(error==std::errc::no_such_file_or_directory || status.type()==std::filesystem::file_type::not_found) continue;
        if(error) throw std::runtime_error("Could not inspect a source file before backup: "+name);
        if(!std::filesystem::is_regular_file(status))
            throw std::runtime_error("A changed Maya source path is not a regular file: "+name);
        copies.push_back({source,backupRoot/relative});
    }
    std::filesystem::create_directories(backupRoot);
    uint64_t bytes=0;
    size_t copied=0;
    for(const auto &item:copies) {
        std::filesystem::create_directories(item.destination.parent_path());
        if(std::filesystem::exists(item.destination))
            throw std::runtime_error("A source-file backup already exists; refusing to overwrite it.");
        std::error_code error;
        if(!std::filesystem::copy_file(item.source,item.destination,std::filesystem::copy_options::none,error) || error)
            throw std::runtime_error("Could not make a byte-for-byte source backup for: "+Utf8(item.source.wstring()));
        if(!ByteFilesEqual(item.source,item.destination))
            throw std::runtime_error("Source backup verification failed; Maya source was not changed: "+Utf8(item.source.wstring()));
        const auto size=std::filesystem::file_size(item.destination,error);
        if(error) throw std::runtime_error("Could not verify the source backup size: "+Utf8(item.destination.wstring()));
        bytes+=size;
        ++copied;
    }
    return {copied,bytes};
}

void RestoreVersionFromBackup(const std::filesystem::path &root, const std::filesystem::path &sourceFiles)
{
    const auto backup = sourceFiles / L"VERSION";
    const auto target = root / L"VERSION";
    if (!std::filesystem::is_regular_file(backup))
        throw std::runtime_error("The verified pre-update VERSION backup is missing.");
    std::error_code error;
    if (!std::filesystem::copy_file(backup, target, std::filesystem::copy_options::overwrite_existing, error) || error ||
        !ByteFilesEqual(backup, target))
        throw std::runtime_error("The original VERSION file could not be restored from its verified backup.");
}

OfflineUpdateBackups ApplyOfflineUpdate(const std::filesystem::path &root, const Configuration &cfg,
                                        const std::string &tag, const std::filesystem::path &profile, OfflineUpdateBackups *transaction,
                                        const std::function<void()> &beforeChange)
{
    if (VersionParts(tag).empty()) throw std::runtime_error("Invalid release tag.");
    const auto check = OfflineUpdate(root, cfg, profile, true);
    if (!check.value("can_update", false))
        throw std::runtime_error(MayaUpdateStringOr(check, "blocker", "Offline update preflight failed."));
    if (!MayaUpdateRecheckedTagMatches(check, tag))
        throw std::runtime_error("The latest Maya release changed after the update check; check again before applying it.");
    auto tracked = MayaUpdatePathList(Git(root, L"-c core.quotepath=false diff --name-only -z --no-renames HEAD", 20000));
    const auto staged = MayaUpdatePathList(Git(root,L"-c core.quotepath=false diff --cached --name-only -z --no-renames",20000));
    for(const auto &name:staged) if(std::none_of(tracked.begin(),tracked.end(),[&](const auto &other){ return MayaUpdateSamePath(name,other); })) tracked.push_back(name);
    const auto incoming = MayaUpdatePathList(
        Git(root, L"-c core.quotepath=false diff --name-only -z --no-renames HEAD refs/tags/" + Wide(tag), 30000));
    const auto additions = MayaUpdatePathList(
        Git(root, L"-c core.quotepath=false diff --name-only -z --no-renames --diff-filter=A HEAD refs/tags/" + Wide(tag), 30000));
    const auto removals = MayaUpdatePathList(
        Git(root, L"-c core.quotepath=false diff --name-only -z --no-renames --diff-filter=D HEAD refs/tags/" + Wide(tag), 30000));
    std::vector<std::string> collisions;
    auto conflict = MayaUpdateExistingPathConflict(root, additions, removals, &collisions);
    if (!conflict.empty()) throw std::runtime_error(conflict);

    const auto base = root / L"update-backups";
    if (!MayaBootstrapPathHasNoReparsePoints(base))
        throw std::runtime_error("The Maya update backup folder crosses a link or junction.");
    std::filesystem::create_directories(base);
    SYSTEMTIME time{};
    GetLocalTime(&time);
    wchar_t stamp[64]{};
    swprintf_s(stamp, L"%04u%02u%02u-%02u%02u%02u-%lu", time.wYear, time.wMonth, time.wDay,
               time.wHour, time.wMinute, time.wSecond, GetCurrentProcessId());
    const auto backupName = L"maya-" + Wide(check["current"].get<std::string>()) + L"-to-" + Wide(tag) + L"-" + stamp;
    OfflineUpdateBackups backups{base / (backupName + L".bundle"), {}, base / (backupName + L"-source-files")};
    if (std::filesystem::exists(backups.bundle))
        throw std::runtime_error("The timestamped source backup already exists; refusing to overwrite it.");
    if (std::filesystem::exists(backups.sourceFiles))
        throw std::runtime_error("The timestamped source-file backup already exists; refusing to overwrite it.");
    if (!tracked.empty())
    {
        backups.patch = base / (backupName + L"-local-changes.patch");
        if (std::filesystem::exists(backups.patch))
            throw std::runtime_error("The timestamped local-changes backup already exists; refusing to overwrite it.");
    }

    Git(root, L"bundle create " + Quote(backups.bundle.wstring()) + L" HEAD", 180000);
    Git(root, L"bundle verify " + Quote(backups.bundle.wstring()), 60000);
    std::vector<std::string> backupPaths;
    for (const auto &path : incoming)
        if (std::none_of(collisions.begin(), collisions.end(), [&](const auto &collision) {
            // An existing local file can occupy a new directory's place.
            return !MayaUpdateSamePath(path, collision) && MayaUpdatePathsCollide(path, collision);
        })) backupPaths.push_back(path);
    backupPaths.insert(backupPaths.end(), collisions.begin(), collisions.end());
    const auto sourceBackup=BackupSourceFiles(root,tracked,backupPaths,backups.sourceFiles);
    backups.sourceFileCount=sourceBackup.first;
    backups.sourceBytes=sourceBackup.second;
    std::string stashId;
    const bool normalizeVersion = std::find(tracked.begin(), tracked.end(), "VERSION") != tracked.end();
    const auto originalHead = Git(root, L"rev-parse HEAD", 10000);
    backups.originalHead=MayaUpdateObjectId(originalHead);
    backups.targetHead=MayaUpdateObjectId(Git(root,L"rev-parse refs/tags/"+Wide(tag)+L"^{commit}",10000));
    backups.originalRef=Git(root,L"rev-parse --symbolic-full-name HEAD",10000);
    if(!tracked.empty())
    {
        backups.originalSnapshot=MayaUpdateObjectId(Git(root,L"stash create",120000));
        Git(root,L"stash store --message "+Quote(L"Maya Manager original "+std::wstring(stamp))+L" "+Wide(backups.originalSnapshot),120000);
    }
    if(transaction) *transaction=backups;
    if (!tracked.empty())
    {
        Git(root, L"diff --binary HEAD --output=" + Quote(backups.patch.wstring()), 120000);
        std::error_code error;
        if (!std::filesystem::exists(backups.patch, error) || error || std::filesystem::file_size(backups.patch, error) == 0 || error)
            throw std::runtime_error("Could not create the local-changes patch backup; the Maya source was not changed.");
    }

    // Recheck the snapshot before changing the checkout. Local versions are
    // retained in the verified source backup and the Git stash.
    std::vector<std::string> mergeConflicts;
    if (!tracked.empty())
    {
        auto snapshot = Git(root, L"stash create", 120000);
        snapshot.erase(std::remove_if(snapshot.begin(), snapshot.end(), [](unsigned char c) { return std::isspace(c); }), snapshot.end());
        if (snapshot.empty()) throw std::runtime_error("Git could not snapshot local changes before updating.");
        const auto simulated = RunHidden(GitPath(), L"-C " + Quote(root.wstring()) +
            L" -c core.quotepath=false merge-tree --write-tree --name-only -z --messages " +
            Quote(L"refs/tags/" + Wide(tag)) + L" " + Quote(Wide(snapshot)), root, 120000);
        if (simulated.first != 0 && (simulated.first != 1 || !MayaUpdateContentConflicts(simulated.second, mergeConflicts)))
            throw std::runtime_error("Git reported a conflict that cannot be safely resolved; Maya source was not changed.");
        for (const auto &name : mergeConflicts)
        {
            if (name == "VERSION" && normalizeVersion) continue;
            const auto relative = std::filesystem::u8path(name);
            const auto original = root / relative, saved = backups.sourceFiles / relative;
            const DWORD attributes = GetFileAttributesW(original.c_str());
            if (attributes == INVALID_FILE_ATTRIBUTES || (attributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) ||
                !MayaBootstrapPathHasNoReparsePoints(original.parent_path()) || !ByteFilesEqual(original, saved))
                throw std::runtime_error("A conflicting local file has no verified backup: " + name);
        }
    }

    // All backups and merge simulations must succeed before the live runtime is touched.
    beforeChange();
    struct DisplacedFile { std::filesystem::path source, saved; };
    std::vector<DisplacedFile> displaced;
    try
    {
        // Keep local files outside the checkout before Git writes its release files.
        for (const auto &name : collisions)
        {
            const auto relative = std::filesystem::u8path(name);
            const auto source = root / relative;
            const auto backup = backups.sourceFiles / relative;
            const auto saved = backups.sourceFiles / L"displaced-local-files" / relative;
            const DWORD attributes = GetFileAttributesW(source.c_str());
            if (attributes == INVALID_FILE_ATTRIBUTES ||
                (attributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) ||
                !MayaBootstrapPathHasNoReparsePoints(source.parent_path()) || !ByteFilesEqual(source, backup))
                throw std::runtime_error("A local collision changed after backup: " + name);
            std::filesystem::create_directories(saved.parent_path());
            if (!MayaBootstrapPathHasNoReparsePoints(saved.parent_path()) ||
                !MoveFileExW(source.c_str(), saved.c_str(), MOVEFILE_WRITE_THROUGH))
                throw std::runtime_error("Could not preserve a local collision: " + name);
            displaced.push_back({source, saved});
            backups.displacedPaths.push_back(name);
            if(transaction) *transaction=backups;
            if (!ByteFilesEqual(saved, backup))
                throw std::runtime_error("The preserved local file failed verification: " + name);
        }
        if (normalizeVersion)
        {
            // VERSION is release metadata, not a local runtime customization. Keep its exact old bytes
            // in the verified source backup and let the target Maya tag supply the new value.
            Git(root, L"restore --source=HEAD --staged --worktree -- VERSION", 120000);
            const auto afterVersionReset = MayaUpdatePathList(
                Git(root, L"-c core.quotepath=false diff --name-only -z --no-renames HEAD", 20000));
            if (std::find(afterVersionReset.begin(), afterVersionReset.end(), "VERSION") != afterVersionReset.end())
                throw std::runtime_error("The local VERSION value could not be reset to the current Maya release.");
        }
        const auto remainingTracked = MayaUpdatePathList(
            Git(root, L"-c core.quotepath=false diff --name-only -z --no-renames HEAD", 20000));
        if (!remainingTracked.empty())
        {
            Git(root, L"stash push --message " + Quote(L"Maya Manager pre-update " + std::wstring(stamp)), 120000);
            stashId = Git(root, L"rev-parse refs/stash", 10000);
            stashId.erase(std::remove_if(stashId.begin(), stashId.end(), [](unsigned char c) { return std::isspace(c); }), stashId.end());
            if (stashId.size() != 40 && stashId.size() != 64)
                throw std::runtime_error("Could not verify the Git stash containing local changes; patch backup: " + Utf8(backups.patch.wstring()));
            if (!Git(root, L"-c core.quotepath=false diff --name-only -z --no-renames HEAD", 20000).empty())
                throw std::runtime_error("Tracked changes remain after creating the stash; patch backup: " + Utf8(backups.patch.wstring()));
        }
        Git(root, L"merge --ff-only --no-overwrite-ignore refs/tags/" + Wide(tag), 120000);
    }
    catch (const std::exception &error)
    {
        std::string recovery;
        std::string currentHead;
        try { currentHead = Git(root, L"rev-parse HEAD", 10000); } catch (...) {}
        if (currentHead == originalHead)
        {
            if (!stashId.empty())
            {
                try { Git(root, L"stash apply --index " + Wide(stashId), 120000); }
                catch (...) { recovery += " Local edits remain in the Git stash and patch backup: " + Utf8(backups.patch.wstring()) + "."; }
            }
            if (normalizeVersion)
            {
                try { RestoreVersionFromBackup(root, backups.sourceFiles); }
                catch (const std::exception &restoreError) { recovery += " " + std::string(restoreError.what()); }
            }
        }
        else recovery += " Maya's Git head changed unexpectedly; verified source backups remain at " + Utf8(backups.sourceFiles.wstring()) + ".";
        if (currentHead == originalHead)
        {
            for (auto item = displaced.rbegin(); item != displaced.rend(); ++item)
            {
                if (GetFileAttributesW(item->source.c_str()) != INVALID_FILE_ATTRIBUTES ||
                    !MoveFileExW(item->saved.c_str(), item->source.c_str(), MOVEFILE_WRITE_THROUGH))
                    recovery += " A local file remains backed up at " + Utf8(item->saved.wstring()) + ".";
            }
        }
        throw std::runtime_error(std::string(error.what()) + recovery);
    }
    if (!stashId.empty())
    {
        try { Git(root, L"stash apply --index " + Wide(stashId), 120000); }
        catch (const std::exception &error)
        {
            if (mergeConflicts.empty())
            {
                try
                {
                    MayaUpdateRestoreCleanStash([&](const std::wstring &args) { return Git(root, args, 120000); }, stashId);
                }
                catch (const std::exception &recoveryError)
                {
                    throw std::runtime_error(std::string("Maya source updated, but automatic local-edit recovery failed; Maya remains stopped. ") +
                        recoveryError.what() + ". Original stash " + stashId + " and backup: " + Utf8(backups.patch.wstring()));
                }
            }
            else
            {
                auto unmerged = MayaUpdatePathList(Git(root, L"-c core.quotepath=false diff --name-only -z --diff-filter=U", 20000));
                if (unmerged.empty())
                {
                    // A staged patch may fail before Git applies anything. The
                    // original index remains in the retained stash.
                    const auto changed = Git(root, L"-c core.quotepath=false diff --name-only -z HEAD", 20000);
                    if (!changed.empty())
                        throw std::runtime_error("Local edits were partially applied. Recover from the retained stash: " + Utf8(backups.patch.wstring()));
                    const auto applied = RunHidden(GitPath(), L"-C " + Quote(root.wstring()) +
                        L" stash apply " + Wide(stashId), root, 120000);
                    if (applied.first == ERROR_TIMEOUT)
                        throw std::runtime_error("Restoring local edits timed out. The stash and backups remain at " + Utf8(backups.sourceFiles.wstring()));
                    unmerged = MayaUpdatePathList(Git(root, L"-c core.quotepath=false diff --name-only -z --diff-filter=U", 20000));
                    if (applied.first != 0 && unmerged.empty())
                        throw std::runtime_error("Git could not restore local edits. The stash and backups remain at " + Utf8(backups.sourceFiles.wstring()));
                }
                if (unmerged.empty())
                    throw std::runtime_error("Git did not identify the expected conflicts. The stash and backups remain at " + Utf8(backups.sourceFiles.wstring()));
                for (const auto &name : unmerged)
                    if (std::none_of(mergeConflicts.begin(), mergeConflicts.end(), [&](const auto &expected) { return MayaUpdateSamePath(name, expected); }))
                        throw std::runtime_error("Git reported an unexpected conflict. The stash and backups remain at " + Utf8(backups.sourceFiles.wstring()));
                for (const auto &name : unmerged)
                    Git(root, L"--literal-pathspecs restore --source=HEAD --staged --worktree -- " + Quote(Wide(name)), 120000);
                if (!Git(root, L"-c core.quotepath=false diff --name-only -z --diff-filter=U", 20000).empty())
                    throw std::runtime_error("Git still reports unresolved conflicts. The stash and backups remain at " + Utf8(backups.sourceFiles.wstring()));
            }
        }
    }
    if (!tracked.empty())
    {
        const auto restored=MayaUpdatePathList(
            Git(root,L"-c core.quotepath=false diff --name-only -z HEAD",20000));
        if (mergeConflicts.empty() && !stashId.empty())
        {
            const auto merged = MayaUpdateObjectId(Git(root, L"merge-tree --write-tree HEAD " + Wide(stashId), 120000));
            if (!Git(root, L"-c core.quotepath=false diff --name-only -z " + Wide(merged) + L" --", 20000).empty())
                throw std::runtime_error("The restored Maya files do not match the verified three-way merge. The stash and backups remain at: " + Utf8(backups.sourceFiles.wstring()));
        }
        else for(const auto &path:tracked)
        {
            if ((normalizeVersion && path=="VERSION") ||
                std::any_of(mergeConflicts.begin(), mergeConflicts.end(), [&](const auto &other) { return MayaUpdateSamePath(path, other); })) continue;
            if(std::none_of(restored.begin(),restored.end(),[&](const auto &other){ return MayaUpdateSamePath(path,other); }))
                throw std::runtime_error("Maya updated, but a tracked local edit could not be verified after reapplying it. "
                    "The Git stash and verified source copies remain at: "+Utf8(backups.sourceFiles.wstring()));
        }
        if(normalizeVersion && std::find(restored.begin(),restored.end(),"VERSION")!=restored.end())
            throw std::runtime_error("Maya updated, but VERSION does not match the selected Maya release tag. The original file remains backed up at: "+Utf8(backups.sourceFiles.wstring()));
    }
    backups.expectedIndex=MayaUpdateObjectId(Git(root,L"write-tree",30000));
    const auto postSnapshot=Git(root,L"stash create",120000);
    backups.expectedWork=MayaUpdateObjectId(Git(root,L"rev-parse "+
        (postSnapshot.find_first_not_of(" \r\n\t")==std::string::npos ? L"HEAD^{tree}" :
         Wide(MayaUpdateObjectId(postSnapshot))+L"^{tree}"),30000));
    if(transaction) *transaction=backups;
    return backups;
}

struct StartupLogSnapshot
{
    std::filesystem::path path;
    uint64_t offset=0;
};

std::vector<StartupLogSnapshot> CaptureStartupLogs(const std::filesystem::path &root,
                                                   const std::filesystem::path &profile)
{
    std::vector<std::filesystem::path> paths;
    auto configPath=profile.is_absolute()?profile:root/profile;
    std::ifstream configFile(configPath);
    if(configFile) {
        Json data=Json::parse(configFile,nullptr,false);
        if(data.is_object() && data.contains("log") && data["log"].is_string() && !data["log"].get<std::string>().empty()) {
            auto log=std::filesystem::u8path(data["log"].get<std::string>());
            if(!log.is_absolute()) log=root/log;
            paths.push_back(log);
        }
    }
    paths.push_back(root/L"maya-setup.log");
    std::vector<StartupLogSnapshot> snapshots;
    for(const auto &path:paths) {
        if(std::find_if(snapshots.begin(),snapshots.end(),[&](const auto &s){return s.path==path;})!=snapshots.end()) continue;
        std::error_code error;
        const auto offset=std::filesystem::exists(path,error) && !error ? std::filesystem::file_size(path,error) : 0;
        snapshots.push_back({path,error?0:offset});
    }
    return snapshots;
}

std::string StartupFailureClass(const std::vector<StartupLogSnapshot> &logs)
{
    std::string combined;
    for(const auto &log:logs) {
        std::error_code error;
        if(!std::filesystem::is_regular_file(log.path,error) || error) continue;
        const auto size=std::filesystem::file_size(log.path,error);
        if(error) continue;
        std::ifstream file(log.path,std::ios::binary);
        if(!file) continue;
        const auto start=size<log.offset?uint64_t(0):log.offset;
        file.seekg(static_cast<std::streamoff>(start),std::ios::beg);
        std::string text(256*1024,'\0');
        file.read(text.data(),static_cast<std::streamsize>(text.size()));
        text.resize(static_cast<size_t>(file.gcount()));
        combined+=text;
        combined+='\n';
    }
    std::transform(combined.begin(),combined.end(),combined.begin(),[](unsigned char c){return static_cast<char>(std::tolower(c));});
    auto has=[&](const char *text){return combined.find(text)!=std::string::npos;};
    if((has("cuda") || has("nvcc")) && (has("error") || has("failed") || has("fatal") || has("not found") || has("compile")))
        return "CUDA engine build failure";
    if(has("ninja: build stopped") || (has("compiler") && has("error")) || (has("cmake") && has("failed")))
        return "C++ engine build failure";
    if(has("modulenotfounderror") || has("no module named") || has("python failed"))
        return "Python dependency or startup failure";
    return {};
}

// Recover a partially stopped runtime before reporting an update failure.
void StopMayaForUpdate(MayaRuntime &runtime, const Configuration &config, const std::string &current)
{
    if (!runtime.ListenerOwned())
        throw std::runtime_error("Maya's listening process could not be verified. Maya was left running.");
    try { runtime.Stop(); }
    catch (const std::exception &stopError)
    {
        std::string recovery;
        try
        {
            if (runtime.Ready()) recovery = " Maya is still responding.";
            else if (runtime.Owned().empty() && runtime.PortAvailable())
            {
                runtime.Start();
                recovery = WaitForHealthyModel(config, current, 300000)
                    ? " Maya was restored on the previous version."
                    : " Maya restarted, but did not become healthy within five minutes.";
            }
            else recovery = " Maya processes or the configured port remain occupied. No second instance was started.";
        }
        catch (const std::exception &restartError)
        {
            recovery = " Maya recovery failed: " + std::string(restartError.what());
        }
        throw std::runtime_error("Maya could not finish stopping: " + std::string(stopError.what()) + recovery);
    }
}

Json ManagedArchiveUpdate(const std::filesystem::path &root, const Configuration &config,
                          const std::filesystem::path &profile, const Json &update, bool wasOnline)
{
    if (!MayaUpdateCheckVerified(update) || !update.value("newer", false) ||
        !update.value("can_update", false) || !update.value("archive_update", false))
        throw std::runtime_error(MayaUpdateStringOr(update, "blocker", "Archive update preflight did not pass."));
    const auto latest = update.value("latest", Json::object());
    const auto tag = latest.value("tag", std::string());
    const auto version = latest.value("version", std::string());
    const auto current = update.value("current", std::string());
    if (tag.empty() || version.empty() || VersionParts(tag).empty() || VersionParts(current).empty())
        throw std::runtime_error("Verified Maya archive update metadata is incomplete.");
    // Stage and validate both releases before touching the running engine.
    const auto pair = StageMayaArchiveReleasePair(root,current,tag,version);
    const auto backupRoot = MayaArchiveUpdateBackupRoot();
    MayaBootstrapApplyArchiveUpdate(root,pair.current.source,pair.latest.source,backupRoot,true);
    if (wasOnline) WaitForMayaIdle(config);

    bool ownedBeforeStop = false;
    InitializeCOM();
    try
    {
        MayaRuntime runtime(root, config.port, profile);
        ownedBeforeStop = !runtime.Owned().empty();
        if (wasOnline && !ownedBeforeStop)
            throw std::runtime_error(MayaUpdateOwnershipBlocker(runtime.Ready()));
        if (!wasOnline && (ownedBeforeStop || !runtime.PortAvailable()))
            throw std::runtime_error("A Maya process or listener is present but its model is unavailable. The archive update was not started.");
        if (MayaBrokerProcessPresent())
            throw std::runtime_error("Broker ownership changed during preflight. Maya was left running.");
        if (ownedBeforeStop) StopMayaForUpdate(runtime, config, current);
        CoUninitialize();
    }
    catch (...)
    {
        CoUninitialize();
        throw;
    }

    OfflineUpdateBackups backups;
    try
    {
        const auto applied=MayaBootstrapApplyArchiveUpdate(root,pair.current.source,pair.latest.source,backupRoot);
        backups.archiveUpdate=true; backups.sourceFiles=backupRoot;
        backups.oldArchiveSource=pair.current.source; backups.newArchiveSource=pair.latest.source;
        backups.sourceFileCount=applied.filesBackedUp; backups.sourceBytes=applied.bytesBackedUp;
    }
    catch (const std::exception &error)
    {
        const auto *archiveError = dynamic_cast<const MayaBootstrapArchiveUpdateFailure *>(&error);
        std::string recovery;
        if (ownedBeforeStop && archiveError && archiveError->sourceRestored)
        {
            try
            {
                InitializeCOM();
                MayaRuntime runtime(root, config.port, profile);
                runtime.Start();
                CoUninitialize();
                recovery = WaitForHealthyModel(config, current, 300000)
                    ? " Maya was restarted on the previous source."
                    : " Maya restarted on the previous source, but health did not return within five minutes.";
            }
            catch (const std::exception &restartError)
            {
                CoUninitialize();
                recovery = " Maya could not be restarted on the previous source: " + std::string(restartError.what());
            }
        }
        throw std::runtime_error("Maya archive update was not completed: " + std::string(error.what()) + recovery);
    }

    if(!wasOnline) {
        const auto note=SaveMayaUpdateReceipt(root,backups,current,version);
        return Json{{"status","Maya source updated while offline."+note},{"online",false},
            {"managed_complete",true},{"version",version},{"source_files_backup",Utf8(backups.sourceFiles.wstring())}};
    }
    const auto startupLogs = CaptureStartupLogs(root, profile);
    std::string startMessage;
    bool healthy = false, started = false;
    auto launched=std::make_unique<MayaRuntime>(root,config.port,profile);
    InitializeCOM();
    try
    {
        startMessage = Utf8(launched->Start()); started=true;
    }
    catch (const std::exception &error) { startMessage=error.what(); }
    CoUninitialize();
    if(started) healthy=WaitForHealthyModel(config,version,1200000);
    if (!healthy)
    {
        std::string recovery;
        bool stopped = true;
        try
        {
            InitializeCOM();
            MayaRuntime runtime(root, config.port, profile);
            if (!runtime.Owned().empty() || !runtime.PortAvailable()) {
                if(!started || !launched->OnlyStartedProcessesRemain())
                    throw std::runtime_error("Runtime ownership changed; it was left running.");
                launched->Stop(true);
            }
            CoUninitialize();
        }
        catch (const std::exception &error)
        {
            CoUninitialize();
            stopped = false;
            recovery = " Updated Maya could not be stopped before rollback: " + std::string(error.what());
        }
        bool rolledBack = false;
        if (stopped)
        {
            try
            {
                MayaBootstrapApplyArchiveUpdate(root, backups.newArchiveSource, backups.oldArchiveSource,
                                                 MayaArchiveUpdateBackupRoot());
                rolledBack = VersionParts(MayaSourceVersion(backups.oldArchiveSource)) == VersionParts(current);
            }
            catch (const std::exception &error)
            {
                recovery += " Source rollback failed: " + std::string(error.what());
            }
        }
        if (rolledBack)
        {
            try
            {
                InitializeCOM();
                MayaRuntime runtime(root, config.port, profile);
                runtime.Start();
                CoUninitialize();
                recovery += WaitForHealthyModel(config, current, 300000)
                    ? " Previous Maya source restored and healthy."
                    : " Previous Maya source restored, but its model did not become healthy within five minutes.";
            }
            catch (const std::exception &error)
            {
                CoUninitialize();
                recovery += " Previous source restored, but Maya could not restart: " + std::string(error.what());
            }
        }
        const auto failure = StartupFailureClass(startupLogs);
        throw std::runtime_error("Maya v" + version + " did not become healthy after update" +
            (failure.empty() ? std::string() : " (" + failure + ")") + ". Verified source backups: " +
            Utf8(backups.sourceFiles.wstring()) + "." + recovery);
    }
    const auto receiptNote=SaveMayaUpdateReceipt(root,backups,current,version);
    return Json{{"status", "Maya v" + version + " is updated and the model is loaded."+receiptNote},
                {"online", true}, {"managed_restart", true}, {"managed_complete", true}, {"version", version},
                {"source_files_backup", Utf8(backups.sourceFiles.wstring())},
                {"source_files_backed_up", backups.sourceFileCount},
                {"source_files_backup_bytes", backups.sourceBytes}, {"start_message", startMessage}};
}

// Reverse only the verified fast-forward and preserve the original index, local edits and collisions.
void RollbackGitMaya(const std::filesystem::path &root,const OfflineUpdateBackups &backup) {
    if(backup.originalHead.empty() || backup.targetHead.empty() || backup.expectedIndex.empty() || backup.expectedWork.empty())
        throw std::runtime_error("No complete rollback checkpoint is available; source was left untouched.");
    if(MayaUpdateObjectId(Git(root,L"rev-parse HEAD"))!=backup.targetHead ||
       Git(root,L"rev-parse --symbolic-full-name HEAD")!=backup.originalRef)
        throw std::runtime_error("The checkout changed since the update; source was left untouched.");
    const auto index=MayaUpdateObjectId(Git(root,L"write-tree"));
    const auto snapshot=Git(root,L"stash create",120000);
    const auto work=MayaUpdateObjectId(Git(root,L"rev-parse "+
        (snapshot.find_first_not_of(" \r\n\t")==std::string::npos ? L"HEAD^{tree}" : Wide(MayaUpdateObjectId(snapshot))+L"^{tree}")));
    if(index!=backup.expectedIndex || work!=backup.expectedWork)
        throw std::runtime_error("Local files changed after the update; rollback refused to protect them.");
    if(!snapshot.empty() && snapshot.find_first_not_of(" \r\n\t")!=std::string::npos)
        Git(root,L"stash store --message \"Maya Manager pre-rollback snapshot\" "+Wide(MayaUpdateObjectId(snapshot)),120000);
    std::string rollbackStash;
    if(!Git(root,L"diff --name-only -z HEAD --").empty() || !Git(root,L"diff --cached --name-only -z --").empty()) {
        Git(root,L"stash push --message \"Maya Manager rollback safety snapshot\"",120000);
        rollbackStash=MayaUpdateObjectId(Git(root,L"rev-parse refs/stash"));
    }
    const auto old=Wide(backup.originalHead), target=Wide(backup.targetHead);
    // read-tree refuses untracked collisions and preserves unrelated untracked files.
    Git(root,L"read-tree -u -m "+target+L" "+old,120000);
    try { Git(root,L"update-ref -m \"Maya Manager rollback\" HEAD "+old+L" "+target,120000); }
    catch (...) {
        // Reverse the checkout only if it still exactly matches the old tree.
        if(Git(root,L"diff --name-only -z "+old+L" --").empty())
            Git(root,L"read-tree -u -m "+old+L" "+target,120000);
        throw;
    }
    if(!backup.originalSnapshot.empty())
        Git(root,L"stash apply --index "+Wide(backup.originalSnapshot),120000);
    for(const auto &name:backup.displacedPaths) {
        if(!MayaUpdateSafeRelativePath(name)) throw std::runtime_error("Unsafe preserved path.");
        const auto relative=std::filesystem::u8path(name);
        const auto saved=backup.sourceFiles/L"displaced-local-files"/relative, dest=root/relative;
        if(std::filesystem::exists(dest) || !MayaBootstrapPathHasNoReparsePoints(dest.parent_path()) ||
           !std::filesystem::is_regular_file(saved))
            throw std::runtime_error("A preserved local file needs manual recovery at "+Utf8(saved.wstring()));
        std::error_code error;
        if(!std::filesystem::copy_file(saved,dest,std::filesystem::copy_options::none,error) || error || !ByteFilesEqual(saved,dest))
            throw std::runtime_error("Could not verify a restored local file: "+name);
    }
    if(MayaUpdateObjectId(Git(root,L"rev-parse HEAD"))!=backup.originalHead)
        throw std::runtime_error("The original Maya commit could not be verified.");
    if(!backup.originalSnapshot.empty()) {
        const auto savedIndex=MayaUpdateObjectId(Git(root,L"rev-parse "+Wide(backup.originalSnapshot)+L"^2^{tree}"));
        const auto savedWork=MayaUpdateObjectId(Git(root,L"rev-parse "+Wide(backup.originalSnapshot)+L"^{tree}"));
        const auto restored=Git(root,L"stash create",120000);
        if(MayaUpdateObjectId(Git(root,L"write-tree"))!=savedIndex || restored.empty() ||
           MayaUpdateObjectId(Git(root,L"rev-parse "+Wide(MayaUpdateObjectId(restored))+L"^{tree}"))!=savedWork)
            throw std::runtime_error("The original local changes could not be verified; snapshots remain in Git.");
    }
}
bool MayaOriginalCheckoutMatches(const std::filesystem::path &root,const OfflineUpdateBackups &backup) {
    if(backup.originalHead.empty() || MayaUpdateObjectId(Git(root,L"rev-parse HEAD"))!=backup.originalHead ||
       Git(root,L"rev-parse --symbolic-full-name HEAD")!=backup.originalRef) return false;
    const auto index=MayaUpdateObjectId(Git(root,L"write-tree"));
    const auto snapshot=Git(root,L"stash create",120000);
    const auto tree=[&](const std::string &id) { return MayaUpdateObjectId(Git(root,L"rev-parse "+Wide(id)+L"^{tree}")); };
    const auto work=snapshot.find_first_not_of(" \r\n\t")==std::string::npos ? tree(backup.originalHead) : tree(MayaUpdateObjectId(snapshot));
    const auto originalIndex=backup.originalSnapshot.empty() ? tree(backup.originalHead) :
        MayaUpdateObjectId(Git(root,L"rev-parse "+Wide(backup.originalSnapshot)+L"^2^{tree}"));
    return index==originalIndex && work==tree(backup.originalSnapshot.empty()?backup.originalHead:backup.originalSnapshot);
}
Json ManagedUpdate(const std::filesystem::path &root, const Configuration &config,
                   const std::filesystem::path &profile, const Json &update, bool wasOnline) {
    if(!MayaUpdateCheckVerified(update) || !update.value("newer",false) || !update.value("can_update",false))
        throw std::runtime_error(MayaUpdateStringOr(update,"blocker","Manager update preflight did not pass."));
    const auto latest=update.value("latest",Json::object());
    const auto tag=latest.value("tag",std::string()), version=latest.value("version",std::string());
    const auto current=update.value("current",std::string());
    if(tag.empty() || version.empty() || VersionParts(tag).empty()) throw std::runtime_error("Incomplete Maya release metadata.");
    if(!std::filesystem::exists(root/L".git")) return ManagedArchiveUpdate(root,config,profile,update,wasOnline);
    OfflineUpdateBackups backup;
    bool stopped=false, started=false;
    std::unique_ptr<MayaRuntime> launched;
    InitializeCOM();
    struct ComScope { ~ComScope() { CoUninitialize(); } } com;
    const auto stopBeforeChange=[&] {
        if(MayaBrokerProcessPresent())
            throw std::runtime_error("Broker ownership changed during preflight. Maya was left running.");
        MayaRuntime runtime(root,config.port,profile);
        const bool owned=!runtime.Owned().empty();
        if(wasOnline!=owned || (!wasOnline && !runtime.PortAvailable()))
            throw std::runtime_error(MayaUpdateOwnershipBlocker(runtime.Ready()));
        if(wasOnline) { WaitForMayaIdle(config); StopMayaForUpdate(runtime,config,current); stopped=true; }
    };
    try {
        backup=ApplyOfflineUpdate(root,config,tag,profile,&backup,stopBeforeChange);
        if(!wasOnline) {
            const auto note=SaveMayaUpdateReceipt(root,backup,current,version);
            return Json{{"status","Maya source updated while offline."+note},{"online",false},
                {"managed_complete",true},{"version",version},{"source_backup",Utf8(backup.bundle.wstring())}};
        }
        const auto logs=CaptureStartupLogs(root,profile);
        launched=std::make_unique<MayaRuntime>(root,config.port,profile);
        const auto message=Utf8(launched->Start()); started=true;
        if(!WaitForHealthyModel(config,version,1200000)) {
            const auto failure=StartupFailureClass(logs);
            throw std::runtime_error(failure.empty()?"The updated model did not become healthy.":failure);
        }
        const auto receiptNote=SaveMayaUpdateReceipt(root,backup,current,version);
        return Json{{"status","Maya v"+version+" is updated and the model is loaded."+receiptNote},{"online",true},
            {"managed_restart",true},{"managed_complete",true},{"version",version},
            {"source_backup",Utf8(backup.bundle.wstring())},{"source_files_backup",Utf8(backup.sourceFiles.wstring())},
            {"start_message",message}};
    } catch(const std::exception &error) {
        if(!stopped) throw;
        std::string recovery;
        try {
            if(started && launched && !launched->Owned().empty()) {
                if(!launched->OnlyStartedProcessesRemain())
                    throw std::runtime_error("The updated runtime contains a process not started by this update; it was left running.");
                if(HealthHasModel(Health(config))) WaitForMayaIdle(config,10000);
                launched->Stop(true);
            }
            MayaRuntime previous(root,config.port,profile);
            if(!previous.Owned().empty() || !previous.PortAvailable())
                throw std::runtime_error("A runtime or listener is still present; it was left untouched.");
            const auto head=MayaUpdateObjectId(Git(root,L"rev-parse HEAD"));
            if(!backup.originalHead.empty() && head!=backup.originalHead) RollbackGitMaya(root,backup);
            if(!MayaOriginalCheckoutMatches(root,backup))
                throw std::runtime_error("The previous source and local changes could not be verified; Maya was not started on an uncertain checkout.");
            previous.Start();
            recovery=WaitForHealthyModel(config,current,300000) ? " Previous Maya version restored and healthy." :
                " Previous Maya version started but its health is not yet verified.";
        } catch(const std::exception &failure) {
            recovery=" Automatic recovery stopped safely: "+std::string(failure.what())+
                ". Verified backups: "+Utf8(backup.sourceFiles.wstring());
        }
        throw std::runtime_error("Maya update failed: "+std::string(error.what())+recovery);
    }
}

Json StartBrokerAfterMayaUpdate(const std::filesystem::path &root,
                                const std::filesystem::path &profile,
                                const Configuration &config,
                                std::string &recoveryNote);


Json RevertLastMayaUpdate(const std::filesystem::path &root,const Configuration &config,
                          const std::filesystem::path &profile) {
    if(MayaBrokerProcessPresent()) throw std::runtime_error("Broker owns Maya. Switch to Maya only before reverting.");
    const auto receipt=LoadMayaUpdateReceipt(root); const auto &b=receipt.backup;
    if(VersionParts(MayaSourceVersion(root))!=VersionParts(receipt.installed))
        throw std::runtime_error("The installed version no longer matches the update receipt. Maya was left untouched.");
    if(b.archiveUpdate) MayaBootstrapApplyArchiveUpdate(root,b.newArchiveSource,b.oldArchiveSource,MayaArchiveUpdateBackupRoot(),true);
    else CheckMayaGitRollbackCheckpoint(root,b);
    const auto health=Health(config); const bool online=HealthHasModel(health);
    InitializeCOM(); struct ComScope { ~ComScope() { CoUninitialize(); } } com;
    MayaRuntime runtime(root,config.port,profile);
    const bool owned=!runtime.Owned().empty();
    if(online!=owned || (!owned && !runtime.PortAvailable()))
        throw std::runtime_error(MayaUpdateOwnershipBlocker(runtime.Ready()));
    if(online) WaitForMayaIdle(config);
    if(MayaBrokerProcessPresent()) throw std::runtime_error("Broker ownership changed. Maya was left untouched.");
    if(!b.archiveUpdate) CheckMayaGitRollbackCheckpoint(root,b);
    if(owned) StopMayaForUpdate(runtime,config,receipt.installed);
    try {
        if(b.archiveUpdate) MayaBootstrapApplyArchiveUpdate(root,b.newArchiveSource,b.oldArchiveSource,MayaArchiveUpdateBackupRoot());
        else RollbackGitMaya(root,b);
    } catch(const std::exception &error) {
        std::string recovery;
        if(owned) {
            try {
                const auto version=MayaSourceVersion(root); bool safe=false;
                if(!b.archiveUpdate) {
                    if(VersionParts(version)==VersionParts(receipt.previous)) safe=MayaOriginalCheckoutMatches(root,b);
                    else if(VersionParts(version)==VersionParts(receipt.installed)) { CheckMayaGitRollbackCheckpoint(root,b); safe=true; }
                } else {
                    const auto *e=dynamic_cast<const MayaBootstrapArchiveUpdateFailure *>(&error);
                    safe=e && e->sourceRestored && VersionParts(version)==VersionParts(receipt.installed);
                }
                if(safe && runtime.Owned().empty() && runtime.PortAvailable()) {
                    runtime.Start(); recovery=" Maya was restarted on its verified source.";
                } else recovery=" Source state is uncertain; Maya was not started.";
            } catch(const std::exception &e) { recovery=" Recovery stopped safely: "+std::string(e.what()); }
        }
        throw std::runtime_error("Maya revert failed: "+std::string(error.what())+recovery);
    }
    if(VersionParts(MayaSourceVersion(root))!=VersionParts(receipt.previous))
        throw std::runtime_error("Previous VERSION could not be verified. Maya was not started.");
    if(owned) {
        runtime.Start();
        if(!WaitForHealthyModel(config,receipt.previous,1200000))
            throw std::runtime_error("Previous source was restored, but the model did not become healthy. Check the startup log.");
    }
    return {{"status","Maya reverted to v"+receipt.previous+(owned?" and the model is healthy.":" while offline.")},
        {"online",owned},{"managed_complete",true},{"version",receipt.previous}};
}

Json UpdateWithActiveBroker(const std::filesystem::path &root, const Configuration &config,
                            const std::filesystem::path &profile, const Json &apiUpdate)
{
    if (!MayaUpdateCheckVerified(apiUpdate) || !apiUpdate.value("newer", false))
        throw std::runtime_error("Maya did not confirm a verified newer release; Broker was not changed.");

    Json statusRequest{{"operation", "status"}};
    const auto brokerBefore = BrokerAction(root, profile, statusRequest, config);
    const bool brokerReadyBefore = brokerBefore.value("state", std::string()) == "ready";
    const bool mediaLeaseBefore = brokerBefore.value("media_lease", true);
    if (!brokerReadyBefore)
        throw std::runtime_error("Broker is not ready; Maya was not changed. Refresh Broker status and retry the update.");
    if (mediaLeaseBefore)
        throw std::runtime_error("A Broker media job still holds Maya's model lease; the update was not started.");
    const auto activeProfile = brokerBefore.value("profile", std::string());
    const bool profileMatches = !activeProfile.empty() &&
        std::filesystem::path(activeProfile).filename().string() == profile.filename().string();
    if (!profileMatches)
        throw std::runtime_error("The selected Maya profile does not match the profile owned by Broker. Select the active profile before updating.");

    const auto healthBefore = Health(config);
    const bool modelStateKnown = healthBefore.contains("unloaded") && healthBefore["unloaded"].is_boolean();
    const bool modelLoaded = modelStateKnown && !healthBefore["unloaded"].get<bool>();
    if (!NativeBrokerUpdatePreflightAllows(brokerReadyBefore, mediaLeaseBefore, profileMatches,
                                           modelStateKnown, modelLoaded) || !HealthModelReady(healthBefore))
        throw std::runtime_error("Broker's model is not confirmed loaded. Load the selected model before updating; Broker was not changed.");
    const auto modelBefore = healthBefore.value("model", std::string());
    if (modelBefore.empty())
        throw std::runtime_error("Maya did not report its active model; Broker was not changed.");

    const auto managed = OfflineUpdate(root, config, profile, true);
    const auto apiLatest = apiUpdate.value("latest", Json::object());
    const auto managedLatest = managed.value("latest", Json::object());
    if (apiLatest.value("tag", std::string()) != managedLatest.value("tag", std::string()))
        throw std::runtime_error("Maya and GitHub reported different latest tags; Broker was not changed. Check again.");
    if (!managed.value("can_update", false))
        throw std::runtime_error(MayaUpdateStringOr(managed, "blocker", "Manager update preflight is blocked.") +
            (managed.value("dependency_report", std::string()).empty() ? std::string() :
             "\n" + managed["dependency_report"].get<std::string>()));

    WaitForMayaIdle(config);
    statusRequest = Json{{"operation", "status"}};
    const auto brokerRechecked = BrokerAction(root, profile, statusRequest, config);
    if (brokerRechecked.value("state", std::string()) != "ready" || brokerRechecked.value("media_lease", true))
        throw std::runtime_error("Broker changed state during update preflight; Maya was not changed. Refresh status and retry.");

    const bool brokerSupportsMayaOnly = brokerRechecked.value("supports_live_maya_only_switch", false);
    const bool mayaWasRunning = brokerRechecked.value("maya_was_running_before_broker", false);
    const bool modelWasLoaded = brokerRechecked.value("maya_model_was_loaded_before_broker", false);
    const char *releaseOperation = NativeBrokerUpdateReleaseOperation(
        brokerSupportsMayaOnly, mayaWasRunning, modelWasLoaded);
    if (!releaseOperation)
        throw std::runtime_error("This Broker build cannot safely release Maya for an update and restore its model. Update Broker first; no runtime was changed.");

    Json releaseRequest{{"operation", releaseOperation}};
    const auto released = BrokerAction(root, profile, releaseRequest, config);
    if (released.value("state", std::string()) != "disabled" ||
        released.value("broker_enabled", true) || !released.value("maya_running", false))
        throw std::runtime_error("Broker did not confirm a safe handoff to Maya-only mode. No source update was started: " +
            released.value("status", std::string("Broker release state is unknown.")));
    bool brokerReleased = true;
    try
    {
        const ULONGLONG releaseDeadline = GetTickCount64() + 30000;
        while (MayaBrokerProcessPresent() && GetTickCount64() < releaseDeadline) Sleep(250);
        if (MayaBrokerProcessPresent())
            throw std::runtime_error("Broker reported stopped but still owns its process lock; the source update was not started.");

        bool normalMayaReady = false;
        const auto normalDeadline = GetTickCount64() + 5ULL * 60 * 1000;
        while (GetTickCount64() < normalDeadline)
        {
            const auto health = Health(config);
            if (HealthModelReady(health) && health.value("model", std::string()) == modelBefore)
            {
                normalMayaReady = true;
                break;
            }
            Sleep(1000);
        }
        if (!normalMayaReady)
            throw std::runtime_error("Maya-only mode did not return with the same model loaded; no source update was started.");

        auto completed = ManagedUpdate(root, config, profile, managed, true);
        std::string recoveryNote;
        const auto restoredBroker = StartBrokerAfterMayaUpdate(root, profile, config, recoveryNote);
        brokerReleased = false;
        const auto healthAfter = Health(config);
        const bool restoredHealthKnown = healthAfter.contains("unloaded") && healthAfter["unloaded"].is_boolean();
        const bool restoredModelLoaded = restoredHealthKnown && !healthAfter["unloaded"].get<bool>();
        const bool restoredProfileMatches = restoredBroker.value("profile", std::string()) == activeProfile;
        if (!NativeBrokerUpdateRestorationMatches(
                MayaBrokerProcessPresent(), restoredBroker.value("state", std::string()) == "ready",
                restoredProfileMatches, restoredHealthKnown, restoredModelLoaded,
                modelBefore, healthAfter.value("model", std::string())))
            throw std::runtime_error("Maya updated, but Broker readiness, profile, or model state did not match the pre-update state.");

        completed["status"] = "Maya v" + completed.value("version", std::string()) +
            " updated; Maya + Broker is ready again with the same profile and model.";
        completed["runtime_before"] = "maya+broker";
        completed["runtime_after"] = "maya+broker";
        completed["profile_restored"] = activeProfile;
        completed["model_restored"] = modelBefore;
        completed["runtime_restored"] = true;
        if (!recoveryNote.empty()) completed["broker_recovery_note"] = recoveryNote;
        return completed;
    }
    catch (const std::exception &error)
    {
        std::string restoration;
        if (brokerReleased)
        {
            try
            {
                std::string recoveryNote;
                const auto restored = StartBrokerAfterMayaUpdate(root, profile, config, recoveryNote);
                brokerReleased = false;
                restoration = " Broker is back in ready state for profile " +
                    restored.value("profile", activeProfile) + ".";
                if (!recoveryNote.empty()) restoration += " " + recoveryNote;
            }
            catch (const std::exception &restoreError)
            {
                restoration = " Broker could not be restored: " + std::string(restoreError.what()) +
                    ". Maya may remain in Maya-only mode; check the Broker page before retrying.";
            }
        }
        throw std::runtime_error("Broker-aware Maya update did not finish cleanly: " + std::string(error.what()) + restoration);
    }
}

Json StartBrokerAfterMayaUpdate(const std::filesystem::path &root,
                                const std::filesystem::path &profile,
                                const Configuration &config,
                                std::string &recoveryNote)
{
    const auto managerRoot = WorkerManagerDirectory();
    const auto brokerPath = maya_broker::BrokerWritableDataRoot(managerRoot) / L"builds" / L"Broker" / L"MayaBroker.exe";
    Json enableRequest{{"operation", "enable"}};
    try
    {
        const auto enabled = BrokerAction(root, profile, enableRequest, config);
        const auto broker = enabled.value("broker", Json::object());
        if (enabled.value("ok", false) && broker.value("state", std::string()) == "ready")
            return broker;
        recoveryNote = enabled.value("status", std::string("Broker enable did not return a ready state."));
    }
    catch (const std::exception &error)
    {
        recoveryNote = error.what();
    }

    const auto mayaText = Quote(root.wstring());
    const auto profileText = Quote(profile.wstring());
    const auto readStatus = [&]() {
        return RunBrokerCommand(managerRoot, L"--broker-status " + mayaText + L" " + profileText, 10000);
    };
    if (MayaBrokerProcessPresent())
    {
        try
        {
            const auto status = readStatus();
            if (status.value("state", std::string()) == "ready") return status;
        }
        catch (...) {}
        throw std::runtime_error("Broker started during recovery but its ready state could not be verified.");
    }
    if (!std::filesystem::is_regular_file(brokerPath))
        throw std::runtime_error("The Maya Broker executable is missing, so the prior Broker mode could not be restored.");

    StartBrokerDetached(brokerPath, root, managerRoot, profile);
    const ULONGLONG deadline = GetTickCount64() + 15ULL * 60 * 1000;
    while (GetTickCount64() < deadline)
    {
        try
        {
            const auto status = readStatus();
            if (status.value("state", std::string()) == "ready")
            {
                recoveryNote = "Broker was restored with the existing executable after its rebuild path failed: " + recoveryNote;
                return status;
            }
            if (status.value("state", std::string()) == "failed")
                throw std::runtime_error(status.value("status", std::string("Broker reported a failed state.")));
        }
        catch (const std::exception &error)
        {
            if (!MayaBrokerProcessPresent())
                throw std::runtime_error("Broker recovery process exited before becoming ready: " + std::string(error.what()));
        }
        Sleep(1000);
    }
    throw std::runtime_error("Broker did not return to ready within 15 minutes.");
}

int wmain(int argc,wchar_t** argv) {
    Json result={{"status","Cannot check Maya"},{"online",false},{"address",""},{"model",""},{"detail",""}};
    try {
        wchar_t executablePath[32768]{};
        const DWORD executableLength=GetModuleFileNameW(nullptr,executablePath,static_cast<DWORD>(std::size(executablePath)));
        if(!executableLength || executableLength>=std::size(executablePath) ||
           !MayaAuthenticodeValid(std::filesystem::path(executablePath)))
            throw std::runtime_error("Maya Manager Worker was blocked because its local Authenticode signature is missing or untrusted.");
        // OpenSSH invokes this signed worker as its hidden askpass helper.
        wchar_t target[512]{}, require[16]{};
        if (argc == 2 && GetEnvironmentVariableW(L"SSH_ASKPASS_REQUIRE", require, 16) &&
            std::wstring(require) == L"force" && GetEnvironmentVariableW(L"MAYA_SSH_CREDENTIAL_TARGET", target, 512)) {
            const std::wstring credentialTarget(target);
            const std::wstring prefix = L"MayaXS.WinManager.Agent.SSH.";
            if (credentialTarget.rfind(prefix, 0) != 0) return 3;
            auto endpoint = credentialTarget.substr(prefix.size());
            const auto separator = endpoint.find(L'#');
            if (separator != std::wstring::npos)
            {
                const auto port = endpoint.substr(separator + 1);
                if (port.empty() || port.size() > 5 || port.find_first_not_of(L"0123456789") != std::wstring::npos ||
                    std::stoul(port) < 1 || std::stoul(port) > 65535) return 3;
                endpoint.resize(separator);
            }
            if (!maya_agent_host::SafeTarget(Utf8(endpoint))) return 3;
            std::wstring password;
            if (!maya_agent_mcp_config::ReadCredential(credentialTarget, password)) return 3;
            std::string bytes = Utf8(password) + "\n";
            if (!password.empty()) SecureZeroMemory(password.data(), password.size() * sizeof(wchar_t));
            DWORD written = 0;
            const BOOL ok = WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), bytes.data(), static_cast<DWORD>(bytes.size()), &written, nullptr);
            SecureZeroMemory(bytes.data(), bytes.size());
            return ok ? 0 : 4;
        }
        // Headless entry point uses the same native SSH implementation as the chat.
        if (argc == 2 && std::wstring(argv[1]) == L"--agent-ssh") {
            const auto request = Json::parse(ReadBrokerInput(), nullptr, false);
            if (!request.is_object() || !request.contains("settings") || !request["settings"].is_object() ||
                !request.contains("arguments")) throw std::runtime_error("Invalid SSH request.");
            std::atomic<HINTERNET> active{nullptr}; std::atomic_bool cancelled{false};
            const auto tool = request.value("tool", std::string("ssh_exec"));
            if (tool != "ssh_exec" && tool != "ssh_connect") throw std::runtime_error("Invalid SSH tool.");
            const auto text = maya_agent_host::Execute(tool, request["arguments"], request["settings"],
                WorkerManagerDirectory(), active, cancelled);
            std::cout << Json{{"text", text}}.dump(); return 0;
        }
        if(argc==4 && std::wstring(argv[1])==L"--provision-maya-data") {
            const std::filesystem::path managerRoot=argv[2];
            if(!MayaBootstrapPathUnderProgramFiles(managerRoot) ||
               !NativeMayaManagerDirectoryName(managerRoot))
                throw std::runtime_error("The elevated helper only accepts MayaWinManager under Program Files.");
            if(!MayaBootstrapProvisionUserDataRoot(managerRoot,argv[3]))
                throw std::runtime_error("Windows could not prepare the Maya user-data folder without changing protected Manager permissions.");
            return 0;
        }
        if(argc!=4) throw std::runtime_error("Invalid controller request.");
        std::filesystem::path root=argv[2],profile=argv[3]; std::wstring action=argv[1],message;
        result["operation"]=Utf8(action);
        if(action==L"video-install") {
            const auto plugin=maya_agent_video_tools::PluginDirectory(WorkerManagerDirectory());
            const auto bin=maya_agent_video_install::Install(plugin);
            result["status"]="Verified FFmpeg installed in the video plugin directory.";
            result["folder"]=Utf8(bin.wstring());
            std::cout<<result.dump(); return 0;
        }
        if(action==L"sqlite-query") {
            const auto workspace=maya_agent_workspace::CanonicalWorkspaceRoot(Utf8(root.wstring()));
            if(!profile.is_absolute() || !maya_agent_workspace::IsWithinRoot(workspace,profile,false))
                throw std::runtime_error("Database is outside the selected workspace.");
            const auto file=maya_agent_workspace::ResolveWorkspacePath(workspace,Utf8(profile.lexically_relative(workspace).wstring()),false);
            if(!maya_agent_workspace::IsSqliteFile(file)) throw std::runtime_error("Select a SQLite database file.");
            const auto request=Json::parse(ReadBrokerInput(),nullptr,false);
            std::string failure;
            if(request.is_discarded() || !maya_agent_workspace::ToolArgumentsValid("workspace_sqlite",request,&failure))
                throw std::runtime_error("Invalid SQLite request.");
            result["text"]=maya_agent_workspace::RedactCredentialLines(maya_agent_sqlite::Query(file,request.at("query").get<std::string>()));
            result["status"]="Read-only SQLite query completed.";
            std::cout<<result.dump(); return 0;
        }
        if(action==L"document-read") {
            const auto workspace=maya_agent_workspace::CanonicalWorkspaceRoot(Utf8(root.wstring()));
            if(!profile.is_absolute() || !maya_agent_workspace::IsWithinRoot(workspace,profile,false))
                throw std::runtime_error("Document is outside the selected workspace.");
            const auto relative=Utf8(profile.lexically_relative(workspace).wstring());
            const auto file=maya_agent_workspace::ResolveWorkspacePath(workspace,relative,false);
            const auto text=maya_agent_workspace::RedactCredentialLines(Utf8(maya_agent_document::Read(file)));
            result["text"]=text; result["status"]="Document text extracted.";
            std::cout<<result.dump(); return 0;
        }
        if(action==L"comfy-check") {
            const auto preflight=NativeCheckComfyPackage();
            result["ready"]=preflight.ready;
            result["nvidia_detected"]=preflight.nvidiaDetected;
            result["amd_detected"]=preflight.amdDetected;
            result["available_bytes"]=preflight.availableBytes;
            result["gpu_summary"]=Utf8(preflight.gpuSummary);
            result["blocker"]=Utf8(preflight.blocker);
            result["status"]=preflight.ready?"ComfyUI Desktop preflight passed.":Utf8(preflight.blocker);
            std::cout<<result.dump(); return 0;
        }
        if(action==L"comfy-install") {
            InitializeCOM();
            NativeComfyPackageLaunch launched;
            try { launched=NativeDownloadAndLaunchComfyDesktop(); }
            catch(...) { CoUninitialize(); throw; }
            CoUninitialize();
            result["ready"]=true;
            result["installer_path"]=Utf8(launched.installer.wstring());
            result["publisher"]=Utf8(launched.publisher);
            result["status"]="The verified official Comfy Desktop installer was opened. Finish its setup; its first launch provisions the GPU-ready environment and additional model data.";
            std::cout<<result.dump(); return 0;
        }
        if(action.rfind(L"manager-update-check-",0)==0) {
            const auto channel=Utf8(action.substr(21));
            auto check=ManagerUpdateCheck(channel);
            result["manager_update"]=check;
            result["status"]=check.value("available",false)?"A Maya Win-Manager release is available.":MayaUpdateStringOr(check, "blocker", "Win-Manager update check completed.");
            std::cout<<result.dump(); return 0;
        }
        if(action.rfind(L"manager-update-stage-",0)==0) {
            const auto channel=Utf8(action.substr(21));
            auto staged=ManagerUpdateStage(channel);
            result["manager_update"]=staged;
            result["status"]=staged.value("status",std::string("Win-Manager installer staged and verified."));
            std::cout<<result.dump(); return 0;
        }
        bool installed=MayaHasInstalledModelConfig(root);
        if(!installed && (action==L"status" || action==L"update-check" || action==L"install-maya")) {
            result["installed"]=false; result["mode"]="fresh"; result["address"]="Not configured";
            result["model"]="Maya is not installed yet";
            if(action==L"status") { result["status"]="Maya is not installed yet"; result["detail"]="Open Settings → Maya updates to install."; }
            else {
                const bool hasSource=std::filesystem::is_regular_file(root/L"maya.py") &&
                    std::filesystem::is_regular_file(root/L"START-MAYA.bat");
                MayaBootstrapRelease bootstrap;
                std::string check;
                if(hasSource) check=FreshCheck(root);
                else {
                    bootstrap=MayaBootstrapPrepare(MayaArchiveStagingRoot(),
                        [](const std::filesystem::path& source){return FreshCheck(source);});
                    check=bootstrap.report;
                }
                const bool ready=check.find("Fresh-install prerequisites: PASS")!=std::string::npos;
                result["mode"]=hasSource?"fresh":"bootstrap";
                result["dependency_ok"]=ready; result["dependency_report"]=check; result["ready"]=ready;
                result["status"]=ready?"Fresh-install prerequisites passed.":"Fresh-install prerequisites need attention.";
                if(!hasSource) {
                    std::string version=bootstrap.tag;
                    if(!version.empty() && version.front()=='v') version.erase(version.begin());
                    result["latest"]={{"version",version},{"tag",bootstrap.tag},
                        {"url","https://github.com/mw00/project-maya/releases/tag/"+bootstrap.tag}};
                }
                if(action==L"install-maya") {
                    if(!ready) throw std::runtime_error("Fresh-install preflight is blocked. Resolve the reported prerequisites first.");
                    if(hasSource) {
                        auto bat=(root/L"START-MAYA.bat").wstring();
                        if(reinterpret_cast<INT_PTR>(MAYA_WORKER_INSTALL_SHELL_EXECUTE(nullptr,L"open",bat.c_str(),nullptr,root.c_str(),SW_SHOWNORMAL))<=32)
                            throw std::runtime_error("Could not open START-MAYA.bat.");
                        result["status"]="Maya setup opened. Finish the prompts in its window; this controller will recognize the installation after refresh.";
                    } else {
                        std::array<wchar_t,32768> self{};
                        const DWORD length=GetModuleFileNameW(nullptr,self.data(),static_cast<DWORD>(self.size()));
                        if(!length || length>=self.size())
                            throw std::runtime_error("Could not locate Maya Manager's Worker for installation.");
                        InitializeCOM();
                        MayaBootstrapInstallResult install;
                        try {
                            install=MayaBootstrapInstallAndStart(root,std::filesystem::path(self.data()).parent_path(),
                                std::filesystem::path(self.data()),bootstrap,
                                [](const std::filesystem::path& installedRoot){return FreshCheck(installedRoot);});
                        } catch(...) { CoUninitialize(); throw; }
                        CoUninitialize();
                        const auto installedProfile=std::filesystem::path(MayaBootstrapWide(install.profile));
                        const auto installedRoot=std::filesystem::path(MayaBootstrapWide(install.mayaRoot));
                        if(installedRoot.empty())
                            throw std::runtime_error("Maya setup completed but did not report its engine folder.");
                        Configuration installedConfig(installedRoot,installedProfile);
                        result["installed"]=true; result["mode"]="bootstrap"; result["online"]=false;
                        result["profile"]=install.profile; result["model"]="Configured: "+install.model;
                        result["address"]=Utf8(installedConfig.Address()); result["status"]=install.status;
                        result["maya_root"]=install.mayaRoot;
                        result["bootstrap_install_completed"]=true;
                    }
                }
            }
            std::cout<<result.dump(); return 0;
        }
        Configuration config(root,profile);
        result["address"]=Utf8(config.Address()); result["model"]="Configured: "+Utf8(config.model);
        if(action==L"broker") {
            std::string input=ReadBrokerInput();
            auto request=Json::parse(input,nullptr,false);
            if(!input.empty())SecureZeroMemory(input.data(),input.size());
            if(!request.is_object())throw std::runtime_error("Broker request JSON is invalid.");
            auto broker=BrokerAction(root,profile,request,config);
            std::cout<<broker.dump(); return 0;
        }
        if(action==L"update-revert") {
            auto reverted=RevertLastMayaUpdate(root,config,profile);
            result.update(reverted.begin(),reverted.end()); std::cout<<result.dump(); return 0;
        }
        if(action==L"update-check" || action==L"update-start") {
            const bool brokerActiveAtUpdateStart = action==L"update-start" && MayaBrokerProcessPresent();
            auto health=Health(config);bool online=HealthHasModel(health);
            if(brokerActiveAtUpdateStart && !online)
                throw std::runtime_error("Broker owns Maya, but its health endpoint is unavailable. The update was not started; refresh Broker status and retry.");
            result["online"]=online;
            // Win-Manager owns the update transaction, including when the API is down.
            // Keep the existing Broker lease handling separate while Broker work is paused.
            if (!MayaBrokerProcessPresent())
            {
                auto update = OfflineUpdate(root, config, profile, online);
                const bool ready = MayaUpdateCheckVerified(update) && update["newer"].get<bool>() &&
                    update.contains("can_update") && update["can_update"].is_boolean() &&
                    update["can_update"].get<bool>();
                if (action == L"update-start")
                {
                    if (!ready)
                    {
                        const auto why = update.contains("blocker") && update["blocker"].is_string()
                            ? update["blocker"].get<std::string>() : std::string("Manager update preflight did not pass.");
                        throw std::runtime_error(why);
                    }
                    auto completed = ManagedUpdate(root, config, profile, update, online);
                    result.update(completed.begin(), completed.end());
                }
                else
                {
                    result["update"] = update;
                    result["dependency_ok"] = update.value("dependency_ok", false);
                    result["dependency_report"] = update.value("dependency_report", std::string());
                    result["ready"] = ready;
                    result["managed_restart"] = ready;
                    result["status"] = MayaUpdateStatusText(result);
                }
                std::cout << result.dump(); return 0;
            }
            if(online) {
                Json update;
                try { update=UpdateRequest(config,false,true); }
                catch(const std::exception& error) {
                    // A failed Broker media lease gates Maya's updater API. Keep the
                    // read-only version check available from GitHub, but still refuse
                    // installation until the Broker has verified its recovery.
                    if(!MayaBrokerProcessPresent() || !MayaUpdateCheckBrokerMediaGateFallback(error.what())) throw;
                    update=OfflineUpdate(root,config,profile,true);
                    update["source"]="github-manager-fallback";
                    if(update.value("newer",false)) {
                        const auto brokerStatus=BrokerAction(root,profile,Json{{"operation","status"}},config);
                        if(brokerStatus.value("state",std::string())!="ready" || brokerStatus.value("media_lease",true)) {
                            update["can_update"]=false;
                            update["blocker"]="Broker is not ready; recover Broker before updating Maya.";
                        }
                    }
                }
                auto deps=DependencyCheck(root,profile);
                const bool apiReady=MayaUpdateCheckVerified(update) && update["newer"].get<bool>() &&
                    update.contains("can_update") && update["can_update"].is_boolean() &&
                    update["can_update"].get<bool>() && deps.first;
                const auto apiBlocker=update.contains("blocker") && update["blocker"].is_string()
                    ? update["blocker"].get<std::string>() : std::string();
                const bool managerFallbackBlocker=MayaUpdateManagerFallbackForBlocker(apiBlocker);
                if(action==L"update-start") {
                    if(brokerActiveAtUpdateStart) {
                        auto completed=UpdateWithActiveBroker(root,config,profile,update);
                        result.update(completed.begin(),completed.end());
                    } else if((apiReady || managerFallbackBlocker) && MayaUpdateCheckVerified(update) && update["newer"].get<bool>()) {
                        auto managed=OfflineUpdate(root,config,profile,true);
                        const auto apiLatest=update.value("latest",Json::object());
                        const auto managedLatest=managed.value("latest",Json::object());
                        if(!MayaUpdateManagerReleaseCanReconcile(update,managed))
                            throw std::runtime_error("Maya's API and Project Maya on GitHub could not verify the same installed version; no update was started.");
                        if(!managed.value("can_update",false))
                            throw std::runtime_error(MayaUpdateStringOr(managed, "blocker", "Manager-managed update preflight failed.")+
                                (managed.value("dependency_report",std::string()).empty()?std::string():"\n"+managed["dependency_report"].get<std::string>()));
                        auto completed=ManagedUpdate(root,config,profile,managed,true);
                        const auto apiTag=apiLatest.value("tag",std::string());
                        const auto managedTag=managedLatest.value("tag",std::string());
                        if(!apiTag.empty() && !managedTag.empty() && apiTag!=managedTag)
                            completed["status"] = completed.value("status",std::string("Maya update completed."))+
                                " Maya's update API reported "+apiTag+"; Win-Manager used the verified Project Maya GitHub release "+managedTag+".";
                        result.update(completed.begin(),completed.end());
                    } else {
                        std::string why=apiBlocker.empty()?"Update preflight did not pass.":apiBlocker;
                        if(!deps.first) why+="\nDependency check:\n"+deps.second;
                        throw std::runtime_error(why);
                    }
                } else {
                    bool ready=apiReady, managedRestart=false;
                    if(!apiReady && managerFallbackBlocker && MayaUpdateCheckVerified(update) && update["newer"].get<bool>()) {
                        auto managed=OfflineUpdate(root,config,profile,true);
                        if(MayaUpdateManagerReleaseCanReconcile(update,managed)) {
                            const auto apiLatest=update.value("latest",Json::object());
                            const auto managedLatest=managed.value("latest",Json::object());
                            const auto apiTag=apiLatest.value("tag",std::string());
                            const auto managedTag=managedLatest.value("tag",std::string());
                            if(apiTag==managedTag) {
                                if(apiLatest.contains("summary") && apiLatest["summary"].is_string()) managed["latest"]["summary"]=apiLatest["summary"];
                                if(apiLatest.contains("body") && apiLatest["body"].is_string()) managed["latest"]["body"]=apiLatest["body"];
                            } else if(!apiTag.empty() && !managedTag.empty()) {
                                managed["api_reported_tag"]=apiTag;
                                managed["release_source"]="Project Maya GitHub via Win-Manager";
                            }
                            update=managed;
                            ready=managed.value("can_update",false);
                            managedRestart=ready;
                        } else {
                            update["blocker"]="Maya's API and Project Maya on GitHub could not verify the same installed version; check again.";
                            update["can_update"]=false;
                            ready=false;
                        }
                    }
                    result["update"]=update;
                    result["dependency_ok"]=update.value("dependency_ok",deps.first);
                    result["dependency_report"]=update.value("dependency_report",deps.second);
                    result["ready"]=ready;
                    result["managed_restart"]=managedRestart;
                    result["status"]=MayaUpdateStatusText(result);
                }
            } else {
                if(brokerActiveAtUpdateStart)
                    throw std::runtime_error("Broker owns Maya, but Maya's model/runtime state could not be verified. No update was started.");
                auto update=OfflineUpdate(root,config,profile);
                bool ready=MayaUpdateCheckVerified(update) && update["newer"].get<bool>() &&
                    update.contains("can_update") && update["can_update"].is_boolean() && update["can_update"].get<bool>();
                if(action==L"update-start") {
                    if(!ready) throw std::runtime_error(MayaUpdateStringOr(update, "blocker", "Offline update preflight is blocked."));
                    auto completed=ManagedUpdate(root,config,profile,update,false);
                    result.update(completed.begin(),completed.end());
                } else {
                    result["update"]=update;
                    result["dependency_ok"]=update.value("dependency_ok",false);
                    result["dependency_report"]=update.value("dependency_report",std::string());
                    result["ready"]=ready;
                    result["managed_restart"]=ready;
                    result["status"]=MayaUpdateStatusText(result);
                }
            }
            std::cout<<result.dump(); return 0;
        }
        if(action!=L"status") {
            if((action==L"start" || action==L"stop" || action==L"restart") && MayaBrokerProcessPresent())
                throw std::runtime_error("Maya Broker owns the engine. Use the Broker page to manage its lifecycle.");
            InitializeCOM(); MayaRuntime runtime(root,65535,profile);
            if(action==L"start") message=runtime.Start();
            else if(action==L"stop") message=runtime.Stop();
            else if(action==L"restart") { runtime.Stop(); message=runtime.Start(); }
            else throw std::runtime_error("Unknown controller action.");
            CoUninitialize();
        }
        auto health=Health(config);
        if(action==L"start" || action==L"restart") {
            if(!WaitForHealthyModel(config,{},1200000))
                throw std::runtime_error("Maya was started, but its model did not become ready within 20 minutes. Check the Maya startup log before retrying.");
            health=Health(config);
        }
        bool online=HealthHasModel(health);
        result["online"]=online;
        result["status"]=online?"Maya is running":message.empty()?"Maya is not responding":Utf8(message);
        if(online) {
            const std::string version=health.contains("version")&&health["version"].is_string()
                ?health["version"].get<std::string>():"unknown";
            const bool images=health.contains("images")&&health["images"].is_boolean()&&health["images"].get<bool>();
            const long long maxContext=health.contains("max_context")&&health["max_context"].is_number_integer()
                ?health["max_context"].get<long long>():0;
            result["version"]=version;
            try { auto update=UpdateRequest(config,false);result["update_available"]=MayaUpdateCheckVerified(update)&&update.value("newer",false); } catch(...) {}
            const bool unloaded=health.contains("unloaded")&&health["unloaded"].is_boolean()&&health["unloaded"].get<bool>();
            result["status"]=unloaded?"Server running - model unloaded":"Maya is running";
            result["model"]=(unloaded?"Model: ":"Running: ")+health["model"].get<std::string>();
            result["vision_on"]=images;
            result["detail"]="Strata Engine | Maya v"+result["version"].get<std::string>()+
                " | Vision "+std::string(images?"ON":"OFF")+
                " | "+std::to_string(maxContext/1000)+"K Context";
        } else {
            std::ifstream versionFile(root/L"VERSION"); std::string version;
            if(versionFile && std::getline(versionFile,version)) result["version"]=version;
            result["detail"]="Strata Engine / Maya v"+result["version"].get<std::string>()+" / Vision unavailable";
        }
        std::cout<<result.dump(); return 0;
    } catch(const std::exception& e) {
        if(argc>1&&std::wstring_view(argv[1])==L"broker") {
            std::cout<<Json{{"ok",false},{"error",e.what()}}.dump(); return 1;
        }
        result["ok"]=false; result["status"]=e.what(); std::cout<<result.dump(); return 1;
    }
}
