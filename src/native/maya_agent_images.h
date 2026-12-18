#pragma once

#include "maya_agent_web.h"
#include <cctype>
#include <string>
#include <vector>

namespace maya_agent_images
{
struct ImageResult
{
    std::string title, creator, source, license, licenseUrl, extension, bytes;
};

inline bool ValidId(const std::string &id)
{
    if (id.size() != 36) return false;
    for (size_t i = 0; i < id.size(); ++i)
    {
        if (i == 8 || i == 13 || i == 18 || i == 23) { if (id[i] != '-') return false; }
        else if (!std::isxdigit(static_cast<unsigned char>(id[i]))) return false;
    }
    return true;
}

inline std::string ImageExtension(const std::string &bytes)
{
    if (bytes.size() >= 3 && static_cast<unsigned char>(bytes[0]) == 0xff &&
        static_cast<unsigned char>(bytes[1]) == 0xd8 && static_cast<unsigned char>(bytes[2]) == 0xff) return "jpg";
    if (bytes.size() >= 8 && bytes.compare(0, 8, "\x89PNG\r\n\x1a\n", 8) == 0) return "png";
    if (bytes.size() >= 12 && bytes.compare(0, 4, "RIFF") == 0 && bytes.compare(8, 4, "WEBP") == 0) return "webp";
    return {};
}

inline std::string Field(const Json &item, const char *key, size_t limit = 160)
{
    auto value = MayaAgentWebString(item, key);
    if (value.size() > limit)
    {
        value.resize(limit);
        while (!value.empty() && (static_cast<unsigned char>(value.back()) & 0xc0) == 0x80) value.pop_back();
        if (!value.empty() && static_cast<unsigned char>(value.back()) >= 0xc0) value.pop_back();
    }
    for (auto &ch : value) if (static_cast<unsigned char>(ch) < 32 || ch == 127) ch = ' ';
    return value;
}

// Only the fixed Openverse host is contacted. Redirects and large responses are rejected.
inline std::string Get(const std::string &path, size_t limit, std::atomic<HINTERNET> &active,
                       const std::atomic_bool &cancelled)
{
    if (cancelled.load()) throw std::runtime_error("Image search cancelled.");
    MayaAgentWebHandle session(WinHttpOpen(L"Maya Win-Manager/0.0.8 (https://github.com/DanielMarius/MayaWinManager)",
        WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0));
    if (!session.Get() || !WinHttpSetTimeouts(session.Get(), 5000, 5000, 10000, 15000))
        throw std::runtime_error("Could not initialize the image search connection.");
    MayaAgentWebHandle connection(WinHttpConnect(session.Get(), L"api.openverse.org", INTERNET_DEFAULT_HTTPS_PORT, 0));
    if (!connection.Get()) throw std::runtime_error("Could not connect to Openverse.");
    const auto widePath = Wide(path);
    auto raw = WinHttpOpenRequest(connection.Get(), L"GET", widePath.c_str(), nullptr,
        WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
    if (!raw) throw std::runtime_error("Could not create the Openverse request.");
    MayaAgentWebRequest request(raw, active);
    DWORD noRedirects = WINHTTP_DISABLE_REDIRECTS;
    if (!WinHttpSetOption(request.Get(), WINHTTP_OPTION_DISABLE_FEATURE, &noRedirects, sizeof(noRedirects)) ||
        !WinHttpSendRequest(request.Get(), WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) ||
        !WinHttpReceiveResponse(request.Get(), nullptr))
        throw std::runtime_error(cancelled.load() ? "Image search cancelled." : "Openverse is unreachable.");
    DWORD status = 0, size = sizeof(status);
    if (!WinHttpQueryHeaders(request.Get(), WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
        WINHTTP_HEADER_NAME_BY_INDEX, &status, &size, WINHTTP_NO_HEADER_INDEX) || status != 200)
        throw std::runtime_error("Openverse returned HTTP " + std::to_string(status) + ".");
    std::string result;
    char buffer[8192];
    for (;;)
    {
        if (cancelled.load()) throw std::runtime_error("Image search cancelled.");
        DWORD received = 0;
        if (!WinHttpReadData(request.Get(), buffer, sizeof(buffer), &received))
            throw std::runtime_error("Could not read the Openverse response.");
        if (!received) break;
        if (received > limit - result.size()) throw std::runtime_error("Openverse response exceeded its size limit.");
        result.append(buffer, received);
    }
    return result;
}

inline std::vector<ImageResult> Search(const std::string &query, int count, std::atomic<HINTERNET> &active,
                                       const std::atomic_bool &cancelled)
{
    count = std::clamp(count, 1, 4);
    const auto path = "/v1/images/?q=" + maya_agent_search::EncodeQuery(query) + "&page_size=" + std::to_string(count);
    const auto payload = Json::parse(Get(path, MayaAgentWebMaxResponseBytes, active, cancelled), nullptr, false);
    if (!payload.is_object() || !payload.contains("results") || !payload["results"].is_array())
        throw std::runtime_error("Openverse returned an invalid image search response.");
    std::vector<ImageResult> images;
    std::string lastFailure;
    for (const auto &item : payload["results"])
    {
        if (images.size() >= static_cast<size_t>(count)) break;
        const auto id = Field(item, "id", 36);
        if (!ValidId(id)) continue;
        ImageResult image;
        image.title = Field(item, "title");
        image.creator = Field(item, "creator");
        image.source = Field(item, "foreign_landing_url", 2048);
        if (!MayaAgentIsPublicHttpsUrl(image.source)) image.source = "https://openverse.org/image/" + id;
        image.license = Field(item, "license", 32);
        image.licenseUrl = Field(item, "license_url", 2048);
        if (!MayaAgentIsPublicHttpsUrl(image.licenseUrl)) image.licenseUrl.clear();
        try
        {
            image.bytes = Get("/v1/images/" + id + "/thumb/", 2 * 1024 * 1024, active, cancelled);
            image.extension = ImageExtension(image.bytes);
            if (image.extension.empty()) { lastFailure = "Unsupported thumbnail format."; continue; }
            images.push_back(std::move(image));
        }
        catch (const std::exception &error)
        {
            if (cancelled.load()) throw;
            lastFailure = error.what();
        }
    }
    if (images.empty() && !lastFailure.empty()) throw std::runtime_error(lastFailure);
    return images;
}
} // namespace maya_agent_images
