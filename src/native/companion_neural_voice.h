#pragma once
#include <windows.h>
#include <mmsystem.h>
#include <sapi.h>
#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <filesystem>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#include "../third_party/sherpa_onnx/c-api.h"
#pragma comment(lib, "winmm.lib")

namespace maya_neural_voice
{
// Model loading, synthesis and playback stay off the UI thread. Only this worker owns audio handles.
class Speaker
{
    struct Item { std::wstring text; int sid; unsigned generation; };
    std::filesystem::path root_;
    std::mutex mutex_;
    std::condition_variable ready_;
    std::deque<Item> queue_;
    std::thread worker_;
    std::atomic_uint generation_{0};
    std::atomic_bool stopping_{false}, speaking_{false};

    static std::string Utf8(const std::wstring &s)
    {
        if (s.empty()) return {};
        const int n = WideCharToMultiByte(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0, nullptr, nullptr);
        std::string out(n, '\0');
        if (n) WideCharToMultiByte(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), out.data(), n, nullptr, nullptr);
        return out;
    }
    bool Current(unsigned generation) const { return !stopping_ && generation == generation_; }
    void Play(const SherpaOnnxGeneratedAudio *audio, unsigned generation)
    {
        if (!audio || !audio->samples || audio->n <= 0 || audio->sample_rate <= 0 || !Current(generation)) return;
        std::vector<int16_t> pcm(audio->n);
        for (int i = 0; i < audio->n; ++i)
            pcm[i] = static_cast<int16_t>(std::clamp(audio->samples[i], -1.0f, 1.0f) * 32767.0f);
        WAVEFORMATEX format{WAVE_FORMAT_PCM, 1, static_cast<DWORD>(audio->sample_rate),
                            static_cast<DWORD>(audio->sample_rate * 2), 2, 16, 0};
        HANDLE event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        HWAVEOUT out{};
        if (!event || waveOutOpen(&out, WAVE_MAPPER, &format, reinterpret_cast<DWORD_PTR>(event), 0, CALLBACK_EVENT) != MMSYSERR_NOERROR)
        { if (event) CloseHandle(event); return; }
        WAVEHDR header{};
        header.lpData = reinterpret_cast<LPSTR>(pcm.data());
        header.dwBufferLength = static_cast<DWORD>(pcm.size() * sizeof(int16_t));
        if (waveOutPrepareHeader(out, &header, sizeof(header)) == MMSYSERR_NOERROR)
        {
            if (waveOutWrite(out, &header, sizeof(header)) == MMSYSERR_NOERROR)
                while (!(header.dwFlags & WHDR_DONE) && Current(generation)) WaitForSingleObject(event, 30);
            if (!(header.dwFlags & WHDR_DONE)) waveOutReset(out);
            waveOutUnprepareHeader(out, &header, sizeof(header));
        }
        waveOutClose(out); CloseHandle(event);
    }
    void Run()
    {
        const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        HMODULE dll{};
        decltype(&SherpaOnnxCreateOfflineTts) create{};
        decltype(&SherpaOnnxDestroyOfflineTts) destroy{};
        decltype(&SherpaOnnxOfflineTtsGenerateWithConfig) generate{};
        decltype(&SherpaOnnxDestroyOfflineTtsGeneratedAudio) freeAudio{};
        const SherpaOnnxOfflineTts *tts{};
        ISpVoice *fallback{};
        bool attempted = false;
        for (;;)
        {
            Item item;
            {
                std::unique_lock<std::mutex> lock(mutex_);
                ready_.wait(lock, [&] { return stopping_ || !queue_.empty(); });
                if (stopping_) break;
                item = std::move(queue_.front()); queue_.pop_front(); speaking_ = true;
            }
            if (!Current(item.generation)) { speaking_ = false; continue; }
            if (!attempted)
            {
                attempted = true;
                const auto bin = root_ / L"bin" / L"sherpa-onnx-c-api.dll";
                dll = LoadLibraryExW(bin.c_str(), nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
                if (dll)
                {
                    create = reinterpret_cast<decltype(create)>(GetProcAddress(dll, "SherpaOnnxCreateOfflineTts"));
                    destroy = reinterpret_cast<decltype(destroy)>(GetProcAddress(dll, "SherpaOnnxDestroyOfflineTts"));
                    generate = reinterpret_cast<decltype(generate)>(GetProcAddress(dll, "SherpaOnnxOfflineTtsGenerateWithConfig"));
                    freeAudio = reinterpret_cast<decltype(freeAudio)>(GetProcAddress(dll, "SherpaOnnxDestroyOfflineTtsGeneratedAudio"));
                    if (create && destroy && generate && freeAudio)
                    {
                        const auto model = root_ / L"model";
                        const auto m = (model / L"model.onnx").u8string(), v = (model / L"voices.bin").u8string();
                        const auto t = (model / L"tokens.txt").u8string(), d = (model / L"espeak-ng-data").u8string();
                        const auto l = (model / L"lexicon-en-us.txt").u8string();
                        SherpaOnnxOfflineTtsConfig config{};
                        config.model.kokoro.model = m.c_str(); config.model.kokoro.voices = v.c_str();
                        config.model.kokoro.tokens = t.c_str(); config.model.kokoro.data_dir = d.c_str();
                        config.model.kokoro.lexicon = l.c_str(); config.model.kokoro.length_scale = 1.0f;
                        config.model.num_threads = 2; config.model.provider = "cpu"; config.max_num_sentences = 1;
                        tts = create(&config);
                    }
                }
            }
            if (tts && Current(item.generation))
            {
                SherpaOnnxGenerationConfig config{}; config.sid = item.sid; config.speed = 1.0f; config.silence_scale = 0.8f;
                struct Cancel { Speaker *self; unsigned generation; } cancel{this, item.generation};
                const auto callback = [](const float *, int32_t, float, void *arg) -> int32_t {
                    auto *c = static_cast<Cancel *>(arg); return c->self->Current(c->generation) ? 1 : 0;
                };
                const auto text = Utf8(item.text);
                const auto *audio = generate(tts, text.c_str(), &config, callback, &cancel);
                if (audio) { Play(audio, item.generation); freeAudio(audio); }
            }
            else if (!tts && Current(item.generation))
            {
                if (!fallback) CoCreateInstance(__uuidof(SpVoice), nullptr, CLSCTX_INPROC_SERVER, __uuidof(ISpVoice), reinterpret_cast<void **>(&fallback));
                if (fallback)
                {
                    fallback->Speak(item.text.c_str(), SPF_ASYNC | SPF_PURGEBEFORESPEAK | SPF_IS_NOT_XML, nullptr);
                    while (Current(item.generation) && fallback->WaitUntilDone(30) == S_FALSE) {}
                    if (!Current(item.generation)) fallback->Speak(nullptr, SPF_ASYNC | SPF_PURGEBEFORESPEAK, nullptr);
                }
            }
            speaking_ = false;
        }
        if (fallback) fallback->Release();
        if (tts && destroy) destroy(tts);
        if (dll) FreeLibrary(dll);
        if (SUCCEEDED(com)) CoUninitialize();
        speaking_ = false;
    }
public:
    ~Speaker() { Shutdown(); }
    void Configure(std::filesystem::path root) { root_ = std::move(root); }
    void Enqueue(std::wstring text, int sid)
    {
        if (text.empty() || stopping_) return;
        std::lock_guard<std::mutex> lock(mutex_);
        if (!worker_.joinable()) worker_ = std::thread([this] { Run(); });
        queue_.push_back({std::move(text), sid, generation_.load()}); ready_.notify_one();
    }
    void Stop()
    {
        std::lock_guard<std::mutex> lock(mutex_); ++generation_; queue_.clear();
    }
    bool Active() { std::lock_guard<std::mutex> lock(mutex_); return speaking_ || !queue_.empty(); }
    void Shutdown()
    {
        { std::lock_guard<std::mutex> lock(mutex_); stopping_ = true; ++generation_; queue_.clear(); }
        ready_.notify_all(); if (worker_.joinable()) worker_.join();
    }
};
}
