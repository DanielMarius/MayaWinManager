#pragma once

#include "native/comfy_package_policy.h"
#include <windows.h>
#include <urlmon.h>
#include <wintrust.h>
#include <softpub.h>
#include <wincrypt.h>
#include <filesystem>
#include <string>
#include <vector>
#include <stdexcept>
#include <algorithm>

struct NativeComfyPackageLaunch
{
    std::filesystem::path installer;
    std::wstring publisher;
};

inline std::wstring NativeComfyLocalAppData()
{
    std::vector<wchar_t> value(32768);
    const DWORD count = GetEnvironmentVariableW(L"LOCALAPPDATA", value.data(), static_cast<DWORD>(value.size()));
    if (!count || count >= value.size())
        throw std::runtime_error("Windows did not provide a valid LOCALAPPDATA path for ComfyUI Desktop.");
    return std::wstring(value.data(), count);
}

inline std::string NativeComfyUtf8(const std::wstring &value)
{
    if (value.empty()) return {};
    const int count = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value.data(),
        static_cast<int>(value.size()), nullptr, 0, nullptr, nullptr);
    if (count <= 0) return {};
    std::string result(static_cast<size_t>(count), '\0');
    if (!WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value.data(),
        static_cast<int>(value.size()), result.data(), count, nullptr, nullptr)) return {};
    return result;
}

inline std::vector<std::wstring> NativeComfyDisplayAdapters()
{
    std::vector<std::wstring> adapters;
    for (DWORD index = 0; index < 32; ++index)
    {
        DISPLAY_DEVICEW device{sizeof(device)};
        if (!EnumDisplayDevicesW(nullptr, index, &device, 0)) break;
        if (device.DeviceString[0] && !(device.StateFlags & DISPLAY_DEVICE_MIRRORING_DRIVER))
            adapters.emplace_back(device.DeviceString);
    }
    return adapters;
}

inline NativeComfyPackageInput NativeCollectComfyPackageInput()
{
    SYSTEM_INFO system{};
    GetNativeSystemInfo(&system);
    const bool x64 = system.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_AMD64;
    using RtlGetVersionFunction = LONG (WINAPI *)(OSVERSIONINFOW *);
    const auto ntdll = GetModuleHandleW(L"ntdll.dll");
    const auto rtlGetVersion = ntdll ? reinterpret_cast<RtlGetVersionFunction>(GetProcAddress(ntdll, "RtlGetVersion")) : nullptr;
    OSVERSIONINFOW version{};
    version.dwOSVersionInfoSize = sizeof(version);
    const bool windows10OrLater = rtlGetVersion && rtlGetVersion(&version) == 0 && version.dwMajorVersion >= 10;
    const auto localAppData = NativeComfyLocalAppData();
    ULARGE_INTEGER available{}, total{}, free{};
    if (!GetDiskFreeSpaceExW(localAppData.c_str(), &available, &total, &free))
        throw std::runtime_error("Windows could not check free disk space for the ComfyUI Desktop setup.");
    return {x64, windows10OrLater, available.QuadPart, NativeComfyDisplayAdapters()};
}

inline NativeComfyPackagePreflight NativeCheckComfyPackage()
{
    return NativeEvaluateComfyPackagePreflight(NativeCollectComfyPackageInput());
}

inline std::wstring NativeComfyGuidText()
{
    GUID value{};
    if (FAILED(CoCreateGuid(&value))) throw std::runtime_error("Windows could not create a unique ComfyUI installer name.");
    wchar_t text[40]{};
    if (!StringFromGUID2(value, text, static_cast<int>(std::size(text))))
        throw std::runtime_error("Windows could not format a unique ComfyUI installer name.");
    std::wstring result(text);
    result.erase(std::remove_if(result.begin(), result.end(), [](wchar_t ch) { return ch == L'{' || ch == L'}'; }), result.end());
    return result;
}

inline bool NativeComfyPublisherMatches(const std::filesystem::path &path)
{
    DWORD encoding = 0, content = 0, format = 0;
    HCERTSTORE certificateStore = nullptr;
    HCRYPTMSG message = nullptr;
    if (!CryptQueryObject(CERT_QUERY_OBJECT_FILE, path.c_str(), CERT_QUERY_CONTENT_FLAG_PKCS7_SIGNED_EMBED,
                          CERT_QUERY_FORMAT_FLAG_BINARY, 0, &encoding, &content, &format,
                          &certificateStore, &message, nullptr))
        return false;

    bool matches = false;
    DWORD signerBytes = 0;
    if (CryptMsgGetParam(message, CMSG_SIGNER_INFO_PARAM, 0, nullptr, &signerBytes) && signerBytes)
    {
        std::vector<unsigned char> storage(signerBytes);
        if (CryptMsgGetParam(message, CMSG_SIGNER_INFO_PARAM, 0, storage.data(), &signerBytes))
        {
            const auto *signer = reinterpret_cast<const CMSG_SIGNER_INFO *>(storage.data());
            CERT_INFO info{};
            info.Issuer = signer->Issuer;
            info.SerialNumber = signer->SerialNumber;
            PCCERT_CONTEXT certificate = CertFindCertificateInStore(
                certificateStore, encoding | PKCS_7_ASN_ENCODING, 0, CERT_FIND_SUBJECT_CERT, &info, nullptr);
            if (certificate)
            {
                wchar_t commonName[256]{}, organization[256]{};
                const DWORD commonCount = CertGetNameStringW(certificate, CERT_NAME_ATTR_TYPE, 0,
                    const_cast<LPSTR>(szOID_COMMON_NAME), commonName, static_cast<DWORD>(std::size(commonName)));
                const DWORD organizationCount = CertGetNameStringW(certificate, CERT_NAME_ATTR_TYPE, 0,
                    const_cast<LPSTR>(szOID_ORGANIZATION_NAME), organization, static_cast<DWORD>(std::size(organization)));
                matches = commonCount > 1 && organizationCount > 1 &&
                    std::wstring(commonName) == L"Drip Artificial Inc" &&
                    std::wstring(organization) == L"Drip Artificial Inc";
                CertFreeCertificateContext(certificate);
            }
        }
    }
    if (message) CryptMsgClose(message);
    if (certificateStore) CertCloseStore(certificateStore, 0);
    return matches;
}

inline bool NativeComfyAuthenticodeValid(const std::filesystem::path &path)
{
    WINTRUST_FILE_INFO fileInfo{};
    fileInfo.cbStruct = sizeof(fileInfo);
    fileInfo.pcwszFilePath = path.c_str();
    WINTRUST_DATA data{};
    data.cbStruct = sizeof(data);
    data.dwUIChoice = WTD_UI_NONE;
    data.fdwRevocationChecks = WTD_REVOKE_WHOLECHAIN;
    data.dwUnionChoice = WTD_CHOICE_FILE;
    data.pFile = &fileInfo;
    data.dwStateAction = WTD_STATEACTION_VERIFY;
    data.dwProvFlags = WTD_SAFER_FLAG;
    GUID policy = WINTRUST_ACTION_GENERIC_VERIFY_V2;
    const LONG verified = WinVerifyTrust(nullptr, &policy, &data);
    data.dwStateAction = WTD_STATEACTION_CLOSE;
    WinVerifyTrust(nullptr, &policy, &data);
    return verified == ERROR_SUCCESS;
}

inline NativeComfyPackageLaunch NativeDownloadAndLaunchComfyDesktop()
{
    const auto preflight = NativeCheckComfyPackage();
    if (!preflight.ready)
    {
        const auto blocker = NativeComfyUtf8(preflight.blocker);
        throw std::runtime_error("ComfyUI Desktop preflight failed. " +
            (blocker.empty() ? std::string("No supported GPU or required disk space was detected.") : blocker));
    }

    const auto staging = std::filesystem::path(NativeComfyLocalAppData()) /
        L"MayaXS" / L"WinManager" / L"InstallStaging";
    std::error_code error;
    std::filesystem::create_directories(staging, error);
    if (error) throw std::runtime_error("Cannot create the per-user ComfyUI installer staging folder: " + error.message());
    const auto token = NativeComfyGuidText();
    const auto partial = staging / (L"ComfyDesktopSetup-" + token + L".download");
    const auto installer = staging / (L"ComfyDesktopSetup-" + token + L".exe");

    const HRESULT downloaded = URLDownloadToFileW(nullptr, L"https://download.comfy.org/windows/nsis/x64",
                                                   partial.c_str(), 0, nullptr);
    if (FAILED(downloaded))
        throw std::runtime_error("The official ComfyUI Desktop download failed (HRESULT " +
            std::to_string(static_cast<unsigned long>(downloaded)) + "). The partial file was kept for diagnosis.");

    const auto bytes = std::filesystem::file_size(partial, error);
    if (error || bytes < 10ULL * 1024ULL * 1024ULL || bytes > 1024ULL * 1024ULL * 1024ULL)
        throw std::runtime_error("The ComfyUI Desktop download has an unexpected size; it was not opened. The downloaded file was kept.");
    if (!NativeComfyAuthenticodeValid(partial))
        throw std::runtime_error("Windows could not validate the ComfyUI Desktop installer signature; it was not opened. The downloaded file was kept.");
    if (!NativeComfyPublisherMatches(partial))
        throw std::runtime_error("The ComfyUI Desktop setup signer is not the expected Drip Artificial Inc publisher; it was not opened. The downloaded file was kept.");
    if (!MoveFileExW(partial.c_str(), installer.c_str(), MOVEFILE_WRITE_THROUGH))
        throw std::runtime_error("Windows could not stage the verified ComfyUI Desktop installer: " +
            std::to_string(GetLastError()) + ". The downloaded file was kept.");

    SHELLEXECUTEINFOW execute{sizeof(execute)};
    execute.fMask = SEE_MASK_NOCLOSEPROCESS;
    execute.lpVerb = L"open";
    execute.lpFile = installer.c_str();
    execute.nShow = SW_SHOWNORMAL;
    if (!ShellExecuteExW(&execute) || !execute.hProcess)
        throw std::runtime_error("The signed ComfyUI Desktop installer is ready, but Windows could not open it. It is saved at: " +
            installer.string());
    CloseHandle(execute.hProcess);
    return {installer, L"Drip Artificial Inc"};
}
