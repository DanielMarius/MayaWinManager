#pragma once
#include <filesystem>
#include <cstddef>
#include <fstream>
#include <string>

namespace fs = std::filesystem;

enum class NativeClearDataResult { API_KEY_FAILED, CHAT_DATA_FAILED, COMPLETE };

template <class ClearApiKey, class MoveChatData>
inline NativeClearDataResult NativeClearLocalData(ClearApiKey clearApiKey, MoveChatData moveChatData)
{
    if (!clearApiKey()) return NativeClearDataResult::API_KEY_FAILED;
    if (!moveChatData()) return NativeClearDataResult::CHAT_DATA_FAILED;
    return NativeClearDataResult::COMPLETE;
}

inline bool IsNativeChatDataPath(const fs::path &userData, const fs::path &target)
{
    const auto legacy = (userData / L"MayaXS" / L"WinManager" / L"chats").lexically_normal();
    const auto lowIntegrity = (userData.parent_path() / L"LocalLow" / L"MayaXS" / L"WinManager" / L"chats").lexically_normal();
    return target.lexically_normal() == legacy || target.lexically_normal() == lowIntegrity;
}

inline fs::path NativeLowIntegrityChatDataPath(const fs::path &localAppData)
{
    return localAppData.parent_path() / L"LocalLow" / L"MayaXS" / L"WinManager" / L"chats";
}

inline bool MigrateNativeChatDataToLowIntegrity(const fs::path &legacy, const fs::path &destination,
                                                std::wstring &error)
{
    error.clear();
    std::error_code ec;
    auto fail = [&](const wchar_t *message) {
        error = message;
        return false;
    };

    fs::create_directories(destination, ec);
    if (ec) return fail(L"Could not create the low-integrity chat folder.");
    const auto destinationStatus = fs::symlink_status(destination, ec);
    if (ec || fs::is_symlink(destinationStatus) || !fs::is_directory(destinationStatus))
        return fail(L"The low-integrity chat path is not a safe directory.");

    const auto marker = destination.parent_path() / L".chat-data-migrated-v1";
    const auto markerStatus = fs::symlink_status(marker, ec);
    if (!ec && markerStatus.type() != fs::file_type::not_found)
        return !fs::is_symlink(markerStatus) && fs::is_regular_file(markerStatus)
            ? true : fail(L"The chat migration marker is not a regular file.");
    if (ec && ec != std::errc::no_such_file_or_directory)
        return fail(L"Could not inspect the chat migration marker.");
    ec.clear();

    const auto legacyStatus = fs::symlink_status(legacy, ec);
    if (ec == std::errc::no_such_file_or_directory) ec.clear();
    else if (ec) return fail(L"Could not inspect existing Maya Manager chat data.");
    else if (legacyStatus.type() != fs::file_type::not_found)
    {
        if (fs::is_symlink(legacyStatus) || !fs::is_directory(legacyStatus))
            return fail(L"The existing Maya Manager chat folder is not a safe directory.");
        for (fs::recursive_directory_iterator it(legacy, fs::directory_options::none, ec), end;
             it != end; it.increment(ec))
        {
            if (ec) return fail(L"Could not read all existing Maya Manager chat data.");
            const auto status = it->symlink_status(ec);
            if (ec) return fail(L"Could not inspect an existing Maya Manager chat item.");
            if (fs::is_symlink(status))
            {
                it.disable_recursion_pending();
                continue;
            }

            const auto relative = it->path().lexically_relative(legacy);
            if (relative.empty() || relative.is_absolute() || *relative.begin() == L"..")
                return fail(L"An existing chat item escaped its data folder.");
            const auto target = (destination / relative).lexically_normal();
            if (fs::is_directory(status))
            {
                fs::create_directories(target, ec);
                if (ec) return fail(L"Could not copy an existing chat folder.");
            }
            else if (fs::is_regular_file(status))
            {
                fs::create_directories(target.parent_path(), ec);
                if (ec) return fail(L"Could not create a folder for existing chat data.");
                const auto targetStatus = fs::symlink_status(target, ec);
                if (!ec && fs::is_symlink(targetStatus))
                    return fail(L"A destination chat item is a symbolic link.");
                if (ec && ec != std::errc::no_such_file_or_directory)
                    return fail(L"Could not inspect a destination chat item.");
                ec.clear();
                const auto copiedTime = fs::last_write_time(it->path(), ec);
                if (ec) return fail(L"Could not read an existing chat file timestamp.");
                const bool copied = fs::copy_file(it->path(), target, fs::copy_options::skip_existing, ec);
                if (ec) return fail(L"Could not copy an existing Maya Manager chat file.");
                if (copied)
                {
                    fs::last_write_time(target, copiedTime, ec);
                    if (ec) return fail(L"Could not preserve an existing chat file timestamp.");
                }
            }
        }
        if (ec) return fail(L"Could not finish copying existing Maya Manager chat data.");
    }

    std::ofstream migrated(marker, std::ios::binary | std::ios::out | std::ios::app);
    if (!migrated || !(migrated << "Maya Win-Manager chat data migration v1\n").flush())
        return fail(L"Could not record completion of the chat data migration.");
    return true;
}

inline std::wstring NativeDataPageText(size_t chats, size_t folders, const std::wstring &path)
{
    return L"Stored on this PC: " + std::to_wstring(chats) + L" chats and " + std::to_wstring(folders) + L" folders.\r\n\r\n" +
           L"Location: " + path + L"\r\n\r\n" +
           L"Clearing moves native chats, folders, chat preferences, and attached copies to the Recycle Bin. This manager's theme and colors are kept, and its sidebar returns to open. Maya's model, engine settings, and profile API keys are kept; the local API-key override is cleared. Attached originals remain in their source locations.";
}
