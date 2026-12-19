#pragma once
#include <algorithm>
#include <cwctype>
#include <string>

namespace maya_companion_speech
{
// Only send complete sentences to the speech engine while text is streaming.
inline std::wstring TakeSentence(std::wstring &pending, bool final = false)
{
    size_t end = std::wstring::npos;
    for (size_t i = 0; i < pending.size(); ++i)
    {
        if ((pending[i] == L'.' || pending[i] == L'!' || pending[i] == L'?') &&
            i >= 8 && i + 1 < pending.size() && std::iswspace(pending[i + 1]))
        { end = i + 1; break; }
        if (pending[i] == L'\n' && i >= 24) { end = i + 1; break; }
    }
    if (end == std::wstring::npos && pending.size() > 260)
    {
        end = pending.rfind(L' ', 260);
        if (end == std::wstring::npos) end = 260;
    }
    if (end == std::wstring::npos && final) end = pending.size();
    if (end == std::wstring::npos) return {};
    auto sentence = pending.substr(0, end);
    pending.erase(0, end);
    return sentence;
}

inline std::wstring SpokenText(const std::wstring &text, bool &code)
{
    std::wstring out;
    for (size_t i = 0; i < text.size(); ++i)
    {
        if (text.compare(i, 3, L"```") == 0) { code = !code; i += 2; continue; }
        if (code) continue;
        if (text[i] == L'`' || text[i] == L'*' || text[i] == L'#') continue;
        if (text[i] == L'[')
        {
            const auto close = text.find(L"](", i + 1);
            const auto end = close == std::wstring::npos ? close : text.find(L')', close + 2);
            if (end != std::wstring::npos) { out += text.substr(i + 1, close - i - 1); i = end; continue; }
        }
        if (text.compare(i, 7, L"http://") == 0 || text.compare(i, 8, L"https://") == 0)
        { while (i < text.size() && !std::iswspace(text[i])) ++i; if (i == text.size()) break; }
        if (std::iswspace(text[i])) { if (!out.empty() && out.back() != L' ') out += L' '; }
        else out += text[i];
    }
    while (!out.empty() && out.back() == L' ') out.pop_back();
    return out;
}
inline std::wstring SpokenText(const std::wstring &text)
{
    bool code = false;
    return SpokenText(text, code);
}
}
