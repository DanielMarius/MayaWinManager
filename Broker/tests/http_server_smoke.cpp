#include "../src/http_server.h"
#include <iostream>

namespace {

void Require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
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
        throw std::runtime_error("Test client could not connect to the local Broker listener.");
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
            throw std::runtime_error("Test client could not read the Broker response.");
        }
        response.append(buffer.data(), static_cast<size_t>(received));
    }
    closesocket(socketHandle);
    return response;
}

void Contains(const std::string& value, const std::string& needle, const char* message) {
    Require(value.find(needle) != std::string::npos, message);
}

}

int main() {
    WSADATA data{};
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) return 2;
    try {
        const auto allZero = [](const std::string& value) {
            return std::all_of(value.begin(), value.end(), [](unsigned char c) { return c == 0; });
        };
        std::string transientHeader = "Authorization: Bearer synthetic";
        {
            maya_broker::HttpStringWiper wipe{transientHeader};
        }
        Require(allZero(transientHeader), "A temporary HTTP header string was not zeroed.");
        maya_broker::HttpRequest secretRequest;
        secretRequest.headers.emplace("authorization", "Bearer synthetic");
        {
            maya_broker::HttpAuthorizationWiper wipe{secretRequest};
        }
        Require(allZero(secretRequest.headers.at("authorization")),
                "The request Authorization value was not zeroed.");

        maya_broker::HttpServer server;
        server.Start(L"127.0.0.1", 0, [](maya_broker::HttpRequest&& request) {
            maya_broker::HttpResponse response;
            if (request.path == L"/auth-check") {
                response.contentType = "text/plain";
                response.body = request.headers.find("authorization") == request.headers.end() ? "missing" : "present";
            } else if (request.path == L"/stream") {
                response.contentType = "text/plain";
                response.stream = [](maya_broker::HttpResponseWriter& writer) {
                    writer.Write("one", 3);
                    writer.Write("two", 3);
                };
            } else {
                response.body = request.method + "|" + Utf8(request.path) + "|" +
                    std::string(request.body.begin(), request.body.end());
            }
            return response;
        }, 2);
        const auto port = server.BoundPort();
        Require(port != 0, "Ephemeral local listener did not publish its bound port.");

        auto response = Request(port,
            "GET /echo?x=1 HTTP/1.1\r\nHost: localhost\r\nConnection: close\r\n\r\n");
        Contains(response, "200 OK", "GET did not return HTTP 200.");
        Contains(response, "GET|/echo?x=1|", "GET path/query were not preserved.");

        response = Request(port,
            "GET /auth-check HTTP/1.1\r\nHost: localhost\r\nAuthorization: Bearer synthetic\r\nConnection: close\r\n\r\n");
        Contains(response, "present", "A single Authorization header was not parsed.");
        Require(response.find("synthetic") == std::string::npos,
                "The Authorization value was reflected in the HTTP response.");

        response = Request(port,
            "POST /echo HTTP/1.1\r\nHost: localhost\r\nContent-Length: 3\r\n\r\nabc");
        Contains(response, "POST|/echo|abc", "Content-Length request body was not read.");

        response = Request(port,
            "POST /echo HTTP/1.1\r\nHost: localhost\r\nTransfer-Encoding: chunked\r\n\r\n3\r\nabc\r\n0\r\n\r\n");
        Contains(response, "POST|/echo|abc", "Chunked request body was not decoded.");

        response = Request(port, "GET /stream HTTP/1.1\r\nHost: localhost\r\n\r\n");
        Contains(response, "Transfer-Encoding: chunked", "Streamed response was not framed as chunked.");
        Contains(response, "3\r\none\r\n3\r\ntwo\r\n0\r\n\r\n", "Streamed response chunks were corrupted.");

        response = Request(port, "HEAD /echo HTTP/1.1\r\nHost: localhost\r\n\r\n");
        Contains(response, "Content-Length: 11", "HEAD did not preserve response length.");
        Require(response.find("HEAD|/echo|") == std::string::npos, "HEAD unexpectedly returned a body.");

        response = Request(port,
            "POST /echo HTTP/1.1\r\nHost: localhost\r\nContent-Length: 0\r\nContent-Length: 0\r\n\r\n");
        Contains(response, "400 Bad Request", "Duplicate Content-Length was not rejected.");

        response = Request(port,
            "GET /echo HTTP/1.1\r\nHost: localhost\r\nAuthorization: Bearer synthetic\r\nauthorization: Bearer synthetic\r\n\r\n");
        Contains(response, "400 Bad Request", "Duplicate Authorization headers were not rejected.");
        Require(response.find("synthetic") == std::string::npos,
                "A rejected Authorization value was reflected in the HTTP response.");

        response = Request(port, std::string("GET /") + static_cast<char>(0xff) + " HTTP/1.1\r\nHost: localhost\r\n\r\n");
        Contains(response, "400 Bad Request", "Invalid UTF-8 request target was not rejected cleanly.");

        server.Stop();
        WSACleanup();
        std::cout << "Broker HTTP smoke passed: loopback bind, query, fixed body, chunked body, streamed response, HEAD, and duplicate-length rejection.\n";
        return 0;
    } catch (const std::exception& error) {
        WSACleanup();
        std::cerr << error.what() << '\n';
        return 1;
    }
}
