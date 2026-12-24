#pragma once
#include <windows.h>
#include <wincrypt.h>
#include <algorithm>
#include <list>
#include <mutex>
#include <string>
#include <limits>

// Bounded, process-local LRU. Values are copied so callers cannot mutate a cached entry.
template<class T> class MayaAttachmentCache {
    struct Entry { std::string key; T value; size_t bytes; };
    std::list<Entry> entries;
    std::mutex mutex;
    size_t used = 0;
    static constexpr size_t limit = 64ULL << 20;
public:
    bool Find(const std::string &key, T &value) {
        if (key.empty()) return false;
        std::lock_guard<std::mutex> lock(mutex);
        auto it = std::find_if(entries.begin(), entries.end(), [&](const Entry &e) { return e.key == key; });
        if (it == entries.end()) return false;
        value = it->value;
        entries.splice(entries.begin(), entries, it);
        return true;
    }
    void Store(const std::string &key, const T &value, size_t bytes) {
        if (key.empty() || bytes > limit || key.size() > limit - bytes) return;
        bytes += key.size();
        std::lock_guard<std::mutex> lock(mutex);
        auto old = std::find_if(entries.begin(), entries.end(), [&](const Entry &e) { return e.key == key; });
        if (old != entries.end()) { used -= old->bytes; entries.erase(old); }
        while (!entries.empty() && (entries.size() >= 64 || used > limit - bytes)) {
            used -= entries.back().bytes;
            entries.pop_back();
        }
        entries.push_front({key, value, bytes});
        used += bytes;
    }
};

inline std::string MayaAttachmentHash(const std::string &bytes) {
    if (bytes.size() > (std::numeric_limits<DWORD>::max)()) return {};
    BYTE hash[32]; DWORD n = sizeof(hash);
    if (!CryptHashCertificate2(L"SHA256", 0, nullptr, reinterpret_cast<const BYTE *>(bytes.data()),
                               static_cast<DWORD>(bytes.size()), hash, &n) || n != sizeof(hash)) return {};
    static constexpr char hex[] = "0123456789abcdef";
    std::string out;
    out.reserve(64);
    for (BYTE b : hash) { out += hex[b >> 4]; out += hex[b & 15]; }
    return out;
}

