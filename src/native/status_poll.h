#pragma once

enum class NativeApiConnection { CONNECTING, READY, API_KEY, UNREACHABLE };

template <typename JsonValue>
inline unsigned NativeMetricsHttpStatusOrZero(const JsonValue &value)
{
    if (!value.is_object()) return 0u;
    const auto status = value.find("http_status");
    if (status == value.end() || !status->is_number_integer()) return 0u;
    const auto code = status->get<long long>();
    return code > 0 && code <= 999 ? static_cast<unsigned>(code) : 0u;
}

template <typename JsonValue>
inline bool NativeMetricsPayloadIsObject(const JsonValue &value)
{
    return value.is_object();
}

constexpr NativeApiConnection NativeApiConnectionAfterSuccess() noexcept
{
    return NativeApiConnection::READY;
}

constexpr NativeApiConnection NativeApiConnectionAfterFailure(NativeApiConnection previous,
                                                               unsigned failures,
                                                               bool unauthorized) noexcept
{
    if (unauthorized) return NativeApiConnection::API_KEY;
    return failures >= 3 ? NativeApiConnection::UNREACHABLE : previous;
}

inline NativeApiConnection NativeApiConnectionAfterMetricsPoll(NativeApiConnection previous,
                                                                unsigned &failures,
                                                                unsigned httpStatus,
                                                                bool success) noexcept
{
    if (success)
    {
        failures = 0;
        return NativeApiConnection::READY;
    }
    if (httpStatus == 401) return NativeApiConnection::API_KEY;
    if (failures < 3) ++failures;
    return NativeApiConnectionAfterFailure(previous, failures, false);
}

constexpr const wchar_t *NativeApiConnectionText(NativeApiConnection connection) noexcept
{
    switch (connection)
    {
    case NativeApiConnection::API_KEY: return L"API key needed";
    case NativeApiConnection::UNREACHABLE: return L"Server not reachable";
    case NativeApiConnection::CONNECTING: return L"Connecting…";
    default: return L"";
    }
}

constexpr bool NativeStatusUiNeedsRefresh(bool healthChanged, bool serverRecovered, bool modelChanged) noexcept
{
    return healthChanged || serverRecovered || modelChanged;
}

constexpr unsigned NativeStatusPollIntervalMs(bool minimized) noexcept
{
    // Health is stable configuration/status data. Poll it less aggressively than live metrics
    // so routine checks do not compete with chat interaction or create needless UI churn.
    return minimized ? 30000u : 10000u;
}

constexpr unsigned NativeMetricsPollIntervalMs(bool minimized, bool monitor, bool offline,
                                               bool monitorVisible = true, bool requestActive = false) noexcept
{
    if (minimized) return offline ? 30000u : 5000u;
    // Keep Monitor repaint work out of a one-second loop, including while Maya is active.
    // The metrics worker remains single-flight, so polls never queue.
    if (monitor) return monitorVisible && !offline ? 2000u : monitorVisible ? 2000u : 5000u;
    return 10000u;
}

constexpr unsigned NativeMetricsRequestTimeoutMs = 3000u;
constexpr unsigned NativeStatusRequestTimeoutMs = 3000u;
constexpr unsigned NativeChatMetricsPollIntervalMs = 5000u;

constexpr bool NativeJobShowsProgress(bool backgroundPoll, bool routineRefresh = false) noexcept
{
    return !backgroundPoll && !routineRefresh;
}

constexpr bool NativePollShowsError(bool backgroundPoll, bool routinePoll = false) noexcept
{
    return !backgroundPoll && !routinePoll;
}

constexpr bool NativePollInvalidatesWindow(bool backgroundPoll, bool routineRefresh = false,
                                          bool chatPage = false, bool controlOnlyRefresh = false) noexcept
{
    // Chat streams and child controls repaint themselves. Redrawing the full parent
    // over the composer makes typing look like a page refresh.
    return !backgroundPoll && !routineRefresh && !chatPage && !controlOnlyRefresh;
}
