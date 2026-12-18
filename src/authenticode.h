#pragma once

#include <windows.h>
#include <wintrust.h>
#include <softpub.h>
#include <wincrypt.h>
#include <filesystem>

inline bool MayaAuthenticodeSignerIsLocallyInstalled(const WINTRUST_DATA &data)
{
    auto *provider = WTHelperProvDataFromStateData(data.hWVTStateData);
    if (!provider) return false;
    auto *signer = WTHelperGetProvSignerFromChain(provider, 0, FALSE, 0);
    if (!signer || !signer->csCertChain || !signer->pasCertChain || !signer->pasCertChain[0].pCert)
        return false;

    const PCCERT_CONTEXT signedCertificate = signer->pasCertChain[0].pCert;
    HCERTSTORE personalStore = CertOpenStore(CERT_STORE_PROV_SYSTEM_W, 0, 0,
        CERT_SYSTEM_STORE_CURRENT_USER | CERT_STORE_READONLY_FLAG, L"MY");
    if (!personalStore) return false;

    PCCERT_CONTEXT localCertificate = CertFindCertificateInStore(personalStore,
        X509_ASN_ENCODING | PKCS_7_ASN_ENCODING, 0, CERT_FIND_SUBJECT_CERT,
        signedCertificate->pCertInfo, nullptr);
    bool locallyInstalled = false;
    if (localCertificate)
    {
        DWORD propertyBytes = 0;
        locallyInstalled = CertGetCertificateContextProperty(localCertificate,
            CERT_KEY_PROV_INFO_PROP_ID, nullptr, &propertyBytes) != FALSE && propertyBytes != 0;
        CertFreeCertificateContext(localCertificate);
    }
    CertCloseStore(personalStore, 0);
    return locallyInstalled;
}

inline bool MayaAuthenticodeValid(const std::filesystem::path &path)
{
    if (path.empty()) return false;
    WINTRUST_FILE_INFO file{};
    file.cbStruct = sizeof(file);
    file.pcwszFilePath = path.c_str();
    WINTRUST_DATA data{};
    data.cbStruct = sizeof(data);
    data.dwUIChoice = WTD_UI_NONE;
    data.fdwRevocationChecks = WTD_REVOKE_NONE;
    data.dwUnionChoice = WTD_CHOICE_FILE;
    data.pFile = &file;
    data.dwStateAction = WTD_STATEACTION_VERIFY;
    data.dwProvFlags = WTD_CACHE_ONLY_URL_RETRIEVAL;
    GUID policy = WINTRUST_ACTION_GENERIC_VERIFY_V2;
    const LONG status = WinVerifyTrust(nullptr, &policy, &data);
    const bool locallySigned = status == ERROR_SUCCESS && MayaAuthenticodeSignerIsLocallyInstalled(data);
    data.dwStateAction = WTD_STATEACTION_CLOSE;
    WinVerifyTrust(nullptr, &policy, &data);
    return status == ERROR_SUCCESS && locallySigned;
}
