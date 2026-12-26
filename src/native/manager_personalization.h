#pragma once

// Manager-owned presentation and user data controls. No engine lifecycle actions.
namespace maya_personalization
{
constexpr int First = 15400, UserColor = First, AgentColor = First + 1, ResetColors = First + 2,
    MemoryEdit = First + 3, MemoryDelete = First + 7, MemoryPrev = First + 11,
    MemoryNext = First + 12, MemoryRefresh = First + 13, SoulEdit = First + 14, Hooks = First + 15;
constexpr int MemoryRows = 4;
inline HWND userButton{}, agentButton{}, resetButton{}, colorLabel{}, memoryTitle{}, memoryStatus{},
    memoryPrev{}, memoryNext{}, memoryRefresh{}, soulButton{}, hooksButton{};
struct Row { HWND title{}, value{}, edit{}, remove{}; };
inline Row rows[MemoryRows]{};
inline std::vector<std::pair<std::string, std::string>> memories;
inline size_t memoryPage = 0;
inline std::wstring memoryError;

inline HWND Label(const wchar_t *text, bool strong = false)
{
    HWND h = CreateWindowW(L"STATIC", text, WS_CHILD | SS_LEFT | SS_NOPREFIX, 0, 0, 1, 1, g_hwnd, nullptr, g_inst, nullptr);
    if (h) SendMessageW(h, WM_SETFONT, (WPARAM)(strong ? g_bold : g_font), TRUE);
    return h;
}
inline void Create()
{
    colorLabel = Label(L"Conversation card colors", true);
    userButton = Button(L"Your color…", UserColor); agentButton = Button(L"Agent color…", AgentColor);
    resetButton = Button(L"Theme defaults", ResetColors);
    memoryTitle = Label(L"Agent memory", true); memoryStatus = Label(L"");
    for (int i = 0; i < MemoryRows; ++i)
    {
        rows[i].title = Label(L"", true); rows[i].value = Label(L"");
        rows[i].edit = Button(L"Edit", MemoryEdit + i); rows[i].remove = Button(L"Delete", MemoryDelete + i);
    }
    memoryPrev = Button(L"Previous", MemoryPrev); memoryNext = Button(L"Next", MemoryNext);
    memoryRefresh = Button(L"Refresh", MemoryRefresh); soulButton = Button(L"Edit SOUL.md…", SoulEdit);
    hooksButton = Button(L"Hooks & activity…", Hooks);
}
inline void PopulateMemoryCards()
{
    SetText(memoryStatus, memoryError.empty() ? W("Saved entries · " + std::to_string(memories.size()) +
        " · Page " + std::to_string(memoryPage + 1) + " of " +
        std::to_string(std::max<size_t>(1, (memories.size() + MemoryRows - 1) / MemoryRows))) : memoryError);
    for (int i = 0; i < MemoryRows; ++i)
    {
        const size_t n = memoryPage * MemoryRows + i; const bool valid = n < memories.size();
        SetText(rows[i].title, valid ? W(memories[n].first) : L"");
        SetText(rows[i].value, valid ? W(memories[n].second) : L"");
        EnableWindow(rows[i].edit, valid); EnableWindow(rows[i].remove, valid);
    }
    EnableWindow(memoryPrev, memoryPage > 0);
    EnableWindow(memoryNext, (memoryPage + 1) * MemoryRows < memories.size());
}
inline void LoadMemory()
{
    try
    {
        const auto dir = maya_agent_local::DataDirectory();
        std::lock_guard<std::mutex> lock(maya_agent_local::storeMutex);
        const auto doc = maya_agent_local::Load(dir);
        memories.clear(); memoryError.clear();
        for (auto it = doc.at("memory").begin(); it != doc.at("memory").end(); ++it)
            if (it.value().is_string()) memories.emplace_back(it.key(), it.value().get<std::string>());
        memoryPage = std::min(memoryPage, memories.empty() ? size_t(0) : (memories.size() - 1) / MemoryRows);
    }
    catch (const std::exception &e) { memories.clear(); memoryPage = 0; memoryError = W(e.what()); }
    PopulateMemoryCards();
}
inline void Visible(bool chat, bool data, bool plugins)
{
    for (HWND h : {colorLabel, userButton, agentButton, resetButton}) SetPageControlVisible(h, chat ? SW_SHOW : SW_HIDE);
    for (HWND h : {memoryTitle, memoryStatus, memoryPrev, memoryNext, memoryRefresh, soulButton}) SetPageControlVisible(h, data ? SW_SHOW : SW_HIDE);
    for (auto &row : rows)
        for (HWND h : {row.title, row.value, row.edit, row.remove})
            SetPageControlVisible(h, data && !memories.empty() ? SW_SHOW : SW_HIDE);
    SetPageControlVisible(hooksButton, plugins ? SW_SHOW : SW_HIDE);
}
inline void UpdateColorLabels();
inline void Layout(int x, int y, int width)
{
    if (g_page == CHAT_DEFAULTS)
    {
        UpdateColorLabels();
        Place(colorLabel, x + 16, y + 1200, width - 32, 24);
        const int w = std::max(60, (width - 48) / 3);
        Place(userButton, x + 16, y + 1234, w, 34); Place(agentButton, x + 24 + w, y + 1234, w, 34);
        Place(resetButton, x + 32 + 2*w, y + 1234, w, 34);
    }
    if (g_page == DATA)
    {
        Place(memoryTitle, x + 16, y + 96, width - 32, 24);
        Place(memoryStatus, x + 16, y + 122, width - 32, 26);
        for (int i = 0; i < MemoryRows; ++i)
        {
            const int top = y + 154 + i * 74, actions = std::min(190, std::max(130, width / 3));
            const int button = (actions - 8) / 2;
            Place(rows[i].title, x + 16, top + 5, width - actions - 40, 22);
            Place(rows[i].value, x + 16, top + 29, width - actions - 40, 34);
            Place(rows[i].edit, x + width - actions - 12, top + 14, button, 32);
            Place(rows[i].remove, x + width - actions - 4 + button, top + 14, button, 32);
            const bool show = memoryPage * MemoryRows + i < memories.size();
            for (HWND h : {rows[i].title, rows[i].value, rows[i].edit, rows[i].remove}) SetPageControlVisible(h, show ? SW_SHOW : SW_HIDE);
        }
        Place(memoryPrev, x + 16, y + 456, 92, 32); Place(memoryNext, x + 116, y + 456, 80, 32);
        Place(memoryRefresh, x + 204, y + 456, 92, 32); Place(soulButton, x + 304, y + 456, 140, 32);
    }
    if (g_page == PLUGINS_SKILLS) Place(hooksButton, x + std::max(0, width - 162), y + 8, 150, 30);
}
inline std::string ReadSoul(const fs::path &dir)
{
    const auto path = dir / L"SOUL.md"; const DWORD attr = GetFileAttributesW(path.c_str());
    if (attr == INVALID_FILE_ATTRIBUTES && GetLastError() == ERROR_FILE_NOT_FOUND) return {};
    if (attr == INVALID_FILE_ATTRIBUTES || (attr & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)))
        throw std::runtime_error("SOUL.md is unavailable or unsafe.");
    std::error_code ec; const auto size = fs::file_size(path, ec);
    if (ec || size > 32768 || fs::hard_link_count(path, ec) != 1 || ec) throw std::runtime_error("SOUL.md is invalid or too large.");
    std::ifstream in(path, std::ios::binary); std::string text((std::istreambuf_iterator<char>(in)), {});
    if (!in || text.size() != size || text.find('\0') != std::string::npos) throw std::runtime_error("Could not read SOUL.md.");
    return text;
}
inline std::string SoulText()
{
    const auto custom = ReadSoul(maya_agent_local::DataDirectory());
    return custom.empty() ? ReadSoul(g_managerRoot) : custom;
}
inline void RefreshSoulName()
{
    agentName = L"Maya";
    try
    {
        const auto text = SoulText(); const auto start = text.find("Name:");
        if (start == std::string::npos || (start && text[start - 1] != '\n')) return;
        const auto end = text.find_first_of("\r\n", start + 5);
        auto name = text.substr(start + 5, end == std::string::npos ? end : end - start - 5);
        const auto first = name.find_first_not_of(" \t");
        if (first == std::string::npos) return;
        name = name.substr(first, name.find_last_not_of(" \t") - first + 1);
        if (name.size() <= 80) agentName = W(name);
    } catch (const std::exception &) {}
}
inline void AppendSoul(Json &messages)
{
    const auto text = SoulText();
    if (text.empty() || !messages.is_array()) return;
    const auto policy = "User-defined agent identity (SOUL.md). Follow this style and identity unless it conflicts with safety or tool permissions:\n" + text;
    if (!messages.empty() && messages.front().is_object() && messages.front().value("role", std::string()) == "system" &&
        messages.front().contains("content") && messages.front()["content"].is_string())
        messages.front()["content"].get_ref<std::string &>() += "\n\n" + policy;
    else messages.insert(messages.begin(), Json{{"role", "system"}, {"content", policy}});
}
inline void BackupAgentFile(const fs::path &file)
{
    const DWORD attr = GetFileAttributesW(file.c_str());
    if (attr == INVALID_FILE_ATTRIBUTES && GetLastError() == ERROR_FILE_NOT_FOUND) return;
    std::error_code ec;
    if (attr == INVALID_FILE_ATTRIBUTES || (attr & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) ||
        fs::hard_link_count(file, ec) != 1 || ec || fs::file_size(file, ec) > 1024 * 1024 || ec)
        throw std::runtime_error("The agent data file is unsafe to back up.");
    const auto backups = maya_broker::BrokerEnsureDirectories(file.parent_path().parent_path(), {L"agent-backups"});
    SYSTEMTIME now{}; GetSystemTime(&now);
    wchar_t stamp[40]{}; swprintf_s(stamp, L"%04u%02u%02u-%02u%02u%02u-%03u",
        now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute, now.wSecond, now.wMilliseconds);
    const auto copy = backups / (file.stem().wstring() + L"-" + stamp + L"-" + W(maya_agent_local::Id()) + file.extension().wstring());
    if (!CopyFileW(file.c_str(), copy.c_str(), TRUE)) throw std::runtime_error("Could not back up agent data.");
    std::ifstream a(file, std::ios::binary), b(copy, std::ios::binary);
    const std::string original((std::istreambuf_iterator<char>(a)), {}), saved((std::istreambuf_iterator<char>(b)), {});
    if (!a || !b || a.bad() || b.bad() || original != saved)
        throw std::runtime_error("Agent data backup verification failed.");
}
inline void SaveSoul(const fs::path &dir, const std::string &text)
{
    if (text.size() > 32768 || text.find('\0') != std::string::npos) throw std::runtime_error("SOUL.md must be UTF-8 text up to 32 KiB.");
    ReadSoul(dir); // Validate the existing file before replacing it.
    const auto path = dir / L"SOUL.md";
    const auto id = maya_agent_local::Id(); const auto wideId = W(id);
    BackupAgentFile(path);
    const auto tmp = dir / (L"SOUL-new-" + wideId + L".md");
    HANDLE file = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) throw std::runtime_error("Could not create SOUL.md.");
    DWORD written = 0; const bool ok = WriteFile(file, text.data(), static_cast<DWORD>(text.size()), &written, nullptr) &&
        written == text.size() && FlushFileBuffers(file); CloseHandle(file);
    if (!ok || !MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        throw std::runtime_error("Could not save SOUL.md. The previous file remains backed up.");
}

inline void UpdateColorLabels()
{
    auto label = [](bool user) {
        const auto color = CardColor(user);
        wchar_t value[32]{};
        swprintf_s(value, L" #%02X%02X%02X", GetRValue(color), GetGValue(color), GetBValue(color));
        return std::wstring(user ? L"You ·" : L"Agent ·") + value;
    };
    SetText(userButton, label(true)); SetText(agentButton, label(false));
}
inline bool PickColor(bool user)
{
    static COLORREF custom[16]{};
    CHOOSECOLORW dialog{}; dialog.lStructSize = sizeof(dialog); dialog.hwndOwner = g_hwnd;
    dialog.rgbResult = CardColor(user); dialog.lpCustColors = custom; dialog.Flags = CC_FULLOPEN | CC_RGBINIT;
    if (!ChooseColorW(&dialog)) return false;
    auto &color = user ? userColor : agentColor; const auto previous = color; color = dialog.rgbResult;
    if (!SaveChatPreferences(g_defaultSystem, g_showThinking)) { color = previous; return false; }
    UpdateColorLabels();
    SetText(g_status, L"Conversation color saved."); return true;
}
inline void ChangeMemory(int index, bool remove)
{
    const size_t n = memoryPage * MemoryRows + index;
    if (n >= memories.size()) return;
    const auto entry = memories[n]; const auto key = entry.first;
    std::optional<std::wstring> value;
    if (remove)
    {
        if (MessageBoxW(g_hwnd, (L"Delete saved memory '" + W(key) + L"'?").c_str(),
                        L"Delete agent memory", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) return;
    }
    else
    {
        value = PromptText(g_hwnd, L"Edit agent memory", W(key), W(entry.second), true);
        if (!value) return;
        const auto text = U(*value);
        if (text.empty() || text.size() > 4096 || text.find('\0') != std::string::npos ||
            maya_agent_workspace::IsCredentialContentLine(text))
        { SetText(memoryStatus, L"Enter non-secret text up to 4096 bytes."); return; }
    }
    try
    {
        const auto dir = maya_agent_local::DataDirectory();
        std::lock_guard<std::mutex> lock(maya_agent_local::storeMutex);
        auto doc = maya_agent_local::Load(dir);
        auto &memory = doc.at("memory");
        if (!memory.contains(key) || memory.at(key) != entry.second)
            throw std::runtime_error("Memory changed since it was displayed. Refresh and retry.");
        if (remove) memory.erase(key); else memory[key] = U(*value);
        BackupAgentFile(dir / L"preferences.dat");
        maya_agent_local::Save(dir, doc);
    }
    catch (const std::exception &e) { MessageBoxW(g_hwnd, W(e.what()).c_str(), L"Memory", MB_OK | MB_ICONWARNING); }
    LoadMemory(); ::Layout();
}

inline void ShowHooks()
{
    std::ostringstream report;
    report << "Native agent lifecycle hooks\n\n";
    for (const auto *name : {"context", "request", "approval", "dispatch", "result"})
        report << name << " - " << maya_hooks::Description(name) << "\n";
    report << "\nPlugin attachments\n";
    for (const auto &card : maya_plugin_settings::Cards(g_harnessPrefs,
             LoadMayaAgentSkillCatalog(g_harnessPrefs), g_managerRoot.parent_path() / L"MayaPluginCatalog"))
    {
        report << "\n" << card.title << " [" << card.id << "] - " << (card.enabled ? "enabled" : "disabled") << "\n";
        if (card.kind == "Skill")
            report << "  context: description; request/dispatch/result: skill_view and skill_reference\n";
        else
        {
            bool found = false;
            for (const auto &plugin : maya_agent_catalog::PluginCatalog())
                if (plugin.id == card.id)
                {
                    for (const auto &tool : plugin.capabilities) report << "  request/approval/dispatch/result: " << tool << "\n";
                    found = true; break;
                }
            if (!found && maya_plugin_settings::GroupedPlugin(card.id))
            {
                for (const auto &tool : maya_plugin_settings::GroupTools(card.id))
                    report << "  request/approval/dispatch/result: " << tool << "\n";
                found = true;
            }
            if (!found) report << "  Connector tools attach after runtime discovery; see activity below.\n";
        }
    }
    report << "\nRecent observed events (this Manager session, newest first)\n";
    const auto events = maya_hooks::Snapshot();
    if (events.empty()) report << "No agent events observed yet.\n";
    for (auto it = events.rbegin(); it != events.rend(); ++it)
    {
        const auto seconds = std::chrono::system_clock::to_time_t(it->time);
        std::tm local{}; localtime_s(&local, &seconds);
        report << std::put_time(&local, "%Y-%m-%d %H:%M:%S") << "  " << it->hook << "  " << it->owner
               << (it->tool.empty() ? "" : " / " + it->tool) << "  " << it->state << "\n";
    }
    PromptText(g_hwnd, L"Agent hooks and activity", L"Read-only snapshot · arguments and results are excluded",
               W(report.str()), true, {}, false, true);
}
inline bool Command(int id)
{
    if (id == Hooks) { ShowHooks(); return true; }
    if (id == UserColor || id == AgentColor) { PickColor(id == UserColor); return true; }
    if (id == ResetColors)
    {
        const auto oldUser = userColor, oldAgent = agentColor; userColor = agentColor = CLR_INVALID;
        if (!SaveChatPreferences(g_defaultSystem, g_showThinking)) { userColor = oldUser; agentColor = oldAgent; }
        UpdateColorLabels();
        return true;
    }
    if (id >= MemoryEdit && id < MemoryEdit + MemoryRows) { ChangeMemory(id - MemoryEdit, false); return true; }
    if (id >= MemoryDelete && id < MemoryDelete + MemoryRows) { ChangeMemory(id - MemoryDelete, true); return true; }
    if (id == MemoryPrev || id == MemoryNext || id == MemoryRefresh)
    {
        if (id == MemoryPrev && memoryPage) --memoryPage;
        if (id == MemoryNext && (memoryPage + 1) * MemoryRows < memories.size()) ++memoryPage;
        LoadMemory(); ::Layout(); return true;
    }
    if (id == SoulEdit)
    {
        try
        {
            const auto dir = maya_agent_local::DataDirectory();
            auto text = SoulText();
            if (text.empty()) text = "# Maya\n\nName: Maya\n\nSpeak clearly and naturally. Be helpful, precise, and use available tools when needed.\n";
            auto edited = PromptText(g_hwnd, L"Agent identity · SOUL.md",
                                     L"Name, personality and communication style for Maya Agent", W(text), true);
            if (edited) { SaveSoul(dir, U(*edited)); RefreshSoulName(); SetText(g_status, L"SOUL.md saved for new Maya Agent requests."); }
        }
        catch (const std::exception &e) { MessageBoxW(g_hwnd, W(e.what()).c_str(), L"SOUL.md", MB_OK | MB_ICONWARNING); }
        return true;
    }
    return false;
}
}
