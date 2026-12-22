#pragma once

#include "http.h"
#include <oleauto.h>
#include <algorithm>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>

// Classic Outlook only. Connect to an existing instance without starting Outlook.
namespace maya_agent_outlook
{
inline bool IsTool(const std::string &name)
{
    return name == "outlook_mail_list" || name == "outlook_mail_read" ||
           name == "outlook_mail_draft" || name == "outlook_mail_send" ||
           name == "outlook_calendar_list" || name == "outlook_calendar_create";
}

inline Json ToolSchemas()
{
    Json tools = Json::array();
    const Json shortText{{"type", "string"}, {"minLength", 1}, {"maxLength", 256}};
    const Json body{{"type", "string"}, {"minLength", 1}, {"maxLength", 16000}};
    const Json limit{{"type", "integer"}, {"minimum", 1}, {"maximum", 25}};
    const auto add = [&](const char *name, const char *description, Json properties, Json required) {
        tools.push_back(Json{{"type", "function"}, {"function", {
            {"name", name}, {"description", description},
            {"parameters", {{"type", "object"}, {"properties", properties},
                            {"required", required}, {"additionalProperties", false}}}}}});
    };
    add("outlook_mail_list", "List recent inbox messages in the already-running classic Outlook for Windows. Returns IDs, senders and subjects. Requires approval.",
        Json{{"limit", limit}}, Json::array());
    add("outlook_mail_read", "Read one classic Outlook mail message by the exact entry_id returned by outlook_mail_list. Requires approval.",
        Json{{"entry_id", {{ "type", "string"}, {"minLength", 1}, {"maxLength", 2048}}}}, Json::array({"entry_id"}));
    const Json mail{{"to", shortText}, {"subject", shortText}, {"body", body}};
    add("outlook_mail_draft", "Save an email draft in the already-running classic Outlook. Supply recipient addresses separated by semicolons. Requires approval.",
        mail, Json::array({"to", "subject", "body"}));
    add("outlook_mail_send", "Send an email through the already-running classic Outlook. Supply recipient addresses separated by semicolons. Requires approval; never retry automatically.",
        mail, Json::array({"to", "subject", "body"}));
    add("outlook_calendar_list", "List upcoming appointments from the already-running classic Outlook calendar. Requires approval.",
        Json{{"limit", limit}}, Json::array());
    add("outlook_calendar_create", "Create a classic Outlook appointment. Use local time as YYYY-MM-DDTHH:MM for start and end. Requires approval.",
        Json{{"subject", shortText}, {"start", shortText}, {"end", shortText}, {"body", body}},
        Json::array({"subject", "start", "end"}));
    return tools;
}

inline bool LocalDate(const std::string &text, DATE &date)
{
    if (text.size() != 16 || text[4] != '-' || text[7] != '-' || text[10] != 'T' || text[13] != ':') return false;
    for (size_t i = 0; i < text.size(); ++i)
        if (i != 4 && i != 7 && i != 10 && i != 13 && (text[i] < '0' || text[i] > '9')) return false;
    SYSTEMTIME st{};
    st.wYear = static_cast<WORD>(std::stoi(text.substr(0, 4)));
    st.wMonth = static_cast<WORD>(std::stoi(text.substr(5, 2)));
    st.wDay = static_cast<WORD>(std::stoi(text.substr(8, 2)));
    st.wHour = static_cast<WORD>(std::stoi(text.substr(11, 2)));
    st.wMinute = static_cast<WORD>(std::stoi(text.substr(14, 2)));
    if (st.wYear < 1900 || st.wYear > 2100 || st.wHour > 23 || st.wMinute > 59 ||
        !SystemTimeToVariantTime(&st, &date)) return false;
    SYSTEMTIME roundtrip{};
    return VariantTimeToSystemTime(date, &roundtrip) && roundtrip.wYear == st.wYear &&
        roundtrip.wMonth == st.wMonth && roundtrip.wDay == st.wDay &&
        roundtrip.wHour == st.wHour && roundtrip.wMinute == st.wMinute;
}

inline bool ArgumentsValid(const std::string &name, const Json &args, std::string *failure = nullptr)
{
    const auto fail = [&]() { if (failure) *failure = "Invalid Outlook arguments. Check the tool schema and local dates."; return false; };
    if (!IsTool(name) || !args.is_object()) return fail();
    Json spec;
    for (const auto &s : ToolSchemas())
        if (s["function"]["name"] == name) { spec = s["function"]["parameters"]; break; }
    if (!spec.is_object()) return fail();
    for (const auto &key : spec["required"]) if (!args.contains(key.get<std::string>())) return fail();
    for (auto it = args.begin(); it != args.end(); ++it) {
        if (!spec["properties"].contains(it.key())) return fail();
        const auto &property = spec["properties"].at(it.key());
        if (property["type"] == "integer") {
            if (!it.value().is_number_integer() || it.value() < 1 || it.value() > 25) return fail();
        } else {
            if (!it.value().is_string()) return fail();
            const auto &s = it.value().get_ref<const std::string &>();
            if (s.empty() || s.size() > property.at("maxLength").get<size_t>() || s.find('\0') != std::string::npos) return fail();
            if (it.key() != "body" && s.find_first_of("\r\n") != std::string::npos) return fail();
        }
    }
    if (name == "outlook_calendar_create") {
        DATE start{}, end{};
        if (!LocalDate(args.at("start").get<std::string>(), start) ||
            !LocalDate(args.at("end").get<std::string>(), end) || end <= start) return fail();
    }
    return true;
}

struct Apartment
{
    Apartment() {
        if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED)))
            throw std::runtime_error("Could not initialize Outlook automation.");
    }
    ~Apartment() { CoUninitialize(); }
};

struct Dispatch
{
    IDispatch *p = nullptr;
    Dispatch() = default;
    explicit Dispatch(IDispatch *value) : p(value) {}
    Dispatch(const Dispatch &) = delete;
    Dispatch &operator=(const Dispatch &) = delete;
    Dispatch(Dispatch &&other) noexcept : p(other.p) { other.p = nullptr; }
    ~Dispatch() { if (p) p->Release(); }
};

struct Value
{
    VARIANT v;
    Value() { VariantInit(&v); }
    explicit Value(const std::wstring &s) {
        VariantInit(&v); v.vt = VT_BSTR; v.bstrVal = SysAllocStringLen(s.data(), static_cast<UINT>(s.size()));
        if (!v.bstrVal && !s.empty()) throw std::bad_alloc();
    }
    explicit Value(LONG n) { VariantInit(&v); v.vt = VT_I4; v.lVal = n; }
    explicit Value(DATE d, bool) { VariantInit(&v); v.vt = VT_DATE; v.date = d; }
    Value(const Value &) = delete;
    Value &operator=(const Value &) = delete;
    Value(Value &&other) noexcept : v(other.v) { VariantInit(&other.v); }
    ~Value() { VariantClear(&v); }
    Dispatch TakeDispatch() {
        if (v.vt != VT_DISPATCH || !v.pdispVal) throw std::runtime_error("Outlook returned no object.");
        Dispatch result(v.pdispVal); VariantInit(&v); return result;
    }
    std::wstring Text() const {
        if (v.vt == VT_BSTR && v.bstrVal) return std::wstring(v.bstrVal, SysStringLen(v.bstrVal));
        if (v.vt == VT_I4) return std::to_wstring(v.lVal);
        if (v.vt == VT_DATE) {
            SYSTEMTIME t{}; wchar_t buf[32]{};
            if (VariantTimeToSystemTime(v.date, &t)) {
                swprintf_s(buf, L"%04u-%02u-%02uT%02u:%02u", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute);
                return buf;
            }
        }
        return {};
    }
};

inline Value Invoke(IDispatch *object, const wchar_t *name, WORD flags, std::vector<VARIANT> arguments = {})
{
    if (!object) throw std::runtime_error("Outlook returned no object.");
    LPOLESTR member = const_cast<LPOLESTR>(name);
    DISPID id{};
    if (FAILED(object->GetIDsOfNames(IID_NULL, &member, 1, LOCALE_USER_DEFAULT, &id)))
        throw std::runtime_error("This Outlook version does not expose the requested action.");
    DISPID put = DISPID_PROPERTYPUT;
    DISPPARAMS params{};
    params.rgvarg = arguments.empty() ? nullptr : arguments.data();
    params.cArgs = static_cast<UINT>(arguments.size());
    if (flags & (DISPATCH_PROPERTYPUT | DISPATCH_PROPERTYPUTREF)) {
        params.rgdispidNamedArgs = &put; params.cNamedArgs = 1;
    }
    Value result;
    // Avoid returning provider exception strings, which may contain private data.
    EXCEPINFO exception{};
    const HRESULT hr = object->Invoke(id, IID_NULL, LOCALE_USER_DEFAULT, flags, &params, &result.v, &exception, nullptr);
    if (exception.bstrSource) SysFreeString(exception.bstrSource);
    if (exception.bstrDescription) SysFreeString(exception.bstrDescription);
    if (exception.bstrHelpFile) SysFreeString(exception.bstrHelpFile);
    if (FAILED(hr)) throw std::runtime_error("Outlook refused the action. Check its account and security prompts.");
    return result;
}

inline Dispatch ActiveApplication()
{
    const CLSID clsid = {0x0006f03a, 0x0000, 0x0000, {0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46}};
    IUnknown *unknown = nullptr;
    if (FAILED(GetActiveObject(clsid, nullptr, &unknown)) || !unknown)
        throw std::runtime_error("Classic Outlook must already be running. Open it and try again.");
    IDispatch *app = nullptr;
    const HRESULT hr = unknown->QueryInterface(IID_IDispatch, reinterpret_cast<void **>(&app));
    unknown->Release();
    if (FAILED(hr) || !app) throw std::runtime_error("Outlook automation is unavailable.");
    return Dispatch(app);
}

inline std::wstring OutlookLocalTimeFilter()
{
    SYSTEMTIME now{};
    GetLocalTime(&now);
    wchar_t date[128]{}, time[128]{};
    if (!GetDateFormatW(LOCALE_USER_DEFAULT, DATE_SHORTDATE, &now, nullptr, date, 128) ||
        !GetTimeFormatW(LOCALE_USER_DEFAULT, TIME_NOSECONDS, &now, nullptr, time, 128))
        throw std::runtime_error("Could not format the local Outlook calendar time.");
    std::wstring value = std::wstring(date) + L" " + time;
    for (size_t i = 0; i < value.size(); ++i)
        if (value[i] == L'\'') { value.insert(i, 1, L'\''); ++i; }
    return L"[Start] >= '" + value + L"'";
}

inline Json Run(IDispatch *app, const std::string &name, const Json &args)
{
    std::string failure;
    if (!ArgumentsValid(name, args, &failure)) throw std::runtime_error(failure);
    const auto text = [](IDispatch *p, const wchar_t *key) { return Utf8(Invoke(p, key, DISPATCH_PROPERTYGET).Text()); };
    const auto setText = [](IDispatch *p, const wchar_t *key, const std::string &s) {
        Value v(Wide(s)); (void)Invoke(p, key, DISPATCH_PROPERTYPUT, {v.v});
    };
    if (name == "outlook_mail_draft" || name == "outlook_mail_send") {
        Value type(0L);
        auto item = Invoke(app, L"CreateItem", DISPATCH_METHOD, {type.v}).TakeDispatch();
        setText(item.p, L"To", args.at("to").get<std::string>());
        setText(item.p, L"Subject", args.at("subject").get<std::string>());
        setText(item.p, L"Body", args.at("body").get<std::string>());
        if (name == "outlook_mail_send") {
            auto recipients = Invoke(item.p, L"Recipients", DISPATCH_PROPERTYGET).TakeDispatch();
            auto resolved = Invoke(recipients.p, L"ResolveAll", DISPATCH_METHOD);
            if (resolved.v.vt != VT_BOOL || resolved.v.boolVal != VARIANT_TRUE)
                throw std::runtime_error("Outlook could not resolve every recipient. No message was sent.");
        }
        (void)Invoke(item.p, name == "outlook_mail_send" ? L"Send" : L"Save", DISPATCH_METHOD);
        return Json{{"status", name == "outlook_mail_send" ? "Submitted to Outlook for sending." : "Saved to Outlook Drafts."}};
    }
    auto session = Invoke(app, L"Session", DISPATCH_PROPERTYGET).TakeDispatch();
    if (name == "outlook_mail_read") {
        Value id(Wide(args.at("entry_id").get<std::string>()));
        auto item = Invoke(session.p, L"GetItemFromID", DISPATCH_METHOD, {id.v}).TakeDispatch();
        if (text(item.p, L"Class") != "43") throw std::runtime_error("The Outlook item is not a mail message.");
        Value inboxId(6L);
        auto inbox = Invoke(session.p, L"GetDefaultFolder", DISPATCH_METHOD, {inboxId.v}).TakeDispatch();
        auto parent = Invoke(item.p, L"Parent", DISPATCH_PROPERTYGET).TakeDispatch();
        const auto inboxEntry = text(inbox.p, L"EntryID");
        if (inboxEntry.empty() || inboxEntry != text(parent.p, L"EntryID"))
            throw std::runtime_error("The message is outside the default Outlook Inbox.");
        auto body = text(item.p, L"Body");
        if (body.size() > 16000) body.resize(16000);
        return Json{{"subject", text(item.p, L"Subject")}, {"sender", text(item.p, L"SenderName")},
                    {"received", text(item.p, L"ReceivedTime")}, {"body", body}};
    }
    if (name == "outlook_calendar_create") {
        DATE start{}, end{}; LocalDate(args.at("start").get<std::string>(), start); LocalDate(args.at("end").get<std::string>(), end);
        Value type(1L);
        auto item = Invoke(app, L"CreateItem", DISPATCH_METHOD, {type.v}).TakeDispatch();
        setText(item.p, L"Subject", args.at("subject").get<std::string>());
        if (args.contains("body")) setText(item.p, L"Body", args.at("body").get<std::string>());
        Value a(start, true), b(end, true);
        (void)Invoke(item.p, L"Start", DISPATCH_PROPERTYPUT, {a.v});
        (void)Invoke(item.p, L"End", DISPATCH_PROPERTYPUT, {b.v});
        (void)Invoke(item.p, L"Save", DISPATCH_METHOD);
        return Json{{"status", "Saved to Outlook Calendar."}};
    }
    const bool calendar = name == "outlook_calendar_list";
    Value folderId(calendar ? 9L : 6L);
    auto folder = Invoke(session.p, L"GetDefaultFolder", DISPATCH_METHOD, {folderId.v}).TakeDispatch();
    auto items = Invoke(folder.p, L"Items", DISPATCH_PROPERTYGET).TakeDispatch();
    Value sort(calendar ? L"[Start]" : L"[ReceivedTime]");
    Value descending; descending.v.vt = VT_BOOL; descending.v.boolVal = calendar ? VARIANT_FALSE : VARIANT_TRUE;
    (void)Invoke(items.p, L"Sort", DISPATCH_METHOD, {descending.v, sort.v});
    const int limit = args.value("limit", 10);
    if (calendar) {
        Value recurring;
        recurring.v.vt = VT_BOOL;
        recurring.v.boolVal = VARIANT_TRUE;
        (void)Invoke(items.p, L"IncludeRecurrences", DISPATCH_PROPERTYPUT, {recurring.v});
        Value filter(OutlookLocalTimeFilter());
        Json result = Json::array();
        for (int i = 0; i < limit; ++i) {
            auto found = i == 0 ? Invoke(items.p, L"Find", DISPATCH_METHOD, {filter.v})
                                : Invoke(items.p, L"FindNext", DISPATCH_METHOD);
            if (found.v.vt == VT_EMPTY || found.v.vt == VT_NULL ||
                (found.v.vt == VT_DISPATCH && !found.v.pdispVal)) break;
            auto item = found.TakeDispatch();
            result.push_back(Json{{"subject", text(item.p, L"Subject")},
                                  {"start", text(item.p, L"Start")}, {"end", text(item.p, L"End")}});
        }
        return Json{{"items", result}};
    }
    const int count = std::min(1000, std::stoi(text(items.p, L"Count")));
    Json result = Json::array();
    for (int i = 1; i <= count && static_cast<int>(result.size()) < limit; ++i) {
        Value index(static_cast<LONG>(i));
        auto item = Invoke(items.p, L"Item", DISPATCH_METHOD, {index.v}).TakeDispatch();
        if (text(item.p, L"Class") != "43") continue;
        result.push_back(Json{{"entry_id", text(item.p, L"EntryID")}, {"subject", text(item.p, L"Subject")},
                              {"sender", text(item.p, L"SenderName")}, {"received", text(item.p, L"ReceivedTime")}});
    }
    return Json{{"items", result}, {"scanned_limit", count}};
}

inline std::string Execute(const std::string &name, const Json &args)
{
    Apartment apartment;
    auto app = ActiveApplication();
    return Run(app.p, name, args).dump();
}
}
