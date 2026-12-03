#include "../src/hf_account_policy.h"
#include <cassert>
#include <iostream>
#include <string>

int main()
{
    using maya_broker::HfPublicAccountId;
    using maya_broker::HfPublicAccountLabel;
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

    std::cout << "HF account policy smoke passed: public alias is tokenless and reserved; valid aliases stay constrained.\n";
    return 0;
}
