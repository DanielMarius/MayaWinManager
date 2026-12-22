#pragma once

// Local, opt-in bridge. The pipe accepts only the child process started here.
#include <sddl.h>
#include <memory>
#include <atomic>
#include <thread>
#include <vector>
#include <cstring>

namespace maya_mobile
{
constexpr UINT RequestMessage = WM_APP + 92, ExitMessage = WM_APP + 93;
constexpr DWORD MaxFrame = 1024 * 1024;
constexpr DWORD MaxImage = 450000;
inline std::string EncodeImage(const std::string &bytes)
{
    DWORD size = 0;
    if (bytes.empty() || bytes.size() > MaxImage ||
        !CryptBinaryToStringA(reinterpret_cast<const BYTE *>(bytes.data()), static_cast<DWORD>(bytes.size()),
                              CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF, nullptr, &size)) return {};
    std::string encoded(size, '\0');
    if (!CryptBinaryToStringA(reinterpret_cast<const BYTE *>(bytes.data()), static_cast<DWORD>(bytes.size()),
                              CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF, encoded.data(), &size)) return {};
    encoded.resize(size);
    return encoded;
}
inline bool DecodeImage(const std::string &encoded, std::string &bytes)
{
    if (encoded.empty() || encoded.size() > 600000) return false;
    DWORD size = 0;
    if (!CryptStringToBinaryA(encoded.c_str(), static_cast<DWORD>(encoded.size()), CRYPT_STRING_BASE64 | CRYPT_STRING_STRICT,
                              nullptr, &size, nullptr, nullptr) || !size || size > MaxImage) return false;
    bytes.resize(size);
    return CryptStringToBinaryA(encoded.c_str(), static_cast<DWORD>(encoded.size()), CRYPT_STRING_BASE64 | CRYPT_STRING_STRICT,
                                reinterpret_cast<BYTE *>(bytes.data()), &size, nullptr, nullptr) != FALSE;
}
struct Request
{
    Json input, output = Json::object();
    std::atomic_bool cancelled{false};
    HANDLE done = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    ~Request() { if (done) CloseHandle(done); }
};

inline bool AudioSamples(const std::string &encoded, std::vector<int16_t> &samples)
{
    if (encoded.size() > 900000 || encoded.size() % 4) return false;
    constexpr char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    int table[256]; std::fill(std::begin(table), std::end(table), -1);
    for (int i = 0; i < 64; ++i) table[static_cast<unsigned char>(alphabet[i])] = i;
    std::vector<unsigned char> data;
    for (size_t i = 0; i < encoded.size(); i += 4)
    {
        int a = table[(unsigned char)encoded[i]], b = table[(unsigned char)encoded[i+1]];
        int c = encoded[i+2] == '=' ? 0 : table[(unsigned char)encoded[i+2]];
        int d = encoded[i+3] == '=' ? 0 : table[(unsigned char)encoded[i+3]];
        if (a < 0 || b < 0 || c < 0 || d < 0 ||
            (encoded[i+2] == '=' && encoded[i+3] != '=') ||
            ((encoded[i+2] == '=' || encoded[i+3] == '=') && i + 4 != encoded.size())) return false;
        data.push_back((a << 2) | (b >> 4));
        if (encoded[i+2] != '=') data.push_back((b << 4) | (c >> 2));
        if (encoded[i+3] != '=') data.push_back((c << 6) | d);
    }
    const auto u16 = [&](size_t p) { return unsigned(data[p]) | (unsigned(data[p+1]) << 8); };
    const auto u32 = [&](size_t p) { return uint32_t(u16(p)) | (uint32_t(u16(p+2)) << 16); };
    if (data.size() < 44 || std::memcmp(data.data(), "RIFF", 4) ||
        std::memcmp(data.data()+8, "WAVEfmt ", 8) || u32(16) != 16 ||
        u16(20) != 1 || u16(22) != 1 || u32(24) != 16000 ||
        u16(32) != 2 || u16(34) != 16 || std::memcmp(data.data()+36, "data", 4) ||
        u32(40) != data.size()-44 || (data.size()-44) % 2 ||
        data.size()-44 < 8000 || data.size()-44 > 20*32000) return false;
    samples.reserve((data.size()-44)/2);
    for (size_t p = 44; p < data.size(); p += 2) samples.push_back(static_cast<int16_t>(u16(p)));
    SecureZeroMemory(data.data(), data.size());
    return true;
}

class Bridge
{
    HANDLE pipe_ = INVALID_HANDLE_VALUE, stop_ = nullptr, child_ = nullptr;
    DWORD pid_ = 0;
    HWND owner_ = nullptr;
    std::thread thread_;
    std::atomic_bool stopping_{false};
    std::wstring whisper_, model_;
    bool Io(bool write, void *buffer, DWORD size)
    {
        auto p = static_cast<unsigned char *>(buffer);
        while (size && !stopping_)
        {
            OVERLAPPED ov{};
            ov.hEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
            if (!ov.hEvent) return false;
            DWORD n = 0;
            BOOL ok = write ? WriteFile(pipe_, p, size, &n, &ov) : ReadFile(pipe_, p, size, &n, &ov);
            if (!ok && GetLastError() == ERROR_IO_PENDING)
            {
                HANDLE events[] = {stop_, ov.hEvent};
                if (WaitForMultipleObjects(2, events, FALSE, 15000) == WAIT_OBJECT_0 + 1)
                    ok = GetOverlappedResult(pipe_, &ov, &n, FALSE);
                else { CancelIoEx(pipe_, &ov); GetOverlappedResult(pipe_, &ov, &n, TRUE); ok = FALSE; }
            }
            CloseHandle(ov.hEvent);
            if (!ok || !n) return false;
            p += n; size -= n;
        }
        return size == 0;
    }
    Json Dispatch(const Json &input)
    {
        if (!input.is_object()) return {{"error", "Invalid request."}};
        const auto op = input.value("op", std::string());
        if (op == "transcribe")
        {
            std::vector<int16_t> samples;
            if (!AudioSamples(input.value("audio", std::string()), samples))
                return {{"error", "Expected 0.25 to 20 seconds of 16 kHz mono PCM WAV."}};
            auto result = maya_voice::Transcribe(whisper_, model_, samples, stopping_);
            SecureZeroMemory(samples.data(), samples.size()*sizeof(int16_t));
            return result.error.empty() ? Json{{"text", result.text}} : Json{{"error", result.error}};
        }
        auto request = std::make_shared<Request>();
        if (!request->done) return {{"error", "Cannot create request."}};
        request->input = input;
        auto packet = new std::shared_ptr<Request>(request);
        if (!PostMessageW(owner_, RequestMessage, 0, reinterpret_cast<LPARAM>(packet)))
        { delete packet; return {{"error", "Manager unavailable."}}; }
        HANDLE events[] = {stop_, request->done};
        if (WaitForMultipleObjects(2, events, FALSE, 15000) != WAIT_OBJECT_0+1)
        { request->cancelled = true; return {{"error", "Manager did not respond."}}; }
        return request->output;
    }
    void Run()
    {
        while (!stopping_)
        {
            OVERLAPPED ov{};
            ov.hEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
            if (!ov.hEvent) break;
            BOOL ok = ConnectNamedPipe(pipe_, &ov);
            if (!ok)
            {
                DWORD error = GetLastError();
                if (error == ERROR_PIPE_CONNECTED) ok = TRUE;
                else if (error == ERROR_IO_PENDING)
                {
                    HANDLE events[] = {stop_, ov.hEvent, child_};
                    if (WaitForMultipleObjects(3, events, FALSE, INFINITE) == WAIT_OBJECT_0+1)
                    { DWORD n = 0; ok = GetOverlappedResult(pipe_, &ov, &n, FALSE); }
                    else
                    {
                        DWORD n = 0; CancelIoEx(pipe_, &ov); GetOverlappedResult(pipe_, &ov, &n, TRUE);
                        ok = FALSE;
                    }
                }
            }
            CloseHandle(ov.hEvent);
            if (!ok) break;
            ULONG clientPid = 0;
            if (ok && GetNamedPipeClientProcessId(pipe_, &clientPid) && clientPid == pid_ &&
                WaitForSingleObject(child_, 0) == WAIT_TIMEOUT)
            {
                try
                {
                    DWORD length = 0;
                    if (Io(false, &length, sizeof(length)) && length > 0 && length <= MaxFrame)
                    {
                        std::string body(length, '\0');
                        if (Io(false, body.data(), length))
                        {
                            std::string reply = Dispatch(Json::parse(body)).dump(-1, ' ', false, Json::error_handler_t::replace);
                            if (reply.size() <= MaxFrame)
                            {
                                DWORD n = static_cast<DWORD>(reply.size());
                                unsigned char ack = 0;
                                if (Io(true, &n, sizeof(n)) && Io(true, reply.data(), n))
                                    Io(false, &ack, 1); // The client must consume the reply before disconnect.
                            }
                        }
                    }
                }
                catch (...) {}
            }
            DisconnectNamedPipe(pipe_);
        }
        if (!stopping_) PostMessageW(owner_, ExitMessage, pid_, 0);
    }
public:
    ~Bridge() { Stop(); }
    bool Running() const { return child_ && WaitForSingleObject(child_, 0) == WAIT_TIMEOUT; }
    DWORD ProcessId() const { return pid_; }
    bool Start(HWND owner, const std::wstring &exe, const std::wstring &whisper, const std::wstring &model)
    {
        if (child_ || !maya_voice::AbsoluteFile(exe) || maya_voice::QuotedPath(exe).empty()) return false;
        GUID guid{};
        if (FAILED(CoCreateGuid(&guid))) return false;
        wchar_t guidText[40]{};
        if (!StringFromGUID2(guid, guidText, 40)) return false;
        std::wstring hex;
        for (auto c : std::wstring(guidText)) if (c != L'{' && c != L'}' && c != L'-') hex += c;
        const std::wstring name = L"MayaMobile-" + hex;
        const std::wstring path = L"\\\\.\\pipe\\" + name;
        HANDLE token = nullptr;
        DWORD bytes = 0;
        if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) return false;
        GetTokenInformation(token, TokenUser, nullptr, 0, &bytes);
        std::vector<unsigned char> user(bytes);
        LPWSTR sid = nullptr;
        bool gotSid = bytes && GetTokenInformation(token, TokenUser, user.data(), bytes, &bytes) &&
                      ConvertSidToStringSidW(reinterpret_cast<TOKEN_USER *>(user.data())->User.Sid, &sid);
        CloseHandle(token);
        if (!gotSid) return false;
        std::wstring sddl = L"D:P(A;;GA;;;SY)(A;;GA;;;" + std::wstring(sid) + L")";
        LocalFree(sid);
        PSECURITY_DESCRIPTOR descriptor = nullptr;
        if (!ConvertStringSecurityDescriptorToSecurityDescriptorW(sddl.c_str(), SDDL_REVISION_1, &descriptor, nullptr)) return false;
        SECURITY_ATTRIBUTES sa{sizeof(sa), descriptor, FALSE};
        pipe_ = CreateNamedPipeW(path.c_str(), PIPE_ACCESS_DUPLEX | FILE_FLAG_OVERLAPPED | FILE_FLAG_FIRST_PIPE_INSTANCE,
                    PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_WAIT | PIPE_REJECT_REMOTE_CLIENTS, 1, MaxFrame, MaxFrame, 0, &sa);
        LocalFree(descriptor);
        if (pipe_ == INVALID_HANDLE_VALUE) return false;
        stop_ = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        if (!stop_) { Stop(); return false; }
        STARTUPINFOW si{}; si.cb = sizeof(si);
        PROCESS_INFORMATION pi{};
        auto command = maya_voice::QuotedPath(exe) + L" --pipe " + name;
        if (!CreateProcessW(exe.c_str(), command.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr,
                            std::filesystem::path(exe).parent_path().c_str(), &si, &pi))
        { Stop(); return false; }
        CloseHandle(pi.hThread); child_ = pi.hProcess; pid_ = pi.dwProcessId;
        owner_ = owner; whisper_ = whisper; model_ = model; stopping_ = false;
        try { thread_ = std::thread([this] { Run(); }); }
        catch (...) { Stop(); return false; }
        return true;
    }
    void Stop()
    {
        stopping_ = true;
        if (stop_) SetEvent(stop_);
        if (thread_.joinable()) thread_.join();
        if (child_) { if (WaitForSingleObject(child_, 0) == WAIT_TIMEOUT) TerminateProcess(child_, 0); WaitForSingleObject(child_, 2000); CloseHandle(child_); child_ = nullptr; }
        if (pipe_ != INVALID_HANDLE_VALUE) { CloseHandle(pipe_); pipe_ = INVALID_HANDLE_VALUE; }
        if (stop_) { CloseHandle(stop_); stop_ = nullptr; }
        pid_ = 0;
    }
};
}
