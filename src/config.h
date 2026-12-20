#pragma once
#include <windows.h>
#include <wincred.h>
#include <filesystem>
#include <fstream>
#include <string>
#include <stdexcept>
#include <system_error>
#include "third_party/nlohmann/json.hpp"
using Json=nlohmann::ordered_json;
inline std::wstring Wide(const std::string& text) {
    if(text.empty()) return {};
    int size=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,text.data(),static_cast<int>(text.size()),nullptr,0);
    if(!size) throw std::runtime_error("Invalid UTF-8 in Maya settings.");
    std::wstring out(size,L' '); MultiByteToWideChar(CP_UTF8,0,text.data(),static_cast<int>(text.size()),out.data(),size); return out;
}
inline std::string Utf8(const std::wstring& text) {
    int size=WideCharToMultiByte(CP_UTF8,0,text.data(),static_cast<int>(text.size()),nullptr,0,nullptr,nullptr);
    std::string out(size,' '); WideCharToMultiByte(CP_UTF8,0,text.data(),static_cast<int>(text.size()),out.data(),size,nullptr,nullptr); return out;
}
inline const wchar_t* MayaApiKeyCredentialName() { return L"MayaXS.NativeManager.ApiKey"; }
inline bool MayaApiKeyTextValid(const std::wstring& key) {
    return !key.empty() && key.size()<=2048 && key.find_first_of(L"\r\n")==std::wstring::npos && key.find(L'\0')==std::wstring::npos;
}
inline std::wstring ReadMayaApiKeyOverride() {
    PCREDENTIALW credential=nullptr;
    if(!CredReadW(MayaApiKeyCredentialName(),CRED_TYPE_GENERIC,0,&credential)) return {};
    std::wstring key;
    if(credential->CredentialBlob && credential->CredentialBlobSize<=CRED_MAX_CREDENTIAL_BLOB_SIZE &&
       credential->CredentialBlobSize % sizeof(wchar_t)==0)
        key.assign(reinterpret_cast<const wchar_t*>(credential->CredentialBlob),credential->CredentialBlobSize/sizeof(wchar_t));
    CredFree(credential);
    while(!key.empty() && key.back()==L'\0') key.pop_back();
    return key;
}
inline bool SaveMayaApiKeyOverride(const std::wstring& key) {
    if(!MayaApiKeyTextValid(key)) return false;
    CREDENTIALW credential{};
    credential.Type=CRED_TYPE_GENERIC;
    credential.TargetName=const_cast<LPWSTR>(MayaApiKeyCredentialName());
    credential.Persist=CRED_PERSIST_LOCAL_MACHINE;
    credential.UserName=const_cast<LPWSTR>(L"Maya Native Manager");
    credential.CredentialBlob=reinterpret_cast<LPBYTE>(const_cast<wchar_t*>(key.c_str()));
    credential.CredentialBlobSize=static_cast<DWORD>(key.size()*sizeof(wchar_t));
    return CredWriteW(&credential,0)!=FALSE;
}
inline bool ClearMayaApiKeyOverride() {
    if(CredDeleteW(MayaApiKeyCredentialName(),CRED_TYPE_GENERIC,0)) return true;
    return GetLastError()==ERROR_NOT_FOUND;
}
inline const wchar_t* MayaWebSearchCredentialName() { return L"MayaXS.NativeManager.TavilyApiKey"; }
inline bool MayaWebSearchApiKeyTextValid(const std::wstring& key) {
    if(key.size()<8 || key.size()>1024) return false;
    for(const auto c:key) if(c<0x21 || c>0x7e) return false;
    return true;
}
inline std::wstring ReadMayaWebSearchApiKey() {
    PCREDENTIALW credential=nullptr;
    if(!CredReadW(MayaWebSearchCredentialName(),CRED_TYPE_GENERIC,0,&credential)) return {};
    std::wstring key;
    if(credential->CredentialBlob && credential->CredentialBlobSize<=CRED_MAX_CREDENTIAL_BLOB_SIZE &&
       credential->CredentialBlobSize % sizeof(wchar_t)==0)
        key.assign(reinterpret_cast<const wchar_t*>(credential->CredentialBlob),credential->CredentialBlobSize/sizeof(wchar_t));
    CredFree(credential);
    while(!key.empty() && key.back()==L'\0') key.pop_back();
    if(!MayaWebSearchApiKeyTextValid(key)) {
        if(!key.empty()) SecureZeroMemory(key.data(),key.size()*sizeof(wchar_t));
        return {};
    }
    return key;
}
inline bool HasMayaWebSearchApiKey() {
    auto key=ReadMayaWebSearchApiKey();
    const bool present=!key.empty();
    if(!key.empty()) SecureZeroMemory(key.data(),key.size()*sizeof(wchar_t));
    return present;
}
inline bool SaveMayaWebSearchApiKey(const std::wstring& key) {
    if(!MayaWebSearchApiKeyTextValid(key) || key.size()*sizeof(wchar_t)>CRED_MAX_CREDENTIAL_BLOB_SIZE) return false;
    CREDENTIALW credential{};
    credential.Type=CRED_TYPE_GENERIC;
    credential.TargetName=const_cast<LPWSTR>(MayaWebSearchCredentialName());
    credential.Persist=CRED_PERSIST_LOCAL_MACHINE;
    credential.UserName=const_cast<LPWSTR>(L"Maya Agent Tavily Search");
    credential.CredentialBlob=reinterpret_cast<LPBYTE>(const_cast<wchar_t*>(key.c_str()));
    credential.CredentialBlobSize=static_cast<DWORD>(key.size()*sizeof(wchar_t));
    return CredWriteW(&credential,0)!=FALSE;
}
inline bool ClearMayaWebSearchApiKey() {
    if(CredDeleteW(MayaWebSearchCredentialName(),CRED_TYPE_GENERIC,0)) return true;
    return GetLastError()==ERROR_NOT_FOUND;
}
inline const wchar_t* MayaBraveSearchCredentialName() { return L"MayaXS.NativeManager.BraveSearchApiKey"; }
inline bool MayaBraveSearchApiKeyTextValid(const std::wstring& key) {
    if(key.size()<8 || key.size()>1024) return false;
    for(const auto c:key) if(c<0x21 || c>0x7e) return false;
    return true;
}
inline std::wstring ReadMayaBraveSearchApiKey() {
    PCREDENTIALW credential=nullptr;
    if(!CredReadW(MayaBraveSearchCredentialName(),CRED_TYPE_GENERIC,0,&credential)) return {};
    std::wstring key;
    if(credential->CredentialBlob && credential->CredentialBlobSize<=CRED_MAX_CREDENTIAL_BLOB_SIZE &&
       credential->CredentialBlobSize % sizeof(wchar_t)==0)
        key.assign(reinterpret_cast<const wchar_t*>(credential->CredentialBlob),credential->CredentialBlobSize/sizeof(wchar_t));
    CredFree(credential);
    while(!key.empty() && key.back()==L'\0') key.pop_back();
    if(!MayaBraveSearchApiKeyTextValid(key)) {
        if(!key.empty()) SecureZeroMemory(key.data(),key.size()*sizeof(wchar_t));
        return {};
    }
    return key;
}
inline bool HasMayaBraveSearchApiKey() {
    auto key=ReadMayaBraveSearchApiKey();
    const bool present=!key.empty();
    if(!key.empty()) SecureZeroMemory(key.data(),key.size()*sizeof(wchar_t));
    return present;
}
inline bool SaveMayaBraveSearchApiKey(const std::wstring& key) {
    if(!MayaBraveSearchApiKeyTextValid(key) || key.size()*sizeof(wchar_t)>CRED_MAX_CREDENTIAL_BLOB_SIZE) return false;
    CREDENTIALW credential{};
    credential.Type=CRED_TYPE_GENERIC;
    credential.TargetName=const_cast<LPWSTR>(MayaBraveSearchCredentialName());
    credential.Persist=CRED_PERSIST_LOCAL_MACHINE;
    credential.UserName=const_cast<LPWSTR>(L"Maya Agent Brave Search");
    credential.CredentialBlob=reinterpret_cast<LPBYTE>(const_cast<wchar_t*>(key.c_str()));
    credential.CredentialBlobSize=static_cast<DWORD>(key.size()*sizeof(wchar_t));
    return CredWriteW(&credential,0)!=FALSE;
}
inline bool ClearMayaBraveSearchApiKey() {
    if(CredDeleteW(MayaBraveSearchCredentialName(),CRED_TYPE_GENERIC,0)) return true;
    return GetLastError()==ERROR_NOT_FOUND;
}
inline bool SamePath(std::wstring a,std::wstring b);
inline bool MayaModelProfileFilename(const std::wstring& name) {
    return name.size()>=11 && name.compare(0,5,L"maya-")==0 &&
        name.compare(name.size()-5,5,L".json")==0 &&
        name.find(L".shared-settings.json")==std::wstring::npos;
}
inline std::filesystem::path ResolveMayaProfilePath(const std::filesystem::path& root,
                                                    const std::filesystem::path& profile,
                                                    const std::filesystem::path& privateRuntimeDirectory={}) {
    std::error_code error;
    const auto canonicalRoot=std::filesystem::canonical(root,error);
    if(error || !std::filesystem::is_directory(canonicalRoot,error) || error)
        throw std::runtime_error("The selected Maya folder is unavailable.");
    const auto requested=profile.is_absolute()?profile:canonicalRoot/profile;
    const auto canonicalProfile=std::filesystem::canonical(requested,error);
    if(error || !std::filesystem::is_regular_file(canonicalProfile,error) || error)
        throw std::runtime_error("Cannot read the selected Maya model profile.");
    bool allowedParent=SamePath(canonicalProfile.parent_path().wstring(),canonicalRoot.wstring());
    if(!allowedParent && !privateRuntimeDirectory.empty()) {
        error.clear();
        const auto canonicalRuntime=std::filesystem::canonical(privateRuntimeDirectory,error);
        allowedParent=!error && std::filesystem::is_directory(canonicalRuntime,error) && !error &&
            SamePath(canonicalProfile.parent_path().wstring(),canonicalRuntime.wstring());
    }
    if(!allowedParent || !MayaModelProfileFilename(canonicalProfile.filename().wstring()))
        throw std::runtime_error("Maya profiles must be maya-*.json files in the selected Maya folder or the explicitly trusted Broker runtime folder.");
    return canonicalProfile;
}
struct Configuration {
    std::wstring host=L"127.0.0.1",model=L"Maya";
    std::wstring apiKey;
    bool apiKeyOverride=false;
    bool resumable=true;
    unsigned short port=8082;
    Configuration(unsigned short localPort, std::wstring localModel) : model(std::move(localModel)), port(localPort) {}
    explicit Configuration(const std::filesystem::path& root,const std::filesystem::path& profile=L"maya-ds4.json",
                           bool readCredentialOverride=true,
                           const std::filesystem::path& privateRuntimeDirectory={}) {
        const auto config=ResolveMayaProfilePath(root,profile,privateRuntimeDirectory);
        std::ifstream file(config); if(!file) throw std::runtime_error("Cannot read the selected Maya profile.");
        Json data; file>>data;
        host=Wide(data.value("host",std::string("127.0.0.1")));
        model=Wide(data.value("model_name",std::string("Maya")));
        auto key=data.value("api_key",std::string());
        auto separator=key.find(','); if(separator!=std::string::npos) key.resize(separator);
        if(readCredentialOverride) {
            apiKey=ReadMayaApiKeyOverride();
            apiKeyOverride=!apiKey.empty();
        }
        if(apiKey.empty()) apiKey=Wide(key);
        int p=data.value("port",8082);
        if(p<1 || p>65535) throw std::runtime_error("The configured port must be between 1 and 65535.");
        port=static_cast<unsigned short>(p);
        if(host.empty() || host.size()>253 || host.find_first_not_of(L"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.:-_[]")!=std::wstring::npos)
            throw std::runtime_error("The configured host is invalid.");
    }
    std::wstring ConnectHost() const { return host==L"0.0.0.0"?L"127.0.0.1":host==L"::"?L"::1":host; }
    std::wstring Address() const { return host+L":"+std::to_wstring(port); }
};
inline bool SamePath(std::wstring a,std::wstring b) {
    auto normalize=[](std::wstring& s){ for(auto& c:s) c=c==L'/'?L'\\':static_cast<wchar_t>(towlower(c)); };
    normalize(a); normalize(b); return a==b;
}
