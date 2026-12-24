#pragma once

#include "agent_video_tools.h"
#include <chrono>
#include <cmath>
#include <iomanip>
#include <locale>
#include <optional>
#include <regex>

namespace maya_agent_video
{
namespace fs = std::filesystem;
constexpr int DefaultFrames = 6;
constexpr int MaxFrames = 8;
constexpr size_t MaxFrameBytes = 2 * 1024 * 1024;
constexpr size_t MaxTotalBytes = 8 * 1024 * 1024;

struct Frame { double seconds; std::string jpeg; };

// Every child is created suspended and assigned to our own kill-on-close job.
// No shell, shared process, or temporary media file is involved.
inline std::string Capture(const fs::path &exe, const std::vector<std::wstring> &args,
                           size_t limit, const std::atomic_bool &cancelled)
{
    struct Handle {
        HANDLE h = nullptr;
        ~Handle() { if (h && h != INVALID_HANDLE_VALUE) CloseHandle(h); }
        void close() { if (h && h != INVALID_HANDLE_VALUE) CloseHandle(h); h = nullptr; }
    };
    SECURITY_ATTRIBUTES sa{sizeof(sa), nullptr, TRUE};
    Handle read, write, nul, job, process, thread;
    if (!CreatePipe(&read.h, &write.h, &sa, 0) || !SetHandleInformation(read.h, HANDLE_FLAG_INHERIT, 0))
        throw std::runtime_error("Could not create the video output pipe.");
    nul.h = CreateFileW(L"NUL", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                        &sa, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    job.h = CreateJobObjectW(nullptr, nullptr);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
    MEMORYSTATUSEX memory{}; memory.dwLength = sizeof(memory);
    constexpr SIZE_T reserve = 2ULL * 1024 * 1024 * 1024;
    constexpr SIZE_T cap = 512ULL * 1024 * 1024;
    if (!GlobalMemoryStatusEx(&memory) || memory.ullAvailPhys < reserve + 128ULL * 1024 * 1024)
        throw std::runtime_error("Not enough free system RAM for video decoding. Maya was left untouched.");
    const auto budget = static_cast<SIZE_T>((std::min)(static_cast<ULONGLONG>(cap), (memory.ullAvailPhys - reserve) / 2));
    limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE | JOB_OBJECT_LIMIT_PROCESS_MEMORY | JOB_OBJECT_LIMIT_JOB_MEMORY;
    limits.ProcessMemoryLimit = budget;
    limits.JobMemoryLimit = budget;
    if (nul.h == INVALID_HANDLE_VALUE || !job.h ||
        !SetInformationJobObject(job.h, JobObjectExtendedLimitInformation, &limits, sizeof(limits)))
        throw std::runtime_error("Could not isolate the video decoder.");

    SIZE_T size = 0;
    InitializeProcThreadAttributeList(nullptr, 1, 0, &size);
    std::vector<unsigned char> storage(size);
    auto attributes = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(storage.data());
    if (!size || !InitializeProcThreadAttributeList(attributes, 1, 0, &size))
        throw std::runtime_error("Could not prepare video decoder handles.");
    struct AttributeGuard { LPPROC_THREAD_ATTRIBUTE_LIST p; ~AttributeGuard() { DeleteProcThreadAttributeList(p); } } guard{attributes};
    HANDLE inherited[]{write.h, nul.h};
    if (!UpdateProcThreadAttribute(attributes, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
                                   inherited, sizeof(inherited), nullptr, nullptr))
        throw std::runtime_error("Could not restrict video decoder handles.");
    STARTUPINFOEXW si{};
    si.StartupInfo.cb = sizeof(si);
    si.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
    si.StartupInfo.hStdInput = nul.h; si.StartupInfo.hStdError = nul.h; si.StartupInfo.hStdOutput = write.h;
    si.lpAttributeList = attributes;
    auto command = maya_agent_mcp_stdio::QuoteWindowsArgument(exe.wstring());
    for (const auto &arg : args) command += L" " + maya_agent_mcp_stdio::QuoteWindowsArgument(arg);
    PROCESS_INFORMATION pi{};
    if (cancelled.load() || !CreateProcessW(exe.c_str(), command.data(), nullptr, nullptr, TRUE,
            CREATE_NO_WINDOW | CREATE_SUSPENDED | BELOW_NORMAL_PRIORITY_CLASS | EXTENDED_STARTUPINFO_PRESENT, nullptr, nullptr, &si.StartupInfo, &pi))
        throw std::runtime_error("Could not start the video decoder.");
    process.h = pi.hProcess; thread.h = pi.hThread;
    if (!AssignProcessToJobObject(job.h, process.h)) {
        TerminateProcess(process.h, 1); WaitForSingleObject(process.h, 5000);
        throw std::runtime_error("Could not isolate the video decoder process.");
    }
    if (ResumeThread(thread.h) == static_cast<DWORD>(-1))
        throw std::runtime_error("Could not resume the video decoder.");
    write.close(); thread.close();
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(30);
    std::string result;
    char buffer[32768];
    for (;;) {
        if (cancelled.load()) throw std::runtime_error("Video analysis was cancelled.");
        if (std::chrono::steady_clock::now() >= deadline) throw std::runtime_error("Video decoder timed out.");
        DWORD available = 0;
        if (!PeekNamedPipe(read.h, nullptr, 0, nullptr, &available, nullptr)) break;
        if (available) {
            DWORD got = 0;
            if (!ReadFile(read.h, buffer, (std::min)(available, DWORD(sizeof(buffer))), &got, nullptr))
                throw std::runtime_error("Could not read video decoder output.");
            if (got > limit - result.size()) throw std::runtime_error("Video decoder output exceeded its limit.");
            result.append(buffer, got);
        } else if (WaitForSingleObject(process.h, 10) == WAIT_OBJECT_0) {
            // The child has exited. Drain any final bytes before returning.
            if (!PeekNamedPipe(read.h, nullptr, 0, nullptr, &available, nullptr) || !available) break;
        }
    }
    if (WaitForSingleObject(process.h, 5000) != WAIT_OBJECT_0)
        throw std::runtime_error("Video decoder did not exit.");
    DWORD exitCode = 1;
    if (!GetExitCodeProcess(process.h, &exitCode) || exitCode != 0)
        throw std::runtime_error("FFmpeg could not read this video or seek to the requested frame.");
    return result;
}

inline bool Supported(const fs::path &path)
{
    auto ext = maya_agent_workspace::LowerAscii(path.extension().string());
    return ext == ".mp4" || ext == ".m4v" || ext == ".mov" || ext == ".mkv" || ext == ".webm" ||
           ext == ".avi" || ext == ".mpeg" || ext == ".mpg" || ext == ".3gp" || ext == ".ogv" || ext == ".ts";
}



inline std::string Seconds(double value)
{
    std::ostringstream s; s.imbue(std::locale::classic()); s << std::fixed << std::setprecision(3) << value;
    return s.str();
}

// Recognize explicit requests such as "at second 12", "at 12 seconds" or "00:12".
inline std::optional<double> RequestedSecond(const std::string &text)
{
    if (text.size() > 4096) return std::nullopt;
    static const std::regex seconds(R"(\b(?:at|around)\s+(?:the\s+)?(?:second|time)\s+(\d+(?:\.\d+)?)\b|\b(?:at|around)\s+(\d+(?:\.\d+)?)\s*(?:seconds?|secs?|s)\b|\b(?:second|timestamp)\s+(\d+(?:\.\d+)?)\b)", std::regex::icase);
    static const std::regex clock(R"(\b(?:(\d{1,2}):)?(\d{1,2}):([0-5]\d(?:\.\d+)?)\b)");
    std::smatch match;
    try {
        double value;
        if (std::regex_search(text, match, clock)) {
            value = (match[1].matched ? std::stod(match[1].str()) * 3600 : 0) +
                    std::stod(match[2].str()) * 60 + std::stod(match[3].str());
        } else if (std::regex_search(text, match, seconds)) {
            value = std::stod((match[1].matched ? match[1] : match[2].matched ? match[2] : match[3]).str());
        } else return std::nullopt;
        if (!std::isfinite(value) || value < 0 || value > 604800) return std::nullopt;
        return value;
    } catch (const std::exception &) { return std::nullopt; }
}

inline std::vector<Frame> Sample(const fs::path &file, int count, double start, double end,
                                 const std::atomic_bool &cancelled, const maya_agent_video_tools::Tools &tools,
                                 std::optional<double> point = std::nullopt)
{
    if (!tools) throw std::runtime_error("FFmpeg is not configured.");
    if (!Supported(file) || count < 1 || count > MaxFrames || !std::isfinite(start) || start < 0 ||
        !std::isfinite(end) || (end >= 0 && end <= start))
        throw std::runtime_error("Select a supported video and a valid time range and frame count.");
    // Keep the file stable while both decoders open it. Only read sharing is permitted.
    HANDLE source = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                                FILE_ATTRIBUTE_NORMAL, nullptr);
    if (source == INVALID_HANDLE_VALUE) throw std::runtime_error("Could not open the video for reading.");
    struct SourceGuard { HANDLE h; ~SourceGuard() { CloseHandle(h); } } sourceGuard{source};
    const auto &probe = tools.ffprobe;
    const auto &ffmpeg = tools.ffmpeg;
    const std::vector<std::wstring> inputOptions{L"-protocol_whitelist", L"file", L"-format_whitelist",
        L"mov,matroska,webm,avi,mpeg,mpegts,ogg"};
    auto probeArgs = std::vector<std::wstring>{L"-v", L"error"};
    probeArgs.insert(probeArgs.end(), inputOptions.begin(), inputOptions.end());
    for (const auto &a : {L"-show_entries", L"format=duration:stream=codec_type,duration", L"-of", L"json", L"-i"}) probeArgs.emplace_back(a);
    probeArgs.push_back(file.wstring());
    auto info = Json::parse(Capture(probe, probeArgs, 65536, cancelled), nullptr, false);
    if (!info.is_object() || !info.contains("streams") || !info["streams"].is_array())
        throw std::runtime_error("Could not read video metadata.");
    auto durationOf = [](const Json &obj) {
        if (!obj.is_object() || !obj.contains("duration")) return -1.0;
        try {
            const auto &v = obj["duration"];
            double d = v.is_number() ? v.get<double>() : v.is_string() ? std::stod(v.get<std::string>()) : -1.0;
            return std::isfinite(d) && d > 0 ? d : -1.0;
        } catch (...) { return -1.0; }
    };
    bool video = false; double duration = -1;
    for (const auto &stream : info["streams"]) {
        if (stream.is_object() && stream.value("codec_type", std::string()) == "video") {
            video = true; duration = durationOf(stream); break;
        }
    }
    if (!video) throw std::runtime_error("This file has no video stream.");
    if (duration <= 0 && info.contains("format")) duration = durationOf(info["format"]);
    if (duration <= 0 || start >= duration) throw std::runtime_error("The video duration or start time is unavailable.");
    const double stop = end < 0 ? duration : (std::min)(end, duration);
    if (stop <= start || (point && (!std::isfinite(*point) || *point < start || *point >= stop || count != 1)))
        throw std::runtime_error("The requested video time range is empty or outside the video.");
    std::vector<Frame> frames; size_t total = 0;
    for (int i = 0; i < count; ++i) {
        double at = point ? *point : start + (stop - start) * (i + 0.5) / count;
        const auto timestamp = Seconds(at);
        auto args = std::vector<std::wstring>{L"-nostdin", L"-hide_banner", L"-loglevel", L"error", L"-threads", L"2", L"-hwaccel", L"none", L"-filter_threads", L"1", L"-ss",
                                              std::wstring(timestamp.begin(), timestamp.end())};
        args.insert(args.end(), inputOptions.begin(), inputOptions.end());
        for (const auto &a : {L"-i"}) args.emplace_back(a);
        args.push_back(file.wstring());
        for (const auto &a : {L"-map", L"0:v:0", L"-frames:v", L"1", L"-an", L"-sn", L"-dn", L"-vf",
             L"scale='min(768,iw)':'min(768,ih)':force_original_aspect_ratio=decrease:force_divisible_by=2",
             L"-c:v", L"mjpeg", L"-q:v", L"3", L"-f", L"image2pipe", L"pipe:1"}) args.emplace_back(a);
        auto jpeg = Capture(ffmpeg, args, MaxFrameBytes, cancelled);
        // Seeking past the final decoded frame can return success with no output on short clips.
        // Retry at the beginning of the requested interval and label that time.
        if (jpeg.empty() && !point && at > start) {
            const auto retry = Seconds(start);
            args[11] = std::wstring(retry.begin(), retry.end());
            jpeg = Capture(ffmpeg, args, MaxFrameBytes, cancelled);
            at = start;
        }
        if (jpeg.size() < 4 || static_cast<unsigned char>(jpeg[0]) != 0xff || static_cast<unsigned char>(jpeg[1]) != 0xd8)
            throw std::runtime_error("FFmpeg returned no JPEG frame at " + timestamp + " seconds.");
        if (jpeg.size() > MaxTotalBytes - total) throw std::runtime_error("Sampled frames exceeded the image budget.");
        total += jpeg.size(); frames.push_back({at, std::move(jpeg)});
    }
    return frames;
}
} // namespace maya_agent_video
