#include <winsock2.h>
#include "maya_agent_host_tools.h"
#include "maya_agent_catalog.h"
#include <cassert>
#include <thread>
#include <fstream>
#include <iostream>

namespace {
void Check(bool ok, const char *why) { if (!ok) throw std::runtime_error(why); }
template<class F> void Reject(F f, const char *why) {
    try { f(); } catch (const std::exception &) { return; }
    throw std::runtime_error(why);
}
// A loopback-only server owned by this test. No external service or Maya process is touched.
struct FixtureServer {
    SOCKET listener = INVALID_SOCKET;
    std::atomic_bool done{false};
    std::thread thread;
    unsigned short port = 0;
    FixtureServer() {
        WSADATA data{}; Check(WSAStartup(MAKEWORD(2, 2), &data) == 0, "WSA startup");
        listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        Check(listener != INVALID_SOCKET, "socket");
        sockaddr_in addr{}; addr.sin_family = AF_INET; addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        Check(bind(listener, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) == 0, "bind");
        Check(listen(listener, 4) == 0, "listen");
        int len = sizeof(addr); Check(getsockname(listener, reinterpret_cast<sockaddr *>(&addr), &len) == 0, "port");
        port = ntohs(addr.sin_port);
        thread = std::thread([this] {
            while (!done.load()) {
                fd_set fds; FD_ZERO(&fds); FD_SET(listener, &fds);
                timeval timeout{0, 100000};
                if (select(0, &fds, nullptr, nullptr, &timeout) <= 0) continue;
                SOCKET client = accept(listener, nullptr, nullptr);
                if (client == INVALID_SOCKET) continue;
                DWORD ms = 3000; setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<char *>(&ms), sizeof(ms));
                std::string request; char buf[4096];
                for (;;) {
                    int n = recv(client, buf, sizeof(buf), 0);
                    if (n <= 0 || request.size() + n > 20000) break;
                    request.append(buf, n);
                    auto split = request.find("\r\n\r\n");
                    if (split == std::string::npos) continue;
                    auto length = request.find("Content-Length: ");
                    size_t expected = 0;
                    if (length != std::string::npos) {
                        try { expected = std::stoul(request.substr(length + 16)); } catch (...) { break; }
                    }
                    if (request.size() >= split + 4 + expected) break;
                }
                std::string body = request.rfind("GET /health ", 0) == 0
                    ? R"({"status":"ok"})" : R"({"data":[{"embedding":[1,0,0]}]})";
                std::string response = "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nConnection: close\r\nContent-Length: "
                    + std::to_string(body.size()) + "\r\n\r\n" + body;
                size_t sent = 0;
                while (sent < response.size()) {
                    int n = send(client, response.data() + sent, static_cast<int>(response.size() - sent), 0);
                    if (n <= 0) break;
                    sent += n;
                }
                closesocket(client);
            }
        });
    }
    ~FixtureServer() {
        done = true;
        if (thread.joinable()) thread.join();
        if (listener != INVALID_SOCKET) closesocket(listener);
        WSACleanup();
    }
};
}
int wmain(int argc, wchar_t **argv) {
    try {
        using namespace maya_agent_host;
        Check(argc == 2, "usage: host-tests fresh-fixture-directory");
        const fs::path root(argv[1]);
        Check(fs::is_directory(root), "fixture directory");
        Check(ToolSchemas().size() == 7, "schemas");
        maya_agent_catalog::Registry registry;
        for (const auto &schema : ToolSchemas()) Check(registry.AddOpenAi(schema, maya_agent_catalog::Kind::host), "register");
        Check(maya_agent_catalog::RequiresApprovalForAccess(maya_agent_catalog::Kind::host, "process_manage", "full"), "lifecycle approval");
        Check(SafeTarget("dani@192.168.1.9") && SafeTarget("dani@example.org") && SafeTarget("dani@8.8.8.8") &&
              !SafeTarget("-x@127.0.0.1") && !SafeTarget("dani@host;command") && !SafeTarget("dani@-option"), "SSH target");
        Check(maya_agent_catalog::RequiresApprovalForAccess(maya_agent_catalog::Kind::host, "ssh_connect", "normal") && !maya_agent_catalog::RequiresApprovalForAccess(maya_agent_catalog::Kind::host, "ssh_connect", "full"), "SSH access policy");
        Validate("ssh_connect", Json{{"target","dani@example.org"},{"port",2222}});
        Reject([] { Validate("ssh_connect", Json{{"target","dani@example.org"},{"password","secret"}}); }, "no model passwords");
        Reject([] { Validate("ssh_connect", Json{{"target","dani@example.org"},{"port",65536}}); }, "invalid SSH port");
        Check(SafeDirectory("/home/daniel/tmp") && !SafeDirectory("/home/daniel/../etc"), "SSH directory");
        Check(SafeWindowsDirectory("C:\\work") && SafeWindowsDirectory("D:/work") &&
              !SafeWindowsDirectory("C:/../other") && !SafeWindowsDirectory("\\\\server\\share"), "Windows SSH directory");
        Validate("ssh_exec", Json{{"target","dani@192.168.1.9"},{"command","id"},{"sudo",true}});
        Reject([] { Validate("ssh_exec", Json{{"target","dani@192.168.1.9"},{"command","id"},{"sudo","yes"}}); }, "invalid sudo");
        Reject([] { Validate("ssh_exec", Json{{"target","dani@192.168.1.9"},{"command","id\nwhoami"}}); }, "multiline command");
        Check(PowerShellEncoded("Get-Date", "C:/work").find("powershell.exe") == 0, "Windows SSH command");
        Validate("system_metrics", Json::object());
        Validate("http_request", Json{{"method","GET"},{"path","/health"}});
        Reject([] { Validate("http_request", Json{{"method","GET"},{"path","//example.org"}}); }, "external path");
        Reject([] { Validate("local_semantic", Json{{"action","index"},{"paths",Json::array({"../secret"})}}); }, "traversal");
        Reject([] { Validate("process_manage", Json{{"action","kill"}}); }, "arbitrary process");
        Check(Processes("maya_agent_host_tests").find("maya_agent_host_tests") != std::string::npos, "process list");
        std::atomic_bool cancelled{false}; std::atomic<HINTERNET> active{nullptr};
        const auto metrics = Json::parse(Metrics(root, cancelled));
        Check(metrics.at("ram_total_bytes").get<uint64_t>() > 0 && metrics.at("disk_total_bytes").get<uint64_t>() > 0, "metrics");
        const auto file = root / L"sample.txt";
        HANDLE h = CreateFileW(file.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
        Check(h != INVALID_HANDLE_VALUE, "fresh fixture file");
        const std::string content = "A local example about video analysis."; DWORD written = 0;
        BOOL ok = WriteFile(h, content.data(), static_cast<DWORD>(content.size()), &written, nullptr);
        CloseHandle(h); Check(ok && written == content.size(), "write fixture");
        FixtureServer server;
        const auto origin = "http://127.0.0.1:" + std::to_string(server.port);
        const auto health = Http(Json{{"method","GET"},{"path","/health"}}, origin, active, cancelled);
        Check(health.find("\"status\":\"ok\"") != std::string::npos, "HTTP health");
        Json settings{{"workspace", Utf8(root.wstring())},{"host_http_origin",origin},{"host_embedding_model","fixture"}};
        Check(LocalSemantic(Json{{"action","index"},{"paths",Json::array({"sample.txt"})}}, settings, active, cancelled, root).find("Encrypted") != std::string::npos, "index");
        Check(LocalSemantic(Json{{"action","search"},{"query","video"}}, settings, active, cancelled, root).find("sample.txt") != std::string::npos, "search");
        std::cout << "Host tools, loopback HTTP and encrypted semantic index passed.\n";
        return 0;
    } catch (const std::exception &e) { std::cerr << e.what() << "\n"; return 1; }
}
