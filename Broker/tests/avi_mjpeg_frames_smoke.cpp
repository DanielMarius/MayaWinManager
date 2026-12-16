#include "../src/avi_mjpeg_frames.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <stdexcept>

using namespace maya_broker;

static void Require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

static void FourCc(std::vector<std::uint8_t>& bytes, const char* text) {
    bytes.insert(bytes.end(), text, text + 4);
}

static void Put32(std::vector<std::uint8_t>& bytes, std::uint32_t value) {
    bytes.push_back(static_cast<std::uint8_t>(value));
    bytes.push_back(static_cast<std::uint8_t>(value >> 8));
    bytes.push_back(static_cast<std::uint8_t>(value >> 16));
    bytes.push_back(static_cast<std::uint8_t>(value >> 24));
}

static void Patch32(std::vector<std::uint8_t>& bytes, std::size_t offset, std::uint32_t value) {
    for (unsigned shift = 0; shift < 32; shift += 8)
        bytes[offset + shift / 8] = static_cast<std::uint8_t>(value >> shift);
}

static std::vector<std::uint8_t> MakeAvi() {
    std::vector<std::uint8_t> bytes;
    FourCc(bytes, "RIFF"); Put32(bytes, 0); FourCc(bytes, "AVI ");
    FourCc(bytes, "LIST"); Put32(bytes, 0); FourCc(bytes, "movi");
    for (std::uint8_t frame = 0; frame < 5; ++frame) {
        FourCc(bytes, "00dc"); Put32(bytes, 6);
        bytes.insert(bytes.end(), {0xff, 0xd8, frame, 0xa0, 0xff, 0xd9});
    }
    Patch32(bytes, 16, static_cast<std::uint32_t>(bytes.size() - 20));
    Patch32(bytes, 4, static_cast<std::uint32_t>(bytes.size() - 8));
    return bytes;
}

static void WriteFixture(const std::filesystem::path& path, const std::vector<std::uint8_t>& bytes) {
    if (std::filesystem::exists(path)) throw std::runtime_error("The unique AVI fixture path already exists.");
    std::ofstream file(path, std::ios::binary | std::ios::out);
    if (!file || !file.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size())))
        throw std::runtime_error("The synthetic AVI fixture could not be written.");
}

int main() {
    try {
        const auto suffix = std::chrono::steady_clock::now().time_since_epoch().count();
        const auto root = std::filesystem::current_path();
        const auto validPath = root / ("avi-mjpeg-valid-" + std::to_string(suffix) + ".avi");
        const auto invalidPath = root / ("avi-mjpeg-invalid-" + std::to_string(suffix) + ".avi");
        const auto valid = MakeAvi();
        WriteFixture(validPath, valid);
        const auto samples = ReadAviMjpegFrameSamples(validPath);
        Require(samples.size() == 3, "The AVI reader did not return three bounded samples.");
        Require(samples[0].frameNumber == 1 && samples[1].frameNumber == 3 && samples[2].frameNumber == 5,
                "The AVI reader did not select the first, middle, and final frames.");
        Require(samples[0].frameCount == 5 && samples[2].frameCount == 5,
                "The AVI reader reported an incorrect frame count.");
        Require(samples[1].jpeg.size() == 6 && samples[1].jpeg[2] == 2,
                "The sampled MJPEG bytes were not copied intact.");

        auto invalid = valid;
        Patch32(invalid, 28, 0xffffffffu);
        WriteFixture(invalidPath, invalid);
        bool rejected = false;
        try { (void)ReadAviMjpegFrameSamples(invalidPath); }
        catch (const std::exception&) { rejected = true; }
        Require(rejected, "An out-of-bounds AVI frame chunk was accepted.");
        std::cout << "AVI MJPEG frame smoke passed: samples first/middle/last and rejects malformed chunk bounds.\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "AVI MJPEG frame smoke failed: " << e.what() << '\n';
        return 1;
    }
}
