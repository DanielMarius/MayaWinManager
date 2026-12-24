#pragma once

#include "agent_video_tools.h"

namespace maya_agent_video_tools
{
inline bool IsTool(const std::string &name)
{
    return name == "video_tools_status" || name == "video_tools_configure" || name == "video_tools_install";
}
inline Json ToolSchemas()
{
    Json schemas = Json::array();
    const auto add = [&](const char *name, const char *description, Json props, Json required) {
        schemas.push_back({{"type", "function"}, {"function", {{"name", name}, {"description", description},
            {"parameters", {{"type", "object"}, {"properties", props}, {"required", required}, {"additionalProperties", false}}}}}});
    };
    add("video_tools_status", "Inspect FFmpeg configuration and availability without changing anything.", Json::object(), Json::array());
    add("video_tools_configure", "Set the absolute folder containing ffmpeg.exe and ffprobe.exe. An empty folder selects automatic discovery. Requires approval.",
        Json{{"folder", {{"type", "string"}, {"maxLength", 32767}}}}, Json::array({"folder"}));
    add("video_tools_install", "Install the pinned, SHA-256 verified CPU FFmpeg package into the Manager video plugin directory. Requires approval.",
        Json::object(), Json::array());
    return schemas;
}
inline void ValidateTool(const std::string &name, const Json &args)
{
    if (!IsTool(name) || !args.is_object()) throw std::runtime_error("Invalid video tool request.");
    if (name == "video_tools_configure") {
        if (args.size() != 1 || !args.contains("folder") || !args["folder"].is_string() ||
            args["folder"].get_ref<const std::string &>().size() > 32767 ||
            args["folder"].get_ref<const std::string &>().find('\0') != std::string::npos)
            throw std::runtime_error("Provide one absolute FFmpeg folder, or an empty string for automatic discovery.");
    } else if (!args.empty()) throw std::runtime_error("This video tool takes no arguments.");
}
inline Json Status(const fs::path &plugin)
{
    Json result{{"plugin", Utf8(plugin.wstring())}, {"available", false}, {"configured_folder", Utf8(ConfiguredBin(plugin))}};
    const auto tools = Resolve(plugin, true);
    result["available"] = static_cast<bool>(tools);
    if (tools) { result["ffmpeg"] = Utf8(tools.ffmpeg.wstring()); result["ffprobe"] = Utf8(tools.ffprobe.wstring()); result["managed"] = tools.managed; }
    result["decoder"] = "CPU only, up to 2 decoder threads, bounded system RAM";
    return result;
}
} // namespace maya_agent_video_tools
