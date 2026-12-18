#include "../src/http_server.h"
#include "../src/maya_control.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <mutex>
#include <stdexcept>

using namespace maya_broker;

static void Require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

static void FourCc(std::vector<std::uint8_t>& bytes, const char* text) {
    bytes.insert(bytes.end(), text, text + 4);
}

static void Put32(std::vector<std::uint8_t>& bytes, std::uint32_t value) {
    for (unsigned shift = 0; shift < 32; shift += 8)
        bytes.push_back(static_cast<std::uint8_t>(value >> shift));
}

static void Patch32(std::vector<std::uint8_t>& bytes, std::size_t offset, std::uint32_t value) {
    for (unsigned shift = 0; shift < 32; shift += 8)
        bytes[offset + shift / 8] = static_cast<std::uint8_t>(value >> shift);
}

static std::vector<std::uint8_t> MakeAvi() {
    std::vector<std::uint8_t> bytes;
    FourCc(bytes, "RIFF"); Put32(bytes, 0); FourCc(bytes, "AVI ");
    FourCc(bytes, "LIST"); Put32(bytes, 0); FourCc(bytes, "movi");
    for (std::uint8_t frame = 1; frame <= 5; ++frame) {
        FourCc(bytes, "00dc"); Put32(bytes, 6);
        bytes.insert(bytes.end(), {0xff, 0xd8, frame, 0xa0, 0xff, 0xd9});
    }
    Patch32(bytes, 16, static_cast<std::uint32_t>(bytes.size() - 20));
    Patch32(bytes, 4, static_cast<std::uint32_t>(bytes.size() - 8));
    return bytes;
}

static void WriteBinary(const std::filesystem::path& path, const void* data, size_t size) {
    std::ofstream file(path, std::ios::binary | std::ios::out);
    if (!file || !file.write(static_cast<const char*>(data), static_cast<std::streamsize>(size)))
        throw std::runtime_error("A synthetic vision-review media fixture could not be written.");
}

int main() {
    HttpServer server;
    try {
        std::mutex captureMutex;
        std::vector<Json> requests;
        std::vector<std::wstring> paths;
        std::vector<std::string> authorizations;
        server.Start(L"127.0.0.1", 0, [&](HttpRequest&& request) {
            Json body = Json::parse(std::string(request.body.begin(), request.body.end()));
            const auto path = request.path;
            const auto auth = request.headers.find("authorization");
            {
                std::lock_guard<std::mutex> lock(captureMutex);
                requests.push_back(std::move(body));
                paths.push_back(path);
                authorizations.push_back(auth == request.headers.end() ? std::string() : auth->second);
            }
            HttpResponse response;
            response.body = Json{{"choices", Json::array({Json{{"finish_reason", "stop"},
                {"message", Json{{"content", "synthetic vision description"}}}}})}}.dump();
            return response;
        }, 1);

        const auto suffix = std::to_string(GetCurrentProcessId()) + "-" + std::to_string(GetTickCount64());
        const auto root = std::filesystem::current_path();
        const auto profilePath = root / ("maya-vision-handoff-" + suffix + ".json");
        const auto profileText = Json{{"host", "127.0.0.1"}, {"model_name", "synthetic-vision-model"},
            {"api_key", "synthetic-only-test-key"}, {"port", server.BoundPort()}}.dump();
        WriteBinary(profilePath, profileText.data(), profileText.size());
        Configuration config(root, profilePath, false);
        config.port = server.BoundPort();
        MayaControl maya(std::move(config), L"127.0.0.1", server.BoundPort());

        const auto imagePath = root / ("maya-vision-handoff-" + suffix + ".png");
        const std::string pngBytes("\x89PNG\r\n\x1a\n", 8);
        WriteBinary(imagePath, pngBytes.data(), pngBytes.size());
        Require(maya.ReviewImage(imagePath, "image/png", "Describe this synthetic image.") ==
                    "synthetic vision description",
                "Still-image vision review did not parse the mock Maya response.");

        const auto videoPath = root / ("maya-vision-handoff-" + suffix + ".avi");
        const auto avi = MakeAvi();
        WriteBinary(videoPath, avi.data(), avi.size());
        Require(maya.ReviewVideo(videoPath, "Describe these synthetic sampled frames.") ==
                    "synthetic vision description",
                "Video-frame vision review did not parse the mock Maya response.");

        std::lock_guard<std::mutex> lock(captureMutex);
        Require(requests.size() == 2 && paths.size() == 2 && authorizations.size() == 2,
                "The loopback mock did not capture both vision requests.");
        Require(paths[0] == L"/v1/chat/completions" && paths[1] == L"/v1/chat/completions",
                "Vision review used an unexpected API path.");
        Require(authorizations[0] == "Bearer synthetic-only-test-key" &&
                authorizations[1] == "Bearer synthetic-only-test-key",
                "The synthetic API key was not sent only to the loopback mock.");
        Require(requests[0].value("model", std::string()) == "synthetic-vision-model",
                "Still-image review did not use the selected Maya model.");
        const auto& stillContent = requests[0]["messages"][0]["content"];
        Require(stillContent.size() == 2 && stillContent[1].value("type", std::string()) == "image_url" &&
                stillContent[1]["image_url"].value("url", std::string()) == "data:image/png;base64,iVBORw0KGgo=",
                "Still-image review lost Base64 padding or sent different image bytes.");

        const auto& videoContent = requests[1]["messages"][0]["content"];
        Require(videoContent.size() == 4 &&
                videoContent[1]["image_url"].value("url", std::string()) == "data:image/jpeg;base64,/9gBoP/Z" &&
                videoContent[2]["image_url"].value("url", std::string()) == "data:image/jpeg;base64,/9gDoP/Z" &&
                videoContent[3]["image_url"].value("url", std::string()) == "data:image/jpeg;base64,/9gFoP/Z",
                "Video review did not send the first, middle, and final AVI frames intact.");

        server.Stop();
        std::cout << "Maya vision-handoff smoke passed: loopback-only still/video requests, synthetic auth, exact padded image and sampled-frame payloads.\n";
        return 0;
    } catch (const std::exception& e) {
        server.Stop();
        std::cerr << "Maya vision-handoff smoke failed: " << e.what() << '\n';
        return 1;
    }
}
