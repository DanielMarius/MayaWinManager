#include "../src/media_tool.h"
#include <iostream>
#include <stdexcept>

using namespace maya_broker;

namespace {

void Require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

template <typename F>
void RequireRejected(F&& operation, const char* message) {
    try { operation(); }
    catch (const std::runtime_error&) { return; }
    throw std::runtime_error(message);
}

}

int main() {
    try {
        const Json recipes{{"recipes", Json::array({Json{{"id", "wan21-t2v"}, {"slots", Json::array({
            Json{{"id", "diffusion_model"}, {"categories", Json::array({"diffusion_models"})}, {"required", true}},
            Json{{"id", "text_encoder"}, {"category", "text_encoders"}, {"required", true}},
            Json{{"id", "vae"}, {"category", "vae"}, {"required", true}}})}}})}};
        const Json files{{"files", Json::array({
            Json{{"id", "checkpoint-safetensors"}, {"category", "diffusion_models"}, {"name", "wan.safetensors"}},
            Json{{"id", "encoder-gguf"}, {"category", "text_encoders"}, {"name", "umt5.gguf"}},
            Json{{"id", "vae-safetensors"}, {"category", "vae"}, {"name", "vae.safetensors"}},
            Json{{"id", "style-lora"}, {"category", "loras"}, {"name", "style.safetensors"}}})}};
        const Json args{{"prompt", "synthetic selection"},
            {"model", Json{{"recipe", "wan21-t2v"}, {"models", Json{
                {"diffusion_model", "checkpoint-safetensors"},
                {"text_encoder", "encoder-gguf"},
                {"vae", "vae-safetensors"}}}}},
            {"loras", Json::array({Json{{"file_id", "style-lora"}, {"multiplier", 0.8}}})}};
        MediaValidateCatalogSelection(ParseMediaRequest(args).payload, recipes, files);
        auto expectReject = [&](Json payload, const char* message) {
            RequireRejected([&] { MediaValidateCatalogSelection(payload, recipes, files); }, message);
        };

        auto missingSlot = ParseMediaRequest(args).payload;
        missingSlot["model"]["models"].erase("vae");
        expectReject(std::move(missingSlot), "A required VAE slot was accepted without a file.");

        auto wrongCategory = ParseMediaRequest(args).payload;
        wrongCategory["model"]["models"]["vae"] = "encoder-gguf";
        expectReject(std::move(wrongCategory), "A text encoder was accepted in the VAE slot.");

        auto unknownFile = ParseMediaRequest(args).payload;
        unknownFile["model"]["models"]["vae"] = "not-installed";
        expectReject(std::move(unknownFile), "A file outside the installed model catalog was accepted.");

        auto unknownSlot = ParseMediaRequest(args).payload;
        unknownSlot["model"]["models"]["unlisted_component"] = "checkpoint-safetensors";
        expectReject(std::move(unknownSlot), "An unlisted recipe slot was accepted.");

        auto unknownRecipe = ParseMediaRequest(args).payload;
        unknownRecipe["model"]["recipe"] = "not-installed";
        expectReject(std::move(unknownRecipe), "A recipe outside the installed catalog was accepted.");

        auto wrongLora = ParseMediaRequest(args).payload;
        wrongLora["lora"][0]["path"] = "vae-safetensors";
        expectReject(std::move(wrongLora), "A non-LoRA file was accepted in the LoRA list.");

        std::cout << "Media selection smoke passed: synthetic safetensors, encoder, VAE and LoRA selection plus required-slot, recipe, category and catalog rejection. No model backend started.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
