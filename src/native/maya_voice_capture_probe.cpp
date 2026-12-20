#include "maya_voice.h"
#include <iostream>

static maya_voice::Recorder recorder;
static unsigned levels = 0;
static int exitCode = 1;

LRESULT CALLBACK WindowProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m == maya_voice::LevelMessage) { ++levels; return 0; }
    if (m == WM_TIMER) { KillTimer(h, 1); recorder.Stop(); return 0; }
    if (m == maya_voice::DoneMessage) {
        const auto result = recorder.Take();
        std::cout << "level_events=" << levels << " transcription_chars=" << result.text.size()
                  << " error=" << result.error << "\n";
        exitCode = levels && (result.error.empty() || result.error == "Whisper returned no speech.") ? 0 : 1;
        PostQuitMessage(exitCode); return 0;
    }
    return DefWindowProcW(h, m, w, l);
}
int wmain(int argc, wchar_t **argv)
{
    if (argc != 3) return 2;
    WNDCLASSW cls{}; cls.lpfnWndProc = WindowProc; cls.lpszClassName = L"MayaVoiceCaptureProbe";
    if (!RegisterClassW(&cls)) return 3;
    HWND h = CreateWindowExW(0, cls.lpszClassName, L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr);
    if (!h || !SetTimer(h, 1, 2000, nullptr) || !recorder.Start(h, argv[1], argv[2])) return 4;
    MSG msg{}; while (GetMessageW(&msg, nullptr, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    DestroyWindow(h); recorder.Shutdown(); return exitCode;
}
