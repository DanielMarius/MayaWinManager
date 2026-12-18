#pragma once

#include "harness_mux_protocol.h"
#include <cstdint>
#include <sstream>
#include <stdexcept>
#include <string>

inline std::string HarnessYamlScalar(const std::string &value)
{
    return Json(value).dump();
}

inline std::uint32_t HarnessContextWindowFromHealth(const Json &health)
{
    constexpr std::uint32_t fallback = 32768;
    if (!health.is_object() || !health.contains("max_context")) return fallback;
    const auto &field = health["max_context"];
    std::uint64_t value = 0;
    if (field.is_number_unsigned()) value = field.get<std::uint64_t>();
    else if (field.is_number_integer())
    {
        const auto signedValue = field.get<std::int64_t>();
        if (signedValue < 0) return fallback;
        value = static_cast<std::uint64_t>(signedValue);
    }
    else return fallback;
    return value >= 4096 && value <= 1048576 ? static_cast<std::uint32_t>(value) : fallback;
}

inline std::uint32_t HarnessMaxOutputTokens(std::uint32_t contextWindow)
{
    return contextWindow < 8192 ? contextWindow : 8192;
}

inline std::string HarnessMayaProviderPatch(std::uint16_t mayaPort, const std::string &modelId,
                                            bool imageInput, bool reasoningEfforts,
                                            std::uint32_t contextWindow = 32768,
                                            std::uint32_t maxTokens = 8192)
{
    if (mayaPort == 0 || modelId.empty() || modelId.size() > 512 || modelId.find('\0') != std::string::npos)
        throw std::invalid_argument("Maya Harness provider requires a valid loopback port and model id.");
    if (contextWindow < 4096 || contextWindow > 1048576 || maxTokens == 0 || maxTokens > contextWindow)
        throw std::invalid_argument("Maya Harness provider requires a valid context window and output-token limit.");

    std::ostringstream yaml;
    yaml << "- id: llm-pi-ai\n"
         << "  config:\n"
         << "    providers:\n"
         << "      maya-local:\n"
         << "        displayName: Maya local\n"
         << "        api: openai-completions\n"
         << "        baseURL: " << HarnessYamlScalar("http://127.0.0.1:" + std::to_string(mayaPort) + "/v1") << "\n"
         << "        compat:\n"
         << "          supportsDeveloperRole: false\n"
         << "          maxTokensField: max_tokens\n"
         << "        models:\n"
         << "          - id: " << HarnessYamlScalar(modelId) << "\n"
         << "            contextWindow: " << contextWindow << "\n"
         << "            maxTokens: " << maxTokens << "\n"
         << "            compat:\n"
         << "              thinkingFormat: deepseek\n";
    if (imageInput) yaml << "            input: [text, image]\n";
    if (reasoningEfforts)
        yaml << "            reasoningEfforts:\n"
             << "              low: low\n"
             << "              high: high\n"
             << "              max: max\n";
    yaml << "        apiKeyEnv: MAYA_HARNESS_API_KEY\n";
    return yaml.str();
}
