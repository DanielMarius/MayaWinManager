#pragma once

#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Data.Pdf.h>
#include <winrt/Windows.Graphics.Imaging.h>
#include <winrt/Windows.Media.Ocr.h>
#include <winrt/Windows.Storage.h>
#include <winrt/Windows.Storage.Streams.h>
#include <shcore.h>
#include <filesystem>
#include <string>
#include <stdexcept>
#pragma comment(lib, "windowsapp.lib")
#pragma comment(lib, "shcore.lib")

namespace maya_agent_document
{
// Windows' PDF renderer and OCR provide a fallback when a PDF text filter is
// unavailable. The caller runs this inside the time-limited Worker process.
inline std::wstring ReadPdfOcr(const std::filesystem::path &path)
{
    using namespace winrt::Windows;
    const char *stage = "initialize";
    try {
        winrt::init_apartment(winrt::apartment_type::multi_threaded);
        struct Apartment { ~Apartment() { winrt::uninit_apartment(); } } apartment;
        stage = "OCR engine";
        const auto engine = Media::Ocr::OcrEngine::TryCreateFromUserProfileLanguages();
        if (!engine) throw std::runtime_error("Install a Windows OCR language to read this PDF.");
        stage = "open file";
        Storage::Streams::IRandomAccessStream input{nullptr};
        winrt::check_hresult(CreateRandomAccessStreamOnFile(path.c_str(), STGM_READ,
            winrt::guid_of<Storage::Streams::IRandomAccessStream>(), winrt::put_abi(input)));
        stage = "load PDF";
        const auto pdf = Data::Pdf::PdfDocument::LoadFromStreamAsync(input).get();
        std::wstring text;
        for (uint32_t i = 0; i < pdf.PageCount() && i < 8 && text.size() < 10000; ++i) {
            stage = "render page";
            const auto page = pdf.GetPage(i);
            Storage::Streams::InMemoryRandomAccessStream image;
            Data::Pdf::PdfPageRenderOptions options;
            options.DestinationWidth(1600);
            page.RenderToStreamAsync(image, options).get();
            image.Seek(0);
            stage = "decode page";
            const auto decoder = Graphics::Imaging::BitmapDecoder::CreateAsync(image).get();
            const auto bitmap = decoder.GetSoftwareBitmapAsync(Graphics::Imaging::BitmapPixelFormat::Bgra8,
                Graphics::Imaging::BitmapAlphaMode::Premultiplied).get();
            stage = "recognize page";
            const auto result = engine.RecognizeAsync(bitmap).get();
            if (!text.empty()) text += L'\n';
            const auto value = result.Text();
            text.append(value.c_str(), (std::min)(static_cast<size_t>(value.size()), 10000 - text.size()));
        }
        if (text.empty()) throw std::runtime_error("No text was recognized in the PDF.");
        return text;
    } catch (const winrt::hresult_error &error) {
        throw std::runtime_error(std::string("Windows PDF ") + stage + " failed (HRESULT " +
                                 std::to_string(static_cast<uint32_t>(error.code())) + ").");
    }
}
} // namespace maya_agent_document
