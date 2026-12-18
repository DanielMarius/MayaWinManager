#pragma once

inline bool ChatScrollAtBottom(int minimum, int maximum, int position, unsigned page)
{
    if (maximum <= minimum) return true;
    if (page == 0) return position >= maximum;
    return position >= maximum - static_cast<int>(page) + 1;
}

inline bool ChatScrollEndIsVisible(int lastVisibleCharacter, int documentLength) noexcept
{
    if (documentLength <= 0) return true;
    if (lastVisibleCharacter < 0) return false;
    // Rich Edit reports a character position rather than a scrollbar page index.
    // Allow the final paragraph mark and CR/LF pair at the end of the document.
    return lastVisibleCharacter >= documentLength - 4;
}

inline bool ChatRenderShouldFollowBottom(bool force, bool sameConversation, bool alreadyAtBottom,
                                         bool followLatest = true) noexcept
{
    return force || !sameConversation || alreadyAtBottom || (sameConversation && followLatest);
}

inline bool ChatShouldFollowLatestDuringStream(bool currentConversationStreaming,
                                               bool alreadyAtBottom,
                                               bool followLatest = true) noexcept
{
    // Keep the active answer pinned while follow mode is on. A deliberate scroll
    // away from the tail pauses following until the user returns to the bottom.
    return alreadyAtBottom || (currentConversationStreaming && followLatest);
}

inline bool ChatShouldRestoreLatestAfterTranscriptMutation(bool currentConversationStreaming,
                                                            bool alreadyAtBottom,
                                                            bool followLatest = true) noexcept
{
    // A disclosure edit changes the height of content before the tail. Preserve
    // the latest view when it was visible or the reader is following the stream.
    return ChatShouldFollowLatestDuringStream(currentConversationStreaming, alreadyAtBottom, followLatest);
}

inline bool ChatFollowLatestAfterTranscriptScroll(bool userInitiated, bool alreadyAtBottom,
                                                 bool previousFollowLatest) noexcept
{
    // Programmatic tail scrolling must not be mistaken for a user's decision to
    // pause follow mode; Rich Edit can report a transient non-bottom position.
    return userInitiated ? alreadyAtBottom : previousFollowLatest;
}

inline bool ChatDeferredFollowShouldRun(bool chatPage, bool sameConversation,
                                        bool followLatest) noexcept
{
    return chatPage && sameConversation && followLatest;
}

inline int ChatScrollPositionForAnchor(int currentScrollY, int anchorYBefore, int anchorYAfter) noexcept
{
    const long long adjusted = static_cast<long long>(currentScrollY) + anchorYAfter - anchorYBefore;
    return adjusted <= 0 ? 0 : adjusted > 2147483647LL ? 2147483647 : static_cast<int>(adjusted);
}
