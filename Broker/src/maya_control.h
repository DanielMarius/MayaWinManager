#pragma once

#include "../../src/config.h"
#include "hf_accounts.h"
#include <winhttp.h>
#include <string_view>

namespace maya_broker {

struct ApiReply {
    DWORD status = 0;
    Json json = Json::object();
};

class MayaControl {
public:
    explicit MayaControl(const std::filesystem::path& mayaRoot,
                         const std::filesystem::path& profile,
                         std::wstring hostOverride = {},
                         unsigned short portOverride = 0)
        : config_(mayaRoot, profile), host_(hostOverride.empty() ? config_.ConnectHost() : std::move(hostOverride)),
          port_(portOverride ? portOverride : config_.port) {
        if (host_ != L"127.0.0.1" && host_ != L"::1")
            throw std::runtime_error("Broker's Maya control connection must use loopback.");
    }

    Json Health() const { return RequireOk(Get(L"/health"), "Maya health check"); }
    Json Status() const { return RequireOk(Get(L"/status"), "Maya request status"); }

    // Maya returns 409 while any request is running or queued. In that case this
    // method fails without unloading or stopping anything.
    Json Unload() const {
        const auto status = Status();
        if (!status.contains("busy") || !status["busy"].is_boolean() ||
            !status.contains("queued") || !status["queued"].is_number_integer())
            throw std::runtime_error("Maya did not provide a verifiable busy/queue status; Broker left it unchanged.");
        if (status["busy"].get<bool>() || status["queued"].get<int64_t>() != 0)
            throw std::runtime_error("Maya is processing or has queued work. Broker did not unload it.");

        const auto reply = Post(L"/models/unload", Json::object());
        if (reply.status == 409)
            throw std::runtime_error("Maya became busy before unload. Broker left the model and active work unchanged.");
        const auto body = RequireOk(reply, "Maya model unload");
        if (!body.contains("status") || !body["status"].is_object() ||
            body["status"].value("value", std::string()) != "unloaded")
            throw std::runtime_error("Maya did not confirm that the model was unloaded.");

        const auto health = Health();
        if (!health.contains("unloaded") || !health["unloaded"].is_boolean() || !health["unloaded"].get<bool>())
            throw std::runtime_error("Maya's model-unloaded state could not be verified.");
        return body;
    }

    Json Load() const {
        Json request{{"model", Utf8(config_.model)}};
        const auto body = RequireOk(Post(L"/models/load", request), "Maya model load");
        if (!body.contains("status") || !body["status"].is_object() ||
            body["status"].value("value", std::string()) != "loaded")
            throw std::runtime_error("Maya did not confirm that the configured model was loaded.");
        const auto health = Health();
        if (!health.contains("unloaded") || !health["unloaded"].is_boolean() || health["unloaded"].get<bool>())
            throw std::runtime_error("Maya's model-loaded state could not be verified.");
        return body;
    }

private:
    static Json RequireOk(const ApiReply& reply, const char* operation) {
        if (reply.status != 200) {
            std::string detail;
            if (reply.json.contains("error")) {
                const auto& error = reply.json["error"];
                if (error.is_object() && error.contains("message") && error["message"].is_string())
                    detail = error["message"].get<std::string>();
                else if (error.is_string()) detail = error.get<std::string>();
            }
            throw std::runtime_error(std::string(operation) + " failed (HTTP " +
                std::to_string(reply.status) + ")" + (detail.empty() ? "." : ": " + detail));
        }
        if (!reply.json.is_object()) throw std::runtime_error(std::string(operation) + " returned invalid JSON.");
        return reply.json;
    }

    ApiReply Get(const wchar_t* path) const { return Request(L"GET", path, {}); }
    ApiReply Post(const wchar_t* path, const Json& body) const { return Request(L"POST", path, body.dump()); }

    ApiReply Request(const wchar_t* method, const wchar_t* path, const std::string& body) const {
        HINTERNET session = WinHttpOpen(L"Maya Win-Manager Broker", WINHTTP_ACCESS_TYPE_NO_PROXY,
                                        WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
        if (!session) throw std::runtime_error("Cannot open Maya's local control connection.");
        WinHttpSetTimeouts(session, 1500, 1500, 10000, 30000);
        HINTERNET connection = WinHttpConnect(session, host_.c_str(), port_, 0);
        HINTERNET request = connection ? WinHttpOpenRequest(connection, method, path, nullptr,
            WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, 0) : nullptr;
        ApiReply reply;
        SecretText headers;
        headers.Reserve(128 + config_.apiKey.size());
        headers.Append(L"Accept: application/json\r\n");
        if (std::wstring_view(method) == L"POST") headers.Append(L"Content-Type: application/json\r\n");
        if (!config_.apiKey.empty()) {
            if (config_.apiKey.find_first_of(L"\r\n") != std::wstring::npos) {
                if (request) WinHttpCloseHandle(request);
                if (connection) WinHttpCloseHandle(connection);
                WinHttpCloseHandle(session);
                throw std::runtime_error("The selected Maya profile has an invalid API-key header.");
            }
            headers.Append(L"Authorization: Bearer ");
            headers.Append(config_.apiKey);
            headers.Append(L"\r\n");
        }
        const DWORD bodySize = static_cast<DWORD>(body.size());
        const BOOL addedHeaders = request && WinHttpAddRequestHeaders(request, headers.Get().c_str(),
            static_cast<DWORD>(headers.Get().size()), WINHTTP_ADDREQ_FLAG_ADD);
        const BOOL requestSent = addedHeaders && WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
            body.empty() ? WINHTTP_NO_REQUEST_DATA : const_cast<char*>(body.data()),
            bodySize, bodySize, 0);
        headers.Clear();
        const BOOL sent = requestSent && WinHttpReceiveResponse(request, nullptr);
        std::string response;
        if (sent) {
            DWORD size = sizeof(reply.status);
            WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                                WINHTTP_HEADER_NAME_BY_INDEX, &reply.status, &size, WINHTTP_NO_HEADER_INDEX);
            char buffer[8192];
            DWORD count = 0;
            while (response.size() < 4 * 1024 * 1024 && WinHttpReadData(request, buffer, sizeof(buffer), &count) && count)
                response.append(buffer, count);
        }
        if (request) WinHttpCloseHandle(request);
        if (connection) WinHttpCloseHandle(connection);
        WinHttpCloseHandle(session);
        if (!sent) throw std::runtime_error("Maya's local control endpoint could not be reached.");
        if (response.size() >= 4 * 1024 * 1024) throw std::runtime_error("Maya returned an oversized control response.");
        reply.json = Json::parse(response, nullptr, false);
        if (reply.json.is_discarded()) throw std::runtime_error("Maya returned invalid control JSON.");
        return reply;
    }

    Configuration config_;
    std::wstring host_;
    unsigned short port_ = 0;
};

} // namespace maya_broker
