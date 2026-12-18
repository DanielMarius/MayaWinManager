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

int wmain(int argc, wchar_t** argv) {
    try {
        Require(argc == 5, "The smoke runner must provide the reparse-point fixture directories.");
        const auto dataRoot = std::filesystem::current_path() / L"media-data";
        const auto galleryRoot = dataRoot / L"Broker" / L"gallery";
        Require(!std::filesystem::exists(dataRoot),
                "The smoke runner's unique gallery data path already exists.");
        std::filesystem::create_directory(dataRoot);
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

        const std::vector<BYTE> aviBytes{'R', 'I', 'F', 'F', 0x01, 0x02, 0x03, 0x04,
                                         'A', 'V', 'I', ' '};
        const Json aviJob{{"id", "offline-avi"}, {"status", "completed"},
            {"result", Json{{"mime_type", "video/x-msvideo"}, {"b64_json", Base64(aviBytes)},
                            {"fps", 8}, {"frame_count", 3}}}};
        const auto avi = store.Save("video", request, aviJob);
        Require(avi.value("mime_type", std::string()) == "video/x-msvideo" &&
                avi.value("fps", 0) == 8 && avi.value("frame_count", 0) == 3,
                "The AVI artifact metadata was incomplete.");
        Require(avi.value("sha256", std::string()) == Hash(aviBytes),
                "The stored AVI artifact SHA-256 did not match its bytes.");
        const auto aviFile = std::filesystem::u8path(avi.value("file", std::string()));
        Require(aviFile.filename() == aviFile && aviFile.extension() == L".avi",
                "The AVI artifact filename was not a safe gallery filename.");
        Require(ReadBytes(galleryRoot / aviFile) ==
                    std::string(aviBytes.begin(), aviBytes.end()),
                "The saved AVI artifact bytes changed.");

        const auto listed = store.List();
        Require(listed.is_array() && listed.size() == 3,
                "The gallery did not list all persisted artifacts.");
        const auto hasId = [&listed](const std::string& id) {
            return std::any_of(listed.begin(), listed.end(), [&id](const Json& item) {
                return item.value("id", std::string()) == id;
            });
        };
        Require(hasId(image.value("id", std::string())) && hasId(video.value("id", std::string())) &&
                hasId(avi.value("id", std::string())),
                "The gallery listing did not preserve all saved artifact IDs.");

        const auto linkedDataRoot = std::filesystem::path(argv[1]);
        const auto externalTarget = std::filesystem::path(argv[2]);
        const auto ancestorJunctionRoot = std::filesystem::path(argv[3]);
        const auto ancestorTargetRoot = std::filesystem::path(argv[4]);
        Require(std::filesystem::is_directory(linkedDataRoot) && std::filesystem::is_directory(externalTarget),
                "The smoke runner's reparse-point fixture directories are missing.");
        const auto linkedBrokerRoot = linkedDataRoot / L"Broker";
        const DWORD linkAttributes = GetFileAttributesW(linkedBrokerRoot.c_str());
        Require(linkAttributes != INVALID_FILE_ATTRIBUTES && (linkAttributes & FILE_ATTRIBUTE_REPARSE_POINT),
                "The smoke runner's Broker parent is not a directory reparse point.");
        maya_broker::MediaArtifactStore linkedStore(linkedBrokerRoot / L"gallery");
        bool saveRejected = false;
        try { (void)linkedStore.Save("image", request, imageJob); }
        catch (const std::runtime_error&) { saveRejected = true; }
        Require(saveRejected && !std::filesystem::exists(externalTarget / L"gallery"),
                "The Broker gallery followed a reparse-point parent while saving media.");
        bool listRejected = false;
        try { (void)linkedStore.List(); }
        catch (const std::runtime_error&) { listRejected = true; }
        Require(listRejected,
                "The Broker gallery listed artifacts through a reparse-point parent.");

        Require(std::filesystem::is_directory(ancestorJunctionRoot) &&
                std::filesystem::is_directory(ancestorTargetRoot),
                "The smoke runner's ancestor-junction fixture directories are missing.");
        const auto ancestorGallery = ancestorTargetRoot / L"Broker" / L"gallery";
        Require(!std::filesystem::exists(ancestorGallery),
                "The smoke runner's ancestor-junction gallery already exists.");
        maya_broker::MediaArtifactStore ancestorStore(ancestorJunctionRoot / L"Broker" / L"gallery");
        bool ancestorSaveRejected = false;
        try { (void)ancestorStore.Save("image", request, imageJob); }
        catch (const std::runtime_error&) { ancestorSaveRejected = true; }
        Require(ancestorSaveRejected && !std::filesystem::exists(ancestorGallery),
                "The Broker gallery followed an ancestor junction while saving media.");
        bool ancestorListRejected = false;
        try { (void)ancestorStore.List(); }
        catch (const std::runtime_error&) { ancestorListRejected = true; }
        Require(ancestorListRejected,
                "The Broker gallery listed artifacts through an ancestor junction.");

        std::cout << "Broker gallery artifact smoke passed: image/video metadata, SHA-256, byte preservation, listing, and child/ancestor reparse rejection; synthetic fixtures only.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
