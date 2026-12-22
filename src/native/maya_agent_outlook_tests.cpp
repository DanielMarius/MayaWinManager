#include "maya_agent_outlook.h"
#include <cassert>
#include <iostream>

namespace {
enum class Node { app, session, inbox, calendar, mailItems, calendarItems, mail, appointment, recipients, other };
struct State {
    bool resolved = true, outsideInbox = false, sortedCalendar = false, recurring = false;
    bool sent = false, saved = false, calendarSaved = false, filtered = false;
    int next = 0;
    std::wstring subject, to, body;
};
const wchar_t *names[] = {L"Session", L"CreateItem", L"GetItemFromID", L"GetDefaultFolder",
    L"Items", L"Sort", L"Count", L"Item", L"Class", L"EntryID", L"Parent", L"Subject",
    L"SenderName", L"ReceivedTime", L"Body", L"To", L"Recipients", L"ResolveAll", L"Send",
    L"Save", L"Start", L"End", L"IncludeRecurrences", L"Find", L"FindNext"};
struct Fake final : IDispatch {
    ULONG refs = 1;
    Node node;
    State &s;
    Fake(Node n, State &state) : node(n), s(state) {}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void **out) override {
        if (!out) return E_POINTER;
        *out = nullptr;
        if (id == IID_IUnknown || id == IID_IDispatch) { *out = static_cast<IDispatch *>(this); AddRef(); return S_OK; }
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++refs; }
    ULONG STDMETHODCALLTYPE Release() override { const auto n = --refs; if (!n) delete this; return n; }
    HRESULT STDMETHODCALLTYPE GetTypeInfoCount(UINT *n) override { if (n) *n = 0; return S_OK; }
    HRESULT STDMETHODCALLTYPE GetTypeInfo(UINT, LCID, ITypeInfo **) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetIDsOfNames(REFIID, LPOLESTR *name, UINT count, LCID, DISPID *id) override {
        if (count != 1) return E_INVALIDARG;
        for (size_t i = 0; i < std::size(names); ++i)
            if (wcscmp(*name, names[i]) == 0) { *id = static_cast<DISPID>(i + 1); return S_OK; }
        return DISP_E_UNKNOWNNAME;
    }
    HRESULT STDMETHODCALLTYPE Invoke(DISPID id, REFIID, LCID, WORD flags, DISPPARAMS *p,
                                     VARIANT *out, EXCEPINFO *, UINT *) override {
        if (id < 1 || static_cast<size_t>(id) > std::size(names)) return DISP_E_MEMBERNOTFOUND;
        VariantInit(out);
        const std::wstring key = names[id - 1];
        const auto obj = [&](Node n) { out->vt = VT_DISPATCH; out->pdispVal = new Fake(n, s); return S_OK; };
        const auto str = [&](const wchar_t *v) { out->vt = VT_BSTR; out->bstrVal = SysAllocString(v); return S_OK; };
        const auto num = [&](LONG v) { out->vt = VT_I4; out->lVal = v; return S_OK; };
        const auto boolean = [&](bool v) { out->vt = VT_BOOL; out->boolVal = v ? VARIANT_TRUE : VARIANT_FALSE; return S_OK; };
        const auto date = [&]() { SYSTEMTIME t{}; t.wYear = 2030; t.wMonth = 1; t.wDay = 2;
            out->vt = VT_DATE; return SystemTimeToVariantTime(&t, &out->date) ? S_OK : E_FAIL; };
        if (flags == DISPATCH_PROPERTYPUT) {
            if (p->cArgs != 1 || p->cNamedArgs != 1 || p->rgdispidNamedArgs[0] != DISPID_PROPERTYPUT) return E_INVALIDARG;
            const auto &v = p->rgvarg[0];
            if (node == Node::calendarItems && key == L"IncludeRecurrences" && v.vt == VT_BOOL) {
                if (!s.sortedCalendar) return E_FAIL;
                s.recurring = v.boolVal == VARIANT_TRUE; return S_OK;
            }
            if (node == Node::mail || node == Node::appointment) {
                if (key == L"Start" || key == L"End") return v.vt == VT_DATE ? S_OK : E_FAIL;
                if (v.vt != VT_BSTR) return E_FAIL;
                const std::wstring value(v.bstrVal, SysStringLen(v.bstrVal));
                if (key == L"Subject") s.subject = value;
                else if (key == L"To") s.to = value;
                else if (key == L"Body") s.body = value;
                else return DISP_E_MEMBERNOTFOUND;
                return S_OK;
            }
            return DISP_E_MEMBERNOTFOUND;
        }
        if (node == Node::app && key == L"Session" && flags == DISPATCH_PROPERTYGET) return obj(Node::session);
        if (node == Node::app && key == L"CreateItem" && flags == DISPATCH_METHOD && p->cArgs == 1 &&
            p->rgvarg[0].vt == VT_I4) return obj(p->rgvarg[0].lVal == 0 ? Node::mail : Node::appointment);
        if (node == Node::session && key == L"GetDefaultFolder" && flags == DISPATCH_METHOD &&
            p->cArgs == 1 && p->rgvarg[0].vt == VT_I4) return obj(p->rgvarg[0].lVal == 6 ? Node::inbox : Node::calendar);
        if (node == Node::session && key == L"GetItemFromID" && flags == DISPATCH_METHOD &&
            p->cArgs == 1 && p->rgvarg[0].vt == VT_BSTR) return obj(Node::mail);
        if ((node == Node::inbox || node == Node::calendar) && key == L"Items" && flags == DISPATCH_PROPERTYGET)
            return obj(node == Node::inbox ? Node::mailItems : Node::calendarItems);
        if ((node == Node::mailItems || node == Node::calendarItems) && key == L"Sort" && flags == DISPATCH_METHOD) {
            if (p->cArgs != 2 || p->rgvarg[0].vt != VT_BOOL || p->rgvarg[1].vt != VT_BSTR) return E_INVALIDARG;
            if (node == Node::calendarItems) s.sortedCalendar = p->rgvarg[0].boolVal == VARIANT_FALSE &&
                std::wstring(p->rgvarg[1].bstrVal) == L"[Start]";
            return S_OK;
        }
        if (node == Node::mailItems && key == L"Count" && flags == DISPATCH_PROPERTYGET) return num(1);
        if (node == Node::mailItems && key == L"Item" && flags == DISPATCH_METHOD &&
            p->cArgs == 1 && p->rgvarg[0].vt == VT_I4 && p->rgvarg[0].lVal == 1) return obj(Node::mail);
        if (node == Node::calendarItems && key == L"Find" && flags == DISPATCH_METHOD &&
            p->cArgs == 1 && p->rgvarg[0].vt == VT_BSTR && s.recurring) {
            s.filtered = std::wstring(p->rgvarg[0].bstrVal).find(L"[Start] >=") == 0;
            s.next = 1; return obj(Node::appointment);
        }
        if (node == Node::calendarItems && key == L"FindNext" && flags == DISPATCH_METHOD) { ++s.next; return S_OK; }
        if ((node == Node::inbox || node == Node::other) && key == L"EntryID" && flags == DISPATCH_PROPERTYGET)
            return str(node == Node::inbox ? L"inbox" : L"other");
        if (node == Node::mail && flags == DISPATCH_PROPERTYGET) {
            if (key == L"Class") return num(43);
            if (key == L"EntryID") return str(L"message-id");
            if (key == L"Parent") return obj(s.outsideInbox ? Node::other : Node::inbox);
            if (key == L"SenderName") return str(L"Sender");
            if (key == L"ReceivedTime") return date();
            if (key == L"Subject") return str(L"Subject");
            if (key == L"Body") return str(L"Body");
            if (key == L"Recipients") return obj(Node::recipients);
        }
        if (node == Node::appointment && flags == DISPATCH_PROPERTYGET) {
            if (key == L"Subject") return str(L"Meeting");
            if (key == L"Start" || key == L"End") return date();
        }
        if (node == Node::recipients && key == L"ResolveAll" && flags == DISPATCH_METHOD) return boolean(s.resolved);
        if (node == Node::mail && key == L"Send" && flags == DISPATCH_METHOD) { s.sent = true; return S_OK; }
        if ((node == Node::mail || node == Node::appointment) && key == L"Save" && flags == DISPATCH_METHOD) {
            if (node == Node::mail) s.saved = true; else s.calendarSaved = true;
            return S_OK;
        }
        return DISP_E_MEMBERNOTFOUND;
    }
};
}

int main() {
    using namespace maya_agent_outlook;
    State state;
    Dispatch app(new Fake(Node::app, state));
    auto listed = Run(app.p, "outlook_mail_list", Json{{"limit", 1}});
    assert(listed["items"].size() == 1 && listed["items"][0]["entry_id"] == "message-id");
    auto read = Run(app.p, "outlook_mail_read", Json{{"entry_id", "message-id"}});
    assert(read["body"] == "Body");
    state.outsideInbox = true;
    try { (void)Run(app.p, "outlook_mail_read", Json{{"entry_id", "other"}}); assert(false); }
    catch (const std::runtime_error &) {}
    const Json mail{{"to", "test@example.com"}, {"subject", "Test"}, {"body", "Hello"}};
    (void)Run(app.p, "outlook_mail_draft", mail);
    assert(state.saved && !state.sent && state.to == L"test@example.com");
    state.resolved = false;
    try { (void)Run(app.p, "outlook_mail_send", mail); assert(false); }
    catch (const std::runtime_error &) {}
    assert(!state.sent);
    state.resolved = true;
    (void)Run(app.p, "outlook_mail_send", mail);
    assert(state.sent);
    auto meetings = Run(app.p, "outlook_calendar_list", Json{{"limit", 2}});
    assert(state.sortedCalendar && state.recurring && state.filtered && state.next == 2);
    assert(meetings["items"].size() == 1 && meetings["items"][0]["subject"] == "Meeting");
    (void)Run(app.p, "outlook_calendar_create", Json{{"subject", "Test"},
        {"start", "2030-01-02T10:00"}, {"end", "2030-01-02T11:00"}});
    assert(state.calendarSaved);
    std::cout << "Outlook automation fixture passed.\n";
}
