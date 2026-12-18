#pragma once

// Read-only mail export access within the explicitly selected workspace.
#include "agent_workspace.h"
#include <wincrypt.h>

namespace maya_agent_mail_archive
{
namespace ws = maya_agent_workspace;
inline bool IsTool(const std::string &name)
{ return name == "mail_archive_list" || name == "mail_archive_search" || name == "mail_archive_read"; }

inline Json ToolSchemas()
{
    const Json str{{"type", "string"}, {"minLength", 1}, {"maxLength", 256}};
    const auto schema = [](const char *name, const char *description, const Json &properties, const Json &required) {
        return Json{{"type", "function"}, {"function", {{"name", name}, {"description", description},
            {"parameters", {{"type", "object"}, {"properties", properties}, {"required", required},
                            {"additionalProperties", false}}}}}};
    };
    return Json::array({
        schema("mail_archive_list", "List exported .eml messages in the selected workspace root.", Json::object(), Json::array()),
        schema("mail_archive_search", "Search headers and plain text of exported .eml messages in the selected workspace root.",
               Json{{"query", str}}, Json::array({"query"})),
        schema("mail_archive_read", "Read the headers and available plain text of an exported .eml message. Attachments are omitted.",
               Json{{"path", str}}, Json::array({"path"}))
    });
}

inline bool ArgumentsValid(const std::string &name, const Json &args, std::string *failure)
{
    const auto fail = [&]() { if (failure) *failure = "Invalid mail archive arguments."; return false; };
    if (!IsTool(name) || !args.is_object()) return fail();
    if (name == "mail_archive_list") return args.empty() || fail();
    const char *key = name == "mail_archive_search" ? "query" : "path";
    if (args.size() != 1 || !args.contains(key) || !args[key].is_string()) return fail();
    const auto &value = args[key].get_ref<const std::string &>();
    if (value.empty() || value.size() > 256 || value.find_first_of("\r\n\0", 0, 3) != std::string::npos) return fail();
    if (name == "mail_archive_read" && (!ws::SafeRelativePath(value, false) || ws::IsSensitiveName(std::filesystem::path(Wide(value))) ||
        ws::LowerAscii(std::filesystem::path(Wide(value)).extension().string()) != ".eml")) return fail();
    return true;
}

inline std::string Trim(std::string value)
{
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return {};
    return value.substr(first, value.find_last_not_of(" \t\r\n") - first + 1);
}
struct Message { std::string from, to, subject, date, body; };

inline std::string Decode(const std::string &text, const std::string &encoding)
{
    if (encoding == "base64")
    {
        DWORD size = 0;
        if (!CryptStringToBinaryA(text.c_str(), static_cast<DWORD>(text.size()), CRYPT_STRING_BASE64,
                                  nullptr, &size, nullptr, nullptr) || size > ws::MaxReadBytes) return {};
        std::string output(size, '\0');
        if (!CryptStringToBinaryA(text.c_str(), static_cast<DWORD>(text.size()), CRYPT_STRING_BASE64,
                reinterpret_cast<BYTE *>(output.data()), &size, nullptr, nullptr)) return {};
        output.resize(size); return output;
    }
    if (encoding != "quoted-printable") return text;
    const auto hex = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    std::string output;
    for (std::size_t i = 0; i < text.size(); ++i)
    {
        if (text[i] == '=' && i + 1 < text.size())
        {
            if (text[i+1] == '\n') { ++i; continue; }
            if (i + 2 < text.size() && text[i+1] == '\r' && text[i+2] == '\n') { i += 2; continue; }
            if (i + 2 < text.size() && hex(text[i+1]) >= 0 && hex(text[i+2]) >= 0)
            { output += static_cast<char>(hex(text[i+1]) * 16 + hex(text[i+2])); i += 2; continue; }
        }
        output += text[i];
    }
    return output;
}

inline Message Parse(const std::string &raw)
{
    auto split = raw.find("\r\n\r\n");
    std::size_t sep = 4;
    if (split == std::string::npos) { split = raw.find("\n\n"); sep = 2; }
    if (split == std::string::npos || split > 32768) throw std::runtime_error("Invalid mail headers.");
    std::map<std::string, std::string> headers;
    std::istringstream input(raw.substr(0, split));
    std::string line, key;
    while (std::getline(input, line))
    {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty() && (line.front() == ' ' || line.front() == '\t') && !key.empty())
        { headers[key] += " " + Trim(line); continue; }
        const auto colon = line.find(':');
        if (colon == std::string::npos) { key.clear(); continue; }
        key = ws::LowerAscii(Trim(line.substr(0, colon)));
        if (key.size() <= 80) headers[key] = Trim(line.substr(colon + 1));
        else key.clear();
    }
    Message result{headers["from"], headers["to"], headers["subject"], headers["date"], {}};
    for (auto *field : {&result.from, &result.to, &result.subject, &result.date})
        if (field->size() > 512) field->resize(512);
    auto type = ws::LowerAscii(headers["content-type"]);
    auto body = raw.substr(split + sep);
    if (type.rfind("text/plain", 0) == 0 || type.empty())
        result.body = Decode(body, ws::LowerAscii(Trim(headers["content-transfer-encoding"])));
    else if (type.rfind("multipart/", 0) == 0)
    {
        const auto at = type.find("boundary=");
        if (at != std::string::npos)
        {
            auto boundary = Trim(headers["content-type"].substr(at + 9));
            if (!boundary.empty() && boundary.front() == '"')
            { const auto end = boundary.find('"', 1); boundary = end == std::string::npos ? "" : boundary.substr(1, end - 1); }
            else boundary = boundary.substr(0, boundary.find(';'));
            if (!boundary.empty() && boundary.size() <= 200)
            {
                const std::string marker = "--" + boundary;
                auto pos = body.find(marker);
                for (int parts = 0; pos != std::string::npos && parts < 32; ++parts)
                {
                    pos += marker.size();
                    if (body.compare(pos, 2, "--") == 0) break;
                    const auto next = body.find(marker, pos);
                    if (next == std::string::npos) break;
                    const auto part = Trim(body.substr(pos, next - pos));
                    const auto headerEnd = part.find("\r\n\r\n");
                    const auto lfEnd = part.find("\n\n");
                    if (headerEnd != std::string::npos || lfEnd != std::string::npos)
                    {
                        const auto end = headerEnd != std::string::npos ? headerEnd : lfEnd;
                        const auto partHeader = ws::LowerAscii(part.substr(0, end));
                        if (partHeader.find("content-type: text/plain") != std::string::npos &&
                            partHeader.find("content-disposition: attachment") == std::string::npos)
                        { result.body = Parse(part).body; break; }
                    }
                    pos = next;
                }
            }
        }
    }
    if (result.body.size() > 12000) result.body.resize(12000);
    return result;
}

inline Message Read(const std::filesystem::path &root, const std::string &path)
{
    const auto file = ws::ResolveWorkspacePath(root, path, false);
    std::error_code ec;
    if (ws::IsSensitiveName(file) || ws::LowerAscii(file.extension().string()) != ".eml" ||
        !std::filesystem::is_regular_file(file, ec) || ec)
        throw std::runtime_error("Expected an exported .eml file.");
    const auto size = std::filesystem::file_size(file, ec);
    if (ec || size > ws::MaxReadBytes) throw std::runtime_error("Mail exceeds the 128 KiB limit.");
    std::ifstream input(file, std::ios::binary);
    std::string raw(static_cast<std::size_t>(size), '\0');
    if (!input || (size && !input.read(raw.data(), static_cast<std::streamsize>(size))))
        throw std::runtime_error("Could not read the exported message.");
    return Parse(raw);
}

inline std::string Execute(const std::string &name, const Json &args, const std::string &workspace,
                           const std::atomic_bool *cancel = nullptr)
{
    std::string failure;
    if (!ArgumentsValid(name, args, &failure)) throw std::runtime_error(failure);
    const auto root = ws::CanonicalWorkspaceRoot(workspace);
    const auto format = [](const Message &m, bool body) {
        return ws::RedactCredentialLines("From: " + m.from + "\nTo: " + m.to + "\nDate: " + m.date +
            "\nSubject: " + m.subject + (body ? "\n\n" + m.body : ""));
    };
    if (name == "mail_archive_read") return format(Read(root, args["path"].get<std::string>()), true);
    const auto query = name == "mail_archive_search" ? ws::LowerAscii(args["query"].get<std::string>()) : "";
    std::string result = "Exported mail in the selected workspace root:\n";
    std::error_code ec; std::size_t scanned = 0, bytes = 0, matches = 0;
    for (std::filesystem::directory_iterator it(root, std::filesystem::directory_options::skip_permission_denied, ec), end;
         !ec && it != end && scanned < 2000 && matches < 40 && bytes < 8 * 1024 * 1024; it.increment(ec), ++scanned)
    {
        if (cancel && cancel->load()) throw std::runtime_error("Mail search cancelled.");
        const auto path = it->path();
        if (ws::IsSensitiveName(path) || ws::IsReparsePoint(path) || ws::LowerAscii(path.extension().string()) != ".eml") continue;
        std::error_code itemError;
        const auto size = it->file_size(itemError);
        if (itemError || size > ws::MaxReadBytes) continue;
        bytes += static_cast<std::size_t>(size);
        try
        {
            const auto relative = ws::RelativeName(root, path);
            const auto mail = Read(root, relative);
            if (!query.empty() && ws::LowerAscii(format(mail, true)).find(query) == std::string::npos) continue;
            const auto line = relative + "\n" + format(mail, false) + "\n";
            if (result.size() + line.size() > ws::MaxToolResultBytes) break;
            result += line; ++matches;
        }
        catch (const std::exception &) {}
    }
    if (scanned >= 2000 || matches >= 40 || bytes >= 8 * 1024 * 1024) result += "[Safety limit reached.]\n";
    return result;
}
}
