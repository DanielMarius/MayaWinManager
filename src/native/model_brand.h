#pragma once
#include <algorithm>
#include <cctype>
#include <string>

inline bool NativeModelBrandContainsToken(const std::string &identity, const std::string &token)
{
    for (std::string::size_type start = 0; start < identity.size();)
    {
        while (start < identity.size() && !std::isalnum(static_cast<unsigned char>(identity[start]))) ++start;
        std::string::size_type end = start;
        while (end < identity.size() && std::isalnum(static_cast<unsigned char>(identity[end]))) ++end;
        if (end - start == token.size() && identity.compare(start, token.size(), token) == 0) return true;
        start = end;
    }
    return false;
}

inline int NativeModelBrandIconIndex(std::string identity)
{
    std::transform(identity.begin(), identity.end(), identity.begin(),
        [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    // Inkling contains "ling", so resolve Thinking Machines before InclusionAI.
    if (identity.find("thinking machines") != std::string::npos ||
        identity.find("thinkingmachines") != std::string::npos ||
        identity.find("inkling") != std::string::npos || NativeModelBrandContainsToken(identity, "ik2")) return 6;
    if (identity.find("inclusionai") != std::string::npos || identity.find("inclusion ai") != std::string::npos ||
        NativeModelBrandContainsToken(identity, "ling")) return 5;
    // The first five routes mirror Project Maya's MODEL_LOGOS list.
    if (identity.find("glm") != std::string::npos || identity.find("z.ai") != std::string::npos) return 2;
    if (identity.find("deepseek") != std::string::npos) return 0;
    if (identity.find("minimax") != std::string::npos) return 3;
    if (identity.find("qwen") != std::string::npos || identity.find("cyber-frost") != std::string::npos) return 1;
    if (identity.find("hy4") != std::string::npos || identity.find("hunyuan") != std::string::npos) return 4;
    return -1;
}

template <typename Model>
inline std::string NativeModelBrandIdentity(std::string identity, const Model &model)
{
    if (!model.is_object()) return identity;
    // Maya's local profiles and catalog entries use different labels for the same provider.
    // Include the common display and publisher fields so a renamed profile still gets its
    // company's logo when the metadata records the provider separately from the model name.
    for (const char *key : {"model", "model_name", "model_label", "display_name", "name", "family",
                             "provider", "provider_name", "publisher", "publisher_name", "company", "brand",
                             "manufacturer", "organization", "organization_name", "owner", "repo", "repo_id", "id"})
    {
        const auto field = model.find(key);
        if (field == model.end() || !field->is_string()) continue;
        const auto value = field->template get<std::string>();
        if (!value.empty()) identity += " " + value;
    }
    return identity;
}
