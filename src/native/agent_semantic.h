#pragma once

#include "maya_agent_huggingface.h"
#include "maya_agent_local.h"
#include <cmath>
#include <numeric>

namespace maya_agent_semantic
{
inline std::vector<double> Vector(const Json &reply)
{
    if (!reply.is_object() || !reply.contains("data") || !reply["data"].is_array() ||
        reply["data"].empty() || !reply["data"][0].contains("embedding") ||
        !reply["data"][0]["embedding"].is_array())
        throw std::runtime_error("The embedding provider returned an invalid response.");
    const auto &values = reply["data"][0]["embedding"];
    if (values.empty() || values.size() > 8192) throw std::runtime_error("Unsupported embedding size.");
    std::vector<double> result;
    for (const auto &v : values) {
        if (!v.is_number() || !std::isfinite(v.get<double>())) throw std::runtime_error("Invalid embedding value.");
        result.push_back(v.get<double>());
    }
    return result;
}

inline double Similarity(const std::vector<double> &a, const std::vector<double> &b)
{
    if (a.empty() || a.size() != b.size()) throw std::runtime_error("Embedding dimensions changed. Rebuild the index.");
    double dot = 0, aa = 0, bb = 0;
    for (size_t i = 0; i < a.size(); ++i) { dot += a[i]*b[i]; aa += a[i]*a[i]; bb += b[i]*b[i]; }
    if (!aa || !bb || !std::isfinite(dot) || !std::isfinite(aa) || !std::isfinite(bb))
        throw std::runtime_error("Invalid embedding magnitude.");
    return dot / (std::sqrt(aa) * std::sqrt(bb));
}

inline std::string Key(const std::string &identity)
{
    BYTE digest[32]; DWORD length = sizeof(digest);
    if (!CryptHashCertificate2(L"SHA256", 0, nullptr, reinterpret_cast<const BYTE *>(identity.data()),
                               static_cast<DWORD>(identity.size()), digest, &length))
        throw std::runtime_error("Could not identify the semantic index.");
    static const char hex[] = "0123456789abcdef";
    std::string key;
    for (auto v : digest) { key += hex[v >> 4]; key += hex[v & 15]; }
    return key;
}

inline void SaveIndex(const std::string &key, const Json &doc, const std::filesystem::path &directory)
{
    auto plain = doc.dump();
    if (plain.size() > 8 * 1024 * 1024) throw std::runtime_error("Semantic index is too large.");
    DATA_BLOB input{static_cast<DWORD>(plain.size()), reinterpret_cast<BYTE *>(plain.data())}, encrypted{};
    const BOOL ok = CryptProtectData(&input, L"Maya workspace semantic index", nullptr, nullptr, nullptr,
                                     CRYPTPROTECT_UI_FORBIDDEN, &encrypted);
    SecureZeroMemory(plain.data(), plain.size());
    if (!ok) throw std::runtime_error("Could not encrypt the semantic index.");
    struct Release { DATA_BLOB &b; ~Release() { LocalFree(b.pbData); } } release{encrypted};
    GUID id{}; wchar_t guid[40]{};
    if (FAILED(CoCreateGuid(&id)) || !StringFromGUID2(id, guid, 40)) throw std::runtime_error("Could not identify the index.");
    const auto file = directory / (Wide("semantic-" + key + "-") + guid + L".dat");
    HANDLE h = CreateFileW(file.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) throw std::runtime_error("Could not create the semantic index.");
    DWORD written = 0;
    const bool saved = WriteFile(h, encrypted.pbData, encrypted.cbData, &written, nullptr) &&
                       written == encrypted.cbData && FlushFileBuffers(h);
    CloseHandle(h);
    if (!saved) throw std::runtime_error("Could not save the semantic index.");
}

inline Json LoadIndex(const std::string &key, const std::filesystem::path &directory)
{
    const auto prefix = Wide("semantic-" + key + "-");
    std::filesystem::path newest;
    std::filesystem::file_time_type time{};
    for (const auto &entry : std::filesystem::directory_iterator(directory)) {
        const auto name = entry.path().filename().wstring();
        const DWORD attr = GetFileAttributesW(entry.path().c_str());
        if (name.rfind(prefix, 0) != 0 || entry.path().extension() != L".dat" ||
            attr == INVALID_FILE_ATTRIBUTES || (attr & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT))) continue;
        const auto stamp = entry.last_write_time();
        if (newest.empty() || stamp > time) { newest = entry.path(); time = stamp; }
    }
    if (newest.empty()) throw std::runtime_error("Build a semantic index for this workspace and model first.");
    std::error_code ec;
    const auto size = std::filesystem::file_size(newest, ec);
    if (ec || size > 9 * 1024 * 1024 || std::filesystem::hard_link_count(newest, ec) != 1 || ec)
        throw std::runtime_error("Invalid semantic index.");
    std::ifstream input(newest, std::ios::binary);
    std::string bytes(static_cast<size_t>(size), '\0');
    if (!input || !input.read(bytes.data(), static_cast<std::streamsize>(size))) throw std::runtime_error("Could not read the index.");
    DATA_BLOB source{static_cast<DWORD>(size), reinterpret_cast<BYTE *>(bytes.data())}, plain{};
    if (!CryptUnprotectData(&source, nullptr, nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &plain))
        throw std::runtime_error("Could not decrypt the semantic index.");
    std::string decoded(reinterpret_cast<char *>(plain.pbData), plain.cbData);
    SecureZeroMemory(plain.pbData, plain.cbData); LocalFree(plain.pbData);
    auto result = Json::parse(decoded, nullptr, false); SecureZeroMemory(decoded.data(), decoded.size());
    if (!result.is_array() || result.size() > 20) throw std::runtime_error("Invalid semantic index format.");
    return result;
}

inline std::string Execute(const Json &args, const std::string &workspace, std::atomic<HINTERNET> &active,
                           const std::atomic_bool &cancelled)
{
    const auto root = maya_agent_workspace::CanonicalWorkspaceRoot(workspace);
    const auto account = args.at("account").get<std::string>(), model = args.at("model").get<std::string>();
    if (!maya_broker::IsValidHfAccountAlias(Wide(account)) || !maya_agent_huggingface::RepositoryId(model))
        throw std::runtime_error("Use a saved Hugging Face account and an owner/model ID.");
    auto secret = maya_broker::HfAccountStore().Read(Wide(account));
    const auto embed = [&](const std::string &text) {
        const auto response = maya_agent_huggingface::Request(L"router.huggingface.co", L"/v1/embeddings", L"POST",
            secret.Get(), Json{{"model", model}, {"input", text}}.dump(), L"application/json", 2 * 1024 * 1024, active, cancelled);
        if (response.status < 200 || response.status >= 300) throw std::runtime_error("Embedding request failed.");
        return Vector(Json::parse(response.body));
    };
    const auto key = Key(Json::array({Utf8(root.wstring()), account, model}).dump());
    if (args.at("action") == "index") {
        Json index = Json::array();
        for (const auto &item : args.at("paths")) {
            const auto path = item.get<std::string>();
            auto text = maya_agent_workspace::ReadTextFile(root, path);
            if (text.size() > 8192) text.resize(8192);
            // Validate UTF-8 before transmitting or serializing.
            if (Json(text).dump(-1, ' ', false, Json::error_handler_t::replace).size() > 10000)
                throw std::runtime_error("Workspace text is too large.");
            const auto safe = Json::parse(Json(text).dump(-1, ' ', false, Json::error_handler_t::replace)).get<std::string>();
            index.push_back({{"path", path}, {"text", safe}, {"vector", embed(safe)}});
        }
        SaveIndex(key, index, maya_agent_local::DataDirectory());
        return "Encrypted semantic index saved for " + std::to_string(index.size()) + " selected files.";
    }
    const auto query = embed(args.at("query").get<std::string>());
    const auto index = LoadIndex(key, maya_agent_local::DataDirectory());
    struct Match { double score; std::string path, text; };
    std::vector<Match> matches;
    for (const auto &entry : index) {
        const auto v = entry.at("vector").get<std::vector<double>>();
        matches.push_back({Similarity(query, v), entry.at("path").get<std::string>(), entry.at("text").get<std::string>()});
    }
    std::sort(matches.begin(), matches.end(), [](const auto &a, const auto &b) { return a.score > b.score; });
    std::string result = "Semantic matches (indexed text may be stale):\n";
    for (size_t i = 0; i < (std::min)(matches.size(), size_t(5)); ++i)
        result += matches[i].path + " (" + std::to_string(matches[i].score) + ")\n" + matches[i].text.substr(0, 1000) + "\n";
    return result;
}
} // namespace maya_agent_semantic
