#include <winsock2.h>
#include "../src/http_server.h"
#include "../src/media_backend.h"
#include <atomic>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>

using namespace maya_broker;
namespace fs = std::filesystem;

static void Require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

template <typename Operation>
static void RequireUntrustedRejection(Operation&& operation) {
    try { operation(); }
    catch (const std::runtime_error& error) {
        Require(std::string(error.what()).find("not locally signed and trusted") != std::string::npos,
                "The operation failed for a reason other than the media signature.");
        return;
    }
    throw std::runtime_error("An untrusted media runtime was accepted.");
}

int main() {
    HttpServer maya;
    try {
        const auto root = fs::current_path() / (L"media-trust-" + std::to_wstring(GetCurrentProcessId()) +
                                                L"-" + std::to_wstring(GetTickCount64()));
        Require(fs::create_directory(root), "The trust fixture root must be new.");
        const auto bin = root / L"builds" / L"Broker" / L"bin";
        fs::create_directories(bin);
        const auto modelRoot = root / L"models";
        fs::create_directory(modelRoot);
        const auto executable = bin / L"sd-server.exe";
        {
            std::ofstream file(executable, std::ios::binary);
            file << "Not a signed Windows executable.";
            Require(static_cast<bool>(file), "Could not write the untrusted runtime fixture.");
        }
        Require(!MediaServerIsTrusted(executable), "An invalid executable was trusted.");
        Require(!MediaServerIsTrusted(root / L"missing.exe"), "A missing executable was trusted.");
        std::atomic<int> requests{0};
        maya.Start(L"127.0.0.1", 0, [&](HttpRequest&&) {
            ++requests;
            HttpResponse response;
            response.status = 500;
            response.body = "{}";
            return response;
        });
        OwnedMediaServer media;
        const auto request = ParseMediaRequest(Json{{"prompt", "fixture"}, {"mode", "image"},
            {"width", 64}, {"height", 64},
            {"model", Json{{"recipe", "fixture"}, {"models", Json{{"model", "fixture.safetensors"}}}}}});
        RequireUntrustedRejection([&] {
            (void)RunMediaGeneration(root, root, root / L"profile.json", maya.BoundPort(), {modelRoot}, media, request);
        });
        RequireUntrustedRejection([&] {
            (void)RunMediaCatalog(root, root, root / L"profile.json", maya.BoundPort(), {modelRoot}, media);
        });
        Require(requests.load() == 0 && !media.Process(), "An untrusted runtime reached Maya or started a process.");
        maya.Stop();
        std::cout << "Media trust smoke passed: untrusted generation and catalog rejected before any Maya request.\n";
        return 0;
    } catch (const std::exception& error) {
        maya.Stop();
        std::cerr << "Media trust smoke failed: " << error.what() << '\n';
        return 1;
    }
}
