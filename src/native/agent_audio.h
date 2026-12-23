#pragma once

#include "maya_voice.h"
#include <fstream>
#include <stdexcept>

namespace maya_agent_audio
{
// Whisper's local CLI receives 16 kHz, mono, signed PCM samples over stdin.
inline std::vector<int16_t> ReadPcmWave(const std::filesystem::path &path)
{
    const auto size = std::filesystem::file_size(path);
    if (size < 44 || size > 16000 * 2 * maya_voice::MaxSeconds + 65536)
        throw std::runtime_error("Use a PCM WAV of at most 120 seconds.");
    std::ifstream input(path, std::ios::binary);
    std::string bytes(static_cast<size_t>(size), '\0');
    if (!input || !input.read(bytes.data(), static_cast<std::streamsize>(size)))
        throw std::runtime_error("Could not read the audio file.");
    const auto u16 = [&](size_t p) { return static_cast<unsigned>(static_cast<unsigned char>(bytes[p])) |
        (static_cast<unsigned>(static_cast<unsigned char>(bytes[p+1])) << 8); };
    const auto u32 = [&](size_t p) { return static_cast<uint32_t>(u16(p)) | (static_cast<uint32_t>(u16(p+2)) << 16); };
    if (bytes.compare(0, 4, "RIFF") || bytes.compare(8, 4, "WAVE"))
        throw std::runtime_error("The selected file is not a RIFF WAV.");
    bool format = false;
    for (size_t pos = 12; pos + 8 <= bytes.size();) {
        const auto length = static_cast<size_t>(u32(pos + 4));
        if (length > bytes.size() - pos - 8) throw std::runtime_error("Invalid WAV chunk size.");
        const size_t start = pos + 8;
        if (!bytes.compare(pos, 4, "fmt ")) {
            if (length < 16 || u16(start) != 1 || u16(start+2) != 1 ||
                u32(start+4) != maya_voice::Rate || u16(start+12) != 2 || u16(start+14) != 16)
                throw std::runtime_error("Use 16 kHz, mono, 16-bit PCM WAV.");
            format = true;
        } else if (!bytes.compare(pos, 4, "data")) {
            if (!format || !length || (length & 1) || length / 2 > maya_voice::Rate * maya_voice::MaxSeconds)
                throw std::runtime_error("Invalid or oversized WAV audio.");
            std::vector<int16_t> samples(length / 2);
            for (size_t i = 0; i < samples.size(); ++i) samples[i] = static_cast<int16_t>(u16(start + i * 2));
            SecureZeroMemory(bytes.data(), bytes.size());
            return samples;
        }
        pos = start + length + (length & 1);
    }
    throw std::runtime_error("WAV audio data was not found.");
}
} // namespace maya_agent_audio
