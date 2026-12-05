#pragma once

#include "broker_secrets.h"
#include <winhttp.h>
#include <algorithm>
#include <atomic>
#include <iostream>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace maya_broker {

struct McpHttpReply {
    DWORD status = 0;
    std::string body;
};

inline McpHttpReply PostMcpRequest(unsigned short port, const std::wstring& accessKey,
                                   const std::string& body) {
    HINTERNET session = WinHttpOpen(L"Maya Win-Manager Broker MCP", WINHTTP_ACCESS_TYPE_NO_PROXY,
                                    WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!session) throw std::runtime_error("Windows could not open the local Broker MCP connection.");
    // Maya's Broker-only profile gives tools three hours: media jobs are capped
    // at two hours, with time left for cancellation and Maya restoration.
    WinHttpSetTimeouts(session, 5000, 5000, 15000, 3 * 60 * 60 * 1000);
    HINTERNET connection = WinHttpConnect(session, L"127.0.0.1", port, 0);
    HINTERNET request = connection ? WinHttpOpenRequest(connection, L"POST", L"/broker/mcp", nullptr,
        WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, 0) : nullptr;
    McpHttpReply reply;
    SecretText headers;
    headers.Reserve(128 + accessKey.size());
    headers.Append(L"Accept: application/json\r\nContent-Type: application/json\r\nAuthorization: Bearer ");
    headers.Append(accessKey);
    headers.Append(L"\r\n");
    const BOOL addedHeaders = request && WinHttpAddRequestHeaders(request, headers.Get().c_str(),
        static_cast<DWORD>(headers.Get().size()), WINHTTP_ADDREQ_FLAG_ADD);
    const BOOL requestSent = addedHeaders && WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
        body.empty() ? WINHTTP_NO_REQUEST_DATA : const_cast<char*>(body.data()),
        static_cast<DWORD>(body.size()), static_cast<DWORD>(body.size()), 0);
    headers.Clear();
    const BOOL sent = requestSent && WinHttpReceiveResponse(request, nullptr);
    if (sent) {
        DWORD size = sizeof(reply.status);
        WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                            WINHTTP_HEADER_NAME_BY_INDEX, &reply.status, &size, WINHTTP_NO_HEADER_INDEX);
        char buffer[16 * 1024];
        DWORD count = 0;
        constexpr size_t maximumResponse = 32 * 1024 * 1024;
        bool tooLarge = false;
        while (WinHttpReadData(request, buffer, sizeof(buffer), &count) && count) {
            if (reply.body.size() + count > maximumResponse) { tooLarge = true; break; }
            reply.body.append(buffer, count);
        }
        if (request) WinHttpCloseHandle(request);
        if (connection) WinHttpCloseHandle(connection);
        WinHttpCloseHandle(session);
        if (tooLarge) throw std::runtime_error("The Broker MCP response exceeded its size limit.");
        return reply;
    }
    if (request) WinHttpCloseHandle(request);
    if (connection) WinHttpCloseHandle(connection);
    WinHttpCloseHandle(session);
    if (!sent) throw std::runtime_error("Maya Broker is not reachable at its local API address.");
    return reply;
}

inline Json McpErrorResponse(const Json& request, int code, const std::string& message) {
    return Json{{"jsonrpc", "2.0"}, {"id", request.is_object() && request.contains("id")
        ? request["id"] : Json(nullptr)}, {"error", Json{{"code", code}, {"message", message}}}};
}

struct McpPendingRequest {
    Json id;
    std::string method;
    std::atomic_bool done{false};
    std::thread worker;
};

inline void WriteMcpLine(const Json& response) {
    static std::mutex outputMutex;
    std::lock_guard<std::mutex> lock(outputMutex);
    std::cout << response.dump() << '\n';
    std::cout.flush();
}

inline void SendMcpCancellation(unsigned short port, const std::wstring& key, const Json& id) noexcept {
    try {
        const Json notification{{"jsonrpc", "2.0"}, {"method", "notifications/cancelled"},
            {"params", Json{{"requestId", id}, {"reason", "MCP stdio closed"}}}};
        const auto reply = PostMcpRequest(port, key, notification.dump());
        if (reply.status < 200 || reply.status >= 300)
            std::cerr << "Maya Broker did not accept MCP shutdown cancellation (HTTP " << reply.status << ").\n";
    } catch (const std::exception& e) {
        std::cerr << "Maya Broker MCP shutdown cancellation failed: " << e.what() << '\n';
    } catch (...) {
        std::cerr << "Maya Broker MCP shutdown cancellation failed.\n";
    }
}

// The keyed entry lets protocol tests use a synthetic secret; production reads the key from Credential Manager.
inline int RunMcpStdioWithKey(unsigned short port, const std::wstring& accessKey) {
    if (!port || accessKey.empty()) return 2;
    try {
        std::string line;
        constexpr size_t maximumRequest = 32 * 1024 * 1024;
        constexpr size_t maximumPendingRequests = 4;
        std::vector<std::shared_ptr<McpPendingRequest>> pending;
        pending.reserve(maximumPendingRequests);
        struct PendingShutdown {
            unsigned short port;
            const std::wstring& key;
            std::vector<std::shared_ptr<McpPendingRequest>>& requests;
            ~PendingShutdown() {
                for (const auto& request : requests)
                    if (!request->done.load() && request->method == "tools/call")
                        SendMcpCancellation(port, key, request->id);
                for (const auto& request : requests)
                    if (request->worker.joinable()) request->worker.join();
            }
        } shutdown{port, accessKey, pending};
        const auto reapFinished = [&pending] {
            auto current = pending.begin();
            while (current != pending.end()) {
                if ((*current)->done.load()) {
                    if ((*current)->worker.joinable()) (*current)->worker.join();
                    current = pending.erase(current);
                } else ++current;
            }
        };
        while (std::getline(std::cin, line)) {
            reapFinished();
            while (!line.empty() && line.back() == '\r') line.pop_back();
            if (line.size() > maximumRequest) {
                WriteMcpLine(McpErrorResponse(Json::object(), -32600, "MCP request exceeded the Broker size limit."));
                continue;
            }
            const auto parsed = Json::parse(line, nullptr, false);
            if (!parsed.is_object() || parsed.value("jsonrpc", std::string()) != "2.0" ||
                !parsed.contains("method") || !parsed["method"].is_string()) {
                WriteMcpLine(McpErrorResponse(parsed, -32700, "Invalid JSON-RPC request."));
                continue;
            }
            if (!parsed.contains("id")) {
                // MCP cancellation notifications must reach the Broker while a
                // tools/call HTTP request is still waiting in another thread.
                try {
                    const auto reply = PostMcpRequest(port, accessKey, line);
                    if (reply.status < 200 || reply.status >= 300)
                        std::cerr << "Maya Broker rejected an MCP notification (HTTP " << reply.status << ").\n";
                } catch (const std::exception& e) {
                    std::cerr << "Maya Broker MCP notification failed: " << e.what() << '\n';
                }
                continue;
            }
            if (pending.size() >= maximumPendingRequests) {
                WriteMcpLine(McpErrorResponse(parsed, -32000, "Maya Broker MCP bridge is at its request limit."));
                continue;
            }

            auto request = std::make_shared<McpPendingRequest>();
            request->id = parsed["id"];
            request->method = parsed["method"].get<std::string>();
            const auto requestLine = line;
            try {
                pending.push_back(request);
            } catch (const std::exception&) {
                WriteMcpLine(McpErrorResponse(parsed, -32000, "Windows could not queue an MCP request worker."));
                continue;
            }
            try {
                request->worker = std::thread([request, port, accessKey, parsed, requestLine] {
                    Json response;
                    try {
                        const auto reply = PostMcpRequest(port, accessKey, requestLine);
                        if (reply.status != 200) {
                            response = McpErrorResponse(parsed, -32000, "Maya Broker rejected the MCP request (HTTP " +
                                std::to_string(reply.status) + ").");
                        } else {
                            response = Json::parse(reply.body, nullptr, false);
                            if (!response.is_object() || response.value("jsonrpc", std::string()) != "2.0" ||
                                !response.contains("id") || response["id"] != request->id)
                                response = McpErrorResponse(parsed, -32603, "Maya Broker returned an invalid MCP response.");
                        }
                    } catch (const std::exception& e) {
                        std::cerr << "Maya Broker MCP request failed: " << e.what() << '\n';
                        response = McpErrorResponse(parsed, -32000, "Maya Broker is temporarily unavailable.");
                    } catch (...) {
                        response = McpErrorResponse(parsed, -32603, "Maya Broker MCP request failed unexpectedly.");
                    }
                    WriteMcpLine(response);
                    request->done.store(true);
                });
            } catch (const std::exception&) {
                pending.pop_back();
                WriteMcpLine(McpErrorResponse(parsed, -32000, "Windows could not start an MCP request worker."));
            }
        }
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Maya Broker MCP bridge error: " << e.what() << '\n';
        return 2;
    }
}

inline int RunMcpStdio(unsigned short port) {
    if (!port) return 2;
    try {
        auto accessKey = BrokerAccessKeyStore().Ensure();
        return RunMcpStdioWithKey(port, accessKey.Get());
    } catch (const std::exception& e) {
        std::cerr << "Maya Broker MCP bridge error: " << e.what() << '\n';
        return 2;
    }
}

} // namespace maya_broker
