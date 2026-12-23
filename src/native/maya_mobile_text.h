#pragma once

#include "http.h"
#include <wincrypt.h>
#include <algorithm>
#include <cstdint>
#include <limits>
#include <string>

namespace maya_mobile
{
constexpr size_t TextPreviewBytes = 2048, TextPageBytes = 4096;

// Keep UTF-8 code points intact at every page boundary.
inline size_t TextBoundary(const std::string &text, size_t end)
{
    end = std::min(end, text.size());
    while (end && end < text.size() && (static_cast<unsigned char>(text[end]) & 0xc0) == 0x80) --end;
    return end;
}

inline Json MobileTextPreview(const std::string &text, const std::string &reasoning, bool live)
{
    Json result = {{"text", text.substr(0, TextBoundary(text, TextPreviewBytes))},
                   {"reasoning", reasoning.substr(0, TextBoundary(reasoning, TextPreviewBytes))},
                   {"text_size", text.size()}, {"reasoning_size", reasoning.size()}};
    if (live)
    {
        const auto tail = [](const std::string &value) {
            const auto head = TextBoundary(value, TextPreviewBytes);
            if (head == value.size()) return std::string();
            size_t start = std::max(head, value.size() - std::min(value.size(), TextPreviewBytes));
            while (start < value.size() && (static_cast<unsigned char>(value[start]) & 0xc0) == 0x80) ++start;
            return value.substr(start);
        };
        result["text_tail"] = tail(text);
        result["reasoning_tail"] = tail(reasoning);
    }
    return result;
}

inline std::string MobileTextDigest(const std::string &text, size_t length)
{
    if (length > text.size() || length > (std::numeric_limits<DWORD>::max)()) return {};
    BYTE hash[32]{}; DWORD size = sizeof(hash);
    if (!CryptHashCertificate(0, CALG_SHA_256, 0, reinterpret_cast<const BYTE *>(text.data()),
                              static_cast<DWORD>(length), hash, &size) || size != sizeof(hash)) return {};
    const char digits[] = "0123456789abcdef";
    std::string result; result.reserve(sizeof(hash) * 2);
    for (auto byte : hash) { result += digits[byte >> 4]; result += digits[byte & 15]; }
    return result;
}

inline bool MobileTextNumber(const Json &input, const char *key, size_t &out)
{
    if (!input.contains(key) || !input[key].is_number_integer()) return false;
    const auto &n = input[key];
    if (!n.is_number_unsigned() && n.get<int64_t>() < 0) return false;
    const auto value = n.get<uint64_t>();
    if (value > (std::numeric_limits<DWORD>::max)()) return false;
    out = static_cast<size_t>(value); return true;
}

inline Json MobileTextPage(const std::string &text, const std::string &reasoning, const Json &input)
{
    const Json invalid = {{"error", "Message changed or the text range is invalid. Reopen the message."}};
    size_t ts, rs, to, ro;
    if (!MobileTextNumber(input, "text_size", ts) || !MobileTextNumber(input, "reasoning_size", rs) ||
        !MobileTextNumber(input, "text_offset", to) || !MobileTextNumber(input, "reasoning_offset", ro) ||
        ts > text.size() || rs > reasoning.size() || to > ts || ro > rs ||
        TextBoundary(text, ts) != ts || TextBoundary(reasoning, rs) != rs ||
        TextBoundary(text, to) != to || TextBoundary(reasoning, ro) != ro) return invalid;
    const auto th = MobileTextDigest(text, ts), rh = MobileTextDigest(reasoning, rs);
    if (th.empty() || rh.empty()) return {{"error", "Could not verify the message."}};
    const auto revision = th + rh;
    const auto expected = input.value("revision", std::string());
    if ((!expected.empty() && expected != revision) || ((to || ro) && expected.empty())) return invalid;
    const auto te = TextBoundary(text, to + std::min(TextPageBytes, ts - to));
    const auto re = TextBoundary(reasoning, ro + std::min(TextPageBytes, rs - ro));
    return {{"text", text.substr(to, te - to)}, {"reasoning", reasoning.substr(ro, re - ro)},
            {"text_offset", te}, {"reasoning_offset", re}, {"revision", revision}};
}

// Offsets are UTF-8 byte positions. Each frame ends on a code point boundary.
inline Json MobileStreamDelta(const std::string &text, const std::string &reasoning,
                              const Json &input, bool finished)
{
    size_t to, ro;
    if (!MobileTextNumber(input, "text_offset", to) ||
        !MobileTextNumber(input, "reasoning_offset", ro) ||
        to > text.size() || ro > reasoning.size() ||
        TextBoundary(text, to) != to || TextBoundary(reasoning, ro) != ro)
        return {{"error", "Stream position changed. Reopen this chat."}};
    const auto te = TextBoundary(text, to + std::min(TextPageBytes, text.size() - to));
    const auto re = TextBoundary(reasoning, ro + std::min(TextPageBytes, reasoning.size() - ro));
    return {{"text", text.substr(to, te - to)}, {"reasoning", reasoning.substr(ro, re - ro)},
            {"text_offset", te}, {"reasoning_offset", re},
            {"done", finished && te == text.size() && re == reasoning.size()}};
}

inline Json MobileLatestText(const std::string &text, const std::string &reasoning)
{
    constexpr size_t limit = 65536;
    return {{"text", text.substr(0, TextBoundary(text, limit))},
            {"reasoning", reasoning.substr(0, TextBoundary(reasoning, limit))},
            {"text_size", text.size()}, {"reasoning_size", reasoning.size()}};
}
}
