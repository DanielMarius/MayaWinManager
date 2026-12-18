#pragma once

#include <windows.h>
#include <wincrypt.h>
#include <stdexcept>
#include <string>

namespace maya_broker {

inline std::string BrokerBase64Encode(const BYTE* bytes, size_t size) {
    if (!bytes || !size || size > static_cast<size_t>(MAXDWORD))
        throw std::runtime_error("The binary payload size is invalid for Base64 encoding.");
    constexpr DWORD flags = CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF;
    DWORD capacity = 0;
    if (!CryptBinaryToStringA(bytes, static_cast<DWORD>(size), flags, nullptr, &capacity) || !capacity)
        throw std::runtime_error("Windows could not determine the Base64 output size.");

    std::string encoded(capacity, '\0');
    DWORD written = capacity;
    if (!CryptBinaryToStringA(bytes, static_cast<DWORD>(size), flags, encoded.data(), &written) ||
        !written || written > encoded.size()) {
        if (!encoded.empty()) SecureZeroMemory(encoded.data(), encoded.size());
        throw std::runtime_error("Windows could not encode the binary payload as Base64.");
    }
    encoded.resize(written);
    if (!encoded.empty() && encoded.back() == '\0') encoded.pop_back();
    return encoded;
}

} // namespace maya_broker
