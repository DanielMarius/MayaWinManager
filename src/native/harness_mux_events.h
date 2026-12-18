#pragma once

#include "harness_mux_protocol.h"
#include <cctype>
#include <cmath>
#include <cstddef>
#include <initializer_list>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>

enum class HarnessRemoteEventKind
{
    READY,
    EMIT,
    WATERFALL,
    CANCEL
};

struct HarnessRemoteEventFrame
{
    HarnessRemoteEventKind kind = HarnessRemoteEventKind::READY;
    std::string clientId;
    std::string hostHome;
    std::string event;
    std::string eventId;
    std::string agentId;
    Json args = Json::array();
    Json request = Json::object();
};

inline bool HarnessRemoteEventHasExactKeys(const Json &value, std::initializer_list<const char *> keys)
{
    if (!value.is_object() || value.size() != keys.size()) return false;
    for (const auto *key : keys)
        if (!value.contains(key)) return false;
    return true;
}

inline bool HarnessRemoteEventJsonValue(const Json &value, std::size_t depth = 0, std::size_t *nodeCount = nullptr)
{
    std::size_t localCount = 0;
    if (!nodeCount) nodeCount = &localCount;
    if (depth > 64 || ++(*nodeCount) > 100000) return false;

    if (value.is_null() || value.is_boolean() || value.is_number_integer() || value.is_number_unsigned() || value.is_string())
        return true;
    if (value.is_number_float()) return std::isfinite(value.get<double>());
    if (value.is_array())
    {
        for (const auto &item : value)
            if (!HarnessRemoteEventJsonValue(item, depth + 1, nodeCount)) return false;
        return true;
    }
    if (value.is_object())
    {
        for (auto it = value.begin(); it != value.end(); ++it)
            if (!HarnessRemoteEventJsonValue(it.value(), depth + 1, nodeCount)) return false;
        return true;
    }
    return false;
}

inline std::string HarnessRemoteEventString(const Json &value, const char *field)
{
    if (!value.contains(field) || !value[field].is_string())
        throw std::runtime_error("Harness Remote Event frame has an invalid string field.");
    auto result = value[field].get<std::string>();
    if (result.empty() || result.size() > 4096 || result.find('\0') != std::string::npos)
        throw std::runtime_error("Harness Remote Event frame has an invalid string field.");
    return result;
}

inline HarnessRemoteEventFrame ParseHarnessRemoteEventFrame(const Json &value)
{
    if (!value.is_object() || !value.contains("type") || !value["type"].is_string())
        throw std::runtime_error("Harness Remote Event frame is malformed.");
    const auto type = value["type"].get<std::string>();
    HarnessRemoteEventFrame result;

    if (type == "ready")
    {
        if (!HarnessRemoteEventHasExactKeys(value, {"type", "clientId", "host"}) ||
            !HarnessRemoteEventHasExactKeys(value["host"], {"home"}) || !value["host"]["home"].is_string() ||
            value["host"]["home"].get<std::string>().size() > 32768)
            throw std::runtime_error("Harness Remote Event ready frame is malformed.");
        result.kind = HarnessRemoteEventKind::READY;
        result.clientId = HarnessRemoteEventString(value, "clientId");
        result.hostHome = value["host"]["home"].get<std::string>();
        return result;
    }

    if (type == "cancel")
    {
        if (!HarnessRemoteEventHasExactKeys(value, {"type", "eventId"}))
            throw std::runtime_error("Harness Remote Event cancellation is malformed.");
        result.kind = HarnessRemoteEventKind::CANCEL;
        result.eventId = HarnessRemoteEventString(value, "eventId");
        return result;
    }

    if (type == "emit")
    {
        if (!HarnessRemoteEventHasExactKeys(value, {"type", "event", "args"}) || !value["args"].is_array() ||
            !HarnessRemoteEventJsonValue(value["args"]))
            throw std::runtime_error("Harness Remote Event notification is malformed.");
        result.kind = HarnessRemoteEventKind::EMIT;
        result.event = HarnessRemoteEventString(value, "event");
        result.args = value["args"];
        return result;
    }

    if (type == "waterfall")
    {
        if (!HarnessRemoteEventHasExactKeys(value, {"type", "event", "eventId", "agentId", "request"}) ||
            !value["request"].is_object() || value["request"].contains("agent") ||
            value["request"].contains("signal") || !HarnessRemoteEventJsonValue(value["request"]))
            throw std::runtime_error("Harness Remote Event invocation is malformed.");
        result.kind = HarnessRemoteEventKind::WATERFALL;
        result.event = HarnessRemoteEventString(value, "event");
        result.eventId = HarnessRemoteEventString(value, "eventId");
        result.agentId = HarnessRemoteEventString(value, "agentId");
        result.request = value["request"];
        return result;
    }

    throw std::runtime_error("Harness Remote Event frame has an unsupported type.");
}

inline std::string HarnessQuestionField(const Json &value, const char *key,
                                        std::size_t maximum, bool required)
{
    if (!value.contains(key))
    {
        if (required) throw std::invalid_argument("Harness user-question request is missing a required field.");
        return {};
    }
    if (!value[key].is_string())
        throw std::invalid_argument("Harness user-question request has an invalid text field.");
    const auto text = value[key].get<std::string>();
    if ((required && text.empty()) || text.size() > maximum || text.find('\0') != std::string::npos)
        throw std::invalid_argument("Harness user-question request has an invalid text field.");
    return text;
}

inline std::string HarnessQuestionSubmittedOptionLabel(const Json &question, const std::string &label)
{
    std::size_t end = label.size();
    while (end > 0 && std::isspace(static_cast<unsigned char>(label[end - 1]))) --end;
    const std::string suffixes[] = {"(recommended)", "(\xE6\x8E\xA8\xE8\x8D\x90)",
                                    "\xEF\xBC\x88recommended\xEF\xBC\x89",
                                    "\xEF\xBC\x88\xE6\x8E\xA8\xE8\x8D\x90\xEF\xBC\x89"};
    std::size_t prefixEnd = end;
    bool recommended = false;
    for (const auto &suffix : suffixes)
    {
        if (end < suffix.size()) continue;
        const auto start = end - suffix.size();
        bool matches = true;
        for (std::size_t i = 0; i < suffix.size(); ++i)
        {
            const auto actual = static_cast<unsigned char>(label[start + i]);
            const auto expected = static_cast<unsigned char>(suffix[i]);
            if (actual == expected) continue;
            if (actual < 0x80 && expected < 0x80 &&
                std::tolower(actual) == std::tolower(expected)) continue;
            matches = false;
            break;
        }
        if (!matches) continue;
        prefixEnd = start;
        while (prefixEnd > 0 && std::isspace(static_cast<unsigned char>(label[prefixEnd - 1]))) --prefixEnd;
        recommended = true;
        break;
    }
    if (!recommended) return label;
    const auto stripped = label.substr(0, prefixEnd);
    if (question.contains("options") && question["options"].is_array())
        for (const auto &option : question["options"])
            if (option.is_object() && option.contains("label") && option["label"].is_string() &&
                option["label"].get<std::string>() == stripped)
                return label;
    return stripped;
}

inline void ValidateHarnessUserQuestionsRequest(const Json &request)
{
    if (!request.is_object() || !request.contains("questions") || !request["questions"].is_array() ||
        request["questions"].empty() || request["questions"].size() > 16)
        throw std::invalid_argument("Harness user-question request has an invalid question list.");

    std::unordered_set<std::string> ids;
    for (const auto &question : request["questions"])
    {
        if (!question.is_object())
            throw std::invalid_argument("Harness user-question request contains an invalid question.");
        const auto id = HarnessQuestionField(question, "id", 256, true);
        HarnessQuestionField(question, "question", 4096, true);
        HarnessQuestionField(question, "header", 256, false);
        HarnessQuestionField(question, "detail", 4096, false);
        if (!ids.insert(id).second)
            throw std::invalid_argument("Harness user-question request contains duplicate question IDs.");
        if (question.contains("multiSelect") && !question["multiSelect"].is_boolean())
            throw std::invalid_argument("Harness user-question request has an invalid selection mode.");
        if (!question.contains("options")) continue;
        if (!question["options"].is_array() || question["options"].size() > 32)
            throw std::invalid_argument("Harness user-question request has an invalid options list.");
        std::unordered_set<std::string> labels;
        std::unordered_set<std::string> submittedLabels;
        for (const auto &option : question["options"])
        {
            if (!option.is_object())
                throw std::invalid_argument("Harness user-question request contains an invalid option.");
            const auto label = HarnessQuestionField(option, "label", 512, true);
            HarnessQuestionField(option, "description", 1024, false);
            if (!labels.insert(label).second)
                throw std::invalid_argument("Harness user-question request contains duplicate option labels.");
        }
        for (const auto &option : question["options"])
            if (!submittedLabels.insert(HarnessQuestionSubmittedOptionLabel(
                    question, option["label"].get<std::string>())).second)
                throw std::invalid_argument("Harness user-question request has ambiguous recommended option labels.");
    }
}

inline void ValidateHarnessUserQuestionsAnswer(const Json &request, const Json &answer)
{
    ValidateHarnessUserQuestionsRequest(request);
    if (!HarnessRemoteEventHasExactKeys(answer, {"answers"}) || !answer["answers"].is_array() ||
        answer["answers"].size() != request["questions"].size())
        throw std::invalid_argument("Harness user-question answer is malformed.");

    std::unordered_map<std::string, const Json *> questions;
    for (const auto &question : request["questions"])
        questions.emplace(question["id"].get<std::string>(), &question);
    std::unordered_set<std::string> answered;
    for (const auto &item : answer["answers"])
    {
        if (!item.is_object() || !item.contains("id") || !item["id"].is_string() ||
            !item.contains("selected") || !item["selected"].is_array())
            throw std::invalid_argument("Harness user-question answer is malformed.");
        const auto id = item["id"].get<std::string>();
        const auto found = questions.find(id);
        if (found == questions.end() || !answered.insert(id).second)
            throw std::invalid_argument("Harness user-question answer has an unknown or duplicate ID.");
        const auto &question = *found->second;
        const bool multiSelect = question.value("multiSelect", false);
        const auto &options = question.contains("options") ? question["options"] : Json::array();
        std::unordered_set<std::string> allowed;
        for (const auto &option : options)
            allowed.insert(HarnessQuestionSubmittedOptionLabel(question, option["label"].get<std::string>()));
        std::unordered_set<std::string> selected;
        for (const auto &selection : item["selected"])
        {
            if (!selection.is_string())
                throw std::invalid_argument("Harness user-question answer contains a non-text selection.");
            const auto label = selection.get<std::string>();
            if (allowed.find(label) == allowed.end() || !selected.insert(label).second)
                throw std::invalid_argument("Harness user-question answer contains an unknown or duplicate selection.");
        }
        if (!multiSelect && item["selected"].size() > 1)
            throw std::invalid_argument("Harness user-question answer does not match its selection mode.");
        if (item.contains("custom") &&
            (!item["custom"].is_string() || item["custom"].get<std::string>().size() > 4096 ||
             item["custom"].get<std::string>().find('\0') != std::string::npos ||
             item["custom"].get<std::string>().empty() || (!multiSelect && !item["selected"].empty())))
            throw std::invalid_argument("Harness user-question custom answer is malformed.");
    }
}

inline Json HarnessRemoteEventStreamOpen(const std::string &streamId)
{
    return HarnessMuxOpen(streamId, "$events", Json{{"args", Json::object()}});
}

inline void ValidateHarnessRemoteEventOutcome(const Json &outcome)
{
    if (!outcome.is_object() || !outcome.contains("kind") || !outcome["kind"].is_string())
        throw std::invalid_argument("Harness Remote Event outcome is malformed.");

    const auto kind = outcome["kind"].get<std::string>();
    if (kind == "next" && HarnessRemoteEventHasExactKeys(outcome, {"kind"})) return;
    if (kind == "result" &&
        (HarnessRemoteEventHasExactKeys(outcome, {"kind"}) || HarnessRemoteEventHasExactKeys(outcome, {"kind", "value"})) &&
        (!outcome.contains("value") || HarnessRemoteEventJsonValue(outcome["value"])))
        return;

    if (kind == "rejected" && HarnessRemoteEventHasExactKeys(outcome, {"kind", "error"}))
    {
        const auto &error = outcome["error"];
        if (!error.is_object() || !error.contains("name") || !error["name"].is_string() ||
            !error.contains("message") || !error["message"].is_string() ||
            error.size() < 2 || error.size() > 4 ||
            (error.contains("code") && !error["code"].is_string()) ||
            (error.contains("details") && !HarnessRemoteEventJsonValue(error["details"])))
            throw std::invalid_argument("Harness Remote Event rejection is malformed.");
        for (auto it = error.begin(); it != error.end(); ++it)
            if (it.key() != "name" && it.key() != "message" && it.key() != "code" && it.key() != "details")
                throw std::invalid_argument("Harness Remote Event rejection has an unsupported field.");
        return;
    }

    throw std::invalid_argument("Harness Remote Event outcome is malformed.");
}

inline Json HarnessRemoteEventResultPayload(const std::string &clientId, const std::string &eventId, Json outcome)
{
    if (clientId.empty() || eventId.empty() || clientId.size() > 4096 || eventId.size() > 4096 ||
        clientId.find('\0') != std::string::npos || eventId.find('\0') != std::string::npos)
        throw std::invalid_argument("Harness Remote Event response identity is malformed.");
    ValidateHarnessRemoteEventOutcome(outcome);
    return Json{{"args", {{"clientId", clientId}, {"eventId", eventId}, {"outcome", std::move(outcome)}}}};
}

enum class HarnessApprovalDecision
{
    ALLOW_ONCE,
    REJECT,
    CANCEL,
    UNAVAILABLE
};

inline const char *HarnessApprovalDecisionValue(HarnessApprovalDecision decision)
{
    switch (decision)
    {
    case HarnessApprovalDecision::ALLOW_ONCE: return "allowed-once";
    case HarnessApprovalDecision::REJECT: return "rejected";
    case HarnessApprovalDecision::CANCEL: return "cancelled";
    case HarnessApprovalDecision::UNAVAILABLE: return "unavailable";
    }
    throw std::invalid_argument("Harness approval decision is unsupported.");
}

inline Json HarnessApprovalResultPayload(const std::string &clientId, const std::string &eventId,
                                         HarnessApprovalDecision decision)
{
    return HarnessRemoteEventResultPayload(clientId, eventId,
        Json{{"kind", "result"}, {"value", HarnessApprovalDecisionValue(decision)}});
}

struct HarnessApiRpcResponse
{
    bool ok = false;
    Json value;
    std::string errorCode;
    std::string errorMessage;
    Json errorDetails = Json::object();
};

inline std::string HarnessApiRpcPath(const std::string &endpoint)
{
    if (endpoint.empty() || endpoint.size() > 1024 || endpoint.front() == '/' || endpoint.back() == '/')
        throw std::invalid_argument("Harness API endpoint is malformed.");
    std::size_t start = 0;
    while (start < endpoint.size())
    {
        const auto slash = endpoint.find('/', start);
        const auto end = slash == std::string::npos ? endpoint.size() : slash;
        if (end == start) throw std::invalid_argument("Harness API endpoint is malformed.");
        const auto segment = endpoint.substr(start, end - start);
        if (segment == "." || segment == "..") throw std::invalid_argument("Harness API endpoint is malformed.");
        for (const unsigned char c : segment)
            if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
                  c == '_' || c == '$' || c == '-' || c == '.' || c == '~'))
                throw std::invalid_argument("Harness API endpoint is malformed.");
        if (slash == std::string::npos) break;
        start = slash + 1;
    }
    return "/api/" + endpoint;
}

inline Json HarnessApiRpcRequest(const std::string &rpcId, const std::string &endpoint, const Json &payload)
{
    if (rpcId.empty() || rpcId.size() > 4096 || rpcId.find('\0') != std::string::npos ||
        !HarnessRemoteEventJsonValue(payload))
        throw std::invalid_argument("Harness API request is malformed.");
    HarnessApiRpcPath(endpoint);
    return Json{{"type", "client-request"}, {"rpcId", rpcId}, {"method", endpoint}, {"payload", payload}};
}

inline HarnessApiRpcResponse ParseHarnessApiRpcResponse(const Json &value, const std::string &expectedRpcId)
{
    if (expectedRpcId.empty() || !HarnessRemoteEventHasExactKeys(value, {"type", "rpcId", "result"}) ||
        value["type"] != "server-response" || !value["rpcId"].is_string() ||
        value["rpcId"].get<std::string>() != expectedRpcId || !value["result"].is_object() ||
        !value["result"].contains("ok") || !value["result"]["ok"].is_boolean())
        throw std::runtime_error("Harness API response envelope is malformed.");

    HarnessApiRpcResponse response;
    const auto &result = value["result"];
    response.ok = result["ok"].get<bool>();
    if (response.ok)
    {
        if (!HarnessRemoteEventHasExactKeys(result, {"ok"}) &&
            !HarnessRemoteEventHasExactKeys(result, {"ok", "value"}))
            throw std::runtime_error("Harness API success response is malformed.");
        if (result.contains("value"))
        {
            if (!HarnessRemoteEventJsonValue(result["value"]))
                throw std::runtime_error("Harness API success value is malformed.");
            response.value = result["value"];
        }
        return response;
    }

    if (!HarnessRemoteEventHasExactKeys(result, {"ok", "error"}) ||
        !HarnessRemoteEventHasExactKeys(result["error"], {"code", "message", "details"}) ||
        !result["error"]["code"].is_string() || !result["error"]["message"].is_string() ||
        !result["error"]["details"].is_object() || !HarnessRemoteEventJsonValue(result["error"]["details"]))
        throw std::runtime_error("Harness API error response is malformed.");
    response.errorCode = result["error"]["code"].get<std::string>();
    response.errorMessage = result["error"]["message"].get<std::string>();
    response.errorDetails = result["error"]["details"];
    return response;
}
