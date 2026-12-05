#include "../src/hf_integrity.h"
#include "third_party/nlohmann/json.hpp"
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>

namespace {

void Require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

}

int main() {
    try {
        constexpr std::string_view content = "abc";
        maya_broker::HubCryptoHash sha256(CALG_SHA_256);
        sha256.Update(content);
        Require(sha256.Finish() == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
                "SHA-256 content hashing returned an unexpected digest.");

        maya_broker::HubCryptoHash gitSha1(CALG_SHA1);
        gitSha1.Update(maya_broker::HubGitBlobHeader(content.size()));
        gitSha1.Update(content);
        Require(gitSha1.Finish() == "f2ba8f84ab5c1bce84a7b441cb1959cfc7093b7f",
                "Git blob SHA-1 hashing returned an unexpected digest.");

        const auto lfs = maya_broker::SelectHubFileIntegrity(true, true,
            "BA7816BF8F01CFEA414140DE5DAE2223B00361A396177A9CB410FF61F20015AD", "ignored-lfs-pointer-oid");
        Require(lfs.algorithm == "sha256" &&
                lfs.expected == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
                "LFS SHA-256 metadata was not normalized and selected.");

        const auto git = maya_broker::SelectHubFileIntegrity(false, false, {},
            "F2BA8F84AB5C1BCE84A7B441CB1959CFC7093B7F");
        Require(git.algorithm == "git-sha1" && git.expected == "f2ba8f84ab5c1bce84a7b441cb1959cfc7093b7f",
                "A regular Git blob ID was not selected for content verification.");

        const auto gitSha256 = maya_broker::SelectHubFileIntegrity(false, false, {},
            "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
        Require(gitSha256.algorithm == "git-sha256", "A SHA-256 Git object ID was not recognized.");

        const auto lfsWithoutHash = maya_broker::SelectHubFileIntegrity(true, false, {},
            "f2ba8f84ab5c1bce84a7b441cb1959cfc7093b7f");
        Require(lfsWithoutHash.algorithm == "size-only" && lfsWithoutHash.expected.empty(),
                "The LFS pointer ID was incorrectly treated as the downloaded asset digest.");

        using TestJson = nlohmann::ordered_json;
        Require(maya_broker::HubMetadataFileSize(TestJson(3)) == 3, "A signed LFS size was not accepted.");
        Require(maya_broker::HubMetadataFileSize(TestJson(3u)) == 3, "An unsigned LFS size was not accepted.");
        for (const auto& malformed : {TestJson(-1), TestJson(3.5), TestJson("3")}) {
            bool rejectedMalformedSize = false;
            try { (void)maya_broker::HubMetadataFileSize(malformed); }
            catch (const std::runtime_error&) { rejectedMalformedSize = true; }
            Require(rejectedMalformedSize, "Malformed LFS size metadata was accepted.");
        }
        Require(maya_broker::HubContentRangeMatches(L"bytes 0-2/3", 0, 3),
                "A matching initial Hub byte range was rejected.");
        Require(maya_broker::HubContentRangeMatches(L"bytes 1024-2047/8192", 1024, 8192),
                "A matching resumed Hub byte range was rejected.");
        for (const auto& malformedRange : {
                 std::wstring_view(L"bytes 1025-2047/8192"),
                 std::wstring_view(L"bytes 1024-8192/8192"),
                 std::wstring_view(L"bytes 1024-2047/8193"),
                 std::wstring_view(L"bytes 1024-*/8192"),
                 std::wstring_view(L"bytes 18446744073709551616-18446744073709551616/8192")}) {
            Require(!maya_broker::HubContentRangeMatches(malformedRange, 1024, 8192),
                    "A mismatched or malformed Hub byte range was accepted.");
        }
        Require(!maya_broker::HubContentRangeMatches(L"bytes 3-3/3", 3, 3),
                "A resumed Hub byte range at end-of-file was accepted.");
        const auto sourcePath = std::filesystem::absolute(std::filesystem::path(__FILE__));
        std::ifstream sourceFile(sourcePath, std::ios::binary);
        Require(static_cast<bool>(sourceFile), "The test source file could not be opened for file-hash verification.");
        const std::string sourceBytes((std::istreambuf_iterator<char>(sourceFile)), std::istreambuf_iterator<char>());
        const auto sourceSize = static_cast<uint64_t>(sourceBytes.size());
        maya_broker::HubCryptoHash sourceSha256(CALG_SHA_256);
        sourceSha256.Update(sourceBytes);
        const auto actualSha256 = sourceSha256.Finish();
        Require(maya_broker::HubFileMatches(sourcePath, sourceSize, {"sha256", actualSha256}),
                "A Hub SHA-256 digest did not validate the streamed file contents.");
        Require(!maya_broker::HubFileMatches(sourcePath, sourceSize, {"sha256", std::string(64, '0')}),
                "An incorrect Hub SHA-256 digest was accepted.");
        maya_broker::HubCryptoHash sourceGitSha1(CALG_SHA1);
        sourceGitSha1.Update(maya_broker::HubGitBlobHeader(sourceSize));
        sourceGitSha1.Update(sourceBytes);
        Require(maya_broker::HubFileMatches(sourcePath, sourceSize, {"git-sha1", sourceGitSha1.Finish()}),
                "A Git blob ID did not validate the streamed file contents.");
        Require(maya_broker::HubFileMatches(sourcePath, sourceSize, {"size-only", {}}),
                "The size-only verification path rejected the matching file size.");
        Require(!maya_broker::HubFileMatches(sourcePath, sourceSize + 1, {"size-only", {}}),
                "The size-only verification path accepted a mismatched file size.");

        bool rejectedMalformedHash = false;
        try { (void)maya_broker::SelectHubFileIntegrity(false, true, "not-a-hash", {}); }
        catch (const std::runtime_error&) { rejectedMalformedHash = true; }
        Require(rejectedMalformedHash, "Malformed Hub SHA-256 metadata was accepted.");

        std::cout << "HF integrity smoke passed: LFS SHA-256, Git blob SHA-1/SHA-256, size-only fallback, and malformed metadata rejection.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
