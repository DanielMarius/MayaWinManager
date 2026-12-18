#pragma once

#include <array>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace maya_broker {

struct MjpegAviFrameSample {
    std::uint32_t frameNumber = 0;
    std::uint32_t frameCount = 0;
    std::vector<std::uint8_t> jpeg;
};

namespace avi_mjpeg_detail {

inline std::uint32_t ReadLe32(const std::uint8_t* bytes) noexcept {
    return static_cast<std::uint32_t>(bytes[0]) |
        (static_cast<std::uint32_t>(bytes[1]) << 8) |
        (static_cast<std::uint32_t>(bytes[2]) << 16) |
        (static_cast<std::uint32_t>(bytes[3]) << 24);
}

inline bool FourCc(const std::uint8_t* bytes, const char* value) noexcept {
    return std::memcmp(bytes, value, 4) == 0;
}

} // namespace avi_mjpeg_detail

inline std::vector<MjpegAviFrameSample> ReadAviMjpegFrameSamples(const std::filesystem::path& path) {
    constexpr std::uint64_t maxFrames = 81;
    constexpr std::uint64_t maxReviewBytes = 12 * 1024 * 1024;

    std::ifstream file(path, std::ios::binary);
    if (!file) throw std::runtime_error("The generated AVI could not be opened for frame review.");
    file.seekg(0, std::ios::end);
    const auto end = file.tellg();
    if (end == std::streampos(-1) || static_cast<std::streamoff>(end) < 12)
        throw std::runtime_error("The generated AVI is too short to contain a RIFF header.");
    const auto fileSize = static_cast<std::uint64_t>(static_cast<std::streamoff>(end));
    if (fileSize > static_cast<std::uint64_t>(std::numeric_limits<std::uint32_t>::max()) + 8)
        throw std::runtime_error("AVI frame review supports classic RIFF files up to 4 GiB.");

    const auto readAt = [&file, fileSize](std::uint64_t offset, void* output, std::size_t count) {
        if (offset > fileSize || count > fileSize - offset ||
            offset > static_cast<std::uint64_t>(std::numeric_limits<std::streamoff>::max())) return false;
        file.clear();
        file.seekg(static_cast<std::streamoff>(offset), std::ios::beg);
        return file && static_cast<bool>(file.read(static_cast<char*>(output), static_cast<std::streamsize>(count))) &&
            file.gcount() == static_cast<std::streamsize>(count);
    };

    std::array<std::uint8_t, 12> riff{};
    if (!readAt(0, riff.data(), riff.size()) || !avi_mjpeg_detail::FourCc(riff.data(), "RIFF") ||
        !avi_mjpeg_detail::FourCc(riff.data() + 8, "AVI "))
        throw std::runtime_error("Video frame review accepts RIFF AVI files only.");
    const std::uint64_t riffEnd = static_cast<std::uint64_t>(avi_mjpeg_detail::ReadLe32(riff.data() + 4)) + 8;
    if (riffEnd != fileSize || riffEnd < riff.size())
        throw std::runtime_error("The generated AVI has an invalid RIFF length.");

    std::uint64_t moviBegin = 0;
    std::uint64_t moviEnd = 0;
    std::size_t riffChunks = 0;
    for (std::uint64_t position = riff.size(); position < riffEnd;) {
        if (++riffChunks > 1024) throw std::runtime_error("The generated AVI contains too many RIFF chunks for frame review.");
        if (riffEnd - position < 8) throw std::runtime_error("The generated AVI has a truncated chunk header.");
        std::array<std::uint8_t, 8> chunk{};
        if (!readAt(position, chunk.data(), chunk.size()))
            throw std::runtime_error("The generated AVI chunk header could not be read.");
        const auto dataBegin = position + chunk.size();
        const std::uint64_t dataEnd = dataBegin + avi_mjpeg_detail::ReadLe32(chunk.data() + 4);
        const std::uint64_t next = dataEnd + (avi_mjpeg_detail::ReadLe32(chunk.data() + 4) & 1);
        if (dataEnd > riffEnd || next > riffEnd)
            throw std::runtime_error("The generated AVI contains a chunk outside its RIFF bounds.");
        if (avi_mjpeg_detail::FourCc(chunk.data(), "LIST")) {
            if (dataEnd - dataBegin < 4) throw std::runtime_error("The generated AVI contains a malformed LIST chunk.");
            std::array<std::uint8_t, 4> listType{};
            if (!readAt(dataBegin, listType.data(), listType.size()))
                throw std::runtime_error("The generated AVI LIST type could not be read.");
            if (avi_mjpeg_detail::FourCc(listType.data(), "movi")) {
                if (moviEnd) throw std::runtime_error("The generated AVI contains multiple movi lists.");
                moviBegin = dataBegin + listType.size();
                moviEnd = dataEnd;
            }
        }
        position = next;
    }
    if (!moviEnd || moviBegin > moviEnd)
        throw std::runtime_error("The generated AVI has no valid movi list.");

    struct FrameLocation { std::uint64_t offset; std::uint32_t size; };
    std::vector<FrameLocation> frames;
    std::size_t moviChunks = 0;
    for (std::uint64_t position = moviBegin; position < moviEnd;) {
        if (++moviChunks > 1024) throw std::runtime_error("The generated AVI contains too many movi chunks for frame review.");
        if (moviEnd - position < 8) throw std::runtime_error("The generated AVI has a truncated movi chunk header.");
        std::array<std::uint8_t, 8> chunk{};
        if (!readAt(position, chunk.data(), chunk.size()))
            throw std::runtime_error("The generated AVI movi chunk could not be read.");
        const auto dataBegin = position + chunk.size();
        const auto size = avi_mjpeg_detail::ReadLe32(chunk.data() + 4);
        const std::uint64_t dataEnd = dataBegin + size;
        const std::uint64_t next = dataEnd + (size & 1);
        if (dataEnd > moviEnd || next > moviEnd)
            throw std::runtime_error("The generated AVI contains a frame outside its movi bounds.");
        if (avi_mjpeg_detail::FourCc(chunk.data(), "00dc")) {
            if (frames.size() >= maxFrames)
                throw std::runtime_error("Video frame review accepts at most 81 generated frames.");
            frames.push_back({dataBegin, size});
        }
        position = next;
    }
    if (frames.empty()) throw std::runtime_error("The generated AVI contains no MJPEG video frames.");

    std::vector<std::size_t> selected{0};
    if (frames.size() > 2) selected.push_back(frames.size() / 2);
    if (frames.size() > 1) selected.push_back(frames.size() - 1);

    std::uint64_t totalBytes = 0;
    for (const auto index : selected) {
        if (frames[index].size < 4 || frames[index].size > maxReviewBytes - totalBytes)
            throw std::runtime_error("The sampled AVI frames exceed Maya's 12 MiB vision-review limit.");
        totalBytes += frames[index].size;
    }

    std::vector<MjpegAviFrameSample> samples;
    samples.reserve(selected.size());
    for (const auto index : selected) {
        MjpegAviFrameSample sample;
        sample.frameNumber = static_cast<std::uint32_t>(index + 1);
        sample.frameCount = static_cast<std::uint32_t>(frames.size());
        sample.jpeg.resize(frames[index].size);
        if (!readAt(frames[index].offset, sample.jpeg.data(), sample.jpeg.size()))
            throw std::runtime_error("A sampled MJPEG frame could not be read completely.");
        if (sample.jpeg[0] != 0xff || sample.jpeg[1] != 0xd8 ||
            sample.jpeg[sample.jpeg.size() - 2] != 0xff || sample.jpeg.back() != 0xd9)
            throw std::runtime_error("The generated AVI frame is not a complete JPEG image.");
        samples.push_back(std::move(sample));
    }
    return samples;
}

} // namespace maya_broker
