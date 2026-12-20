#pragma once

#include <winsock2.h>
#include <windows.h>
#include <commctrl.h>
#include <functional>
#include <string>
#include "http.h"

namespace maya_mobile
{
// Used only on the Manager UI thread. A ticket identifies one verified tool call.
struct ApprovalTicket
{
    std::string chat, call, nonce, tool, arguments, reason;
    HWND dialog = nullptr;
    bool decided = false;
    std::function<bool()> current;

    bool Matches(const std::string &chatId, const std::string &token) const
    {
        return dialog && !decided && !nonce.empty() && chatId == chat && token == nonce && current && current();
    }
    Json Review(const std::string &chatId) const
    {
        if (!Matches(chatId, nonce)) return {{"error", "No tool request is awaiting review."}};
        return {{"nonce", nonce}, {"tool", tool}, {"arguments", arguments}, {"reason", reason}};
    }
    bool Decide(const Json &input)
    {
        if (!input.is_object() || !input.contains("id") || !input["id"].is_string() ||
            !input.contains("nonce") || !input["nonce"].is_string() ||
            !input.contains("allow") || !input["allow"].is_boolean()) return false;
        const auto id = input["id"].get<std::string>(), token = input["nonce"].get<std::string>();
        if (id.size() > 512 || token.size() > 64 || !Matches(id, token)) return false;
        decided = true;
        // The dialog returns the same choice through the normal approval path.
        SendMessageW(dialog, TDM_CLICK_BUTTON, input["allow"].get<bool>() ? IDYES : IDNO, 0);
        return true;
    }
    static HRESULT CALLBACK Callback(HWND hwnd, UINT notification, WPARAM, LPARAM, LONG_PTR data)
    {
        auto &ticket = *reinterpret_cast<ApprovalTicket *>(data);
        if (notification == TDN_CREATED) ticket.dialog = hwnd;
        if (notification == TDN_TIMER && ticket.current && !ticket.current())
            PostMessageW(hwnd, TDM_CLICK_BUTTON, IDNO, 0);
        if (notification == TDN_DESTROYED) ticket.dialog = nullptr;
        return S_OK;
    }
    bool Ask(HWND owner, const std::wstring &title, const std::wstring &summary, const std::wstring &details)
    {
        TASKDIALOGCONFIG config{};
        config.cbSize = sizeof(config);
        config.hwndParent = owner;
        config.dwFlags = TDF_ALLOW_DIALOG_CANCELLATION | TDF_EXPANDED_BY_DEFAULT | TDF_CALLBACK_TIMER |
                         TDF_POSITION_RELATIVE_TO_WINDOW;
        config.dwCommonButtons = TDCBF_YES_BUTTON | TDCBF_NO_BUTTON;
        config.nDefaultButton = IDNO;
        config.pszWindowTitle = title.c_str();
        config.pszMainInstruction = L"Allow this tool call once?";
        config.pszContent = summary.c_str();
        config.pszExpandedInformation = details.c_str();
        config.pszMainIcon = TD_WARNING_ICON;
        config.pfCallback = Callback;
        config.lpCallbackData = reinterpret_cast<LONG_PTR>(this);
        int button = IDNO;
        const HRESULT result = TaskDialogIndirect(&config, &button, nullptr, nullptr);
        dialog = nullptr;
        return SUCCEEDED(result) && button == IDYES && current && current();
    }
};
}
