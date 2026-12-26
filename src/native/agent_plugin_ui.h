#pragma once

// Included by MayaNative after the Manager's settings and navigation helpers.
namespace maya_plugin_ui
{
constexpr int First = 15000, Previous = First, Next = First + 1, Details = First + 2,
    Toggle = First + 3, Configure = First + 4, Import = First + 5, CompanionSave = First + 6,
    CompanionOpen = First + 7, VoiceExeBrowse = First + 9, VoiceModelBrowse = First + 10,
    MobileToggle = First + 11, MobileCopy = First + 12, MobileSave = First + 13, MobileDevices = First + 71, CardFirst = First + 20, CardToggleFirst = First + 32;
constexpr int PageSize = 12, ToolFirst = 15100, ToolPageSize = 6;
static int catalogColumns = 3;
inline int PageCapacity() { return 4 * catalogColumns; }
static HWND toolToggles[ToolPageSize]{};
static std::size_t toolPage = 0;
struct CardControls { HWND title{}, description{}, button{}, toggle{}; };
static CardControls rows[PageSize];
static HWND heading{}, subtitle{}, pageLabel{}, previous{}, next{}, details{}, detailText{}, toggle{}, configure{}, import{}, back{};
static HWND companionTitle{}, companionHelp{}, companionEnabled{}, companionFloating{}, companionName{}, companionStyle{},
    companionSave{}, companionOpen{}, companionStatus{}, voiceLabel{}, voiceExe{}, voiceModel{}, voiceExeBrowse{}, voiceModelBrowse{},
    mobileTitle{}, mobileStatus{}, mobileToggle{}, mobileCopy{}, mobileApprove{}, mobileSave{}, mobileDevices{}, persona{}, speak{},
    voiceSave{}, mobileAndroid{}, mobileIos{}, mobileDev{}, mobileMain{}, mobileDescription{},
    scheduleTitle{}, scheduleInterval{}, schedulePrompt{}, personaTitle{}, nameLabel{}, styleLabel{}, companionInstant{}, instantInstall{},
    companionThinking{}, thinkingLabel{};
static HWND personaCards[10]{};
constexpr int VoiceSave = First + 50, MobileAndroid = First + 51, MobileIos = First + 52,
    MobileDev = First + 53, MobileBeta = First + 54, MobileMain = First + 55, PersonaFirst = First + 60, InstantInstall = First + 70;
static bool iosPage = false;
static std::vector<maya_plugin_settings::Card> cards;
static std::size_t page = 0, selected = 0;
static bool detailOpen = false;

struct CompanionGrid
{
    int columns, cardWidth, gridTop, actionsTop, panelBottom;
    explicit CompanionGrid(int width)
    {
        columns = width >= 1000 ? 5 : width >= 740 ? 4 : width >= 510 ? 3 : 2;
        cardWidth = std::max(1, (width - 24 - (columns - 1) * 8) / columns);
        gridTop = width < 550 ? 466 : 394;
        actionsTop = gridTop + ((10 + columns - 1) / columns) * 94 + 8;
        panelBottom = actionsTop + 88;
    }
};

inline Gdiplus::Bitmap *personaPreviews[10]{};
inline void ClearPersonaPreviews()
{
    for (auto &preview : personaPreviews) { delete preview; preview = nullptr; }
}
inline Gdiplus::Bitmap *PersonaPreview(int index)
{
    if (index < 0 || index >= 10) return nullptr;
    auto &preview = personaPreviews[index];
    if (preview || !MayaEnsureGdiplus(g_gdiplusToken)) return preview;
    HRSRC res = FindResourceW(g_inst, MAKEINTRESOURCEW(maya_companion::Personas[index].resource), RT_RCDATA);
    if (!res) return nullptr;
    HGLOBAL data = LoadResource(g_inst, res);
    const void *bytes = LockResource(data);
    const DWORD size = SizeofResource(g_inst, res);
    if (!bytes || !size) return nullptr;
    IStream *stream = SHCreateMemStream(static_cast<const BYTE *>(bytes), size);
    if (!stream) return nullptr;
    {
        Gdiplus::Image image(stream);
        if (image.GetLastStatus() == Gdiplus::Ok && image.GetHeight())
        {
            const int height = 68;
            const int width = std::clamp<int>(height * image.GetWidth() / image.GetHeight(), 1, 48);
            auto candidate = new Gdiplus::Bitmap(width, height, PixelFormat32bppPARGB);
            if (candidate->GetLastStatus() == Gdiplus::Ok)
            {
                Gdiplus::Graphics graphics(candidate);
                graphics.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
                if (graphics.DrawImage(&image, 0, 0, width, height) == Gdiplus::Ok) preview = candidate;
                else delete candidate;
            }
            else delete candidate;
        }
    }
    stream->Release();
    return preview;
}
inline void DrawPersonaCard(const DRAWITEMSTRUCT &item)
{
    const int index = static_cast<int>(item.CtlID) - PersonaFirst;
    if (index < 0 || index >= 10) return;
    const bool selected = SendMessageW(persona, CB_GETCURSEL, 0, 0) == index;
    HBRUSH background = CreateSolidBrush(C_CARD);
    FillRect(item.hDC, &item.rcItem, background); DeleteObject(background);
    RECT card = item.rcItem; InflateRect(&card, -1, -1);
    HBRUSH fill = CreateSolidBrush(selected || g_hoverButton == item.hwndItem ? C_OPEN : C_CARD2);
    HPEN edge = CreatePen(PS_SOLID, selected ? 2 : 1, selected ? C_CYAN : C_CARD_EDGE);
    auto oldBrush = SelectObject(item.hDC, fill); auto oldPen = SelectObject(item.hDC, edge);
    RoundRect(item.hDC, card.left, card.top, card.right, card.bottom, 14, 14);
    SelectObject(item.hDC, oldBrush); SelectObject(item.hDC, oldPen);
    DeleteObject(fill); DeleteObject(edge);
    if (auto preview = PersonaPreview(index))
    {
        Gdiplus::Graphics graphics(item.hDC);
        graphics.DrawImage(preview, card.left + 8 + (48 - (int)preview->GetWidth()) / 2,
                           card.top + 6, (int)preview->GetWidth(), (int)preview->GetHeight());
    }
    SetBkMode(item.hDC, TRANSPARENT);
    SetTextColor(item.hDC, selected ? C_CYAN_TEXT : C_TEXT);
    auto oldFont = SelectObject(item.hDC, g_bold ? g_bold : g_font);
    RECT label{card.left + 62, card.top + 7, card.right - 5, card.bottom - 25};
    DrawTextW(item.hDC, maya_companion::Personas[index].name, -1, &label,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
    SelectObject(item.hDC, g_small ? g_small : g_font);
    SetTextColor(item.hDC, C_MUTED);
    RECT state{card.left + 62, card.bottom - 25, card.right - 5, card.bottom - 5};
    DrawTextW(item.hDC, selected ? L"Selected" : L"Choose", -1, &state, DT_LEFT | DT_SINGLELINE | DT_NOPREFIX);
    if (oldFont) SelectObject(item.hDC, oldFont);
    if (item.itemState & ODS_FOCUS) { RECT focus = card; InflateRect(&focus, -3, -3); DrawFocusRect(item.hDC, &focus); }
}

inline HWND Label(const wchar_t *text, bool strong = false)
{
    HWND h = CreateWindowW(L"STATIC", text, WS_CHILD | SS_LEFT | SS_NOPREFIX,
                            0, 0, 1, 1, g_hwnd, nullptr, g_inst, nullptr);
    if (h) SendMessageW(h, WM_SETFONT, (WPARAM)(strong ? g_bold : g_font), TRUE);
    return h;
}

inline void Create()
{
    heading = Label(L"Plugins/Skills", true);
    subtitle = Label(L"Manage capabilities available to Maya Agent. External tools still ask for approval.");
    for (int i = 0; i < PageSize; ++i)
    {
        rows[i].title = Label(L"", true);
        rows[i].description = Label(L"");
        rows[i].button = Button(L"⚙ Settings", CardFirst + i);
        rows[i].toggle = CreateWindowW(L"BUTTON", L"Enabled", WS_CHILD | WS_TABSTOP | BS_AUTOCHECKBOX,
            0, 0, 1, 1, g_hwnd, (HMENU)(INT_PTR)(CardToggleFirst + i), g_inst, nullptr);
        SetPropW(rows[i].toggle, L"MayaPluginToggle", (HANDLE)1);
        SetPropW(rows[i].toggle, L"MayaCompactToggle", (HANDLE)1);
        StyleNativeToggle(rows[i].toggle);
    }
    for (int i = 0; i < ToolPageSize; ++i)
    {
        toolToggles[i] = CreateWindowW(L"BUTTON", L"", WS_CHILD | WS_TABSTOP | BS_AUTOCHECKBOX,
            0, 0, 1, 1, g_hwnd, (HMENU)(INT_PTR)(ToolFirst + i), g_inst, nullptr);
        SetPropW(toolToggles[i], L"MayaPluginToggle", (HANDLE)1);
        StyleNativeToggle(toolToggles[i]);
    }
    pageLabel = Label(L"");
    previous = Button(L"Previous", Previous);
    next = Button(L"Next", Next);
    details = Label(L"Select a card to view its settings.", true);
    detailText = Edit(L"", ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL, 0);
    toggle = CreateWindowW(L"BUTTON", L"Enabled", WS_CHILD | WS_TABSTOP | BS_AUTOCHECKBOX,
        0, 0, 1, 1, g_hwnd, (HMENU)(INT_PTR)Toggle, g_inst, nullptr);
    SetPropW(toggle, L"MayaPluginToggle", (HANDLE)1);
    StyleNativeToggle(toggle);
    configure = Button(L"Configure", Configure);
    import = Button(L"Import MCP or skill", Import);
    back = Button(L"Back to catalog", First + 8);
    companionTitle = Label(L"Desktop companion", true);
    companionHelp = Label(L"Give Maya Agent a name and response style for new requests in this Manager.");
    companionEnabled = CreateWindowW(L"BUTTON", L"Enable companion", WS_CHILD | WS_TABSTOP | BS_AUTOCHECKBOX,
                                      0, 0, 1, 1, g_hwnd, nullptr, g_inst, nullptr);
    StyleNativeToggle(companionEnabled);
    companionFloating = CreateWindowW(L"BUTTON", L"Show floating companion", WS_CHILD | WS_TABSTOP | BS_AUTOCHECKBOX,
                                      0, 0, 1, 1, g_hwnd, nullptr, g_inst, nullptr);
    StyleNativeToggle(companionFloating);
    companionInstant = CreateWindowW(L"BUTTON", L"Instant mode · Qwen 4B", WS_CHILD | WS_TABSTOP | BS_AUTOCHECKBOX,
        0, 0, 1, 1, g_hwnd, nullptr, g_inst, nullptr);
    StyleNativeToggle(companionInstant);
    SetWindowLongPtrW(companionInstant, GWLP_ID, First + 16);
    instantInstall = Button(L"Set up Instant", InstantInstall);
    thinkingLabel = Label(L"Main model thinking");
    companionThinking = CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_TABSTOP | WS_VSCROLL | NativeThemedDropdownStyle,
        0, 0, 1, 1, g_hwnd, nullptr, g_inst, nullptr);
    StyleDropdown(companionThinking);
    for (auto title : {L"Low", L"Medium", L"High"}) SendMessageW(companionThinking, CB_ADDSTRING, 0, (LPARAM)title);
    SetWindowLongPtrW(companionEnabled, GWLP_ID, First + 14);
    SetWindowLongPtrW(companionFloating, GWLP_ID, First + 15);
    companionName = Edit(L"", ES_AUTOHSCROLL, 0);
    SendMessageW(companionName, EM_SETLIMITTEXT, 48, 0);
    companionStyle = CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_TABSTOP | WS_VSCROLL | NativeThemedDropdownStyle,
                                     0, 0, 1, 1, g_hwnd, nullptr, g_inst, nullptr);
    StyleDropdown(companionStyle);
    persona = CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_TABSTOP | WS_VSCROLL | NativeThemedDropdownStyle,
                           0, 0, 1, 1, g_hwnd, nullptr, g_inst, nullptr);
    StyleDropdown(persona);
    nameLabel = Label(L"Display name");
    styleLabel = Label(L"Response style");
    personaTitle = Label(L"Choose a companion", true);
    for (int i = 0; i < 10; ++i) personaCards[i] = Button(maya_companion::Personas[i].name, PersonaFirst + i);
    speak = CreateWindowW(L"BUTTON", L"Speak companion replies", WS_CHILD | WS_TABSTOP | BS_AUTOCHECKBOX,
                          0, 0, 1, 1, g_hwnd, nullptr, g_inst, nullptr);
    StyleNativeToggle(speak);
    companionSave = Button(L"Save companion", CompanionSave);
    companionOpen = Button(L"Open chat", CompanionOpen);
    companionStatus = Label(L"");
    scheduleTitle = Label(L"Scheduled companion task · runs while Manager is open and the PC is idle", true);
    scheduleInterval = CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_TABSTOP | WS_VSCROLL | NativeThemedDropdownStyle,
                                      0, 0, 1, 1, g_hwnd, nullptr, g_inst, nullptr);
    StyleDropdown(scheduleInterval);
    schedulePrompt = Edit(L"", ES_AUTOHSCROLL, 0);
    SendMessageW(schedulePrompt, EM_SETLIMITTEXT, 1000, 0);
    voiceLabel = Label(L"Local Whisper · executable and model paths", true);
    voiceExe = Edit(L"", ES_AUTOHSCROLL, 0);
    voiceModel = Edit(L"", ES_AUTOHSCROLL, 0);
    voiceExeBrowse = Button(L"Browse", VoiceExeBrowse);
    voiceModelBrowse = Button(L"Browse", VoiceModelBrowse);
    voiceSave = Button(L"Save voice settings", VoiceSave);
    mobileTitle = Label(L"Android pairing", true);
    mobileStatus = Label(L"Pairing is off. Enable it only on a trusted network.");
    mobileToggle = Button(L"Enable pairing", MobileToggle);
    mobileCopy = Button(L"Show pairing QR", MobileCopy);
    mobileDevices = Button(L"Paired devices", MobileDevices);
    mobileApprove = CreateWindowW(L"BUTTON", L"Allow paired devices to review and approve tool calls", WS_CHILD | WS_TABSTOP | BS_AUTOCHECKBOX,
                                    0, 0, 1, 1, g_hwnd, nullptr, g_inst, nullptr);
    StyleNativeToggle(mobileApprove);
    mobileSave = Button(L"Save approvals", MobileSave);
    mobileAndroid = Button(L"Android", MobileAndroid);
    mobileIos = Button(L"iOS", MobileIos);
    mobileDev = Button(L"Dev releases", MobileDev);
    mobileMain = Button(L"Main releases", MobileMain);
    mobileDescription = Label(L"Pair Android over encrypted TLS. Scan the short-lived QR in Maya Mobile.");
}

inline void Refresh()
{
    cards = maya_plugin_settings::Cards(g_harnessPrefs, LoadMayaAgentSkillCatalog(g_harnessPrefs),
                                       g_managerRoot.parent_path() / L"MayaPluginCatalog");
    if (cards.empty()) selected = page = 0;
    else { selected = std::min(selected, cards.size() - 1); page = std::min(page, (cards.size() - 1) / PageCapacity()); }
    for (int i = 0; i < PageSize; ++i)
    {
        const auto n = page * PageCapacity() + i;
        if (i >= PageCapacity() || n >= cards.size()) continue;
        const auto &c = cards[n];
        SetText(rows[i].title, W(c.title));
        SetText(rows[i].description, W(c.kind + "  ·  " + c.description));
        SetText(rows[i].button, L"⚙ Settings");
        SendMessageW(rows[i].toggle, BM_SETCHECK, c.enabled ? BST_CHECKED : BST_UNCHECKED, 0);
    }
    const bool groupDetail = detailOpen && selected < cards.size() && maya_plugin_settings::GroupedPlugin(cards[selected].id);
    const auto tools = groupDetail ? maya_plugin_settings::GroupTools(cards[selected].id) : std::vector<std::string>{};
    toolPage = std::min(toolPage, tools.empty() ? std::size_t(0) : (tools.size() - 1) / ToolPageSize);
    for (int i = 0; i < ToolPageSize; ++i)
    {
        const auto index = toolPage * ToolPageSize + i;
        if (!groupDetail || index >= tools.size()) continue;
        const auto &name = tools[index];
        SetText(toolToggles[i], W(name));
        const bool on = maya_plugin_settings::GroupToolEnabled(g_harnessPrefs, cards[selected].id, name);
        SendMessageW(toolToggles[i], BM_SETCHECK, on ? BST_CHECKED : BST_UNCHECKED, 0);
        EnableWindow(toolToggles[i], cards[selected].enabled);
    }
    if (groupDetail)
    {
        SetText(pageLabel, W("Tools · Page " + std::to_string(toolPage + 1) + " of " +
            std::to_string(std::max<std::size_t>(1, (tools.size() + ToolPageSize - 1) / ToolPageSize))));
        EnableWindow(previous, toolPage > 0);
        EnableWindow(next, (toolPage + 1) * ToolPageSize < tools.size());
    }
    else SetText(pageLabel, W("Page " + std::to_string(page + 1) + " of " +
                         std::to_string(std::max<std::size_t>(1, (cards.size() + PageCapacity() - 1) / PageCapacity()))));
    if (!groupDetail)
    {
        EnableWindow(previous, page > 0);
        EnableWindow(next, (page + 1) * PageCapacity() < cards.size());
    }
    if (!cards.empty())
    {
        const auto &c = cards[selected];
        SetText(details, W(c.title + "  ·  " + c.kind + (c.enabled ? "  ·  Enabled" : "  ·  Disabled") +
                           "\n" + c.description));
        SendMessageW(toggle, BM_SETCHECK, c.enabled ? BST_CHECKED : BST_UNCHECKED, 0);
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
        SetText(detailText, NativeModelSheetEditText(W(text)));
    }
}

inline void LoadCompanion()
{
    const auto c = g_harnessPrefs.value("companion", Json::object());
    SendMessageW(companionEnabled, BM_SETCHECK, c.value("enabled", false) ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(companionFloating, BM_SETCHECK, c.value("floating", false) ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(companionInstant, BM_SETCHECK, c.value("instant", false) ? BST_CHECKED : BST_UNCHECKED, 0);
    const auto thinking = c.value("thinking", std::string("low"));
    SendMessageW(companionThinking, CB_SETCURSEL, thinking == "high" ? 2 : thinking == "medium" ? 1 : 0, 0);
    SetText(companionName, W(c.value("name", std::string("Maya"))));
    SendMessageW(companionStyle, CB_RESETCONTENT, 0, 0);
    for (auto title : {L"Balanced", L"Concise", L"Coach"}) SendMessageW(companionStyle, CB_ADDSTRING, 0, (LPARAM)title);
    const auto style = c.value("style", std::string("balanced"));
    SendMessageW(companionStyle, CB_SETCURSEL, style == "concise" ? 1 : style == "coach" ? 2 : 0, 0);
    SendMessageW(persona, CB_RESETCONTENT, 0, 0);
    for (const auto &p : maya_companion::Personas) SendMessageW(persona, CB_ADDSTRING, 0, (LPARAM)p.name);
    SendMessageW(persona, CB_SETCURSEL, maya_companion::PersonaIndex(c.value("persona", std::string("geralt"))), 0);
    SendMessageW(speak, BM_SETCHECK, c.value("speak", true) ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(scheduleInterval, CB_RESETCONTENT, 0, 0);
    for (auto title : {L"Off", L"Every hour", L"Every 4 hours", L"Every day"})
        SendMessageW(scheduleInterval, CB_ADDSTRING, 0, (LPARAM)title);
    const int minutes = c.value("schedule_minutes", 0);
    SendMessageW(scheduleInterval, CB_SETCURSEL, minutes == 60 ? 1 : minutes == 240 ? 2 : minutes == 1440 ? 3 : 0, 0);
    SetText(schedulePrompt, W(c.value("schedule_prompt", std::string())));
    SetText(companionStatus, L"Settings apply to Maya Agent requests. Changes never start or stop Maya.");
    const auto voice = g_harnessPrefs.value("voice", Json::object());
    SetText(voiceExe, W(voice.value("exe", std::string())));
    SetText(voiceModel, W(voice.value("model", std::string())));
    SendMessageW(mobileApprove, BM_SETCHECK, g_harnessPrefs.value("mobile_approval", false) ? BST_CHECKED : BST_UNCHECKED, 0);
}

inline void Visible(bool plugins, bool companion)
{
    for (HWND h : {heading, subtitle}) SetPageControlVisible(h, plugins ? SW_SHOW : SW_HIDE);
    const bool groupDetail = detailOpen && selected < cards.size() && maya_plugin_settings::GroupedPlugin(cards[selected].id);
    for (HWND h : {pageLabel, previous, next}) SetPageControlVisible(h, plugins && (!detailOpen || groupDetail) ? SW_SHOW : SW_HIDE);
    SetPageControlVisible(import, plugins && !detailOpen ? SW_SHOW : SW_HIDE);
    const auto tools = groupDetail ? maya_plugin_settings::GroupTools(cards[selected].id) : std::vector<std::string>{};
    for (int i = 0; i < ToolPageSize; ++i)
        SetPageControlVisible(toolToggles[i], plugins && groupDetail && toolPage * ToolPageSize + i < tools.size() ? SW_SHOW : SW_HIDE);
    for (HWND h : {details, detailText, toggle, back}) SetPageControlVisible(h, plugins && detailOpen ? SW_SHOW : SW_HIDE);
    const bool showConfigure = plugins && detailOpen && !cards.empty() && cards[selected].kind != "Skill";
    SetPageControlVisible(configure, showConfigure ? SW_SHOW : SW_HIDE);
    for (int i = 0; i < PageSize; ++i)
    {
        const bool show = plugins && !detailOpen && i < PageCapacity() && page * PageCapacity() + i < cards.size();
        for (HWND h : {rows[i].title, rows[i].description, rows[i].button, rows[i].toggle})
            SetPageControlVisible(h, show ? SW_SHOW : SW_HIDE);
    }
    for (HWND h : {companionTitle, companionHelp, companionEnabled, companionFloating, companionInstant, instantInstall, companionThinking, thinkingLabel, companionName, companionStyle, speak,
                    companionSave, companionOpen, companionStatus, scheduleTitle, scheduleInterval, schedulePrompt,
                    personaTitle, nameLabel, styleLabel})
        SetPageControlVisible(h, companion ? SW_SHOW : SW_HIDE);
    SetPageControlVisible(persona, SW_HIDE);
    for (auto h : personaCards) SetPageControlVisible(h, companion ? SW_SHOW : SW_HIDE);
    for (HWND h : {voiceLabel, voiceExe, voiceModel, voiceExeBrowse, voiceModelBrowse, voiceSave})
        SetPageControlVisible(h, g_page == CHAT_DEFAULTS ? SW_SHOW : SW_HIDE);
    for (HWND h : {mobileTitle, mobileStatus, mobileToggle, mobileCopy, mobileDevices, mobileApprove, mobileSave,
                   mobileAndroid, mobileIos, mobileDev, mobileMain, mobileDescription})
        SetPageControlVisible(h, g_page == MOBILE ? SW_SHOW : SW_HIDE);
    if (g_page == MOBILE)
        for (HWND h : {mobileTitle, mobileStatus, mobileToggle, mobileCopy, mobileDevices, mobileApprove, mobileSave, mobileDev, mobileMain})
            SetPageControlVisible(h, iosPage ? SW_HIDE : SW_SHOW);
}

inline void Layout(int x, int y, int width)
{
    if (g_page == PLUGINS_SKILLS)
    {
        if (detailOpen)
        {
            Place(back, x + 12, y + 88, 140, 34);
            Place(details, x + 12, y + 140, width - 24, 46);
            const bool groupDetail = selected < cards.size() && maya_plugin_settings::GroupedPlugin(cards[selected].id);
            if (groupDetail)
            {
                Place(detailText, x + 12, y + 190, width - 24, 84);
                Place(toggle, x + 12, y + 282, std::min(220, width - 24), 34);
                Place(configure, x + 242, y + 282, std::min(150, std::max(1, width - 254)), 34);
                for (int i = 0; i < ToolPageSize; ++i)
                    Place(toolToggles[i], x + 12, y + 328 + i * 36, width - 24, 32);
                Place(previous, x + 12, y + 550, 92, 32);
                Place(next, x + 112, y + 550, 80, 32);
                Place(pageLabel, x + 204, y + 556, std::max(1, width - 216), 22);
            }
            else
            {
                Place(detailText, x + 12, y + 196, width - 24, 230);
                Place(toggle, x + 12, y + 438, 112, 34);
                Place(configure, x + 136, y + 438, 150, 34);
            }
            return;
        }
        const int newColumns = width >= 850 ? 3 : width >= 530 ? 2 : 1;
        if (catalogColumns != newColumns) { catalogColumns = newColumns; page = selected / PageCapacity(); Refresh(); Visible(true, false); }
        const int gap = 12, cols = catalogColumns;
        const int cardWidth = std::max(1, (width - (cols - 1) * gap) / cols), cardHeight = 126;
        Place(heading, x + 12, y + 8, std::max(1, width - 184), 24);
        Place(subtitle, x + 12, y + 36, width - 24, 32);
        Place(import, x + 12, y + 76, std::min(190, width - 24), 34);
        for (int i = 0; i < PageSize; ++i)
        {
            const int cx = x + (i % cols) * (cardWidth + gap), cy = y + 132 + (i / cols) * (cardHeight + gap);
            Place(rows[i].title, cx + 54, cy + 10, std::max(1, cardWidth - 66), 24);
            Place(rows[i].description, cx + 12, cy + 36, cardWidth - 24, 48);
            const int actionWidth = std::max(1, (cardWidth - 32) / 2);
            Place(rows[i].button, cx + 12, cy + 88, actionWidth, 30);
            Place(rows[i].toggle, cx + 20 + actionWidth, cy + 88, actionWidth, 30);
        }
        const int bottom = y + 132 + 4 * (cardHeight + gap);
        Place(previous, x, bottom, 92, 32);
        Place(next, x + 100, bottom, 80, 32);
        Place(pageLabel, x + 192, bottom + 6, std::max(1, width - 192), 22);
        Place(details, x + 12, bottom + 48, width - 24, 70);
        Place(toggle, x + 12, bottom + 124, 112, 34);
        Place(configure, x + 136, bottom + 124, 150, 34);

    }
    if (g_page == COMPANION)
    {
        const CompanionGrid grid(width);
        const bool narrow = width < 550;
        Place(companionTitle, x + 12, y + 12, width - 24, 24);
        Place(companionHelp, x + 12, y + 42, width - 24, 40);
        Place(companionEnabled, x + 12, y + 90, std::min(245, width - 24), 30);
        Place(companionFloating, x + (narrow ? 12 : 270), y + (narrow ? 126 : 90),
              std::max(1, std::min(270, width - (narrow ? 24 : 282))), 30);
        const int nameY = narrow ? 166 : 126, styleY = nameY + 68;
        Place(nameLabel, x + 12, y + nameY, 220, 20);
        Place(companionName, x + 12, y + nameY + 22, std::max(1, std::min(320, width - 24)), 34);
        Place(styleLabel, x + 12, y + styleY, 220, 20);
        Place(companionStyle, x + 12, y + styleY + 22, std::min(220, width - 24), 140);
        Place(speak, x + (narrow ? 12 : 246), y + styleY + (narrow ? 62 : 22),
              std::max(1, std::min(290, width - (narrow ? 24 : 258))), 30);
        Place(companionInstant, x + 12, y + grid.gridTop - 60, std::min(270, width - 24), 28);
        Place(instantInstall, x + 290, y + grid.gridTop - 60, std::min(140, std::max(1, width - 302)), 28);
        Place(thinkingLabel, x + 12, y + grid.gridTop - 102, 150, 28);
        Place(companionThinking, x + 170, y + grid.gridTop - 104, 120, 110);
        Place(personaTitle, x + 12, y + grid.gridTop - 30, width - 24, 22);
        for (int i = 0; i < 10; ++i)
            Place(personaCards[i], x + 12 + (i % grid.columns) * (grid.cardWidth + 8),
                  y + grid.gridTop + (i / grid.columns) * 94, grid.cardWidth, 86);
        Place(companionSave, x + 12, y + grid.actionsTop, 150, 34);
        Place(companionOpen, x + 174, y + grid.actionsTop, 112, 34);
        Place(companionStatus, x + 12, y + grid.actionsTop + 40, width - 24, 42);
        const int scheduleY = y + grid.panelBottom + 12;
        Place(scheduleTitle, x + 12, scheduleY + 10, width - 24, 26);
        Place(scheduleInterval, x + 12, scheduleY + 44, 180, 130);
        Place(schedulePrompt, x + 204, scheduleY + 44, std::max(1, width - 216), 34);
    }
    if (g_page == CHAT_DEFAULTS)
    {
        const int top = y + 1300;
        Place(voiceLabel, x + 16, top, width - 32, 24);
        Place(voiceExe, x + 16, top + 32, std::max(1, width - 140), 34);
        Place(voiceExeBrowse, x + width - 114, top + 32, 98, 34);
        Place(voiceModel, x + 16, top + 74, std::max(1, width - 140), 34);
        Place(voiceModelBrowse, x + width - 114, top + 74, 98, 34);
        Place(voiceSave, x + 16, top + 116, 160, 34);
    }
    if (g_page == MOBILE)
    {
        Place(mobileAndroid, x + 12, y + 8, 110, 34); Place(mobileIos, x + 130, y + 8, 90, 34);
        Place(mobileDescription, x + 12, y + 54, width - 24, 44);
        Place(mobileTitle, x + 12, y + 108, width - 24, 24);
        Place(mobileStatus, x + 12, y + 140, width - 24, 88);
        Place(mobileToggle, x + 12, y + 236, 152, 34); Place(mobileCopy, x + 176, y + 236, 152, 34);
        Place(mobileDevices, x + 340, y + 236, 132, 34);
        Place(mobileApprove, x + 12, y + 282, std::max(1, width - 154), 32);
        Place(mobileSave, x + width - 132, y + 282, 120, 32);
        const int buttonWidth = std::max(1, (width - 36) / 2);
        Place(mobileDev, x + 12, y + 330, buttonWidth, 34);
        Place(mobileMain, x + 24 + buttonWidth, y + 330, buttonWidth, 34);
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
    if (g_page == PLUGINS_SKILLS && detailOpen && selected < cards.size() &&
        maya_plugin_settings::GroupedPlugin(cards[selected].id))
    {
        const auto group = cards[selected].id;
        const auto tools = maya_plugin_settings::GroupTools(group);
        if (id >= ToolFirst && id < ToolFirst + ToolPageSize)
        {
            const auto index = toolPage * ToolPageSize + (id - ToolFirst);
            if (index >= tools.size() || !cards[selected].enabled || g_busy != J_NONE) return true;
            const auto &name = tools[index];
            const bool enabled = maya_plugin_settings::GroupToolEnabled(g_harnessPrefs, group, name);
            Save(maya_plugin_settings::SetAllowed(g_harnessPrefs, maya_plugin_settings::PublicToolId(name), !enabled));
        }
        else if (id == Previous || id == Next)
        {
            if (id == Previous && toolPage) --toolPage;
            if (id == Next && (toolPage + 1) * ToolPageSize < tools.size()) ++toolPage;
        }
        else goto normal_command;
        Refresh(); Visible(true, false); ::Layout(); InvalidateRect(g_hwnd, nullptr, FALSE);
        return true;
    }
normal_command:
    if (g_page == COMPANION && id == InstantInstall)
    {
        StartInstantCompanionInstall();
        return true;
    }
    if (g_page == COMPANION && id >= PersonaFirst && id < PersonaFirst + 10)
    {
        SendMessageW(persona, CB_SETCURSEL, id - PersonaFirst, 0);
        for (auto h : personaCards) if (h) InvalidateRect(h, nullptr, FALSE);
        SetText(companionStatus, L"Selection previewed. Save companion to apply it.");
        return true;
    }
    if (id < First || id > MobileMain || (id >= CardFirst + PageSize && id < CardToggleFirst) ||
        (id >= CardToggleFirst + PageSize && id < VoiceSave)) return false;
    if (g_page == MOBILE && (id == MobileAndroid || id == MobileIos))
    {
        iosPage = id == MobileIos;
        SetText(mobileDescription, iosPage ? L"An iOS app will be available in the future." :
            L"Pair Android over encrypted TLS. Scan the short-lived QR in Maya Mobile.");
        Visible(false, false); ::Layout();
        InvalidateRect(g_hwnd, nullptr, FALSE); return true;
    }
    if (g_page == MOBILE && (id == MobileDev || id == MobileMain))
    {
        const wchar_t *url = id == MobileDev ? L"http://192.168.1.123:3000/DanielMarius/MayaWinManager/releases/tag/v0.0.11"
                                             : L"http://192.168.1.123:3000/DanielMarius/MayaWinManager/releases/tag/v1.0.9";
        ShellExecuteW(g_hwnd, L"open", url,
                      nullptr, nullptr, SW_SHOWNORMAL);
        return true;
    }
    if (g_page == MOBILE && id == MobileToggle) { ToggleMobileBridge(); ShowMobilePairing(); return true; }
    if (g_page == MOBILE && id == MobileDevices) { ShowPairedDevices(); return true; }
    if (g_page == MOBILE && id == MobileCopy) { if (g_mobilePort && !g_mobileCode.empty()) ShowMobilePairingQr(); return true; }
    if (g_page == MOBILE && id == MobileSave)
    {
        auto settings = g_harnessPrefs;
        settings["mobile_approval"] = SendMessageW(mobileApprove, BM_GETCHECK, 0, 0) == BST_CHECKED;
        if (Save(settings)) SetText(mobileStatus, L"Mobile approval preference saved.");
        return true;
    }
    if ((g_page == COMPANION || g_page == CHAT_DEFAULTS) && id == VoiceSave)
    {
        const auto exe = ControlText(voiceExe), model = ControlText(voiceModel);
        if ((!exe.empty() && !maya_voice::AbsoluteFile(W(exe))) || (!model.empty() && !maya_voice::AbsoluteFile(W(model))))
        { SetText(g_status, L"Whisper paths must point to existing absolute files."); return true; }
        auto settings = g_harnessPrefs; settings["voice"] = {{"exe", exe}, {"model", model}};
        if (Save(settings)) SetText(g_status, L"Local Whisper settings saved.");
        return true;
    }
    if (g_page == COMPANION || g_page == CHAT_DEFAULTS)
    {
        if (id == First + 14 || id == First + 15)
        {
            auto settings = g_harnessPrefs;
            settings["companion"][id == First + 14 ? "enabled" : "floating"] =
                SendMessageW(id == First + 14 ? companionEnabled : companionFloating, BM_GETCHECK, 0, 0) == BST_CHECKED;
            if (Save(settings))
                SetText(companionStatus, ApplyCompanionWindow() ? L"Companion switch saved." : L"Could not open the floating companion.");
            else LoadCompanion();
            return true;
        }
        if (id == VoiceExeBrowse || id == VoiceModelBrowse)
        {
            wchar_t path[32768]{}; OPENFILENAMEW dialog{}; dialog.lStructSize=sizeof(dialog); dialog.hwndOwner=g_hwnd;
            dialog.lpstrFile=path; dialog.nMaxFile=static_cast<DWORD>(std::size(path));
            dialog.lpstrFilter=L"All files (*.*)\0*.*\0\0"; dialog.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
            if(GetOpenFileNameW(&dialog)) SetText(id==VoiceExeBrowse?voiceExe:voiceModel,path);
            return true;
        }
        if (g_page != COMPANION) return false;
        if (id == MobileToggle) { ToggleMobileBridge(); ShowMobilePairing(); return true; }
        if (id == MobileSave) {
            auto settings = g_harnessPrefs;
            settings["mobile_approval"] = SendMessageW(mobileApprove, BM_GETCHECK, 0, 0) == BST_CHECKED;
            if (Save(settings)) SetText(companionStatus, L"Mobile approval preference saved.");
            return true;
        }
        if (id == MobileCopy)
        {
            if (g_mobilePort && !g_mobileCode.empty()) ShowMobilePairingQr();
            return true;
            /*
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
            return true; */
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
            const int index = (int)SendMessageW(persona, CB_GETCURSEL, 0, 0);
            if (index < 0 || index >= (int)maya_companion::Personas.size()) return true;
            const int interval = (int)SendMessageW(scheduleInterval, CB_GETCURSEL, 0, 0);
            const auto prompt = ControlText(schedulePrompt);
            if (interval > 0 && (prompt.empty() || prompt.size() > 1000))
            { SetText(companionStatus, L"Enter a task prompt of up to 1000 bytes."); return true; }
            const int minutes = interval == 1 ? 60 : interval == 2 ? 240 : interval == 3 ? 1440 : 0;
            const auto placement = settings["companion"]["placement"];
            const int thinking = (int)SendMessageW(companionThinking, CB_GETCURSEL, 0, 0);
            settings["companion"] = {{"enabled", SendMessageW(companionEnabled, BM_GETCHECK, 0, 0) == BST_CHECKED},
                {"floating", SendMessageW(companionFloating, BM_GETCHECK, 0, 0) == BST_CHECKED},
                {"instant", SendMessageW(companionInstant, BM_GETCHECK, 0, 0) == BST_CHECKED},
                {"thinking", thinking == 2 ? "high" : thinking == 1 ? "medium" : "low"},
                {"name", name}, {"style", style == 1 ? "concise" : style == 2 ? "coach" : "balanced"},
                {"persona", maya_companion::Personas[index].id}, {"speak", SendMessageW(speak, BM_GETCHECK, 0, 0) == BST_CHECKED},
                {"schedule_minutes", minutes}, {"schedule_prompt", prompt}, {"placement", placement}};
            if (Save(settings)) {
                if (!settings["companion"]["instant"].get<bool>() && g_busy == J_NONE) g_instantCompanion.Stop();
                SetText(companionStatus, ApplyCompanionWindow()
                    ? L"Companion settings saved." : L"Settings saved. The floating window could not open.");
            }
        }
        else if (id == CompanionOpen)
        {
            if (maya_companion::window && maya_companion::avatar)
            { maya_companion::WakeAvatar(); maya_companion::OpenAvatarChat(false); }
            else SetText(companionStatus, L"Enable the floating companion to open its chat.");
        }
        return true;
    }
    if (g_page != PLUGINS_SKILLS) return false;
    if (id == First + 8) detailOpen = false;
    else if (id == Previous && page) { --page; selected = page * PageCapacity(); }
    else if (id == Next && (page + 1) * PageCapacity() < cards.size()) { ++page; selected = page * PageCapacity(); }
    else if (id >= CardFirst && id < CardFirst + PageSize)
    { const auto n = page * PageCapacity() + (id - CardFirst); if (n < cards.size()) { selected = n; toolPage = 0; detailOpen = true; } }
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
            const auto n = page * PageCapacity() + (id - CardToggleFirst);
            if (n >= cards.size()) return true;
            selected = n;
        }
        const auto c = cards[selected];
        if (g_busy != J_NONE) { MessageBoxW(g_hwnd, L"Wait for the current Manager action to finish.", L"Plugins and skills", MB_ICONINFORMATION); return true; }
        if (id == Configure)
        {
            if (c.kind == "Catalog")
                MessageBoxW(g_hwnd, L"Toggle this connector to review its endpoint and permissions before enabling it.",
                            W(c.title).c_str(), MB_OK | MB_ICONINFORMATION);
            else if (c.kind == "Skill")
            {
                const auto skills = LoadMayaAgentSkillCatalog(g_harnessPrefs);
                if (c.index < skills.size()) MessageBoxW(g_hwnd, W(skills[c.index].instructions).c_str(), W(c.title).c_str(), MB_OK | MB_ICONINFORMATION);
            }
            else if (c.kind == "MCP")
                MessageBoxW(g_hwnd, L"Each connector call requires approval. To change its connection or credentials, import its configuration again from Chat defaults.", W(c.title).c_str(), MB_OK | MB_ICONINFORMATION);
            else if (c.id == "maya.vision")
            {
                try {
                    const auto plugin = maya_agent_video_tools::PluginDirectory(g_managerRoot);
                    const auto current = maya_agent_video_tools::ConfiguredBin(plugin);
                    const auto folder = PromptText(g_hwnd, L"Video vision · FFmpeg",
                        L"Absolute folder containing ffmpeg.exe and ffprobe.exe. Leave empty for automatic discovery.", current, false);
                    if (!folder) return true;
                    maya_agent_video_tools::SaveBin(plugin, *folder);
                    SetText(g_status, L"Video tool path saved. Decoding uses CPU and bounded system RAM.");
                    if (!maya_agent_video_tools::Resolve(plugin, false) &&
                        MessageBoxW(g_hwnd, L"Download and install the verified CPU FFmpeg package now?", L"Video vision", MB_YESNO | MB_ICONQUESTION) == IDYES)
                        BeginJob(J_VIDEO_PACKAGE, L"video-install", false);
                } catch (const std::exception &error) {
                    MessageBoxW(g_hwnd, W(error.what()).c_str(), L"Video vision", MB_OK | MB_ICONWARNING);
                }
            }
            else if (c.id == "maya.web-research")
            {
                auto endpoint = PromptText(g_hwnd, L"Web research", L"Optional SearXNG base URL. Leave empty to use the built-in search providers.",
                    W(g_harnessPrefs.value("searxng_url", std::string())), false);
                if (!endpoint) return true;
                std::string error;
                if (!MayaAgentSearxngEndpointValid(Utf8(*endpoint), &error))
                {
                    MessageBoxW(g_hwnd, W(error).c_str(), L"Web research", MB_ICONWARNING);
                    return true;
                }
                auto settings = g_harnessPrefs;
                settings["searxng_url"] = Utf8(*endpoint);
                const auto choice = MessageBoxW(g_hwnd,
                    L"Enable the separate signed-in browser profile for Maya Agent? The agent can read pages in this profile. Browser actions require approval in Normal access.",
                    L"Signed-in browsing", MB_YESNOCANCEL | MB_ICONWARNING);
                if (choice == IDCANCEL) return true;
                settings["browser_signed_in"] = choice == IDYES;
                if (!Save(settings)) return true;
                if (choice == IDYES && MessageBoxW(g_hwnd,
                    L"Open the dedicated browser now so you can sign in? Close it before using the agent browser.",
                    L"Browser sign-in", MB_YESNO | MB_ICONQUESTION) == IDYES)
                {
                    auto address = PromptText(g_hwnd, L"Browser sign-in", L"Public HTTPS sign-in page address.", L"https://", false);
                    if (!address) return true;
                    try { maya_agent_browser::OpenSignIn(maya_broker::BrokerWritableDataRoot(g_managerRoot), *address); }
                    catch (const std::exception &e) { MessageBoxW(g_hwnd, W(e.what()).c_str(), L"Browser sign-in", MB_ICONWARNING); }
                }
                SetText(g_status, L"Web research settings saved.");
            }
            else if (c.id == "maya.desktop")
                MessageBoxW(g_hwnd, L"Use the individual switches on this page to choose which Windows controls Maya Agent can offer. "
                    L"Actions requiring approval still show a review before execution.", L"Windows application controls", MB_OK | MB_ICONINFORMATION);
            else if (c.id == "maya.host-tools")
            {
                auto settings = g_harnessPrefs;
                auto target = PromptText(g_hwnd, L"System and local connections", L"Optional SSH target, such as user@192.168.1.9. The host key must already be in known_hosts.", W(settings.value("host_ssh_target", std::string())), false);
                if (!target) return true;
                if (!target->empty() && !maya_agent_host::SafeTarget(Utf8(*target))) {
                    MessageBoxW(g_hwnd, L"Use a user and private IPv4 address without a port.", L"SSH", MB_ICONWARNING); return true;
                }
                if (!target->empty()) {
                    auto platform = PromptText(g_hwnd, L"SSH remote system", L"Choose the remote system.", W(settings.value("host_ssh_platform", std::string("linux"))), false,
                        {{L"Linux", L"linux"}, {L"Windows", L"windows"}});
                    if (!platform) return true;
                    auto auth = PromptText(g_hwnd, L"SSH authentication", L"Use an existing OpenSSH key or a password stored in Windows Credential Manager.", W(settings.value("host_ssh_auth", std::string("key"))), false,
                        {{L"OpenSSH key", L"key"}, {L"Password", L"password"}});
                    if (!auth) return true;
                    settings["host_ssh_platform"] = Utf8(*platform);
                    settings["host_ssh_auth"] = Utf8(*auth);
                    if (*auth == L"password" || (*platform == L"linux" && MessageBoxW(g_hwnd, L"Save a password for optional sudo?", L"SSH sudo", MB_YESNO | MB_ICONQUESTION) == IDYES)) {
                        auto password = PromptText(g_hwnd, L"SSH password", L"Stored in Windows Credential Manager for this SSH target.", L"", false, {}, true);
                        if (!password) return true;
                        const bool ok = maya_agent_mcp_config::WriteCredential(maya_agent_host::SshCredential(Utf8(*target)), *password);
                        SecureZeroMemory(password->data(), password->size() * sizeof(wchar_t));
                        if (!ok) { MessageBoxW(g_hwnd, L"Could not save the SSH password.", L"SSH", MB_ICONWARNING); return true; }
                    }
                }
                auto directory = PromptText(g_hwnd, L"SSH starting directory", L"Absolute remote directory for commands. This is not a sandbox.", W(settings.value("host_ssh_directory", std::string())), false);
                if (!directory) return true;
                if (!target->empty() && !(settings.value("host_ssh_platform", std::string("linux")) == "windows" ? maya_agent_host::SafeWindowsDirectory(Utf8(*directory)) : maya_agent_host::SafeDirectory(Utf8(*directory)))) {
                    MessageBoxW(g_hwnd, L"Enter an absolute directory without .. components.", L"SSH", MB_ICONWARNING); return true;
                }
                auto origin = PromptText(g_hwnd, L"Local API", L"Optional private HTTP(S) origin, such as http://127.0.0.1:8082. No path or credentials.", W(settings.value("host_http_origin", std::string())), false);
                if (!origin) return true;
                if (!origin->empty()) {
                    try { (void)maya_agent_services::ParseAddress(Utf8(*origin)); }
                    catch (const std::exception &e) { MessageBoxW(g_hwnd, W(e.what()).c_str(), L"Local API", MB_ICONWARNING); return true; }
                }
                auto embedding = PromptText(g_hwnd, L"Local embeddings", L"Optional model ID for the API's /v1/embeddings endpoint.", W(settings.value("host_embedding_model", std::string())), false);
                if (!embedding) return true;
                settings["host_embedding_model"] = Utf8(*embedding);
                settings["host_ssh_target"] = Utf8(*target);
                settings["host_ssh_directory"] = Utf8(*directory);
                settings["host_http_origin"] = Utf8(*origin);
                if (!origin->empty() && MessageBoxW(g_hwnd, L"Set or replace a bearer token for this API? Leave it unchanged for unauthenticated APIs.", L"Local API", MB_YESNO | MB_ICONQUESTION) == IDYES) {
                    auto token = PromptText(g_hwnd, L"Local API token", L"Stored in Windows Credential Manager for this origin.", L"", false, {}, true);
                    if (!token) return true;
                    const bool ok = maya_agent_mcp_config::WriteCredential(maya_agent_host::HttpCredential(Utf8(*origin)), *token);
                    SecureZeroMemory(token->data(), token->size() * sizeof(wchar_t));
                    if (!ok) { MessageBoxW(g_hwnd, L"Could not save the API token.", L"Local API", MB_ICONWARNING); return true; }
                }
                if (Save(settings)) SetText(g_status, L"System and local connection settings saved.");
            }
            else if (c.id == "maya.local-assistant")
            {
                try
                {
                    const auto directory = maya_agent_local::DataDirectory();
                    const auto data = maya_agent_local::Load(directory);
                    const auto details = L"Preferences, events and reminders are encrypted for this Windows user.\n"
                        L"Reminders appear while Win-Manager is running. Use the plugin toggle to allow these tools.\n\n"
                        L"Saved preferences: " + std::to_wstring(data.at("memory").size()) +
                        L"\nEvents: " + std::to_wstring(data.at("events").size()) +
                        L"\nReminders: " + std::to_wstring(data.at("reminders").size()) + L"\n\n" + directory.wstring();
                    MessageBoxW(g_hwnd, details.c_str(), W(c.title).c_str(), MB_OK | MB_ICONINFORMATION);
                }
                catch (const std::exception &error)
                {
                    MessageBoxW(g_hwnd, W(error.what()).c_str(), W(c.title).c_str(), MB_OK | MB_ICONWARNING);
                }
            }
            else if (c.id == "maya.outlook")
                MessageBoxW(g_hwnd, L"Requires classic Outlook for Windows to be running with a configured account. "
                    L"Every mail and calendar action is reviewed in Normal access. Sending mail is permanent. "
                    L"New Outlook and web Outlook do not expose this automation interface.",
                    L"Outlook mail and calendar", MB_OK | MB_ICONINFORMATION);
            else if (c.id == "maya.messaging")
            {
                auto provider = PromptText(g_hwnd, L"Messaging", L"Provider: slack, discord, or telegram", L"", false);
                if (!provider) return true;
                const auto name = Utf8(*provider);
                if (name != "slack" && name != "discord" && name != "telegram") {
                    MessageBoxW(g_hwnd, L"Choose slack, discord, or telegram.", L"Messaging", MB_ICONWARNING); return true;
                }
                auto secret = PromptText(g_hwnd, L"Messaging credential",
                    name == "telegram" ? L"Enter the Telegram bot token." : L"Enter the provider's incoming webhook URL.", L"", false, {}, true);
                if (!secret) return true;
                const bool valid = maya_agent_messaging::ValidCredential(name, Utf8(*secret));
                const bool saved = valid && maya_agent_mcp_config::WriteCredential(maya_agent_messaging::CredentialTarget(name), *secret);
                SecureZeroMemory(secret->data(), secret->size() * sizeof(wchar_t));
                if (!saved) { MessageBoxW(g_hwnd, L"Invalid credential or Windows Credential Manager could not save it.", L"Messaging", MB_ICONWARNING); return true; }
                if (name == "telegram") {
                    auto chat = PromptText(g_hwnd, L"Telegram chat", L"Enter the destination chat ID or channel username.", L"", false);
                    if (!chat) return true;
                    const bool ok = maya_agent_messaging::ValidChat(Utf8(*chat)) &&
                        maya_agent_mcp_config::WriteCredential(maya_agent_messaging::CredentialTarget("telegram-chat"), *chat);
                    if (!ok) { MessageBoxW(g_hwnd, L"Invalid or unsaved Telegram chat ID.", L"Messaging", MB_ICONWARNING); return true; }
                }
                SetText(g_status, L"Messaging configuration saved in Windows Credential Manager.");
            }
            else if (c.id == "maya.huggingface")
            {
                try
                {
                    maya_broker::HfAccountStore store;
                    const auto accounts = store.List();
                    std::wstring names = L"Saved account aliases:\n";
                    for (const auto &account : accounts)
                        if (account.id != maya_broker::HfPublicAccountId) names += account.id + L"  -  " + account.label + L"\n";
                    names += L"\nAdd or update an account? Tokens are stored in Windows Credential Manager.";
                    if (MessageBoxW(g_hwnd, names.c_str(), L"Hugging Face accounts", MB_YESNO | MB_ICONQUESTION) != IDYES) return true;
                    auto alias = PromptText(g_hwnd, L"Hugging Face account", L"Account alias (letters, digits, hyphens or underscores)", L"", false);
                    if (!alias) return true;
                    if (!maya_broker::IsValidHfAccountAlias(*alias))
                    {
                        MessageBoxW(g_hwnd, L"Use 1-48 letters, digits, hyphens or underscores.", L"Hugging Face account", MB_ICONWARNING);
                        return true;
                    }
                    const bool exists = std::any_of(accounts.begin(), accounts.end(), [&](const auto &account) {
                        return CompareStringOrdinal(account.id.c_str(), -1, alias->c_str(), -1, TRUE) == CSTR_EQUAL;
                    });
                    if (exists && MessageBoxW(g_hwnd, L"Replace the saved token for this alias?", L"Hugging Face account",
                                               MB_YESNO | MB_ICONWARNING) != IDYES) return true;
                    auto input = PromptText(g_hwnd, L"Hugging Face token", L"Enter the token for this account alias.", L"", false, {}, true);
                    if (!input) return true;
                    maya_agent_services::Credential token;
                    token.value = std::move(*input);
                    store.Save(*alias, *alias, maya_broker::SecretText(std::move(token.value)));
                    SetText(g_status, L"Hugging Face account saved in Windows Credential Manager.");
                }
                catch (const std::exception &error)
                {
                    MessageBoxW(g_hwnd, W(error.what()).c_str(), L"Hugging Face account", MB_ICONWARNING);
                }
            }
            else if (c.id == "maya.github" || c.id == "maya.adguard")
            {
                const bool adguard = c.id == "maya.adguard";
                auto settings = g_harnessPrefs;
                if (adguard)
                {
                    auto address = PromptText(g_hwnd, L"AdGuard Home", L"Private IPv4 HTTP(S) address, e.g. http://192.168.1.1:3000",
                        W(settings.value("adguard_url", std::string())), false);
                    if (!address) return true;
                    try { (void)maya_agent_services::ParseAddress(Utf8(*address)); }
                    catch (const std::exception &) { MessageBoxW(g_hwnd, L"Use a private or loopback IPv4 address with no path or credentials.", L"AdGuard Home", MB_ICONWARNING); return true; }
                    settings["adguard_url"] = Utf8(*address);
                    if (!Save(settings)) return true;
                    g_harnessPrefs = NormalizeHarnessChatSettings(settings);
                }
                auto token = PromptText(g_hwnd, adguard ? L"AdGuard credentials" : L"GitHub token",
                    adguard ? L"Optional username:password. HTTP sends credentials unencrypted." :
                              L"GitHub personal access token for creating pull requests.", L"", false, {}, true);
                if (token)
                {
                    const bool valid = !token->empty() && (!adguard || token->find(L':') != std::wstring::npos);
                    const bool saved = valid && maya_agent_mcp_config::WriteCredential(
                        adguard ? maya_agent_services::AdGuardTarget : maya_agent_services::GitHubTarget, *token);
                    if (!token->empty()) SecureZeroMemory(token->data(), token->size() * sizeof(wchar_t));
                    SetText(g_status, saved ? L"Credential saved in Windows Credential Manager." : L"Credential was not saved.");
                }
            }
            else if (c.kind == "Tool")
                MessageBoxW(g_hwnd, L"This tool is offered to Maya Agent when its GitHub or Hugging Face plugin and the tool switch are enabled. Account, upload and inference operations require approval in Normal access.", W(c.title).c_str(), MB_OK | MB_ICONINFORMATION);
            else ShowPage(c.id == "maya.github" || c.id == "maya.huggingface" ? CONNECT : CHAT_DEFAULTS);
        }
        else if (c.kind == "Catalog") ToggleCatalogConnector(c.id, g_hwnd);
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
                MessageBoxW(g_hwnd, L"Choose a workspace in Chat defaults before enabling this plugin.",
                            L"Plugin prerequisites", MB_OK | MB_ICONINFORMATION);
                ShowPage(CHAT_DEFAULTS);
                return true;
            }
            auto settings = g_harnessPrefs;
            if ((c.id == "maya.github" || c.id == "maya.huggingface") &&
                !maya_plugin_settings::Allowed(settings, "maya.public-catalog"))
            {
                settings = maya_plugin_settings::SetAllowed(settings, "maya.github", false);
                settings = maya_plugin_settings::SetAllowed(settings, "maya.huggingface", false);
                settings = maya_plugin_settings::SetAllowed(settings, "maya.public-catalog", true);
            }
            settings = maya_plugin_settings::SetAllowed(settings, c.id, !c.enabled);
            if (c.id == "maya.web-research") settings["web_search"] = !c.enabled;
            if (c.id == "maya.desktop") settings["desktop"] = !c.enabled;
            if (c.id == "maya.broker-media") settings["mcp"] = !c.enabled;
            if (c.id == "maya.mail-archive") settings["mail_archive"] = !c.enabled;
            if (c.id == "maya.local-assistant") settings["local_tools"] = !c.enabled;
            if (c.id == "maya.host-tools") settings["host_tools"] = !c.enabled;
            if (c.id == "maya.outlook") settings["outlook"] = !c.enabled;
            if (c.id == "maya.messaging") settings["messaging"] = !c.enabled;
            if (c.id == "maya.adguard") {
                if (!c.enabled && settings.value("adguard_url", std::string()).empty()) {
                    MessageBoxW(g_hwnd, L"Configure the AdGuard address in this plugin's Settings first.", L"AdGuard Home", MB_ICONINFORMATION);
                    return true;
                }
                settings["adguard"] = !c.enabled;
            }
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
