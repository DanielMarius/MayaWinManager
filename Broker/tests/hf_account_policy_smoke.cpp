#include "../src/hf_account_policy.h"
#include <cassert>
#include <iostream>
#include <string>

int main()
{
    using maya_broker::HfPublicAccountId;
    using maya_broker::HfPublicAccountLabel;
    using maya_broker::CanForwardHfToken;
    using maya_broker::IsHfTokenOriginHost;
    using maya_broker::IsTrustedHfStorageOrigin;
    using maya_broker::IsValidHfAccountAlias;

    assert(std::wstring_view(HfPublicAccountId) == L"@public");
    assert(std::wstring_view(HfPublicAccountLabel) == L"Public repositories (no token)");
    assert(!IsValidHfAccountAlias(HfPublicAccountId));
    assert(!IsValidHfAccountAlias(L"@Public"));
    assert(!IsValidHfAccountAlias(L""));
    assert(!IsValidHfAccountAlias(std::wstring(49, L'a')));
    assert(!IsValidHfAccountAlias(L"contains space"));
    assert(IsValidHfAccountAlias(L"daniel-hf"));
    assert(IsValidHfAccountAlias(L"HF_2"));

    assert(IsHfTokenOriginHost(L"huggingface.co"));
    assert(IsHfTokenOriginHost(L"HUGGINGFACE.CO"));
    assert(IsHfTokenOriginHost(L"HuggingFace.Co"));
    assert(!IsHfTokenOriginHost(L"cdn-lfs.huggingface.co"));
    assert(!IsHfTokenOriginHost(L"huggingface.co.attacker.example"));
    assert(!IsHfTokenOriginHost(L"huggingface.com"));
    assert(!IsHfTokenOriginHost(L"huggingface.co."));
    assert(!IsHfTokenOriginHost(L""));

    assert(IsTrustedHfStorageOrigin(true, 443, L"huggingface.co"));
    assert(IsTrustedHfStorageOrigin(true, 443, L"cdn-lfs.huggingface.co"));
    assert(IsTrustedHfStorageOrigin(true, 443, L"CDN.HF.CO"));
    assert(!IsTrustedHfStorageOrigin(false, 443, L"huggingface.co"));
    assert(!IsTrustedHfStorageOrigin(true, 444, L"huggingface.co"));
    assert(!IsTrustedHfStorageOrigin(true, 443, L"huggingface.co.attacker.example"));
    assert(!IsTrustedHfStorageOrigin(true, 443, L"cdn.huggingface.co."));

    assert(CanForwardHfToken(true, L"huggingface.co", L"huggingface.co"));
    assert(CanForwardHfToken(true, L"HUGGINGFACE.CO", L"huggingface.co"));
    assert(!CanForwardHfToken(false, L"huggingface.co", L"huggingface.co"));
    assert(!CanForwardHfToken(true, L"huggingface.co", L"cdn-lfs.huggingface.co"));
    assert(!CanForwardHfToken(true, L"huggingface.co", L"huggingface.co.attacker.example"));
    assert(!CanForwardHfToken(true, L"cdn-lfs.huggingface.co", L"huggingface.co"));

    std::cout << "HF account and redirect policy smoke passed: storage URLs require HTTPS on port 443 and a trusted Hugging Face host; tokens stay on huggingface.co.\n";
    return 0;
}
