#pragma once

#include "hf_catalog.h"
#include <wincrypt.h>
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace maya_broker {

struct HfUrl {
    std::wstring host;
    std::wstring path;
};

struct HfDownloadResponse {
    HubHandle session;
    HubHandle connection;
    HubHandle request;
    DWORD status = 0;

    HfDownloadResponse(HubHandle s, HubHandle c, HubHandle r, DWORD code)
        : session(std::move(s)), connection(std::move(c)), request(std::move(r)), status(code) {}
    HfDownloadResponse(const HfDownloadResponse&) = delete;
    HfDownloadResponse& operator=(const HfDownloadResponse&) = delete;
};

class HfDownloader {
public:
    Json DownloadSelectedFile(const std::filesystem::path& managerRoot, const std::wstring& accountId,
                              const std::string& repository, const std::string& revision,
                              const std::string& repositoryPath, const std::string& category) const {
        static const std::vector<std::string> supportedCategories{
            "checkpoints", "diffusion_models", "text_encoders", "vae", "vae_approx", "loras",
            "controlnet", "ipadapter", "clip_vision", "motion_modules", "photomaker", "tokenizers", "pulid"};
        if (std::find(supportedCategories.begin(), supportedCategories.end(), category) == supportedCategories.end())
            throw std::runtime_error("Choose a supported model-file category before downloading.");
        const auto listing = HfCatalogClient().ListTree(accountId, repository, revision);
        const auto commit = listing.value("revision_commit", std::string());
        if (!ValidCommit(commit))
            throw std::runtime_error("Hugging Face did not return a pinned commit ID; this download was not started.");
        if (!listing.contains("files") || !listing["files"].is_array())
            throw std::runtime_error("Hugging Face returned no usable file catalog.");
        const Json* selected = nullptr;
        for (const auto& file : listing["files"])
            if (file.is_object() && file.value("path", std::string()) == repositoryPath) { selected = &file; break; }
        if (!selected) throw std::runtime_error("The selected path is not in the pinned Hugging Face catalog.");
        if (!selected->contains("size_bytes") || !(*selected)["size_bytes"].is_number_integer() ||
            !selected->contains("sha256") || !(*selected)["sha256"].is_string())
            throw std::runtime_error("The selected Hub file has no verifiable size and SHA-256 metadata.");
        const auto size = (*selected)["size_bytes"].get<uint64_t>();
        const auto sha256 = (*selected)["sha256"].get<std::string>();
        ValidateFileSelection(repository, commit, repositoryPath, size, sha256);

        auto relative = std::filesystem::path(Wide(category)) / RepositoryDirectory(repository);
        relative /= L"rev-" + Wide(commit.substr(0, 16));
        relative /= SafeRepositoryPath(repositoryPath);
        const auto assetRoot = managerRoot / L"Broker" / L"assets";
        const auto finalPath = assetRoot / relative;
        const auto partialPath = std::filesystem::path(finalPath.wstring() + L".partial");
        const auto statePath = std::filesystem::path(finalPath.wstring() + L".partial.json");
        const auto manifestPath = std::filesystem::path(finalPath.wstring() + L".download.json");

        EnsureDirectories(assetRoot, finalPath.parent_path());
        if (std::filesystem::exists(finalPath)) {
            if (IsReparsePoint(finalPath)) throw std::runtime_error("The selected asset path is a reparse point.");
            if (std::filesystem::file_size(finalPath) != size || HashFile(finalPath) != Lower(sha256))
                throw std::runtime_error("A different file already exists at the selected asset path; it was not overwritten.");
            return Json{{"status", "already_present"}, {"repository", repository}, {"category", category}, {"revision", commit},
                        {"path", Utf8(finalPath.wstring())}, {"size_bytes", size}, {"sha256", Lower(sha256)}};
        }
        if (std::filesystem::exists(manifestPath))
            throw std::runtime_error("A download manifest exists without its asset file; the path was left unchanged.");

        uint64_t offset = 0;
        const auto state = Json{{"schema", 1}, {"repository", repository}, {"category", category}, {"revision_commit", commit},
                                {"repository_path", repositoryPath}, {"size_bytes", size}, {"sha256", Lower(sha256)}};
        if (std::filesystem::exists(partialPath) || std::filesystem::exists(statePath)) {
            if (!std::filesystem::exists(statePath) || IsReparsePoint(statePath))
                throw std::runtime_error("An incomplete Hub download is missing its matching state file; it was preserved.");
            std::ifstream saved(statePath, std::ios::binary);
            const auto savedJson = Json::parse(saved, nullptr, false);
            if (savedJson != state) throw std::runtime_error("The partial file belongs to a different pinned Hub asset; it was preserved.");
            if (!std::filesystem::exists(partialPath)) CreateEmptyPartial(partialPath);
            if (IsReparsePoint(partialPath)) throw std::runtime_error("The partial Hub download is a reparse point.");
            offset = std::filesystem::file_size(partialPath);
            if (offset > size) throw std::runtime_error("The partial file is larger than the selected Hub asset.");
            if (offset == size) {
                if (HashFile(partialPath) != Lower(sha256)) throw std::runtime_error("The complete partial file failed SHA-256 verification; it was preserved.");
                Promote(partialPath, finalPath, statePath, manifestPath);
                return Json{{"status", "downloaded"}, {"repository", repository}, {"category", category}, {"revision", commit},
                            {"path", Utf8(finalPath.wstring())}, {"size_bytes", size}, {"sha256", Lower(sha256)}};
            }
        } else {
            WriteMetadataNew(statePath, state);
            CreateEmptyPartial(partialPath);
        }

        ULARGE_INTEGER freeBytes{};
        if (!GetDiskFreeSpaceExW(finalPath.parent_path().c_str(), &freeBytes, nullptr, nullptr) ||
            freeBytes.QuadPart < size - offset)
            throw std::runtime_error("There is not enough free space for this selected Hub file.");

        auto secret = HfAccountStore().Read(accountId);
        std::string resource = "/" + EncodeRepo(repository) + "/resolve/" + EncodeSegment(commit) + "/" + EncodePath(repositoryPath) + "?download=true";
        auto hubResponse = OpenGet(L"huggingface.co", Wide(resource), secret.Get(), offset);
        std::unique_ptr<HfDownloadResponse> response;
        std::wstring redirect;
        if (hubResponse->status >= 300 && hubResponse->status < 400) {
            redirect = QueryHeader(hubResponse->request, L"Location");
            if (redirect.empty()) throw std::runtime_error("Hugging Face returned a redirect without a download URL.");
        } else {
            response = std::move(hubResponse);
        }
        if (!redirect.empty()) {
            auto url = ParseTrustedRedirect(redirect);
            for (int redirects = 0; redirects < 5; ++redirects) {
                auto next = OpenGet(url.host, url.path, {}, offset);
                if (next->status >= 300 && next->status < 400) {
                    const auto location = QueryHeader(next->request, L"Location");
                    if (location.empty()) throw std::runtime_error("Hugging Face storage returned an invalid redirect.");
                    url = ParseTrustedRedirect(location);
                    continue;
                }
                response = std::move(next);
                break;
            }
        }
        if (!response) throw std::runtime_error("Hugging Face returned too many storage redirects.");
        if (response->status == 401 || response->status == 403)
            throw std::runtime_error("Hugging Face denied this file. Check the selected account token and repository access.");
        if (offset == 0 && response->status != 200 && response->status != 206)
            throw std::runtime_error("Hugging Face file download failed (HTTP " + std::to_string(response->status) + ").");
        if (offset > 0 && response->status != 206)
            throw std::runtime_error("The Hub server did not honor the byte-range resume; the partial file was preserved.");
        const auto contentRange = QueryHeader(response->request, L"Content-Range");
        if (response->status == 206 && !ContentRangeStartsAt(contentRange, offset))
            throw std::runtime_error("The Hub server returned a mismatched byte range; the partial file was preserved.");

        AppendResponse(response->request, partialPath, offset, size);
        if (std::filesystem::file_size(partialPath) != size)
            throw std::runtime_error("The Hub connection ended before the expected file size; the partial file is resumable.");
        if (HashFile(partialPath) != Lower(sha256))
            throw std::runtime_error("Downloaded file failed SHA-256 verification; the partial file was preserved.");
        Promote(partialPath, finalPath, statePath, manifestPath);
        return Json{{"status", "downloaded"}, {"repository", repository}, {"category", category}, {"revision", commit},
                    {"path", Utf8(finalPath.wstring())}, {"size_bytes", size}, {"sha256", Lower(sha256)}};
    }

private:
    static bool ValidCommit(const std::string& commit) noexcept {
        return (commit.size() == 40 || commit.size() == 64) &&
            std::all_of(commit.begin(), commit.end(), [](unsigned char c) { return std::isxdigit(c) != 0; });
    }

    static std::string Lower(std::string value) {
        std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return value;
    }

    static void ValidateFileSelection(const std::string& repository, const std::string& commit,
                                      const std::string& path, uint64_t size, const std::string& sha256) {
        if (repository.find('/') == std::string::npos || !ValidCommit(commit) ||
            path.empty() || path.size() > 2048 || size == 0 || size > 100ULL * 1024 * 1024 * 1024 ||
            sha256.size() != 64 || !std::all_of(sha256.begin(), sha256.end(), [](unsigned char c) { return std::isxdigit(c) != 0; }))
            throw std::runtime_error("The selected Hub file is missing a valid pinned path, size or SHA-256.");
    }

    static bool IsWindowsDeviceName(std::wstring value) {
        const auto dot = value.find('.');
        if (dot != std::wstring::npos) value.resize(dot);
        std::transform(value.begin(), value.end(), value.begin(), towupper);
        if (value == L"CON" || value == L"PRN" || value == L"AUX" || value == L"NUL") return true;
        return value.size() == 4 && (value.rfind(L"COM", 0) == 0 || value.rfind(L"LPT", 0) == 0) &&
               value[3] >= L'1' && value[3] <= L'9';
    }

    static std::filesystem::path SafeRepositoryPath(const std::string& value) {
        std::filesystem::path result;
        size_t start = 0;
        while (start <= value.size()) {
            const auto slash = value.find('/', start);
            const auto part = value.substr(start, slash == std::string::npos ? std::string::npos : slash - start);
            if (part.empty() || part == "." || part == "..") throw std::runtime_error("The Hub file path contains an unsafe segment.");
            const auto wide = Wide(part);
            if (wide.size() > 240 || wide.back() == L'.' || wide.back() == L' ' || IsWindowsDeviceName(wide) ||
                std::any_of(wide.begin(), wide.end(), [](wchar_t c) {
                    return c < 0x20 || c == L'<' || c == L'>' || c == L':' || c == L'"' || c == L'\\' ||
                           c == L'|' || c == L'?' || c == L'*';
                })) throw std::runtime_error("The Hub file path is not safe for Windows storage.");
            result /= wide;
            if (slash == std::string::npos) break;
            start = slash + 1;
        }
        return result;
    }

    static std::filesystem::path RepositoryDirectory(const std::string& repository) {
        const auto slash = repository.find('/');
        if (slash == std::string::npos || slash == 0 || slash + 1 == repository.size() ||
            repository.find('/', slash + 1) != std::string::npos)
            throw std::runtime_error("Use a Hugging Face repository ID in owner/model form.");
        auto owner = SafeRepositoryPath(repository.substr(0, slash));
        auto model = SafeRepositoryPath(repository.substr(slash + 1));
        return owner / model;
    }

    static std::string EncodeSegment(std::string_view value) {
        static constexpr char hex[] = "0123456789ABCDEF";
        std::string result;
        for (unsigned char c : value) {
            if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~') result.push_back(static_cast<char>(c));
            else { result.push_back('%'); result.push_back(hex[c >> 4]); result.push_back(hex[c & 15]); }
        }
        return result;
    }

    static std::string EncodeRepo(const std::string& repository) {
        const auto slash = repository.find('/');
        if (slash == std::string::npos) throw std::runtime_error("Invalid Hugging Face repository ID.");
        return EncodeSegment(std::string_view(repository).substr(0, slash)) + "/" + EncodeSegment(std::string_view(repository).substr(slash + 1));
    }

    static std::string EncodePath(const std::string& path) {
        std::string result;
        size_t start = 0;
        while (start <= path.size()) {
            const auto slash = path.find('/', start);
            const auto part = path.substr(start, slash == std::string::npos ? std::string::npos : slash - start);
            if (part.empty() || part == "." || part == "..") throw std::runtime_error("Invalid Hugging Face file path.");
            if (!result.empty()) result.push_back('/');
            result += EncodeSegment(part);
            if (slash == std::string::npos) break;
            start = slash + 1;
        }
        return result;
    }

    static std::unique_ptr<HfDownloadResponse> OpenGet(const std::wstring& host, const std::wstring& path,
                                                        const std::wstring& token, uint64_t offset) {
        HubHandle session(WinHttpOpen(L"Maya Win-Manager Broker/0.0.1", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                                      WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0));
        if (!session) throw std::runtime_error("Cannot open the Hugging Face download connection.");
        WinHttpSetTimeouts(session, 5000, 5000, 15000, 30000);
        HubHandle connection(WinHttpConnect(session, host.c_str(), INTERNET_DEFAULT_HTTPS_PORT, 0));
        if (!connection) throw std::runtime_error("Cannot connect to the Hugging Face download host.");
        HubHandle request(WinHttpOpenRequest(connection, L"GET", path.c_str(), nullptr, WINHTTP_NO_REFERER,
                                             WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE));
        if (!request) throw std::runtime_error("Cannot create the Hugging Face download request.");
        DWORD redirectPolicy = WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
        if (!WinHttpSetOption(request, WINHTTP_OPTION_REDIRECT_POLICY, &redirectPolicy, sizeof(redirectPolicy)))
            throw std::runtime_error("Cannot disable automatic redirects for the Hugging Face download.");
        std::wstring headers = L"Accept: application/octet-stream\r\nUser-Agent: Maya-Win-Manager-Broker/0.0.1\r\n";
        if (!token.empty()) headers += L"Authorization: Bearer " + token + L"\r\n";
        if (offset) headers += L"Range: bytes=" + std::to_wstring(offset) + L"-\r\n";
        SecretText secureHeaders(std::move(headers));
        if (!WinHttpAddRequestHeaders(request, secureHeaders.Get().c_str(), static_cast<DWORD>(secureHeaders.Get().size()), WINHTTP_ADDREQ_FLAG_ADD) ||
            !WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) ||
            !WinHttpReceiveResponse(request, nullptr))
            throw std::runtime_error("The Hugging Face download request failed before returning a response.");
        DWORD status = 0, bytes = sizeof(status);
        if (!WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                                 WINHTTP_HEADER_NAME_BY_INDEX, &status, &bytes, WINHTTP_NO_HEADER_INDEX))
            throw std::runtime_error("Hugging Face returned no status for the selected file.");
        return std::make_unique<HfDownloadResponse>(std::move(session), std::move(connection), std::move(request), status);
    }

    static std::wstring QueryHeader(HINTERNET request, const wchar_t* name) {
        DWORD bytes = 0;
        if (WinHttpQueryHeaders(request, WINHTTP_QUERY_CUSTOM, name, nullptr, &bytes, WINHTTP_NO_HEADER_INDEX) ||
            GetLastError() != ERROR_INSUFFICIENT_BUFFER || bytes < sizeof(wchar_t) || bytes > 65536) return {};
        std::wstring value(bytes / sizeof(wchar_t), L'\0');
        if (!WinHttpQueryHeaders(request, WINHTTP_QUERY_CUSTOM, name, value.data(), &bytes, WINHTTP_NO_HEADER_INDEX)) return {};
        while (!value.empty() && value.back() == L'\0') value.pop_back();
        return value;
    }

    static HfUrl ParseTrustedRedirect(const std::wstring& location) {
        URL_COMPONENTS components{};
        components.dwStructSize = sizeof(components);
        components.dwSchemeLength = components.dwHostNameLength = -1;
        components.dwUrlPathLength = components.dwExtraInfoLength = components.dwUserNameLength = -1;
        if (!WinHttpCrackUrl(location.c_str(), 0, 0, &components) || components.nScheme != INTERNET_SCHEME_HTTPS ||
            components.nPort != INTERNET_DEFAULT_HTTPS_PORT || components.dwUserNameLength != 0 ||
            components.dwHostNameLength == 0 || components.dwHostNameLength > 253)
            throw std::runtime_error("Hugging Face returned an unsafe download redirect.");
        const std::wstring host(components.lpszHostName, components.dwHostNameLength);
        const auto lowerHost = [&] { std::wstring s = host; std::transform(s.begin(), s.end(), s.begin(), towlower); return s; }();
        const auto endsWith = [&](const wchar_t* suffix) {
            const size_t length = wcslen(suffix);
            return lowerHost.size() > length && lowerHost.compare(lowerHost.size() - length, length, suffix) == 0 &&
                   lowerHost[lowerHost.size() - length - 1] == L'.';
        };
        if (lowerHost != L"huggingface.co" && lowerHost != L"hf.co" &&
            !endsWith(L"huggingface.co") && !endsWith(L"hf.co"))
            throw std::runtime_error("Hugging Face redirected the file outside its trusted HTTPS storage domains.");
        std::wstring path(components.lpszUrlPath, components.dwUrlPathLength);
        if (components.dwExtraInfoLength) path.append(components.lpszExtraInfo, components.dwExtraInfoLength);
        if (path.empty() || path.front() != L'/') throw std::runtime_error("Hugging Face returned an invalid download URL.");
        return {host, path};
    }

    static bool ContentRangeStartsAt(const std::wstring& value, uint64_t offset) {
        const auto expected = L"bytes " + std::to_wstring(offset) + L"-";
        return value.rfind(expected, 0) == 0;
    }

    static void AppendResponse(HINTERNET request, const std::filesystem::path& path,
                               uint64_t offset, uint64_t expectedSize) {
        const DWORD attributes = GetFileAttributesW(path.c_str());
        if (attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_REPARSE_POINT))
            throw std::runtime_error("The partial Hub download is a reparse point.");
        HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr,
            OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_WRITE_THROUGH, nullptr);
        if (file == INVALID_HANDLE_VALUE) throw std::runtime_error("The Broker could not open the selected partial asset file.");
        if (offset) {
            LARGE_INTEGER position{};
            position.QuadPart = static_cast<LONGLONG>(offset);
            if (!SetFilePointerEx(file, position, nullptr, FILE_BEGIN)) { CloseHandle(file); throw std::runtime_error("The partial asset could not be resumed safely."); }
        }
        uint64_t written = offset;
        char buffer[1024 * 1024];
        DWORD count = 0;
        try {
            while (true) {
                if (!WinHttpReadData(request, buffer, sizeof(buffer), &count))
                    throw std::runtime_error("The Hub connection stopped while reading the selected file.");
                if (!count) break;
                if (written + count > expectedSize) throw std::runtime_error("Hugging Face sent more bytes than its catalog advertised.");
                DWORD sent = 0;
                if (!WriteFile(file, buffer, count, &sent, nullptr) || sent != count)
                    throw std::runtime_error("Windows could not write the selected Hub file completely.");
                written += count;
            }
            if (!FlushFileBuffers(file)) throw std::runtime_error("Windows could not flush the selected Hub file.");
        } catch (...) {
            CloseHandle(file);
            throw;
        }
        CloseHandle(file);
    }

    static void EnsureDirectories(const std::filesystem::path& root, const std::filesystem::path& leaf) {
        std::error_code error;
        std::filesystem::create_directories(root, error);
        if (error || !std::filesystem::is_directory(root) || IsReparsePoint(root))
            throw std::runtime_error("The Broker asset root could not be created safely.");
        auto current = root;
        const auto relative = leaf.lexically_relative(root);
        if (relative.empty() || relative.native().rfind(L"..", 0) == 0)
            throw std::runtime_error("The selected Hub file would leave the Broker asset root.");
        for (const auto& part : relative) {
            current /= part;
            if (!CreateDirectoryW(current.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS)
                throw std::runtime_error("The Broker could not create the selected asset directory.");
            if (!std::filesystem::is_directory(current) || IsReparsePoint(current))
                throw std::runtime_error("The selected asset directory contains a reparse point.");
        }
    }

    static bool IsReparsePoint(const std::filesystem::path& path) {
        const DWORD attributes = GetFileAttributesW(path.c_str());
        return attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0;
    }

    static void CreateEmptyPartial(const std::filesystem::path& path) {
        HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
                                  FILE_ATTRIBUTE_NORMAL | FILE_FLAG_WRITE_THROUGH, nullptr);
        if (file == INVALID_HANDLE_VALUE) throw std::runtime_error("The Broker could not create its partial Hub file.");
        const bool flushed = FlushFileBuffers(file) != FALSE;
        CloseHandle(file);
        if (!flushed) throw std::runtime_error("The Broker could not flush its partial Hub file.");
    }

    static void WriteMetadataNew(const std::filesystem::path& path, const Json& metadata) {
        const auto text = metadata.dump(2);
        HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
                                  FILE_ATTRIBUTE_NORMAL | FILE_FLAG_WRITE_THROUGH, nullptr);
        if (file == INVALID_HANDLE_VALUE) throw std::runtime_error("The Broker refused to replace existing Hub download metadata.");
        DWORD written = 0;
        const bool ok = WriteFile(file, text.data(), static_cast<DWORD>(text.size()), &written, nullptr) && written == text.size() && FlushFileBuffers(file);
        CloseHandle(file);
        if (!ok) throw std::runtime_error("The Broker could not save Hub download metadata.");
    }

    static std::string HashFile(const std::filesystem::path& path) {
        HCRYPTPROV provider{};
        HCRYPTHASH hash{};
        if (!CryptAcquireContextW(&provider, nullptr, nullptr, PROV_RSA_AES, CRYPT_VERIFYCONTEXT))
            throw std::runtime_error("Windows could not initialize the Hub file hash.");
        if (!CryptCreateHash(provider, CALG_SHA_256, 0, 0, &hash)) {
            CryptReleaseContext(provider, 0);
            throw std::runtime_error("Windows could not create the Hub file hash.");
        }
        HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
        if (file == INVALID_HANDLE_VALUE) { CryptDestroyHash(hash); CryptReleaseContext(provider, 0); throw std::runtime_error("The Broker could not read the selected asset for verification."); }
        BYTE buffer[1024 * 1024];
        DWORD count = 0;
        bool ok = true;
        while (true) {
            if (!ReadFile(file, buffer, sizeof(buffer), &count, nullptr)) { ok = false; break; }
            if (!count) break;
            if (!CryptHashData(hash, buffer, count, 0)) { ok = false; break; }
        }
        BYTE digest[32]{};
        DWORD digestBytes = sizeof(digest);
        const bool finished = ok && CryptGetHashParam(hash, HP_HASHVAL, digest, &digestBytes, 0) && digestBytes == 32;
        CloseHandle(file);
        CryptDestroyHash(hash);
        CryptReleaseContext(provider, 0);
        if (!finished) throw std::runtime_error("The selected asset SHA-256 could not be verified.");
        static constexpr char hex[] = "0123456789abcdef";
        std::string output;
        output.reserve(64);
        for (BYTE byte : digest) { output.push_back(hex[byte >> 4]); output.push_back(hex[byte & 15]); }
        SecureZeroMemory(digest, sizeof(digest));
        return output;
    }

    static void Promote(const std::filesystem::path& partial, const std::filesystem::path& final,
                        const std::filesystem::path& state, const std::filesystem::path& manifest) {
        if (!MoveFileExW(partial.c_str(), final.c_str(), MOVEFILE_WRITE_THROUGH))
            throw std::runtime_error("The verified Hub asset could not be promoted; the partial file was preserved.");
        if (!MoveFileExW(state.c_str(), manifest.c_str(), MOVEFILE_WRITE_THROUGH))
            throw std::runtime_error("The Hub asset is verified, but its provenance record could not be promoted.");
    }
};

} // namespace maya_broker
