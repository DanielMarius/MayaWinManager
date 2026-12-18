#pragma once

#include "harness_mux_events.h"
#include <winhttp.h>
#include <algorithm>
#include <atomic>
#include <cctype>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>

struct HarnessLaunchUrl
{
    std::uint16_t port = 0;
    std::string token;
};

class HarnessScopedWinHttpHandle
{
public:
    explicit HarnessScopedWinHttpHandle(HINTERNET handle = nullptr) noexcept : handle_(handle) {}
    HarnessScopedWinHttpHandle(const HarnessScopedWinHttpHandle &) = delete;
    HarnessScopedWinHttpHandle &operator=(const HarnessScopedWinHttpHandle &) = delete;
    ~HarnessScopedWinHttpHandle() { if (handle_) WinHttpCloseHandle(handle_); }
    HINTERNET Get() const noexcept { return handle_; }

private:
    HINTERNET handle_ = nullptr;
};

inline bool HarnessAsciiUnreserved(char c) noexcept
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
           c == '-' || c == '.' || c == '_' || c == '~';
}

inline std::string HarnessFindLaunchUrl(const std::string &line)
{
    const auto start = line.find("http://127.0.0.1:");
    if (start == std::string::npos) return {};
    auto end = start;
    while (end < line.size() && line[end] != ' ' && line[end] != '\t' && line[end] != '\r' &&
           line[end] != '\n' && line[end] != '"' && line[end] != '\'')
        ++end;
    return line.substr(start, end - start);
}

inline HarnessLaunchUrl ParseHarnessLaunchUrl(const std::string &url)
{
    static const std::string prefix = "http://127.0.0.1:";
    if (url.rfind(prefix, 0) != 0)
        throw std::invalid_argument("Harness must bind to the IPv4 loopback address.");

    const auto pathStart = url.find('/', prefix.size());
    if (pathStart == std::string::npos)
        throw std::invalid_argument("Harness launch URL is missing its token path.");
    const auto portText = url.substr(prefix.size(), pathStart - prefix.size());
    if (portText.empty()) throw std::invalid_argument("Harness launch URL has no port.");
    unsigned long port = 0;
    for (const char c : portText)
    {
        if (c < '0' || c > '9') throw std::invalid_argument("Harness launch URL has an invalid port.");
        port = port * 10 + static_cast<unsigned long>(c - '0');
        if (port > 65535) throw std::invalid_argument("Harness launch URL has an invalid port.");
    }
    if (port == 0) throw std::invalid_argument("Harness launch URL has an invalid port.");

    const auto query = url.substr(pathStart);
    static const std::string tokenPrefix = "/?token=";
    if (query.rfind(tokenPrefix, 0) != 0 || query.size() == tokenPrefix.size() ||
        query.find_first_of("&#") != std::string::npos)
        throw std::invalid_argument("Harness launch URL has an invalid token path.");

    const auto token = query.substr(tokenPrefix.size());
    if (token.size() > 512 || !std::all_of(token.begin(), token.end(), HarnessAsciiUnreserved))
        throw std::invalid_argument("Harness launch token has an invalid format.");
    return {static_cast<std::uint16_t>(port), token};
}

inline std::string HarnessCookiePairFromSetCookie(const std::string &setCookie)
{
    if (setCookie.empty() || setCookie.size() > 8192)
        throw std::invalid_argument("Harness did not issue a valid session cookie.");
    for (const unsigned char c : setCookie)
        if (c == 0 || c == '\r' || c == '\n')
            throw std::invalid_argument("Harness session cookie contains invalid characters.");

    const auto semicolon = setCookie.find(';');
    const auto pair = setCookie.substr(0, semicolon);
    const auto equals = pair.find('=');
    if (equals == std::string::npos || equals == 0 || equals + 1 >= pair.size())
        throw std::invalid_argument("Harness did not issue a valid session cookie.");
    const auto name = pair.substr(0, equals);
    const auto value = pair.substr(equals + 1);
    if (name.rfind("dsh-auth-", 0) != 0 || name.size() <= 9)
        throw std::invalid_argument("Harness did not issue the expected session cookie.");
    for (const unsigned char c : name)
        if (!(std::isalnum(c) || c == '-' || c == '_'))
            throw std::invalid_argument("Harness session cookie name is malformed.");
    for (const unsigned char c : value)
        if (std::isspace(c) || c == ';' || c == ',' || c == '"')
            throw std::invalid_argument("Harness session cookie value is malformed.");
    return pair;
}

class HarnessRemoteMuxConnection
{
public:
    explicit HarnessRemoteMuxConnection(const std::string &launchUrl)
    {
        try { Connect(ParseHarnessLaunchUrl(launchUrl)); }
        catch (...) { Close(); throw; }
    }

    HarnessRemoteMuxConnection(const HarnessRemoteMuxConnection &) = delete;
    HarnessRemoteMuxConnection &operator=(const HarnessRemoteMuxConnection &) = delete;

    ~HarnessRemoteMuxConnection() { Close(); }

    void SendText(const std::string &message)
    {
        if (!socket_) throw std::runtime_error("Harness Remote MUX is not connected.");
        if (message.empty() || message.size() > 32 * 1024 * 1024 || message.size() > MAXDWORD)
            throw std::runtime_error("Harness Remote MUX message is empty or too large.");
        const auto error = WinHttpWebSocketSend(socket_, WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE,
                                                const_cast<char *>(message.data()),
                                                static_cast<DWORD>(message.size()));
        if (error != NO_ERROR) throw std::runtime_error("Could not send a Harness Remote MUX frame.");
    }

    HarnessApiRpcResponse CallApi(const std::string &endpoint, const Json &payload)
    {
        if (!connection_ || cookie_.empty() || port_ == 0)
            throw std::runtime_error("Harness authenticated API connection is unavailable.");
        static std::atomic<std::uint64_t> nextRpcId{1};
        const auto rpcId = "maya-win-manager-" + std::to_string(GetCurrentProcessId()) + "-" +
                           std::to_string(nextRpcId.fetch_add(1, std::memory_order_relaxed));
        const auto requestBody = HarnessApiRpcRequest(rpcId, endpoint, payload).dump();
        if (requestBody.empty() || requestBody.size() > 32 * 1024 * 1024 || requestBody.size() > MAXDWORD)
            throw std::runtime_error("Harness API request is empty or too large.");

        const auto path = Wide(HarnessApiRpcPath(endpoint));
        HarnessScopedWinHttpHandle request(WinHttpOpenRequest(connection_, L"POST", path.c_str(), nullptr,
                                                               WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, 0));
        if (!request.Get()) throw std::runtime_error("Could not open the local Harness API request.");
        DWORD redirectPolicy = WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
        const BOOL redirectDisabled = WinHttpSetOption(request.Get(), WINHTTP_OPTION_REDIRECT_POLICY,
                                                       &redirectPolicy, sizeof(redirectPolicy));
        const auto headers = L"Content-Type: application/json\r\nOrigin: http://127.0.0.1:" +
                             std::to_wstring(port_) + L"\r\nCookie: " + Wide(cookie_) + L"\r\n";
        const BOOL sent = redirectDisabled &&
            WinHttpAddRequestHeaders(request.Get(), headers.c_str(), static_cast<DWORD>(headers.size()),
                                     WINHTTP_ADDREQ_FLAG_ADD | WINHTTP_ADDREQ_FLAG_REPLACE) &&
            WinHttpSendRequest(request.Get(), WINHTTP_NO_ADDITIONAL_HEADERS, 0,
                               const_cast<char *>(requestBody.data()), static_cast<DWORD>(requestBody.size()),
                               static_cast<DWORD>(requestBody.size()), 0) &&
            WinHttpReceiveResponse(request.Get(), nullptr);
        if (!sent) throw std::runtime_error("Harness API request failed.");
        if (QueryStatus(request.Get()) != 200)
            throw std::runtime_error("Harness API endpoint returned an unexpected HTTP status.");

        std::string responseBody;
        constexpr std::size_t maxResponseBytes = 4 * 1024 * 1024;
        for (;;)
        {
            DWORD available = 0;
            if (!WinHttpQueryDataAvailable(request.Get(), &available))
                throw std::runtime_error("Could not read the Harness API response size.");
            if (available == 0) break;
            if (available > maxResponseBytes - responseBody.size())
                throw std::runtime_error("Harness API response exceeded the 4 MiB safety limit.");
            const auto priorSize = responseBody.size();
            responseBody.resize(priorSize + available);
            DWORD received = 0;
            if (!WinHttpReadData(request.Get(), responseBody.data() + priorSize, available, &received))
                throw std::runtime_error("Could not read the Harness API response.");
            responseBody.resize(priorSize + received);
        }
        const auto parsed = Json::parse(responseBody, nullptr, false);
        if (parsed.is_discarded()) throw std::runtime_error("Harness API returned invalid JSON.");
        return ParseHarnessApiRpcResponse(parsed, rpcId);
    }

    bool ReceiveText(std::string &message)
    {
        if (!socket_) throw std::runtime_error("Harness Remote MUX is not connected.");
        message.clear();
        char buffer[16384];
        constexpr std::size_t maxMessageBytes = 32 * 1024 * 1024;
        for (;;)
        {
            DWORD received = 0;
            WINHTTP_WEB_SOCKET_BUFFER_TYPE type = WINHTTP_WEB_SOCKET_CLOSE_BUFFER_TYPE;
            const auto error = WinHttpWebSocketReceive(socket_, buffer, sizeof(buffer), &received, &type);
            if (error != NO_ERROR) throw std::runtime_error("Harness Remote MUX receive failed.");
            if (type == WINHTTP_WEB_SOCKET_CLOSE_BUFFER_TYPE) return false;
            if (type != WINHTTP_WEB_SOCKET_UTF8_FRAGMENT_BUFFER_TYPE &&
                type != WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE)
                throw std::runtime_error("Harness Remote MUX returned a non-text frame.");
            if (received > maxMessageBytes - message.size())
                throw std::runtime_error("Harness Remote MUX frame exceeded the 32 MiB safety limit.");
            message.append(buffer, received);
            if (type == WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE) return true;
        }
    }

    void Close() noexcept
    {
        if (socket_)
        {
            WinHttpWebSocketClose(socket_, WINHTTP_WEB_SOCKET_SUCCESS_CLOSE_STATUS, nullptr, 0);
            WinHttpCloseHandle(socket_);
            socket_ = nullptr;
        }
        if (connection_)
        {
            WinHttpCloseHandle(connection_);
            connection_ = nullptr;
        }
        if (session_)
        {
            WinHttpCloseHandle(session_);
            session_ = nullptr;
        }
        if (!cookie_.empty()) SecureZeroMemory(cookie_.data(), cookie_.size());
        cookie_.clear();
        port_ = 0;
    }

private:
    HINTERNET session_ = nullptr;
    HINTERNET connection_ = nullptr;
    HINTERNET socket_ = nullptr;
    std::string cookie_;
    std::uint16_t port_ = 0;

    static DWORD QueryStatus(HINTERNET request)
    {
        DWORD status = 0;
        DWORD bytes = sizeof(status);
        if (!WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                                 WINHTTP_HEADER_NAME_BY_INDEX, &status, &bytes, WINHTTP_NO_HEADER_INDEX))
            throw std::runtime_error("Could not read the Harness HTTP response status.");
        return status;
    }

    static std::string QuerySetCookie(HINTERNET request)
    {
        DWORD bytes = 0;
        WinHttpQueryHeaders(request, WINHTTP_QUERY_SET_COOKIE, WINHTTP_HEADER_NAME_BY_INDEX,
                            nullptr, &bytes, WINHTTP_NO_HEADER_INDEX);
        if (GetLastError() != ERROR_INSUFFICIENT_BUFFER || bytes < sizeof(wchar_t) || bytes > 16384)
            throw std::runtime_error("Harness did not return its session cookie.");
        std::wstring header(bytes / sizeof(wchar_t), L'\0');
        if (!WinHttpQueryHeaders(request, WINHTTP_QUERY_SET_COOKIE, WINHTTP_HEADER_NAME_BY_INDEX,
                                 header.data(), &bytes, WINHTTP_NO_HEADER_INDEX))
            throw std::runtime_error("Could not read the Harness session cookie.");
        while (!header.empty() && header.back() == L'\0') header.pop_back();
        return HarnessCookiePairFromSetCookie(Utf8(header));
    }

    void Connect(const HarnessLaunchUrl &launch)
    {
        session_ = WinHttpOpen(L"Maya Win Manager", WINHTTP_ACCESS_TYPE_NO_PROXY,
                               WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
        if (!session_) throw std::runtime_error("Could not open the local Harness connection.");
        if (!WinHttpSetTimeouts(session_, 3000, 3000, 10000, 30000))
            throw std::runtime_error("Could not set bounded Harness connection timeouts.");
        connection_ = WinHttpConnect(session_, L"127.0.0.1", launch.port, 0);
        if (!connection_) throw std::runtime_error("Could not connect to the local Harness host.");

        const auto tokenPath = Wide("/?token=" + launch.token);
        HarnessScopedWinHttpHandle exchange(WinHttpOpenRequest(connection_, L"GET", tokenPath.c_str(), nullptr,
                                                               WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, 0));
        if (!exchange.Get()) throw std::runtime_error("Could not open the Harness sign-in exchange.");
        DWORD redirectPolicy = WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
        const BOOL redirectDisabled = WinHttpSetOption(exchange.Get(), WINHTTP_OPTION_REDIRECT_POLICY,
                                                       &redirectPolicy, sizeof(redirectPolicy));
        const BOOL sent = redirectDisabled &&
            WinHttpSendRequest(exchange.Get(), WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
            WinHttpReceiveResponse(exchange.Get(), nullptr);
        if (!sent || QueryStatus(exchange.Get()) != 303)
            throw std::runtime_error("Harness rejected its local launch-token exchange.");
        cookie_ = QuerySetCookie(exchange.Get());
        port_ = launch.port;

        HarnessScopedWinHttpHandle request(WinHttpOpenRequest(connection_, L"GET", L"/api/remote.mux", nullptr,
                                                              WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, 0));
        if (!request.Get()) throw std::runtime_error("Could not open the Harness Remote MUX socket.");
        if (!WinHttpSetOption(request.Get(), WINHTTP_OPTION_UPGRADE_TO_WEB_SOCKET, nullptr, 0))
            throw std::runtime_error("Windows could not prepare the Harness WebSocket.");
        const auto origin = L"Origin: http://127.0.0.1:" + std::to_wstring(launch.port) + L"\r\n";
        const auto cookieHeader = L"Cookie: " + Wide(cookie_) + L"\r\n";
        const auto headers = origin + cookieHeader;
        if (!WinHttpAddRequestHeaders(request.Get(), headers.c_str(), static_cast<DWORD>(headers.size()),
                                      WINHTTP_ADDREQ_FLAG_ADD | WINHTTP_ADDREQ_FLAG_REPLACE) ||
            !WinHttpSendRequest(request.Get(), WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) ||
            !WinHttpReceiveResponse(request.Get(), nullptr))
            throw std::runtime_error("Harness Remote MUX WebSocket handshake failed.");
        if (QueryStatus(request.Get()) != 101)
            throw std::runtime_error("Harness refused the authenticated Remote MUX WebSocket.");
        socket_ = WinHttpWebSocketCompleteUpgrade(request.Get(), 0);
        if (!socket_) throw std::runtime_error("Windows could not complete the Harness WebSocket upgrade.");
    }
};
