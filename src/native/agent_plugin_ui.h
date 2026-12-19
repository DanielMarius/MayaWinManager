#pragma once

// Included by MayaNative after the Manager's settings and navigation helpers.
namespace maya_plugin_ui
{
constexpr int First = 15000, Previous = First, Next = First + 1, Details = First + 2,
    Toggle = First + 3, Configure = First + 4, Import = First + 5, CompanionSave = First + 6,
    CompanionOpen = First + 7, VoiceExeBrowse = First + 9, VoiceModelBrowse = First + 10,
    MobileToggle = First + 11, MobileCopy = First + 12, MobileSave = First + 13, CardFirst = First + 20, CardToggleFirst = First + 32;
constexpr int PageSize = 6;
struct CardControls { HWND title{}, description{}, button{}, toggle{}; };
static CardControls rows[PageSize];
static HWND heading{}, subtitle{}, pageLabel{}, previous{}, next{}, details{}, detailText{}, toggle{}, configure{}, import{}, back{};
static HWND companionTitle{}, companionHelp{}, companionEnabled{}, companionFloating{}, companionName{}, companionStyle{},
    companionSave{}, companionOpen{}, companionStatus{}, voiceLabel{}, voiceExe{}, voiceModel{}, voiceExeBrowse{}, voiceModelBrowse{},
    mobileTitle{}, mobileStatus{}, mobileToggle{}, mobileCopy{}, mobileApprove{}, mobileSave{};
static std::vector<maya_plugin_settings::Card> cards;
static std::size_t page = 0, selected = 0;
static bool detailOpen = false;

inline HWND Label(const wchar_t *text, bool strong = false)
{
    HWND h = CreateWindowW(L"STATIC", text, WS_CHILD | SS_LEFT | SS_NOPREFIX,
                            0, 0, 1, 1, g_hwnd, nullptr, g_inst, nullptr);
    if (h) SendMessageW(h, WM_SETFONT, (WPARAM)(strong ? g_bold : g_font), TRUE);
    return h;
}

inline void Create()
{
    heading = Label(L"Plugins and skills", true);
    subtitle = Label(L"Manage capabilities available to Maya Agent. External tools still ask for approval.");
    for (int i = 0; i < PageSize; ++i)
    {
        rows[i].title = Label(L"", true);
        rows[i].description = Label(L"");
        rows[i].button = Button(L"⚙ Settings", CardFirst + i);
        rows[i].toggle = Button(L"Enable", CardToggleFirst + i);
    }
    pageLabel = Label(L"");
    previous = Button(L"Previous", Previous);
    next = Button(L"Next", Next);
    details = Label(L"Select a card to view its settings.", true);
    detailText = Edit(L"", ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL, 0);
    toggle = Button(L"Enable", Toggle);
    configure = Button(L"Configure", Configure);
    import = Button(L"Import MCP or skill", Import);
    back = Button(L"Back to catalog", First + 8);
    companionTitle = Label(L"Chat companion", true);
    companionHelp = Label(L"Give Maya Agent a name and response style for new requests in this Manager.");
    companionEnabled = CreateWindowW(L"BUTTON", L"Enable companion", WS_CHILD | WS_TABSTOP | BS_AUTOCHECKBOX,
                                      0, 0, 1, 1, g_hwnd, nullptr, g_inst, nullptr);
    StyleNativeToggle(companionEnabled);
    companionFloating = CreateWindowW(L"BUTTON", L"Show floating companion", WS_CHILD | WS_TABSTOP | BS_AUTOCHECKBOX,
                                      0, 0, 1, 1, g_hwnd, nullptr, g_inst, nullptr);
    StyleNativeToggle(companionFloating);
    SetWindowLongPtrW(companionEnabled, GWLP_ID, First + 14);
    SetWindowLongPtrW(companionFloating, GWLP_ID, First + 15);
    companionName = Edit(L"", ES_AUTOHSCROLL, 0);
    SendMessageW(companionName, EM_SETLIMITTEXT, 48, 0);
    companionStyle = CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_TABSTOP | WS_VSCROLL | NativeThemedDropdownStyle,
                                     0, 0, 1, 1, g_hwnd, nullptr, g_inst, nullptr);
    StyleDropdown(companionStyle);
    companionSave = Button(L"Save companion", CompanionSave);
    companionOpen = Button(L"Open chat", CompanionOpen);
    companionStatus = Label(L"");
    voiceLabel = Label(L"Local Whisper · executable and model paths", true);
    voiceExe = Edit(L"", ES_AUTOHSCROLL, 0);
    voiceModel = Edit(L"", ES_AUTOHSCROLL, 0);
    voiceExeBrowse = Button(L"Browse", VoiceExeBrowse);
    voiceModelBrowse = Button(L"Browse", VoiceModelBrowse);
    mobileTitle = Label(L"Android pairing", true);
    mobileStatus = Label(L"Pairing is off. Enable it only on a trusted network.");
    mobileToggle = Button(L"Enable pairing", MobileToggle);
    mobileCopy = Button(L"Copy pairing details", MobileCopy);
    mobileApprove = CreateWindowW(L"BUTTON", L"Allow paired devices to review and approve tool calls", WS_CHILD | WS_TABSTOP | BS_AUTOCHECKBOX,
                                    0, 0, 1, 1, g_hwnd, nullptr, g_inst, nullptr);
    StyleNativeToggle(mobileApprove);
    mobileSave = Button(L"Save approvals", MobileSave);
}

inline void Refresh()
{
    cards = maya_plugin_settings::Cards(g_harnessPrefs, LoadMayaAgentSkillCatalog(g_harnessPrefs));
    if (cards.empty()) selected = page = 0;
    else { selected = std::min(selected, cards.size() - 1); page = std::min(page, (cards.size() - 1) / PageSize); }
    for (int i = 0; i < PageSize; ++i)
    {
        const auto n = page * PageSize + i;
        if (n >= cards.size()) continue;
        const auto &c = cards[n];
        SetText(rows[i].title, W(c.title + "  ·  " + (c.enabled ? "ON" : "OFF")));
        SetText(rows[i].description, W(c.kind + "  ·  " + c.description));
        SetText(rows[i].button, L"⚙ Settings");
        SetText(rows[i].toggle, c.enabled ? L"Disable" : L"Enable");
    }
    SetText(pageLabel, W("Page " + std::to_string(page + 1) + " of " +
                         std::to_string(std::max<std::size_t>(1, (cards.size() + PageSize - 1) / PageSize))));
    EnableWindow(previous, page > 0);
    EnableWindow(next, (page + 1) * PageSize < cards.size());
    if (!cards.empty())
    {
        const auto &c = cards[selected];
        SetText(details, W(c.title + "  ·  " + c.kind + (c.enabled ? "  ·  Enabled" : "  ·  Disabled") +
                           "\n" + c.description));
        SetText(toggle, c.enabled ? L"Disable" : L"Enable");
        SetText(configure, c.kind == "MCP" ? L"Connector details" : L"Configure");
        std::string text = c.description;
        if (c.kind == "Skill")
        {
            const auto skills = LoadMayaAgentSkillCatalog(g_harnessPrefs);
            if (c.index < skills.size()) text = skills[c.index].instructions;
        }
        else if (c.kind == "Plugin")
            for (const auto &p : maya_agent_catalog::PluginCatalog()) if (p.id == c.id)
            {
                text += "\n\nSource: " + p.source + "\nDependencies:";
                for (const auto &d : p.dependencies) text += "\n• " + d;
                text += "\nPermissions:";
                for (const auto &permission : p.permissions) text += "\n• " + permission;
            }
        SetText(detailText, W(text));
    }
}

inline void LoadCompanion()
{
    const auto c = g_harnessPrefs.value("companion", Json::object());
    SendMessageW(companionEnabled, BM_SETCHECK, c.value("enabled", false) ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(companionFloating, BM_SETCHECK, c.value("floating", false) ? BST_CHECKED : BST_UNCHECKED, 0);
    SetText(companionName, W(c.value("name", std::string("Maya"))));
    SendMessageW(companionStyle, CB_RESETCONTENT, 0, 0);
    for (auto title : {L"Balanced", L"Concise", L"Coach"}) SendMessageW(companionStyle, CB_ADDSTRING, 0, (LPARAM)title);
    const auto style = c.value("style", std::string("balanced"));
    SendMessageW(companionStyle, CB_SETCURSEL, style == "concise" ? 1 : style == "coach" ? 2 : 0, 0);
    SetText(companionStatus, L"Settings apply to Maya Agent requests. Changes never start or stop Maya.");
    const auto voice = g_harnessPrefs.value("voice", Json::object());
    SetText(voiceExe, W(voice.value("exe", std::string())));
    SetText(voiceModel, W(voice.value("model", std::string())));
    SendMessageW(mobileApprove, BM_SETCHECK, g_harnessPrefs.value("mobile_approval", false) ? BST_CHECKED : BST_UNCHECKED, 0);
}

inline void Visible(bool plugins, bool companion)
{
    for (HWND h : {heading, subtitle}) SetPageControlVisible(h, plugins ? SW_SHOW : SW_HIDE);
    for (HWND h : {pageLabel, previous, next, import}) SetPageControlVisible(h, plugins && !detailOpen ? SW_SHOW : SW_HIDE);
    for (HWND h : {details, detailText, toggle, back}) SetPageControlVisible(h, plugins && detailOpen ? SW_SHOW : SW_HIDE);
    const bool showConfigure = plugins && detailOpen && !cards.empty() && cards[selected].kind != "Skill";
    SetPageControlVisible(configure, showConfigure ? SW_SHOW : SW_HIDE);
    for (int i = 0; i < PageSize; ++i)
    {
        const bool show = plugins && !detailOpen && page * PageSize + i < cards.size();
        for (HWND h : {rows[i].title, rows[i].description, rows[i].button, rows[i].toggle})
            SetPageControlVisible(h, show ? SW_SHOW : SW_HIDE);
    }
    for (HWND h : {companionTitle, companionHelp, companionEnabled, companionFloating, companionName, companionStyle,
                    companionSave, companionOpen, companionStatus, voiceLabel, voiceExe, voiceModel, voiceExeBrowse, voiceModelBrowse,
                    mobileTitle, mobileStatus, mobileToggle, mobileCopy, mobileApprove, mobileSave})
        SetPageControlVisible(h, companion ? SW_SHOW : SW_HIDE);
}

inline void Layout(int x, int y, int width)
{
    if (g_page == PLUGINS_SKILLS)
    {
        if (detailOpen)
        {
            Place(back, x + 12, y + 88, 140, 34);
            Place(details, x + 12, y + 140, width - 24, 46);
            Place(detailText, x + 12, y + 196, width - 24, 230);
            Place(toggle, x + 12, y + 438, 112, 34);
            Place(configure, x + 136, y + 438, 150, 34);
            return;
        }
        const int gap = 12, cols = width >= 850 ? 3 : width >= 530 ? 2 : 1;
        const int cardWidth = std::max(1, (width - (cols - 1) * gap) / cols), cardHeight = 126;
        Place(heading, x + 12, y + 8, width - 24, 24);
        Place(subtitle, x + 12, y + 36, width - 24, 38);
        for (int i = 0; i < PageSize; ++i)
        {
            const int cx = x + (i % cols) * (cardWidth + gap), cy = y + 84 + (i / cols) * (cardHeight + gap);
            Place(rows[i].title, cx + 12, cy + 10, cardWidth - 24, 22);
            Place(rows[i].description, cx + 12, cy + 36, cardWidth - 24, 48);
            const int actionWidth = std::max(1, (cardWidth - 32) / 2);
            Place(rows[i].button, cx + 12, cy + 88, actionWidth, 30);
            Place(rows[i].toggle, cx + 20 + actionWidth, cy + 88, actionWidth, 30);
        }
        const int bottom = y + 84 + ((PageSize + cols - 1) / cols) * (cardHeight + gap);
        Place(previous, x, bottom, 92, 32);
        Place(next, x + 100, bottom, 80, 32);
        Place(pageLabel, x + 192, bottom + 6, std::max(1, width - 192), 22);
        Place(details, x + 12, bottom + 48, width - 24, 70);
        Place(toggle, x + 12, bottom + 124, 112, 34);
        Place(configure, x + 136, bottom + 124, 150, 34);
        Place(import, x + 298, bottom + 124, 152, 34);
    }
    if (g_page == COMPANION)
    {
        Place(companionTitle, x + 12, y + 12, width - 24, 24);
        Place(companionHelp, x + 12, y + 42, width - 24, 40);
        Place(companionEnabled, x + 12, y + 90, 200, 30);
        Place(companionFloating, x + 224, y + 90, std::min(250, std::max(1, width - 236)), 30);
        Place(companionName, x + 12, y + 132, std::min(280, width - 24), 34);
        Place(companionStyle, x + 12, y + 178, std::min(220, width - 24), 140);
        Place(companionSave, x + 12, y + 228, 150, 34);
        Place(companionOpen, x + 174, y + 228, 112, 34);
        Place(companionStatus, x + 12, y + 274, width - 24, 42);
        Place(voiceLabel, x + 12, y + 332, width - 24, 24);
        Place(voiceExe, x + 12, y + 364, std::max(1, width - 132), 34);
        Place(voiceExeBrowse, x + width - 110, y + 364, 98, 34);
        Place(voiceModel, x + 12, y + 406, std::max(1, width - 132), 34);
        Place(voiceModelBrowse, x + width - 110, y + 406, 98, 34);
        Place(mobileTitle, x + 12, y + 460, width - 24, 24);
        Place(mobileStatus, x + 12, y + 492, width - 24, 88);
        Place(mobileToggle, x + 12, y + 586, 152, 34);
        Place(mobileApprove, x + 12, y + 632, std::max(1, width - 154), 32);
        Place(mobileSave, x + width - 132, y + 632, 120, 32);
        Place(mobileCopy, x + 176, y + 586, 152, 34);
    }
}

inline bool Save(Json settings)
{
    const auto old = g_harnessPrefs;
    g_harnessPrefs = NormalizeHarnessChatSettings(settings);
    if (SaveChatPreferences(g_defaultSystem, g_showThinking)) return true;
    g_harnessPrefs = old;
    MessageBoxW(g_hwnd, L"Settings could not be saved. Previous values were kept.", L"Maya Win-Manager", MB_ICONERROR);
    return false;
}

inline bool Command(int id)
{
    if (id < First || (id >= CardFirst + PageSize && id < CardToggleFirst) || id >= CardToggleFirst + PageSize) return false;
    if (g_page == COMPANION)
    {
        if (id == First + 14 || id == First + 15)
        {
            // Turning a switch off must close the floating window immediately.
            if (SendMessageW(id == First + 14 ? companionEnabled : companionFloating, BM_GETCHECK, 0, 0) != BST_CHECKED)
            {
                auto settings = g_harnessPrefs;
                settings["companion"][id == First + 14 ? "enabled" : "floating"] = false;
                if (Save(settings)) { ApplyCompanionWindow(); SetText(companionStatus, L"Companion switch saved."); }
                else LoadCompanion();
            }
            return true;
        }
        if (id == MobileToggle) { ToggleMobileBridge(); ShowMobilePairing(); return true; }
        if (id == MobileSave) {
            auto settings = g_harnessPrefs;
            settings["mobile_approval"] = SendMessageW(mobileApprove, BM_GETCHECK, 0, 0) == BST_CHECKED;
            if (Save(settings)) SetText(companionStatus, L"Mobile approval preference saved.");
            return true;
        }
        if (id == MobileCopy)
        {
            if (!g_mobilePort || g_mobileCode.empty()) return true;
            const auto info = L"Port: " + std::to_wstring(g_mobilePort) + L"\r\nSHA-256: " +
                              g_mobileFingerprint + L"\r\nCode: " + g_mobileCode;
            if (OpenClipboard(g_hwnd))
            {
                const SIZE_T bytes = (info.size() + 1) * sizeof(wchar_t);
                HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, bytes);
                if (mem)
                {
                    if (void *p = GlobalLock(mem))
                    {
                        memcpy(p, info.c_str(), bytes); GlobalUnlock(mem);
                        EmptyClipboard();
                        if (!SetClipboardData(CF_UNICODETEXT, mem)) GlobalFree(mem);
                    }
                    else GlobalFree(mem);
                }
                CloseClipboard();
            }
            return true;
        }
        if (id == VoiceExeBrowse || id == VoiceModelBrowse)
        {
            wchar_t path[32768]{};
            OPENFILENAMEW dialog{};
            dialog.lStructSize = sizeof(dialog); dialog.hwndOwner = g_hwnd;
            dialog.lpstrFile = path; dialog.nMaxFile = static_cast<DWORD>(std::size(path));
            dialog.lpstrFilter = id == VoiceExeBrowse ? L"Executables (*.exe)\0*.exe\0All files\0*.*\0\0" : L"All files\0*.*\0\0";
            dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
            if (GetOpenFileNameW(&dialog)) SetText(id == VoiceExeBrowse ? voiceExe : voiceModel, path);
            return true;
        }
        if (id == CompanionSave)
        {
            const auto name = ControlText(companionName);
            const int style = (int)SendMessageW(companionStyle, CB_GETCURSEL, 0, 0);
            if (name.empty() || name.size() > 48 || name.find_first_of("\r\n") != std::string::npos || style < 0 || style > 2)
            { SetText(companionStatus, L"Enter a name and choose a response style."); return true; }
            auto settings = g_harnessPrefs;
            const auto exe = ControlText(voiceExe), model = ControlText(voiceModel);
            if ((!exe.empty() && !maya_voice::AbsoluteFile(W(exe))) || (!model.empty() && !maya_voice::AbsoluteFile(W(model))))
            { SetText(companionStatus, L"Whisper paths must point to existing absolute files."); return true; }
            settings["voice"] = {{"exe", exe}, {"model", model}};
            settings["mobile_approval"] = SendMessageW(mobileApprove, BM_GETCHECK, 0, 0) == BST_CHECKED;
            settings["companion"] = {{"enabled", SendMessageW(companionEnabled, BM_GETCHECK, 0, 0) == BST_CHECKED},
                {"floating", SendMessageW(companionFloating, BM_GETCHECK, 0, 0) == BST_CHECKED},
                {"name", name}, {"style", style == 1 ? "concise" : style == 2 ? "coach" : "balanced"}};
            if (Save(settings)) SetText(companionStatus, ApplyCompanionWindow()
                ? L"Companion settings saved." : L"Settings saved. The floating window could not open.");
        }
        else if (id == CompanionOpen) ShowPage(CHAT);
        return true;
    }
    if (g_page != PLUGINS_SKILLS) return false;
    if (id == First + 8) detailOpen = false;
    else if (id == Previous && page) { --page; selected = page * PageSize; }
    else if (id == Next && (page + 1) * PageSize < cards.size()) { ++page; selected = page * PageSize; }
    else if (id >= CardFirst && id < CardFirst + PageSize)
    { const auto n = page * PageSize + (id - CardFirst); if (n < cards.size()) { selected = n; detailOpen = true; } }
    else if (id == Import)
    {
        const int choice = MessageBoxW(g_hwnd, L"Import a skill folder? Choose No to import an MCP configuration.",
            L"Import", MB_YESNOCANCEL | MB_ICONQUESTION);
        if (choice == IDYES) AddMayaAgentSkillFolder(g_hwnd);
        else if (choice == IDNO) ImportMayaAgentMcpManifest(g_hwnd);
    }
    else if (!cards.empty() && (id == Toggle || id == Configure || (id >= CardToggleFirst && id < CardToggleFirst + PageSize)))
    {
        if (id >= CardToggleFirst) {
            const auto n = page * PageSize + (id - CardToggleFirst);
            if (n >= cards.size()) return true;
            selected = n;
        }
        const auto c = cards[selected];
        if (g_busy != J_NONE) { MessageBoxW(g_hwnd, L"Wait for the current Manager action to finish.", L"Plugins and skills", MB_ICONINFORMATION); return true; }
        if (id == Configure)
        {
            if (c.kind == "Skill")
            {
                const auto skills = LoadMayaAgentSkillCatalog(g_harnessPrefs);
                if (c.index < skills.size()) MessageBoxW(g_hwnd, W(skills[c.index].instructions).c_str(), W(c.title).c_str(), MB_OK | MB_ICONINFORMATION);
            }
            else if (c.kind == "MCP")
                MessageBoxW(g_hwnd, L"Each connector call requires approval. To change its connection or credentials, import its configuration again from Chat defaults.", W(c.title).c_str(), MB_OK | MB_ICONINFORMATION);
            else if (c.id == "maya.vision")
                MessageBoxW(g_hwnd, L"This switch controls image and video input for Maya Agent. Maya Engine must also report the matching Vision capability. Engine settings are managed separately in Maya.", W(c.title).c_str(), MB_OK | MB_ICONINFORMATION);
            else if (c.kind == "Tool")
                MessageBoxW(g_hwnd, L"This read-only tool requires the GitHub and Hugging Face plugin. It is offered to Maya Agent only when both switches are enabled.", W(c.title).c_str(), MB_OK | MB_ICONINFORMATION);
            else ShowPage(c.id == "maya.public-catalog" ? CONNECT : CHAT_DEFAULTS);
        }
        else if (c.kind == "Skill")
        {
            auto names = g_harnessPrefs.value("agent_skills", Json::array());
            auto found = std::find(names.begin(), names.end(), Json(c.id));
            if (found == names.end()) names.push_back(c.id); else names.erase(found);
            SaveMayaAgentSkillSelection(names);
        }
        else if (c.kind == "MCP") ToggleMayaAgentMcpServer(c.index, g_hwnd);
        else
        {
            const bool missing = (c.id == "maya.workspace" && g_harnessPrefs.value("workspace", std::string()).empty()) ||
                (c.id == "maya.mail-archive" && g_harnessPrefs.value("workspace", std::string()).empty());
            if (missing)
            {
                MessageBoxW(g_hwnd, L"Configure the required workspace, Windows controls or Broker connection in Chat defaults first.",
                            L"Plugin prerequisites", MB_OK | MB_ICONINFORMATION);
                ShowPage(CHAT_DEFAULTS);
                return true;
            }
            auto settings = maya_plugin_settings::SetAllowed(g_harnessPrefs, c.id, !c.enabled);
            if (c.id == "maya.web-research") settings["web_search"] = !c.enabled;
            if (c.id == "maya.desktop") settings["desktop"] = !c.enabled;
            if (c.id == "maya.broker-media") settings["mcp"] = !c.enabled;
            if (c.id == "maya.mail-archive") settings["mail_archive"] = !c.enabled;
            Save(settings);
        }
    }
    Refresh();
    Visible(true, false);
    ::Layout();
    InvalidateRect(g_hwnd, nullptr, FALSE);
    return true;
}
}
