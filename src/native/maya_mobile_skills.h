#pragma once
#include "agent_plugin_settings.h"

namespace maya_mobile
{
// The paired client can select existing skills. Tool permissions stay on the PC.
inline Json SkillsView(const Json &settings, const std::vector<maya_agent_skills::Skill> &skills)
{
    Json cards = Json::array();
    for (const auto &card : maya_plugin_settings::Cards(settings, skills))
        cards.push_back({{"id", card.id}, {"title", card.title}, {"description", card.description},
                         {"kind", card.kind}, {"enabled", card.enabled}});
    return {{"cards", std::move(cards)}};
}

inline bool SetSkillSelection(const Json &settings, const std::vector<maya_agent_skills::Skill> &skills,
                              const std::string &name, bool enabled, Json &selection)
{
    const auto found = std::find_if(skills.begin(), skills.end(),
                                   [&](const auto &skill) { return skill.name == name; });
    if (found == skills.end() || !maya_agent_skills::ValidName(name)) return false;
    selection = NormalizeHarnessChatSettings(settings)["agent_skills"];
    const auto at = std::find(selection.begin(), selection.end(), Json(name));
    if (enabled && at == selection.end())
    {
        if (selection.size() >= maya_agent_skills::MaxCatalogSkills) return false;
        selection.push_back(name);
    }
    else if (!enabled && at != selection.end()) selection.erase(at);
    return true;
}
}
