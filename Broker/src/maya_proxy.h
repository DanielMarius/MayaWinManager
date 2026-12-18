#pragma once

#include "broker_policy.h"
#include "http_server.h"
#include "../../src/config.h"
#include <winhttp.h>
#include <memory>
#include <sstream>

namespace maya_broker {

struct WinHttpHandles {
    HINTERNET session = nullptr;
    HINTERNET connection = nullptr;
    HINTERNET request = nullptr;
    ~WinHttpHandles() {
        if (request) WinHttpCloseHandle(request);
        if (connection) WinHttpCloseHandle(connection);
        if (session) WinHttpCloseHandle(session);
    }
};

struct WinHttpReply {
    USHORT status = 502;
    std::string contentType = "application/json; charset=utf-8";
    std::vector<std::pair<std::string, std::string>> headers;
    std::shared_ptr<WinHttpHandles> handles;
};

inline bool ProxyHopByHopHeader(std::string_view name) noexcept {
    return name == "connection" || name == "content-length" || name == "host" ||
           name == "keep-alive" || name == "proxy-authenticate" || name == "proxy-authorization" ||
           name == "proxy-connection" || name == "te" || name == "trailer" ||
           name == "transfer-encoding" || name == "upgrade" || name == "accept-encoding";
}

inline bool ProxyResponseHeader(std::string_view name) noexcept {
    return name == "connection" || name == "content-length" || name == "keep-alive" ||
           name == "proxy-authenticate" || name == "proxy-authorization" || name == "proxy-connection" ||
           name == "server" || name == "te" || name == "trailer" ||
           name == "transfer-encoding" || name == "upgrade";
}

inline std::shared_ptr<WinHttpHandles> OpenLoopbackRequest(const wchar_t* method,
                                                           const std::wstring& path,
                                                           unsigned short port,
                                                           const std::map<std::string, std::string>& headers,
                                                           const std::vector<char>& body) {
    auto h = std::make_shared<WinHttpHandles>();
    h->session = WinHttpOpen(L"Maya Win-Manager Broker", WINHTTP_ACCESS_TYPE_NO_PROXY,
                             WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!h->session) throw std::runtime_error("Windows could not open the Broker loopback HTTP client.");
    if (!WinHttpSetTimeouts(h->session, 3000, 3000, 30000, 900000))
        throw std::runtime_error("Windows could not set Broker HTTP timeouts.");
    h->connection = WinHttpConnect(h->session, L"127.0.0.1", port, 0);
    if (!h->connection) throw std::runtime_error("The Broker could not connect to Maya's private loopback port.");
    h->request = WinHttpOpenRequest(h->connection, method, path.c_str(), nullptr,
                                    WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, 0);
    if (!h->request) throw std::runtime_error("Windows could not create the Broker loopback HTTP request.");

    struct WipeWideString {
        std::wstring& value;
        void Wipe() noexcept {
            if (!value.empty()) SecureZeroMemory(value.data(), value.size() * sizeof(wchar_t));
        }
        ~WipeWideString() noexcept { Wipe(); }
    };

    std::wstring extra;
    WipeWideString wipeExtra{extra};
    size_t headerCapacity = 0;
    for (const auto& [name, value] : headers) {
        if (ProxyHopByHopHeader(name) || name.empty() || name.find_first_of("\r\n:") != std::string::npos ||
            value.find_first_of("\r\n") != std::string::npos) continue;
        const size_t lineCapacity = name.size() + value.size() + 4;
        if (lineCapacity > extra.max_size() - headerCapacity)
            throw std::runtime_error("The Maya proxy request headers are too large.");
        headerCapacity += lineCapacity;
    }
    extra.reserve(headerCapacity);
    for (const auto& [name, value] : headers) {
        if (ProxyHopByHopHeader(name) || name.empty() || name.find_first_of("\r\n:") != std::string::npos ||
            value.find_first_of("\r\n") != std::string::npos) continue;
        std::wstring wideName = Wide(name);
        WipeWideString wipeName{wideName};
        std::wstring wideValue = Wide(value);
        WipeWideString wipeValue{wideValue};
        extra += wideName;
        extra += L": ";
        extra += wideValue;
        extra += L"\r\n";
    }
    DWORD extraLength = extra.empty() ? 0 : static_cast<DWORD>(extra.size());
    const DWORD bodyLength = static_cast<DWORD>(body.size());
    const BOOL sent = WinHttpSendRequest(h->request,
            extra.empty() ? WINHTTP_NO_ADDITIONAL_HEADERS : extra.c_str(), extraLength,
            body.empty() ? WINHTTP_NO_REQUEST_DATA : const_cast<char*>(body.data()),
            bodyLength, bodyLength, 0);
    wipeExtra.Wipe();
    if (!sent || !WinHttpReceiveResponse(h->request, nullptr))
        throw std::runtime_error("Maya's private API did not return an HTTP response.");
    return h;
}

inline WinHttpReply QueryLoopbackReply(const std::shared_ptr<WinHttpHandles>& handles) {
    WinHttpReply reply;
    reply.handles = handles;
    DWORD status = 0;
    DWORD size = sizeof(status);
    if (!WinHttpQueryHeaders(handles->request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                             WINHTTP_HEADER_NAME_BY_INDEX, &status, &size, WINHTTP_NO_HEADER_INDEX) || status > USHRT_MAX)
        throw std::runtime_error("Maya's private API response had no valid status code.");
    reply.status = static_cast<USHORT>(status);

    DWORD rawBytes = 0;
    WinHttpQueryHeaders(handles->request, WINHTTP_QUERY_RAW_HEADERS_CRLF, WINHTTP_HEADER_NAME_BY_INDEX,
                        nullptr, &rawBytes, WINHTTP_NO_HEADER_INDEX);
    if (GetLastError() == ERROR_INSUFFICIENT_BUFFER && rawBytes >= sizeof(wchar_t) && rawBytes <= 128 * 1024) {
        std::vector<wchar_t> raw((rawBytes + sizeof(wchar_t) - 1) / sizeof(wchar_t));
        if (WinHttpQueryHeaders(handles->request, WINHTTP_QUERY_RAW_HEADERS_CRLF, WINHTTP_HEADER_NAME_BY_INDEX,
                                raw.data(), &rawBytes, WINHTTP_NO_HEADER_INDEX)) {
            std::wstring text(raw.data());
            std::wistringstream lines(text);
            std::wstring line;
            bool first = true;
            while (std::getline(lines, line)) {
                if (!line.empty() && line.back() == L'\r') line.pop_back();
                if (first) { first = false; continue; }
                const auto colon = line.find(L':');
                if (colon == std::wstring::npos) continue;
                auto nameWide = line.substr(0, colon);
                auto valueWide = line.substr(colon + 1);
                const auto firstValue = valueWide.find_first_not_of(L" \t");
                valueWide = firstValue == std::wstring::npos ? L"" : valueWide.substr(firstValue);
                auto name = Utf8(nameWide);
                std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) {
                    return static_cast<char>(std::tolower(c));
                });
                auto value = Utf8(valueWide);
                if (name == "content-type") reply.contentType = value;
                else if (!ProxyResponseHeader(name) && name.find_first_of("\r\n:") == std::string::npos &&
                         value.find_first_of("\r\n") == std::string::npos)
                    reply.headers.emplace_back(std::move(name), std::move(value));
            }
        }
    }
    return reply;
}

inline HttpResponse ForwardMayaRequest(HttpRequest&& incoming, unsigned short privatePort) {
    if (incoming.method.empty()) {
        HttpResponse response;
        response.status = 405;
        response.body = R"({"error":"unsupported HTTP method"})";
        return response;
    }
    try {
        const auto handles = OpenLoopbackRequest(Wide(incoming.method).c_str(), incoming.path,
                                                 privatePort, incoming.headers, incoming.body);
        auto upstream = QueryLoopbackReply(handles);
        HttpResponse response;
        response.status = upstream.status;
        response.contentType = std::move(upstream.contentType);
        response.headers = std::move(upstream.headers);
        if (incoming.method == "HEAD" || response.status == 204 || response.status == 304) return response;
        response.stream = [handles = std::move(upstream.handles)](HttpResponseWriter& writer) {
            std::vector<char> buffer(64 * 1024);
            for (;;) {
                DWORD bytes = 0;
                if (!WinHttpReadData(handles->request, buffer.data(), static_cast<DWORD>(buffer.size()), &bytes))
                    throw std::runtime_error("The Maya proxy lost the private response stream.");
                if (!bytes) break;
                writer.Write(buffer.data(), bytes);
            }
        };
        return response;
    } catch (const std::exception&) {
        HttpResponse response;
        response.status = 502;
        response.body = R"({"error":"Maya's private API is not reachable through Broker"})";
        return response;
    }
}

} // namespace maya_broker
