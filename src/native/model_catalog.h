#pragma once
#include "http.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <initializer_list>
#include <limits>
#include <locale>
#include <sstream>
#include <vector>

inline constexpr int NativeAboutReportControlId = 209;
inline constexpr int NativeModelSetupCommandControlId = 279;
inline constexpr int NativeCatalogModelCardHeight = 140;
static_assert(NativeAboutReportControlId != NativeModelSetupCommandControlId);

inline int NativeCatalogListHeight(int rows) noexcept
{
    const long long requested = static_cast<long long>(std::max(0, rows)) * NativeCatalogModelCardHeight;
    return static_cast<int>(std::clamp<long long>(requested, NativeCatalogModelCardHeight,
                                                   std::numeric_limits<int>::max()));
}

inline std::string CatalogSizeLabel(const Json &entry)
{
    if (!entry.is_object() || !entry.contains("size_gb") || !entry["size_gb"].is_number())
        return "size not supplied by Maya catalog";
    const double sizeGb = entry["size_gb"].get<double>();
    if (!std::isfinite(sizeGb) || sizeGb <= 0)
        return "size not supplied by Maya catalog";
    std::ostringstream out;
    try { out.imbue(std::locale("")); }
    catch (...) {}
    const int decimals = std::abs(sizeGb - std::round(sizeGb)) < 0.05 ? 0 : 1;
    out << std::fixed << std::setprecision(decimals) << sizeGb;
    return "about " + out.str() + " GB";
}

inline std::string CatalogProviderLabel(const Json &entry)
{
    if (!entry.is_object()) return {};
    for (const char *key : {"by", "publisher", "author", "creator", "owner"})
        if (entry.contains(key) && entry[key].is_string() && !entry[key].get_ref<const std::string &>().empty())
            return "by " + entry[key].get<std::string>();
    return {};
}

inline std::string CatalogCardMetadataLabel(const Json &entry)
{
    std::vector<std::string> details;
    if (entry.is_object())
    {
        for (const char *key : {"family", "quant"})
            if (entry.contains(key) && entry[key].is_string() && !entry[key].get_ref<const std::string &>().empty())
                details.push_back(entry[key].get<std::string>());
    }
    details.push_back(CatalogSizeLabel(entry));
    const auto provider = CatalogProviderLabel(entry);
    if (!provider.empty()) details.push_back(provider);
    if (entry.is_object() && entry.value("recommended", false)) details.push_back("Maya recommended");
    else if (entry.is_object() && entry.value("top", false)) details.push_back("Featured by Maya");
    std::string label;
    for (const auto &detail : details)
    {
        if (!label.empty()) label += " · ";
        label += detail;
    }
    return label;
}

inline std::string CatalogCardFamilyQuantLabel(const Json &entry)
{
    std::vector<std::string> details;
    if (entry.is_object())
        for (const char *key : {"family", "quant"})
            if (entry.contains(key) && entry[key].is_string() && !entry[key].get_ref<const std::string &>().empty())
                details.push_back(entry[key].get<std::string>());
    if (details.size() == 2) return details[0] + " · " + details[1];
    if (details.size() == 1)
    {
        const auto key = entry.contains("family") && entry["family"].is_string() &&
                         !entry["family"].get_ref<const std::string &>().empty() ? "quant" : "family";
        return details.front() + " · " + key + " not supplied by Maya catalog";
    }
    return "family and quant not supplied by Maya catalog";
}

inline std::string CatalogCardProviderLabel(const Json &entry)
{
    std::string label = CatalogProviderLabel(entry);
    if (entry.is_object() && entry.value("recommended", false))
    {
        if (!label.empty()) label += " · ";
        label += "Maya recommended";
    }
    else if (entry.is_object() && entry.value("top", false))
    {
        if (!label.empty()) label += " · ";
        label += "Featured by Maya";
    }
    if (label.empty()) return "provider not supplied by Maya catalog";
    return label;
}

inline std::string CatalogCardDescriptionLabel(const Json &entry)
{
    if (!entry.is_object()) return {};
    for (const char *key : {"note", "description", "about"})
        if (entry.contains(key) && entry[key].is_string() && !entry[key].get_ref<const std::string &>().empty())
            return entry[key].get<std::string>();
    return {};
}

inline std::string CatalogCardSourceLabel(const Json &entry)
{
    if (entry.is_object())
        for (const char *key : {"repo", "source", "repository"})
            if (entry.contains(key) && entry[key].is_string() && !entry[key].get_ref<const std::string &>().empty())
                return entry[key].get<std::string>();
    if (entry.is_object() && entry.contains("id") && entry["id"].is_string() &&
        !entry["id"].get_ref<const std::string &>().empty())
        return "Maya catalog · " + entry["id"].get<std::string>();
    return "Maya model catalog";
}

inline std::string CatalogDetailsLabel(const Json &entry)
{
    std::vector<std::string> details;
    const auto provider = CatalogProviderLabel(entry);
    if (!provider.empty()) details.push_back(provider);
    details.push_back(CatalogSizeLabel(entry));
    if (entry.is_object())
    {
        const auto note = entry.find("note");
        if (note != entry.end() && note->is_string() && !note->get_ref<const std::string &>().empty())
            details.push_back(note->get<std::string>());
    }
    std::string label;
    for (const auto &detail : details)
    {
        if (!label.empty()) label += " · ";
        label += detail;
    }
    return label;
}

inline constexpr const wchar_t *NativeModelSetupCommand(unsigned choice) noexcept
{
    if (choice == 1) return L"START-MAYA.bat --setup";
    if (choice == 2) return L"./maya.sh --setup";
    return nullptr;
}

inline bool CatalogInstalled(const Json &entry)
{
    if (!entry.is_object()) return false;
    const auto it = entry.find("installed");
    if (it == entry.end() || it->is_null()) return false;
    if (it->is_boolean()) return it->get<bool>();
    if (it->is_number()) return it->get<double>() != 0;
    if (it->is_string()) return !it->get_ref<const std::string &>().empty();
    return true;
}
inline bool ModelCatalogHasSnapshot(const Json &catalog)
{
    return catalog.is_object() && catalog.contains("models") && catalog["models"].is_array();
}
inline constexpr const char *CatalogUnavailablePrefix() noexcept
{
    return "Model catalog unavailable:";
}
inline std::string CatalogUnavailableStatus(const std::string &error)
{
    return std::string(CatalogUnavailablePrefix()) + " " + error;
}
inline bool CatalogStatusIsUnavailable(const std::string &status)
{
    return status.rfind(CatalogUnavailablePrefix(), 0) == 0;
}
inline bool CatalogCanDownload(const Json &entry)
{
    return entry.is_object() && entry.contains("id") && entry["id"].is_string() &&
           !entry["id"].get<std::string>().empty() && !CatalogInstalled(entry);
}

inline bool CatalogCanStartPull(const Json &entry, bool pullActive, bool requestInFlight, bool catalogUnavailable)
{
    return !catalogUnavailable && !pullActive && !requestInFlight && CatalogCanDownload(entry);
}

inline RECT CatalogDownloadActionRect(const RECT &card) noexcept
{
    return RECT{card.right - 128, card.top + 7, card.right - 12, card.top + 35};
}

inline bool CatalogDownloadActionHit(const RECT &card, POINT point) noexcept
{
    const auto action = CatalogDownloadActionRect(card);
    return point.x >= action.left && point.x < action.right &&
           point.y >= action.top && point.y < action.bottom;
}

inline std::vector<int> CatalogListRowModelIndices(const Json &models)
{
    std::vector<int> rows;
    if (!models.is_array()) return rows;
    const auto isOther = [](const Json &entry)
    {
        return entry.is_object() && entry.contains("group") && entry["group"].is_string() &&
               entry["group"].get<std::string>() == "other";
    };
    bool hasOther = false;
    for (std::size_t i = 0; i < models.size(); ++i)
    {
        if (isOther(models[i])) hasOther = true;
        else rows.push_back(static_cast<int>(i));
    }
    if (hasOther) rows.push_back(-1);
    for (std::size_t i = 0; i < models.size(); ++i)
        if (isOther(models[i])) rows.push_back(static_cast<int>(i));
    return rows;
}

inline int CatalogModelIndexForListRow(const std::vector<int> &rows, int row) noexcept
{
    return row >= 0 && static_cast<std::size_t>(row) < rows.size() ? rows[static_cast<std::size_t>(row)] : -1;
}

inline bool CatalogDownloadFailed(const Json &entry, const Json &pull)
{
    if (!entry.is_object() || !pull.is_object()) return false;
    const auto id = entry.find("id"), model = pull.find("model"), state = pull.find("state");
    return id != entry.end() && id->is_string() && model != pull.end() && model->is_string() &&
           id->get<std::string>() == model->get<std::string>() && state != pull.end() &&
           state->is_string() && state->get<std::string>() == "error";
}

inline bool ModelCatalogVisible(bool expanded, bool pullActive)
{
    return expanded || pullActive;
}

constexpr const wchar_t *NativeModelLoadButtonText(bool loaded, bool loading, bool unloading) noexcept
{
    if (loading) return L"Loading…";
    if (unloading) return L"Unloading…";
    return loaded ? L"Unload model" : L"Load model";
}

constexpr bool NativeModelLoadButtonEnabled(bool selectedRunning, bool canUnload, bool busy) noexcept
{
    return selectedRunning && canUnload && !busy;
}
