#pragma once

#include "base64.h"
#include "broker_config.h"
#include "broker_paths.h"
#include <algorithm>

namespace maya_broker {

inline constexpr uint64_t BrokerMcpInlineImageLimit = 12ull * 1024 * 1024;

class BrokerGalleryImageHandle {
public:
    explicit BrokerGalleryImageHandle(HANDLE value) noexcept : value_(value) {}
    ~BrokerGalleryImageHandle() { if (value_ != INVALID_HANDLE_VALUE) CloseHandle(value_); }
    BrokerGalleryImageHandle(const BrokerGalleryImageHandle&) = delete;
    BrokerGalleryImageHandle& operator=(const BrokerGalleryImageHandle&) = delete;
    HANDLE Get() const noexcept { return value_; }
private:
    HANDLE value_;
};

class BrokerWipeImageBytes {
public:
    explicit BrokerWipeImageBytes(std::string& bytes) noexcept : bytes_(bytes) {}
    ~BrokerWipeImageBytes() {
        if (!bytes_.empty()) SecureZeroMemory(bytes_.data(), bytes_.size());
    }
    BrokerWipeImageBytes(const BrokerWipeImageBytes&) = delete;
    BrokerWipeImageBytes& operator=(const BrokerWipeImageBytes&) = delete;
private:
    std::string& bytes_;
};

inline std::string BrokerInlineGalleryImageBase64(const broker_fs::path& dataRoot,
                                                   const std::wstring& filename,
                                                   uint64_t expectedSize) {
    if (!expectedSize || expectedSize > BrokerMcpInlineImageLimit) return {};
    const auto path = BrokerExistingGalleryFile(dataRoot, filename);
    if (path.empty()) return {};

    BrokerGalleryImageHandle file(CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
        OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT | FILE_FLAG_SEQUENTIAL_SCAN, nullptr));
    if (file.Get() == INVALID_HANDLE_VALUE) return {};

    FILE_ATTRIBUTE_TAG_INFO tags{};
    BY_HANDLE_FILE_INFORMATION info{};
    if (!GetFileInformationByHandleEx(file.Get(), FileAttributeTagInfo, &tags, sizeof(tags)) ||
        (tags.FileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) ||
        !GetFileInformationByHandle(file.Get(), &info)) return {};
    const auto actualSize = (static_cast<uint64_t>(info.nFileSizeHigh) << 32) | info.nFileSizeLow;
    if (actualSize != expectedSize) return {};

    std::string bytes(static_cast<size_t>(expectedSize), '\0');
    BrokerWipeImageBytes wipeBytes(bytes);
    size_t offset = 0;
    while (offset < bytes.size()) {
        const auto remaining = bytes.size() - offset;
        const DWORD requested = static_cast<DWORD>(std::min<size_t>(remaining, MAXDWORD));
        DWORD received = 0;
        if (!ReadFile(file.Get(), bytes.data() + offset, requested, &received, nullptr) || !received) return {};
        offset += received;
    }

    try { return BrokerBase64Encode(reinterpret_cast<const BYTE*>(bytes.data()), bytes.size()); }
    catch (...) { return {}; }
}

inline bool BrokerValidResourceHost(const std::string& host) noexcept {
    return !host.empty() && host.size() <= 255 &&
        host.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-:[]_") == std::string::npos;
}

inline std::string BrokerArtifactUri(const std::string& id, const std::string& host, unsigned short port) {
    if (!BrokerValidResourceHost(host))
        return "http://127.0.0.1:" + std::to_string(port) + "/broker/artifacts/" + id;
    return "http://" + host + "/broker/artifacts/" + id;
}

inline Json BrokerMediaToolResult(const Json& id, const Json& artifact, const broker_fs::path& dataRoot,
                                  const std::string& hostHeader, unsigned short port,
                                  const std::string& visionReview) {
    const auto artifactId = artifact.value("id", std::string());
    const auto mime = artifact.value("mime_type", std::string());
    const auto name = artifact.value("file", std::string());
    const auto encodedImage = mime.rfind("image/", 0) == 0
        ? BrokerInlineGalleryImageBase64(dataRoot, Wide(name), artifact.value("size_bytes", uint64_t(0)))
        : std::string();

    std::string summary = "Media artifact created: " + name +
        " (" + std::to_string(artifact.value("size_bytes", uint64_t(0))) + " bytes). " +
        "The artifact is saved in Maya Win-Manager's Broker gallery.";
    if (!visionReview.empty()) summary += "\n" + visionReview;
    if (mime.rfind("image/", 0) == 0 && encodedImage.empty())
        summary += " The image was not attached inline because it is unavailable, unsafe, mismatched, or exceeds the 12 MiB inline limit.";

    Json content = Json::array({Json{{"type", "text"}, {"text", std::move(summary)}}});
    if (!encodedImage.empty())
        content.push_back(Json{{"type", "image"}, {"mimeType", mime}, {"data", encodedImage}});
    content.push_back(Json{{"type", "resource_link"},
        {"uri", BrokerArtifactUri(artifactId, hostHeader, port)}, {"name", name}, {"mimeType", mime}});
    return Json{{"jsonrpc", "2.0"}, {"id", id},
        {"result", Json{{"content", std::move(content)}, {"structuredContent", artifact}}}};
}

} // namespace maya_broker
