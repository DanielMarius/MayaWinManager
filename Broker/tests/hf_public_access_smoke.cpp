#include "../src/hf_catalog.h"
#include <iostream>
#include <stdexcept>

namespace {

void Require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

}

int main() {
    try {
        const auto accounts = maya_broker::HfAccountStore().List();
        size_t publicRows = 0;
        for (const auto& account : accounts) {
            if (account.id == maya_broker::HfPublicAccountId) {
                ++publicRows;
                Require(account.label == L"Public repositories (no token)",
                        "The public HF account label does not explain that it uses no token.");
            }
        }
        Require(publicRows == 1, "The HF account list must expose exactly one public, tokenless entry.");
        Require(maya_broker::HfAccountStore().Read(maya_broker::HfPublicAccountId).Empty(),
                "The public HF entry unexpectedly returned a token.");

        bool saveRejected = false;
        try { maya_broker::HfAccountStore().Save(maya_broker::HfPublicAccountId, L"public", maya_broker::SecretText(L"test-token")); }
        catch (const std::runtime_error&) { saveRejected = true; }
        Require(saveRejected, "The reserved public alias accepted a credential write.");

        bool deleteRejected = false;
        try { maya_broker::HfAccountStore().Delete(maya_broker::HfPublicAccountId); }
        catch (const std::runtime_error&) { deleteRejected = true; }
        Require(deleteRejected, "The reserved public alias accepted a credential delete.");

        bool caseVariantRejected = false;
        try { (void)maya_broker::HfAccountStore().Read(L"@Public"); }
        catch (const std::runtime_error&) { caseVariantRejected = true; }
        Require(caseVariantRejected, "A non-reserved alias variant was treated as the tokenless public entry.");

        Require(maya_broker::HfApiRedirectPath(L"/api/models/owner/model/tree/main?recursive=true") ==
                    "/api/models/owner/model/tree/main?recursive=true",
                "A same-host API path redirect was rejected.");
        Require(maya_broker::HfApiRedirectPath(L"https://huggingface.co/api/models/owner/model/tree/main") ==
                    "/api/models/owner/model/tree/main",
                "A canonical HTTPS Hugging Face API redirect was rejected.");
        auto redirectRejected = [](const std::wstring& target) {
            try { (void)maya_broker::HfApiRedirectPath(target); }
            catch (const std::runtime_error&) { return true; }
            return false;
        };
        Require(redirectRejected(L"//attacker.example/api/models/owner/model/tree/main"),
                "A scheme-relative API redirect was accepted.");
        Require(redirectRejected(L"https://attacker.example/api/models/owner/model/tree/main"),
                "A cross-origin API redirect was accepted.");
        Require(redirectRejected(L"http://huggingface.co/api/models/owner/model/tree/main"),
                "An insecure HTTP API redirect was accepted.");
        Require(redirectRejected(L"https://huggingface.co/api/users/owner"),
                "A redirect outside the model API was accepted.");
        Require(redirectRejected(L"https://huggingface.co/api/models/owner/model/tree/main#fragment"),
                "An API redirect with a fragment was accepted.");

        std::cout << "HF access smoke passed: tokenless public account rules and same-origin-only API redirects.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
