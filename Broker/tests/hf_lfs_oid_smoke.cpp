#include "../src/hf_integrity.h"
#include <iostream>
#include <stdexcept>

namespace {

void Require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

}

int main() {
    try {
        const auto bare = maya_broker::NormalizeHubLfsSha256Oid(
            "BE531024CD9018CB5B48C40CFBB6A6191645B1C792EB8BF4F8C1C6E10F924DC5");
        const auto tagged = maya_broker::NormalizeHubLfsSha256Oid("sha256:be531024cd9018cb5b48c40cfbb6a6191645b1c792eb8bf4f8c1c6e10f924dc5");
        Require(bare == tagged && bare == "be531024cd9018cb5b48c40cfbb6a6191645b1c792eb8bf4f8c1c6e10f924dc5",
                "A Hugging Face LFS OID was not normalized to its content SHA-256.");
        const auto integrity = maya_broker::SelectHubFileIntegrity(true, true, bare, "ignored-lfs-pointer-oid");
        Require(integrity.algorithm == "sha256" && integrity.expected == bare,
                "The normalized LFS OID was not selected for content verification.");

        const std::string redacted(64, '*');
        Require(maya_broker::IsHubLfsOidRedacted(redacted),
                "A Hub-redacted 64-character LFS OID was not recognized.");
        Require(!maya_broker::IsHubLfsOidRedacted(bare),
                "A valid LFS SHA-256 digest was incorrectly treated as redacted.");
        const auto redactedIntegrity = maya_broker::SelectHubFileIntegrity(
            true, false, {}, "ignored-redacted-lfs-oid");
        Require(redactedIntegrity.algorithm == "size-only" && redactedIntegrity.expected.empty(),
                "A redacted LFS OID was incorrectly used as a content digest.");

        bool rejected = false;
        try { (void)maya_broker::NormalizeHubLfsSha256Oid("sha1:0123456789abcdef"); }
        catch (const std::runtime_error&) { rejected = true; }
        Require(rejected, "An unsupported or malformed LFS OID was accepted as SHA-256.");

        std::cout << "HF LFS OID smoke passed: bare and sha256-prefixed LFS OIDs normalize; malformed digests fail closed.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
