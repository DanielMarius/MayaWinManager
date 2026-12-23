#pragma once
#include "mobile_pair_payload.h"
// Modeless, local-only pairing display. The QR contains a short-lived secret.
namespace maya_pair_qr
{
inline HWND window{};
inline HWND detailBox{}, copyButton{};
inline HICON logo{};
constexpr int LogoModules = 7, LogoBackingModules = 9;
inline std::unique_ptr<qrcodegen::QrCode> code;
inline std::wstring address, details;
inline LRESULT CALLBACK Proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m == WM_CREATE)
    {
        logo = (HICON)LoadImageW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(101), IMAGE_ICON, 48, 48, LR_DEFAULTCOLOR);
        detailBox = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", details.c_str(),
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL,
            0, 0, 0, 0, h, nullptr, GetModuleHandleW(nullptr), nullptr);
        copyButton = CreateWindowW(L"BUTTON", L"Copy details", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
            0, 0, 0, 0, h, reinterpret_cast<HMENU>(1), GetModuleHandleW(nullptr), nullptr);
        for (auto child : {detailBox, copyButton})
            if (child) SendMessageW(child, WM_SETFONT, reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)), TRUE);
        return 0;
    }
    if (m == WM_SIZE)
    {
        const int width = LOWORD(l), height = HIWORD(l);
        if (detailBox) MoveWindow(detailBox, 12, std::max(0, height - 151), std::max(1, width - 24), 104, TRUE);
        if (copyButton) MoveWindow(copyButton, std::max(12, width - 132), std::max(0, height - 39), 120, 29, TRUE);
        InvalidateRect(h, nullptr, TRUE);
        return 0;
    }
    if (m == WM_COMMAND && LOWORD(w) == 1 && HIWORD(w) == BN_CLICKED)
    {
        if (!OpenClipboard(h)) return 0;
        const SIZE_T bytes = (details.size() + 1) * sizeof(wchar_t);
        HGLOBAL data = GlobalAlloc(GMEM_MOVEABLE, bytes);
        if (data)
        {
            if (void *dest = GlobalLock(data))
            {
                memcpy(dest, details.c_str(), bytes); GlobalUnlock(data);
                if (!EmptyClipboard() || !SetClipboardData(CF_UNICODETEXT, data)) GlobalFree(data);
            }
            else GlobalFree(data);
        }
        CloseClipboard();
        return 0;
    }
    if (m == WM_PAINT)
    {
        PAINTSTRUCT ps{}; HDC dc=BeginPaint(h,&ps); RECT r{}; GetClientRect(h,&r);
        FillRect(dc,&r,(HBRUSH)GetStockObject(WHITE_BRUSH));
        if (code)
        {
            const int n=code->getSize(), scale=std::max(1,std::min<int>((r.right-32)/(n+8),(r.bottom-188)/(n+8)));
            const int x=(r.right-(n+8)*scale)/2+4*scale, y=12+4*scale;
            HBRUSH black=(HBRUSH)GetStockObject(BLACK_BRUSH);
            for(int j=0;j<n;++j) for(int i=0;i<n;++i) if(code->getModule(i,j))
            { RECT p{x+i*scale,y+j*scale,x+(i+1)*scale,y+(j+1)*scale}; FillRect(dc,&p,black); }
            if (logo && scale >= 2)
            {
                const int centerX = x + n * scale / 2, centerY = y + n * scale / 2;
                const int pad = LogoBackingModules * scale / 2, icon = LogoModules * scale;
                RECT backing{centerX-pad, centerY-pad, centerX+pad, centerY+pad};
                FillRect(dc, &backing, (HBRUSH)GetStockObject(WHITE_BRUSH));
                DrawIconEx(dc, centerX-icon/2, centerY-icon/2, logo, icon, icon, 0, nullptr, DI_NORMAL);
            }
            SetBkMode(dc,TRANSPARENT); SetTextColor(dc,RGB(28,38,58));
            const auto label=L"Scan in Maya Mobile · "+address;
            RECT text{8,r.bottom-185,r.right-8,r.bottom-154};
            DrawTextW(dc,label.c_str(),-1,&text,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        }
        EndPaint(h,&ps); return 0;
    }
    if(m==WM_CLOSE) { DestroyWindow(h); return 0; }
    if(m==WM_NCDESTROY) { window=nullptr; detailBox=nullptr; copyButton=nullptr; if(logo) DestroyIcon(logo); logo=nullptr; code.reset(); address.clear(); details.clear(); }
    return DefWindowProcW(h,m,w,l);
}
inline bool Show(HWND owner, HINSTANCE inst, const std::wstring &host, int port,
                 const std::wstring &pin, const std::wstring &secret)
{
    const auto ascii = Payload(host, port, pin, secret);
    if (ascii.empty()) return false;
    try { code=std::make_unique<qrcodegen::QrCode>(qrcodegen::QrCode::encodeText(ascii.c_str(),qrcodegen::QrCode::Ecc::HIGH)); }
    catch (...) { return false; }
    address=host;
    details=L"PC LAN IPv4: " + host + L"    Port: " + std::to_wstring(port) +
            L"\r\nSHA-256: " + pin + L"\r\nOne-time code: " + secret;
    if(window && IsWindow(window)) {
        if (detailBox) SetWindowTextW(detailBox, details.c_str());
        InvalidateRect(window,nullptr,TRUE); ShowWindow(window,SW_SHOW); SetForegroundWindow(window); return true;
    }
    WNDCLASSEXW wc{};wc.cbSize=sizeof(wc);wc.lpfnWndProc=Proc;wc.hInstance=inst;
    wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.lpszClassName=L"MayaPairQrWindow";
    if(!RegisterClassExW(&wc) && GetLastError()!=ERROR_CLASS_ALREADY_EXISTS) return false;
    RECT r{};GetWindowRect(owner,&r);
    window=CreateWindowExW(WS_EX_TOOLWINDOW,wc.lpszClassName,L"Maya Mobile · one-time pairing",
        WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU, r.left+40,r.top+60,500,630,owner,nullptr,inst,nullptr);
    if(!window) { code.reset(); return false; }
    ShowWindow(window,SW_SHOW);return true;
}
inline void Close() { if(window && IsWindow(window)) DestroyWindow(window); }
}
