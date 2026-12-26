#pragma once
#include <wincrypt.h>
#include <filesystem>
#include <fstream>
#include <algorithm>
#include <ctime>

// Device credentials are stored as hashes inside a user-scoped DPAPI envelope.
namespace maya_devices {
namespace fs = std::filesystem;
inline bool Hex(const std::string &s,size_t n) {
    return s.size()==n && std::all_of(s.begin(),s.end(),[](char c){ return (c>='0' && c<='9') || (c>='A' && c<='F'); });
}
inline fs::path Path() {
    wchar_t dir[32768]{}; DWORD n=GetEnvironmentVariableW(L"LOCALAPPDATA",dir,32768);
    if(!n || n>=32768) throw std::runtime_error("Local application data is unavailable.");
    return fs::path(dir)/L"MayaXS"/L"WinManager"/L"mobile"/L"devices.dpapi";
}
inline Json Load() {
    const auto path=Path(); const DWORD attr=GetFileAttributesW(path.c_str());
    if(attr==INVALID_FILE_ATTRIBUTES && (GetLastError()==ERROR_FILE_NOT_FOUND || GetLastError()==ERROR_PATH_NOT_FOUND)) return Json::array();
    if(attr==INVALID_FILE_ATTRIBUTES || (attr&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)))
        throw std::runtime_error("The paired device store is unsafe.");
    std::error_code ec; const auto size=fs::file_size(path,ec);
    if(ec || !size || size>1024*1024 || fs::hard_link_count(path,ec)!=1 || ec) throw std::runtime_error("Invalid device store.");
    std::ifstream f(path,std::ios::binary); std::string bytes(size,'\0');
    if(!f.read(bytes.data(),static_cast<std::streamsize>(size))) throw std::runtime_error("Cannot read device store.");
    DATA_BLOB input{static_cast<DWORD>(size),reinterpret_cast<BYTE *>(bytes.data())},plain{};
    if(!CryptUnprotectData(&input,nullptr,nullptr,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&plain))
        throw std::runtime_error("Cannot decrypt device store.");
    auto result=Json::parse(plain.pbData,plain.pbData+plain.cbData,nullptr,false);
    SecureZeroMemory(plain.pbData,plain.cbData); LocalFree(plain.pbData);
    if(!result.is_array()) throw std::runtime_error("Invalid paired device data.");
    return result;
}
inline void Save(const Json &devices) {
    const auto path=Path(); fs::create_directories(path.parent_path());
    const auto text=devices.dump(); DATA_BLOB input{static_cast<DWORD>(text.size()),reinterpret_cast<BYTE *>(const_cast<char *>(text.data()))},encrypted{};
    if(!CryptProtectData(&input,L"Maya paired devices",nullptr,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&encrypted))
        throw std::runtime_error("Cannot encrypt paired devices.");
    GUID guid{}; wchar_t id[40]{};
    if(FAILED(CoCreateGuid(&guid)) || !StringFromGUID2(guid,id,40)) { LocalFree(encrypted.pbData); throw std::runtime_error("Cannot create device store ID."); }
    const auto fresh=path.parent_path()/(std::wstring(L"devices-")+id+L".dpapi");
    HANDLE h=CreateFileW(fresh.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    DWORD written=0; bool ok=h!=INVALID_HANDLE_VALUE && WriteFile(h,encrypted.pbData,encrypted.cbData,&written,nullptr) &&
        written==encrypted.cbData && FlushFileBuffers(h);
    if(h!=INVALID_HANDLE_VALUE) CloseHandle(h); LocalFree(encrypted.pbData);
    if(!ok) throw std::runtime_error("Cannot write paired device store.");
    if(fs::exists(path)) {
        const auto backup=path.parent_path()/(std::wstring(L"devices-backup-")+id+L".dpapi");
        if(!CopyFileW(path.c_str(),backup.c_str(),TRUE)) throw std::runtime_error("Cannot back up paired devices.");
        std::ifstream a(path,std::ios::binary),b(backup,std::ios::binary);
        if(!a || !b || !std::equal(std::istreambuf_iterator<char>(a),{},std::istreambuf_iterator<char>(b)))
            throw std::runtime_error("Cannot verify paired device backup.");
    }
    if(!MoveFileExW(fresh.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
        throw std::runtime_error("Cannot commit paired device store.");
}
inline bool Authorized(const Json &devices,const std::string &hash) {
    if(!Hex(hash,64)) return false;
    for(const auto &d:devices) if(d.is_object() && d.value("hash",std::string())==hash) return true;
    return false;
}
inline void Register(Json &devices,const std::string &hash,const std::string &name) {
    if(!Hex(hash,64) || name.empty() || name.size()>100 || devices.size()>=64) throw std::runtime_error("Invalid or full paired device list.");
    if(Authorized(devices,hash)) return;
    devices.push_back(Json{{"hash",hash},{"name",name},{"paired_ms",static_cast<int64_t>(std::time(nullptr))}});
}
}