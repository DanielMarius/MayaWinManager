#pragma once

#include <algorithm>
#include <cstdint>

constexpr int NativePageHeaderBottom = 136;
constexpr int NativePageGenericContentTop = 150;

inline int NativePageScrollViewportTop(bool genericScrollPage) noexcept
{
    // Every page scrolls inside the same viewport as Monitor. Generic pages
    // still place their first card at 150px; the viewport edge is the pinned
    // header bottom so resize, clipping and scrollbar geometry stay aligned.
    (void)genericScrollPage;
    return NativePageHeaderBottom;
}

inline int NativePageCoordinateAtScale(int designY, int scalePermille) noexcept
{
    if (designY <= NativePageHeaderBottom) return designY;
    const auto offset = static_cast<int64_t>(designY - NativePageHeaderBottom) *
                        std::max(0, scalePermille);
    return NativePageHeaderBottom + static_cast<int>((offset + 500) / 1000);
}

inline int NativePageScrollViewportTopForScale(bool genericScrollPage, int scalePermille) noexcept
{
    return NativePageCoordinateAtScale(NativePageScrollViewportTop(genericScrollPage), scalePermille);
}

inline int NativePageScrollTrackTop(bool genericScrollPage, int inset = 18) noexcept
{
    return NativePageScrollViewportTop(genericScrollPage) + inset;
}

inline int NativePageScrollTrackTopForScale(bool genericScrollPage, int scalePermille,
                                            int inset = 18) noexcept
{
    return NativePageCoordinateAtScale(NativePageScrollTrackTop(genericScrollPage, inset), scalePermille);
}

inline int NativePageViewportHeight(int clientBottom, int contentTop = NativePageHeaderBottom,
                                    int bottomMargin = 22) noexcept
{
    return std::max(1, clientBottom - contentTop - bottomMargin);
}

inline int NativePageScrollLimit(int contentBottom, int viewportBottom) noexcept
{
    return std::max(0, contentBottom - viewportBottom);
}

inline int NativePageContentAbsoluteBottom(int childBottom, int scrollOffset) noexcept
{
    return childBottom + std::max(0, scrollOffset);
}

inline int NativePageScrollClamp(int offset, int limit) noexcept
{
    return std::clamp(offset, 0, std::max(0, limit));
}

inline int NativePageScrolledY(int y, int offset, bool fixedChrome) noexcept
{
    return fixedChrome ? y : y - std::max(0, offset);
}

inline bool NativePageWheelBubbles(bool pageCanScroll, bool popupOpen, bool childOwnsScroll) noexcept
{
    return pageCanScroll && !popupOpen && !childOwnsScroll;
}

inline bool NativePageChildCanScrollVertically(int position, int minimum, int maximum,
                                               int page, int wheelDelta) noexcept
{
    if (page <= 0 || maximum < minimum || wheelDelta == 0) return false;
    const int last = std::max(minimum, maximum - page + 1);
    return wheelDelta > 0 ? position > minimum : position < last;
}

struct NativePageClipRange
{
    int top = 0;
    int bottom = 0;
    bool visible = false;
};

inline NativePageClipRange NativePageClipChild(int top, int bottom, int viewportTop,
                                               int viewportBottom) noexcept
{
    if (bottom <= viewportTop || top >= viewportBottom || bottom <= top)
        return {viewportTop, viewportTop, false};
    return {std::max(top, viewportTop), std::min(bottom, viewportBottom), true};
}

struct NativePageLocalClipRange
{
    int top = 0;
    int bottom = 0;
    bool visible = false;
    bool full = false;
};

inline NativePageLocalClipRange NativePageClipChildRegion(int top, int bottom, int viewportTop,
                                                          int viewportBottom) noexcept
{
    const auto clipped = NativePageClipChild(top, bottom, viewportTop, viewportBottom);
    if (!clipped.visible) return {};
    return {clipped.top - top, clipped.bottom - top, true,
            clipped.top == top && clipped.bottom == bottom};
}
