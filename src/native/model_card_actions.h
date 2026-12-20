#pragma once
#include <windows.h>
#include <algorithm>
#include "http.h"

inline constexpr int NativeInstalledModelCardHeight = 168;

enum class NativeModelCardAction { Switch, Monitor, Load, Details, Engine, Storage, Delete };

inline const wchar_t *NativeModelCardActionLabel(NativeModelCardAction action, bool loaded) noexcept
{
    switch (action)
    {
    case NativeModelCardAction::Switch: return L"Switch";
    case NativeModelCardAction::Monitor: return L"Monitor";
    case NativeModelCardAction::Load: return loaded ? L"Unload" : L"Load";
    case NativeModelCardAction::Details: return L"Details";
    case NativeModelCardAction::Engine: return L"Engine settings";
    case NativeModelCardAction::Storage: return L"Storage";
    case NativeModelCardAction::Delete: return L"Delete";
    }
    return L"";
}

inline int NativeModelCardActionCount(bool running) noexcept { return running ? 6 : 5; }

inline NativeModelCardAction NativeModelCardActionAt(bool running, int index) noexcept
{
    constexpr NativeModelCardAction active[] = {NativeModelCardAction::Monitor, NativeModelCardAction::Load,
        NativeModelCardAction::Details, NativeModelCardAction::Engine, NativeModelCardAction::Storage, NativeModelCardAction::Delete};
    constexpr NativeModelCardAction idle[] = {NativeModelCardAction::Switch, NativeModelCardAction::Details,
        NativeModelCardAction::Engine, NativeModelCardAction::Storage, NativeModelCardAction::Delete};
    return running ? active[std::clamp(index, 0, 5)] : idle[std::clamp(index, 0, 4)];
}

inline RECT NativeModelCardActionRect(RECT card, int index, bool running) noexcept
{
    const int count = NativeModelCardActionCount(running), gap = 7, inset = 14;
    const int width = std::clamp((card.right - card.left - inset * 2 - gap * (count - 1)) / count, 0L, 108L);
    const int left = card.left + inset + index * (width + gap);
    return {left, card.bottom - 34, left + width, card.bottom - 8};
}

inline std::string NativeModelCardFacts(const Json &model)
{
    if (!model.is_object() || !model.contains("settings") || !model["settings"].is_object()) return {};
    const auto &s = model["settings"];
    std::string text;
    const auto add = [&](const std::string &value) { if (!text.empty()) text += "   ·   "; text += value; };
    if (s.contains("context") && s["context"].is_number_integer() && s["context"].get<int64_t>() > 0)
        add("Context " + std::to_string(s["context"].get<int64_t>()) + " tokens");
    if (s.contains("draft") && s["draft"].is_string()) add("Draft " + s["draft"].get<std::string>());
    if (s.contains("gpus") && s["gpus"].is_array()) add("GPUs " + std::to_string(s["gpus"].size()));
    if (s.contains("images") && s["images"].is_boolean()) add(s["images"].get<bool>() ? "Images on" : "Images off");
    return text;
}

inline std::wstring NativeModelSheetEditText(const std::wstring &text)
{
    std::wstring result;
    result.reserve(text.size());
    for (size_t i = 0; i < text.size(); ++i)
    {
        if (text[i] == L'\n' && (i == 0 || text[i - 1] != L'\r')) result += L'\r';
        result += text[i];
    }
    return result;
}
