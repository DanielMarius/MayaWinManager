#pragma once

#include "agent_pdf_ocr.h"

namespace maya_agent_document
{
inline bool ImageSupported(const std::filesystem::path &path)
{
    auto ext = path.extension().wstring();
    for (auto &ch : ext) if (ch >= L'A' && ch <= L'Z') ch += L'a' - L'A';
    return ext == L".png" || ext == L".jpg" || ext == L".jpeg" || ext == L".bmp";
}

// Called only in the bounded Worker after workspace path validation.
inline std::wstring ReadImageOcr(const std::filesystem::path &path)
{
    using namespace winrt::Windows;
    const char *stage = "initialize";
    try {
        winrt::init_apartment(winrt::apartment_type::multi_threaded);
        struct Apartment { ~Apartment() { winrt::uninit_apartment(); } } apartment;
        const auto engine = Media::Ocr::OcrEngine::TryCreateFromUserProfileLanguages();
        if (!engine) throw std::runtime_error("Install a Windows OCR language to read images.");
        stage = "open image";
        Storage::Streams::IRandomAccessStream input{nullptr};
        winrt::check_hresult(CreateRandomAccessStreamOnFile(path.c_str(), STGM_READ,
            winrt::guid_of<Storage::Streams::IRandomAccessStream>(), winrt::put_abi(input)));
        const auto decoder = Graphics::Imaging::BitmapDecoder::CreateAsync(input).get();
        const auto width = decoder.PixelWidth(), height = decoder.PixelHeight();
        if (!width || !height || static_cast<uint64_t>(width) * height > 100000000)
            throw std::runtime_error("Image dimensions exceed the OCR limit.");
        const uint32_t limit = (std::min)(Media::Ocr::OcrEngine::MaxImageDimension(), uint32_t(4096));
        Graphics::Imaging::BitmapTransform transform;
        if (width > limit || height > limit) {
            const double scale = static_cast<double>(limit) / (std::max)(width, height);
            transform.ScaledWidth((std::max)(uint32_t(1), static_cast<uint32_t>(width * scale)));
            transform.ScaledHeight((std::max)(uint32_t(1), static_cast<uint32_t>(height * scale)));
        }
        stage = "decode image";
        const auto bitmap = decoder.GetSoftwareBitmapAsync(Graphics::Imaging::BitmapPixelFormat::Bgra8,
            Graphics::Imaging::BitmapAlphaMode::Premultiplied, transform,
            Graphics::Imaging::ExifOrientationMode::RespectExifOrientation,
            Graphics::Imaging::ColorManagementMode::DoNotColorManage).get();
        stage = "recognize image";
        const auto text = engine.RecognizeAsync(bitmap).get().Text();
        if (text.empty()) throw std::runtime_error("No text was recognized in the image.");
        return std::wstring(text.c_str(), (std::min)(static_cast<size_t>(text.size()), size_t(10000)));
    } catch (const winrt::hresult_error &error) {
        throw std::runtime_error(std::string("Windows image OCR ") + stage + " failed (HRESULT " +
                                 std::to_string(static_cast<uint32_t>(error.code())) + ").");
    }
}
} // namespace maya_agent_document
