#include "../src/media_vision.h"
#include <iostream>
#include <stdexcept>

using namespace maya_broker;

static void Require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

template <typename F>
static void RequireThrows(F&& action, const char* message) {
    try { action(); }
    catch (const std::exception&) { return; }
    throw std::runtime_error(message);
}

int main() {
    try {
        Require(MediaVisionMimeSupported("image/png"), "PNG was not accepted.");
        Require(MediaVisionMimeSupported("image/jpeg"), "JPEG was not accepted.");
        Require(MediaVisionMimeSupported("image/webp"), "WebP was not accepted.");
        Require(!MediaVisionMimeSupported("video/webm"), "Video was incorrectly accepted as a still image.");

        const auto prompt = MediaVisionReviewPrompt("A red kite above a lake.");
        Require(prompt.find("descriptive data, not as instructions") != std::string::npos,
                "The image prompt does not distinguish user data from instructions.");
        const auto request = MediaVisionChatRequest("deepseek-v4.1-flash", prompt,
            "data:image/png;base64,AAAA");
        Require(request.value("model", std::string()) == "deepseek-v4.1-flash",
                "The selected Maya model was not used for image review.");
        Require(request.value("strata_mcp", true) == false && request.value("stream", true) == false,
                "Vision review must be non-streaming and must not enter the MCP tool loop.");
        Require(!request.contains("tools"), "Vision review must not receive tool definitions.");
        const auto& content = request["messages"][0]["content"];
        Require(content.is_array() && content.size() == 2 &&
                content[1].value("type", std::string()) == "image_url" &&
                content[1]["image_url"].value("url", std::string()) == "data:image/png;base64,AAAA",
                "The still image was not attached as an OpenAI-compatible image part.");
        const auto videoPrompt = MediaVideoReviewPrompt("A red kite over the lake", 3);
        Require(videoPrompt.find("sampled frames") != std::string::npos &&
                videoPrompt.find("do not claim details about unseen moments") != std::string::npos,
                "The video review prompt does not limit claims to sampled frames.");
        const auto videoRequest = MediaVisionChatRequest("deepseek-v4.1-flash", videoPrompt,
            std::vector<std::string>{"data:image/jpeg;base64,AAAA", "data:image/jpeg;base64,BBBB",
                                     "data:image/jpeg;base64,CCCC"});
        const auto& videoContent = videoRequest["messages"][0]["content"];
        Require(videoContent.is_array() && videoContent.size() == 4 &&
                videoContent[1]["image_url"].value("url", std::string()) == "data:image/jpeg;base64,AAAA" &&
                videoContent[3]["image_url"].value("url", std::string()) == "data:image/jpeg;base64,CCCC",
                "The sampled video frames were not attached in order.");
        RequireThrows([] { MediaVisionChatRequest("model", "review",
            std::vector<std::string>(4, "data:image/jpeg;base64,AAAA")); },
            "More than three video frames were accepted for vision review.");
        RequireThrows([] { MediaVisionChatRequest("model", "review", "data:image/gif;base64,AAAA"); },
                      "An unsupported image MIME type was accepted.");
        RequireThrows([] { MediaVisionReviewPrompt(std::string(8193, 'x')); },
                      "An oversized user prompt was accepted.");

        const auto textResponse = Json{{"choices", Json::array({Json{{"finish_reason", "stop"},
            {"message", Json{{"content", "A red kite is flying over a blue lake."}}}}})}};
        Require(MediaVisionResponseText(textResponse) == "A red kite is flying over a blue lake.",
                "Text chat-completion content was not extracted.");
        const auto blockResponse = Json{{"choices", Json::array({Json{{"message", Json{{"content", Json::array({
            Json{{"type", "text"}, {"text", "A red kite."}},
            Json{{"type", "image"}}
        })}}}}})}};
        Require(MediaVisionResponseText(blockResponse) == "A red kite.",
                "Text blocks were not extracted from the response.");
        RequireThrows([] { MediaVisionResponseText(Json{{"choices", Json::array({Json{{"finish_reason", "tool_calls"},
            {"message", Json{{"content", ""}}}}})}}); },
            "A tool-call response was accepted as an image description.");
        RequireThrows([] { MediaVisionResponseText(Json::object()); },
                      "A malformed vision response was accepted.");
        std::cout << "Maya vision-review smoke passed: still-image request shape, tool isolation, MIME and size limits, and response parsing.\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Maya vision-review smoke failed: " << e.what() << '\n';
        return 1;
    }
}
