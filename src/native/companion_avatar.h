#pragma once
// Included inside maya_companion after the popup controls and provider are declared.
// The avatar is a separate per-pixel-alpha window so its background stays transparent.
inline HWND avatar{};
inline HICON trayIcon{};
inline bool inTray{}, avatarDragging{};
inline int personaIndex = 0;
inline IStream *portraitStream{};
inline Gdiplus::Image *portrait{};
inline ISpVoice *speaker{};
inline ULONGLONG animationStart{};
inline ULONGLONG lastInteraction{}, nextMove{}, walkUntil{};
inline int walkDirection = 1;
inline POINT avatarDown{}, avatarOrigin{};
constexpr UINT AvatarTrayMessage = WM_APP + 181;
constexpr UINT_PTR AvatarTimer = 71;
constexpr int AvatarW = 188, AvatarH = 286;
inline bool LoadPortrait(int index)
{
    if (portrait) { delete portrait; portrait = nullptr; }
    if (portraitStream) { portraitStream->Release(); portraitStream = nullptr; }
    if (index < 0 || index >= static_cast<int>(Personas.size())) return false;
    HRSRC res = FindResourceW(instance, MAKEINTRESOURCEW(Personas[index].resource), RT_RCDATA);
    if (!res) return false;
    HGLOBAL data = LoadResource(instance, res);
    const void *bytes = LockResource(data);
    const DWORD size = SizeofResource(instance, res);
    if (!bytes || !size) return false;
    portraitStream = SHCreateMemStream(static_cast<const BYTE *>(bytes), size);
    if (!portraitStream) return false;
    portrait = Gdiplus::Image::FromStream(portraitStream, FALSE);
    if (!portrait || portrait->GetLastStatus() != Gdiplus::Ok)
    { if (portrait) delete portrait; portrait = nullptr; portraitStream->Release(); portraitStream = nullptr; return false; }
    personaIndex = index;
    return true;
}
inline void StopSpeech()
{
    if (speaker) { speaker->Speak(nullptr, SPF_ASYNC | SPF_PURGEBEFORESPEAK, nullptr); speaker->Release(); speaker = nullptr; }
}
inline void Speak(const std::wstring &text)
{
    if (text.empty()) return;
    if (!speaker && FAILED(CoCreateInstance(__uuidof(SpVoice), nullptr, CLSCTX_INPROC_SERVER,
                                             __uuidof(ISpVoice), reinterpret_cast<void **>(&speaker)))) return;
    IEnumSpObjectTokens *voices = nullptr;
    ISpObjectTokenCategory *category = nullptr;
    if (SUCCEEDED(CoCreateInstance(__uuidof(SpObjectTokenCategory), nullptr, CLSCTX_INPROC_SERVER,
                                   __uuidof(ISpObjectTokenCategory), reinterpret_cast<void **>(&category))) && category)
    {
        if (SUCCEEDED(category->SetId(SPCAT_VOICES, FALSE))) category->EnumTokens(nullptr, nullptr, &voices);
        category->Release();
    }
    if (speaker && voices)
    {
        ISpObjectToken *token = nullptr, *firstMatch = nullptr, *chosen = nullptr;
        int matches = 0;
        const wchar_t *wanted = Personas[personaIndex].female ? L"Female" : L"Male";
        while (voices->Next(1, &token, nullptr) == S_OK)
        {
            ISpDataKey *attributes = nullptr; wchar_t *gender = nullptr;
            bool match = SUCCEEDED(token->OpenKey(L"Attributes", &attributes)) &&
                SUCCEEDED(attributes->GetStringValue(L"Gender", &gender)) && gender && _wcsicmp(gender, wanted) == 0;
            if (gender) CoTaskMemFree(gender);
            if (attributes) attributes->Release();
            if (match)
            {
                if (!firstMatch) { firstMatch = token; firstMatch->AddRef(); }
                if (matches++ == personaIndex / 2) { chosen = token; chosen->AddRef(); }
            }
            token->Release(); token = nullptr;
        }
        if (chosen || firstMatch) speaker->SetVoice(chosen ? chosen : firstMatch);
        if (chosen) chosen->Release();
        if (firstMatch) firstMatch->Release();
        speaker->SetRate((personaIndex % 3) - 1);
        voices->Release();
    }
    if (speaker) speaker->Speak(text.substr(0, 4000).c_str(), SPF_ASYNC | SPF_PURGEBEFORESPEAK | SPF_IS_NOT_XML, nullptr);
}
inline void DrawAvatar()
{
    if (!avatar || !portrait) return;
    HDC screen = GetDC(nullptr), mem = CreateCompatibleDC(screen);
    BITMAPINFO info{}; info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = AvatarW; info.bmiHeader.biHeight = -AvatarH;
    info.bmiHeader.biPlanes = 1; info.bmiHeader.biBitCount = 32; info.bmiHeader.biCompression = BI_RGB;
    void *bits = nullptr;
    HBITMAP bitmap = CreateDIBSection(screen, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!mem || !bitmap || !bits) { if (bitmap) DeleteObject(bitmap); if (mem) DeleteDC(mem); if (screen) ReleaseDC(nullptr, screen); return; }
    HGDIOBJ old = SelectObject(mem, bitmap);
    memset(bits, 0, AvatarW * AvatarH * 4);
    const double t = (GetTickCount64() - animationStart) / 1000.0;
    const bool working = last.working;
    const float sway = static_cast<float>(std::sin(t * (working ? 2.4 : 1.3)) * (working ? 2.0 : 1.2));
    {
        Gdiplus::Bitmap layer(AvatarW, AvatarH, AvatarW * 4, PixelFormat32bppPARGB, static_cast<BYTE *>(bits));
        Gdiplus::Graphics g(&layer); g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        const float h = 235.0f, w = std::min(172.0f, h * portrait->GetWidth() / portrait->GetHeight());
        // Gently move the upper body and feet independently around the joints.
        const float left=(AvatarW-w)/2, shift=static_cast<float>(std::sin(t*1.3)*2.5);
        const UINT iw=portrait->GetWidth(), ih=portrait->GetHeight();
        const auto slice=[&](float a,float b,float dx1,float dx2) {
            Gdiplus::PointF points[]={{left+dx1,3+h*a},{left+w+dx1,3+h*a},{left+dx2,3+h*b}};
            g.DrawImage(portrait,points,3,0,a*ih,static_cast<float>(iw),(b-a)*ih,Gdiplus::UnitPixel);
        };
        slice(0,.48f,sway+shift*.3f,sway);
        slice(.48f,.76f,sway,shift);
        slice(.76f,1,shift,0);
        Gdiplus::SolidBrush hide(Gdiplus::Color(220,24,32,55)); g.FillEllipse(&hide,164.0f,2.0f,21.0f,21.0f);
        Gdiplus::Pen hideInk(Gdiplus::Color(255,220,239,255),1.5f);
        g.DrawLine(&hideInk,170.0f,8.0f,179.0f,17.0f); g.DrawLine(&hideInk,179.0f,8.0f,170.0f,17.0f);
        // Three consistently placed controls, with a bright working indicator.
        for (int i=0; i<3; ++i)
        {
            const float x = 33.0f + i*43.0f, y = 247.0f;
            Gdiplus::SolidBrush fill(Gdiplus::Color(235,24,32,55));
            Gdiplus::Pen edge(Gdiplus::Color(255,83,169,255), 1.5f);
            g.FillEllipse(&fill, x,y,32.0f,32.0f); g.DrawEllipse(&edge,x,y,32.0f,32.0f);
            Gdiplus::Pen ink(Gdiplus::Color(255,220,239,255), 2.0f);
            if (i == 0) { g.DrawRectangle(&ink,x+8,y+9,16.0f,11.0f); g.DrawLine(&ink,x+12,y+20,x+10,y+24); }
            if (i == 1) { g.DrawLine(&ink,x+7,y+16,x+11,y+16); g.DrawLine(&ink,x+11,y+16,x+14,y+9); g.DrawLine(&ink,x+14,y+9,x+18,y+23); g.DrawLine(&ink,x+18,y+23,x+21,y+12); g.DrawLine(&ink,x+21,y+12,x+25,y+16); }
            if (i == 2) { g.DrawEllipse(&ink,x+9,y+9,14.0f,14.0f); g.DrawEllipse(&ink,x+13,y+13,6.0f,6.0f);
                for(int k=0;k<8;++k){double a=k*0.785398+t*0.12;g.DrawLine(&ink,
                    float(x+16+7*std::cos(a)),float(y+16+7*std::sin(a)),
                    float(x+16+10*std::cos(a)),float(y+16+10*std::sin(a)));} }
        }
        if (working) { Gdiplus::SolidBrush busy(Gdiplus::Color(255,255,190,67)); g.FillEllipse(&busy,163.0f,9.0f,12.0f,12.0f); }
        const auto idle = GetTickCount64() - lastInteraction;
        Gdiplus::SolidBrush badge(Gdiplus::Color(235,24,32,55));
        Gdiplus::Pen mark(Gdiplus::Color(255,working?255:105,working?190:200,255),1.6f);
        g.FillEllipse(&badge,3,5,24,24); g.DrawEllipse(&mark,3,5,24,24);
        if (working)
        {
            g.DrawEllipse(&mark,11,13,8,8);
            for(int k=0;k<8;++k){const double a=k*.785398+t*3;
                g.DrawLine(&mark,float(15+5*std::cos(a)),float(17+5*std::sin(a)),
                                float(15+9*std::cos(a)),float(17+9*std::sin(a)));}
        }
        else if (idle > 90000) { g.DrawLine(&mark,9,12,20,12); g.DrawLine(&mark,20,12,10,22); g.DrawLine(&mark,10,22,21,22); }
        else if (idle > 20000) { g.DrawArc(&mark,9,13,12,9,20,140); g.DrawEllipse(&mark,10,10,2,2); }
        else { g.DrawArc(&mark,9,13,12,9,0,180); g.DrawEllipse(&mark,10,10,2,2); g.DrawEllipse(&mark,18,10,2,2); }
        g.Flush();
    }
    RECT bounds{}; GetWindowRect(avatar, &bounds);
    POINT dest{bounds.left,bounds.top}, source{0,0}; SIZE size{AvatarW,AvatarH};
    BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
    UpdateLayeredWindow(avatar, screen, &dest, &size, mem, &source, 0, &blend, ULW_ALPHA);
    SelectObject(mem, old); DeleteObject(bitmap); DeleteDC(mem); ReleaseDC(nullptr, screen);
}
inline void WakeAvatar()
{
    if (!avatar) return;
    if (inTray) { NOTIFYICONDATAW n{}; n.cbSize=sizeof(n); n.hWnd=avatar; n.uID=1; Shell_NotifyIconW(NIM_DELETE,&n); inTray=false; }
    ShowWindow(avatar,SW_SHOWNOACTIVATE); DrawAvatar();
}
inline void HideAvatarToTray()
{
    if (!avatar || inTray) return;
    NOTIFYICONDATAW n{}; n.cbSize=sizeof(n); n.hWnd=avatar; n.uID=1;
    n.uFlags=NIF_MESSAGE|NIF_ICON|NIF_TIP; n.uCallbackMessage=AvatarTrayMessage; n.hIcon=icon;
    wcscpy_s(n.szTip, L"Maya Companion · right-click to wake");
    if (Shell_NotifyIconW(NIM_ADD,&n)) { inTray=true; ShowWindow(avatar,SW_HIDE); if(window) ShowWindow(window,SW_HIDE); }
}
inline void OpenAvatarChat(bool voice)
{
    if (!window || !avatar) return;
    RECT r{}; GetWindowRect(avatar,&r);
    MONITORINFO mi{sizeof(mi)};
    if (!GetMonitorInfoW(MonitorFromWindow(avatar,MONITOR_DEFAULTTONEAREST),&mi)) return;
    const RECT &work=mi.rcWork;
    if (!expanded)
    {
        // Move the collapsed window to the avatar's monitor before it expands.
        const int x=std::clamp<int>(r.left-235,work.left,std::max<LONG>(work.left,work.right-228));
        const int y=std::clamp<int>(r.bottom-68,work.top,std::max<LONG>(work.top,work.bottom-68));
        SetWindowPos(window,HWND_TOPMOST,x,y,0,0,SWP_NOSIZE|SWP_NOACTIVATE);
        Expand();
    }
    if (!expanded) return;
    RECT chat{}; GetWindowRect(window,&chat);
    const int width=chat.right-chat.left, height=chat.bottom-chat.top;
    int x=r.left-width-8;
    if (x<work.left) x=r.right+8;
    x=std::clamp<int>(x,work.left,std::max<LONG>(work.left,work.right-width));
    const int y=std::clamp<int>(r.bottom-height,work.top,std::max<LONG>(work.top,work.bottom-height));
    SetWindowPos(window,HWND_TOPMOST,x,y,0,0,SWP_NOSIZE|SWP_SHOWWINDOW);
    if (input) SetFocus(input);
    if (voice) PostMessageW(owner,openMessage+3,0,0);
}
inline LRESULT CALLBACK AvatarProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m == WM_TIMER && w == AvatarTimer)
    {
        if (!inTray && IsWindowVisible(h))
        {
            const auto now=GetTickCount64();
            if(last.working) { lastInteraction=now; nextMove=now+20000; walkUntil=0; }
            if(!last.working && !avatarDragging && (!window || !IsWindowVisible(window)) &&
               now-lastInteraction>20000 && now>=nextMove)
            {
                walkUntil=now+4000; nextMove=now+29000;
            }
            if(!last.working && !avatarDragging && now<walkUntil && (!window || !IsWindowVisible(window)))
            {
                RECT r{}; GetWindowRect(h,&r); MONITORINFO mi{sizeof(mi)};
                if(GetMonitorInfoW(MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST),&mi))
                {
                    if(r.left+AvatarW+3 >= mi.rcWork.right) walkDirection=-1;
                    if(r.left <= mi.rcWork.left+3) walkDirection=1;
                    SetWindowPos(h,nullptr,r.left+walkDirection,r.top,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);
                }
            }
            DrawAvatar();
        }
        return 0;
    }
    if (m == AvatarTrayMessage || m == WM_RBUTTONUP || m == WM_CONTEXTMENU)
    {
        if (m == AvatarTrayMessage && l != WM_RBUTTONUP && l != WM_CONTEXTMENU && l != WM_LBUTTONDBLCLK) return 0;
        if (m == AvatarTrayMessage && l == WM_LBUTTONDBLCLK) { WakeAvatar(); return 0; }
        POINT p{}; GetCursorPos(&p); HMENU menu=CreatePopupMenu();
        AppendMenuW(menu,MF_STRING,1,inTray?L"Wake companion":L"Hide to system tray");
        AppendMenuW(menu,MF_STRING,2,L"Open chat"); AppendMenuW(menu,MF_STRING,3,L"Companion settings");
        SetForegroundWindow(h); UINT cmd=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_RIGHTBUTTON,p.x,p.y,0,h,nullptr); DestroyMenu(menu);
        if(cmd==1) { if(inTray) WakeAvatar(); else HideAvatarToTray(); }
        if(cmd==2) { WakeAvatar(); OpenAvatarChat(false); }
        if(cmd==3) PostMessageW(owner,openMessage+4,0,0);
        return 0;
    }
    if (m == WM_LBUTTONDOWN) { lastInteraction=GetTickCount64(); nextMove=lastInteraction+20000; walkUntil=0; avatarDragging=true; avatarDown={GET_X_LPARAM(l),GET_Y_LPARAM(l)}; ClientToScreen(h,&avatarDown);
        RECT r{}; GetWindowRect(h,&r); avatarOrigin={r.left,r.top}; SetCapture(h); return 0; }
    if (m == WM_MOUSEMOVE && avatarDragging)
    {
        POINT p{GET_X_LPARAM(l),GET_Y_LPARAM(l)}; ClientToScreen(h,&p);
        SetWindowPos(h,nullptr,avatarOrigin.x+p.x-avatarDown.x,avatarOrigin.y+p.y-avatarDown.y,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);
        return 0;
    }
    if (m == WM_LBUTTONUP && avatarDragging)
    {
        avatarDragging=false; if(GetCapture()==h) ReleaseCapture();
        POINT p{GET_X_LPARAM(l),GET_Y_LPARAM(l)}; POINT screen=p; ClientToScreen(h,&screen);
        if (std::abs(screen.x-avatarDown.x)>5 || std::abs(screen.y-avatarDown.y)>5) return 0;
        if (p.x>=160 && p.y<26) { HideAvatarToTray(); return 0; }
        if (p.y >= 240 && p.y <= AvatarH)
        {
            if(p.x >= 28 && p.x < 72) OpenAvatarChat(false);
            else if(p.x >= 72 && p.x < 116) OpenAvatarChat(true);
            else if(p.x >= 116 && p.x < 162) PostMessageW(owner,openMessage+4,0,0);
        }
        else OpenAvatarChat(false);
        return 0;
    }
    if (m == WM_CAPTURECHANGED) { avatarDragging=false; return 0; }
    if (m == WM_NCDESTROY) { KillTimer(h,AvatarTimer); if(avatar==h) avatar=nullptr; }
    return DefWindowProcW(h,m,w,l);
}
inline bool ShowAvatar(int index)
{
    if (avatar && IsWindow(avatar)) { if(index!=personaIndex && !LoadPortrait(index)) return false; WakeAvatar(); return true; }
    if (!LoadPortrait(index)) return false;
    WNDCLASSEXW wc{}; wc.cbSize=sizeof(wc); wc.lpfnWndProc=AvatarProc; wc.hInstance=instance;
    wc.hCursor=LoadCursorW(nullptr,IDC_ARROW); wc.lpszClassName=L"MayaWinManagerPersona";
    if(!RegisterClassExW(&wc) && GetLastError()!=ERROR_CLASS_ALREADY_EXISTS) return false;
    MONITORINFO mi{sizeof(mi)};
    if(!GetMonitorInfoW(MonitorFromWindow(owner,MONITOR_DEFAULTTONEAREST),&mi)) return false;
    int x=std::max<LONG>(mi.rcWork.left,mi.rcWork.right-AvatarW-20), y=std::max<LONG>(mi.rcWork.top,mi.rcWork.bottom-AvatarH-20);
    avatar=CreateWindowExW(WS_EX_LAYERED|WS_EX_TOOLWINDOW|WS_EX_TOPMOST|WS_EX_NOACTIVATE,wc.lpszClassName,L"Maya Companion",
                           WS_POPUP,x,y,AvatarW,AvatarH,nullptr,nullptr,instance,nullptr);
    if(!avatar) return false;
    animationStart=lastInteraction=GetTickCount64(); nextMove=lastInteraction+20000; walkUntil=0;
    SetTimer(avatar,AvatarTimer,120,nullptr); WakeAvatar(); return true;
}
inline void DestroyAvatar()
{
    if(avatar && inTray) { NOTIFYICONDATAW n{}; n.cbSize=sizeof(n); n.hWnd=avatar; n.uID=1; Shell_NotifyIconW(NIM_DELETE,&n); }
    inTray=false; if(avatar) DestroyWindow(avatar); StopSpeech();
    if(portrait) { delete portrait; portrait=nullptr; } if(portraitStream) { portraitStream->Release(); portraitStream=nullptr; }
}
