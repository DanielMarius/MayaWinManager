#pragma once
// Included inside maya_companion after the popup controls and provider are declared.
// The avatar is a separate per-pixel-alpha window so its background stays transparent.
inline HWND avatar{};
inline HICON trayIcon{};
inline bool inTray{}, avatarDragging{};
inline int personaIndex = 0;
inline IStream *portraitStream{};
inline Gdiplus::Image *portrait{};
inline maya_neural_voice::Speaker neuralSpeaker;
inline std::vector<uint32_t> portraitPixels;
inline int portraitW{}, portraitH{};
inline bool avatarHovered{};
inline bool avatarMoved{};
inline ULONGLONG animationStart{};
inline ULONGLONG lastInteraction{};
inline POINT avatarDown{}, avatarOrigin{};
constexpr UINT AvatarTrayMessage = WM_APP + 181;
constexpr UINT_PTR AvatarTimer = 71;
constexpr int AvatarW = 188, AvatarH = 286;
struct AvatarPlacement { std::wstring device; int x = 0, y = 0; };
inline AvatarPlacement CurrentAvatarPlacement()
{
    if (!avatar) return {};
    MONITORINFOEXW mi{}; mi.cbSize = sizeof(mi);
    RECT r{};
    if (!GetMonitorInfoW(MonitorFromWindow(avatar, MONITOR_DEFAULTTONEAREST), reinterpret_cast<MONITORINFO *>(&mi)) || !GetWindowRect(avatar, &r)) return {};
    return {mi.szDevice, r.left - mi.rcWork.left, r.top - mi.rcWork.top};
}
inline HMONITOR PlacementMonitor(const AvatarPlacement &placement)
{
    if (placement.device.empty()) return nullptr;
    struct Search { const std::wstring &device; HMONITOR found{}; } search{placement.device};
    EnumDisplayMonitors(nullptr, nullptr, [](HMONITOR monitor, HDC, LPRECT, LPARAM param) -> BOOL {
        auto &s = *reinterpret_cast<Search *>(param);
        MONITORINFOEXW mi{}; mi.cbSize = sizeof(mi);
        if (GetMonitorInfoW(monitor, reinterpret_cast<MONITORINFO *>(&mi)) && s.device == mi.szDevice) { s.found = monitor; return FALSE; }
        return TRUE;
    }, reinterpret_cast<LPARAM>(&search));
    return search.found;
}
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
    const float h = 235.0f;
    portraitH = static_cast<int>(h);
    portraitW = std::min(172, std::max(1, static_cast<int>(h * portrait->GetWidth() / portrait->GetHeight())));
    Gdiplus::Bitmap scaled(portraitW, portraitH, PixelFormat32bppPARGB);
    { Gdiplus::Graphics g(&scaled); g.SetCompositingMode(Gdiplus::CompositingModeSourceCopy);
      g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
      g.DrawImage(portrait, 0, 0, portraitW, portraitH); }
    Gdiplus::Rect bounds(0, 0, portraitW, portraitH); Gdiplus::BitmapData pixels{};
    if (scaled.LockBits(&bounds, Gdiplus::ImageLockModeRead, PixelFormat32bppPARGB, &pixels) != Gdiplus::Ok) return false;
    portraitPixels.resize(portraitW * portraitH);
    for (int y = 0; y < portraitH; ++y)
        memcpy(portraitPixels.data() + y * portraitW, static_cast<BYTE *>(pixels.Scan0) + y * pixels.Stride, portraitW * 4);
    scaled.UnlockBits(&pixels);
    return true;
}
inline void StopSpeech()
{
    neuralSpeaker.Stop();
}
inline void Speak(const std::wstring &text)
{
    constexpr int voices[] = {9, 6, 10, 5, 6, 1, 2, 3, 7, 8};
    static_assert(std::size(voices) == Personas.size());
    neuralSpeaker.Enqueue(text, voices[personaIndex]);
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
    const bool talking = neuralSpeaker.Active();
    const double headMotion = std::sin(t * 1.7), torsoMotion = std::sin(t * 1.1);
    const double leftMotion = std::sin(t * 2.2), rightMotion = std::sin(t * 1.8);
    const double kneeMotion = std::sin(t * .9), nodMotion = std::sin(t * 2.0);
    // Warp the portrait around its joints. Feet and the window anchor remain fixed.
    // Independent head, shoulder, arm and knee motion gives the still artwork a living pose.
    if (!portraitPixels.empty())
    {
        auto *dst = static_cast<uint32_t *>(bits);
        const int left = (AvatarW - portraitW) / 2;
        for (int y = 0; y < portraitH; ++y) for (int x = 0; x < portraitW; ++x)
        {
            const double nx = (x + .5) / portraitW, ny = (y + .5) / portraitH;
            const auto bell = [](double x, double center, double radius) {
                const double v = std::max(0.0, 1.0 - std::abs(x - center) / radius); return v * v * (3 - 2 * v);
            };
            const double feet = std::clamp((1.0 - ny) * 9.0, 0.0, 1.0);
            const double head = bell(ny, .10, .19), torso = bell(ny, .34, .31);
            const double leftArm = bell(nx, .13, .22) * bell(ny, .38, .25);
            const double rightArm = bell(nx, .87, .22) * bell(ny, .38, .25);
            const double knee = bell(ny, .70, .20);
            const double gesture = talking || working ? 1.0 : .35;
            const double dx = feet * (head * 3.2 * headMotion + torso * 2.1 * torsoMotion +
                gesture * (leftArm * 6.0 * leftMotion - rightArm * 6.0 * rightMotion) +
                knee * (nx < .5 ? 1 : -1) * 1.8 * kneeMotion);
            const double dy = feet * (head * 1.2 * nodMotion + gesture *
                (leftArm * 5.0 * leftMotion + rightArm * 5.0 * rightMotion));
            const double sx = x - dx, sy = y - dy;
            const int ix = static_cast<int>(std::floor(sx)), iy = static_cast<int>(std::floor(sy));
            if (ix < 0 || iy < 0 || ix + 1 >= portraitW || iy + 1 >= portraitH) continue;
            const double fx = sx - ix, fy = sy - iy;
            const uint32_t p[] = {portraitPixels[iy * portraitW + ix], portraitPixels[iy * portraitW + ix + 1],
                portraitPixels[(iy + 1) * portraitW + ix], portraitPixels[(iy + 1) * portraitW + ix + 1]};
            uint32_t color = 0;
            for (int channel = 0; channel < 4; ++channel)
            {
                const int shift = channel * 8;
                const double a = ((p[0] >> shift) & 255) * (1-fx) + ((p[1] >> shift) & 255) * fx;
                const double b = ((p[2] >> shift) & 255) * (1-fx) + ((p[3] >> shift) & 255) * fx;
                color |= static_cast<uint32_t>(a * (1-fy) + b * fy + .5) << shift;
            }
            dst[(y + 3) * AvatarW + left + x] = color;
        }
    }
    {
        Gdiplus::Bitmap layer(AvatarW, AvatarH, AvatarW * 4, PixelFormat32bppPARGB, static_cast<BYTE *>(bits));
        Gdiplus::Graphics g(&layer); g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        if (avatarHovered)
        {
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
        }
        const auto idle = GetTickCount64() - lastInteraction;
        Gdiplus::SolidBrush badge(Gdiplus::Color(235,24,32,55));
        Gdiplus::Pen mark(Gdiplus::Color(255,working?255:105,working?190:200,255),1.6f);
        g.FillEllipse(&badge,3,5,24,24); g.DrawEllipse(&mark,3,5,24,24);
        if (working || talking)
        {
            g.DrawEllipse(&mark,11,13,8,8);
            for(int k=0;k<8;++k){const double a=k*.785398+t*(talking?5:3);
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
            if(last.working || neuralSpeaker.Active()) lastInteraction=now;
            POINT cursor{}; RECT bounds{};
            const bool hovered=GetCursorPos(&cursor) && GetWindowRect(h,&bounds) && PtInRect(&bounds,cursor);
            if (hovered != avatarHovered) { avatarHovered=hovered; if (hovered) lastInteraction=now; }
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
    if (m == WM_LBUTTONDOWN) { lastInteraction=GetTickCount64(); avatarDragging=true; avatarMoved=false; avatarDown={GET_X_LPARAM(l),GET_Y_LPARAM(l)}; ClientToScreen(h,&avatarDown);
        RECT r{}; GetWindowRect(h,&r); avatarOrigin={r.left,r.top}; SetCapture(h); return 0; }
    if (m == WM_MOUSEMOVE && avatarDragging)
    {
        POINT p{GET_X_LPARAM(l),GET_Y_LPARAM(l)}; ClientToScreen(h,&p);
        if (std::abs(p.x-avatarDown.x)>5 || std::abs(p.y-avatarDown.y)>5) avatarMoved=true;
        SetWindowPos(h,nullptr,avatarOrigin.x+p.x-avatarDown.x,avatarOrigin.y+p.y-avatarDown.y,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);
        return 0;
    }
    if (m == WM_LBUTTONUP && avatarDragging)
    {
        avatarDragging=false; if(GetCapture()==h) ReleaseCapture();
        if (avatarMoved) { avatarMoved=false; PostMessageW(owner,openMessage+5,0,0); return 0; }
        POINT p{GET_X_LPARAM(l),GET_Y_LPARAM(l)}; POINT screen=p; ClientToScreen(h,&screen);
        if (std::abs(screen.x-avatarDown.x)>5 || std::abs(screen.y-avatarDown.y)>5) return 0;
        if (avatarHovered && p.x>=160 && p.y<26) { HideAvatarToTray(); return 0; }
        if (avatarHovered && p.y >= 240 && p.y <= AvatarH)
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
inline bool ShowAvatar(int index, const AvatarPlacement &placement = {})
{
    if (avatar && IsWindow(avatar)) { if(index!=personaIndex && !LoadPortrait(index)) return false; WakeAvatar(); return true; }
    if (!LoadPortrait(index)) return false;
    WNDCLASSEXW wc{}; wc.cbSize=sizeof(wc); wc.lpfnWndProc=AvatarProc; wc.hInstance=instance;
    wc.hCursor=LoadCursorW(nullptr,IDC_ARROW); wc.lpszClassName=L"MayaWinManagerPersona";
    if(!RegisterClassExW(&wc) && GetLastError()!=ERROR_CLASS_ALREADY_EXISTS) return false;
    MONITORINFO mi{sizeof(mi)};
    HMONITOR monitor = PlacementMonitor(placement);
    if (!monitor) monitor = MonitorFromPoint(POINT{0,0}, MONITOR_DEFAULTTOPRIMARY);
    if(!GetMonitorInfoW(monitor,&mi)) return false;
    int x=std::max<LONG>(mi.rcWork.left,mi.rcWork.right-AvatarW-20), y=std::max<LONG>(mi.rcWork.top,mi.rcWork.bottom-AvatarH-20);
    if (PlacementMonitor(placement))
    {
        x=std::clamp<int>(mi.rcWork.left+placement.x,mi.rcWork.left,std::max<LONG>(mi.rcWork.left,mi.rcWork.right-AvatarW));
        y=std::clamp<int>(mi.rcWork.top+placement.y,mi.rcWork.top,std::max<LONG>(mi.rcWork.top,mi.rcWork.bottom-AvatarH));
    }
    avatar=CreateWindowExW(WS_EX_LAYERED|WS_EX_TOOLWINDOW|WS_EX_TOPMOST|WS_EX_NOACTIVATE,wc.lpszClassName,L"Maya Companion",
                           WS_POPUP,x,y,AvatarW,AvatarH,nullptr,nullptr,instance,nullptr);
    if(!avatar) return false;
    animationStart=lastInteraction=GetTickCount64(); avatarHovered=false;
    SetTimer(avatar,AvatarTimer,60,nullptr); WakeAvatar(); return true;
}
inline void DestroyAvatar()
{
    if(avatar && inTray) { NOTIFYICONDATAW n{}; n.cbSize=sizeof(n); n.hWnd=avatar; n.uID=1; Shell_NotifyIconW(NIM_DELETE,&n); }
    inTray=false; if(avatar) DestroyWindow(avatar); StopSpeech();
    if(portrait) { delete portrait; portrait=nullptr; } if(portraitStream) { portraitStream->Release(); portraitStream=nullptr; }
}
