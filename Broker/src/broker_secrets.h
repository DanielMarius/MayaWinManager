#pragma once

#include "hf_accounts.h"
#include <bcrypt.h>
#include <wincred.h>
#include <array>

namespace maya_broker {

inline constexpr wchar_t BrokerAccessCredential[] = L"MayaXS.WinManager.Broker.AccessKey";

class BrokerAccessKeyStore {
public:
    SecretText Ensure() const {
        PCREDENTIALW credential = nullptr;
        if (CredReadW(BrokerAccessCredential, CRED_TYPE_GENERIC, 0, &credential)) {
            std::wstring value;
            try {
                if (credential->CredentialBlob && credential->CredentialBlobSize &&
                    credential->CredentialBlobSize <= CRED_MAX_CREDENTIAL_BLOB_SIZE &&
                    credential->CredentialBlobSize % sizeof(wchar_t) == 0) {
                    value.assign(reinterpret_cast<const wchar_t*>(credential->CredentialBlob),
                                 credential->CredentialBlobSize / sizeof(wchar_t));
                }
            } catch (...) {
                Wipe(credential);
                SecureZeroMemory(value.data(), value.size() * sizeof(wchar_t));
                throw;
            }
            Wipe(credential);
            if (Valid(value)) return SecretText(std::move(value));
            SecureZeroMemory(value.data(), value.size() * sizeof(wchar_t));
            throw std::runtime_error("The saved Broker access key is malformed. It was not replaced.");
        }
        if (GetLastError() != ERROR_NOT_FOUND)
            throw std::runtime_error("Windows Credential Manager could not read the Broker access key.");

        std::array<unsigned char, 32> random{};
        struct WipeRandom {
            std::array<unsigned char, 32>& value;
            ~WipeRandom() noexcept { SecureZeroMemory(value.data(), value.size()); }
        } wipeRandom{random};
        if (BCryptGenRandom(nullptr, random.data(), static_cast<ULONG>(random.size()),
                            BCRYPT_USE_SYSTEM_PREFERRED_RNG) < 0)
            throw std::runtime_error("Windows could not create a random Broker access key.");
        static constexpr wchar_t hex[] = L"0123456789abcdef";
        std::wstring value = L"maya_broker_";
        struct WipeValue {
            std::wstring& value;
            ~WipeValue() noexcept {
                if (!value.empty()) SecureZeroMemory(value.data(), value.size() * sizeof(wchar_t));
            }
        } wipeValue{value};
        value.reserve(12 + random.size() * 2);
        for (const auto byte : random) {
            value.push_back(hex[byte >> 4]);
            value.push_back(hex[byte & 15]);
        }
        Save(value);
        return SecretText(std::move(value));
    }

    bool MatchesAuthorization(std::string_view header) const {
        constexpr std::string_view prefix = "Bearer ";
        if (header.size() != prefix.size() + 76) return false;
        for (size_t i = 0; i < prefix.size(); ++i) {
            const auto c = static_cast<unsigned char>(header[i]);
            if (static_cast<char>(std::tolower(c)) != static_cast<char>(std::tolower(static_cast<unsigned char>(prefix[i]))))
                return false;
        }
        auto expected = Ensure();
        const auto& secret = expected.Get();
        if (secret.size() != 76) return false;
        unsigned char diff = 0;
        for (size_t i = 0; i < secret.size(); ++i) {
            diff |= static_cast<unsigned char>(secret[i]) ^ static_cast<unsigned char>(header[prefix.size() + i]);
        }
        return diff == 0;
    }

    bool CopyForUserAction(std::wstring& out) const {
        auto key = Ensure();
        out = key.Get();
        return !out.empty();
    }

private:
    static bool Valid(const std::wstring& value) noexcept {
        if (value.size() != 76 || value.rfind(L"maya_broker_", 0) != 0) return false;
        return std::all_of(value.begin() + 12, value.end(), [](wchar_t c) {
            return (c >= L'0' && c <= L'9') || (c >= L'a' && c <= L'f');
        });
    }

    static void Save(const std::wstring& value) {
        CREDENTIALW credential{};
        credential.Type = CRED_TYPE_GENERIC;
        credential.TargetName = const_cast<LPWSTR>(BrokerAccessCredential);
        credential.Persist = CRED_PERSIST_LOCAL_MACHINE;
        credential.UserName = const_cast<LPWSTR>(L"Maya Win-Manager Broker");
        credential.CredentialBlob = reinterpret_cast<LPBYTE>(const_cast<wchar_t*>(value.data()));
        credential.CredentialBlobSize = static_cast<DWORD>(value.size() * sizeof(wchar_t));
        if (!CredWriteW(&credential, 0))
            throw std::runtime_error("Windows Credential Manager could not save the Broker access key.");
    }

    static void Wipe(PCREDENTIALW credential) noexcept {
        if (credential && credential->CredentialBlob && credential->CredentialBlobSize)
            SecureZeroMemory(credential->CredentialBlob, credential->CredentialBlobSize);
        if (credential) CredFree(credential);
    }
};

} // namespace maya_broker
