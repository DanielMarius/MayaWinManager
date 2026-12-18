#include "../src/media_tool_result.h"
#include <fstream>
#include <iostream>
#include <stdexcept>

using namespace maya_broker;

static void Require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

static void WriteFile(const broker_fs::path& path, const std::string& bytes) {
    std::ofstream file(path, std::ios::binary);
    if (!file || !file.write(bytes.data(), static_cast<std::streamsize>(bytes.size())))
        throw std::runtime_error("Could not create the synthetic gallery artifact.");
}

int main(int argc, char** argv) {
    try {
        if (argc != 2) throw std::runtime_error("Pass a synthetic data root under builds/.");
        const broker_fs::path dataRoot = Wide(argv[1]);
        const auto gallery = dataRoot / L"Broker" / L"gallery";
        broker_fs::create_directories(gallery);

        const std::string pngBytes("\x89PNG\r\n\x1a\n", 8);
        WriteFile(gallery / L"sample.png", pngBytes);
        const Json image = Json{{"id", "artifact_123"}, {"file", "sample.png"},
            {"mime_type", "image/png"}, {"size_bytes", pngBytes.size()}, {"prompt", "synthetic image"}};
        const auto imageResponse = BrokerMediaToolResult("request-1", image, dataRoot,
            "127.0.0.1:8082", 8082, "Vision review: a synthetic test image.");
        const auto& imageResult = imageResponse["result"];
        const auto& imageContent = imageResult["content"];
        Require(imageResponse.value("jsonrpc", std::string()) == "2.0" &&
                imageResponse["id"] == Json("request-1"), "JSON-RPC response identity was not preserved.");
        Require(imageContent.size() == 3 && imageContent[0].value("type", std::string()) == "text" &&
                imageContent[0].value("text", std::string()).find("Vision review:") != std::string::npos,
                "Image summary or vision-review text was missing.");
        if (!(imageContent[1].value("type", std::string()) == "image" &&
              imageContent[1].value("mimeType", std::string()) == "image/png" &&
              imageContent[1].value("data", std::string()) == "iVBORw0KGgo="))
            throw std::runtime_error("Small image block mismatch: " + imageContent.dump());
        Require(imageContent[2].value("type", std::string()) == "resource_link" &&
                imageContent[2].value("uri", std::string()) ==
                    "http://127.0.0.1:8082/broker/artifacts/artifact_123",
                "Image gallery resource link was malformed.");
        Require(imageResult["structuredContent"] == image,
                "Structured artifact metadata was not preserved.");

        auto oversized = image;
        oversized["size_bytes"] = BrokerMcpInlineImageLimit + 1;
        const auto oversizedResponse = BrokerMediaToolResult("request-2", oversized, dataRoot,
            "127.0.0.1:8082", 8082, "");
        Require(oversizedResponse["result"]["content"].size() == 2 &&
                oversizedResponse["result"]["content"][0].value("text", std::string()).find("12 MiB") != std::string::npos,
                "Oversized image did not fall back to a gallery link with an explanatory note.");

        auto mismatched = image;
        mismatched["size_bytes"] = pngBytes.size() + 1;
        const auto mismatchedResponse = BrokerMediaToolResult("request-3", mismatched, dataRoot,
            "127.0.0.1:8082", 8082, "");
        Require(mismatchedResponse["result"]["content"].size() == 2 &&
                mismatchedResponse["result"]["content"][0].value("text", std::string()).find("mismatched") != std::string::npos,
                "Image bytes were attached despite a gallery metadata size mismatch.");

        WriteFile(gallery / L"sample.avi", "AVI");
        const Json video = Json{{"id", "artifact_video"}, {"file", "sample.avi"},
            {"mime_type", "video/x-msvideo"}, {"size_bytes", 3}};
        const auto videoResponse = BrokerMediaToolResult("request-4", video, dataRoot,
            "evil.example/path", 8082, "Video frames reviewed.");
        const auto& videoContent = videoResponse["result"]["content"];
        Require(videoContent.size() == 2 && videoContent[0].value("type", std::string()) == "text" &&
                videoContent[1].value("type", std::string()) == "resource_link" &&
                videoContent[1].value("mimeType", std::string()) == "video/x-msvideo" &&
                videoContent[1].value("uri", std::string()) ==
                    "http://127.0.0.1:8082/broker/artifacts/artifact_video",
                "Video result did not preserve the review and safely fall back to the local gallery link.");

        auto unsafe = image;
        unsafe["file"] = "../outside.png";
        const auto unsafeResponse = BrokerMediaToolResult("request-5", unsafe, dataRoot,
            "127.0.0.1:8082", 8082, "");
        Require(unsafeResponse["result"]["content"].size() == 2 &&
                unsafeResponse["result"]["content"][0].value("text", std::string()).find("unsafe") != std::string::npos,
                "Unsafe gallery path was embedded in the MCP result.");

        std::cout << "Maya Broker media-result smoke passed: inline image, vision text, video resource, metadata, size mismatch, limit, and unsafe path cases.\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Maya Broker media-result smoke failed: " << e.what() << '\n';
        return 1;
    }
}
