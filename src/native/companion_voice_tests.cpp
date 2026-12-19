#include "maya_voice.h"
#include "companion_speech_text.h"
#include "chat_metadata.h"
#include "companion_neural_voice.h"
#include <cassert>
#include <cstdio>
#include <chrono>
#include <fstream>

int wmain(int argc, wchar_t **argv)
{
    std::wstring pending = L"Hello Daniel. How are you";
    assert(maya_companion_speech::TakeSentence(pending) == L"Hello Daniel.");
    assert(maya_companion_speech::TakeSentence(pending).empty());
    assert(maya_companion_speech::TakeSentence(pending, true) == L" How are you");
    assert(maya_companion_speech::SpokenText(L"**Hello** [there](https://example.com)") == L"Hello there");
    bool code = false;
    assert(maya_companion_speech::SpokenText(L"Hello. ```cpp\n", code) == L"Hello." && code);
    assert(maya_companion_speech::SpokenText(L"int main();", code).empty() && code);
    assert(maya_companion_speech::SpokenText(L"``` Done.", code) == L"Done." && !code);
    maya_voice::VoiceEndpoint endpoint;
    for (int i = 0; i < 5; ++i) assert(!endpoint.Add(1000, maya_voice::Rate / 20));
    for (int i = 0; i < 13; ++i) assert(!endpoint.Add(0, maya_voice::Rate / 20));
    assert(endpoint.Add(0, maya_voice::Rate / 20));
    maya_voice::VoiceEndpoint silence;
    assert(silence.Add(0, maya_voice::Rate * 8) && !silence.heard);
    ChatMetadata meta; meta.companion = true;
    assert(ParseChatMetadata(SerializeChatMetadata(meta)).companion);
    assert(!ParseChatMetadata(Json::object()).companion);
    if (argc < 2) { std::puts("Companion speech, endpoint and metadata tests passed."); return 0; }
    const std::filesystem::path root(argv[1]);
    const auto dllPath = root / L"bin" / L"sherpa-onnx-c-api.dll";
    HMODULE dll = LoadLibraryExW(dllPath.c_str(), nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!dll) { std::printf("DLL load failed: %lu\n", GetLastError()); return 1; }
    auto create = reinterpret_cast<decltype(&SherpaOnnxCreateOfflineTts)>(GetProcAddress(dll, "SherpaOnnxCreateOfflineTts"));
    auto destroy = reinterpret_cast<decltype(&SherpaOnnxDestroyOfflineTts)>(GetProcAddress(dll, "SherpaOnnxDestroyOfflineTts"));
    auto generate = reinterpret_cast<decltype(&SherpaOnnxOfflineTtsGenerateWithConfig)>(GetProcAddress(dll, "SherpaOnnxOfflineTtsGenerateWithConfig"));
    auto freeAudio = reinterpret_cast<decltype(&SherpaOnnxDestroyOfflineTtsGeneratedAudio)>(GetProcAddress(dll, "SherpaOnnxDestroyOfflineTtsGeneratedAudio"));
    if (!create || !destroy || !generate || !freeAudio) return 2;
    const auto model = root / L"model";
    const auto m = (model / L"model.onnx").u8string(), v = (model / L"voices.bin").u8string();
    const auto t = (model / L"tokens.txt").u8string(), d = (model / L"espeak-ng-data").u8string();
    const auto l = (model / L"lexicon-en-us.txt").u8string();
    SherpaOnnxOfflineTtsConfig cfg{}; cfg.model.kokoro.model = m.c_str(); cfg.model.kokoro.voices = v.c_str();
    cfg.model.kokoro.tokens = t.c_str(); cfg.model.kokoro.data_dir = d.c_str(); cfg.model.kokoro.lexicon = l.c_str();
    cfg.model.kokoro.length_scale = 1; cfg.model.num_threads = 2; cfg.model.provider = "cpu"; cfg.max_num_sentences = 1;
    const auto start = std::chrono::steady_clock::now();
    const auto *tts = create(&cfg);
    const auto loaded = std::chrono::steady_clock::now();
    if (!tts) return 3;
    SherpaOnnxGenerationConfig gen{}; gen.sid = 9; gen.speed = 1; gen.silence_scale = .8f;
    const auto *audio = generate(tts, "Hello Daniel. This is a local voice test.", &gen, nullptr, nullptr);
    const auto done = std::chrono::steady_clock::now();
    if (!audio || !audio->samples || audio->n <= 0 || audio->sample_rate <= 0) return 4;
    std::printf("Kokoro load=%lldms synthesis=%lldms audio=%.2fs rate=%d\n",
        std::chrono::duration_cast<std::chrono::milliseconds>(loaded-start).count(),
        std::chrono::duration_cast<std::chrono::milliseconds>(done-loaded).count(),
        static_cast<double>(audio->n)/audio->sample_rate, audio->sample_rate);
    if (argc == 3)
    {
        std::vector<int16_t> pcm;
        const int n = audio->n * static_cast<int64_t>(maya_voice::Rate) / audio->sample_rate;
        for (int i = 0; i < n; ++i)
        {
            const double at = i * static_cast<double>(audio->sample_rate) / maya_voice::Rate;
            const int a = static_cast<int>(at), b = std::min(a + 1, audio->n - 1);
            const double sample = audio->samples[a] + (audio->samples[b] - audio->samples[a]) * (at - a);
            pcm.push_back(static_cast<int16_t>(std::clamp(sample, -1.0, 1.0) * 32767));
        }
        const auto wav = maya_voice::Wav(pcm);
        std::ofstream out(std::filesystem::path(argv[2]), std::ios::binary | std::ios::out);
        out.write(reinterpret_cast<const char *>(wav.data()), wav.size());
        if (!out) return 5;
    }
    freeAudio(audio); destroy(tts); FreeLibrary(dll);
    return 0;
}
