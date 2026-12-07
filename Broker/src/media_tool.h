#pragma once

#include "../../src/config.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>

namespace maya_broker {

struct MediaRequest {
    std::string mode;
    Json payload = Json::object();
};

inline bool MediaShouldOffloadWeightsToCpu(const MediaRequest& request) noexcept {
    return request.mode == "video";
}

inline bool MediaTextSafe(const std::string& value, size_t maximum, bool allowLineBreaks = false) noexcept {
    return !value.empty() && value.size() <= maximum &&
        std::none_of(value.begin(), value.end(), [allowLineBreaks](unsigned char c) {
            return c == 0 || (!allowLineBreaks && (c == '\r' || c == '\n'));
        });
}

inline bool MediaBase64PayloadValid(std::string_view value) noexcept {
    if (value.empty()) return false;
    size_t padding = 0;
    while (padding < value.size() && value[value.size() - padding - 1] == '=') ++padding;
    if (padding > 2) return false;
    const auto dataBytes = value.size() - padding;
    const auto remainder = dataBytes % 4;
    if (remainder == 1) return false;
    if (padding && (value.size() % 4 != 0 ||
        (padding == 1 && remainder != 3) || (padding == 2 && remainder != 2))) return false;
    return std::all_of(value.begin(), value.begin() + static_cast<std::ptrdiff_t>(dataBytes), [](unsigned char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
               (c >= '0' && c <= '9') || c == '+' || c == '/';
    });
}

inline std::string MediaString(const Json& object, const char* key, size_t maximum,
                               bool required = false, const std::string& fallback = {},
                               bool allowLineBreaks = false) {
    if (!object.contains(key)) {
        if (required) throw std::runtime_error(std::string("Missing required media field: ") + key);
        return fallback;
    }
    if (!object[key].is_string()) throw std::runtime_error(std::string("Media field must be text: ") + key);
    auto value = object[key].get<std::string>();
    if (value.empty() && !required) return fallback;
    if (!MediaTextSafe(value, maximum, allowLineBreaks)) throw std::runtime_error(std::string("Media field is empty, oversized or contains invalid control text: ") + key);
    return value;
}

inline int MediaInteger(const Json& object, const char* key, int fallback, int minimum, int maximum) {
    if (!object.contains(key)) return fallback;
    if (!object[key].is_number_integer()) throw std::runtime_error(std::string("Media field must be an integer: ") + key);
    const auto value = object[key].get<int64_t>();
    if (value < minimum || value > maximum) throw std::runtime_error(std::string("Media field is outside its supported range: ") + key);
    return static_cast<int>(value);
}

inline Json MediaModelSelection(const Json& args) {
    if (!args.contains("model") || !args["model"].is_object())
        throw std::runtime_error("Choose a compatible media model from the Broker catalog first.");
    const auto& model = args["model"];
    const auto recipe = MediaString(model, "recipe", 128, true);
    if (std::any_of(recipe.begin(), recipe.end(), [](unsigned char c) {
            return !((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                     (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.');
        }))
        throw std::runtime_error("The selected media recipe ID is invalid.");
    if (!model.contains("models") || !model["models"].is_object() || model["models"].empty() ||
        model["models"].size() > 32)
        throw std::runtime_error("Select compatible component files for this recipe.");
    Json files = Json::object();
    for (auto it = model["models"].begin(); it != model["models"].end(); ++it) {
        if (it.key().empty() || it.key().size() > 64 ||
            std::any_of(it.key().begin(), it.key().end(), [](unsigned char c) {
                return !((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                         (c >= '0' && c <= '9') || c == '_');
            }) || !it.value().is_string())
            throw std::runtime_error("The selected media component mapping is invalid.");
        const auto fileId = it.value().get<std::string>();
        if (!MediaTextSafe(fileId, 1024)) throw std::runtime_error("A selected media file ID is invalid.");
        files[it.key()] = fileId;
    }
    return Json{{"recipe", recipe}, {"models", std::move(files)}};
}

inline Json MediaLoras(const Json& args) {
    if (!args.contains("loras")) return Json::array();
    if (!args["loras"].is_array() || args["loras"].size() > 8)
        throw std::runtime_error("Choose at most eight LoRA files from the Broker catalog.");
    Json result = Json::array();
    for (const auto& item : args["loras"]) {
        if (!item.is_object() || !item.contains("file_id") || !item["file_id"].is_string())
            throw std::runtime_error("Each LoRA needs a selected catalog file ID.");
        const auto fileId = item["file_id"].get<std::string>();
        if (!MediaTextSafe(fileId, 1024)) throw std::runtime_error("A LoRA file ID is invalid.");
        double multiplier = 1.0;
        if (item.contains("multiplier")) {
            if (!item["multiplier"].is_number()) throw std::runtime_error("LoRA multiplier must be numeric.");
            multiplier = item["multiplier"].get<double>();
            if (!std::isfinite(multiplier) || multiplier < -4.0 || multiplier > 4.0)
                throw std::runtime_error("LoRA multiplier must be between -4 and 4.");
        }
        result.push_back(Json{{"path", fileId}, {"multiplier", multiplier}});
    }
    return result;
}

inline MediaRequest ParseMediaRequest(const Json& args) {
    if (!args.is_object()) throw std::runtime_error("media_generation arguments must be an object.");
    MediaRequest result;
    result.mode = MediaString(args, "mode", 8, false, "image");
    if (result.mode != "image" && result.mode != "video")
        throw std::runtime_error("Media mode must be image or video.");
    const auto prompt = MediaString(args, "prompt", 8192, true, {}, true);
    const auto negative = MediaString(args, "negative_prompt", 8192, false, {}, true);
    const int width = MediaInteger(args, "width", 1024, 64, 2048);
    const int height = MediaInteger(args, "height", 1024, 64, 2048);
    if (width % 8 || height % 8) throw std::runtime_error("Image dimensions must be multiples of 8.");
    const int seed = MediaInteger(args, "seed", -1, -1, INT32_MAX);
    const int steps = MediaInteger(args, "steps", 28, 1, 100);
    Json sample{{"sample_steps", steps}};
    if (args.contains("sample_method"))
        sample["sample_method"] = MediaString(args, "sample_method", 64, true);
    if (args.contains("scheduler"))
        sample["scheduler"] = MediaString(args, "scheduler", 64, true);

    result.payload = Json{{"prompt", prompt}, {"negative_prompt", negative},
                          {"width", width}, {"height", height}, {"seed", seed},
                          {"sample_params", sample}, {"model", MediaModelSelection(args)},
                          {"lora", MediaLoras(args)},
                          {"output_format", result.mode == "image" ? "png" : "webm"}};
    if (result.mode == "image") result.payload["batch_count"] = 1;
    else {
        result.payload["video_frames"] = MediaInteger(args, "video_frames", 33, 5, 81);
        result.payload["fps"] = MediaInteger(args, "fps", 16, 1, 60);
    }

    constexpr char imageField[] = "init_image_data_url";
    if (args.contains(imageField)) {
        auto image = MediaString(args, imageField, 24 * 1024 * 1024, true);
        const auto comma = image.find(",");
        const auto allowedMime = image.rfind("data:image/png;base64,", 0) == 0 ||
                                 image.rfind("data:image/jpeg;base64,", 0) == 0 ||
                                 image.rfind("data:image/webp;base64,", 0) == 0;
        if (!allowedMime || comma == std::string::npos ||
            !MediaBase64PayloadValid(std::string_view(image).substr(comma + 1)))
            throw std::runtime_error("Input images must be base64 image data URLs; local paths and remote URLs are not accepted.");
        const auto remainder = (image.size() - comma - 1) % 4;
        if (remainder == 2) image += "==";
        else if (remainder == 3) image += '=';
        result.payload["init_image"] = std::move(image);
    }
    return result;
}

inline Json MediaGenerationToolDefinition() {
    return Json{{"name", "media_generation"},
        {"description", "Generate one image or short video using a compatible recipe and files shown by media_catalog. Broker enables MAYA_DS4_SLOT_KEEP=1 only in its private Maya profile so matching DeepSeek conversation slots may restore from disk after reload; this is not an in-memory KV snapshot. Maya's built-in MCP loop keeps the current request and continues after the tool result; direct API clients must retain and replay their own history. Maya's current MCP adapter converts returned image content to text. For a generated still image, Broker can run a separate, tool-free local Maya vision request when the active model reports vision enabled, then append that description to the MCP result. The original agent turn receives text, not the image pixels, and may need to read its prompt again after the separate request. If vision is off or the review fails, the result says so. Video-frame inspection is not available; videos remain in the gallery for manual review."},
        {"inputSchema", Json{
            {"type", "object"},
            {"properties", Json{
                {"mode", Json{{"type", "string"}, {"enum", Json::array({"image", "video"})}}},
                {"prompt", Json{{"type", "string"}, {"maxLength", 8192}}},
                {"negative_prompt", Json{{"type", "string"}, {"maxLength", 8192}}},
                {"model", Json{{"type", "object"}, {"description", "Selected catalog recipe and opaque model-files IDs."},
                    {"properties", Json{
                        {"recipe", Json{{"type", "string"}}},
                        {"models", Json{{"type", "object"}, {"additionalProperties", Json{{"type", "string"}}}}}
                    }}, {"required", Json::array({"recipe", "models"})}}},
                {"loras", Json{{"type", "array"}, {"maxItems", 8}, {"items", Json{{"type", "object"},
                    {"properties", Json{{"file_id", Json{{"type", "string"}}},
                                         {"multiplier", Json{{"type", "number"}, {"minimum", -4}, {"maximum", 4}}}}},
                    {"required", Json::array({"file_id"})}}}}},
                {"width", Json{{"type", "integer"}, {"minimum", 64}, {"maximum", 2048}, {"multipleOf", 8}}},
                {"height", Json{{"type", "integer"}, {"minimum", 64}, {"maximum", 2048}, {"multipleOf", 8}}},
                {"seed", Json{{"type", "integer"}, {"minimum", -1}}},
                {"steps", Json{{"type", "integer"}, {"minimum", 1}, {"maximum", 100}}},
                {"sample_method", Json{{"type", "string"}}},
                {"scheduler", Json{{"type", "string"}}},
                {"video_frames", Json{{"type", "integer"}, {"minimum", 5}, {"maximum", 81}}},
                {"fps", Json{{"type", "integer"}, {"minimum", 1}, {"maximum", 60}}},
                {"init_image_data_url", Json{{"type", "string"}, {"maxLength", 25165824},
                    {"description", "Optional base64 image data URL; filesystem paths and external URLs are not accepted."}}}
            }},
            {"required", Json::array({"prompt", "model"})},
            {"additionalProperties", false}
        }}
    };
}

inline Json MediaCatalogToolDefinition() {
    return Json{{"name", "media_catalog"},
        {"description", "List installed media recipes and their available model-file IDs before calling media_generation. Maya must be idle. Broker temporarily unloads and reloads Maya to inspect the native media catalog; Maya's built-in MCP loop retains its current request history while this tool runs."},
        {"inputSchema", Json{{"type", "object"}, {"properties", Json::object()},
            {"additionalProperties", false}}}};
}

} // namespace maya_broker
