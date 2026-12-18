#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <io.h>

// Test-only whisper-cli stand-in. It verifies the WAV sent over stdin.
int main()
{
    _setmode(_fileno(stdin), _O_BINARY);
    unsigned char header[44];
    if (std::fread(header, 1, sizeof(header), stdin) != sizeof(header) ||
        std::memcmp(header, "RIFF", 4) || std::memcmp(header + 8, "WAVEfmt ", 8) ||
        std::memcmp(header + 36, "data", 4)) return 1;
    unsigned char buffer[4096];
    while (std::fread(buffer, 1, sizeof(buffer), stdin)) {}
    if (std::ferror(stdin)) return 2;
    std::fputs("Fixture transcription", stdout);
    return 0;
}
