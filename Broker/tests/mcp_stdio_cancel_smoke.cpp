#include "../src/http_server.h"
#include "../src/mcp_stdio.h"
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <iostream>
#include <mutex>
#include <sstream>
#include <stdexcept>

namespace {

void Require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

class StreamRedirect {
public:
    StreamRedirect(std::istream& input, std::ostream& output)
        : oldInput_(std::cin.rdbuf(input.rdbuf())), oldOutput_(std::cout.rdbuf(output.rdbuf())) {}
    ~StreamRedirect() {
        std::cin.rdbuf(oldInput_);
        std::cin.clear();
        std::cout.rdbuf(oldOutput_);
        std::cout.clear();
    }
private:
    std::streambuf* oldInput_;
    std::streambuf* oldOutput_;
};

}

int main() {
    WSADATA data{};
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) return 2;
    try {
        std::mutex mutex;
        std::condition_variable changed;
        bool cancellationSeen = false;
        bool callSeen = false;
        std::atomic_bool authorizationValid{true};

        maya_broker::HttpServer fakeBroker;
        fakeBroker.Start(L"127.0.0.1", 0, [&](maya_broker::HttpRequest&& request) {
            Require(request.method == "POST" && request.path == L"/broker/mcp",
                    "The stdio bridge used an unexpected local endpoint.");
            const auto authorization = request.headers.find("authorization");
            if (authorization == request.headers.end() || authorization->second != "Bearer synthetic-test-key")
                authorizationValid.store(false);
            const std::string text(request.body.begin(), request.body.end());
            const auto message = Json::parse(text, nullptr, false);
            Require(message.is_object(), "The stdio bridge sent invalid JSON.");

            if (message.value("method", std::string()) == "notifications/cancelled") {
                const auto params = message.value("params", Json::object());
                Require(params.value("requestId", Json()) == Json("call-42"),
                        "The cancellation notification lost the original request ID.");
                {
                    std::lock_guard<std::mutex> lock(mutex);
                    cancellationSeen = true;
                }
                changed.notify_all();
                maya_broker::HttpResponse response;
                response.status = 202;
                response.body = "{}";
                return response;
            }

            Require(message.value("method", std::string()) == "tools/call",
                    "The stdio bridge sent an unexpected request method.");
            Require(message.value("id", Json()) == Json("call-42"),
                    "The media call did not retain its request ID.");
            {
                std::unique_lock<std::mutex> lock(mutex);
                callSeen = true;
                if (!changed.wait_for(lock, std::chrono::seconds(5), [&] { return cancellationSeen; }))
                    throw std::runtime_error("The stdio bridge did not cancel its pending Broker request.");
            }
            maya_broker::HttpResponse response;
            response.contentType = "application/json";
            response.body = Json{{"jsonrpc", "2.0"}, {"id", "call-42"},
                {"result", Json{{"isError", true}, {"content", Json::array()}}}}.dump();
            return response;
        }, 2);

        std::istringstream input(
            R"({"jsonrpc":"2.0","id":"call-42","method":"tools/call","params":{"name":"media_generation","arguments":{}}})" "\n"
            R"({"jsonrpc":"2.0","method":"notifications/cancelled","params":{"requestId":"call-42","reason":"test"}})" "\n");
        std::ostringstream output;
        int bridgeStatus = -1;
        {
            StreamRedirect redirect(input, output);
            bridgeStatus = maya_broker::RunMcpStdioWithKey(fakeBroker.BoundPort(), L"synthetic-test-key");
        }

        Require(bridgeStatus == 0, "The stdio bridge returned an error for a valid cancellation flow.");
        Require(callSeen && cancellationSeen, "The fake Broker did not see both the tool call and its cancellation.");
        Require(authorizationValid.load(), "The bridge did not use only the synthetic test credential.");
        std::istringstream responses(output.str());
        std::string line;
        bool matchingResponse = false;
        while (std::getline(responses, line)) {
            const auto value = Json::parse(line, nullptr, false);
            if (value.is_object() && value.value("id", Json()) == Json("call-42") &&
                value.contains("result") && value["result"].value("isError", false)) {
                matchingResponse = true;
                break;
            }
        }
        Require(matchingResponse, "The cancelled tool call did not return its matching response ID.");

        fakeBroker.Stop();
        WSACleanup();
        std::cout << "MCP stdio cancellation smoke passed: synthetic key, matching request ID, and cancellation forwarding.\n";
        return 0;
    } catch (const std::exception& error) {
        WSACleanup();
        std::cerr << error.what() << '\n';
        return 1;
    }
}
