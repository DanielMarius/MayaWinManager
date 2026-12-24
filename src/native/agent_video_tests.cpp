#include "agent_video.h"
#include "agent_video_plugin.h"
#include <iostream>

static void Check(bool value, const char *message)
{
    if (!value) throw std::runtime_error(message);
}
int wmain(int argc, wchar_t **argv)
{
    try {
        using namespace maya_agent_video;
        Check(Seconds(1.25) == "1.250", "seconds");
        Check(Supported("clip.mp4") && !Supported("clip.m3u8"), "formats");
        Check(RequestedSecond("What is at second 12?") == 12, "second");
        Check(RequestedSecond("Show me at 12.5 seconds") == 12.5, "decimal");
        Check(RequestedSecond("What happens at 01:12?") == 72, "clock");
        Check(!RequestedSecond("Describe the whole video"), "no timestamp");
        maya_agent_video_tools::ValidateTool("video_tools_configure", Json{{"folder", ""}});
        bool rejected = false;
        try { maya_agent_video_tools::ValidateTool("video_tools_install", Json{{"unexpected", 1}}); }
        catch (const std::exception &) { rejected = true; }
        Check(rejected, "tool validation");
        if (argc == 1) { std::cout << "Video policy checks passed.\n"; return 0; }
        Check(argc == 3, "usage: video-tests video-file ffmpeg-bin");
        const std::filesystem::path file(argv[1]);
        const auto tools = maya_agent_video_tools::InDirectory(argv[2]);
        Check(static_cast<bool>(tools), "FFmpeg tools unavailable");
        std::atomic_bool cancelled{false};
        const auto frames = Sample(file, 4, 0, 3, cancelled, tools);
        Check(frames.size() == 4, "frame count");
        for (size_t i = 0; i < frames.size(); ++i) {
            Check(frames[i].seconds == (i + 0.5) * 0.75, "frame time");
            Check(frames[i].jpeg.size() > 4 && static_cast<unsigned char>(frames[i].jpeg[0]) == 0xff &&
                  static_cast<unsigned char>(frames[i].jpeg[1]) == 0xd8, "JPEG");
        }
        Check(frames.front().jpeg != frames.back().jpeg, "distinct video frames");
        const auto at = Sample(file, 1, 0, -1, cancelled, tools, 1.25);
        Check(at.size() == 1 && at[0].seconds == 1.25, "point seek");
        auto fails = [&](int count, double start, double end) {
            try { (void)Sample(file, count, start, end, cancelled, tools); return false; }
            catch (const std::exception &) { return true; }
        };
        Check(fails(9, 0, -1) && fails(0, 0, -1) && fails(1, 2, 1) && fails(1, 30, -1), "bounds");
        cancelled = true;
        Check(fails(1, 0, -1), "cancellation");
        std::cout << "Video frame sampling, point seek, bounds and cancellation passed.\n";
        return 0;
    } catch (const std::exception &error) { std::cerr << error.what() << "\n"; return 1; }
}
