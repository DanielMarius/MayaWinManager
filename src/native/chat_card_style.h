#pragma once
namespace maya_personalization
{
inline COLORREF userColor = CLR_INVALID, agentColor = CLR_INVALID;
inline std::wstring agentName = L"Maya";
inline COLORREF ReadColor(const Json &prefs, const char *key)
{
    if (!prefs.is_object() || !prefs.contains(key) || !prefs[key].is_number_integer()) return CLR_INVALID;
    const auto value = prefs[key].get<int64_t>();
    return value >= 0 && value <= 0xffffff ? static_cast<COLORREF>(value) : CLR_INVALID;
}
inline void LoadColors(const Json &prefs)
{
    userColor = ReadColor(prefs, "chat_user_color");
    agentColor = ReadColor(prefs, "chat_agent_color");
}
inline void SaveColors(Json &prefs)
{
    if (userColor != CLR_INVALID) prefs["chat_user_color"] = static_cast<uint32_t>(userColor);
    if (agentColor != CLR_INVALID) prefs["chat_agent_color"] = static_cast<uint32_t>(agentColor);
}
constexpr int SideIndentTwips = 1080;
constexpr int CardPaddingTwips = 240;
inline COLORREF CardColor(bool user)
{
    const auto color = user ? userColor : agentColor;
    return color != CLR_INVALID ? color : user ? C_CARD3 : C_CARD2;
}
inline void DrawCards(HWND h, HDC dc)
{
    if (!dc) return;
    RECT client{}; GetClientRect(h, &client);
    if (client.right < 40 || client.bottom < 20) return;
    const int dpi = GetDpiForWindow(h), inset = MulDiv(4, dpi, 96), radius = MulDiv(12, dpi, 96);
    TEXTMETRICW metrics{}; GetTextMetricsW(dc, &metrics);
    const int line = std::max(MulDiv(18, dpi, 96), (int)metrics.tmHeight);
    POINT topPoint{1, 0}, bottomPoint{1, client.bottom - 1};
    const LONG firstVisible = (LONG)SendMessageW(h, EM_CHARFROMPOS, 0, (LPARAM)&topPoint);
    const LONG lastVisible = (LONG)SendMessageW(h, EM_CHARFROMPOS, 0, (LPARAM)&bottomPoint);
    const int saved = SaveDC(dc); IntersectClipRect(dc, 0, 0, client.right, client.bottom);
    SelectObject(dc, GetStockObject(NULL_BRUSH));
    auto draw = [&](LONG start, LONG end, bool user) {
        if (end <= start || (firstVisible >= 0 && end < firstVisible) || (lastVisible >= 0 && start > lastVisible)) return;
        POINTL first{}, last{};
        SendMessageW(h, EM_POSFROMCHAR, (WPARAM)&first, start);
        SendMessageW(h, EM_POSFROMCHAR, (WPARAM)&last, end - 1);
        const int top = (int)first.y - inset;
        // Rich Edit maps the exclusive end to the next paragraph. Using it
        // extends this card into the following one. Bound by the last character.
        int bottom = (int)last.y + line + inset + MulDiv(12, dpi, 96);
        LONG next = std::numeric_limits<LONG>::max();
        for (const auto &range : g_userMessageRanges) if (range.start > start) next = std::min(next, range.start);
        for (const auto &range : g_assistantMessageRanges) if (range.start > start) next = std::min(next, range.start);
        if (g_liveAssistantMessageStart > start) next = std::min(next, g_liveAssistantMessageStart);
        if (next != std::numeric_limits<LONG>::max())
        {
            POINTL nextPoint{};
            SendMessageW(h, EM_POSFROMCHAR, (WPARAM)&nextPoint, next);
            bottom = std::min(bottom, (int)nextPoint.y - inset - 2);
        }
        if (bottom <= 0 || top >= client.bottom || bottom <= top) return;
        const COLORREF base = CardColor(user);
        const int side = MulDiv(SideIndentTwips, dpi, 1440);
        // Tint the untouched Rich Edit background inside the card while retaining its
        // text, link and selection pixels. A DIB also works when printing the control.
        const int left = (user ? side : inset) + 1, right = client.right - (user ? inset : side) - 1;
        const int visibleTop = std::max(0, top), visibleBottom = std::min((int)client.bottom, bottom);
        const int width = right - left, height = visibleBottom - visibleTop;
        if (width > 0 && height > 0)
        {
            BITMAPINFO info{}; info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
            info.bmiHeader.biWidth = width; info.bmiHeader.biHeight = -height;
            info.bmiHeader.biPlanes = 1; info.bmiHeader.biBitCount = 32; info.bmiHeader.biCompression = BI_RGB;
            void *pixels = nullptr;
            HBITMAP bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &pixels, nullptr, 0);
            HDC buffer = CreateCompatibleDC(dc);
            HRGN clip = CreateRoundRectRgn(left, top, right + 1, bottom + 1, radius, radius);
            if (bitmap && buffer && pixels && clip)
            {
                HGDIOBJ old = SelectObject(buffer, bitmap);
                if (BitBlt(buffer, 0, 0, width, height, dc, left, visibleTop, SRCCOPY))
                {
                    GdiFlush();
                    const auto rgb = [](COLORREF c) { return (DWORD(GetRValue(c)) << 16) | (DWORD(GetGValue(c)) << 8) | GetBValue(c); };
                    const DWORD background = rgb(C_CARD), tint = rgb(base);
                    auto *p = static_cast<DWORD *>(pixels);
                    for (size_t i = 0, count = size_t(width) * height; i < count; ++i)
                        if ((p[i] & 0x00ffffff) == background) p[i] = tint;
                    POINT origin{0, 0}; LPtoDP(dc, &origin, 1); OffsetRgn(clip, origin.x, origin.y);
                    const int state = SaveDC(dc); ExtSelectClipRgn(dc, clip, RGN_AND);
                    BitBlt(dc, left, visibleTop, width, height, buffer, 0, 0, SRCCOPY);
                    RestoreDC(dc, state);
                }
                SelectObject(buffer, old);
            }
            if (clip) DeleteObject(clip);
            if (bitmap) DeleteObject(bitmap);
            if (buffer) DeleteDC(buffer);
        }
        const COLORREF edge = user ? C_CYAN : C_PURPLE;
        HPEN pen = CreatePen(PS_SOLID, 1, edge);
        if (!pen) return;
        HGDIOBJ old = SelectObject(dc, pen);
        RoundRect(dc, user ? side : inset, top, client.right - (user ? inset : side), bottom, radius, radius);
        SelectObject(dc, old); DeleteObject(pen);
    };
    for (const auto &range : g_userMessageRanges) draw(range.start, range.end, true);
    for (const auto &range : g_assistantMessageRanges) draw(range.start, range.end, false);
    if (g_liveAssistantMessageStart >= 0) draw(g_liveAssistantMessageStart, RichTextLength(h), false);
    RestoreDC(dc, saved);
}
inline COLORREF ReadableText(COLORREF background)
{
    auto linear = [](double x) { x /= 255.0; return x <= .04045 ? x / 12.92 : pow((x + .055) / 1.055, 2.4); };
    const double luminance = .2126 * linear(GetRValue(background)) + .7152 * linear(GetGValue(background)) +
                             .0722 * linear(GetBValue(background));
    return luminance > .179 ? RGB(18, 20, 32) : RGB(250, 250, 255);
}
inline void ApplyCard(LONG start, LONG end, bool user)
{
    if (!g_transcript || end <= start) return;
    CHARRANGE selection{}; SendMessageW(g_transcript, EM_EXGETSEL, 0, (LPARAM)&selection);
    CHARRANGE range{start, end}; SendMessageW(g_transcript, EM_EXSETSEL, 0, (LPARAM)&range);
    CHARFORMAT2W cf{}; cf.cbSize = sizeof(cf); cf.dwMask = CFM_BACKCOLOR;
    // The card painter fills the entire rounded surface, including paragraph space.
    cf.crBackColor = CardColor(user);
    cf.dwEffects = CFE_AUTOBACKCOLOR;
    if ((user ? userColor : agentColor) != CLR_INVALID)
    {
        cf.dwMask |= CFM_COLOR; cf.crTextColor = ReadableText(cf.crBackColor);
    }
    SendMessageW(g_transcript, EM_SETCHARFORMAT, SCF_SELECTION, (LPARAM)&cf);
    PARAFORMAT2 pf{}; pf.cbSize = sizeof(pf); pf.dwMask = PFM_ALIGNMENT | PFM_STARTINDENT | PFM_RIGHTINDENT | PFM_SPACEBEFORE | PFM_SPACEAFTER;
    // Both sides use a readable left-aligned text column. The card position identifies the speaker.
    pf.wAlignment = PFA_LEFT;
    pf.dxStartIndent = (user ? SideIndentTwips : 0) + CardPaddingTwips;
    pf.dxRightIndent = (user ? 0 : SideIndentTwips) + CardPaddingTwips;
    pf.dySpaceBefore = 120; pf.dySpaceAfter = 120;
    SendMessageW(g_transcript, EM_SETPARAFORMAT, 0, (LPARAM)&pf);
    SendMessageW(g_transcript, EM_EXSETSEL, 0, (LPARAM)&selection);
}
}
