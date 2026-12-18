#pragma once

#include <winsock2.h>
#include <ws2tcpip.h>
#include "../../src/config.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <charconv>
#include <cctype>
#include <climits>
#include <cstdio>
#include <cstring>
#include <functional>
#include <map>
#include <mutex>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

namespace maya_broker {

struct HttpRequest {
    std::string method;
    std::wstring path;
    std::map<std::string, std::string> headers;
    std::vector<char> body;
};

struct HttpStringWiper {
    std::string& value;
    ~HttpStringWiper() noexcept {
        if (!value.empty()) SecureZeroMemory(value.data(), value.size());
    }
};

struct HttpAuthorizationWiper {
    HttpRequest& request;
    ~HttpAuthorizationWiper() noexcept {
        const auto found = request.headers.find("authorization");
        if (found != request.headers.end() && !found->second.empty())
            SecureZeroMemory(found->second.data(), found->second.size());
    }
};

struct HttpResponse {
    USHORT status = 200;
    std::string contentType = "application/json; charset=utf-8";
    std::vector<std::pair<std::string, std::string>> headers;
    std::string body;
    std::function<void(class HttpResponseWriter&)> stream;
};

class HttpProtocolError final : public std::runtime_error {
public:
    HttpProtocolError(USHORT code, const char* message) : std::runtime_error(message), status(code) {}
    USHORT status;
};

inline void SendSocketBytes(SOCKET socket, const char* bytes, size_t size) {
    while (size) {
        const int amount = static_cast<int>((std::min)(size, static_cast<size_t>(INT_MAX)));
        const int sent = send(socket, bytes, amount, 0);
        if (sent <= 0) throw std::runtime_error("The HTTP client disconnected while receiving a response.");
        bytes += sent;
        size -= static_cast<size_t>(sent);
    }
}

class HttpResponseWriter {
public:
    explicit HttpResponseWriter(SOCKET socket) : socket_(socket) {}

    void Write(const char* bytes, size_t size) const {
        if (!size) return;
        std::array<char, 32> prefix{};
        const int count = std::snprintf(prefix.data(), prefix.size(), "%zx\r\n", size);
        if (count <= 0 || static_cast<size_t>(count) >= prefix.size())
            throw std::runtime_error("Could not frame the streamed HTTP response.");
        SendSocketBytes(socket_, prefix.data(), static_cast<size_t>(count));
        SendSocketBytes(socket_, bytes, size);
        SendSocketBytes(socket_, "\r\n", 2);
    }

    void Finish() const { SendSocketBytes(socket_, "0\r\n\r\n", 5); }

private:
    SOCKET socket_ = INVALID_SOCKET;
};

class HttpServer {
public:
    using Handler = std::function<HttpResponse(HttpRequest&&)>;

    HttpServer() = default;
    HttpServer(const HttpServer&) = delete;
    HttpServer& operator=(const HttpServer&) = delete;
    ~HttpServer() { Stop(); }

    void Start(const std::wstring& host, unsigned short port, Handler handler, size_t workers = 4) {
        if (running_.load()) throw std::runtime_error("The Broker HTTP listener is already running.");
        if (host.empty() || host.size() > 253 || !handler || workers < 1 || workers > 16)
            throw std::runtime_error("The Broker HTTP listener configuration is invalid.");

        WSADATA data{};
        const int startup = WSAStartup(MAKEWORD(2, 2), &data);
        if (startup != 0) throw std::runtime_error("Windows sockets could not be initialized for the Broker listener.");
        winsockInitialized_ = true;

        addrinfoW hints{};
        hints.ai_family = AF_UNSPEC;
        hints.ai_socktype = SOCK_STREAM;
        hints.ai_protocol = IPPROTO_TCP;
        addrinfoW* addresses = nullptr;
        const auto service = std::to_wstring(port);
        const int resolved = GetAddrInfoW(host.c_str(), service.c_str(), &hints, &addresses);
        if (resolved != 0) {
            Stop();
            throw std::runtime_error("Windows could not resolve the configured Broker listen address.");
        }

        int lastError = WSAEADDRNOTAVAIL;
        for (auto* current = addresses; current; current = current->ai_next) {
            SOCKET candidate = socket(current->ai_family, current->ai_socktype, current->ai_protocol);
            if (candidate == INVALID_SOCKET) { lastError = WSAGetLastError(); continue; }
            const BOOL exclusive = TRUE;
            if (setsockopt(candidate, SOL_SOCKET, SO_EXCLUSIVEADDRUSE,
                           reinterpret_cast<const char*>(&exclusive), sizeof(exclusive)) == SOCKET_ERROR ||
                bind(candidate, current->ai_addr, static_cast<int>(current->ai_addrlen)) == SOCKET_ERROR ||
                listen(candidate, SOMAXCONN) == SOCKET_ERROR) {
                lastError = WSAGetLastError();
                closesocket(candidate);
                continue;
            }
            listener_ = candidate;
            break;
        }
        FreeAddrInfoW(addresses);
        if (listener_ == INVALID_SOCKET) {
            Stop();
            throw std::runtime_error("The Broker could not bind its configured API address (Winsock " +
                                     std::to_string(lastError) + ").");
        }

        sockaddr_storage bound{};
        int boundLength = sizeof(bound);
        if (getsockname(listener_, reinterpret_cast<sockaddr*>(&bound), &boundLength) == 0) {
            if (bound.ss_family == AF_INET) boundPort_ = ntohs(reinterpret_cast<sockaddr_in*>(&bound)->sin_port);
            else if (bound.ss_family == AF_INET6) boundPort_ = ntohs(reinterpret_cast<sockaddr_in6*>(&bound)->sin6_port);
        }
        handler_ = std::move(handler);
        running_.store(true);
        try {
            threads_.reserve(workers);
            for (size_t i = 0; i < workers; ++i)
                threads_.emplace_back([this, listener = listener_] { Worker(listener); });
        } catch (...) {
            Stop();
            throw;
        }
    }

    void Stop() noexcept {
        if (!winsockInitialized_ && listener_ == INVALID_SOCKET && threads_.empty()) return;
        running_.store(false);
        if (listener_ != INVALID_SOCKET) {
            shutdown(listener_, SD_BOTH);
            closesocket(listener_);
            listener_ = INVALID_SOCKET;
        }
        {
            std::lock_guard<std::mutex> lock(clientsMutex_);
            for (const auto client : clients_) shutdown(client, SD_BOTH);
        }
        for (auto& thread : threads_) if (thread.joinable()) thread.join();
        threads_.clear();
        handler_ = {};
        if (winsockInitialized_) {
            WSACleanup();
            winsockInitialized_ = false;
        }
    }

    unsigned short BoundPort() const noexcept { return boundPort_; }

private:
    static constexpr size_t MaximumHeaderBytes = 64 * 1024;
    static constexpr size_t MaximumBodyBytes = 64 * 1024 * 1024;
    static constexpr size_t MaximumHeaderCount = 128;

    class SocketReader {
    public:
        explicit SocketReader(SOCKET socket) : socket_(socket) {}
        ~SocketReader() { SecureZeroMemory(buffer_.data(), buffer_.size()); }

        bool ReadLine(std::string& line, size_t maximum) {
            if (!line.empty()) SecureZeroMemory(line.data(), line.size());
            line.clear();
            bool sawCarriageReturn = false;
            for (;;) {
                char value = 0;
                if (!ReadByte(value)) {
                    if (line.empty() && !sawCarriageReturn) return false;
                    throw HttpProtocolError(400, "Incomplete HTTP line.");
                }
                if (sawCarriageReturn) {
                    if (value != '\n') throw HttpProtocolError(400, "HTTP lines must end with CRLF.");
                    return true;
                }
                if (value == '\r') { sawCarriageReturn = true; continue; }
                if (value == '\n') throw HttpProtocolError(400, "HTTP lines must end with CRLF.");
                if (line.size() >= maximum) throw HttpProtocolError(431, "HTTP header line is too large.");
                line.push_back(value);
            }
        }

        void ReadExact(std::vector<char>& destination, size_t count) {
            if (count > MaximumBodyBytes - destination.size())
                throw HttpProtocolError(413, "HTTP request body exceeds 64 MiB.");
            const size_t oldSize = destination.size();
            destination.resize(oldSize + count);
            size_t written = 0;
            while (written < count) {
                if (begin_ == end_ && !Fill()) throw HttpProtocolError(400, "Incomplete HTTP request body.");
                const size_t available = end_ - begin_;
                const size_t take = (std::min)(available, count - written);
                std::memcpy(destination.data() + oldSize + written, buffer_.data() + begin_, take);
                begin_ += take;
                written += take;
            }
        }

    private:
        bool ReadByte(char& value) {
            if (begin_ == end_ && !Fill()) return false;
            value = buffer_[begin_++];
            return true;
        }

        bool Fill() {
            begin_ = end_ = 0;
            const int received = recv(socket_, buffer_.data(), static_cast<int>(buffer_.size()), 0);
            if (received == 0) return false;
            if (received == SOCKET_ERROR) throw HttpProtocolError(400, "HTTP client disconnected or timed out.");
            end_ = static_cast<size_t>(received);
            return true;
        }

        SOCKET socket_ = INVALID_SOCKET;
        std::array<char, 16 * 1024> buffer_{};
        size_t begin_ = 0;
        size_t end_ = 0;
    };

    static bool IsTokenChar(unsigned char c) noexcept {
        if ((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) return true;
        switch (c) {
        case '!': case '#': case '$': case '%': case '&': case '\'': case '*': case '+': case '-':
        case '.': case '^': case '_': case '`': case '|': case '~': return true;
        default: return false;
        }
    }

    static std::string Lower(std::string value) {
        std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });
        return value;
    }

    static std::string Trim(std::string_view value) {
        const auto first = value.find_first_not_of(" \t");
        if (first == std::string::npos) return {};
        const auto last = value.find_last_not_of(" \t");
        return std::string(value.substr(first, last - first + 1));
    }

    static bool ValidHeaderValue(const std::string& value) noexcept {
        return std::none_of(value.begin(), value.end(), [](unsigned char c) {
            return (c < 0x20 && c != '\t') || c == 0x7f;
        });
    }

    static size_t ParseLength(const std::string& value) {
        if (value.empty()) throw HttpProtocolError(400, "Content-Length is invalid.");
        size_t parsed = 0;
        const auto result = std::from_chars(value.data(), value.data() + value.size(), parsed, 10);
        if (result.ec != std::errc{} || result.ptr != value.data() + value.size())
            throw HttpProtocolError(400, "Content-Length is invalid.");
        if (parsed > MaximumBodyBytes) throw HttpProtocolError(413, "HTTP request body exceeds 64 MiB.");
        return parsed;
    }

    static bool ReadRequest(SOCKET socket, HttpRequest& request) {
        SocketReader reader(socket);
        size_t totalHeaderBytes = 0;
        std::string line;
        HttpStringWiper wipeLine{line};
        if (!reader.ReadLine(line, 8192)) return false;
        totalHeaderBytes += line.size() + 2;
        const auto firstSpace = line.find(' ');
        const auto secondSpace = firstSpace == std::string::npos ? firstSpace : line.find(' ', firstSpace + 1);
        if (firstSpace == std::string::npos || secondSpace == std::string::npos ||
            line.find(' ', secondSpace + 1) != std::string::npos)
            throw HttpProtocolError(400, "HTTP request line is invalid.");
        request.method = line.substr(0, firstSpace);
        const auto target = line.substr(firstSpace + 1, secondSpace - firstSpace - 1);
        const auto version = line.substr(secondSpace + 1);
        if (request.method.empty() || !std::all_of(request.method.begin(), request.method.end(),
                [](unsigned char c) { return IsTokenChar(c); }))
            throw HttpProtocolError(400, "HTTP method is invalid.");
        if (version != "HTTP/1.0" && version != "HTTP/1.1")
            throw HttpProtocolError(505, "Only HTTP/1.0 and HTTP/1.1 are supported.");
        if (target.empty() || (target.front() != '/' && !(request.method == "OPTIONS" && target == "*")) ||
            target.find('#') != std::string::npos)
            throw HttpProtocolError(400, "HTTP request target is invalid.");
        try { request.path = Wide(target); }
        catch (...) { throw HttpProtocolError(400, "HTTP request target is not valid UTF-8."); }

        for (;;) {
            HttpStringWiper wipeLine{line};
            if (!reader.ReadLine(line, 16 * 1024)) throw HttpProtocolError(400, "HTTP headers ended unexpectedly.");
            totalHeaderBytes += line.size() + 2;
            if (totalHeaderBytes > MaximumHeaderBytes) throw HttpProtocolError(431, "HTTP headers exceed 64 KiB.");
            if (line.empty()) break;
            if (request.headers.size() >= MaximumHeaderCount || line.front() == ' ' || line.front() == '\t')
                throw HttpProtocolError(431, "HTTP header count or formatting is invalid.");
            const auto colon = line.find(':');
            if (colon == std::string::npos || colon == 0)
                throw HttpProtocolError(400, "HTTP header is malformed.");
            auto name = line.substr(0, colon);
            if (!std::all_of(name.begin(), name.end(), [](unsigned char c) { return IsTokenChar(c); }))
                throw HttpProtocolError(400, "HTTP header name is invalid.");
            name = Lower(std::move(name));
            auto value = Trim(std::string_view(line).substr(colon + 1));
            HttpStringWiper wipeValue{value};
            if (!ValidHeaderValue(value)) throw HttpProtocolError(400, "HTTP header value is invalid.");
            const auto previous = request.headers.find(name);
            if (previous != request.headers.end()) {
                if (name == "content-length" || name == "transfer-encoding" || name == "host" || name == "authorization")
                    throw HttpProtocolError(400, "Duplicate framing, host, or authorization headers are not accepted.");
                previous->second += ", " + value;
            } else request.headers.emplace(std::move(name), std::move(value));
        }

        const auto contentLength = request.headers.find("content-length");
        const auto transferEncoding = request.headers.find("transfer-encoding");
        if (contentLength != request.headers.end() && transferEncoding != request.headers.end())
            throw HttpProtocolError(400, "Content-Length and Transfer-Encoding cannot be used together.");
        const auto expect = request.headers.find("expect");
        if (expect != request.headers.end()) {
            if (Lower(expect->second) != "100-continue") throw HttpProtocolError(417, "Expectation is not supported.");
            if ((contentLength != request.headers.end() && ParseLength(contentLength->second) != 0) ||
                transferEncoding != request.headers.end())
                SendSocketBytes(socket, "HTTP/1.1 100 Continue\r\n\r\n", 25);
        }

        if (contentLength != request.headers.end()) {
            const size_t length = ParseLength(contentLength->second);
            reader.ReadExact(request.body, length);
        } else if (transferEncoding != request.headers.end()) {
            if (Lower(transferEncoding->second) != "chunked")
                throw HttpProtocolError(501, "Only chunked request transfer encoding is supported.");
            for (;;) {
                if (!reader.ReadLine(line, 128)) throw HttpProtocolError(400, "Chunked body ended unexpectedly.");
                const auto extension = line.find(';');
                const auto sizeText = line.substr(0, extension);
                size_t chunkBytes = 0;
                const auto parsed = std::from_chars(sizeText.data(), sizeText.data() + sizeText.size(), chunkBytes, 16);
                if (sizeText.empty() || parsed.ec != std::errc{} || parsed.ptr != sizeText.data() + sizeText.size())
                    throw HttpProtocolError(400, "Chunk size is invalid.");
                if (!chunkBytes) {
                    size_t trailerBytes = 0;
                    size_t trailerCount = 0;
                    for (;;) {
                        if (!reader.ReadLine(line, 8192)) throw HttpProtocolError(400, "Chunk trailers ended unexpectedly.");
                        trailerBytes += line.size() + 2;
                        if (trailerBytes > 16 * 1024 || ++trailerCount > 64)
                            throw HttpProtocolError(431, "Chunk trailers are too large.");
                        if (line.empty()) break;
                        const auto colon = line.find(':');
                        if (colon == std::string::npos || colon == 0 || line.front() == ' ' || line.front() == '\t')
                            throw HttpProtocolError(400, "Chunk trailer is malformed.");
                    }
                    break;
                }
                if (chunkBytes > MaximumBodyBytes - request.body.size())
                    throw HttpProtocolError(413, "HTTP request body exceeds 64 MiB.");
                reader.ReadExact(request.body, chunkBytes);
                if (!reader.ReadLine(line, 1) || !line.empty())
                    throw HttpProtocolError(400, "Chunk data is not followed by CRLF.");
            }
        }
        return true;
    }

    static std::string Reason(USHORT status) {
        switch (status) {
        case 200: return "OK";
        case 201: return "Created";
        case 202: return "Accepted";
        case 204: return "No Content";
        case 206: return "Partial Content";
        case 301: return "Moved Permanently";
        case 302: return "Found";
        case 304: return "Not Modified";
        case 400: return "Bad Request";
        case 401: return "Unauthorized";
        case 403: return "Forbidden";
        case 404: return "Not Found";
        case 405: return "Method Not Allowed";
        case 409: return "Conflict";
        case 413: return "Payload Too Large";
        case 417: return "Expectation Failed";
        case 422: return "Unprocessable Content";
        case 429: return "Too Many Requests";
        case 431: return "Request Header Fields Too Large";
        case 500: return "Internal Server Error";
        case 501: return "Not Implemented";
        case 502: return "Bad Gateway";
        case 503: return "Service Unavailable";
        case 505: return "HTTP Version Not Supported";
        default: return "Response";
        }
    }

    static bool ValidHeaderName(const std::string& name) noexcept {
        return !name.empty() && std::all_of(name.begin(), name.end(),
            [](unsigned char c) { return IsTokenChar(c); });
    }

    static void SendResponse(SOCKET socket, HttpResponse response, bool head) {
        if (response.contentType.empty() || response.contentType.find_first_of("\r\n") != std::string::npos ||
            response.contentType.size() > 8192)
            throw std::runtime_error("The HTTP response content type is invalid.");
        if (head) response.stream = {};

        std::string headers = "HTTP/1.1 " + std::to_string(response.status) + " " + Reason(response.status) + "\r\n";
        headers += "Content-Type: " + response.contentType + "\r\nConnection: close\r\n";
        if (response.stream) headers += "Transfer-Encoding: chunked\r\n";
        else headers += "Content-Length: " + std::to_string(response.body.size()) + "\r\n";
        size_t count = 0;
        for (const auto& [name, value] : response.headers) {
            if (++count > MaximumHeaderCount || !ValidHeaderName(name) || !ValidHeaderValue(value) ||
                name.size() > 8192 || value.size() > 16 * 1024)
                continue;
            if (_stricmp(name.c_str(), "Connection") == 0 || _stricmp(name.c_str(), "Transfer-Encoding") == 0 ||
                _stricmp(name.c_str(), "Content-Length") == 0 || _stricmp(name.c_str(), "Content-Type") == 0)
                continue;
            headers += name + ": " + value + "\r\n";
        }
        headers += "\r\n";
        if (headers.size() > MaximumHeaderBytes) throw std::runtime_error("The HTTP response headers are too large.");
        SendSocketBytes(socket, headers.data(), headers.size());
        if (response.stream) {
            HttpResponseWriter writer(socket);
            response.stream(writer);
            writer.Finish();
        } else if (!head && !response.body.empty()) {
            SendSocketBytes(socket, response.body.data(), response.body.size());
        }
    }

    static void SendError(SOCKET socket, USHORT status, const char* message) noexcept {
        try {
            HttpResponse response;
            response.status = status;
            response.body = std::string("{\"error\":\"") + message + "\"}";
            SendResponse(socket, std::move(response), false);
        } catch (...) {}
    }

    bool RegisterClient(SOCKET client) {
        std::lock_guard<std::mutex> lock(clientsMutex_);
        if (!running_.load()) return false;
        clients_.insert(client);
        return true;
    }

    void UnregisterClient(SOCKET client) noexcept {
        std::lock_guard<std::mutex> lock(clientsMutex_);
        clients_.erase(client);
    }

    void Worker(SOCKET listener) noexcept {
        while (running_.load()) {
            const SOCKET client = accept(listener, nullptr, nullptr);
            if (client == INVALID_SOCKET) {
                if (!running_.load()) break;
                const int error = WSAGetLastError();
                if (error == WSAEINTR || error == WSAENOTSOCK || error == WSAEINVAL) break;
                continue;
            }
            if (!RegisterClient(client)) { closesocket(client); break; }
            const DWORD receiveTimeoutMs = 30000;
            setsockopt(client, SOL_SOCKET, SO_RCVTIMEO,
                       reinterpret_cast<const char*>(&receiveTimeoutMs), sizeof(receiveTimeoutMs));
            try {
                HttpRequest request;
                HttpAuthorizationWiper wipeAuthorization{request};
                if (ReadRequest(client, request)) {
                    const bool head = request.method == "HEAD";
                    auto response = handler_(std::move(request));
                    SendResponse(client, std::move(response), head);
                }
            } catch (const HttpProtocolError& error) {
                SendError(client, error.status, error.what());
            } catch (...) {
                SendError(client, 500, "Broker request failed");
            }
            shutdown(client, SD_BOTH);
            closesocket(client);
            UnregisterClient(client);
        }
    }

    std::atomic_bool running_{false};
    bool winsockInitialized_ = false;
    SOCKET listener_ = INVALID_SOCKET;
    unsigned short boundPort_ = 0;
    Handler handler_;
    std::vector<std::thread> threads_;
    std::mutex clientsMutex_;
    std::set<SOCKET> clients_;
};

} // namespace maya_broker
