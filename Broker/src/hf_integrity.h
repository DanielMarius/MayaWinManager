#pragma once

#include <windows.h>
#include <wincrypt.h>
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <filesystem>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace maya_broker {

struct HubFileIntegrity {
    std::string algorithm = "size-only";
    std::string expected;
};

inline std::string LowerHubHex(std::string_view value) {
    std::string result(value);
    std::transform(result.begin(), result.end(), result.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return result;
}

inline bool IsHubHex(std::string_view value) noexcept {
    return std::all_of(value.begin(), value.end(), [](unsigned char c) {
        return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
    });
}

inline bool IsHubLfsOidRedacted(std::string_view oid) noexcept {
    return oid.size() == 64 && std::all_of(oid.begin(), oid.end(), [](char c) { return c == '*'; });
}

inline std::string NormalizeHubLfsSha256Oid(std::string_view oid) {
    constexpr std::string_view prefix = "sha256:";
    if (oid.rfind(prefix, 0) == 0) oid.remove_prefix(prefix.size());
    if (oid.size() != 64 || !IsHubHex(oid))
        throw std::runtime_error("Hugging Face returned an invalid LFS SHA-256 object ID.");
    return LowerHubHex(oid);
}

inline HubFileIntegrity SelectHubFileIntegrity(bool isLfs, bool hasSha256,
                                               std::string_view lfsSha256,
                                               std::string_view gitObjectId) {
    if (hasSha256) {
        if (lfsSha256.size() != 64 || !IsHubHex(lfsSha256))
            throw std::runtime_error("Hugging Face returned an invalid LFS SHA-256 digest.");
        return {"sha256", LowerHubHex(lfsSha256)};
    }
    // An LFS tree OID identifies the pointer blob, not the downloaded model bytes.
    if (isLfs || gitObjectId.empty()) return {};
    if ((gitObjectId.size() != 40 && gitObjectId.size() != 64) || !IsHubHex(gitObjectId))
        throw std::runtime_error("Hugging Face returned an invalid Git blob object ID.");
    return {gitObjectId.size() == 40 ? "git-sha1" : "git-sha256", LowerHubHex(gitObjectId)};
}

template <typename JsonValue>
inline uint64_t HubMetadataFileSize(const JsonValue& value) {
    if (value.is_number_unsigned()) return value.template get<uint64_t>();
    if (value.is_number_integer()) {
        const auto signedSize = value.template get<int64_t>();
        if (signedSize >= 0) return static_cast<uint64_t>(signedSize);
    }
    throw std::runtime_error("Hugging Face returned malformed LFS file size metadata.");
}

inline bool HubContentRangeMatches(std::wstring_view value, uint64_t expectedStart,
                                   uint64_t expectedSize) noexcept {
    constexpr std::wstring_view prefix = L"bytes ";
    if (expectedSize == 0 || expectedStart >= expectedSize ||
        value.size() <= prefix.size() || value.substr(0, prefix.size()) != prefix) return false;
    const auto dash = value.find(L'-', prefix.size());
    const auto slash = dash == std::wstring_view::npos ? std::wstring_view::npos : value.find(L'/', dash + 1);
    if (dash == std::wstring_view::npos || slash == std::wstring_view::npos ||
        dash == prefix.size() || slash <= dash + 1 || slash + 1 >= value.size()) return false;
    const auto parseNumber = [](std::wstring_view text, uint64_t& number) noexcept {
        if (text.empty()) return false;
        number = 0;
        for (const wchar_t c : text) {
            if (c < L'0' || c > L'9') return false;
            const auto digit = static_cast<uint64_t>(c - L'0');
            if (number > ((std::numeric_limits<uint64_t>::max)() - digit) / 10) return false;
            number = number * 10 + digit;
        }
        return true;
    };
    uint64_t start = 0, end = 0, total = 0;
    if (!parseNumber(value.substr(prefix.size(), dash - prefix.size()), start) ||
        !parseNumber(value.substr(dash + 1, slash - dash - 1), end) ||
        !parseNumber(value.substr(slash + 1), total)) return false;
    return start == expectedStart && end >= start && end < total && total == expectedSize;
}

class HubCryptoHash {
public:
    explicit HubCryptoHash(ALG_ID algorithm) {
        if (!CryptAcquireContextW(&provider_, nullptr, nullptr, PROV_RSA_AES, CRYPT_VERIFYCONTEXT))
            throw std::runtime_error("Windows could not initialize the Hub file hash.");
        if (!CryptCreateHash(provider_, algorithm, 0, 0, &hash_)) {
            CryptReleaseContext(provider_, 0);
            provider_ = 0;
            throw std::runtime_error("Windows could not create the Hub file hash.");
        }
    }

    HubCryptoHash(const HubCryptoHash&) = delete;
    HubCryptoHash& operator=(const HubCryptoHash&) = delete;
    ~HubCryptoHash() {
        if (hash_) CryptDestroyHash(hash_);
        if (provider_) CryptReleaseContext(provider_, 0);
    }

    void Update(std::string_view bytes) {
        size_t offset = 0;
        while (offset < bytes.size()) {
            const DWORD count = static_cast<DWORD>((std::min)(bytes.size() - offset,
                static_cast<size_t>((std::numeric_limits<DWORD>::max)())));
            if (!CryptHashData(hash_, reinterpret_cast<const BYTE*>(bytes.data() + offset), count, 0))
                throw std::runtime_error("Windows could not update the Hub file hash.");
            offset += count;
        }
    }

    std::string Finish() {
        BYTE digest[32]{};
        DWORD count = sizeof(digest);
        if (!CryptGetHashParam(hash_, HP_HASHVAL, digest, &count, 0) || count == 0 || count > sizeof(digest)) {
            SecureZeroMemory(digest, sizeof(digest));
            throw std::runtime_error("Windows could not finish the Hub file hash.");
        }
        static constexpr char hex[] = "0123456789abcdef";
        std::string result;
        result.reserve(count * 2);
        for (DWORD i = 0; i < count; ++i) {
            result.push_back(hex[digest[i] >> 4]);
            result.push_back(hex[digest[i] & 15]);
        }
        SecureZeroMemory(digest, sizeof(digest));
        return result;
    }

private:
    HCRYPTPROV provider_ = 0;
    HCRYPTHASH hash_ = 0;
};

inline std::string HubGitBlobHeader(uint64_t size) {
    auto header = std::string("blob ") + std::to_string(size);
    header.push_back('\0');
    return header;
}

inline std::string HashHubFile(const std::filesystem::path& path, ALG_ID algorithm,
                               std::string_view prefix = {}) {
    HubCryptoHash hash(algorithm);
    hash.Update(prefix);
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                              FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        throw std::runtime_error("The Broker could not read the selected asset for verification.");
    std::vector<BYTE> buffer(256 * 1024);
    DWORD count = 0;
    try {
        while (true) {
            if (!ReadFile(file, buffer.data(), static_cast<DWORD>(buffer.size()), &count, nullptr))
                throw std::runtime_error("Windows could not read the selected asset for verification.");
            if (!count) break;
            hash.Update(std::string_view(reinterpret_cast<const char*>(buffer.data()), count));
        }
    } catch (...) {
        CloseHandle(file);
        throw;
    }
    CloseHandle(file);
    return hash.Finish();
}

inline bool HubFileMatches(const std::filesystem::path& path, uint64_t size,
                           const HubFileIntegrity& integrity) {
    if (std::filesystem::file_size(path) != size) return false;
    if (integrity.algorithm == "size-only") return true;
    if (integrity.algorithm == "sha256") return HashHubFile(path, CALG_SHA_256) == integrity.expected;
    if (integrity.algorithm == "git-sha1")
        return HashHubFile(path, CALG_SHA1, HubGitBlobHeader(size)) == integrity.expected;
    if (integrity.algorithm == "git-sha256")
        return HashHubFile(path, CALG_SHA_256, HubGitBlobHeader(size)) == integrity.expected;
    throw std::runtime_error("The selected Hub file has an unsupported integrity algorithm.");
}

} // namespace maya_broker
