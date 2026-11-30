#pragma once

#include "../../src/config.h"
#include <algorithm>

namespace maya_broker {

class BrokerSettingsStore {
public:
    std::vector<std::filesystem::path> ModelRoots(const std::filesystem::path& managerRoot) const {
        std::vector<std::filesystem::path> result{managerRoot / L"Broker" / L"assets"};
        HKEY key = nullptr;
        if (RegOpenKeyExW(HKEY_CURRENT_USER, KeyPath, 0, KEY_QUERY_VALUE, &key) != ERROR_SUCCESS)
            return result;
        DWORD type = 0, bytes = 0;
        LONG status = RegQueryValueExW(key, L"MediaModelRoots", nullptr, &type, nullptr, &bytes);
        if (status != ERROR_SUCCESS || type != REG_SZ || bytes < sizeof(wchar_t) || bytes > 1024 * 1024) {
            RegCloseKey(key);
            return result;
        }
        std::wstring stored(bytes / sizeof(wchar_t), L'\0');
        status = RegQueryValueExW(key, L"MediaModelRoots", nullptr, &type,
                                  reinterpret_cast<BYTE*>(stored.data()), &bytes);
        RegCloseKey(key);
        if (status != ERROR_SUCCESS) return result;
        while (!stored.empty() && stored.back() == L'\0') stored.pop_back();
        const auto parsed = Json::parse(Utf8(stored), nullptr, false);
        if (!parsed.is_array() || parsed.size() > 8) return result;
        for (const auto& item : parsed) {
            if (!item.is_string()) continue;
            const std::filesystem::path root(Wide(item.get<std::string>()));
            if (!root.is_absolute()) continue;
            if (std::none_of(result.begin(), result.end(), [&](const auto& current) {
                    return SamePath(current.wstring(), root.wstring());
                })) result.push_back(root);
            if (result.size() >= 8) break;
        }
        return result;
    }

    void SaveModelRoots(const std::vector<std::filesystem::path>& roots) const {
        if (roots.size() > 7) throw std::runtime_error("Add no more than seven extra media model folders.");
        Json values = Json::array();
        std::vector<std::filesystem::path> seen;
        for (const auto& root : roots) {
            if (!root.is_absolute()) throw std::runtime_error("Media model folders must use absolute paths.");
            std::error_code error;
            const auto canonical = std::filesystem::canonical(root, error);
            if (error || !std::filesystem::is_directory(canonical))
                throw std::runtime_error("A selected media model folder is unavailable.");
            if (std::none_of(seen.begin(), seen.end(), [&](const auto& current) {
                    return SamePath(current.wstring(), canonical.wstring());
                })) {
                seen.push_back(canonical);
                values.push_back(Utf8(canonical.wstring()));
            }
        }
        HKEY key = nullptr;
        DWORD disposition = 0;
        const LONG created = RegCreateKeyExW(HKEY_CURRENT_USER, KeyPath, 0, nullptr, 0, KEY_SET_VALUE,
                                              nullptr, &key, &disposition);
        if (created != ERROR_SUCCESS) throw std::runtime_error("Windows could not save Broker settings.");
        const auto text = Wide(values.dump());
        const DWORD bytes = static_cast<DWORD>((text.size() + 1) * sizeof(wchar_t));
        const LONG saved = RegSetValueExW(key, L"MediaModelRoots", 0, REG_SZ,
                                          reinterpret_cast<const BYTE*>(text.c_str()), bytes);
        RegCloseKey(key);
        if (saved != ERROR_SUCCESS) throw std::runtime_error("Windows could not save Broker model folders.");
    }

private:
    static constexpr wchar_t KeyPath[] = L"Software\\MayaXS\\WinManager\\Broker";
};

} // namespace maya_broker
