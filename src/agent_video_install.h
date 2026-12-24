#pragma once

// Included by the signed Manager Worker after maya_bootstrap.h.
#include "native/agent_video_tools.h"
#include <objbase.h>

namespace maya_agent_video_install
{
namespace fs = std::filesystem;
using namespace maya_agent_video_tools;
inline fs::path Install(const fs::path &plugin)
{
    // The lock is held for the whole download and extraction. Its file remains
    // in place, so another process cannot race by recreating the lock.
    HANDLE lock = CreateFileW((plugin / L"install.lock").c_str(), GENERIC_READ | GENERIC_WRITE, 0,
                              nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (lock == INVALID_HANDLE_VALUE) throw std::runtime_error("FFmpeg installation is already running or unavailable.");
    struct Guard { HANDLE h; ~Guard() { if (h != INVALID_HANDLE_VALUE) CloseHandle(h); } } lockGuard{lock};
    BY_HANDLE_FILE_INFORMATION li{};
    if (!GetFileInformationByHandle(lock, &li) || (li.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT))
        throw std::runtime_error("Unsafe FFmpeg installation lock.");
    const auto installed = ManagedBin(plugin);
    if (ValidManaged(installed)) return installed;
    const auto parent = maya_broker::BrokerEnsureDirectories(plugin, {L"ffmpeg"});
    if (GetFileAttributesW(installed.parent_path().c_str()) != INVALID_FILE_ATTRIBUTES)
        throw std::runtime_error("The managed FFmpeg version folder already exists but failed verification. It was preserved for inspection.");
    GUID id{}; if (FAILED(CoCreateGuid(&id))) throw std::runtime_error("Could not create an installation identifier.");
    wchar_t guid[40]{}; StringFromGUID2(id, guid, 40);
    const auto stage = maya_broker::BrokerEnsureDirectories(parent, {std::wstring(L"stage-") + guid});
    const auto archive = stage / L"ffmpeg.zip";
    HANDLE file = CreateFileW(archive.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) throw std::runtime_error("Could not create the FFmpeg download.");
    try {
        unsigned long long bytes = 0;
        MayaBootstrapHttp(L"github.com", ArchivePath, [&](const char *p, DWORD count) {
            if (bytes + count > 100ULL * 1024 * 1024) return false;
            DWORD written = 0;
            if (!WriteFile(file, p, count, &written, nullptr) || written != count) return false;
            bytes += count; return true;
        });
        if (!FlushFileBuffers(file)) throw std::runtime_error("Could not flush the FFmpeg download.");
    } catch (...) { CloseHandle(file); throw; }
    CloseHandle(file);
    if (FileSha256(archive) != ArchiveHash) throw std::runtime_error("FFmpeg archive SHA-256 verification failed. Download retained.");
    const auto unpack = maya_broker::BrokerEnsureDirectories(stage, {L"unpacked"});
    MayaBootstrapRunTar(archive, unpack);
    const auto source = unpack / L"ffmpeg-n8.1.4-43-gfc652537fd-win64-lgpl-shared-8.1";
    maya_broker::BrokerRequireSafeDirectoryChain(source / L"bin");
    if (!ValidManaged(source / L"bin")) throw std::runtime_error("Extracted FFmpeg files failed verification.");
    if (!MoveFileExW(source.c_str(), installed.parent_path().c_str(), MOVEFILE_WRITE_THROUGH))
        throw std::runtime_error("Could not publish the verified FFmpeg installation.");
    return installed;
}
} // namespace maya_agent_video_install
