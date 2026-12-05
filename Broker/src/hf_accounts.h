#pragma once

#include <windows.h>
#include <wincred.h>
#include <algorithm>
#include <iterator>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include "hf_account_policy.h"

namespace maya_broker {

inline constexpr wchar_t HfCredentialPrefix[] = L"MayaXS.WinManager.Broker.HF.";

struct HfAccount {
    std::wstring id;
    std::wstring label;
};

class SecretText {
public:
    SecretText() = default;
    explicit SecretText(std::wstring value) : value_(std::move(value)) { Wipe(value); }
    SecretText(const SecretText&) = delete;
    SecretText& operator=(const SecretText&) = delete;
    SecretText(SecretText&& other) noexcept : value_(std::move(other.value_)) { other.Clear(); }
    SecretText& operator=(SecretText&& other) noexcept {
        if (this != &other) { Clear(); value_ = std::move(other.value_); other.Clear(); }
        return *this;
    }
    ~SecretText() { Clear(); }

    const std::wstring& Get() const noexcept { return value_; }
    bool Empty() const noexcept { return value_.empty(); }
    void Reserve(size_t capacity) { value_.reserve(capacity); }
    void Append(std::wstring_view value) {
        if (!value.empty()) value_.append(value.data(), value.size());
    }
    void Clear() noexcept {
        Wipe(value_);
    }

private:
    static void Wipe(std::wstring& value) noexcept {
        if (!value.empty()) SecureZeroMemory(value.data(), value.size() * sizeof(wchar_t));
        value.clear();
    }

    std::wstring value_;
};

// Hugging Face tokens live only in the signed-in user's Windows Credential
// Manager. Account aliases/labels are stored as credential metadata, so this
// component creates no token-bearing config files or repository artifacts.
class HfAccountStore {
public:
    std::vector<HfAccount> List() const {
        PCREDENTIALW* entries = nullptr;
        DWORD count = 0;
        if (!CredEnumerateW(L"MayaXS.WinManager.Broker.HF.*", 0, &count, &entries)) {
            const DWORD error = GetLastError();
            if (error == ERROR_NOT_FOUND) return {{HfPublicAccountId, HfPublicAccountLabel}};
            throw std::runtime_error("Windows Credential Manager could not list Hugging Face accounts.");
        }
        std::vector<HfAccount> result;
        try {
            for (DWORD i = 0; i < count; ++i) {
                const auto* credential = entries[i];
                if (!credential || !credential->TargetName) continue;
                const std::wstring target(credential->TargetName);
                if (target.compare(0, std::size(HfCredentialPrefix) - 1, HfCredentialPrefix) != 0) continue;
                const auto id = target.substr(std::size(HfCredentialPrefix) - 1);
                if (!ValidId(id)) continue;
                result.push_back({id, credential->UserName ? credential->UserName : id});
            }
        } catch (...) {
            WipeAndFree(entries, count);
            throw;
        }
        WipeAndFree(entries, count);
        result.push_back({HfPublicAccountId, HfPublicAccountLabel});
        std::sort(result.begin(), result.end(), [](const auto& a, const auto& b) { return a.id < b.id; });
        return result;
    }

    void Save(const std::wstring& id, const std::wstring& label, SecretText token) const {
        Validate(id, label, token.Get());
        const auto target = Target(id);
        CREDENTIALW credential{};
        credential.Type = CRED_TYPE_GENERIC;
        credential.TargetName = const_cast<LPWSTR>(target.c_str());
        credential.Persist = CRED_PERSIST_LOCAL_MACHINE;
        credential.UserName = const_cast<LPWSTR>(label.c_str());
        credential.CredentialBlob = reinterpret_cast<LPBYTE>(const_cast<wchar_t*>(token.Get().c_str()));
        credential.CredentialBlobSize = static_cast<DWORD>(token.Get().size() * sizeof(wchar_t));
        if (!CredWriteW(&credential, 0))
            throw std::runtime_error("Windows Credential Manager could not save the Hugging Face token.");
    }

    void Delete(const std::wstring& id) const {
        const auto target = Target(id);
        if (!CredDeleteW(target.c_str(), CRED_TYPE_GENERIC, 0) && GetLastError() != ERROR_NOT_FOUND)
            throw std::runtime_error("Windows Credential Manager could not remove the Hugging Face account.");
    }

    SecretText Read(const std::wstring& id) const {
        if (id == HfPublicAccountId) return SecretText{};
        if (!ValidId(id)) throw std::runtime_error("Invalid Hugging Face account alias.");
        PCREDENTIALW credential = nullptr;
        const auto target = Target(id);
        if (!CredReadW(target.c_str(), CRED_TYPE_GENERIC, 0, &credential))
            throw std::runtime_error("The selected Hugging Face token is unavailable in Windows Credential Manager.");
        std::wstring value;
        try {
            if (credential->CredentialBlob && credential->CredentialBlobSize > 0 &&
                credential->CredentialBlobSize <= CRED_MAX_CREDENTIAL_BLOB_SIZE &&
                credential->CredentialBlobSize % sizeof(wchar_t) == 0) {
                value.assign(reinterpret_cast<const wchar_t*>(credential->CredentialBlob),
                             credential->CredentialBlobSize / sizeof(wchar_t));
            }
        } catch (...) {
            WipeAndFree(credential);
            Wipe(value);
            throw;
        }
        WipeAndFree(credential);
        if (!ValidToken(value)) {
            Wipe(value);
            throw std::runtime_error("The selected Hugging Face credential is empty or malformed.");
        }
        return SecretText(std::move(value));
    }

private:
    static bool ValidId(const std::wstring& id) noexcept {
        return IsValidHfAccountAlias(id);
    }

    static void Validate(const std::wstring& id, const std::wstring& label, const std::wstring& token) {
        if (!ValidId(id)) throw std::runtime_error("Account alias must use 1-48 letters, numbers, hyphens or underscores.");
        if (label.empty() || label.size() > 128 ||
            std::any_of(label.begin(), label.end(), [](wchar_t c) { return c < 0x20 || c == 0x7f; }))
            throw std::runtime_error("Hugging Face account label must be 1-128 characters on one line.");
        if (token.size() * sizeof(wchar_t) > CRED_MAX_CREDENTIAL_BLOB_SIZE || !ValidToken(token))
            throw std::runtime_error("Hugging Face token must contain visible ASCII characters only.");
    }

    static bool ValidToken(const std::wstring& token) noexcept {
        return !token.empty() &&
            std::none_of(token.begin(), token.end(), [](wchar_t c) { return c < 0x21 || c > 0x7e; });
    }

    static void Wipe(std::wstring& value) noexcept {
        if (!value.empty()) SecureZeroMemory(value.data(), value.size() * sizeof(wchar_t));
        value.clear();
    }

    static std::wstring Target(const std::wstring& id) {
        if (!ValidId(id)) throw std::runtime_error("Invalid Hugging Face account alias.");
        return std::wstring(HfCredentialPrefix) + id;
    }

    static void WipeAndFree(PCREDENTIALW credential) noexcept {
        if (credential && credential->CredentialBlob && credential->CredentialBlobSize)
            SecureZeroMemory(credential->CredentialBlob, credential->CredentialBlobSize);
        if (credential) CredFree(credential);
    }

    static void WipeAndFree(PCREDENTIALW* entries, DWORD count) noexcept {
        if (!entries) return;
        for (DWORD i = 0; i < count; ++i)
            if (entries[i] && entries[i]->CredentialBlob && entries[i]->CredentialBlobSize)
                SecureZeroMemory(entries[i]->CredentialBlob, entries[i]->CredentialBlobSize);
        CredFree(entries);
    }
};

} // namespace maya_broker
