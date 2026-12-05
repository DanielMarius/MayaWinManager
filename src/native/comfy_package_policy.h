#pragma once

#include <algorithm>
#include <cstdint>
#include <cwctype>
#include <string>
#include <vector>

struct NativeComfyPackageInput
{
    bool x64 = false;
    bool windows10OrLater = false;
    std::uint64_t availableBytes = 0;
    std::vector<std::wstring> displayAdapters;
};

struct NativeComfyPackagePreflight
{
    bool ready = false;
    bool nvidiaDetected = false;
    bool amdDetected = false;
    std::uint64_t availableBytes = 0;
    std::wstring gpuSummary;
    std::wstring blocker;
};

inline bool NativeComfyContainsInsensitive(const std::wstring &text, const wchar_t *part) noexcept
{
    if (!part || !*part) return true;
    std::wstring loweredText = text;
    std::wstring loweredPart = part;
    const auto lower = [](wchar_t ch) { return static_cast<wchar_t>(std::towlower(ch)); };
    std::transform(loweredText.begin(), loweredText.end(), loweredText.begin(), lower);
    std::transform(loweredPart.begin(), loweredPart.end(), loweredPart.begin(), lower);
    return loweredText.find(loweredPart) != std::wstring::npos;
}

inline NativeComfyPackagePreflight NativeEvaluateComfyPackagePreflight(
    const NativeComfyPackageInput &input)
{
    constexpr std::uint64_t GiB = 1024ULL * 1024ULL * 1024ULL;
    constexpr std::uint64_t minimumStagingBytes = 2ULL * GiB;
    constexpr std::uint64_t recommendedBuildBytes = 5ULL * GiB;
    NativeComfyPackagePreflight result;
    result.availableBytes = input.availableBytes;
    if (!input.x64)
    {
        result.blocker = L"ComfyUI Desktop requires 64-bit Windows.";
        return result;
    }
    if (!input.windows10OrLater)
    {
        result.blocker = L"ComfyUI Desktop requires Windows 10 or later.";
        return result;
    }
    if (input.availableBytes < minimumStagingBytes)
    {
        result.blocker = L"At least 2 GiB must be free on the installer staging drive. Comfy Desktop's first local build needs at least 4.85 GB at the location selected in its setup; models need additional space.";
        return result;
    }

    std::vector<std::wstring> names;
    bool nvidia = false;
    bool amd = false;
    for (const auto &adapter : input.displayAdapters)
    {
        if (adapter.empty()) continue;
        if (std::find(names.begin(), names.end(), adapter) == names.end()) names.push_back(adapter);
        nvidia = nvidia || NativeComfyContainsInsensitive(adapter, L"NVIDIA");
        amd = amd || NativeComfyContainsInsensitive(adapter, L"AMD") ||
              NativeComfyContainsInsensitive(adapter, L"Radeon") ||
              NativeComfyContainsInsensitive(adapter, L"Advanced Micro Devices");
    }
    result.nvidiaDetected = nvidia;
    result.amdDetected = amd;
    if (names.empty())
        result.gpuSummary = L"No display adapter was detected.";
    else
    {
        result.gpuSummary = L"Detected display adapters: ";
        for (size_t i = 0; i < names.size(); ++i)
        {
            if (i) result.gpuSummary += L"; ";
            result.gpuSummary += names[i];
        }
    }

    if (!nvidia && !amd)
        result.gpuSummary += L" CPU-only setup is supported, but will be slower; Comfy Desktop will show the available hardware choices.";
    if (input.availableBytes < recommendedBuildBytes)
        result.gpuSummary += L" Less than 4.85 GiB is free on this drive; choose a different build location in Comfy Desktop setup if needed.";

    result.ready = true;
    return result;
}
