#pragma once

#include "http.h"
#include <algorithm>
#include <string>
#include <vector>

namespace maya_mobile
{
// Only these display fields cross the pairing boundary. Never return raw engine
// responses, paths, credentials, or configuration objects to a paired device.
inline Json MobileOverview(const Json &health, const Json &metrics, const Json &models,
                           const Json &usage, const Json &savings, bool online, const std::string &period)
{
    const auto object = [](const Json &v) { return v.is_object() ? v : Json::object(); };
    const auto copy = [](const Json &from, const char *key, bool text) -> Json {
        if (!from.is_object() || !from.contains(key)) return nullptr;
        const auto &v = from[key];
        if (text && v.is_string()) return v.get<std::string>().substr(0, 256);
        if (!text && v.is_number()) return v;
        return nullptr;
    };
    const auto h = object(health), m = object(metrics), u = object(usage), s = object(savings);
    const auto live = object(m.value("live", Json::object()));
    const auto engine = object(m.value("engine", Json::object()));
    const auto hardware = object(m.value("hardware", Json::object()));
    const auto totals = object(u.value("totals", Json::object()));
    Json result = {{"online", online}, {"model", copy(h, "model_label", true)}, {"version", copy(h, "version", true)},
                   {"context", copy(h, "max_context", false)}, {"state", copy(live, "state", true)},
                   {"active", copy(live, "active", false)}, {"queued", copy(live, "queued", false)},
                   {"decode_tok_s", copy(live, "tok_s", false)}, {"prefill_tok_s", copy(live, "prefill_tok_s_mean", false)},
                   {"expert_cache_gb", copy(engine, "expert_cache_gb", false)}, {"period", period.substr(0, 16)},
                   {"usage", {{"read", copy(totals, "read", false)}, {"cached", copy(totals, "cached", false)},
                              {"written", copy(totals, "written", false)}, {"requests", copy(totals, "requests", false)},
                              {"saved_usd", copy(s, "usd", false)}}},
                   {"models", Json::array()}, {"gpus", Json::array()}};
    const auto installed = object(models).value("models", Json::array());
    if (installed.is_array()) for (const auto &model : installed)
    {
        if (!model.is_object() || result["models"].size() >= 100) continue;
        const bool running = model.contains("running") && model["running"].is_boolean() && model["running"].get<bool>();
        result["models"].push_back({{"name", copy(model, "model", true)}, {"quant", copy(model, "quant", true)}, {"running", running}});
    }
    const auto gpus = hardware.value("gpus", Json::array());
    if (gpus.is_array()) for (const auto &gpu : gpus)
    {
        if (!gpu.is_object() || result["gpus"].size() >= 16) continue;
        result["gpus"].push_back({{"index", copy(gpu, "index", false)}, {"util", copy(gpu, "util", false)},
                                 {"temp_c", copy(gpu, "temp", false)}, {"power_w", copy(gpu, "power", false)},
                                 {"used_bytes", copy(gpu, "mem_used", false)}, {"total_bytes", copy(gpu, "mem_total", false)}});
    }
    return result;
}

inline bool MobileReasoningAllowed(const std::string &effort, const std::vector<std::string> &choices)
{
    return std::find(choices.begin(), choices.end(), effort) != choices.end();
}
}
