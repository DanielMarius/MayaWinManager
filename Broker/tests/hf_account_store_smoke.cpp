#include "../src/hf_accounts.h"

#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

void Require(bool condition, const char* message)
{
    if (!condition) throw std::runtime_error(message);
}

struct CredentialCleanup {
    maya_broker::HfAccountStore& store;
    const std::wstring& id;
    bool owned = false;

    ~CredentialCleanup()
    {
        if (owned)
        {
            try { store.Delete(id); }
            catch (...) {}
        }
    }
};

} // namespace

int main()
{
    using maya_broker::HfAccountStore;
    using maya_broker::SecretText;

    HfAccountStore store;
    const std::wstring id = L"ci-smoke-" + std::to_wstring(GetCurrentProcessId()) +
        L"-" + std::to_wstring(GetTickCount64());
    const std::wstring label = L"Synthetic CI credential smoke";
    const std::wstring expectedToken = L"hf_ci_synthetic_token_not_real";
    CredentialCleanup cleanup{store, id};

    try
    {
        store.Save(id, label, SecretText(expectedToken));
        cleanup.owned = true;

        const auto accounts = store.List();
        const auto found = std::find_if(accounts.begin(), accounts.end(), [&](const auto& account) {
            return account.id == id && account.label == label;
        });
        Require(found != accounts.end(), "The synthetic HF account was not listed after save.");

        auto recovered = store.Read(id);
        Require(recovered.Get() == expectedToken, "The synthetic HF credential did not round-trip.");
        recovered.Clear();

        store.Delete(id);
        cleanup.owned = false;
        std::cout << "HF Credential Manager smoke passed: synthetic account saved, listed, read, and removed.\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << "HF Credential Manager smoke failed: " << error.what() << '\n';
        return 1;
    }
}
