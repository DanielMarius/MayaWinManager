#include "comfy_package_policy.h"
#include <cassert>
#include <iostream>

int main()
{
    constexpr std::uint64_t GiB = 1024ULL * 1024ULL * 1024ULL;
    const auto nvidia = NativeEvaluateComfyPackagePreflight(
        {true, true, 80 * GiB, {L"NVIDIA GeForce RTX 4080"}});
    assert(nvidia.ready && nvidia.nvidiaDetected && !nvidia.amdDetected);
    assert(nvidia.gpuSummary.find(L"RTX 4080") != std::wstring::npos);

    const auto amd = NativeEvaluateComfyPackagePreflight(
        {true, true, 80 * GiB, {L"AMD Radeon RX 7900 XTX"}});
    assert(amd.ready && !amd.nvidiaDetected && amd.amdDetected);

    const auto lowBuildSpace = NativeEvaluateComfyPackagePreflight(
        {true, true, 4 * GiB, {L"NVIDIA GeForce RTX 4080"}});
    assert(lowBuildSpace.ready && lowBuildSpace.blocker.empty());
    assert(lowBuildSpace.gpuSummary.find(L"4.85") != std::wstring::npos);

    const auto lowStagingSpace = NativeEvaluateComfyPackagePreflight(
        {true, true, GiB, {L"NVIDIA GeForce RTX 4080"}});
    assert(!lowStagingSpace.ready && lowStagingSpace.blocker.find(L"2 GiB") != std::wstring::npos);

    const auto wrongArchitecture = NativeEvaluateComfyPackagePreflight(
        {false, true, 80 * GiB, {L"NVIDIA GeForce RTX 4080"}});
    assert(!wrongArchitecture.ready && wrongArchitecture.blocker.find(L"64-bit") != std::wstring::npos);

    const auto unsupportedWindows = NativeEvaluateComfyPackagePreflight(
        {true, false, 80 * GiB, {L"NVIDIA GeForce RTX 4080"}});
    assert(!unsupportedWindows.ready && unsupportedWindows.blocker.find(L"Windows 10") != std::wstring::npos);

    const auto integrated = NativeEvaluateComfyPackagePreflight(
        {true, true, 80 * GiB, {L"Intel UHD Graphics"}});
    assert(integrated.ready && integrated.blocker.empty());
    assert(integrated.gpuSummary.find(L"CPU-only") != std::wstring::npos);

    std::cout << "comfy-package-policy=passed\n";
    return 0;
}
