#include "../src/maya_proxy.h"
#include <atomic>
#include <iostream>
#include <stdexcept>

namespace {

void Require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

void Contains(const std::string& value, const std::string& needle, const char* message) {
    Require(value.find(needle) != std::string::npos, message);
}

std::string Request(unsigned short port, const std::string& bytes) {
    SOCKET socketHandle = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (socketHandle == INVALID_SOCKET) throw std::runtime_error("Test client socket creation failed.");
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    address.sin_port = htons(port);
    if (connect(socketHandle, reinterpret_cast<const sockaddr*>(&address), sizeof(address)) == SOCKET_ERROR) {
        closesocket(socketHandle);
        throw std::runtime_error("Test client could not connect to the isolated Broker proxy.");
    }
    maya_broker::SendSocketBytes(socketHandle, bytes.data(), bytes.size());
    shutdown(socketHandle, SD_SEND);
    std::string response;
    std::array<char, 4096> buffer{};
    for (;;) {
        const int received = recv(socketHandle, buffer.data(), static_cast<int>(buffer.size()), 0);
        if (received == 0) break;
        if (received == SOCKET_ERROR) {
            closesocket(socketHandle);
            throw std::runtime_error("Test client could not read the isolated proxy response.");
        }
        response.append(buffer.data(), static_cast<size_t>(received));
    }
    closesocket(socketHandle);
    return response;
}

}

int main() {
    WSADATA data{};
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) return 2;
    try {
        std::atomic_bool upstreamValidated = false;
        maya_broker::HttpServer upstream;
        upstream.Start(L"127.0.0.1", 0, [&](maya_broker::HttpRequest&& request) {
            Require(request.method == "POST", "The proxy changed the upstream HTTP method.");
            Require(request.path == L"/v1/chat/completions?stream=true", "The proxy did not preserve the path and query.");
            Require(request.headers.find("authorization") != request.headers.end() &&
                    request.headers.at("authorization") == "Bearer synthetic-test-key",
                    "The proxy did not forward the Authorization header.");
            Require(request.headers.find("content-type") != request.headers.end() &&
                    request.headers.at("content-type") == "application/json",
                    "The proxy did not forward Content-Type.");
            Require(request.headers.find("accept-encoding") == request.headers.end(),
                    "The proxy forwarded Accept-Encoding and could receive a compressed stream.");
            const auto connection = request.headers.find("connection");
            Require(connection == request.headers.end() || connection->second == "Keep-Alive",
                    "The client Connection: close header was forwarded instead of using WinHTTP's own connection policy.");
            Require(std::string(request.body.begin(), request.body.end()) == "{\"stream\":true}",
                    "The proxy changed the request body.");
            upstreamValidated.store(true);

            maya_broker::HttpResponse response;
            response.contentType = "text/event-stream";
            response.stream = [](maya_broker::HttpResponseWriter& writer) {
                constexpr char first[] = "data: {\"id\":\"offline\",\"choices\":[{\"delta\":{\"content\":\"ok\"}}]}\n\n";
                constexpr char final[] = "data: [DONE]\n\n";
                writer.Write(first, sizeof(first) - 1);
                writer.Write(final, sizeof(final) - 1);
            };
            return response;
        }, 1);

        maya_broker::HttpServer brokerProxy;
        brokerProxy.Start(L"127.0.0.1", 0, [&](maya_broker::HttpRequest&& request) {
            return maya_broker::ForwardMayaRequest(std::move(request), upstream.BoundPort());
        }, 1);

        const auto response = Request(brokerProxy.BoundPort(),
            "POST /v1/chat/completions?stream=true HTTP/1.1\r\n"
            "Host: localhost\r\n"
            "Authorization: Bearer synthetic-test-key\r\n"
            "Content-Type: application/json\r\n"
            "Accept-Encoding: gzip\r\n"
            "Content-Length: 15\r\n"
            "Connection: close\r\n\r\n"
            "{\"stream\":true}");

        Contains(response, "200 OK", "The proxied OpenAI-compatible request did not return HTTP 200.");
        Contains(response, "Content-Type: text/event-stream", "The proxy did not preserve the SSE content type.");
        Contains(response, "Transfer-Encoding: chunked", "The proxy did not stream the upstream response.");
        Contains(response, "data: {\"id\":\"offline\"", "The first SSE event did not reach the client.");
        Contains(response, "data: [DONE]", "The final SSE event did not reach the client.");
        Require(upstreamValidated.load(), "The isolated upstream did not validate the forwarded request.");

        brokerProxy.Stop();
        upstream.Stop();
        WSACleanup();
        std::cout << "Broker proxy smoke passed: auth/body/path forwarding, hop-header filtering, and streamed SSE response.\n";
        return 0;
    } catch (const std::exception& error) {
        WSACleanup();
        std::cerr << error.what() << '\n';
        return 1;
    }
}
