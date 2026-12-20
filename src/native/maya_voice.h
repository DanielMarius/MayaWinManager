#pragma once

#include <windows.h>
#include <mmsystem.h>
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#pragma comment(lib, "winmm.lib")

namespace maya_voice
{
constexpr UINT LevelMessage = WM_APP + 90, DoneMessage = WM_APP + 91;
constexpr unsigned Rate = 16000, MaxSeconds = 120;
enum class State { idle, recording, transcribing };

inline void U16(std::vector<unsigned char> &out, unsigned n)
{ out.push_back(n & 255); out.push_back((n >> 8) & 255); }
inline void U32(std::vector<unsigned char> &out, unsigned n)
{ U16(out, n); U16(out, n >> 16); }
inline std::vector<unsigned char> Wav(const std::vector<int16_t> &samples)
{
    std::vector<unsigned char> out;
    out.reserve(44 + samples.size() * 2);
    const auto tag = [&](const char *s) { for (int i = 0; i < 4; ++i) out.push_back(s[i]); };
    const auto bytes = static_cast<unsigned>(samples.size() * 2);
    tag("RIFF"); U32(out, 36 + bytes); tag("WAVE"); tag("fmt "); U32(out, 16);
    U16(out, 1); U16(out, 1); U32(out, Rate); U32(out, Rate * 2); U16(out, 2); U16(out, 16);
    tag("data"); U32(out, bytes);
    for (auto sample : samples) U16(out, static_cast<uint16_t>(sample));
    return out;
}

struct Result { std::string text, error; };

// Endpointing is used only for the explicitly enabled companion conversation.
struct VoiceEndpoint
{
    unsigned elapsed{}, voiced{}, quiet{};
    bool heard{};
    bool Add(unsigned peak, unsigned samples)
    {
        elapsed += samples;
        if (peak >= 650) { voiced += samples; quiet = 0; if (voiced >= Rate / 4) heard = true; }
        else if (heard) quiet += samples;
        return (heard && quiet >= Rate * 7 / 10) || (!heard && elapsed >= Rate * 8) || elapsed >= Rate * 30;
    }
};

inline bool AbsoluteFile(const std::wstring &path)
{
    std::error_code ec;
    return !path.empty() && std::filesystem::path(path).is_absolute() &&
           std::filesystem::is_regular_file(path, ec) && !ec;
}

// Paths are validated Windows file paths and cannot contain quotes or NUL.
inline std::wstring QuotedPath(const std::wstring &path)
{
    if (path.find(L'"') != std::wstring::npos || path.find(L'\0') != std::wstring::npos) return {};
    return L"\"" + path + L"\"";
}

inline Result Transcribe(const std::wstring &exe, const std::wstring &model,
                         const std::vector<int16_t> &samples, const std::atomic_bool &cancel)
{
    Result result;
    if (cancel.load()) { result.error = "Transcription cancelled or timed out."; return result; }
    if (!AbsoluteFile(exe) || !AbsoluteFile(model) || QuotedPath(model).empty())
    { result.error = "Configure an absolute whisper-cli executable and model path in Companion settings."; return result; }
    SECURITY_ATTRIBUTES security{sizeof(security), nullptr, TRUE};
    HANDLE inRead{}, inWrite{}, outRead{}, outWrite{}, nullFile{};
    const auto close = [](HANDLE &h) { if (h && h != INVALID_HANDLE_VALUE) CloseHandle(h); h = nullptr; };
    if (!CreatePipe(&inRead, &inWrite, &security, 0) || !CreatePipe(&outRead, &outWrite, &security, 0) ||
        !SetHandleInformation(inWrite, HANDLE_FLAG_INHERIT, 0) ||
        !SetHandleInformation(outRead, HANDLE_FLAG_INHERIT, 0) ||
        (nullFile = CreateFileW(L"NUL", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &security,
                               OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr)) == INVALID_HANDLE_VALUE)
    {
        close(inRead); close(inWrite); close(outRead); close(outWrite); close(nullFile);
        result.error = "Windows could not create the Whisper pipes."; return result;
    }
    SIZE_T size = 0;
    InitializeProcThreadAttributeList(nullptr, 1, 0, &size);
    std::vector<unsigned char> storage(size);
    auto attributes = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(storage.data());
    bool initialized = InitializeProcThreadAttributeList(attributes, 1, 0, &size) != FALSE;
    HANDLE handles[] = {inRead, outWrite, nullFile};
    bool ready = initialized && UpdateProcThreadAttribute(attributes, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
                                                           handles, sizeof(handles), nullptr, nullptr);
    STARTUPINFOEXW startup{};
    startup.StartupInfo.cb = sizeof(startup);
    startup.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
    startup.StartupInfo.hStdInput = inRead; startup.StartupInfo.hStdOutput = outWrite; startup.StartupInfo.hStdError = nullFile;
    startup.lpAttributeList = attributes;
    PROCESS_INFORMATION process{};
    auto command = QuotedPath(exe) + L" -m " + QuotedPath(model) + L" -f - -l auto -ng -nt -np -otxt -of -";
    const bool created = ready && !QuotedPath(exe).empty() &&
        CreateProcessW(exe.c_str(), command.data(), nullptr, nullptr, TRUE,
                       CREATE_NO_WINDOW | EXTENDED_STARTUPINFO_PRESENT, nullptr,
                       std::filesystem::path(exe).parent_path().c_str(), &startup.StartupInfo, &process);
    if (initialized) DeleteProcThreadAttributeList(attributes);
    close(inRead); close(outWrite); close(nullFile);
    if (!created) { close(inWrite); close(outRead); result.error = "Could not start whisper-cli."; return result; }
    CloseHandle(process.hThread);
    auto wav = Wav(samples);
    std::thread writer([inWrite, &wav]() mutable {
        size_t at = 0;
        while (at < wav.size())
        {
            DWORD written = 0;
            if (!WriteFile(inWrite, wav.data() + at, static_cast<DWORD>(std::min<size_t>(65536, wav.size() - at)), &written, nullptr) || !written) break;
            at += written;
        }
        CloseHandle(inWrite);
    });
    const auto deadline = GetTickCount64() + 180000;
    bool stopped = false;
    while (true)
    {
        DWORD available = 0;
        if (PeekNamedPipe(outRead, nullptr, 0, nullptr, &available, nullptr) && available)
        {
            char buffer[4096]; DWORD got = 0;
            if (ReadFile(outRead, buffer, std::min<DWORD>(available, sizeof(buffer)), &got, nullptr) && got)
                result.text.append(buffer, got);
            if (result.text.size() > 1024 * 1024) { stopped = true; break; }
            continue;
        }
        if (WaitForSingleObject(process.hProcess, 50) == WAIT_OBJECT_0)
        {
            // The child can exit between the pipe check and the wait.
            DWORD remaining = 0;
            if (PeekNamedPipe(outRead, nullptr, 0, nullptr, &remaining, nullptr) && remaining) continue;
            break;
        }
        if (cancel.load() || GetTickCount64() >= deadline) { stopped = true; break; }
    }
    if (stopped) TerminateProcess(process.hProcess, 1); // Only the child created above.
    WaitForSingleObject(process.hProcess, INFINITE);
    DWORD code = 1; GetExitCodeProcess(process.hProcess, &code);
    CloseHandle(process.hProcess);
    close(outRead);
    if (writer.joinable()) writer.join();
    if (!wav.empty()) SecureZeroMemory(wav.data(), wav.size());
    if (stopped || cancel.load()) { result.text.clear(); result.error = "Transcription cancelled or timed out."; }
    else if (code != 0) { result.text.clear(); result.error = "Whisper failed. Check the executable and model."; }
    else if (result.text.empty()) result.error = "Whisper returned no speech.";
    return result;
}

class Recorder
{
    std::thread worker_;
    std::atomic_bool stop_{false}, cancel_{false};
    std::atomic<State> state_{State::idle};
    std::mutex mutex_;
    Result result_;
public:
    ~Recorder() { Shutdown(); }
    State state() const { return state_.load(); }
    void Stop() { stop_ = true; }
    void Shutdown()
    {
        cancel_ = true; stop_ = true;
        if (worker_.joinable()) worker_.join();
        state_ = State::idle;
    }
    Result Take()
    {
        if (worker_.joinable()) worker_.join();
        std::lock_guard<std::mutex> lock(mutex_);
        auto result = std::move(result_); result_ = {}; state_ = State::idle; return result;
    }
    bool Start(HWND owner, std::wstring exe, std::wstring model, bool automatic = false)
    {
        if (state_ != State::idle || !AbsoluteFile(exe) || !AbsoluteFile(model)) return false;
        if (worker_.joinable()) worker_.join();
        stop_ = false; cancel_ = false; state_ = State::recording;
        worker_ = std::thread([this, owner, exe = std::move(exe), model = std::move(model), automatic] {
            Result result; std::vector<int16_t> samples;
            VoiceEndpoint endpoint;
            HANDLE event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
            HWAVEIN input{};
            WAVEFORMATEX format{WAVE_FORMAT_PCM, 1, Rate, Rate * 2, 2, 16, 0};
            WAVEHDR headers[4]{};
            std::vector<int16_t> buffers[4];
            unsigned prepared = 0;
            if (!event || waveInOpen(&input, WAVE_MAPPER, &format, reinterpret_cast<DWORD_PTR>(event), 0, CALLBACK_EVENT) != MMSYSERR_NOERROR)
                result.error = "Could not open the Windows microphone. Check microphone permissions.";
            else
            {
                for (unsigned i = 0; i < 4; ++i)
                {
                    buffers[i].resize(Rate / 20);
                    headers[i].lpData = reinterpret_cast<LPSTR>(buffers[i].data());
                    headers[i].dwBufferLength = static_cast<DWORD>(buffers[i].size() * 2);
                    if (waveInPrepareHeader(input, &headers[i], sizeof(WAVEHDR)) != MMSYSERR_NOERROR) break;
                    ++prepared;
                    if (waveInAddBuffer(input, &headers[i], sizeof(WAVEHDR)) != MMSYSERR_NOERROR) break;
                }
                if (prepared != 4 || waveInStart(input) != MMSYSERR_NOERROR)
                    result.error = "Could not start microphone capture.";
                else
                {
                    while (!stop_.load() && samples.size() < Rate * MaxSeconds)
                    {
                        WaitForSingleObject(event, 100);
                        for (auto &header : headers) if (header.dwFlags & WHDR_DONE)
                        {
                            auto *p = reinterpret_cast<int16_t *>(header.lpData);
                            const auto count = header.dwBytesRecorded / 2;
                            samples.insert(samples.end(), p, p + count);
                            unsigned peak = 0;
                            for (unsigned j = 0; j < count; ++j) peak = std::max(peak, static_cast<unsigned>(std::abs(static_cast<int>(p[j]))));
                            PostMessageW(owner, LevelMessage, std::min(100u, peak * 100u / 32768u), 0);
                            if (automatic && endpoint.Add(peak, count)) { stop_ = true; break; }
                            waveInAddBuffer(input, &header, sizeof(WAVEHDR));
                        }
                    }
                }
                waveInReset(input);
                for (unsigned i = 0; i < prepared; ++i) waveInUnprepareHeader(input, &headers[i], sizeof(WAVEHDR));
                waveInClose(input);
            }
            if (event) CloseHandle(event);
            state_ = State::transcribing;
            if (result.error.empty() && !cancel_.load())
            {
                if (automatic && !endpoint.heard) result.error = "No speech detected.";
                else if (samples.size() < Rate / 4) result.error = "Recording was too short.";
                else result = Transcribe(exe, model, samples, cancel_);
            }
            if (!samples.empty()) SecureZeroMemory(samples.data(), samples.size() * sizeof(int16_t));
            { std::lock_guard<std::mutex> lock(mutex_); result_ = std::move(result); }
            PostMessageW(owner, DoneMessage, 0, 0);
        });
        return true;
    }
};
}
