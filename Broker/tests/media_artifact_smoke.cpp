#include "../src/media_artifacts.h"
#include "../src/hf_integrity.h"
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace {

void Require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

std::string Base64(const std::vector<BYTE>& bytes) {
    DWORD characters = 0;
    const DWORD flags = CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF;
    if (!CryptBinaryToStringA(bytes.data(), static_cast<DWORD>(bytes.size()), flags, nullptr, &characters))
        throw std::runtime_error("The synthetic media payload could not be Base64 encoded.");
    std::string encoded(characters, '\0');
    if (!CryptBinaryToStringA(bytes.data(), static_cast<DWORD>(bytes.size()), flags,
                              encoded.data(), &characters))
        throw std::runtime_error("The synthetic media payload could not be Base64 encoded.");
    if (characters && encoded[characters - 1] == '\0') encoded.resize(characters - 1);
    else encoded.resize(characters);
    return encoded;
}

std::string Hash(const std::vector<BYTE>& bytes) {
    maya_broker::HubCryptoHash hash(CALG_SHA_256);
    hash.Update(std::string_view(reinterpret_cast<const char*>(bytes.data()), bytes.size()));
    return hash.Finish();
}

std::string ReadBytes(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) throw std::runtime_error("A saved gallery artifact could not be opened.");
    return std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}

}

int main() {
    try {
        const auto galleryRoot = std::filesystem::current_path() / L"media-gallery";
        Require(!std::filesystem::exists(galleryRoot),
                "The smoke runner's unique gallery output path already exists.");
        maya_broker::MediaArtifactStore store(galleryRoot);
        const Json request{{"prompt", "offline artifact smoke"}, {"model", Json{{"name", "synthetic"}}},
                           {"seed", 17}, {"width", 64}, {"height", 64}};

        const std::vector<BYTE> imageBytes{0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a,
                                           0x01, 0x02, 0x03, 0x04};
        const Json imageJob{{"id", "offline-image"}, {"status", "completed"},
            {"result", Json{{"output_format", "png"},
                {"images", Json::array({Json{{"b64_json", Base64(imageBytes)}}})}}}};
        const auto image = store.Save("image", request, imageJob);
        Require(image.value("mode", std::string()) == "image" &&
                image.value("mime_type", std::string()) == "image/png" &&
                image.value("size_bytes", uint64_t(0)) == imageBytes.size(),
                "The image artifact metadata was incomplete.");
        Require(image.value("sha256", std::string()) == Hash(imageBytes),
                "The stored image artifact SHA-256 did not match its bytes.");
        const auto imageFile = std::filesystem::u8path(image.value("file", std::string()));
        Require(imageFile.filename() == imageFile && imageFile.extension() == L".png",
                "The image artifact filename was not a safe gallery filename.");
        Require(ReadBytes(galleryRoot / imageFile) ==
                    std::string(imageBytes.begin(), imageBytes.end()),
                "The saved image artifact bytes changed.");

        const std::vector<BYTE> videoBytes{'W', 'E', 'B', 'M', 0x01, 0x02, 0x03};
        const Json videoJob{{"id", "offline-video"}, {"status", "completed"},
            {"result", Json{{"mime_type", "video/webm"}, {"b64_json", Base64(videoBytes)},
                            {"fps", 8}, {"frame_count", 3}}}};
        const auto video = store.Save("video", request, videoJob);
        Require(video.value("mode", std::string()) == "video" &&
                video.value("mime_type", std::string()) == "video/webm" &&
                video.value("fps", 0) == 8 && video.value("frame_count", 0) == 3,
                "The video artifact metadata was incomplete.");
        Require(video.value("sha256", std::string()) == Hash(videoBytes),
                "The stored video artifact SHA-256 did not match its bytes.");
        const auto videoFile = std::filesystem::u8path(video.value("file", std::string()));
        Require(videoFile.filename() == videoFile && videoFile.extension() == L".webm",
                "The video artifact filename was not a safe gallery filename.");
        Require(ReadBytes(galleryRoot / videoFile) ==
                    std::string(videoBytes.begin(), videoBytes.end()),
                "The saved video artifact bytes changed.");

        const auto listed = store.List();
        Require(listed.is_array() && listed.size() == 2,
                "The gallery did not list both persisted artifacts.");
        const auto hasId = [&listed](const std::string& id) {
            return std::any_of(listed.begin(), listed.end(), [&id](const Json& item) {
                return item.value("id", std::string()) == id;
            });
        };
        Require(hasId(image.value("id", std::string())) && hasId(video.value("id", std::string())),
                "The gallery listing did not preserve the saved artifact IDs.");

        std::cout << "Broker gallery artifact smoke passed: image/video metadata, SHA-256, byte preservation, and listing; synthetic fixtures only.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
