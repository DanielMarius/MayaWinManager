#pragma once

#include "harness_mux_events.h"
#include <commctrl.h>
#include <windows.h>
#include <algorithm>
#include <limits>
#include <optional>
#include <string>
#include <vector>

namespace maya_harness_questions
{
constexpr int HeaderId = 1, QuestionId = 2, DetailId = 3, ChoiceHintId = 4,
              ChoicesId = 5, CustomLabelId = 6, CustomEditId = 7, StatusId = 8,
              ContinueId = 9, SkipId = 10, CancelId = 11;

struct PromptState
{
    HWND window{}, choices{}, custom{}, status{};
    HINSTANCE instance{};
    HFONT font{};
    HBRUSH background{}, surface{}, field{};
    COLORREF backgroundColor{}, surfaceColor{}, fieldColor{}, textColor{}, mutedColor{};
    std::wstring header, question, detail;
    std::string questionId;
    std::vector<std::string> labels;
    std::vector<std::wstring> displayChoices;
    bool multiSelect = false, hasChoices = false, accepted = false, skipped = false, cancelled = false;
    Json answer = Json::object();
};

inline std::wstring Wide(const std::string &text)
{
    if (text.empty()) return {};
    if (text.size() > static_cast<std::size_t>((std::numeric_limits<int>::max)()))
        throw std::invalid_argument("Maya Agent question text is too large.");
    const int size = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(),
                                         static_cast<int>(text.size()), nullptr, 0);
    if (size <= 0) throw std::invalid_argument("Maya Agent question text is not valid UTF-8.");
    std::wstring result(static_cast<std::size_t>(size), L'\0');
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), static_cast<int>(text.size()),
                            result.data(), size) != size)
        throw std::invalid_argument("Maya Agent question text could not be decoded.");
    return result;
}

inline std::string Utf8(const std::wstring &text)
{
    if (text.empty()) return {};
    if (text.size() > static_cast<std::size_t>((std::numeric_limits<int>::max)()))
        throw std::invalid_argument("Maya Agent answer text is too large.");
    const int size = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text.data(),
                                         static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
    if (size <= 0) throw std::invalid_argument("Maya Agent answer text could not be encoded.");
    std::string result(static_cast<std::size_t>(size), '\0');
    if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text.data(), static_cast<int>(text.size()),
                            result.data(), size, nullptr, nullptr) != size)
        throw std::invalid_argument("Maya Agent answer text could not be encoded.");
    return result;
}

inline HWND AddControl(HWND parent, HINSTANCE instance, const wchar_t *klass, const std::wstring &text,
                       DWORD style, int x, int y, int width, int height, int id)
{
    return CreateWindowExW(0, klass, text.c_str(), WS_CHILD | WS_VISIBLE | style,
                           x, y, width, height, parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                           instance, nullptr);
}

inline void ApplyFont(HWND control, HFONT font)
{
    if (control && font) SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
}

inline void CollectAnswer(PromptState &state)
{
    Json selected = Json::array();
    if (state.choices && state.hasChoices)
    {
        if (state.multiSelect)
        {
            const LRESULT count = SendMessageW(state.choices, LB_GETSELCOUNT, 0, 0);
            if (count > 0 && count <= static_cast<LRESULT>(state.labels.size()))
            {
                std::vector<int> indices(static_cast<std::size_t>(count));
                const LRESULT copied = SendMessageW(state.choices, LB_GETSELITEMS,
                    static_cast<WPARAM>(indices.size()), reinterpret_cast<LPARAM>(indices.data()));
                for (LRESULT i = 0; i < copied; ++i)
                    if (indices[static_cast<std::size_t>(i)] >= 0 &&
                        static_cast<std::size_t>(indices[static_cast<std::size_t>(i)]) < state.labels.size())
                        selected.push_back(state.labels[static_cast<std::size_t>(indices[static_cast<std::size_t>(i)])]);
            }
        }
        else
        {
            const LRESULT index = SendMessageW(state.choices, LB_GETCURSEL, 0, 0);
            if (index >= 0 && static_cast<std::size_t>(index) < state.labels.size())
                selected.push_back(state.labels[static_cast<std::size_t>(index)]);
        }
    }

    std::wstring custom;
    if (state.custom)
    {
        const int length = GetWindowTextLengthW(state.custom);
        if (length > 0 && length <= 2048)
        {
            custom.resize(static_cast<std::size_t>(length) + 1);
            GetWindowTextW(state.custom, custom.data(), length + 1);
            custom.resize(static_cast<std::size_t>(length));
        }
    }
    const auto customText = Utf8(custom);
    if (!customText.empty() && !state.multiSelect) selected = Json::array();

    state.answer = Json{{"id", state.questionId}, {"selected", std::move(selected)}};
    if (!customText.empty()) state.answer["custom"] = customText;
}

inline LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    auto *state = reinterpret_cast<PromptState *>(GetWindowLongPtrW(window, GWLP_USERDATA));
    if (message == WM_NCCREATE)
    {
        state = reinterpret_cast<PromptState *>(reinterpret_cast<CREATESTRUCTW *>(lParam)->lpCreateParams);
        state->window = window;
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(state));
    }
    if (!state) return DefWindowProcW(window, message, wParam, lParam);

    if (message == WM_ERASEBKGND)
    {
        RECT area{};
        GetClientRect(window, &area);
        FillRect(reinterpret_cast<HDC>(wParam), &area, state->background);
        return 1;
    }
    if (message == WM_CTLCOLORSTATIC || message == WM_CTLCOLOREDIT ||
        message == WM_CTLCOLORLISTBOX || message == WM_CTLCOLORBTN)
    {
        const HWND control = reinterpret_cast<HWND>(lParam);
        HDC dc = reinterpret_cast<HDC>(wParam);
        const bool input = control == state->custom || control == state->choices;
        SetTextColor(dc, control == state->status ? state->mutedColor : state->textColor);
        SetBkColor(dc, input ? state->fieldColor : state->surfaceColor);
        return reinterpret_cast<LRESULT>(input ? state->field : state->surface);
    }
    if (message == WM_CREATE)
    {
        const int width = 620;
        const int questionHeight = state->question.size() > 180 ? 76 : 58;
        const int detailY = 62 + questionHeight;
        const int detailHeight = state->detail.empty() ? 0 : (state->detail.size() > 150 ? 52 : 38);
        const int hintY = detailY + detailHeight + 10;
        const int choicesY = hintY + 24;
        const int choicesHeight = state->hasChoices ? 174 : 0;
        const int customLabelY = choicesY + choicesHeight + 12;
        const int editY = customLabelY + 21;

        HWND header = AddControl(window, state->instance, L"STATIC", state->header,
                                 SS_LEFT | SS_NOPREFIX, 20, 16, width, 28, HeaderId);
        HWND question = AddControl(window, state->instance, L"EDIT", state->question,
            ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL | WS_BORDER,
            20, 46, width, questionHeight, QuestionId);
        HWND detail = nullptr;
        if (!state->detail.empty())
            detail = AddControl(window, state->instance, L"EDIT", state->detail,
                ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL | WS_BORDER,
                20, detailY, width, detailHeight, DetailId);
        HWND hint = AddControl(window, state->instance, L"STATIC",
            state->multiSelect ? L"Choose any that apply; selecting nothing skips this question." :
                                 L"Choose one answer, type a custom answer, or skip this question.",
            SS_LEFT | SS_NOPREFIX, 20, hintY, width, 22, ChoiceHintId);
        if (state->hasChoices)
        {
            const DWORD selectionStyle = state->multiSelect ? LBS_EXTENDEDSEL : 0;
            state->choices = AddControl(window, state->instance, L"LISTBOX", L"",
                WS_VSCROLL | WS_HSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT | selectionStyle,
                20, choicesY, width, choicesHeight, ChoicesId);
            SendMessageW(state->choices, LB_SETSEL, FALSE, -1);
            for (std::size_t i = 0; i < state->displayChoices.size(); ++i)
                SendMessageW(state->choices, LB_ADDSTRING, 0,
                    reinterpret_cast<LPARAM>(state->displayChoices[i].c_str()));
            SendMessageW(state->choices, LB_SETHORIZONTALEXTENT, 1200, 0);
        }
        HWND customLabel = AddControl(window, state->instance, L"STATIC", L"Custom answer (optional)",
                                      SS_LEFT | SS_NOPREFIX, 20, customLabelY, width, 20, CustomLabelId);
        state->custom = AddControl(window, state->instance, L"EDIT", L"",
            WS_BORDER | ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL,
            20, editY, width, 54, CustomEditId);
        SendMessageW(state->custom, EM_SETLIMITTEXT, 2048, 0);
        state->status = AddControl(window, state->instance, L"STATIC", L"",
                                   SS_LEFT | SS_NOPREFIX, 20, 476, width, 22, StatusId);
        HWND skip = AddControl(window, state->instance, L"BUTTON", L"Skip",
            WS_TABSTOP | BS_PUSHBUTTON, 326, 508, 90, 32, SkipId);
        HWND cancel = AddControl(window, state->instance, L"BUTTON", L"Cancel request",
            WS_TABSTOP | BS_PUSHBUTTON, 422, 508, 112, 32, CancelId);
        HWND proceed = AddControl(window, state->instance, L"BUTTON", L"Continue",
            WS_TABSTOP | BS_DEFPUSHBUTTON, 540, 508, 100, 32, ContinueId);

        for (HWND control : {header, question, detail, hint, state->choices, customLabel,
                             state->custom, state->status, skip, cancel, proceed})
            ApplyFont(control, state->font);
        SetFocus(state->hasChoices ? state->choices : state->custom);
        return 0;
    }
    if (message == WM_COMMAND)
    {
        const int id = LOWORD(wParam);
        if (id == ContinueId || id == SkipId || id == CancelId)
        {
            if (id == CancelId)
                state->cancelled = true;
            else
            {
                state->skipped = id == SkipId;
                state->accepted = true;
                if (!state->skipped) CollectAnswer(*state);
                else state->answer = Json{{"id", ""}, {"selected", Json::array()}};
            }
            DestroyWindow(window);
            return 0;
        }
        if (id == ChoicesId && HIWORD(wParam) == LBN_SELCHANGE && state->status)
        {
            SetWindowTextW(state->status, state->multiSelect
                ? L"Use Ctrl or Shift to select more than one choice." : L"");
            return 0;
        }
    }
    if (message == WM_CLOSE)
    {
        state->cancelled = true;
        DestroyWindow(window);
        return 0;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

inline bool ShowPrompt(HWND owner, HINSTANCE instance, PromptState &state)
{
    static constexpr wchar_t ClassName[] = L"MayaHarnessUserQuestionPrompt";
    static bool registered = false;
    if (!registered)
    {
        WNDCLASSW cls{};
        cls.lpfnWndProc = WindowProc;
        cls.hInstance = instance;
        cls.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        cls.hbrBackground = state.background;
        cls.lpszClassName = ClassName;
        if (!RegisterClassW(&cls) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return false;
        registered = true;
    }

    constexpr int width = 680, height = 585;
    RECT work{};
    HMONITOR monitor = MonitorFromWindow(owner, MONITOR_DEFAULTTONEAREST);
    MONITORINFO info{sizeof(info)};
    if (monitor && GetMonitorInfoW(monitor, &info)) work = info.rcWork;
    else SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    RECT parent{};
    if (!GetWindowRect(owner, &parent)) parent = work;
    int x = (parent.left + parent.right - width) / 2;
    int y = (parent.top + parent.bottom - height) / 2;
    x = std::clamp(x, static_cast<int>(work.left),
                   static_cast<int>((std::max)(work.left, work.right - width)));
    y = std::clamp(y, static_cast<int>(work.top),
                   static_cast<int>((std::max)(work.top, work.bottom - height)));

    HWND window = CreateWindowExW(WS_EX_DLGMODALFRAME | WS_EX_CONTROLPARENT,
        ClassName, L"Maya Agent question", WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN,
        x, y, width, height, owner, nullptr, instance, &state);
    if (!window) return false;
    EnableWindow(owner, FALSE);
    ShowWindow(window, SW_SHOW);
    UpdateWindow(window);
    SetForegroundWindow(window);
    SetFocus(state.hasChoices ? state.choices : state.custom);

    MSG message{};
    while (IsWindow(window))
    {
        const int result = GetMessageW(&message, nullptr, 0, 0);
        if (result <= 0)
        {
            state.cancelled = true;
            DestroyWindow(window);
            break;
        }
        if (!IsDialogMessageW(window, &message))
        {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }
    EnableWindow(owner, TRUE);
    SetActiveWindow(owner);
    return state.accepted;
}

inline std::optional<Json> Prompt(HWND owner, HINSTANCE instance, const Json &request,
                                  HFONT font, HBRUSH background, HBRUSH surface, HBRUSH field,
                                  COLORREF backgroundColor, COLORREF surfaceColor, COLORREF fieldColor,
                                  COLORREF textColor, COLORREF mutedColor)
{
    ValidateHarnessUserQuestionsRequest(request);
    Json answers = Json::array();
    const auto total = request["questions"].size();
    for (std::size_t index = 0; index < total; ++index)
    {
        const auto &question = request["questions"][index];
        PromptState state;
        state.instance = instance;
        state.font = font;
        state.background = background;
        state.surface = surface;
        state.field = field;
        state.backgroundColor = backgroundColor;
        state.surfaceColor = surfaceColor;
        state.fieldColor = fieldColor;
        state.textColor = textColor;
        state.mutedColor = mutedColor;
        state.questionId = question["id"].get<std::string>();
        state.multiSelect = question.value("multiSelect", false);
        state.header = L"Question " + std::to_wstring(index + 1) + L" of " + std::to_wstring(total);
        if (question.contains("header"))
        {
            const auto group = Wide(question["header"].get<std::string>());
            if (!group.empty()) state.header += L" · " + group;
        }
        state.question = Wide(question["question"].get<std::string>());
        if (question.contains("detail")) state.detail = Wide(question["detail"].get<std::string>());
        if (question.contains("options") && question["options"].is_array())
        {
            for (const auto &option : question["options"])
            {
                const auto label = option["label"].get<std::string>();
                state.labels.push_back(HarnessQuestionSubmittedOptionLabel(question, label));
                std::wstring display = Wide(label);
                if (option.contains("description"))
                {
                    const auto description = Wide(option["description"].get<std::string>());
                    if (!description.empty()) display += L"  —  " + description;
                }
                state.displayChoices.push_back(std::move(display));
            }
        }
        state.hasChoices = !state.displayChoices.empty();
        if (!ShowPrompt(owner, instance, state)) return std::nullopt;
        if (state.skipped)
            answers.push_back(Json{{"id", question["id"]}, {"selected", Json::array()}});
        else
        {
            answers.push_back(std::move(state.answer));
        }
    }
    Json result{{"answers", std::move(answers)}};
    ValidateHarnessUserQuestionsAnswer(request, result);
    return result;
}
}
