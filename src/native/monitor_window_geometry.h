#pragma once

#include <algorithm>

struct NativeWindowRect
{
    int left{}, top{}, right{}, bottom{};
};

struct NativeWindowSize
{
    int width{}, height{};
};

inline bool NativeWindowPlacementChanged(NativeWindowRect current, int left, int top,
                                         int width, int height) noexcept
{
    return current.left != left || current.top != top ||
           current.right - current.left != width || current.bottom - current.top != height;
}

inline NativeWindowRect NativeManagerResizeWorkArea(bool cursorTargetsWindow,
                                                     NativeWindowRect cursorMonitorWork,
                                                     NativeWindowRect windowMonitorWork) noexcept
{
    const bool cursorAreaValid = cursorMonitorWork.right > cursorMonitorWork.left &&
                                 cursorMonitorWork.bottom > cursorMonitorWork.top;
    return cursorTargetsWindow && cursorAreaValid ? cursorMonitorWork : windowMonitorWork;
}

inline NativeWindowSize NativeMonitorMaximumTrackSize(NativeWindowRect work) noexcept
{
    return {std::max(1, work.right - work.left),
            std::max(1, work.bottom - work.top)};
}

inline NativeWindowRect NativeInitialWindowRect(NativeWindowRect work, NativeWindowSize preferred,
                                                int marginPercent = 5) noexcept
{
    const int workWidth = work.right - work.left;
    const int workHeight = work.bottom - work.top;
    if (workWidth <= 0 || workHeight <= 0) return work;

    const int usablePercent = 100 - std::clamp(marginPercent, 0, 40);
    const int width = std::min(std::max(1, preferred.width), std::max(1, workWidth * usablePercent / 100));
    const int height = std::min(std::max(1, preferred.height), std::max(1, workHeight * usablePercent / 100));
    const int left = work.left + (workWidth - width) / 2;
    const int top = work.top + (workHeight - height) / 2;
    return {left, top, left + width, top + height};
}

inline NativeWindowSize NativeClampMinimumWindowSize(NativeWindowSize minimum,
                                                     NativeWindowRect work) noexcept
{
    const int workWidth = work.right - work.left;
    const int workHeight = work.bottom - work.top;
    if (workWidth <= 0 || workHeight <= 0) return minimum;
    const int maximumMinimumWidth = std::max(1, workWidth * 60 / 100);
    const int maximumMinimumHeight = std::max(1, workHeight * 60 / 100);
    return {std::clamp(minimum.width, 1, maximumMinimumWidth),
            std::clamp(minimum.height, 1, maximumMinimumHeight)};
}

inline NativeWindowRect NativeClampWindowToWorkArea(NativeWindowRect window, NativeWindowRect work) noexcept
{
    const int workWidth = work.right - work.left;
    const int workHeight = work.bottom - work.top;
    const int width = window.right - window.left;
    const int height = window.bottom - window.top;
    if (workWidth <= 0 || workHeight <= 0 || width <= 0 || height <= 0) return window;

    const bool oversized = width > workWidth || height > workHeight;
    const bool offscreen = window.left < work.left || window.top < work.top ||
                           window.right > work.right || window.bottom > work.bottom;
    if (!oversized && !offscreen) return window;

    const int fittedWidth = std::min(width, workWidth);
    const int fittedHeight = std::min(height, workHeight);
    const int left = std::clamp(window.left, work.left, work.right - fittedWidth);
    const int top = std::clamp(window.top, work.top, work.bottom - fittedHeight);
    return {left, top, left + fittedWidth, top + fittedHeight};
}
