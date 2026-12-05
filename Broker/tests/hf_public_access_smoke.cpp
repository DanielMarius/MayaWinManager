#include "../src/hf_accounts.h"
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

        std::cout << "HF public-access smoke passed: one tokenless public entry, empty token, and reserved alias write/delete rejection.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
