#pragma once

// WinHTTP WebSocket connection to the verified, session-owned loopback browser.
#include <winsock2.h>
#include <winhttp.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>

namespace maya_agent_browser
{
class LocalWebSocket
{
public:
    LocalWebSocket() = default;
    ~LocalWebSocket()
    {
        if (socket_) WinHttpCloseHandle(socket_);
        if (connection_) WinHttpCloseHandle(connection_);
        if (session_) WinHttpCloseHandle(session_);
    }
    LocalWebSocket(const LocalWebSocket &) = delete;
    LocalWebSocket &operator=(const LocalWebSocket &) = delete;

    void Connect(unsigned short port, const std::string &path, const std::atomic_bool *cancelled, HANDLE job)
    {
        if (session_ || !port || !job || path.empty() || path.find_first_of("\r\n ") != std::string::npos)
            throw std::runtime_error("Invalid private browser connection.");
        cancelled_ = cancelled;
        job_ = job; // Borrowed. This job contains only processes created by the browser session.
        session_ = WinHttpOpen(L"Maya Win-Manager Browser", WINHTTP_ACCESS_TYPE_NO_PROXY,
                               WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
        if (!session_ || !WinHttpSetTimeouts(session_, 5000, 5000, 5000, 5000))
            throw std::runtime_error("Could not open the private browser transport.");
        connection_ = WinHttpConnect(session_, L"127.0.0.1", port, 0);
        if (!connection_) throw std::runtime_error("Could not connect to the private browser.");
        const std::wstring widePath(path.begin(), path.end());
        HINTERNET request = WinHttpOpenRequest(connection_, L"GET", widePath.c_str(), nullptr,
            WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, 0);
        if (!request) throw std::runtime_error("Could not open the browser WebSocket request.");
        DWORD redirects = WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
        DWORD status = 0, size = sizeof(status);
        const bool upgraded = WinHttpSetOption(request, WINHTTP_OPTION_REDIRECT_POLICY, &redirects, sizeof(redirects)) &&
            WinHttpSetOption(request, WINHTTP_OPTION_UPGRADE_TO_WEB_SOCKET, nullptr, 0) &&
            WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
            WinHttpReceiveResponse(request, nullptr) &&
            WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                                WINHTTP_HEADER_NAME_BY_INDEX, &status, &size, WINHTTP_NO_HEADER_INDEX) && status == 101;
        if (upgraded) socket_ = WinHttpWebSocketCompleteUpgrade(request, 0);
        WinHttpCloseHandle(request);
        if (!socket_) throw std::runtime_error("The private browser refused the WebSocket handshake.");
    }

    void SendText(const std::string &message)
    {
        if (!socket_ || message.empty() || message.size() > MaxBytes)
            throw std::runtime_error("Invalid browser command.");
        Deadline guard(*this, GetTickCount64() + 20000);
        const auto error = WinHttpWebSocketSend(socket_, WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE,
            const_cast<char *>(message.data()), static_cast<DWORD>(message.size()));
        if (error != NO_ERROR) throw std::runtime_error("Could not send to the private browser.");
    }

    std::string ReceiveText(ULONGLONG deadline)
    {
        if (!socket_) throw std::runtime_error("The private browser is not connected.");
        Deadline guard(*this, deadline);
        std::string message;
        char buffer[16384];
        for (;;)
        {
            DWORD received = 0;
            WINHTTP_WEB_SOCKET_BUFFER_TYPE type = WINHTTP_WEB_SOCKET_CLOSE_BUFFER_TYPE;
            const auto error = WinHttpWebSocketReceive(socket_, buffer, sizeof(buffer), &received, &type);
            if (error != NO_ERROR) throw std::runtime_error("The private browser timed out or disconnected.");
            if (type != WINHTTP_WEB_SOCKET_UTF8_FRAGMENT_BUFFER_TYPE &&
                type != WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE)
                throw std::runtime_error("The private browser returned a non-text or closed message.");
            if (received > MaxBytes - message.size()) throw std::runtime_error("Browser response exceeded the size limit.");
            message.append(buffer, received);
            if (type == WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE) return message;
        }
    }

private:
    static constexpr std::size_t MaxBytes = 12 * 1024 * 1024;
    HINTERNET session_ = nullptr, connection_ = nullptr, socket_ = nullptr;
    HANDLE job_ = nullptr;
    const std::atomic_bool *cancelled_ = nullptr;

    // WinHTTP synchronous receive cannot be cancelled by closing its handle on
    // another thread. End only our private browser job on timeout or cancellation.
    class Deadline
    {
    public:
        Deadline(LocalWebSocket &owner, ULONGLONG until) : worker_([this, &owner, until] {
            std::unique_lock<std::mutex> lock(mutex_);
            while (!finished_)
            {
                if (GetTickCount64() >= until || (owner.cancelled_ && owner.cancelled_->load()))
                {
                    if (owner.job_) TerminateJobObject(owner.job_, ERROR_TIMEOUT);
                    return;
                }
                wake_.wait_for(lock, std::chrono::milliseconds(100), [this] { return finished_; });
            }
        }) {}
        ~Deadline()
        {
            { std::lock_guard<std::mutex> lock(mutex_); finished_ = true; }
            wake_.notify_one();
            worker_.join();
        }
        Deadline(const Deadline &) = delete;
        Deadline &operator=(const Deadline &) = delete;
    private:
        std::mutex mutex_;
        std::condition_variable wake_;
        bool finished_ = false;
        std::thread worker_;
    };
};
} // namespace maya_agent_browser
