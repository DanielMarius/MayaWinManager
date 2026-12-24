#pragma once

#include <winsock2.h>
#include <windows.h>
#include <wincred.h>
#include <bcrypt.h>
#include <objbase.h>
#pragma comment(lib, "bcrypt.lib")
#pragma comment(lib, "ole32.lib")
#include <filesystem>
#include <fstream>
#include <array>
#include <mutex>
#include <string>
#include <sstream>
#include <iomanip>
#include "agent_workspace.h"
#include "../../Broker/src/broker_paths.h"

namespace maya_agent_video_tools
{
namespace fs = std::filesystem;
inline constexpr wchar_t Version[] = L"8.1.4-43-gfc652537fd";
inline constexpr char ArchiveHash[] = "046d88b422db18a2cc5b6dc965f2efbaba7d199227bf2ed190b619654f4ddfc7";
inline constexpr wchar_t ArchivePath[] = L"/BtbN/FFmpeg-Builds/releases/download/autobuild-2026-12-23-12-40/ffmpeg-n8.1.4-43-gfc652537fd-win64-lgpl-shared-8.1.zip";
struct FileHash { const wchar_t *name; const char *sha256; };
inline constexpr FileHash Files[] = {
    {L"avfilter-11.dll", "102017835846202084e801efa5c1bbb310f8d12483902e24f30d3cd6fe8dfd6c"},
    {L"ffprobe.exe", "9cdf1a3256994cab397862e376741b009b7f0db978c61758277e8b9edfa57b58"},
    {L"ffmpeg.exe", "157af4b4b6a651e851141b442ca57edd118b5b05eb41572a9db2f3e7cff0cd1a"},
    {L"avformat-62.dll", "92c644ae42648175999774d5ec8af8ff7594edbc6fd7f77227b8c6d1d1571a5c"},
    {L"swresample-6.dll", "cf0ae299cc47d1e9d4bd0249fb7a4287a07207ef8bea4c2131278a54bfe6dac3"},
    {L"avutil-60.dll", "eaf963629a503ea2782e73af8146b6c1c94240744a39dce53a4a0b441bff42b5"},
    {L"avcodec-62.dll", "9ad7e2ee643e53d39d9898f5916488b6bbbbe4ba8e9ea287cc5a016572c9f0cc"},
    {L"avdevice-62.dll", "550fce8879672b3f57faeeebde535a5666282b9b82ba50de34f3305562b935d5"},
    {L"swscale-9.dll", "b4d4bfbf85b81f1a2fac2550f565c2e112f6a9d8c553263992ff37c258f71340"}
};
inline std::string FileSha256(const fs::path &path)
{
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                              FILE_FLAG_SEQUENTIAL_SCAN | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (file == INVALID_HANDLE_VALUE) return {};
    struct FileGuard { HANDLE h; ~FileGuard() { CloseHandle(h); } } fg{file};
    BY_HANDLE_FILE_INFORMATION info{};
    if (!GetFileInformationByHandle(file, &info) || (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) return {};
    BCRYPT_ALG_HANDLE alg = nullptr; BCRYPT_HASH_HANDLE hash = nullptr;
    struct HashGuard { BCRYPT_ALG_HANDLE &a; BCRYPT_HASH_HANDLE &h;
        ~HashGuard() { if (h) BCryptDestroyHash(h); if (a) BCryptCloseAlgorithmProvider(a, 0); } } hg{alg, hash};
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) < 0 ||
        BCryptCreateHash(alg, &hash, nullptr, 0, nullptr, 0, 0) < 0) return {};
    std::array<UCHAR, 65536> buffer{};
    for (;;) {
        DWORD n = 0;
        if (!ReadFile(file, buffer.data(), static_cast<DWORD>(buffer.size()), &n, nullptr)) return {};
        if (!n) break;
        if (BCryptHashData(hash, buffer.data(), n, 0) < 0) return {};
    }
    std::array<UCHAR, 32> digest{};
    if (BCryptFinishHash(hash, digest.data(), static_cast<ULONG>(digest.size()), 0) < 0) return {};
    std::ostringstream result; result << std::hex << std::setfill('0');
    for (auto byte : digest) result << std::setw(2) << static_cast<unsigned>(byte);
    return result.str();
}
inline fs::path PluginPath(const fs::path &manager)
{
    return maya_broker::BrokerWritableDataRoot(manager) / L"plugins" / L"video-analysis";
}
inline fs::path PluginDirectory(const fs::path &manager)
{
    return maya_broker::BrokerEnsureDirectories(maya_broker::BrokerWritableDataRoot(manager),
                                                {L"plugins", L"video-analysis"});
}
inline fs::path ManagedBin(const fs::path &plugin) { return plugin / L"ffmpeg" / Version / L"bin"; }
inline bool ValidManaged(const fs::path &bin)
{
    for (const auto &file : Files) if (FileSha256(bin / file.name) != file.sha256) return false;
    return true;
}
inline fs::path ConfigFile(const fs::path &plugin) { return plugin / L"config.json"; }
inline std::wstring ConfiguredBin(const fs::path &plugin)
{
    const auto path = ConfigFile(plugin);
    std::error_code ec;
    if (!fs::exists(path, ec)) return {};
    if (ec || fs::file_size(path, ec) > 32768 || ec) throw std::runtime_error("Video plugin configuration is unavailable.");
    std::ifstream in(path, std::ios::binary);
    const auto doc = Json::parse(in, nullptr, false);
    if (!doc.is_object() || !doc.contains("ffmpeg_bin") || !doc["ffmpeg_bin"].is_string())
        throw std::runtime_error("Invalid video plugin configuration.");
    return Wide(doc["ffmpeg_bin"].get<std::string>());
}
struct Tools { fs::path ffmpeg, ffprobe; bool managed = false; explicit operator bool() const { return !ffmpeg.empty() && !ffprobe.empty(); } };
inline Tools InDirectory(const fs::path &bin, bool managed = false)
{
    if (!bin.is_absolute()) return {};
    std::error_code ec;
    const auto ffmpeg = bin / L"ffmpeg.exe", ffprobe = bin / L"ffprobe.exe";
    DWORD a = 0, b = 0;
    if (!fs::is_regular_file(ffmpeg, ec) || ec || !fs::is_regular_file(ffprobe, ec) || ec ||
        !GetBinaryTypeW(ffmpeg.c_str(), &a) || !GetBinaryTypeW(ffprobe.c_str(), &b) ||
        (a != SCS_64BIT_BINARY && a != SCS_32BIT_BINARY) || (b != SCS_64BIT_BINARY && b != SCS_32BIT_BINARY)) return {};
    return {ffmpeg, ffprobe, managed};
}
inline Tools Resolve(const fs::path &plugin, bool verifyManaged)
{
    const auto configured = ConfiguredBin(plugin);
    if (!configured.empty()) {
        auto tools = InDirectory(fs::path(configured));
        if (!tools) throw std::runtime_error("The configured FFmpeg folder must contain ffmpeg.exe and ffprobe.exe.");
        return tools;
    }
    const auto bin = ManagedBin(plugin);
    if (auto tools = InDirectory(bin, true)) {
        if (verifyManaged && !ValidManaged(bin)) throw std::runtime_error("Managed FFmpeg failed its integrity check.");
        return tools;
    }
    try {
        auto ffmpeg = maya_agent_workspace::FindDevelopmentProgram("ffmpeg");
        auto ffprobe = maya_agent_workspace::FindDevelopmentProgram("ffprobe");
        return {ffmpeg, ffprobe, false};
    } catch (const std::exception &) { return {}; }
}
inline void SaveBin(const fs::path &plugin, const std::wstring &bin)
{
    static std::mutex mutex; std::lock_guard<std::mutex> lock(mutex);
    if (!bin.empty() && (!fs::path(bin).is_absolute() || !InDirectory(fs::path(bin))))
        throw std::runtime_error("Choose an absolute folder containing ffmpeg.exe and ffprobe.exe.");
    const auto file = ConfigFile(plugin);
    GUID id{}; if (FAILED(CoCreateGuid(&id))) throw std::runtime_error("Could not create a configuration identifier.");
    wchar_t guid[40]{}; StringFromGUID2(id, guid, 40);
    const auto fresh = plugin / (std::wstring(L"config-") + guid + L".tmp");
    const auto backup = plugin / (std::wstring(L"config-backup-") + guid + L".json");
    const auto content = Json{{"ffmpeg_bin", Utf8(bin)}}.dump(2);
    HANDLE out = CreateFileW(fresh.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (out == INVALID_HANDLE_VALUE) throw std::runtime_error("Could not create video configuration.");
    DWORD written = 0;
    const bool ok = WriteFile(out, content.data(), static_cast<DWORD>(content.size()), &written, nullptr) &&
                    written == content.size() && FlushFileBuffers(out);
    CloseHandle(out);
    if (!ok) throw std::runtime_error("Could not write video configuration.");
    if (GetFileAttributesW(file.c_str()) != INVALID_FILE_ATTRIBUTES) {
        if (!CopyFileW(file.c_str(), backup.c_str(), TRUE) || FileSha256(file).empty() ||
            FileSha256(file) != FileSha256(backup)) throw std::runtime_error("Could not verify the video configuration backup.");
    }
    if (!MoveFileExW(fresh.c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        throw std::runtime_error("Could not replace the video configuration.");
}
} // namespace maya_agent_video_tools
