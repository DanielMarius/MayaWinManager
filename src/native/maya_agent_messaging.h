#pragma once

#include "maya_agent_huggingface.h"
#include "maya_agent_services.h"
#include <regex>

namespace maya_agent_messaging
{
inline bool IsTool(const std::string &name) { return name == "message_send"; }
inline bool ValidCredential(const std::string &provider, const std::string &secret)
{
    if (secret.size() > 512 || secret.find_first_of("\r\n\0", 0, 3) != std::string::npos) return false;
    if (provider == "slack") return std::regex_match(secret, std::regex(R"(^https://hooks\.slack\.com/services/[A-Za-z0-9_-]+/[A-Za-z0-9_-]+/[A-Za-z0-9_-]+$)"));
    if (provider == "discord") return std::regex_match(secret, std::regex(R"(^https://discord\.com/api/webhooks/[0-9]{5,24}/[A-Za-z0-9_-]{20,200}$)"));
    if (provider == "telegram") return std::regex_match(secret, std::regex(R"(^[0-9]{6,16}:[A-Za-z0-9_-]{20,128}$)"));
    return false;
}
inline bool ValidChat(const std::string &chat)
{
    return chat.size() <= 64 && (std::regex_match(chat, std::regex(R"(^-?[0-9]{1,20}$)")) ||
        std::regex_match(chat, std::regex(R"(^@[A-Za-z0-9_]{5,32}$)")));
}
inline Json ToolSchemas()
{
    return Json::array({Json{{"type", "function"}, {"function", {{"name", "message_send"},
        {"description", "Send a text message to the configured Slack, Discord, or Telegram destination. Requires approval; never retry a send automatically."},
        {"parameters", {{"type", "object"}, {"properties", {{"provider", {{"type", "string"}, {"enum", Json::array({"slack", "discord", "telegram"})}}},
            {"text", {{"type", "string"}, {"minLength", 1}, {"maxLength", 1900}}}}},
            {"required", Json::array({"provider", "text"})}, {"additionalProperties", false}}}}}}});
}
inline void Validate(const Json &args)
{
    if (!args.is_object() || args.size() != 2 || !args.contains("provider") || !args["provider"].is_string() ||
        !args.contains("text") || !args["text"].is_string()) throw std::runtime_error("Provide a messaging provider and text.");
    const auto provider = args["provider"].get<std::string>(), text = args["text"].get<std::string>();
    if ((provider != "slack" && provider != "discord" && provider != "telegram") || text.empty() || text.size() > 1900 ||
        text.find('\0') != std::string::npos) throw std::runtime_error("Invalid messaging provider or text.");
}
inline std::wstring CredentialTarget(const std::string &provider)
{
    if (provider != "slack" && provider != "discord" && provider != "telegram" && provider != "telegram-chat")
        throw std::runtime_error("Unknown messaging provider.");
    return L"MayaXS.WinManager.Agent.Message." + Wide(provider);
}
inline std::string Execute(const Json &args, std::atomic<HINTERNET> &active, const std::atomic_bool &cancelled)
{
    Validate(args);
    const auto provider = args["provider"].get<std::string>();
    maya_agent_services::Credential secret;
    if (!maya_agent_mcp_config::ReadCredential(CredentialTarget(provider), secret.value) || !ValidCredential(provider, Utf8(secret.value)))
        throw std::runtime_error("Configure this messaging provider in Plugins/Skills first.");
    auto credential = Utf8(secret.value);
    struct Wipe { std::string &s; ~Wipe() { if (!s.empty()) SecureZeroMemory(s.data(), s.size()); } } wipe{credential};
    std::wstring host, path; Json body;
    const auto &text = args.at("text");
    if (provider == "slack") {
        host = L"hooks.slack.com"; path = Wide(credential.substr(std::string("https://hooks.slack.com").size())); body = {{"text", text}};
    } else if (provider == "discord") {
        host = L"discord.com"; path = Wide(credential.substr(std::string("https://discord.com").size()));
        body = {{"content", text}, {"allowed_mentions", {{"parse", Json::array()}}}};
    } else {
        maya_agent_services::Credential chat;
        if (!maya_agent_mcp_config::ReadCredential(CredentialTarget("telegram-chat"), chat.value) || !ValidChat(Utf8(chat.value)))
            throw std::runtime_error("Configure the Telegram chat ID first.");
        host = L"api.telegram.org"; path = L"/bot" + secret.value + L"/sendMessage";
        body = {{"chat_id", Utf8(chat.value)}, {"text", text}};
    }
    const auto response = maya_agent_huggingface::Request(host, path, L"POST", {}, body.dump(), L"application/json", 65536, active, cancelled);
    if (response.status < 200 || response.status >= 300) throw std::runtime_error("Messaging provider rejected the request. Check its configuration before retrying.");
    if (provider == "slack" && response.body != "ok") throw std::runtime_error("Slack did not confirm delivery.");
    if (provider == "telegram") {
        const auto reply = Json::parse(response.body, nullptr, false);
        if (!reply.is_object() || !reply.value("ok", false)) throw std::runtime_error("Telegram did not confirm delivery.");
    }
    return "Message accepted by " + provider + ".";
}
} // namespace maya_agent_messaging
