#define MAYA_BROKER_SYNTHETIC_MEDIA_FIXTURE 1
#include "../src/http_server.h"
#include "../src/media_backend.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <mutex>
#include <stdexcept>
#include <vector>

using namespace maya_broker;
namespace fs = std::filesystem;

static void Require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

static HttpResponse Reply(const Json& json, USHORT status = 200) {
    HttpResponse response;
    response.status = status;
    response.body = json.dump();
    return response;
}

// The child implements only the local media protocol. Broker owns and stops it.
static int MediaFixture(unsigned short port) {
    HttpServer server;
    server.Start(L"127.0.0.1", port, [](HttpRequest&& request) {
        const auto& path = request.path;
        if (path == L"/sdcpp/v1/capabilities")
            return Reply(Json{{"supported_modes", Json::array({"image"})}});
        if (path == L"/sdcpp/v1/recipes")
            return Reply(Json{{"recipes", Json::array({Json{{"id", "fixture"}, {"slots", Json::array({
                Json{{"id", "model"}, {"category", "checkpoints"}, {"required", true}}
            })}}})}});
        if (path == L"/sdcpp/v1/model-files")
            return Reply(Json{{"files", Json::array({Json{{"id", "fixture.safetensors"},
                {"category", "checkpoints"}}})}});
        if (path == L"/sdcpp/v1/img_gen" && request.method == "POST") {
            const auto body = Json::parse(request.body.begin(), request.body.end());
            return Reply(Json{{"id", body.value("prompt", std::string()) == "fail-media" ? "failed" : "ok"}});
        }
        if (path == L"/sdcpp/v1/jobs/failed")
            return Reply(Json{{"status", "failed"}, {"error", Json{{"message", "synthetic failure"}}}});
        if (path == L"/sdcpp/v1/jobs/ok")
            return Reply(Json{{"id", "ok"}, {"status", "completed"}, {"result", Json{
                {"output_format", "png"}, {"images", Json::array({Json{{"b64_json", "iVBORw0KGgo="}}})}}}});
        return Reply(Json{{"error", "unexpected fixture request"}}, 404);
    });
    for (;;) Sleep(1000);
}

int wmain(int argc, wchar_t** argv) {
    if (argc > 1 && std::wstring_view(argv[1]) == L"--listen-ip") {
        for (int i = 2; i + 1 < argc; ++i)
            if (std::wstring_view(argv[i]) == L"--listen-port") {
                const auto port = std::stoul(argv[i + 1]);
                if (!port || port > 65535) return 2;
                return MediaFixture(static_cast<unsigned short>(port));
            }
        return 2;
    }

    HttpServer maya;
    try {
        const auto suffix = std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount64());
        const auto root = fs::current_path() / (L"handoff-fixture-" + suffix);
        Require(fs::create_directory(root), "Fixture root must be new.");
        const auto mediaBin = root / L"builds" / L"Broker" / L"bin";
        fs::create_directories(mediaBin);
        const auto modelRoot = root / L"models";
        fs::create_directory(modelRoot);
        fs::copy_file(fs::absolute(argv[0]), mediaBin / L"sd-server.exe");

        std::mutex mutex;
        bool unloaded = false, busy = false, failLoad = false;
        std::vector<std::string> actions;
        maya.Start(L"127.0.0.1", 0, [&](HttpRequest&& request) {
            std::lock_guard<std::mutex> lock(mutex);
            if (request.path == L"/status")
                return Reply(Json{{"busy", busy}, {"queued", 0}});
            if (request.path == L"/health")
                return Reply(Json{{"unloaded", unloaded}});
            if (request.path == L"/models/unload" && request.method == "POST") {
                if (busy) return Reply(Json{{"error", "busy"}}, 409);
                actions.push_back("unload");
                unloaded = true;
                return Reply(Json{{"status", Json{{"value", "unloaded"}}}});
            }
            if (request.path == L"/models/load" && request.method == "POST") {
                actions.push_back("load");
                if (failLoad) return Reply(Json{{"error", "synthetic load failure"}}, 500);
                unloaded = false;
                return Reply(Json{{"status", Json{{"value", "loaded"}}}});
            }
            return Reply(Json{{"error", "unexpected fixture request"}}, 404);
        });

        const auto profile = root / L"maya-fixture.json";
        {
            std::ofstream file(profile, std::ios::binary);
            file << Json{{"host", "127.0.0.1"}, {"model_name", "fixture"},
                {"api_key", "fixture-only"}, {"port", maya.BoundPort()}}.dump();
            Require(static_cast<bool>(file), "Could not write fixture profile.");
        }
        const auto request = [](const char* prompt) {
            return ParseMediaRequest(Json{{"prompt", prompt}, {"mode", "image"}, {"width", 64}, {"height", 64},
                {"model", Json{{"recipe", "fixture"}, {"models", Json{{"model", "fixture.safetensors"}}}}}});
        };
        const auto run = [&](const char* prompt) {
            OwnedMediaServer media;
            std::vector<State> states;
            auto result = RunMediaGeneration(root, root, profile, maya.BoundPort(), {modelRoot}, media,
                request(prompt), {}, [&](State state) { states.push_back(state); });
            Require(!media.Process(), "Broker left its synthetic media process running.");
            Require(states == std::vector<State>{State::unloading_maya, State::starting_media,
                State::media_running, State::stopping_media, State::restoring_maya}, "Unexpected handoff sequence.");
            return result;
        };

        const auto result = run("success");
        Require(result.artifact.value("mode", std::string()) == "image" &&
            result.artifact.value("size_bytes", 0) == 8, "Artifact metadata did not match.");
        Require(MediaArtifactStore(root / L"Broker" / L"gallery").List().size() == 1, "Gallery did not retain the artifact.");
        {
            std::lock_guard<std::mutex> lock(mutex);
            Require(!unloaded && actions == std::vector<std::string>{"unload", "load"}, "Successful handoff did not restore Maya.");
            actions.clear();
        }
        {
            std::lock_guard<std::mutex> lock(mutex);
            actions.clear();
            unloaded = true;
        }
        const auto initiallyUnloaded = run("already-unloaded");
        Require(!initiallyUnloaded.artifact.empty(), "An initially unloaded model prevented media generation.");
        {
            std::lock_guard<std::mutex> lock(mutex);
            Require(unloaded && actions.empty(), "Broker changed an initially unloaded Maya model.");
            unloaded = false;
        }
        bool failed = false;
        try { (void)run("fail-media"); } catch (const std::runtime_error&) { failed = true; }
        Require(failed, "Synthetic media failure was not reported.");
        {
            std::lock_guard<std::mutex> lock(mutex);
            Require(!unloaded && actions == std::vector<std::string>{"unload", "load"}, "Media failure did not restore Maya.");
            actions.clear();
            busy = true;
        }
        failed = false;
        try { (void)run("busy"); } catch (const std::runtime_error&) { failed = true; }
        Require(failed, "Busy Maya was not rejected.");
        {
            std::lock_guard<std::mutex> lock(mutex);
            Require(!unloaded && actions.empty(), "Busy Maya was modified.");
            busy = false;
            failLoad = true;
        }
        bool recoveryFailed = false;
        try { (void)run("fail-media"); } catch (const MediaRecoveryError&) { recoveryFailed = true; }
        Require(recoveryFailed, "Failed restoration was not reported as a recovery error.");
        {
            std::lock_guard<std::mutex> lock(mutex);
            Require(unloaded && actions == std::vector<std::string>{"unload", "load"}, "Recovery failure state was not preserved.");
        }
        maya.Stop();
        std::cout << "Broker handoff fixture passed: generation, gallery, restoration, busy rejection, and failed recovery; synthetic servers only.\n";
        return 0;
    } catch (const std::exception& e) {
        maya.Stop();
        std::cerr << "Broker handoff fixture failed: " << e.what() << '\n';
        return 1;
    }
}
