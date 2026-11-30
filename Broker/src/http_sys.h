#pragma once

#include <http.h>
#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cctype>
#include <cstdio>
#include <functional>
#include <limits>
#include <map>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace maya_broker {

struct HttpRequest {
    HTTP_REQUEST_ID id = HTTP_NULL_ID;
    std::string method;
    std::wstring path;
    std::map<std::string, std::string> headers;
    std::vector<char> body;
};

struct HttpResponse {
    USHORT status = 200;
    std::string contentType = "application/json; charset=utf-8";
    std::vector<std::pair<std::string, std::string>> headers;
    std::string body;
    std::function<void(class HttpResponseWriter&)> stream;
};

class HttpResponseWriter {
public:
    HttpResponseWriter(HANDLE queue, HTTP_REQUEST_ID request) : queue_(queue), request_(request) {}

    void Write(const char* bytes, size_t size) const {
        if (!size) return;
        char prefix[32]{};
        const int n = sprintf_s(prefix, "%zx\r\n", size);
        if (n <= 0) throw std::runtime_error("Could not frame the streamed HTTP response.");
        Send(prefix, static_cast<size_t>(n), HTTP_SEND_RESPONSE_FLAG_MORE_DATA);
        Send(bytes, size, HTTP_SEND_RESPONSE_FLAG_MORE_DATA);
        Send("\r\n", 2, HTTP_SEND_RESPONSE_FLAG_MORE_DATA);
    }

    void Finish() const {
        Send("0\r\n\r\n", 5, HTTP_SEND_RESPONSE_FLAG_DISCONNECT);
    }

private:
    void Send(const char* bytes, size_t size, ULONG flags) const {
        if (size > ULONG_MAX) throw std::runtime_error("A streamed HTTP response chunk is too large.");
        HTTP_DATA_CHUNK chunk{};
        chunk.DataChunkType = HttpDataChunkFromMemory;
        chunk.FromMemory.pBuffer = const_cast<PVOID>(static_cast<const void*>(bytes));
        chunk.FromMemory.BufferLength = static_cast<ULONG>(size);
        const ULONG result = HttpSendResponseEntityBody(queue_, request_, flags, 1, &chunk,
                                                       nullptr, nullptr, 0, nullptr, nullptr);
        if (result != NO_ERROR) throw std::runtime_error("The HTTP client disconnected during a streamed response.");
    }

    HANDLE queue_ = INVALID_HANDLE_VALUE;
    HTTP_REQUEST_ID request_ = HTTP_NULL_ID;
};

class HttpSysServer {
public:
    using Handler = std::function<HttpResponse(HttpRequest&&)>;

    HttpSysServer() = default;
    HttpSysServer(const HttpSysServer&) = delete;
    HttpSysServer& operator=(const HttpSysServer&) = delete;
    ~HttpSysServer() { Stop(); }

    void Start(const std::wstring& urlPrefix, Handler handler, size_t workers = 4) {
        if (running_.load()) throw std::runtime_error("The Broker HTTP listener is already running.");
        if (urlPrefix.rfind(L"http://", 0) != 0 || urlPrefix.back() != L'/' || !handler || workers < 2 || workers > 16)
            throw std::runtime_error("The Broker HTTP listener configuration is invalid.");

        const auto init = HttpInitialize(HTTPAPI_VERSION_2, HTTP_INITIALIZE_SERVER, nullptr);
        if (init != NO_ERROR) throw std::runtime_error("Windows HTTP Server API initialization failed (" + std::to_string(init) + ").");
        initialized_ = true;
        auto fail = [this](ULONG error, const char* operation) {
            Stop();
            throw std::runtime_error(std::string(operation) + " failed (" + std::to_string(error) + ").");
        };

        ULONG error = HttpCreateServerSession(HTTPAPI_VERSION_2, &session_, 0);
        if (error != NO_ERROR) fail(error, "HTTP server session creation");
        error = HttpCreateUrlGroup(session_, &urlGroup_, 0);
        if (error != NO_ERROR) fail(error, "HTTP URL group creation");
        error = HttpCreateRequestQueue(HTTPAPI_VERSION_2, nullptr, nullptr, 0, &queue_);
        if (error != NO_ERROR) fail(error, "HTTP request queue creation");

        HTTP_BINDING_INFO binding{};
        binding.Flags.Present = TRUE;
        binding.RequestQueueHandle = queue_;
        error = HttpSetUrlGroupProperty(urlGroup_, HttpServerBindingProperty, &binding, sizeof(binding));
        if (error != NO_ERROR) fail(error, "HTTP request queue binding");
        error = HttpAddUrlToUrlGroup(urlGroup_, urlPrefix.c_str(), 0, 0);
        if (error != NO_ERROR) fail(error, "HTTP listener registration");
        prefix_ = urlPrefix;
        handler_ = std::move(handler);
        running_.store(true);
        threads_.reserve(workers);
        for (size_t i = 0; i < workers; ++i) threads_.emplace_back([this] { Worker(); });
    }

    void Stop() noexcept {
        if (!initialized_ && queue_ == INVALID_HANDLE_VALUE && session_ == HTTP_NULL_ID) return;
        running_.store(false);
        if (queue_ != INVALID_HANDLE_VALUE) HttpShutdownRequestQueue(queue_);
        for (auto& thread : threads_) if (thread.joinable()) thread.join();
        threads_.clear();
        if (urlGroup_ != HTTP_URL_GROUP_ID()) {
            if (!prefix_.empty()) HttpRemoveUrlFromUrlGroup(urlGroup_, prefix_.c_str(), 0);
            HttpCloseUrlGroup(urlGroup_);
            urlGroup_ = HTTP_URL_GROUP_ID();
        }
        if (session_ != HTTP_SERVER_SESSION_ID()) {
            HttpCloseServerSession(session_);
            session_ = HTTP_SERVER_SESSION_ID();
        }
        if (queue_ != INVALID_HANDLE_VALUE) {
            CloseHandle(queue_);
            queue_ = INVALID_HANDLE_VALUE;
        }
        if (initialized_) {
            HttpTerminate(HTTP_INITIALIZE_SERVER, nullptr);
            initialized_ = false;
        }
        prefix_.clear();
        handler_ = {};
    }

private:
    static std::string HeaderValue(const HTTP_KNOWN_HEADER& header) {
        return header.pRawValue && header.RawValueLength
            ? std::string(header.pRawValue, header.RawValueLength) : std::string();
    }

    static void AddKnown(HttpRequest& out, const HTTP_REQUEST* request, HTTP_HEADER_ID id, const char* name) {
        const auto value = HeaderValue(request->Headers.KnownHeaders[id]);
        if (!value.empty()) out.headers.emplace(name, value);
    }

    static HttpRequest DecodeRequest(const HTTP_REQUEST* request) {
        HttpRequest out;
        out.id = request->RequestId;
        switch (request->Verb) {
        case HttpVerbGET: out.method = "GET"; break;
        case HttpVerbPOST: out.method = "POST"; break;
        case HttpVerbPUT: out.method = "PUT"; break;
        case HttpVerbDELETE: out.method = "DELETE"; break;
        case HttpVerbHEAD: out.method = "HEAD"; break;
        case HttpVerbOPTIONS: out.method = "OPTIONS"; break;
        default:
            if (request->Verb == HttpVerbUnknown && request->pUnknownVerb && request->UnknownVerbLength)
                out.method.assign(request->pUnknownVerb, request->UnknownVerbLength);
            break;
        }
        if (request->CookedUrl.pAbsPath && request->CookedUrl.AbsPathLength)
            out.path.assign(request->CookedUrl.pAbsPath, request->CookedUrl.AbsPathLength / sizeof(wchar_t));
        if (request->CookedUrl.pQueryString && request->CookedUrl.QueryStringLength)
            out.path.append(request->CookedUrl.pQueryString,
                            request->CookedUrl.QueryStringLength / sizeof(wchar_t));

        AddKnown(out, request, HttpHeaderAuthorization, "authorization");
        AddKnown(out, request, HttpHeaderContentType, "content-type");
        AddKnown(out, request, HttpHeaderAccept, "accept");
        AddKnown(out, request, HttpHeaderAcceptEncoding, "accept-encoding");
        AddKnown(out, request, HttpHeaderAcceptLanguage, "accept-language");
        AddKnown(out, request, HttpHeaderCookie, "cookie");
        AddKnown(out, request, HttpHeaderHost, "host");
        AddKnown(out, request, HttpHeaderReferer, "referer");
        AddKnown(out, request, HttpHeaderUserAgent, "user-agent");
        AddKnown(out, request, HttpHeaderContentLength, "content-length");

        for (USHORT i = 0; i < request->Headers.UnknownHeaderCount; ++i) {
            const auto& h = request->Headers.pUnknownHeaders[i];
            if (!h.pName || !h.NameLength || !h.pRawValue || !h.RawValueLength) continue;
            std::string name(h.pName, h.NameLength);
            std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            const std::string value(h.pRawValue, h.RawValueLength);
            if (name.empty() || name.find_first_of("\r\n:") != std::string::npos ||
                value.find_first_of("\r\n") != std::string::npos) continue;
            out.headers.emplace(std::move(name), value);
        }
        return out;
    }

    bool ReadBody(HttpRequest& request) const {
        constexpr size_t maximumBody = 64 * 1024 * 1024;
        const auto length = request.headers.find("content-length");
        if (length != request.headers.end()) {
            try {
                size_t consumed = 0;
                const auto parsed = std::stoull(length->second, &consumed);
                if (consumed != length->second.size()) return false;
                if (parsed > maximumBody) return false;
                request.body.reserve(static_cast<size_t>(parsed));
            } catch (...) { throw std::runtime_error("The HTTP request has an invalid Content-Length."); }
        }
        std::vector<char> buffer(64 * 1024);
        for (;;) {
            ULONG bytes = 0;
            const ULONG result = HttpReceiveRequestEntityBody(queue_, request.id, 0, buffer.data(),
                static_cast<ULONG>(buffer.size()), &bytes, nullptr);
            if (result == ERROR_HANDLE_EOF) {
                if (bytes && request.body.size() + bytes <= maximumBody)
                    request.body.insert(request.body.end(), buffer.begin(), buffer.begin() + bytes);
                else if (bytes) return false;
                break;
            }
            if (result != NO_ERROR) throw std::runtime_error("The Broker could not read the HTTP request body (" + std::to_string(result) + ").");
            if (!bytes) break;
            if (request.body.size() + bytes > maximumBody) return false;
            request.body.insert(request.body.end(), buffer.begin(), buffer.begin() + bytes);
        }
        return true;
    }

    static std::string Reason(USHORT status) {
        switch (status) {
        case 200: return "OK";
        case 202: return "Accepted";
        case 204: return "No Content";
        case 400: return "Bad Request";
        case 401: return "Unauthorized";
        case 403: return "Forbidden";
        case 404: return "Not Found";
        case 405: return "Method Not Allowed";
        case 409: return "Conflict";
        case 413: return "Payload Too Large";
        case 415: return "Unsupported Media Type";
        case 429: return "Too Many Requests";
        case 500: return "Internal Server Error";
        case 503: return "Service Unavailable";
        default: return "Response";
        }
    }

    void SendResponse(HTTP_REQUEST_ID id, HttpResponse response, bool head) const {
        if (!response.stream && response.body.size() > ULONG_MAX)
            throw std::runtime_error("The HTTP response exceeds the Windows Server API limit.");
        if (response.contentType.size() > USHRT_MAX)
            throw std::runtime_error("The HTTP response content type is too large.");
        if (head) response.stream = {};
        HTTP_RESPONSE native{};
        native.Version.MajorVersion = 1;
        native.Version.MinorVersion = 1;
        native.StatusCode = response.status;
        auto reason = Reason(response.status);
        native.pReason = reason.c_str();
        native.ReasonLength = static_cast<USHORT>(reason.size());
        native.Headers.KnownHeaders[HttpHeaderContentType].pRawValue = response.contentType.c_str();
        native.Headers.KnownHeaders[HttpHeaderContentType].RawValueLength = static_cast<USHORT>(response.contentType.size());
        native.Headers.KnownHeaders[HttpHeaderConnection].pRawValue = "close";
        native.Headers.KnownHeaders[HttpHeaderConnection].RawValueLength = 5;

        std::vector<std::pair<std::string, std::string>> headers = std::move(response.headers);
        headers.emplace_back("Connection", "close");
        std::string contentLength;
        if (response.stream) {
            native.Headers.KnownHeaders[HttpHeaderTransferEncoding].pRawValue = "chunked";
            native.Headers.KnownHeaders[HttpHeaderTransferEncoding].RawValueLength = 7;
            headers.emplace_back("Transfer-Encoding", "chunked");
        }
        else {
            contentLength = std::to_string(response.body.size());
            native.Headers.KnownHeaders[HttpHeaderContentLength].pRawValue = contentLength.c_str();
            native.Headers.KnownHeaders[HttpHeaderContentLength].RawValueLength = static_cast<USHORT>(contentLength.size());
        }
        std::vector<HTTP_UNKNOWN_HEADER> extra;
        std::vector<std::string> names, values;
        names.reserve(headers.size()); values.reserve(headers.size()); extra.reserve(headers.size());
        for (const auto& [name, value] : headers) {
            if (name.empty() || name.find_first_of("\r\n:") != std::string::npos ||
                value.find_first_of("\r\n") != std::string::npos ||
                name.size() > USHRT_MAX || value.size() > USHRT_MAX ||
                _stricmp(name.c_str(), "Connection") == 0 || _stricmp(name.c_str(), "Transfer-Encoding") == 0 ||
                _stricmp(name.c_str(), "Content-Length") == 0 || _stricmp(name.c_str(), "Content-Type") == 0)
                continue;
            names.push_back(name); values.push_back(value);
        }
        for (size_t i = 0; i < names.size(); ++i) {
            HTTP_UNKNOWN_HEADER h{};
            h.pName = names[i].data(); h.NameLength = static_cast<USHORT>(names[i].size());
            h.pRawValue = values[i].data(); h.RawValueLength = static_cast<USHORT>(values[i].size());
            extra.push_back(h);
        }
        native.Headers.UnknownHeaderCount = static_cast<USHORT>(extra.size());
        native.Headers.pUnknownHeaders = extra.empty() ? nullptr : extra.data();

        const bool hasBody = !head && !response.stream && !response.body.empty();
        HTTP_DATA_CHUNK body{};
        if (hasBody) {
            body.DataChunkType = HttpDataChunkFromMemory;
            body.FromMemory.pBuffer = response.body.data();
            body.FromMemory.BufferLength = static_cast<ULONG>(response.body.size());
        }
        const ULONG flags = response.stream || hasBody ? HTTP_SEND_RESPONSE_FLAG_MORE_DATA : HTTP_SEND_RESPONSE_FLAG_DISCONNECT;
        const ULONG sent = HttpSendHttpResponse(queue_, id, flags, &native, nullptr, nullptr,
            nullptr, 0, nullptr, nullptr);
        if (sent != NO_ERROR) throw std::runtime_error("The Broker could not send the HTTP response headers.");
        if (hasBody) {
            const ULONG bodySent = HttpSendResponseEntityBody(queue_, id, HTTP_SEND_RESPONSE_FLAG_DISCONNECT,
                1, &body, nullptr, nullptr, 0, nullptr, nullptr);
            if (bodySent != NO_ERROR) throw std::runtime_error("The Broker could not send the HTTP response body.");
        } else if (response.stream) {
            HttpResponseWriter writer(queue_, id);
            try {
                response.stream(writer);
                writer.Finish();
            } catch (...) {
                HttpCancelHttpRequest(queue_, id, nullptr);
                throw;
            }
        }
    }

    void Worker() noexcept {
        constexpr size_t requestBytes = 128 * 1024;
        std::vector<std::max_align_t> storage((requestBytes + sizeof(std::max_align_t) - 1) / sizeof(std::max_align_t));
        while (running_.load()) {
            ULONG bytes = 0;
            auto* native = reinterpret_cast<PHTTP_REQUEST>(storage.data());
            const ULONG result = HttpReceiveHttpRequest(queue_, HTTP_NULL_ID, 0, native,
                static_cast<ULONG>(storage.size() * sizeof(std::max_align_t)), &bytes, nullptr);
            if (!running_.load()) break;
            if (result != NO_ERROR) {
                if (result == ERROR_OPERATION_ABORTED || result == ERROR_INVALID_HANDLE) break;
                continue;
            }
            const auto requestId = native->RequestId;
            try {
                auto request = DecodeRequest(native);
                if (!ReadBody(request)) {
                    HttpResponse tooLarge;
                    tooLarge.status = 413;
                    tooLarge.body = R"({"error":"request body exceeds 64 MiB"})";
                    SendResponse(requestId, std::move(tooLarge), request.method == "HEAD");
                    continue;
                }
                auto response = handler_(std::move(request));
                SendResponse(requestId, std::move(response), native->Verb == HttpVerbHEAD);
            } catch (const std::exception&) {
                HttpResponse error;
                error.status = 500;
                error.body = R"({"error":"Broker request failed"})";
                try { SendResponse(requestId, std::move(error), native->Verb == HttpVerbHEAD); } catch (...) {}
            } catch (...) {}
        }
    }

    std::atomic_bool running_{false};
    bool initialized_ = false;
    HTTP_SERVER_SESSION_ID session_ = HTTP_SERVER_SESSION_ID();
    HTTP_URL_GROUP_ID urlGroup_ = HTTP_URL_GROUP_ID();
    HANDLE queue_ = INVALID_HANDLE_VALUE;
    std::wstring prefix_;
    Handler handler_;
    std::vector<std::thread> threads_;
};

} // namespace maya_broker
