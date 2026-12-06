#pragma once

#include "broker_paths.h"
#include "../../src/config.h"
#include <wincrypt.h>
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <iterator>
#include <sstream>
#include <vector>

namespace maya_broker {

class MediaArtifactStore {
public:
    explicit MediaArtifactStore(std::filesystem::path galleryRoot)
        : root_(std::move(galleryRoot)), brokerRoot_(root_.parent_path()), dataRoot_(brokerRoot_.parent_path()) {}

    Json Save(const std::string& mode, const Json& request, const Json& completedJob) const {
        if (mode != "image" && mode != "video") throw std::runtime_error("Unknown media artifact type.");
        if (!completedJob.is_object() || completedJob.value("status", std::string()) != "completed" ||
            !completedJob.contains("result") || !completedJob["result"].is_object())
            throw std::runtime_error("The media server has not returned a completed artifact.");

        const auto& result = completedJob["result"];
        std::string mime;
        std::string encoded;
        std::string extension;
        if (mode == "image") {
            if (!result.contains("images") || !result["images"].is_array() || result["images"].empty() ||
                !result["images"][0].is_object() || !result["images"][0].contains("b64_json") ||
                !result["images"][0]["b64_json"].is_string())
                throw std::runtime_error("The image job returned no encoded image.");
            mime = result.value("output_format", std::string("png")) == "png" ? "image/png" : "";
            extension = mime == "image/png" ? ".png" : "";
            encoded = result["images"][0]["b64_json"].get<std::string>();
        } else {
            if (!result.contains("b64_json") || !result["b64_json"].is_string() ||
                !result.contains("mime_type") || !result["mime_type"].is_string())
                throw std::runtime_error("The video job returned no encoded media.");
            mime = result["mime_type"].get<std::string>();
            if (mime == "video/webm") extension = ".webm";
            else if (mime == "image/webp") extension = ".webp";
            else if (mime == "video/x-msvideo") extension = ".avi";
            encoded = result["b64_json"].get<std::string>();
        }
        if (extension.empty() || encoded.empty() || encoded.size() > 90 * 1024 * 1024 ||
            std::any_of(encoded.begin(), encoded.end(), [](unsigned char c) {
                return !((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                         (c >= '0' && c <= '9') || c == '+' || c == '/' || c == '=');
            }))
            throw std::runtime_error("The returned media format or encoded size is unsupported.");

        DWORD bytes = 0;
        if (!CryptStringToBinaryA(encoded.c_str(), static_cast<DWORD>(encoded.size()), CRYPT_STRING_BASE64,
                                  nullptr, &bytes, nullptr, nullptr) || bytes == 0 || bytes > 64 * 1024 * 1024)
            throw std::runtime_error("The returned media is invalid or exceeds the 64 MiB artifact limit.");
        std::vector<BYTE> media(bytes);
        if (!CryptStringToBinaryA(encoded.c_str(), static_cast<DWORD>(encoded.size()), CRYPT_STRING_BASE64,
                                  media.data(), &bytes, nullptr, nullptr) || bytes == 0)
            throw std::runtime_error("The returned media could not be decoded.");
        media.resize(bytes);

        EnsureGalleryDirectory();
        const auto id = NewId();
        const auto mediaPath = root_ / (L"artifact-" + id + Wide(extension));
        const auto metadataPath = root_ / (L"artifact-" + id + L".json");
        const auto sha256 = Hash(media);
        WriteNewFile(mediaPath, media.data(), media.size());

        Json metadata{{"id", Utf8(id)}, {"mode", mode}, {"mime_type", mime},
                      {"file", Utf8(mediaPath.filename().wstring())}, {"sha256", sha256},
                      {"size_bytes", media.size()}, {"job_id", completedJob.value("id", std::string())},
                      {"created_utc", UtcNow()}, {"prompt", request.value("prompt", std::string())}};
        if (request.contains("model") && request["model"].is_object()) metadata["model"] = request["model"];
        if (request.contains("seed")) metadata["seed"] = request["seed"];
        if (request.contains("width")) metadata["width"] = request["width"];
        if (request.contains("height")) metadata["height"] = request["height"];
        if (mode == "video") {
            metadata["fps"] = result.value("fps", 0);
            metadata["frame_count"] = result.value("frame_count", 0);
        }
        const auto json = metadata.dump(2);
        WriteNewFile(metadataPath, reinterpret_cast<const BYTE*>(json.data()), json.size());
        SecureZeroMemory(media.data(), media.size());
        return metadata;
    }

    Json List() const {
        Json result = Json::array();
        if (!ExistingSafeDirectory(dataRoot_, true)) return result;
        BrokerRequireSafeDirectoryChain(dataRoot_);
        if (!ExistingSafeDirectory(brokerRoot_, true) || !ExistingSafeDirectory(root_, true)) return result;
        for (const auto& entry : std::filesystem::directory_iterator(root_)) {
            if (entry.is_symlink() || IsReparsePoint(entry.path()) || entry.path().extension() != L".json") continue;
            const auto size = entry.file_size();
            if (size > 1024 * 1024) continue;
            std::ifstream file(entry.path(), std::ios::binary);
            if (!file) continue;
            std::string content(static_cast<size_t>(size), '\0');
            if (!file.read(content.data(), static_cast<std::streamsize>(content.size()))) continue;
            const auto item = Json::parse(content, nullptr, false);
            if (!item.is_object() || !item.contains("file") || !item["file"].is_string()) continue;
            const auto name = item["file"].get<std::string>();
            if (name.find_first_of("/\\:") != std::string::npos || name == "." || name == "..") continue;
            const auto mediaPath = BrokerExistingGalleryFile(dataRoot_, Wide(name));
            if (mediaPath.empty() || !std::filesystem::is_regular_file(mediaPath)) continue;
            result.push_back(item);
        }
        return result;
    }

private:
    static bool IsReparsePoint(const std::filesystem::path& path) {
        const DWORD attributes = GetFileAttributesW(path.c_str());
        return attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0;
    }

    static bool ExistingSafeDirectory(const std::filesystem::path& path, bool allowMissing) {
        const DWORD attributes = GetFileAttributesW(path.c_str());
        if (attributes == INVALID_FILE_ATTRIBUTES) {
            const DWORD error = GetLastError();
            if (allowMissing && (error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND)) return false;
            throw std::runtime_error("The Broker gallery path could not be inspected safely.");
        }
        if (attributes & FILE_ATTRIBUTE_REPARSE_POINT)
            throw std::runtime_error("The Broker gallery path cannot pass through a reparse point.");
        if (!(attributes & FILE_ATTRIBUTE_DIRECTORY))
            throw std::runtime_error("A Broker gallery path component is not a directory.");
        return true;
    }

    static void EnsureManagedDirectory(const std::filesystem::path& path) {
        if (ExistingSafeDirectory(path, true)) return;
        if (!CreateDirectoryW(path.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS)
            throw std::runtime_error("The Broker gallery directory could not be created safely.");
        if (!ExistingSafeDirectory(path, false))
            throw std::runtime_error("The Broker gallery directory could not be verified safely.");
    }

    void EnsureGalleryDirectory() const {
        if (!ExistingSafeDirectory(dataRoot_, false))
            throw std::runtime_error("The Maya data directory is not available for the Broker gallery.");
        BrokerRequireSafeDirectoryChain(dataRoot_);
        EnsureManagedDirectory(brokerRoot_);
        EnsureManagedDirectory(root_);
    }

    static std::wstring NewId() {
        GUID value{};
        if (FAILED(CoCreateGuid(&value))) throw std::runtime_error("Windows could not create a media artifact ID.");
        wchar_t text[40]{};
        if (!StringFromGUID2(value, text, static_cast<int>(std::size(text))))
            throw std::runtime_error("Windows could not format a media artifact ID.");
        std::wstring id(text);
        id.erase(std::remove_if(id.begin(), id.end(), [](wchar_t c) { return c == L'{' || c == L'}' || c == L'-'; }), id.end());
        return id;
    }

    static void WriteNewFile(const std::filesystem::path& path, const BYTE* data, size_t size) {
        HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
                                  FILE_ATTRIBUTE_NORMAL | FILE_FLAG_WRITE_THROUGH, nullptr);
        if (file == INVALID_HANDLE_VALUE) throw std::runtime_error("The Broker refused to overwrite an existing gallery file.");
        size_t written = 0;
        try {
            while (written < size) {
                const DWORD block = static_cast<DWORD>(std::min<size_t>(size - written, 1024 * 1024));
                DWORD count = 0;
                if (!WriteFile(file, data + written, block, &count, nullptr) || count == 0)
                    throw std::runtime_error("Windows could not write the media artifact completely.");
                written += count;
            }
            if (!FlushFileBuffers(file)) throw std::runtime_error("Windows could not flush the media artifact.");
        } catch (...) {
            CloseHandle(file);
            throw;
        }
        CloseHandle(file);
    }

    static std::string Hash(const std::vector<BYTE>& data) {
        HCRYPTPROV provider{};
        HCRYPTHASH hash{};
        if (!CryptAcquireContextW(&provider, nullptr, nullptr, PROV_RSA_AES, CRYPT_VERIFYCONTEXT))
            throw std::runtime_error("Windows could not initialize SHA-256 for the media artifact.");
        if (!CryptCreateHash(provider, CALG_SHA_256, 0, 0, &hash)) {
            CryptReleaseContext(provider, 0);
            throw std::runtime_error("Windows could not create the media artifact hash.");
        }
        const bool ok = CryptHashData(hash, data.data(), static_cast<DWORD>(data.size()), 0) != FALSE;
        BYTE digest[32]{};
        DWORD digestBytes = sizeof(digest);
        const bool finished = ok && CryptGetHashParam(hash, HP_HASHVAL, digest, &digestBytes, 0) && digestBytes == 32;
        CryptDestroyHash(hash);
        CryptReleaseContext(provider, 0);
        if (!finished) throw std::runtime_error("Windows could not finish the media artifact hash.");
        static constexpr char hex[] = "0123456789abcdef";
        std::string output;
        output.reserve(64);
        for (BYTE byte : digest) { output.push_back(hex[byte >> 4]); output.push_back(hex[byte & 15]); }
        SecureZeroMemory(digest, sizeof(digest));
        return output;
    }

    static std::string UtcNow() {
        SYSTEMTIME now{};
        GetSystemTime(&now);
        char text[40]{};
        sprintf_s(text, "%04u-%02u-%02uT%02u:%02u:%02u.%03uZ", now.wYear, now.wMonth, now.wDay,
                  now.wHour, now.wMinute, now.wSecond, now.wMilliseconds);
        return text;
    }

    std::filesystem::path root_;
    std::filesystem::path brokerRoot_;
    std::filesystem::path dataRoot_;
};

} // namespace maya_broker
