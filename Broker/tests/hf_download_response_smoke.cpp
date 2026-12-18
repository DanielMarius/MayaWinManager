#include "../src/hf_download.h"
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

void Require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

void RequireNoCredentialFields(const Json& value) {
    Require(value.contains("token_exposed") && value["token_exposed"].is_boolean() &&
            !value["token_exposed"].get<bool>(),
            "A successful Hugging Face download response did not explicitly report token_exposed=false.");
    for (const auto* field : {"token", "access_token", "api_key", "authorization"})
        Require(!value.contains(field), "A Hugging Face download response exposed a credential field.");
}

}

int main() {
    try {
        using namespace maya_broker;
        const HubFileIntegrity gitIntegrity{"git-sha1", "f2ba8f84ab5c1bce84a7b441cb1959cfc7093b7f"};
        const auto downloaded = MakeHfDownloadResult("downloaded", "owner/model", "checkpoint",
            "0123456789abcdef0123456789abcdef01234567",
            std::filesystem::path(L"C:\\Maya\\Broker\\assets\\checkpoint.safetensors"), 4096, gitIntegrity);
        Require(downloaded.value("status", std::string()) == "downloaded",
                "The downloaded response lost its status.");
        RequireNoCredentialFields(downloaded);

        const auto alreadyPresent = MakeHfDownloadResult("already_present", "owner/model", "checkpoint",
            "0123456789abcdef0123456789abcdef01234567",
            std::filesystem::path(L"C:\\Maya\\Broker\\assets\\checkpoint.safetensors"), 4096, gitIntegrity);
        Require(alreadyPresent.value("status", std::string()) == "already_present",
                "The already-present response lost its status.");
        RequireNoCredentialFields(alreadyPresent);

        const std::string sha256(64, 'a');
        const auto sha256Result = MakeHfDownloadResult("downloaded", "owner/model", "checkpoint",
            "0123456789abcdef0123456789abcdef01234567",
            std::filesystem::path(L"C:\\Maya\\Broker\\assets\\checkpoint.safetensors"), 4096,
            HubFileIntegrity{"sha256", sha256});
        Require(sha256Result["sha256"] == sha256 &&
                sha256Result["integrity"]["expected"] == sha256,
                "The result builder changed the selected SHA-256 integrity value.");
        RequireNoCredentialFields(sha256Result);

        std::cout << "Hugging Face download response smoke passed: statuses, integrity, and credential-free fields.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Hugging Face download response smoke failed: " << error.what() << '\n';
        return 1;
    }
}