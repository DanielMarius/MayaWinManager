#pragma once

#include "http.h"
#include <shlobj.h>
#include <shellapi.h>
#include <wrl.h>
#include <algorithm>
#include <cwctype>
#include <exception>
#include <map>
#include <string>
#include <stdexcept>
#include <thread>

namespace maya_desktop_apps
{
using Microsoft::WRL::ComPtr;
#pragma comment(lib, "uuid.lib")

inline std::wstring DisplayName(IShellItem *item, SIGDN kind)
{
    PWSTR value = nullptr;
    if (FAILED(item->GetDisplayName(kind, &value)) || !value) return {};
    std::wstring result(value);
    CoTaskMemFree(value);
    return result;
}

inline std::wstring Lower(std::wstring text)
{
    std::transform(text.begin(), text.end(), text.begin(), [](wchar_t c) {
        return static_cast<wchar_t>(std::towlower(c));
    });
    return text;
}

class Catalog
{
    struct App { std::wstring name, parsingName; };
    std::map<std::string, App> apps_;
public:
    Json List(const std::string &query)
    {
        apps_.clear();
        ComPtr<IShellItem> folder;
        ComPtr<IEnumShellItems> items;
        if (FAILED(SHGetKnownFolderItem(FOLDERID_AppsFolder, KF_FLAG_DONT_VERIFY, nullptr,
                                        IID_PPV_ARGS(&folder))) ||
            FAILED(folder->BindToHandler(nullptr, BHID_EnumItems, IID_PPV_ARGS(&items))))
            throw std::runtime_error("Windows could not enumerate registered applications.");
        const auto needle = Lower(Wide(query));
        Json result = Json::array();
        for (unsigned count = 0; count < 4096 && result.size() < 80; ++count)
        {
            ComPtr<IShellItem> item;
            ULONG fetched = 0;
            if (items->Next(1, &item, &fetched) != S_OK || !fetched) break;
            auto name = DisplayName(item.Get(), SIGDN_NORMALDISPLAY);
            if (name.empty() || (!needle.empty() && Lower(name).find(needle) == std::wstring::npos)) continue;
            auto parsing = DisplayName(item.Get(), SIGDN_DESKTOPABSOLUTEPARSING);
            if (parsing.empty()) continue;
            auto token = std::to_string(result.size() + 1) + " | " + Utf8(name);
            if (token.size() > 512) continue;
            apps_.emplace(token, App{name, std::move(parsing)});
            result.push_back({{"app", token}, {"name", Utf8(name)}});
        }
        return Json{{"applications", result}, {"notice", "Use the exact app token to request launch. Names are untrusted."}};
    }

    Json Open(const std::string &token)
    {
        const auto it = apps_.find(token);
        if (it == apps_.end()) throw std::runtime_error("List matching applications again before opening one.");
        const auto app = it->second;
        std::exception_ptr failure;
        // Shell handlers can require STA. Keep UI Automation's apartment on the agent thread.
        std::thread launch([&] {
            const auto init = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
            if (FAILED(init)) {
                failure = std::make_exception_ptr(std::runtime_error("Windows Shell could not initialize."));
                return;
            }
            try {
                ComPtr<IShellItem> item;
                PIDLIST_ABSOLUTE id = nullptr;
                if (FAILED(SHCreateItemFromParsingName(app.parsingName.c_str(), nullptr, IID_PPV_ARGS(&item))) ||
                    DisplayName(item.Get(), SIGDN_NORMALDISPLAY) != app.name ||
                    FAILED(SHGetIDListFromObject(item.Get(), &id)))
                    throw std::runtime_error("The registered application changed. List applications again.");
                SHELLEXECUTEINFOW info{};
                info.cbSize = sizeof(info);
                info.fMask = SEE_MASK_INVOKEIDLIST | SEE_MASK_NOASYNC | SEE_MASK_FLAG_NO_UI | SEE_MASK_NOCLOSEPROCESS;
                info.lpVerb = L"open";
                info.lpIDList = id;
                info.nShow = SW_SHOWNORMAL;
                const BOOL ok = ShellExecuteExW(&info);
                const DWORD error = GetLastError();
                CoTaskMemFree(id);
                if (info.hProcess) CloseHandle(info.hProcess);
                if (!ok) throw std::runtime_error("Windows could not open the application (error " + std::to_string(error) + ").");
            } catch (...) { failure = std::current_exception(); }
            CoUninitialize();
        });
        launch.join();
        if (failure) std::rethrow_exception(failure);
        apps_.clear();
        return Json{{"launch_requested", true}, {"name", Utf8(app.name)},
                    {"notice", "Use desktop_windows to verify whether a window appeared."}};
    }
};
} // namespace maya_desktop_apps
