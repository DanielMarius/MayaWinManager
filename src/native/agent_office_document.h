#pragma once

#include <windows.h>
#include <msopc.h>
#include <xmllite.h>
#include <wrl/client.h>
#include <filesystem>
#include <string>
#include <stdexcept>
#include <algorithm>

namespace maya_agent_document
{
// Read Office Open XML packages with Windows' package and XML readers. Only
// document text parts are visited; external relationships are never followed.
inline std::wstring ReadOffice(const std::filesystem::path &path)
{
    using Microsoft::WRL::ComPtr;
    HMODULE xml = LoadLibraryExW(L"xmllite.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!xml) throw std::runtime_error("Windows XML support is unavailable.");
    struct Module { HMODULE h; ~Module() { FreeLibrary(h); } } module{xml};
    using CreateReader = HRESULT (WINAPI *)(REFIID, void **, IMalloc *);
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
