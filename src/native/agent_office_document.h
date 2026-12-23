#pragma once

#include <windows.h>
#include <msopc.h>
#include <xmllite.h>
#include <wrl/client.h>
#include <filesystem>
#include <string>
#include <stdexcept>
#include <algorithm>
#include <vector>

namespace maya_agent_document
{
using OfficeXmlReaderFactory = HRESULT (WINAPI *)(REFIID, void **, IMalloc *);

inline std::wstring OfficePartName(IOpcPart *part)
{
    Microsoft::WRL::ComPtr<IOpcPartUri> uri;
    BSTR raw = nullptr;
    if (FAILED(part->GetName(&uri)) || FAILED(uri->GetRawUri(&raw)))
        throw std::runtime_error("Could not read an Office part name.");
    std::wstring name = raw ? raw : L"";
    SysFreeString(raw);
    return name;
}

inline Microsoft::WRL::ComPtr<IXmlReader> OfficeXmlReader(IOpcPart *part, OfficeXmlReaderFactory create)
{
    using Microsoft::WRL::ComPtr;
    ComPtr<IStream> stream;
    ComPtr<IXmlReader> reader;
    STATSTG stat{};
    if (FAILED(part->GetContentStream(&stream)) || FAILED(stream->Stat(&stat, STATFLAG_NONAME)) ||
        stat.cbSize.HighPart || stat.cbSize.LowPart > 2 * 1024 * 1024 ||
        FAILED(create(__uuidof(IXmlReader), reinterpret_cast<void **>(reader.GetAddressOf()), nullptr)) ||
        FAILED(reader->SetProperty(XmlReaderProperty_DtdProcessing, DtdProcessing_Prohibit)) ||
        FAILED(reader->SetProperty(XmlReaderProperty_MaxElementDepth, 128)) || FAILED(reader->SetInput(stream.Get())))
        throw std::runtime_error("Could not read an Office XML part.");
    return reader;
}

inline std::wstring OfficeXmlAttribute(IXmlReader *reader, const wchar_t *name)
{
    const wchar_t *value = nullptr; UINT length = 0;
    std::wstring result;
    if (reader->MoveToAttributeByName(name, nullptr) == S_OK) {
        if (SUCCEEDED(reader->GetValue(&value, &length)) && value) result.assign(value, length);
        reader->MoveToElement();
    }
    return result;
}

inline std::wstring ReadSpreadsheet(IOpcPartSet *parts, OfficeXmlReaderFactory create)
{
    using Microsoft::WRL::ComPtr;
    std::vector<std::wstring> shared;
    size_t sharedCharacters = 0;
    std::wstring result;
    for (int pass = 0; pass < 2; ++pass) {
        ComPtr<IOpcPartEnumerator> entries;
        if (FAILED(parts->GetEnumerator(&entries))) throw std::runtime_error("Could not enumerate spreadsheet parts.");
        BOOL next = FALSE;
        for (unsigned count = 0; count < 512; ++count) {
            if (FAILED(entries->MoveNext(&next))) throw std::runtime_error("Could not enumerate spreadsheet parts.");
            if (!next) break;
            ComPtr<IOpcPart> part;
            if (FAILED(entries->GetCurrent(&part))) throw std::runtime_error("Could not read a spreadsheet part.");
            const auto name = OfficePartName(part.Get());
            const bool strings = name == L"/xl/sharedStrings.xml";
            const bool sheet = name.rfind(L"/xl/worksheets/sheet", 0) == 0 &&
                name.size() > 4 && name.substr(name.size() - 4) == L".xml";
            if ((pass == 0 && !strings) || (pass == 1 && !sheet)) continue;
            auto reader = OfficeXmlReader(part.Get(), create);
            if (sheet && result.size() < 10000) result += L"\n" + name + L"\n";
            XmlNodeType node{}; HRESULT hr = S_OK;
            bool inItem = false, inValue = false;
            UINT itemDepth = 0, valueDepth = 0;
            std::wstring address, type, value;
            for (unsigned nodes = 0; nodes < 200000 && (hr = reader->Read(&node)) == S_OK; ++nodes) {
                const wchar_t *raw = nullptr; UINT length = 0, depth = 0;
                if (node == XmlNodeType_Element || node == XmlNodeType_EndElement) {
                    if (FAILED(reader->GetLocalName(&raw, &length)) || FAILED(reader->GetDepth(&depth))) continue;
                    const std::wstring local(raw ? raw : L"", length);
                    if (node == XmlNodeType_Element && ((strings && local == L"si") || (sheet && local == L"c"))) {
                        inItem = true; itemDepth = depth; value.clear();
                        if (sheet) { address = OfficeXmlAttribute(reader.Get(), L"r"); type = OfficeXmlAttribute(reader.Get(), L"t"); }
                    } else if (node == XmlNodeType_Element && inItem && (local == L"t" || (sheet && local == L"v"))) {
                        inValue = true; valueDepth = depth;
                    } else if (node == XmlNodeType_EndElement && inValue && depth == valueDepth + 1) inValue = false;
                    else if (node == XmlNodeType_EndElement && inItem && depth == itemDepth + 1) {
                        inItem = false;
                        if (strings) {
                            sharedCharacters += value.size();
                            if (shared.size() >= 50000 || sharedCharacters > 2 * 1024 * 1024)
                                throw std::runtime_error("Spreadsheet shared string limit exceeded.");
                            shared.push_back(value);
                        } else if (result.size() < 10000) {
                            if (type == L"s") {
                                try {
                                    size_t used = 0; const auto index = std::stoul(value, &used);
                                    if (used == value.size() && index < shared.size()) value = shared[index];
                                    else value = L"[invalid shared string]";
                                } catch (...) { value = L"[invalid shared string]"; }
                            }
                            if (!address.empty()) result += address + L"=";
                            result.append(value, 0, (std::min)(value.size(), 10000 - (std::min)(result.size(), size_t(10000))));
                            if (result.size() < 10000) result += L" | ";
                        }
                    }
                } else if (inValue && (node == XmlNodeType_Text || node == XmlNodeType_CDATA)) {
                    if (SUCCEEDED(reader->GetValue(&raw, &length)) && raw && value.size() < 10000)
                        value.append(raw, (std::min)(static_cast<size_t>(length), 10000 - value.size()));
                }
                if (sheet && result.size() >= 10000) break;
            }
            if (FAILED(hr)) throw std::runtime_error("Spreadsheet XML is invalid.");
            if (sheet && result.size() >= 10000) return result;
        }
    }
    return result;
}

// Read Office Open XML packages with Windows' package and XML readers. Only
// document text parts are visited; external relationships are never followed.
inline std::wstring ReadOffice(const std::filesystem::path &path)
{
    using Microsoft::WRL::ComPtr;
    HMODULE xml = LoadLibraryExW(L"xmllite.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!xml) throw std::runtime_error("Windows XML support is unavailable.");
    struct Module { HMODULE h; ~Module() { FreeLibrary(h); } } module{xml};
    using CreateReader = OfficeXmlReaderFactory;
    const auto createReader = reinterpret_cast<CreateReader>(GetProcAddress(xml, "CreateXmlReader"));
    ComPtr<IOpcFactory> factory;
    ComPtr<IStream> input;
    ComPtr<IOpcPackage> package;
    ComPtr<IOpcPartSet> parts;
    ComPtr<IOpcPartEnumerator> entries;
    if (!createReader || FAILED(CoCreateInstance(__uuidof(OpcFactory), nullptr, CLSCTX_INPROC_SERVER,
                                                 IID_PPV_ARGS(&factory))) ||
        FAILED(factory->CreateStreamOnFile(path.c_str(), OPC_STREAM_IO_READ, nullptr, FILE_ATTRIBUTE_NORMAL, &input)) ||
        FAILED(factory->ReadPackageFromStream(input.Get(), OPC_READ_DEFAULT, &package)) ||
        FAILED(package->GetPartSet(&parts)) || FAILED(parts->GetEnumerator(&entries)))
        throw std::runtime_error("The Office document package could not be opened.");
    std::wstring ext = path.extension().wstring();
    for (auto &ch : ext) if (ch >= L'A' && ch <= L'Z') ch += L'a' - L'A';
    if (ext == L".xlsx") {
        auto text = ReadSpreadsheet(parts.Get(), createReader);
        if (text.empty()) throw std::runtime_error("No readable cells were found in the spreadsheet.");
        return text;
    }
    std::wstring text;
    BOOL next = FALSE;
    for (unsigned count = 0; count < 512 && text.size() < 10000; ++count) {
        if (FAILED(entries->MoveNext(&next))) throw std::runtime_error("Could not enumerate Office parts.");
        if (!next) break;
        ComPtr<IOpcPart> part;
        ComPtr<IOpcPartUri> uri;
        BSTR raw = nullptr;
        if (FAILED(entries->GetCurrent(&part)) || FAILED(part->GetName(&uri)) || FAILED(uri->GetRawUri(&raw)))
            throw std::runtime_error("Could not read an Office part name.");
        std::wstring name = raw ? raw : L"";
        SysFreeString(raw);
        const bool selected = (ext == L".docx" && name == L"/word/document.xml") ||
            (ext == L".pptx" && name.rfind(L"/ppt/slides/slide", 0) == 0 && name.find(L"/_rels/") == std::wstring::npos) ||
            (ext == L".xlsx" && (name == L"/xl/sharedStrings.xml" || name.rfind(L"/xl/worksheets/sheet", 0) == 0));
        if (!selected || name.size() < 4 || name.substr(name.size() - 4) != L".xml") continue;
        ComPtr<IStream> stream;
        ComPtr<IXmlReader> reader;
        STATSTG stat{};
        if (FAILED(part->GetContentStream(&stream)) || FAILED(stream->Stat(&stat, STATFLAG_NONAME)) ||
            stat.cbSize.HighPart || stat.cbSize.LowPart > 2 * 1024 * 1024 ||
            FAILED(createReader(__uuidof(IXmlReader), reinterpret_cast<void **>(reader.GetAddressOf()), nullptr)) ||
            FAILED(reader->SetProperty(XmlReaderProperty_DtdProcessing, DtdProcessing_Prohibit)) ||
            FAILED(reader->SetProperty(XmlReaderProperty_MaxElementDepth, 128)) ||
            FAILED(reader->SetInput(stream.Get())))
            throw std::runtime_error("Could not read an Office XML part.");
        XmlNodeType node{};
        unsigned textDepth = 0;
        bool inText = false;
        HRESULT hr;
        while (text.size() < 10000 && (hr = reader->Read(&node)) == S_OK) {
            LPCWSTR rawName = nullptr; UINT length = 0, depth = 0;
            if (node == XmlNodeType_Element || node == XmlNodeType_EndElement) {
                if (FAILED(reader->GetLocalName(&rawName, &length)) || FAILED(reader->GetDepth(&depth))) continue;
                const std::wstring local(rawName ? rawName : L"", length);
                if (node == XmlNodeType_Element && local == L"t") { inText = true; textDepth = depth; }
                if (node == XmlNodeType_EndElement && inText && depth == textDepth) {
                    inText = false;
                    if (text.size() < 10000) text += L' ';
                }
                if (node == XmlNodeType_EndElement && (local == L"p" || local == L"si" || local == L"row") &&
                    !text.empty() && text.size() < 10000) text += L'\n';
            } else if (inText && (node == XmlNodeType_Text || node == XmlNodeType_CDATA)) {
                if (SUCCEEDED(reader->GetValue(&rawName, &length)) && rawName)
                    text.append(rawName, (std::min)(static_cast<size_t>(length), 10000 - text.size()));
            }
        }
        if (text.size() < 10000 && FAILED(hr)) throw std::runtime_error("Office XML is invalid.");
    }
    if (text.empty()) throw std::runtime_error("No extractable text was found in the Office document.");
    return text;
}
} // namespace maya_agent_document
