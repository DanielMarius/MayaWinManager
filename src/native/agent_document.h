#pragma once

#include <windows.h>
#include <filter.h>
#include <filterr.h>
#include <algorithm>
#include <filesystem>
#include <string>
#include <stdexcept>
#include "agent_office_document.h"
#include "agent_pdf_ocr.h"
#include "agent_image_ocr.h"
#include "agent_csv.h"

namespace maya_agent_document
{
inline bool Supported(const std::filesystem::path &path)
{
    auto ext = path.extension().wstring();
    for (auto &ch : ext) if (ch >= L'A' && ch <= L'Z') ch += L'a' - L'A';
    return ext == L".pdf" || ext == L".docx" || ext == L".xlsx" || ext == L".pptx" || ext == L".csv" || ImageSupported(path);
}

// Run in the bounded Worker process because Windows filter handlers are in-process COM DLLs.
inline std::wstring Read(const std::filesystem::path &path)
{
    const DWORD attributes = GetFileAttributesW(path.c_str());
    if (!path.is_absolute() || !Supported(path) || attributes == INVALID_FILE_ATTRIBUTES ||
        (attributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)))
        throw std::runtime_error("Unsupported or unsafe document.");
    std::error_code ec;
    if (std::filesystem::file_size(path, ec) > 16 * 1024 * 1024 || ec)
        throw std::runtime_error("Document exceeds the 16 MiB limit.");
    if (ImageSupported(path)) return ReadImageOcr(path);
    auto ext = path.extension().wstring();
    for (auto &ch : ext) if (ch >= L'A' && ch <= L'Z') ch += L'a' - L'A';
    if (ext == L".csv") return ReadCsv(path);
    const HRESULT initialized = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (FAILED(initialized)) throw std::runtime_error("Could not initialize document filtering.");
    struct Com { ~Com() { CoUninitialize(); } } com;
    if (ext != L".pdf") return ReadOffice(path);
    HMODULE query = LoadLibraryExW(L"query.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!query) return ReadPdfOcr(path);
    struct Module { HMODULE h; ~Module() { FreeLibrary(h); } } module{query};
    using Load = HRESULT (WINAPI *)(PCWSTR, IUnknown *, void **);
    auto load = reinterpret_cast<Load>(GetProcAddress(query, "LoadIFilter"));
    IFilter *filter = nullptr;
    if (!load || FAILED(load(path.c_str(), nullptr, reinterpret_cast<void **>(&filter))) || !filter)
        return ReadPdfOcr(path);
    struct Filter { IFilter *p; ~Filter() { p->Release(); } } release{filter};
    ULONG flags = 0;
    const HRESULT init = filter->Init(IFILTER_INIT_CANON_PARAGRAPHS | IFILTER_INIT_CANON_HYPHENS, 0, nullptr, &flags);
    if (FAILED(init)) return ReadPdfOcr(path);
    std::wstring result;
    STAT_CHUNK chunk{};
    for (unsigned count = 0; count < 4096 && result.size() < 10000; ++count) {
        HRESULT hr = filter->GetChunk(&chunk);
        if (hr == FILTER_E_END_OF_CHUNKS) break;
        if (FAILED(hr)) throw std::runtime_error("The document text filter failed.");
        if (!(chunk.flags & CHUNK_TEXT)) continue;
        if (!result.empty()) result += L'\n';
        for (unsigned part = 0; part < 128 && result.size() < 10000; ++part) {
            wchar_t buffer[256]; ULONG size = 256;
            hr = filter->GetText(&size, buffer);
            if (hr == FILTER_E_NO_MORE_TEXT || hr == FILTER_E_NO_TEXT) break;
            if (FAILED(hr) || size > 256) throw std::runtime_error("The document text filter failed.");
            result.append(buffer, (std::min)(static_cast<size_t>(size), 10000 - result.size()));
            if (hr == FILTER_S_LAST_TEXT || size == 0) break;
        }
    }
    if (result.empty()) return ReadPdfOcr(path);
    return result;
}
} // namespace maya_agent_document
