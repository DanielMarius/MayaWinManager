#pragma once

#include "../../src/config.h"
#include "hf_accounts.h"
#include "hf_integrity.h"
#include <windows.h>
#include <winhttp.h>
#include <algorithm>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>

namespace maya_broker {

class HubHandle {
public:
    explicit HubHandle(HINTERNET value = nullptr) : value_(value) {}
    HubHandle(const HubHandle&) = delete;
    HubHandle& operator=(const HubHandle&) = delete;
    HubHandle(HubHandle&& other) noexcept : value_(other.value_) { other.value_ = nullptr; }
    ~HubHandle() { if (value_) WinHttpCloseHandle(value_); }
    operator HINTERNET() const noexcept { return value_; }
    HINTERNET Get() const noexcept { return value_; }
private:
    HINTERNET value_ = nullptr;
};

struct HubResponse {
    DWORD status = 0;
    std::string body;
    std::wstring link;
    std::wstring repoCommit;
    std::wstring redirect;
};

class HfCatalogClient {
public:
    Json ListModelRepositories(const std::wstring& accountId) const {
        auto token = HfAccountStore().Read(accountId);
        if (token.Empty())
            throw std::runtime_error("Select a saved Hugging Face account to list its model repositories.");

        Json repositories = Json::array();
        std::set<std::wstring> visited;
        std::string path = "/api/settings/repositories";
        for (size_t page = 0; page < 1024 && !path.empty(); ++page) {
            const auto response = Get(path, token.Get());
            if (response.status == 401 || response.status == 403)
                throw std::runtime_error("Hugging Face denied repository access. Check the selected account token.");
            if (response.status != 200)
                throw std::runtime_error("Hugging Face model repository listing failed (HTTP " + std::to_string(response.status) + ").");
            if (!visited.insert(Wide(path)).second)
                throw std::runtime_error("Hugging Face returned a repeated repository pagination link.");

            const auto entries = Json::parse(response.body, nullptr, false);
            if (!entries.is_array())
                throw std::runtime_error("Hugging Face returned an unexpected model repository listing.");
            for (const auto& entry : entries) {
                if (!entry.is_object() || entry.value("type", std::string()) != "model" ||
                    !entry.contains("id") || !entry["id"].is_string()) continue;
                const auto id = entry["id"].get<std::string>();
                try { ValidateRepository(id); }
                catch (const std::exception&) { continue; }
                Json item{{"id", id}, {"type", "model"}};
                if (entry.contains("visibility") && entry["visibility"].is_string())
                    item["visibility"] = entry["visibility"];
                if (entry.contains("storage") && entry["storage"].is_number_unsigned())
                    item["storage_bytes"] = entry["storage"];
                else if (entry.contains("storage") && entry["storage"].is_number_integer() &&
                         entry["storage"].get<int64_t>() >= 0)
                    item["storage_bytes"] = entry["storage"];
                repositories.push_back(std::move(item));
                if (repositories.size() > 20000)
                    throw std::runtime_error("Hugging Face model repository list exceeds the Broker safety limit.");
            }
            const auto nextPage = NextPagePath(response.link, L"/api/settings/repositories");
            path = nextPage.empty() ? std::string() : Utf8(nextPage);
        }
        if (!path.empty()) throw std::runtime_error("Hugging Face model repository listing exceeded the page limit.");
        return Json{{"repositories", std::move(repositories)}, {"token_exposed", false}};
    }

    Json ListTree(const std::wstring& accountId, const std::string& repository,
                  const std::string& revision = "main") const {
        ValidateRepository(repository);
        ValidateRevision(revision);
        auto token = HfAccountStore().Read(accountId);
        std::string resolvedCommit;
        std::string treeRevision = revision;
        if (IsCommitId(revision)) {
            resolvedCommit = revision;
        } else if (revision == "main") {
            const auto model = Get("/api/models/" + EncodeRepo(repository), token.Get());
            if (model.status == 401 || model.status == 403)
                throw std::runtime_error(token.Empty()
                    ? "Hugging Face requires an account token for this private or gated repository."
                    : "Hugging Face denied access. Check the selected account token and repository access.");
            if (model.status != 200)
                throw std::runtime_error("Hugging Face model metadata lookup failed (HTTP " + std::to_string(model.status) + ").");
            const auto metadata = Json::parse(model.body, nullptr, false);
            if (!metadata.is_object() || !metadata.contains("sha") || !metadata["sha"].is_string() ||
                !IsCommitId(metadata["sha"].get<std::string>()))
                throw std::runtime_error("Hugging Face model metadata returned no valid pinned commit ID.");
            resolvedCommit = metadata["sha"].get<std::string>();
            treeRevision = resolvedCommit;
        }
        Json files = Json::array();
        std::set<std::wstring> visited;
        std::string path = "/api/models/" + EncodeRepo(repository) + "/tree/" + EncodeSegment(treeRevision) +
                           "?recursive=true&expand=true";

        for (size_t page = 0; page < 1024 && !path.empty(); ++page) {
            auto response = Get(path, token.Get());
            if (resolvedCommit.empty() && !response.repoCommit.empty()) resolvedCommit = Utf8(response.repoCommit);
            if (response.status == 401 || response.status == 403)
                throw std::runtime_error(token.Empty()
                    ? "Hugging Face requires an account token for this private or gated repository."
                    : "Hugging Face denied access. Check the selected account token and repository access.");
            if (response.status != 200)
                throw std::runtime_error("Hugging Face repository listing failed (HTTP " + std::to_string(response.status) + ").");
            if (!visited.insert(Wide(path)).second)
                throw std::runtime_error("Hugging Face returned a repeated pagination link.");

            const auto entries = Json::parse(response.body, nullptr, false);
            if (!entries.is_array()) throw std::runtime_error("Hugging Face returned an unexpected repository listing.");
            for (const auto& entry : entries) {
                if (!entry.is_object() || entry.value("type", std::string()) != "file" ||
                    !entry.contains("path") || !entry["path"].is_string()) continue;
                const bool isLfs = entry.contains("lfs") && entry["lfs"].is_object();
                Json item{{"path", entry["path"]}, {"type", "file"}, {"is_lfs", isLfs}};
                if (entry.contains("size") && entry["size"].is_number_unsigned()) item["size_bytes"] = entry["size"];
                else if (entry.contains("size") && entry["size"].is_number_integer() && entry["size"].get<int64_t>() >= 0)
                    item["size_bytes"] = entry["size"];
                if (entry.contains("oid") && entry["oid"].is_string()) item["oid"] = entry["oid"];
                if (isLfs) {
                    const auto& lfs = entry["lfs"];
                    if (lfs.contains("sha256") && lfs["sha256"].is_string()) item["sha256"] = lfs["sha256"];
                    else if (lfs.contains("oid") && lfs["oid"].is_string()) {
                        const auto lfsOid = lfs["oid"].get<std::string>();
                        if (IsHubLfsOidRedacted(lfsOid)) item["lfs_digest_redacted"] = true;
                        else item["sha256"] = NormalizeHubLfsSha256Oid(lfsOid);
                    }
                    if (lfs.contains("size") && lfs["size"].is_number()) item["lfs_size_bytes"] = lfs["size"];
                }
                files.push_back(std::move(item));
                if (files.size() > 200000) throw std::runtime_error("Hugging Face listing exceeds the Broker safety limit.");
            }
            const auto nextPage = NextPagePath(response.link, L"/api/models/");
            path = nextPage.empty() ? std::string() : Utf8(nextPage);
        }
        if (!path.empty()) throw std::runtime_error("Hugging Face repository listing exceeded the page limit.");
        return Json{{"repository", repository}, {"revision", revision}, {"revision_commit", resolvedCommit}, {"files", std::move(files)},
                    {"token_exposed", false}};
    }

private:
    static bool IsCommitId(const std::string& value) noexcept {
        return value.size() == 40 && std::all_of(value.begin(), value.end(), [](unsigned char c) {
            return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
        });
    }

    static void ValidateRepository(const std::string& repository) {
        const auto slash = repository.find('/');
        if (slash == std::string::npos || slash == 0 || slash == repository.size() - 1 ||
            repository.find('/', slash + 1) != std::string::npos)
            throw std::runtime_error("Use a Hugging Face repository ID in owner/model form.");
        const auto valid = [](const std::string& part) {
            return !part.empty() && part != "." && part != ".." && part.size() <= 96 &&
                std::all_of(part.begin(), part.end(), [](unsigned char c) {
                    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                           (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.';
                });
        };
        if (!valid(repository.substr(0, slash)) || !valid(repository.substr(slash + 1)))
            throw std::runtime_error("The Hugging Face repository ID contains unsupported characters.");
    }

    static void ValidateRevision(const std::string& revision) {
        if (revision.empty() || revision.size() > 128 || revision == "." || revision == ".." ||
            std::any_of(revision.begin(), revision.end(), [](unsigned char c) {
                return !((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                         (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '/');
            }))
            throw std::runtime_error("The Hugging Face revision contains unsupported characters.");
    }

    static std::string EncodeSegment(std::string_view value) {
        static constexpr char hex[] = "0123456789ABCDEF";
        std::string encoded;
        for (unsigned char c : value) {
            if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~') {
                encoded.push_back(static_cast<char>(c));
            } else {
                encoded.push_back('%');
                encoded.push_back(hex[c >> 4]);
                encoded.push_back(hex[c & 15]);
            }
        }
        return encoded;
    }

    static std::string EncodeRepo(const std::string& repository) {
        const auto slash = repository.find('/');
        return EncodeSegment(std::string_view(repository).substr(0, slash)) + "/" +
               EncodeSegment(std::string_view(repository).substr(slash + 1));
    }

    static HubResponse Get(const std::string& path, const std::wstring& token) {
        std::string nextPath = path;
        for (size_t redirect = 0; redirect <= 4; ++redirect) {
            auto response = GetOnce(nextPath, token);
            const bool redirected = response.status == 301 || response.status == 302 || response.status == 303 ||
                                    response.status == 307 || response.status == 308;
            if (!redirected) return response;
            if (!token.empty())
                throw std::runtime_error("A Hugging Face API redirect was refused to keep the account token private.");
            if (redirect == 4) throw std::runtime_error("Hugging Face public API redirects exceeded the Broker limit.");
            nextPath = PublicRedirectPath(response.redirect);
        }
        throw std::runtime_error("Hugging Face public API redirect handling failed.");
    }

    static std::string PublicRedirectPath(const std::wstring& location) {
        if (location.empty() || location.size() > 4096 ||
            std::any_of(location.begin(), location.end(), [](wchar_t c) {
                return c == L'\\' || c == L'\r' || c == L'\n' || c < 0x20;
            }))
            throw std::runtime_error("Hugging Face returned an invalid public redirect target.");
        std::wstring path;
        if (location.front() == L'/') {
            if (location.size() < 2 || location[1] == L'/')
                throw std::runtime_error("Hugging Face public redirect target is not a same-host path.");
            path = location;
        } else {
            URL_COMPONENTS components{};
            components.dwStructSize = sizeof(components);
            components.dwSchemeLength = components.dwHostNameLength = -1;
            components.dwUrlPathLength = components.dwExtraInfoLength = -1;
            if (!WinHttpCrackUrl(location.c_str(), 0, 0, &components) || components.nScheme != INTERNET_SCHEME_HTTPS ||
                components.nPort != INTERNET_DEFAULT_HTTPS_PORT ||
                components.dwHostNameLength != 14 || _wcsnicmp(components.lpszHostName, L"huggingface.co", 14) != 0)
                throw std::runtime_error("Hugging Face public redirect left its HTTPS API host.");
            path.assign(components.lpszUrlPath, components.dwUrlPathLength);
            if (components.dwExtraInfoLength) path.append(components.lpszExtraInfo, components.dwExtraInfoLength);
        }
        if (path.rfind(L"/api/models/", 0) != 0 || path.find(L'#') != std::wstring::npos)
            throw std::runtime_error("Hugging Face public redirect target is outside the model API.");
        return Utf8(path);
    }

    static HubResponse GetOnce(const std::string& path, const std::wstring& token) {
        HubHandle session(WinHttpOpen(L"Maya Win-Manager Broker/0.0.1", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                                      WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0));
        if (!session) throw std::runtime_error("Cannot open the Hugging Face HTTPS connection.");
        WinHttpSetTimeouts(session, 5000, 5000, 15000, 30000);
        HubHandle connection(WinHttpConnect(session, L"huggingface.co", INTERNET_DEFAULT_HTTPS_PORT, 0));
        if (!connection) throw std::runtime_error("Cannot connect to the Hugging Face API host.");
        const auto widePath = Wide(path);
        HubHandle request(WinHttpOpenRequest(connection, L"GET", widePath.c_str(), nullptr,
            WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE));
        if (!request) throw std::runtime_error("Cannot create the Hugging Face API request.");
        DWORD redirectPolicy = WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
        if (!WinHttpSetOption(request, WINHTTP_OPTION_REDIRECT_POLICY, &redirectPolicy, sizeof(redirectPolicy)))
            throw std::runtime_error("Cannot disable automatic redirects for the Hugging Face API request.");
        if (!token.empty() && std::any_of(token.begin(), token.end(), [](wchar_t c) { return c < 0x21 || c > 0x7e; }))
            throw std::runtime_error("The selected Hugging Face token is invalid.");
        static constexpr std::wstring_view baseHeaders = L"Accept: application/json\r\nUser-Agent: Maya-Win-Manager-Broker/0.0.1\r\n";
        static constexpr std::wstring_view authorizationPrefix = L"Authorization: Bearer ";
        SecretText headers;
        headers.Reserve(baseHeaders.size() + (token.empty() ? 0 : authorizationPrefix.size() + token.size() + 2));
        headers.Append(baseHeaders);
        if (!token.empty()) {
            headers.Append(authorizationPrefix);
            headers.Append(token);
            headers.Append(L"\r\n");
        }
        const BOOL addedHeaders = WinHttpAddRequestHeaders(request, headers.Get().c_str(),
            static_cast<DWORD>(headers.Get().size()), WINHTTP_ADDREQ_FLAG_ADD);
        const BOOL requestSent = addedHeaders &&
            WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0);
        headers.Clear();
        if (!requestSent ||
            !WinHttpReceiveResponse(request, nullptr))
            throw std::runtime_error("Hugging Face repository request failed before returning a response.");

        HubResponse response;
        DWORD statusSize = sizeof(response.status);
        if (!WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                                 WINHTTP_HEADER_NAME_BY_INDEX, &response.status, &statusSize, WINHTTP_NO_HEADER_INDEX))
            throw std::runtime_error("Hugging Face returned no HTTP status.");
        response.link = QueryLink(request);
        response.repoCommit = QueryHeader(request, L"X-Repo-Commit");
        response.redirect = QueryHeader(request, L"Location");
        char buffer[16384];
        DWORD count = 0;
        while (true) {
            if (!WinHttpReadData(request, buffer, sizeof(buffer), &count))
                throw std::runtime_error("Hugging Face metadata response could not be read completely.");
            if (!count) break;
            response.body.append(buffer, count);
            if (response.body.size() > 8 * 1024 * 1024)
                throw std::runtime_error("Hugging Face metadata page exceeds the Broker size limit.");
        }
        return response;
    }

    static std::wstring QueryLink(HINTERNET request) {
        DWORD bytes = 0;
        if (WinHttpQueryHeaders(request, WINHTTP_QUERY_CUSTOM, L"Link", nullptr, &bytes, WINHTTP_NO_HEADER_INDEX) ||
            GetLastError() != ERROR_INSUFFICIENT_BUFFER || bytes < sizeof(wchar_t) || bytes > 65536)
            return {};
        std::wstring value(bytes / sizeof(wchar_t), L'\0');
        if (!WinHttpQueryHeaders(request, WINHTTP_QUERY_CUSTOM, L"Link", value.data(), &bytes, WINHTTP_NO_HEADER_INDEX))
            return {};
        while (!value.empty() && value.back() == L'\0') value.pop_back();
        return value;
    }

    static std::wstring QueryHeader(HINTERNET request, const wchar_t* name) {
        DWORD bytes = 0;
        if (WinHttpQueryHeaders(request, WINHTTP_QUERY_CUSTOM, name, nullptr, &bytes, WINHTTP_NO_HEADER_INDEX) ||
            GetLastError() != ERROR_INSUFFICIENT_BUFFER || bytes < sizeof(wchar_t) || bytes > 4096)
            return {};
        std::wstring value(bytes / sizeof(wchar_t), L'\0');
        if (!WinHttpQueryHeaders(request, WINHTTP_QUERY_CUSTOM, name, value.data(), &bytes, WINHTTP_NO_HEADER_INDEX))
            return {};
        while (!value.empty() && value.back() == L'\0') value.pop_back();
        return value;
    }

    static std::wstring NextPagePath(const std::wstring& link, std::wstring_view requiredPathPrefix) {
        auto relation = link.find(L"rel=\"next\"");
        if (relation == std::wstring::npos) relation = link.find(L"rel=next");
        if (relation == std::wstring::npos) return {};
        const auto open = link.rfind(L'<', relation);
        const auto close = open == std::wstring::npos ? std::wstring::npos : link.find(L'>', open + 1);
        if (open == std::wstring::npos || close == std::wstring::npos || close <= open + 1)
            throw std::runtime_error("Hugging Face returned a malformed pagination link.");
        const auto url = link.substr(open + 1, close - open - 1);
        URL_COMPONENTS components{};
        components.dwStructSize = sizeof(components);
        components.dwSchemeLength = components.dwHostNameLength = -1;
        components.dwUrlPathLength = components.dwExtraInfoLength = -1;
        if (!WinHttpCrackUrl(url.c_str(), 0, 0, &components) || components.nScheme != INTERNET_SCHEME_HTTPS ||
            components.dwHostNameLength != 14 || _wcsnicmp(components.lpszHostName, L"huggingface.co", 14) != 0)
            throw std::runtime_error("Hugging Face returned a pagination link outside its HTTPS API host.");
        std::wstring path(components.lpszUrlPath, components.dwUrlPathLength);
        if (components.dwExtraInfoLength) path.append(components.lpszExtraInfo, components.dwExtraInfoLength);
        if (path.empty() || path.front() != L'/' || path.size() < requiredPathPrefix.size() ||
            path.compare(0, requiredPathPrefix.size(), requiredPathPrefix.data(), requiredPathPrefix.size()) != 0 ||
            (path.size() > requiredPathPrefix.size() && requiredPathPrefix.back() != L'/' &&
             path[requiredPathPrefix.size()] != L'/' && path[requiredPathPrefix.size()] != L'?'))
            throw std::runtime_error("Hugging Face returned an invalid pagination path.");
        return path;
    }
};

} // namespace maya_broker
