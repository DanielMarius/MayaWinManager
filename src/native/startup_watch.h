#pragma once
#include "../config.h"
#include <string>
#include <cwchar>

inline bool MayaHealthModelReady(const Json &health)
{
    if (!health.is_object() || !health.contains("model") || !health["model"].is_string() ||
        health["model"].get<std::string>().empty()) return false;
    if (health.contains("unloaded") &&
        (!health["unloaded"].is_boolean() || health["unloaded"].get<bool>())) return false;
    if (health.contains("status") &&
        (!health["status"].is_string() || health["status"].get<std::string>() != "ok")) return false;
    return true;
}

inline std::wstring MayaStartupProgressText(bool restart, unsigned long long seconds)
{
    wchar_t time[32]{};
    swprintf_s(time, L"%02llu:%02llu", seconds / 60, seconds % 60);
    return std::wstring(restart ? L"Restarting Maya" : L"Starting Maya") +
        L" · waiting for the model · " + time + L" elapsed";
}
