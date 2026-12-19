#pragma once
#include "mobile_pair_payload.h"
// Modeless, local-only pairing display. The QR contains a short-lived secret.
namespace maya_pair_qr
{
inline HWND window{};
inline std::unique_ptr<qrcodegen::QrCode> code;
inline std::wstring address;
inline LRESULT CALLBACK Proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m == WM_PAINT)
    {
        PAINTSTRUCT ps{}; HDC dc=BeginPaint(h,&ps); RECT r{}; GetClientRect(h,&r);
        FillRect(dc,&r,(HBRUSH)GetStockObject(WHITE_BRUSH));
        if (code)
        {
            const int n=code->getSize(), scale=std::max(1,std::min<int>((r.right-32)/(n+8),(r.bottom-62)/(n+8)));
            const int x=(r.right-(n+8)*scale)/2+4*scale, y=12+4*scale;
            HBRUSH black=(HBRUSH)GetStockObject(BLACK_BRUSH);
            for(int j=0;j<n;++j) for(int i=0;i<n;++i) if(code->getModule(i,j))
            { RECT p{x+i*scale,y+j*scale,x+(i+1)*scale,y+(j+1)*scale}; FillRect(dc,&p,black); }
            SetBkMode(dc,TRANSPARENT); SetTextColor(dc,RGB(28,38,58));
            const auto label=L"Scan in Maya Mobile · "+address;
            RECT text{8,r.bottom-42,r.right-8,r.bottom-6};
            DrawTextW(dc,label.c_str(),-1,&text,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        }
        EndPaint(h,&ps); return 0;
    }
    if(m==WM_CLOSE) { DestroyWindow(h); return 0; }
    if(m==WM_NCDESTROY) { window=nullptr; code.reset(); address.clear(); }
    return DefWindowProcW(h,m,w,l);
}
inline bool Show(HWND owner, HINSTANCE inst, const std::wstring &host, int port,
                 const std::wstring &pin, const std::wstring &secret)
{
    const auto ascii = Payload(host, port, pin, secret);
    if (ascii.empty()) return false;
    try { code=std::make_unique<qrcodegen::QrCode>(qrcodegen::QrCode::encodeText(ascii.c_str(),qrcodegen::QrCode::Ecc::MEDIUM)); }
    catch (...) { return false; }
    address=host;
    if(window && IsWindow(window)) { InvalidateRect(window,nullptr,TRUE); ShowWindow(window,SW_SHOW); SetForegroundWindow(window); return true; }
    WNDCLASSEXW wc{};wc.cbSize=sizeof(wc);wc.lpfnWndProc=Proc;wc.hInstance=inst;
    wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.lpszClassName=L"MayaPairQrWindow";
    if(!RegisterClassExW(&wc) && GetLastError()!=ERROR_CLASS_ALREADY_EXISTS) return false;
    RECT r{};GetWindowRect(owner,&r);
    window=CreateWindowExW(WS_EX_TOOLWINDOW,wc.lpszClassName,L"Maya Mobile · one-time pairing",
        WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU, r.left+40,r.top+60,430,455,owner,nullptr,inst,nullptr);
    if(!window) { code.reset(); return false; }
    ShowWindow(window,SW_SHOW);return true;
}
inline void Close() { if(window && IsWindow(window)) DestroyWindow(window); }
}
