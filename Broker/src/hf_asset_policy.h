#pragma once

#include <algorithm>
#include <array>
#include <cctype>
#include <string>
#include <string_view>

namespace maya_broker {

inline bool HubAssetCategorySupported(std::string_view category) noexcept {
    static constexpr std::array<std::string_view, 13> categories{
        "checkpoints", "diffusion_models", "text_encoders", "vae", "vae_approx", "loras",
        "controlnet", "ipadapter", "clip_vision", "motion_modules", "photomaker", "tokenizers", "pulid"
    };
    return std::find(categories.begin(), categories.end(), category) != categories.end();
}

inline bool HubAssetFileSupported(std::string_view category, std::string_view repositoryPath) {
    if (!HubAssetCategorySupported(category) || repositoryPath.empty()) return false;
    const auto slash = repositoryPath.find_last_of('/');
    const auto dot = repositoryPath.find_last_of('.');
    if (dot == std::string_view::npos || (slash != std::string_view::npos && dot < slash)) return false;
    std::string extension(repositoryPath.substr(dot));
    std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    if (category == "tokenizers") return extension == ".json";
    static constexpr std::array<std::string_view, 7> modelExtensions{
        ".gguf", ".safetensors", ".sft", ".ckpt", ".pt", ".pth", ".bin"
    };
    return std::find(modelExtensions.begin(), modelExtensions.end(), extension) != modelExtensions.end();
}

} // namespace maya_broker
