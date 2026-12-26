#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <objbase.h>
#include "../config.h"
#include "maya_voice.h"
#include "maya_mobile.h"
#include "maya_mobile_text.h"
#include "mobile_pair_payload.h"
#include "mobile_devices.h"
#include "../third_party/qrcodegen/qrcodegen.hpp"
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
    unsigned char ack = 0;
    const bool ok = WriteJson(pipe, value) && ReadAll(pipe, &ack, 1) && ack == 0xA5;
    DisconnectNamedPipe(pipe);
    return ok;
}
// The temporary QR belongs to this isolated bridge and is never logged.
bool WritePairingBitmap(const std::wstring &path, const std::string &payload)
{
    const auto qr = qrcodegen::QrCode::encodeText(payload.c_str(), qrcodegen::QrCode::Ecc::MEDIUM);
    constexpr int scale = 8, border = 4;
    const int size = (qr.getSize() + border * 2) * scale, stride = (size * 3 + 3) & ~3;
    BITMAPFILEHEADER file{}; BITMAPINFOHEADER info{};
    file.bfType = 0x4d42; file.bfOffBits = sizeof(file) + sizeof(info);
    file.bfSize = file.bfOffBits + stride * size;
    info.biSize = sizeof(info); info.biWidth = size; info.biHeight = size;
    info.biPlanes = 1; info.biBitCount = 24; info.biCompression = BI_RGB;
    HANDLE out = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (out == INVALID_HANDLE_VALUE) return false;
    bool ok = WriteAll(out, &file, sizeof(file)) && WriteAll(out, &info, sizeof(info));
    std::vector<unsigned char> row(stride, 255);
    for (int y = size - 1; ok && y >= 0; --y) {
        for (int x = 0; x < size; ++x) {
            const int col = x / scale - border, line = y / scale - border;
            const auto v = col >= 0 && line >= 0 && col < qr.getSize() && line < qr.getSize() &&
                           qr.getModule(col, line) ? 0 : 255;
            row[x * 3] = row[x * 3 + 1] = row[x * 3 + 2] = static_cast<unsigned char>(v);
        }
        ok = WriteAll(out, row.data(), static_cast<DWORD>(row.size()));
    }
    CloseHandle(out);
    return ok;
}
}

int wmain(int argc, wchar_t **argv)
{
    // Bridge executable, voice fixture, loopback control port, LAN/loopback mode, optional QR bitmap.
    if (argc != 5 && argc != 6) return 2;
    const bool lanTest = std::wstring(argv[4]) == L"--lan-test";
    if (!lanTest && std::wstring(argv[4]) != L"--loopback-test") return 2;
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
    auto command = maya_voice::QuotedPath(argv[1]) + L" --pipe " + name +
                   (lanTest ? L" --lan-test" : L" --loopback-test");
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
    Json details = {{"host", lanTest ? hello.at("address") : Json("10.0.2.2")}, {"port", hello.at("port")},
                    {"fingerprint", hello.at("fingerprint")}, {"code", hello.at("code")}};
    if (!FinishReply(pipe, {{"ok", true}})) { CloseHandle(job); return 11; }
    if (argc == 6) {
        const auto wide = [](const std::string &s) { return std::wstring(s.begin(), s.end()); };
        const auto payload = maya_pair_qr::Payload(wide(details.at("host").get<std::string>()),
            details.at("port").get<int>(), wide(details.at("fingerprint").get<std::string>()),
            wide(details.at("code").get<std::string>()));
        if (payload.empty() || !WritePairingBitmap(argv[5], payload)) { CloseHandle(job); return 14; }
        std::cout << "Pairing QR ready.\n" << std::flush;
    }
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
    bool sent = false, running = false, question = false;
    Json request, devices=Json::array(), directives=Json::array();
    uint64_t run = 0, nextDirective = 1;
    std::string livePrompt;
    const auto history = [&]() {
        Json result = {{"messages", Json::array({{{"role", "user"}, {"text", "Hello"}, {"index", 0}},
            maya_mobile::MobileTextPreview(text, reasoning, false)})}, {"proof", sent ? "sent" : "waiting"}, {"running", false}};
        result["messages"][1]["role"] = "assistant"; result["messages"][1]["index"] = 1;
        if (sent) {
            result["messages"].push_back({{"role", "user"}, {"text", "Fixture transcription"}, {"index", 2}});
            result["messages"].push_back({{"role", "assistant"}, {"text", "Voice draft delivered."}, {"index", 3}});
        }
        if (run) {
            result["running"] = running; result["run"] = run;
            result["messages"].push_back({{"role","user"},{"text",livePrompt},{"index",4}});
            result["messages"].push_back({{"role","assistant"},{"text",""},{"reasoning",""},{"index",5},{"live",running}});
            result["activity"] = {{"directives",directives},{"question", question ? Json{{"nonce",17},{"request",{{"questions",Json::array({{{"id","choice"},{"question","Choose a fixture option"},{"options",Json::array({{{"label","First"}},{{"label","Second"}}})}}})}}}} : Json(nullptr)}};
        }
        return result;
    };
    while (ConnectBridge(pipe, pid) && ReadJson(pipe, request))
    {
        Json response = {{"error", "Unsupported fixture operation."}};
        const auto op = request.value("op", std::string());
        if (op == "device_register") {
            try {
                maya_devices::Register(devices,request.value("hash",std::string()),request.value("name",std::string()));
                response={{"ok",true}};
            } catch (const std::exception &) { response={{"error","Invalid fixture device."}}; }
        } else if (op == "device_authorize") response={{"authorized",maya_devices::Authorized(devices,request.value("hash",std::string()))}};
        else if (op == "pair_code") response={{"ok",true}};
        else if (op == "list") response = {{"chats", Json::array({{{"id", "fixture"}, {"title", "Fixture"}}})}};
        else if (op == "sync") {
            response = {{"chats", Json::array({{{"id", "fixture"}, {"title", "Fixture"}}})}};
            if (!request.value("id", std::string()).empty()) response["history"] = history();
        } else if (op == "history") response = history();
        else if (op == "text_page") response = maya_mobile::MobileTextPage(text, reasoning, request);
        else if (op == "send" && request.value("text", std::string()) == "Fixture transcription")
        { sent = true; response = {{"ok", true}, {"history", history()}}; }
        else if (op == "send" && request.value("text", std::string()).rfind("Start fixture ", 0) == 0) {
            livePrompt=request.value("text",std::string()); running=true; ++run;
            question=livePrompt=="Start fixture question"; directives=Json::array();
            response={{"ok",true},{"history",history()}};
        } else if (op=="followup" && run && !running && request.value("run",uint64_t(0))==run) {
            livePrompt=request.value("text",std::string()); running=true; ++run; question=false; directives=Json::array();
            response={{"ok",true},{"history",history()}};
        } else if (op == "stream_delta" && run && request.value("run",uint64_t(0)) == run) {
            response=maya_mobile::MobileStreamDelta("Fixture streaming response", "Fixture thought", request, !running);
            response["stage"]=running ? "Working on fixture" : "Complete"; response["activity"] = history().at("activity");
            response["approval_pending"]=false;
        } else if ((op=="steer" || op=="queue" || op=="queue_edit" || op=="queue_cancel" ||
                    op=="stop" || op=="interrupt" || op=="answer_question") && running && request.value("run",uint64_t(0))==run) {
            if (op=="steer" || op=="queue") directives.push_back({{"id",nextDirective++},{"kind",op},{"text",request.value("text",std::string())}});
            else if (op=="queue_edit" || op=="queue_cancel") {
                auto id=request.value("directive_id",uint64_t(0));
                for (auto it=directives.begin();it!=directives.end();++it) if (it->value("id",uint64_t(0))==id) {
                    if (op=="queue_cancel") directives.erase(it); else (*it)["text"]=request.value("text",std::string()); break;
                }
            } else if (op=="answer_question") question=false;
            else { running=false; question=false; directives=Json::array(); }
            response={{"ok",true}};
        } else if (op == "transcribe") {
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
