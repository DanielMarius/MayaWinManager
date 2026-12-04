#include "../src/hf_account_policy.h"
#include <cassert>
#include <iostream>
#include <string>

int main()
{
    using maya_broker::HfPublicAccountId;
    using maya_broker::HfPublicAccountLabel;
    using maya_broker::IsHfTokenOriginHost;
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

    std::cout << "HF account policy smoke passed: public alias is tokenless, aliases are constrained, and the token audience is exactly huggingface.co.\n";
    return 0;
}
