#pragma once

// Native Hugging Face tools. Credentials stay in the existing Windows
// Credential Manager store and are sent only to explicitly selected HF hosts.
#include "agent_workspace.h"
#include "maya_agent_web.h"
#include "maya_agent_images.h"
#include "../../Broker/src/hf_accounts.h"
#include <wincrypt.h>
#include <bcrypt.h>
#include <iomanip>

namespace maya_agent_huggingface
{
constexpr size_t MaxFileBytes = 16 * 1024 * 1024;
constexpr size_t MaxUploadBytes = 1024 * 1024;
struct Result { std::string text, image, extension; };

inline bool IsTool(const std::string &name)
{
    static const std::set<std::string> names = {
        "huggingface_inference", "huggingface_accounts", "huggingface_repositories",
        "huggingface_file_read", "huggingface_file_download", "huggingface_model_card",
        "huggingface_dataset_sample", "huggingface_papers_search",
        "huggingface_repo_create", "huggingface_file_upload", "huggingface_space_action"
    };
    return names.count(name) != 0;
}

inline Json ToolSchemas()
{
    Json tools = Json::array();
    const Json str{{"type", "string"}, {"minLength", 1}, {"maxLength", 512}};
    const auto add = [&](const char *name, const char *description, Json props, Json required) {
        const Json parameters{{"type", "object"}, {"properties", props}, {"required", required},
                              {"additionalProperties", false}};
        const Json function{{"name", name}, {"description", description}, {"parameters", parameters}};
        tools.push_back(Json{{"type", "function"}, {"function", function}});
    };
    const Json account{{"type", "string"}, {"minLength", 1}, {"maxLength", 48},
        {"description", "Saved Hugging Face account alias from huggingface_accounts."}};
    const Json repoType{{"type", "string"}, {"enum", Json::array({"model", "dataset", "space"})}};
    add("huggingface_accounts", "List saved Hugging Face account aliases without exposing tokens.", Json::object(), Json::array());
    add("huggingface_repositories", "List repositories accessible to a saved Hugging Face account. Requires account approval.",
        Json{{"account", account}}, Json::array({"account"}));
    add("huggingface_inference",
        "Call a hosted Hugging Face inference provider. May incur charges. Tasks are chat, embeddings, image or transcribe. "
        "For chat, embeddings and image supply input text. For transcribe supply a workspace-relative audio file path as input. "
        "Use an account alias and a Hub model ID. Image results are shown in chat.",
        Json{{"account", account}, {"model", str}, {"task", {{"type", "string"},
            {"enum", Json::array({"chat", "embeddings", "image", "transcribe"})}}}, {"input", str}},
        Json::array({"account", "model", "task", "input"}));
    const Json fileProps{{"repository", str}, {"repo_type", repoType}, {"path", str}, {"account", account}};
    add("huggingface_file_read", "Read a small text file from a Hub repository at main. Account is optional for public files.",
        fileProps, Json::array({"repository", "repo_type", "path"}));
    Json downloadProps = fileProps; downloadProps["destination"] = str;
    add("huggingface_file_download", "Stream a Hub file up to 100 GiB into a NEW file in the selected workspace. Account is optional. Failed downloads preserve the partial file.",
        downloadProps, Json::array({"repository", "repo_type", "path", "destination"}));
    add("huggingface_model_card", "Read the Markdown model card from a Hub model repository. Account is optional.",
        Json{{"repository", str}, {"account", account}}, Json::array({"repository"}));
    add("huggingface_dataset_sample", "Read the first rows of a public Hugging Face dataset configuration and split.",
        Json{{"repository", str}, {"config", str}, {"split", str}}, Json::array({"repository", "config", "split"}));
    add("huggingface_papers_search", "Search Hugging Face papers by topic or title.",
        Json{{"query", str}}, Json::array({"query"}));
    add("huggingface_repo_create", "Create a Hugging Face model, dataset or Space repository in the selected account. This changes remote data.",
        Json{{"account", account}, {"repository", str}, {"repo_type", repoType},
             {"private", {{"type", "boolean"}}}, {"space_sdk", {{"type", "string"},
                {"enum", Json::array({"static", "gradio", "docker", "streamlit"})}}}},
        Json::array({"account", "repository", "repo_type", "private"}));
    add("huggingface_file_upload", "Upload one selected workspace file to an existing Hub repository. This can overwrite the remote file and transmit large files.",
        Json{{"account", account}, {"repository", str}, {"repo_type", repoType},
             {"source", str}, {"path", str}, {"message", str}},
        Json::array({"account", "repository", "repo_type", "source", "path", "message"}));
    add("huggingface_space_action", "Pause or restart an owned Hugging Face Space. Restarting may incur hardware charges.",
        Json{{"account", account}, {"repository", str}, {"action", {{"type", "string"},
            {"enum", Json::array({"pause", "restart"})}}}}, Json::array({"account", "repository", "action"}));
    return tools;
}

inline std::string Base64(const std::string &bytes)
{
    DWORD size = 0;
    const DWORD flags = CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF;
    if (!CryptBinaryToStringA(reinterpret_cast<const BYTE *>(bytes.data()), static_cast<DWORD>(bytes.size()),
                              flags, nullptr, &size)) throw std::runtime_error("Could not encode file.");
    std::string out(size, '\0');
    if (!CryptBinaryToStringA(reinterpret_cast<const BYTE *>(bytes.data()), static_cast<DWORD>(bytes.size()),
                              flags, out.data(), &size)) throw std::runtime_error("Could not encode file.");
    out.resize(size);
    if (!out.empty() && out.back() == '\0') out.pop_back();
    return out;
}
inline bool SafeText(const std::string &s, size_t max = 512)
{
    return !s.empty() && s.size() <= max && s.find_first_of("\r\n\0", 0, 3) == std::string::npos;
}
inline bool RepoPath(const std::string &s)
{
    if (!SafeText(s) || s.front() == '/' || s.back() == '/') return false;
    size_t start = 0;
    while (start < s.size()) {
        const auto end = s.find('/', start);
        const auto part = s.substr(start, end == std::string::npos ? std::string::npos : end - start);
        if (part.empty() || part == "." || part == ".." ||
            part.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-") != std::string::npos) return false;
        if (end == std::string::npos) break;
        start = end + 1;
    }
    return true;
}
inline std::string RepoPlural(const std::string &type)
{
    if (type == "model") return "models";
    if (type == "dataset") return "datasets";
    if (type == "space") return "spaces";
    throw std::runtime_error("Repository type must be model, dataset or space.");
}
inline bool RepositoryId(const std::string &s)
{
    const auto slash = s.find('/');
    return slash != std::string::npos && slash > 0 && slash + 1 < s.size() &&
        s.find('/', slash + 1) == std::string::npos && RepoPath(s);
}
inline std::string ReadWorkspace(const std::string &workspace, const std::string &path, size_t limit)
{
    const auto root = maya_agent_workspace::CanonicalWorkspaceRoot(workspace);
    const auto file = maya_agent_workspace::ResolveWorkspacePath(root, path, false);
    if (maya_agent_workspace::IsSensitiveName(file)) throw std::runtime_error("Protected workspace file.");
    std::error_code ec;
    const auto size = std::filesystem::file_size(file, ec);
    if (ec || size > limit || !std::filesystem::is_regular_file(file, ec))
        throw std::runtime_error("Workspace file is unavailable or exceeds the size limit.");
    std::ifstream input(file, std::ios::binary);
    std::string bytes(static_cast<size_t>(size), '\0');
    if (!input || (size && !input.read(bytes.data(), static_cast<std::streamsize>(size))))
        throw std::runtime_error("Could not read the workspace file.");
    return bytes;
}
inline std::filesystem::path NewWorkspaceTarget(const std::string &workspace, const std::string &path)
{
    namespace fs = std::filesystem;
    const auto root = maya_agent_workspace::CanonicalWorkspaceRoot(workspace);
    if (!maya_agent_workspace::SafeRelativePath(path, false)) throw std::runtime_error("Unsafe destination.");
    const fs::path rel(Wide(path));
    if (maya_agent_workspace::IsSensitiveName(rel)) throw std::runtime_error("Protected destination.");
    const auto parent = rel.has_parent_path()
        ? maya_agent_workspace::ResolveWorkspacePath(root, Utf8(rel.parent_path().generic_wstring()), true) : root;
    const auto target = parent / rel.filename();
    if (!maya_agent_workspace::IsWithinRoot(root, target, false)) throw std::runtime_error("Unsafe destination.");
    return target;
}

// No automatic redirects. Only file reads may follow verified HF storage URLs,
// and the bearer token is never forwarded to a storage host.
struct Response { DWORD status{}; std::string body, location, contentType; };
inline std::string Header(HINTERNET request, const wchar_t *name)
{
    DWORD bytes = 0;
    WinHttpQueryHeaders(request, WINHTTP_QUERY_CUSTOM, name, nullptr, &bytes, WINHTTP_NO_HEADER_INDEX);
    if (!bytes || bytes > 65536) return {};
    std::wstring out(bytes / sizeof(wchar_t), L'\0');
    if (!WinHttpQueryHeaders(request, WINHTTP_QUERY_CUSTOM, name, out.data(), &bytes, WINHTTP_NO_HEADER_INDEX)) return {};
    while (!out.empty() && out.back() == L'\0') out.pop_back();
    return Utf8(out);
}
inline Response Request(const std::wstring &host, const std::wstring &path, const wchar_t *method,
                        const std::wstring &token, const std::string &body, const wchar_t *contentType,
                        size_t limit, std::atomic<HINTERNET> &active, const std::atomic_bool &cancelled)
{
    if (cancelled.load()) throw std::runtime_error("Hugging Face request cancelled.");
    MayaAgentWebHandle session(WinHttpOpen(L"Maya Win-Manager/0.0.10", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
        WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0));
    if (!session.Get() || !WinHttpSetTimeouts(session.Get(), 5000, 5000, 30000, 120000))
        throw std::runtime_error("Could not initialize Hugging Face HTTPS.");
    MayaAgentWebHandle connection(WinHttpConnect(session.Get(), host.c_str(), INTERNET_DEFAULT_HTTPS_PORT, 0));
    if (!connection.Get()) throw std::runtime_error("Could not connect to Hugging Face.");
    auto handle = WinHttpOpenRequest(connection.Get(), method, path.c_str(), nullptr, WINHTTP_NO_REFERER,
                                     WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
    if (!handle) throw std::runtime_error("Could not create Hugging Face request.");
    MayaAgentWebRequest request(handle, active);
    DWORD noRedirect = WINHTTP_DISABLE_REDIRECTS;
    if (!WinHttpSetOption(request.Get(), WINHTTP_OPTION_DISABLE_FEATURE, &noRedirect, sizeof(noRedirect)))
        throw std::runtime_error("Could not disable redirects.");
    std::wstring headers;
    if (!token.empty()) headers = L"Authorization: Bearer " + token + L"\r\n";
    if (contentType && *contentType) headers += std::wstring(L"Content-Type: ") + contentType + L"\r\n";
    if (contentType && wcscmp(contentType, L"application/vnd.git-lfs+json") == 0)
        headers += L"Accept: application/vnd.git-lfs+json\r\n";
    const BOOL sent = !cancelled.load() && WinHttpSendRequest(request.Get(),
        headers.empty() ? WINHTTP_NO_ADDITIONAL_HEADERS : headers.c_str(), static_cast<DWORD>(headers.size()),
        body.empty() ? WINHTTP_NO_REQUEST_DATA : const_cast<char *>(body.data()),
        static_cast<DWORD>(body.size()), static_cast<DWORD>(body.size()), 0);
    if (!headers.empty()) SecureZeroMemory(headers.data(), headers.size() * sizeof(wchar_t));
    if (!sent || !WinHttpReceiveResponse(request.Get(), nullptr)) throw std::runtime_error("Hugging Face request failed or was cancelled.");
    Response response;
    DWORD size = sizeof(response.status);
    if (!WinHttpQueryHeaders(request.Get(), WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
        WINHTTP_HEADER_NAME_BY_INDEX, &response.status, &size, WINHTTP_NO_HEADER_INDEX))
        throw std::runtime_error("Hugging Face returned no HTTP status.");
    if (response.status >= 300 && response.status < 400) {
        response.location = Header(request.Get(), L"Location");
        return response;
    }
    if (response.status < 200 || response.status >= 300)
        throw std::runtime_error("Hugging Face returned HTTP " + std::to_string(response.status) + ".");
    response.contentType = Header(request.Get(), L"Content-Type");
    char buffer[8192];
    for (;;) {
        DWORD count = 0;
        if (cancelled.load() || !WinHttpReadData(request.Get(), buffer, sizeof(buffer), &count))
            throw std::runtime_error("Hugging Face response failed or was cancelled.");
        if (!count) break;
        if (response.body.size() + count > limit) throw std::runtime_error("Hugging Face response exceeds the size limit.");
        response.body.append(buffer, count);
    }
    return response;
}

inline void ValidateArguments(const std::string &name, const Json &args)
{
    if (!IsTool(name) || !args.is_object()) throw std::runtime_error("Invalid Hugging Face tool.");
    Json schema;
    for (const auto &item : ToolSchemas()) if (item["function"]["name"] == name) { schema = item["function"]["parameters"]; break; }
    const auto &props = schema.at("properties");
    for (const auto &required : schema.at("required"))
        if (!args.contains(required.get<std::string>())) throw std::runtime_error("Missing Hugging Face tool argument.");
    for (auto it = args.begin(); it != args.end(); ++it) {
        if (!props.contains(it.key())) throw std::runtime_error("Unexpected Hugging Face tool argument.");
        const auto &p = props.at(it.key());
        if (p.value("type", std::string()) == "boolean") {
            if (!it.value().is_boolean()) throw std::runtime_error("Expected a boolean.");
        } else {
            if (!it.value().is_string() || !SafeText(it.value().get<std::string>()))
                throw std::runtime_error("Expected a bounded single-line string.");
            const auto v = it.value().get<std::string>();
            if (it.key() == "account" && v != "@public" && !maya_broker::IsValidHfAccountAlias(Wide(v)))
                throw std::runtime_error("Invalid saved account alias.");
            if ((it.key() == "repository" || it.key() == "model") && !RepositoryId(v))
                throw std::runtime_error("Use an owner/name Hub repository ID.");
            if (it.key() == "repo_type") (void)RepoPlural(v);
            if (it.key() == "path" && !RepoPath(v)) throw std::runtime_error("Invalid Hub file path.");
            if ((it.key() == "source" || it.key() == "destination") && !maya_agent_workspace::SafeRelativePath(v, false))
                throw std::runtime_error("Use a safe workspace-relative path.");
            if ((it.key() == "config" || it.key() == "split") && !RepoPath(v))
                throw std::runtime_error("Invalid dataset configuration or split.");
        }
    }
    if (name == "huggingface_inference") {
        const auto task = args.at("task").get<std::string>();
        if (task != "chat" && task != "embeddings" && task != "image" && task != "transcribe")
            throw std::runtime_error("Unsupported inference task.");
        if (task == "transcribe" && !maya_agent_workspace::SafeRelativePath(args.at("input").get<std::string>(), false))
            throw std::runtime_error("Audio input must be a workspace-relative path.");
    }
    if (name == "huggingface_repo_create" && args.at("repo_type") == "space" &&
        (!args.contains("space_sdk") || (args.at("space_sdk") != "static" && args.at("space_sdk") != "gradio" &&
          args.at("space_sdk") != "docker" && args.at("space_sdk") != "streamlit")))
        throw std::runtime_error("Creating a Space requires a supported space_sdk.");
    if (name == "huggingface_space_action" && args.at("action") != "pause" && args.at("action") != "restart")
        throw std::runtime_error("Choose pause or restart for the Space.");
    if ((name == "huggingface_inference" || name == "huggingface_repositories" ||
         name == "huggingface_repo_create" || name == "huggingface_file_upload" || name == "huggingface_space_action") && args.at("account") == "@public")
        throw std::runtime_error("This operation requires a saved authenticated Hugging Face account.");
}

inline std::wstring HubPath(const Json &args)
{
    const auto type = args.value("repo_type", std::string("model"));
    const auto repo = args.at("repository").get<std::string>();
    const auto prefix = type == "dataset" ? "datasets/" : type == "space" ? "spaces/" : "";
    return Wide(std::string("/") + prefix + repo + "/resolve/main/" +
                args.value("path", std::string("README.md")));
}

inline std::string AbsoluteHubLocation(const std::string &location, const std::wstring &host)
{
    // Hub also responds with origin-relative redirects to its resolve cache.
    if (!location.empty() && location.front() == '/') {
        if (location.size() > 1 && location[1] == '/') throw std::runtime_error("Invalid Hub redirect.");
        return "https://" + Utf8(host) + location;
    }
    return location;
}

inline std::string ReadHubFile(const Json &args, const std::wstring &token, size_t limit,
                               std::atomic<HINTERNET> &active, const std::atomic_bool &cancelled)
{
    std::wstring currentHost = L"huggingface.co";
    auto response = Request(currentHost, HubPath(args), L"GET", token, {}, nullptr, limit, active, cancelled);
    for (int i = 0; response.status >= 300 && response.status < 400 && i < 5; ++i) {
        URL_COMPONENTS url{}; url.dwStructSize = sizeof(url);
        url.dwSchemeLength = url.dwHostNameLength = url.dwUrlPathLength = url.dwExtraInfoLength =
            url.dwUserNameLength = url.dwPasswordLength = static_cast<DWORD>(-1);
        const auto location = Wide(AbsoluteHubLocation(response.location, currentHost));
        if (location.empty() || !WinHttpCrackUrl(location.c_str(), 0, 0, &url) ||
            url.nScheme != INTERNET_SCHEME_HTTPS || url.nPort != INTERNET_DEFAULT_HTTPS_PORT ||
            url.dwUserNameLength || url.dwPasswordLength)
            throw std::runtime_error("Invalid Hub storage redirect.");
        const std::wstring host(url.lpszHostName, url.dwHostNameLength);
        if (!maya_broker::IsTrustedHfStorageOrigin(true, url.nPort, host))
            throw std::runtime_error("Hub redirect left trusted storage hosts.");
        std::wstring path(url.lpszUrlPath, url.dwUrlPathLength);
        if (url.dwExtraInfoLength) path.append(url.lpszExtraInfo, url.dwExtraInfoLength);
        response = Request(host, path, L"GET", maya_broker::IsHfTokenOriginHost(host) ? token : std::wstring(),
                           {}, nullptr, limit, active, cancelled);
        currentHost = host;
    }
    if (response.status < 200 || response.status >= 300) throw std::runtime_error("Too many Hub redirects.");
    return response.body;
}

// Stream a basic Git LFS upload from a locked workspace file. The Hub supplies
// the signed storage URL; the HF token is never sent to that storage URL.
struct StorageUrl { std::wstring host, path; };
inline StorageUrl ParseStorageUrl(const std::string &text, bool hubOnly)
{
    const auto url = Wide(text);
    URL_COMPONENTS u{}; u.dwStructSize = sizeof(u);
    u.dwSchemeLength = u.dwHostNameLength = u.dwUrlPathLength = u.dwExtraInfoLength =
        u.dwUserNameLength = u.dwPasswordLength = static_cast<DWORD>(-1);
    if (text.size() > 16384 || text.find_first_of("\r\n\0", 0, 3) != std::string::npos ||
        !WinHttpCrackUrl(url.c_str(), 0, 0, &u) || u.nScheme != INTERNET_SCHEME_HTTPS ||
        u.nPort != INTERNET_DEFAULT_HTTPS_PORT || u.dwUserNameLength || u.dwPasswordLength)
        throw std::runtime_error("Invalid Hub upload URL.");
    std::wstring host(u.lpszHostName, u.dwHostNameLength);
    const auto suffix = [&](const std::wstring &end) {
        return host.size() > end.size() && CompareStringOrdinal(host.data() + host.size() - end.size(),
            static_cast<int>(end.size()), end.data(), static_cast<int>(end.size()), TRUE) == CSTR_EQUAL;
    };
    const bool hub = maya_broker::IsHfTokenOriginHost(host);
    if (!hub && (hubOnly || !(maya_broker::IsTrustedHfStorageOrigin(true, 443, host) ||
        suffix(L".amazonaws.com") || suffix(L".blob.core.windows.net") || suffix(L".r2.cloudflarestorage.com"))))
        throw std::runtime_error("Hub supplied an unsupported upload host.");
    std::wstring path(u.lpszUrlPath, u.dwUrlPathLength);
    if (u.dwExtraInfoLength) path.append(u.lpszExtraInfo, u.dwExtraInfoLength);
    if (path.empty() || path.front() != L'/' || path.find(L'#') != std::wstring::npos)
        throw std::runtime_error("Invalid Hub upload path.");
    return {host, path};
}
inline uint64_t DownloadFile(const Json &args, const std::string &workspace, const std::wstring &token,
                             std::atomic<HINTERNET> &active, const std::atomic_bool &cancelled)
{
    constexpr uint64_t limit = 100ULL * 1024 * 1024 * 1024;
    const auto target = NewWorkspaceTarget(workspace, args.at("destination").get<std::string>());
    MayaAgentWebHandle session(WinHttpOpen(L"Maya Win-Manager/0.0.10", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
        WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0));
    if (!session.Get() || !WinHttpSetTimeouts(session.Get(), 5000, 5000, 30000, 120000))
        throw std::runtime_error("Could not initialize Hub download.");
    StorageUrl url{L"huggingface.co", HubPath(args)};
    bool sendToken = true;
    for (int hop = 0; hop < 6; ++hop) {
        if (cancelled.load()) throw std::runtime_error("Hub download cancelled.");
        MayaAgentWebHandle connection(WinHttpConnect(session.Get(), url.host.c_str(), 443, 0));
        if (!connection.Get()) throw std::runtime_error("Could not connect to Hub download.");
        auto raw = WinHttpOpenRequest(connection.Get(), L"GET", url.path.c_str(), nullptr, WINHTTP_NO_REFERER,
            WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE | WINHTTP_FLAG_ESCAPE_DISABLE | WINHTTP_FLAG_ESCAPE_DISABLE_QUERY);
        if (!raw) throw std::runtime_error("Could not open Hub download.");
        MayaAgentWebRequest request(raw, active);
        DWORD noRedirect = WINHTTP_DISABLE_REDIRECTS;
        if (!WinHttpSetOption(request.Get(), WINHTTP_OPTION_DISABLE_FEATURE, &noRedirect, sizeof(noRedirect)))
            throw std::runtime_error("Could not disable download redirects.");
        std::wstring headers;
        if (sendToken && !token.empty()) headers = L"Authorization: Bearer " + token + L"\r\n";
        const BOOL sent = WinHttpSendRequest(request.Get(), headers.empty() ? WINHTTP_NO_ADDITIONAL_HEADERS : headers.c_str(),
            static_cast<DWORD>(headers.size()), WINHTTP_NO_REQUEST_DATA, 0, 0, 0);
        if (!headers.empty()) SecureZeroMemory(headers.data(), headers.size() * sizeof(wchar_t));
        if (!sent || !WinHttpReceiveResponse(request.Get(), nullptr))
            throw std::runtime_error("Hub download failed or was cancelled.");
        DWORD status = 0, size = sizeof(status);
        if (!WinHttpQueryHeaders(request.Get(), WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
            WINHTTP_HEADER_NAME_BY_INDEX, &status, &size, WINHTTP_NO_HEADER_INDEX))
            throw std::runtime_error("Hub download returned no status.");
        if (status >= 300 && status < 400) {
            auto next = ParseStorageUrl(AbsoluteHubLocation(Header(request.Get(), L"Location"), url.host), false);
            if (!maya_broker::IsTrustedHfStorageOrigin(true, 443, next.host))
                throw std::runtime_error("Hub download redirected outside trusted HF storage.");
            sendToken = sendToken && maya_broker::IsHfTokenOriginHost(next.host);
            url = std::move(next);
            continue;
        }
        if (status != 200) throw std::runtime_error("Hub download returned HTTP " + std::to_string(status) + ".");
        const auto lengthText = Header(request.Get(), L"Content-Length");
        uint64_t expected = 0;
        if (!lengthText.empty()) {
            if (lengthText.size() > 15 || lengthText.find_first_not_of("0123456789") != std::string::npos)
                throw std::runtime_error("Invalid Hub download length.");
            expected = std::stoull(lengthText);
            if (expected > limit) throw std::runtime_error("Hub download exceeds 100 GiB.");
        }
        ULARGE_INTEGER available{};
        if (!GetDiskFreeSpaceExW(target.parent_path().c_str(), &available, nullptr, nullptr) ||
            (expected && available.QuadPart < expected))
            throw std::runtime_error("Insufficient or unknown free disk space for Hub download.");
        HANDLE file = CreateFileW(target.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
                                  FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
        if (file == INVALID_HANDLE_VALUE) throw std::runtime_error("Destination exists or cannot be created.");
        struct CloseFile { HANDLE h; ~CloseFile() { CloseHandle(h); } } close{file};
        std::vector<char> buffer(1024 * 1024);
        uint64_t received = 0;
        for (;;) {
            DWORD count = 0, written = 0;
            if (cancelled.load() || !WinHttpReadData(request.Get(), buffer.data(), static_cast<DWORD>(buffer.size()), &count))
                throw std::runtime_error("Hub download failed or was cancelled. The partial file was preserved.");
            if (!count) break;
            if (received + count > limit || (expected && received + count > expected) ||
                !WriteFile(file, buffer.data(), count, &written, nullptr) || written != count)
                throw std::runtime_error("Hub download exceeded its limit or could not be written. The partial file was preserved.");
            received += count;
        }
        if ((expected && received != expected) || !FlushFileBuffers(file))
            throw std::runtime_error("Hub download was incomplete. The partial file was preserved.");
        return received;
    }
    throw std::runtime_error("Too many Hub download redirects.");
}
struct UploadFile
{
    HANDLE handle = INVALID_HANDLE_VALUE;
    uint64_t size = 0;
    ~UploadFile() { if (handle != INVALID_HANDLE_VALUE) CloseHandle(handle); }
    UploadFile(const UploadFile &) = delete;
    UploadFile &operator=(const UploadFile &) = delete;
    explicit UploadFile(const std::filesystem::path &path)
    {
        handle = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                             FILE_FLAG_SEQUENTIAL_SCAN | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
        BY_HANDLE_FILE_INFORMATION info{}; LARGE_INTEGER length{};
        if (handle == INVALID_HANDLE_VALUE || !GetFileInformationByHandle(handle, &info) ||
            (info.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) ||
            info.nNumberOfLinks != 1 || !GetFileSizeEx(handle, &length) || length.QuadPart <= 0 ||
            length.QuadPart > 5LL * 1024 * 1024 * 1024) {
            if (handle != INVALID_HANDLE_VALUE) CloseHandle(handle);
            handle = INVALID_HANDLE_VALUE;
            throw std::runtime_error("Choose a regular, unlinked workspace file up to 5 GiB.");
        }
        size = static_cast<uint64_t>(length.QuadPart);
    }
    void Rewind()
    {
        LARGE_INTEGER zero{};
        if (!SetFilePointerEx(handle, zero, nullptr, FILE_BEGIN)) throw std::runtime_error("Could not rewind upload file.");
    }
    std::string Sha256(const std::atomic_bool &cancelled)
    {
        BCRYPT_ALG_HANDLE alg = nullptr; BCRYPT_HASH_HANDLE hash = nullptr;
        struct Close { BCRYPT_ALG_HANDLE &a; BCRYPT_HASH_HANDLE &h;
            ~Close() { if (h) BCryptDestroyHash(h); if (a) BCryptCloseAlgorithmProvider(a, 0); } } close{alg, hash};
        if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) != 0)
            throw std::runtime_error("Could not initialize SHA-256.");
        if (BCryptCreateHash(alg, &hash, nullptr, 0, nullptr, 0, 0) != 0)
            throw std::runtime_error("Could not create SHA-256 hash.");
        UCHAR buffer[65536], digest[32];
        for (;;) {
            DWORD count = 0;
            if (cancelled.load() || !ReadFile(handle, buffer, sizeof(buffer), &count, nullptr))
                throw std::runtime_error("Upload hashing failed or was cancelled.");
            if (!count) break;
            if (BCryptHashData(hash, buffer, count, 0) != 0) throw std::runtime_error("Could not hash upload.");
        }
        if (BCryptFinishHash(hash, digest, sizeof(digest), 0) != 0) throw std::runtime_error("Could not finish upload hash.");
        BCryptDestroyHash(hash); hash = nullptr;
        std::ostringstream result; result << std::hex << std::setfill('0');
        for (auto byte : digest) result << std::setw(2) << static_cast<unsigned>(byte);
        Rewind(); return result.str();
    }
};
inline void PutStorageFile(const StorageUrl &url, UploadFile &file, std::atomic<HINTERNET> &active,
                           const std::atomic_bool &cancelled)
{
    MayaAgentWebHandle session(WinHttpOpen(L"Maya Win-Manager/0.0.10", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
        WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0));
    if (!session.Get() || !WinHttpSetTimeouts(session.Get(), 5000, 5000, 30000, 120000))
        throw std::runtime_error("Could not initialize storage upload.");
    MayaAgentWebHandle connection(WinHttpConnect(session.Get(), url.host.c_str(), 443, 0));
    if (!connection.Get()) throw std::runtime_error("Could not connect to upload storage.");
    auto raw = WinHttpOpenRequest(connection.Get(), L"PUT", url.path.c_str(), nullptr, WINHTTP_NO_REFERER,
        WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE | WINHTTP_FLAG_ESCAPE_DISABLE | WINHTTP_FLAG_ESCAPE_DISABLE_QUERY);
    if (!raw) throw std::runtime_error("Could not open storage upload.");
    MayaAgentWebRequest request(raw, active);
    DWORD noRedirect = WINHTTP_DISABLE_REDIRECTS;
    if (!WinHttpSetOption(request.Get(), WINHTTP_OPTION_DISABLE_FEATURE, &noRedirect, sizeof(noRedirect)))
        throw std::runtime_error("Could not disable upload redirects.");
    const bool large = file.size > MAXDWORD;
    const auto length = large ? L"Content-Length: " + std::to_wstring(file.size) + L"\r\n" : std::wstring();
    if (cancelled.load() || !WinHttpSendRequest(request.Get(), length.empty() ? WINHTTP_NO_ADDITIONAL_HEADERS : length.c_str(),
        static_cast<DWORD>(length.size()), WINHTTP_NO_REQUEST_DATA, 0,
        large ? WINHTTP_IGNORE_REQUEST_TOTAL_LENGTH : static_cast<DWORD>(file.size), 0))
        throw std::runtime_error("Could not start storage upload.");
    std::vector<char> buffer(1024 * 1024); uint64_t sent = 0;
    while (sent < file.size) {
        DWORD count = 0, written = 0;
        if (cancelled.load() || !ReadFile(file.handle, buffer.data(), static_cast<DWORD>(buffer.size()), &count, nullptr) || !count ||
            !WinHttpWriteData(request.Get(), buffer.data(), count, &written) || written != count)
            throw std::runtime_error("Storage upload failed or was cancelled.");
        sent += count;
    }
    if (!WinHttpReceiveResponse(request.Get(), nullptr)) throw std::runtime_error("Storage upload response failed.");
    DWORD status = 0, bytes = sizeof(status);
    if (!WinHttpQueryHeaders(request.Get(), WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
        WINHTTP_HEADER_NAME_BY_INDEX, &status, &bytes, WINHTTP_NO_HEADER_INDEX) || status < 200 || status >= 300)
        throw std::runtime_error("Storage rejected upload (HTTP " + std::to_string(status) + ").");
}
inline std::string UploadLarge(const Json &args, const std::string &workspace, const std::wstring &token,
                               std::atomic<HINTERNET> &active, const std::atomic_bool &cancelled)
{
    const auto root = maya_agent_workspace::CanonicalWorkspaceRoot(workspace);
    const auto path = maya_agent_workspace::ResolveWorkspacePath(root, args.at("source").get<std::string>(), false);
    UploadFile file(path);
    const auto oid = file.Sha256(cancelled);
    const auto repo = args.at("repository").get<std::string>(), type = args.at("repo_type").get<std::string>();
    const auto prefix = type == "dataset" ? "datasets/" : type == "space" ? "spaces/" : "";
    const auto batchPath = Wide("/" + std::string(prefix) + repo + ".git/info/lfs/objects/batch");
    const Json object{{"oid", oid}, {"size", file.size}};
    const Json batch{{"operation", "upload"}, {"transfers", Json::array({"basic"})}, {"hash_algo", "sha256"},
                     {"ref", {{"name", "main"}}}, {"objects", Json::array({object})}};
    const auto response = Request(L"huggingface.co", batchPath, L"POST", token, batch.dump(),
                                  L"application/vnd.git-lfs+json", 1024 * 1024, active, cancelled);
    const auto result = Json::parse(response.body, nullptr, false);
    if (response.status < 200 || response.status >= 300 || !result.is_object() || !result.contains("objects") ||
        !result["objects"].is_array() || result["objects"].size() != 1)
        throw std::runtime_error("Invalid Hub LFS batch response.");
    const auto &entry = result["objects"][0];
    if (!entry.is_object() || entry.value("oid", std::string()) != oid || entry.value("size", uint64_t(0)) != file.size ||
        entry.contains("error")) throw std::runtime_error("Hub rejected the LFS object.");
    if (entry.contains("actions") && !entry["actions"].is_null()) {
        const auto &actions = entry["actions"];
        if (!actions.is_object() || !actions.contains("upload") || !actions["upload"].is_object() ||
            !actions["upload"].contains("href") || !actions["upload"]["href"].is_string())
            throw std::runtime_error("Invalid Hub LFS upload action.");
        if (actions["upload"].contains("header") && !actions["upload"]["header"].empty())
            throw std::runtime_error("This Hub upload requires an unsupported transfer method.");
        PutStorageFile(ParseStorageUrl(actions["upload"]["href"].get<std::string>(), false), file, active, cancelled);
        if (actions.contains("verify") && !actions["verify"].is_null()) {
            const auto &verify = actions["verify"];
            if (!verify.is_object() || !verify.contains("href") || !verify["href"].is_string())
                throw std::runtime_error("Invalid Hub verification action.");
            const auto url = ParseStorageUrl(verify["href"].get<std::string>(), true);
            (void)Request(url.host, url.path, L"POST", token, object.dump(), L"application/vnd.git-lfs+json", 1024 * 1024, active, cancelled);
        }
    }
    const auto header = Json{{"key", "header"}, {"value", {{"summary", args.at("message")}}}}.dump();
    const auto item = Json{{"key", "lfsFile"}, {"value", {{"path", args.at("path")}, {"algo", "sha256"},
                                                         {"oid", oid}, {"size", file.size}}}}.dump();
    const auto commitPath = Wide("/api/" + RepoPlural(type) + "/" + repo + "/commit/main");
    const auto commit = Request(L"huggingface.co", commitPath, L"POST", token, header + "\n" + item + "\n",
                                L"application/x-ndjson", 1024 * 1024, active, cancelled);
    if (commit.status < 200 || commit.status >= 300) throw std::runtime_error("Unexpected Hub commit redirect.");
    return "LFS upload committed: " + commit.body.substr(0, 8000);
}

inline Result Execute(const std::string &name, const Json &args, const std::string &workspace,
                      std::atomic<HINTERNET> &active, const std::atomic_bool &cancelled)
{
    ValidateArguments(name, args);
    if (name == "huggingface_accounts") {
        Json accounts = Json::array();
        for (const auto &a : maya_broker::HfAccountStore().List())
            if (a.id != maya_broker::HfPublicAccountId) accounts.push_back({{"alias", Utf8(a.id)}, {"label", Utf8(a.label)}});
        return {accounts.dump()};
    }
    maya_broker::SecretText secret;
    if (args.contains("account")) secret = maya_broker::HfAccountStore().Read(Wide(args.at("account").get<std::string>()));
    const auto &token = secret.Get();
    const auto requestJson = [&](const wchar_t *host, const std::wstring &path, const wchar_t *method,
                                 const Json &body, size_t limit = 2 * 1024 * 1024) {
        const auto response = Request(host, path, method, token, body.is_null() ? "" : body.dump(),
                                      body.is_null() ? nullptr : L"application/json", limit, active, cancelled);
        if (response.status < 200 || response.status >= 300) throw std::runtime_error("Unexpected Hub redirect.");
        const auto parsed = Json::parse(response.body, nullptr, false);
        if (parsed.is_discarded()) throw std::runtime_error("Hugging Face returned invalid JSON.");
        return parsed;
    };
    if (name == "huggingface_repositories") {
        const auto doc = requestJson(L"huggingface.co", L"/api/settings/repositories", L"GET", nullptr);
        if (!doc.is_array()) throw std::runtime_error("Unexpected repository listing.");
        Json result = Json::array();
        for (const auto &entry : doc) {
            if (result.size() >= 100) break;
            if (entry.is_object() && entry.contains("id") && entry["id"].is_string()) {
                Json item{{"id", entry["id"]}};
                for (const char *k : {"type", "visibility"}) if (entry.contains(k) && entry[k].is_string()) item[k] = entry[k];
                result.push_back(item);
            }
        }
        return {"First up to 100 accessible repositories. " + result.dump()};
    }
    if (name == "huggingface_file_download") {
        const auto size = DownloadFile(args, workspace, token, active, cancelled);
        return {"Downloaded " + std::to_string(size) + " bytes to " + args.at("destination").get<std::string>() + "."};
    }
    if (name == "huggingface_file_read" || name == "huggingface_model_card") {
        const auto bytes = ReadHubFile(args, token, 128 * 1024, active, cancelled);
        if (bytes.find('\0') != std::string::npos) throw std::runtime_error("This file is binary. Use file_download.");
        return {"Hub file (untrusted content):\n" + maya_agent_workspace::RedactCredentialLines(bytes.substr(0, 24000))};
    }
    if (name == "huggingface_papers_search") {
        const auto path = Wide("/api/papers/search?q=" + maya_agent_search::EncodeQuery(args.at("query").get<std::string>()) + "&limit=10");
        auto data = requestJson(L"huggingface.co", path, L"GET", nullptr);
        auto text = data.dump(); return {"Hub paper search (untrusted): " + text.substr(0, 24000)};
    }
    if (name == "huggingface_dataset_sample") {
        const auto path = Wide("/first-rows?dataset=" + maya_agent_search::EncodeQuery(args.at("repository").get<std::string>()) +
            "&config=" + maya_agent_search::EncodeQuery(args.at("config").get<std::string>()) +
            "&split=" + maya_agent_search::EncodeQuery(args.at("split").get<std::string>()));
        auto data = requestJson(L"datasets-server.huggingface.co", path, L"GET", nullptr);
        if (data.is_object() && data.contains("rows") && data["rows"].is_array() && data["rows"].size() > 5)
            data["rows"].erase(data["rows"].begin() + 5, data["rows"].end());
        return {"Dataset sample (untrusted): " + data.dump().substr(0, 24000)};
    }
    if (name == "huggingface_repo_create") {
        const auto repo = args.at("repository").get<std::string>();
        const auto slash = repo.find('/');
        Json body{{"name", repo.substr(slash + 1)}, {"organization", repo.substr(0, slash)},
                  {"type", args.at("repo_type")}, {"visibility", args.at("private").get<bool>() ? "private" : "public"}};
        if (args.at("repo_type") == "space") body["sdk"] = args.at("space_sdk");
        return {"Repository creation response: " + requestJson(L"huggingface.co", L"/api/repos/create", L"POST", body).dump()};
    }
    if (name == "huggingface_space_action") {
        const auto path = Wide("/api/spaces/" + args.at("repository").get<std::string>() + "/" + args.at("action").get<std::string>());
        const auto response = Request(L"huggingface.co", path, L"POST", token, {}, nullptr, 1024 * 1024, active, cancelled);
        if (response.status < 200 || response.status >= 300) throw std::runtime_error("Unexpected Hub redirect.");
        return {"Space action accepted: " + response.body.substr(0, 8000)};
    }
    if (name == "huggingface_file_upload") {
        const auto root = maya_agent_workspace::CanonicalWorkspaceRoot(workspace);
        const auto source = maya_agent_workspace::ResolveWorkspacePath(root, args.at("source").get<std::string>(), false);
        std::error_code ec;
        const auto size = std::filesystem::file_size(source, ec);
        if (ec) throw std::runtime_error("Could not read upload file size.");
        if (size > MaxUploadBytes) return {UploadLarge(args, workspace, token, active, cancelled)};
        const auto bytes = ReadWorkspace(workspace, args.at("source").get<std::string>(), MaxUploadBytes);
        const auto header = Json{{"key", "header"}, {"value", {{"summary", args.at("message")}}}}.dump();
        const auto file = Json{{"key", "file"}, {"value", {{"path", args.at("path")},
            {"encoding", "base64"}, {"content", Base64(bytes)}}}}.dump();
        const auto path = Wide("/api/" + RepoPlural(args.at("repo_type").get<std::string>()) + "/" +
                               args.at("repository").get<std::string>() + "/commit/main");
        const auto response = Request(L"huggingface.co", path, L"POST", token, header + "\n" + file + "\n",
                                      L"application/x-ndjson", 1024 * 1024, active, cancelled);
        if (response.status < 200 || response.status >= 300) throw std::runtime_error("Unexpected Hub redirect.");
        return {"Upload response: " + response.body.substr(0, 8000)};
    }
    if (name == "huggingface_inference") {
        const auto task = args.at("task").get<std::string>(), model = args.at("model").get<std::string>();
        const auto input = args.at("input").get<std::string>();
        if (task == "image") {
            const auto response = Request(L"router.huggingface.co", Wide("/hf-inference/models/" + model), L"POST", token,
                Json{{"inputs", input}}.dump(), L"application/json", 12 * 1024 * 1024, active, cancelled);
            const auto extension = maya_agent_images::ImageExtension(response.body);
            if (extension.empty() || response.status < 200 || response.status >= 300)
                throw std::runtime_error("Provider did not return a supported image. This task uses hf-inference.");
            return {"Generated image using Hugging Face hf-inference.", response.body, extension};
        }
        if (task == "transcribe") {
            const auto ext = maya_agent_workspace::LowerAscii(std::filesystem::path(Wide(input)).extension().string());
            if (ext != ".wav" && ext != ".mp3" && ext != ".m4a" && ext != ".ogg" && ext != ".flac")
                throw std::runtime_error("Use a WAV, MP3, M4A, OGG or FLAC audio file.");
            const auto audio = ReadWorkspace(workspace, input, 8 * 1024 * 1024);
            const std::string boundary = "MayaWinManagerAudioBoundary7f68e9";
            if (audio.find(boundary) != std::string::npos) throw std::runtime_error("Invalid audio payload.");
            const auto body = "--" + boundary + "\r\nContent-Disposition: form-data; name=\"model\"\r\n\r\n" + model +
                "\r\n--" + boundary + "\r\nContent-Disposition: form-data; name=\"file\"; filename=\"audio" + ext +
                "\"\r\nContent-Type: application/octet-stream\r\n\r\n" + audio + "\r\n--" + boundary + "--\r\n";
            const auto response = Request(L"router.huggingface.co", L"/v1/audio/transcriptions", L"POST", token, body,
                Wide("multipart/form-data; boundary=" + boundary).c_str(), 2 * 1024 * 1024, active, cancelled);
            if (response.status < 200 || response.status >= 300) throw std::runtime_error("Unexpected inference redirect.");
            return {"Transcription: " + response.body.substr(0, 24000)};
        }
        const bool chat = task == "chat";
        Json body{{"model", model}};
        if (chat) body["messages"] = Json::array({Json{{"role", "user"}, {"content", input}}});
        else body["input"] = input;
        const auto doc = requestJson(L"router.huggingface.co", chat ? L"/v1/chat/completions" : L"/v1/embeddings",
                                     L"POST", body);
        if (!chat && doc.is_object() && doc.contains("data") && doc["data"].is_array() && !doc["data"].empty()) {
            const auto &item = doc["data"][0];
            if (item.is_object() && item.contains("embedding") && item["embedding"].is_array()) {
                const auto &vector = item["embedding"];
                Json sample = Json::array();
                for (size_t i = 0; i < std::min<size_t>(16, vector.size()); ++i) sample.push_back(vector[i]);
                return {"Embedding dimensions: " + std::to_string(vector.size()) + "; first values: " + sample.dump()};
            }
        }
        return {"Inference response: " + doc.dump().substr(0, 24000)};
    }
    throw std::runtime_error("Unknown Hugging Face tool.");
}
} // namespace maya_agent_huggingface
