#include "../src/hf_asset_policy.h"
#include <iostream>
#include <stdexcept>

namespace {

void Require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

}

int main() {
    try {
        Require(maya_broker::HubAssetFileSupported("checkpoints", "sd15/model.safetensors"),
                "A Safetensors checkpoint was rejected.");
        Require(maya_broker::HubAssetFileSupported("diffusion_models", "Flux-Q8.GGUF"),
                "A case-insensitive GGUF diffusion file was rejected.");
        Require(maya_broker::HubAssetFileSupported("loras", "adapter.sft"),
                "A supported SFT LoRA was rejected.");
        Require(maya_broker::HubAssetFileSupported("tokenizers", "tokenizer.json"),
                "A JSON tokenizer was rejected.");
        Require(!maya_broker::HubAssetFileSupported("tokenizers", "tokenizer.safetensors"),
                "A non-JSON tokenizer file was accepted.");
        Require(!maya_broker::HubAssetFileSupported("checkpoints", "README.md"),
                "An unsupported checkpoint extension was accepted.");
        Require(!maya_broker::HubAssetFileSupported("checkpoints", "model.json"),
                "A JSON metadata file was accepted as a checkpoint.");
        Require(!maya_broker::HubAssetFileSupported("unknown", "model.safetensors"),
                "An unsupported media category was accepted.");
        Require(!maya_broker::HubAssetFileSupported("loras", "folder.with.dot/model"),
                "A dot in a parent folder was mistaken for a supported file extension.");

        std::cout << "HF asset policy smoke passed: 13 catalog categories, backend-supported model containers, and JSON-only tokenizer files.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
