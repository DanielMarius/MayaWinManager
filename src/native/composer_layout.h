#pragma once
#include <algorithm>

constexpr int NativeComposerInputMinHeight = 36;
constexpr int NativeComposerRowVerticalPadding = 12;
constexpr int NativeComposerExpandedRowVerticalPadding = 8;
constexpr int NativeComposerToolbarHeight = 36;
constexpr int NativeComposerButtonWidth = 36;
constexpr int NativeComposerFilesButtonWidth = 72;
constexpr int NativeComposerWorkspaceButtonWidth = 166;
constexpr int NativeComposerSendButtonWidth = 36;
constexpr int NativeComposerMaxWidth = 768;
constexpr int NativeComposerInlineMinimumWidth = 520;
// Maya Web uses a 28 px CSS radius; Win32 RoundRect takes the full ellipse diameter.
constexpr int NativeComposerPanelCornerDiameter = 56;
constexpr int NativeComposerReasoningButtonWidth = 128;
constexpr int NativeComposerReasoningButtonMinimumWidth = 128;
constexpr int NativeComposerReasoningButtonHeight = 32;
constexpr int NativeComposerReasoningIconSize = 14;
constexpr int NativeComposerReasoningIconGap = 6;
constexpr int NativeComposerReasoningPaddingLeft = 9;
constexpr int NativeComposerReasoningPaddingRight = 12;
constexpr int NativeComposerRowsGap = 6;
constexpr int NativeComposerBottomInset = 14;
constexpr int NativeComposerPanelTopPadding = 9;
constexpr int NativeComposerPanelBottomPadding = 9;
constexpr int NativeComposerExpandedPanelTopPadding = 12;
constexpr int NativeComposerExpandedPanelBottomPadding = 10;
constexpr int NativeComposerPanelSidePadding = 9;
constexpr int NativeComposerExpandedPanelSidePadding = 12;
constexpr int NativeComposerEditMargin = 4;
constexpr int NativeComposerExpandedEditMargin = 6;
// The transcript bottom is 90 px above the composer input top; the panel adds its top padding above it.
constexpr int NativeComposerAbovePanelDamageOffset = 84;
constexpr int NativeComposerReasoningTrackHeight = 44;
constexpr int NativeComposerReasoningPopoverPadding = 5;
constexpr int NativeComposerReasoningPopoverGap = 10;
constexpr int NativeComposerReasoningSegmentWidth = 84;
constexpr int NativeComposerReasoningPopoverHeight = NativeComposerReasoningTrackHeight +
                                                       NativeComposerReasoningPopoverPadding * 2;
constexpr int NativeComposerSideInset = 16;
constexpr int NativeComposerDockInset = NativeComposerBottomInset + NativeComposerPanelBottomPadding +
                                         NativeComposerToolbarHeight + NativeComposerRowsGap;
constexpr int NativeComposerExpandHysteresis = 18;

inline constexpr int NativeComposerPanelTopPaddingFor(bool) noexcept
{
    return NativeComposerPanelTopPadding;
}

inline constexpr int NativeComposerPanelBottomPaddingFor(bool) noexcept
{
    return NativeComposerPanelBottomPadding;
}

inline constexpr int NativeComposerPanelSidePaddingFor(bool) noexcept
{
    return NativeComposerPanelSidePadding;
}

inline constexpr int NativeComposerEditMarginFor(bool) noexcept
{
    return NativeComposerEditMargin;
}

inline constexpr int NativeComposerDockInsetFor(bool expanded) noexcept
{
    return NativeComposerBottomInset + NativeComposerPanelBottomPaddingFor(expanded) +
           NativeComposerToolbarHeight + NativeComposerRowsGap;
}

inline int NativeComposerLineHeightFromFontHeight(int fontHeight) noexcept
{
    // Maya Web's composer uses line-height: 1.5. Keep native row growth tied to the
    // selected EDIT font size, applying the same multiplier instead of a fixed offset.
    const int height = std::max(0, fontHeight);
    return std::max(16, (height * 3 + 1) / 2);
}

inline int NativeComposerFontPixelHeight(int logicalHeight, int metricHeight,
                                         int internalLeading) noexcept
{
    // A negative LOGFONT height requests the font's character height. Prefer it so a
    // chosen 16 px composer font gets Maya Web's 24 px line box. Fall back to the
    // measured text height without GDI's internal leading when the LOGFONT is absent.
    const long long logicalPixels = logicalHeight < 0
        ? -static_cast<long long>(logicalHeight) : (long long)logicalHeight;
    if (logicalPixels > 0)
        return (int)std::clamp<long long>(logicalPixels, 16, 4096);
    const int cellHeight = std::max(0, metricHeight);
    const int leading = std::clamp(internalLeading, 0, cellHeight);
    return std::max(16, cellHeight - leading);
}

inline constexpr bool NativeResponsiveScaleAllowedForFixedOffsetPage(bool fixedOffsetPage) noexcept
{
    return !fixedOffsetPage;
}

inline constexpr bool NativeComposerUsesInlineLayout(int inputHeight, int chatWidth, bool expanded = false,
                                                      int singleLineHeight = NativeComposerInputMinHeight,
                                                      bool workspaceButton = false) noexcept
{
    // Match Maya Web's compact grid on normal desktop widths. Only move the input
    // above the toolbar when the composer is tall or the column cannot fit its controls.
    return !expanded && chatWidth >= NativeComposerInlineMinimumWidth +
        (workspaceButton ? NativeComposerWorkspaceButtonWidth + 6 : 0) && inputHeight <= singleLineHeight;
}

inline constexpr bool NativeComposerShowsFilesButton(int, bool hasAttachments) noexcept
{
    return hasAttachments;
}

inline constexpr int NativeComposerWorkspaceRowHeight(int width, bool workspaceButton) noexcept
{
    return workspaceButton && width < NativeComposerInlineMinimumWidth + NativeComposerWorkspaceButtonWidth + 6
        ? NativeComposerToolbarHeight + NativeComposerRowsGap : 0;
}

inline int NativeComposerDockTop(int bodyY, int bodyHeight, int inputHeight, int chatWidth,
                                 bool expanded = false,
                                 int singleLineHeight = NativeComposerInputMinHeight,
                                 bool workspaceButton = false) noexcept
{
    const int padding = NativeComposerUsesInlineLayout(inputHeight, chatWidth, expanded, singleLineHeight, workspaceButton)
        ? NativeComposerBottomInset + NativeComposerPanelBottomPaddingFor(expanded)
        : NativeComposerDockInsetFor(expanded);
    return bodyY + bodyHeight - inputHeight - padding - NativeComposerWorkspaceRowHeight(chatWidth, workspaceButton);
}

inline int NativeComposerReasoningButtonWidthFor(int labelPixelWidth) noexcept
{
    // Account for the pill inset and text overhang when drawing the measured label.
    return std::max(NativeComposerReasoningButtonMinimumWidth, std::max(0, labelPixelWidth) +
        NativeComposerReasoningPaddingLeft + NativeComposerReasoningIconSize +
        NativeComposerReasoningIconGap + NativeComposerReasoningPaddingRight + 6);
}

inline int NativeComposerInputTextWidth(int composerWidth, bool hasFiles = false,
                                        bool showAblation = false,
                                        int reasoningButtonWidth = NativeComposerReasoningButtonWidth,
                                        int singleLineHeight = NativeComposerInputMinHeight,
                                        bool workspaceButton = false) noexcept
{
    if (NativeComposerUsesInlineLayout(singleLineHeight, composerWidth, false, singleLineHeight, workspaceButton))
    {
        const int leftControls = NativeComposerPanelSidePadding + NativeComposerButtonWidth + 6 +
                                 (hasFiles ? 6 + NativeComposerFilesButtonWidth : 0) + 6;
        const int rightControls = 6 + std::max(0, reasoningButtonWidth) +
                                  (showAblation ? 6 + 108 : 0) + 6 + NativeComposerSendButtonWidth +
                                  NativeComposerPanelSidePadding + 2 * NativeComposerEditMargin;
        return std::max(0, composerWidth - leftControls - rightControls -
                           (workspaceButton ? NativeComposerWorkspaceButtonWidth + 6 + 36 : 0));
    }
    return std::max(0, composerWidth - 2 * NativeComposerPanelSidePadding - 2 * NativeComposerEditMargin);
}

inline bool NativeComposerShouldExpand(int textWidth, int compactTextWidth, bool hasNewline,
                                       bool hasAttachments, bool wasExpanded) noexcept
{
    if (hasNewline || hasAttachments) return true;
    const int collapseThreshold = std::max(0, compactTextWidth - NativeComposerExpandHysteresis);
    return textWidth > (wasExpanded ? collapseThreshold : compactTextWidth);
}

inline int NativeComposerToolbarTop(int bodyY, int bodyHeight, bool expanded = false) noexcept
{
    return bodyY + bodyHeight - NativeComposerBottomInset - NativeComposerPanelBottomPaddingFor(expanded) -
           NativeComposerToolbarHeight;
}

inline int NativeComposerRelayoutDamageTop(int bodyTop, int oldPanelTop, int newPanelTop) noexcept
{
    return std::max(bodyTop, std::min(oldPanelTop, newPanelTop) - NativeComposerAbovePanelDamageOffset);
}

struct NativeChatColumnLayout
{
    int left = 0;
    int width = 0;
};

inline NativeChatColumnLayout NativeComposerBounds(int chatLeft, int chatWidth) noexcept
{
    const int width = std::max(0, chatWidth);
    const int inset = std::min(NativeComposerSideInset, width / 2);
    const int availableWidth = std::max(0, width - inset * 2);
    // Maya Web keeps its composer at 768 px on wide screens. Center that dock
    // within the chat column, while letting it shrink with narrower windows.
    const int composerWidth = std::min(availableWidth, NativeComposerMaxWidth);
    const int centerOffset = (availableWidth - composerWidth) / 2;
    return {chatLeft + inset + centerOffset, composerWidth};
}

struct NativeComposerPanelLayout
{
    int left = 0;
    int top = 0;
    int right = 0;
    int bottom = 0;
};

inline NativeComposerPanelLayout NativeComposerPanelFor(int chatLeft, int chatWidth, int bodyY,
                                                         int bodyHeight, int inputHeight,
                                                         bool expanded = false,
                                                         int singleLineHeight = NativeComposerInputMinHeight,
                                                         bool workspaceButton = false) noexcept
{
    const auto composer = NativeComposerBounds(chatLeft, chatWidth);
    const int composerWidth = composer.width;
    const int dockTop = NativeComposerDockTop(bodyY, bodyHeight, inputHeight, composerWidth, expanded,
                                               singleLineHeight, workspaceButton);
    return {composer.left, dockTop - NativeComposerPanelTopPaddingFor(expanded),
            composer.left + composerWidth, bodyY + bodyHeight - NativeComposerBottomInset};
}

inline NativeComposerPanelLayout NativeComposerReasoningPopoverFor(int composerLeft, int composerWidth,
                                                                      int composerPanelTop, int effortCount,
                                                                      int bodyTop) noexcept
{
    const int availableWidth = std::max(0, composerWidth - 24);
    const int desiredWidth = std::max(0, effortCount) * NativeComposerReasoningSegmentWidth + 12;
    const int width = std::min(availableWidth, desiredWidth);
    const int minLeft = composerLeft + std::min(12, std::max(0, composerWidth - width));
    const int maxLeft = composerLeft + std::max(12, composerWidth - width - 12);
    const int left = std::clamp(composerLeft + composerWidth - 44 - width, minLeft, maxLeft);
    const int top = std::max(bodyTop, composerPanelTop - NativeComposerReasoningPopoverGap -
                                      NativeComposerReasoningPopoverHeight);
    return {left, top, left + width, top + NativeComposerReasoningPopoverHeight};
}

inline int NativeComposerReasoningSegmentWidthFor(int popoverWidth, int effortCount) noexcept
{
    if (effortCount <= 0) return 0;
    const int gaps = (effortCount - 1) * 4;
    const int innerWidth = std::max(0, popoverWidth - 2 * NativeComposerReasoningPopoverPadding - gaps);
    return innerWidth / effortCount;
}

inline NativeChatColumnLayout NativeChatColumnFor(int bodyLeft, int bodyWidth, int reservedLeft,
                                                    int maxWidth) noexcept
{
    const int totalWidth = std::max(0, bodyWidth);
    const int leftInset = std::min(totalWidth, std::max(0, reservedLeft));
    const int availableWidth = totalWidth - leftInset;
    const int width = std::min(availableWidth, std::max(0, maxWidth));
    return {bodyLeft + leftInset + (availableWidth - width) / 2, width};
}

inline int NativeComposerMinimumHeight(int lineHeight) noexcept
{
    return std::max(NativeComposerInputMinHeight,
                    std::max(16, lineHeight) + NativeComposerRowVerticalPadding);
}

inline int NativeComposerTextVerticalInset(int inputHeight, int lineHeight, bool multiline) noexcept
{
    const int height = std::max(0, inputHeight);
    const int rowHeight = std::max(16, lineHeight);
    if (multiline) return std::min(NativeComposerExpandedRowVerticalPadding / 2, std::max(0, height - rowHeight));
    return std::max(0, (height - rowHeight) / 2);
}

inline int NativeComposerMaximumHeight(int lineHeight, int availableHeight) noexcept
{
    const int minimumHeight = NativeComposerMinimumHeight(lineHeight);
    const int limit = std::max(minimumHeight, std::max(0, availableHeight) * 2 / 5);
    const int rowHeight = std::max(16, lineHeight);
    const int maximumRows = std::max(1, (limit - NativeComposerExpandedRowVerticalPadding) / rowHeight);
    return std::min(limit, std::max(minimumHeight,
                                    maximumRows * rowHeight + NativeComposerExpandedRowVerticalPadding));
}

inline bool NativeComposerDraftFits(int lines, int lineHeight, int inputHeight) noexcept
{
    const int rows = std::max(1, lines);
    const int rowHeight = std::max(16, lineHeight);
    const int padding = rows > 1 ? NativeComposerExpandedRowVerticalPadding : NativeComposerRowVerticalPadding;
    return static_cast<long long>(rows) * rowHeight + padding <= inputHeight + 2LL;
}

inline int NativeComposerHeight(int lines, bool multiline, int lineHeight, int availableHeight) noexcept
{
    const bool expanded = multiline || lines > 1;
    const int minimumHeight = NativeComposerMinimumHeight(lineHeight);
    const int limit = NativeComposerMaximumHeight(lineHeight, availableHeight);
    const int rowHeight = std::max(16, lineHeight);
    const int verticalPadding = expanded ? NativeComposerExpandedRowVerticalPadding : NativeComposerRowVerticalPadding;
    const int maxLines = std::max(1, (limit - verticalPadding) / rowHeight);
    const int visibleLines = std::clamp(lines, 1, maxLines);
    const int wanted = expanded
        ? std::max(minimumHeight, visibleLines * rowHeight + verticalPadding)
        : minimumHeight;
    return std::min(wanted, limit);
}
