#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <objbase.h>
#include "../config.h"
#include "maya_voice.h"
#include "maya_mobile.h"
#include "maya_mobile_text.h"
#include <iostream>
#include <string>
#include <vector>

// Test-only desktop endpoint. The real bridge and voice process handle all transport and audio.
namespace {
bool ReadAll(HANDLE h, void *data, DWORD size)
{
    auto p = static_cast<unsigned char *>(data);
    while (size) { DWORD n = 0; if (!ReadFile(h, p, size, &n, nullptr) || !n) return false; p += n; size -= n; }
    return true;
}
bool WriteAll(HANDLE h, const void *data, DWORD size)
{
    auto p = static_cast<const unsigned char *>(data);
    while (size) { DWORD n = 0; if (!WriteFile(h, p, size, &n, nullptr) || !n) return false; p += n; size -= n; }
    return true;
}
bool ReadJson(HANDLE pipe, Json &value)
{
    DWORD size = 0;
    if (!ReadAll(pipe, &size, sizeof(size)) || !size || size > maya_mobile::MaxFrame) return false;
    std::string bytes(size, '\0');
    if (!ReadAll(pipe, bytes.data(), size)) return false;
    value = Json::parse(bytes, nullptr, false); return value.is_object();
}
bool WriteJson(HANDLE pipe, const Json &value)
{
    auto bytes = value.dump(); DWORD size = static_cast<DWORD>(bytes.size());
    return size <= maya_mobile::MaxFrame && WriteAll(pipe, &size, sizeof(size)) && WriteAll(pipe, bytes.data(), size);
}
bool ConnectBridge(HANDLE pipe, DWORD pid)
{
    ULONG actual = 0;
    return (ConnectNamedPipe(pipe, nullptr) || GetLastError() == ERROR_PIPE_CONNECTED) &&
           GetNamedPipeClientProcessId(pipe, &actual) && actual == pid;
}
bool FinishReply(HANDLE pipe, const Json &value)
{
    const bool ok = WriteJson(pipe, value) && FlushFileBuffers(pipe);
    DisconnectNamedPipe(pipe);
    return ok;
}
}

int wmain(int argc, wchar_t **argv)
{
    const bool lanTest = argc == 5 && std::wstring(argv[4]) == L"--lan-test";
    if (argc != 4 && !lanTest) return 2; // bridge executable, voice fixture, loopback control port
    const int port = _wtoi(argv[3]);
    if (port < 1024 || port > 65535) return 2;
    WSADATA wsa{}; if (WSAStartup(MAKEWORD(2, 2), &wsa)) return 3;
    SOCKET listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in address{}; address.sin_family = AF_INET; address.sin_port = htons(static_cast<u_short>(port));
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (listener == INVALID_SOCKET || bind(listener, reinterpret_cast<sockaddr *>(&address), sizeof(address)) || listen(listener, 1))
    { if (listener != INVALID_SOCKET) closesocket(listener); WSACleanup(); return 4; }
    GUID id{}; wchar_t guid[40]{};
    if (FAILED(CoCreateGuid(&id)) || !StringFromGUID2(id, guid, 40)) return 5;
    std::wstring name = L"MayaMobile-";
    for (auto c : std::wstring(guid)) if (c != L'{' && c != L'}' && c != L'-') name += c;
    const auto path = L"\\\\.\\pipe\\" + name;
    HANDLE pipe = CreateNamedPipeW(path.c_str(), PIPE_ACCESS_DUPLEX | FILE_FLAG_FIRST_PIPE_INSTANCE,
        PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_WAIT | PIPE_REJECT_REMOTE_CLIENTS, 1,
        maya_mobile::MaxFrame, maya_mobile::MaxFrame, 0, nullptr);
    if (pipe == INVALID_HANDLE_VALUE) return 6;
    HANDLE job = CreateJobObjectW(nullptr, nullptr);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{}; limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if (!job || !SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits, sizeof(limits))) return 7;
    auto command = maya_voice::QuotedPath(argv[1]) + L" --pipe " + name + (lanTest ? L"" : L" --loopback-test");
    STARTUPINFOW startup{}; startup.cb = sizeof(startup); PROCESS_INFORMATION child{};
    if (command.empty() || !CreateProcessW(argv[1], command.data(), nullptr, nullptr, FALSE,
            CREATE_NO_WINDOW | CREATE_SUSPENDED, nullptr, nullptr, &startup, &child)) return 8;
    if (!AssignProcessToJobObject(job, child.hProcess))
    { TerminateProcess(child.hProcess, 1); CloseHandle(child.hProcess); CloseHandle(child.hThread); return 9; }
    ResumeThread(child.hThread); CloseHandle(child.hThread);
    const DWORD pid = child.dwProcessId;
    Json hello;
    if (!ConnectBridge(pipe, pid) || !ReadJson(pipe, hello) ||
        hello.value("op", std::string()) != "hello") { CloseHandle(job); return 10; }
    Json details = {{"port", hello.at("port")}, {"fingerprint", hello.at("fingerprint")}, {"code", hello.at("code")}};
    if (!FinishReply(pipe, {{"ok", true}})) { CloseHandle(job); return 11; }
    std::cout << "Bridge port: " << hello.at("port").get<int>() << "\n" << std::flush;
    SOCKET client = accept(listener, nullptr, nullptr);
    if (client == INVALID_SOCKET) { CloseHandle(job); return 12; }
    auto line = details.dump() + "\n";
    for (size_t at = 0; at < line.size();) {
        int n = send(client, line.data() + at, static_cast<int>(line.size() - at), 0);
        if (n <= 0) { closesocket(client); CloseHandle(job); return 13; } at += n;
    }
    closesocket(client); closesocket(listener);
    std::cout << "Fixture ready; pairing details withheld.\n" << std::flush;
    const std::string text = std::string(24000, 'a') + "\xf0\x9f\x8c\x8d" + std::string(25000, 'b');
    const std::string reasoning(27000, 'r');
    bool sent = false; Json request;
    while (ConnectBridge(pipe, pid) && ReadJson(pipe, request))
    {
        Json response = {{"error", "Unsupported fixture operation."}};
        const auto op = request.value("op", std::string());
        if (op == "list") response = {{"chats", Json::array({{{"id", "fixture"}, {"title", "Fixture"}}})}};
        else if (op == "history") {
            response = {{"messages", Json::array({{{"role", "user"}, {"text", "Hello"}, {"index", 0}},
                maya_mobile::MobileTextPreview(text, reasoning, false)})}, {"proof", sent ? "sent" : "waiting"}, {"running", false}};
            response["messages"][1]["role"] = "assistant"; response["messages"][1]["index"] = 1;
        } else if (op == "text_page") response = maya_mobile::MobileTextPage(text, reasoning, request);
        else if (op == "send" && request.value("text", std::string()) == "Device proof message")
        { sent = true; response = {{"ok", true}}; }
        else if (op == "transcribe") {
            std::vector<int16_t> samples; std::atomic_bool cancel{false};
            if (maya_mobile::AudioSamples(request.value("audio", std::string()), samples)) {
                auto result = maya_voice::Transcribe(argv[2], argv[2], samples, cancel);
                response = result.error.empty() ? Json{{"text", result.text}} : Json{{"error", result.error}};
            }
        }
        if (!FinishReply(pipe, response)) break;
    }
    CloseHandle(pipe); CloseHandle(job); WaitForSingleObject(child.hProcess, 3000); CloseHandle(child.hProcess);
    WSACleanup(); return 0;
}
