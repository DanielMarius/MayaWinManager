#pragma once

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace maya_agent_search
{
struct Result
{
    std::string title;
    std::string url;
    std::string snippet;
    std::string published = {};
};

inline std::string EncodeQuery(std::string_view query)
{
    static constexpr char hex[] = "0123456789ABCDEF";
    std::string encoded;
    encoded.reserve(query.size() * 3);
    for (const unsigned char ch : query)
    {
        if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
            (ch >= '0' && ch <= '9') || ch == '-' || ch == '_' || ch == '.' || ch == '~')
            encoded.push_back(static_cast<char>(ch));
        else
        {
            encoded.push_back('%');
            encoded.push_back(hex[ch >> 4]);
            encoded.push_back(hex[ch & 0x0F]);
        }
    }
    return encoded;
}

inline int HexValue(char ch)
{
    if (ch >= '0' && ch <= '9') return ch - '0';
    if (ch >= 'a' && ch <= 'f') return ch - 'a' + 10;
    if (ch >= 'A' && ch <= 'F') return ch - 'A' + 10;
    return -1;
}

inline std::string DecodeQueryComponent(std::string_view value)
{
    std::string decoded;
    decoded.reserve(value.size());
    for (std::size_t i = 0; i < value.size(); ++i)
    {
        if (value[i] == '%' && i + 2 < value.size())
        {
            const int hi = HexValue(value[i + 1]);
            const int lo = HexValue(value[i + 2]);
            if (hi >= 0 && lo >= 0)
            {
                decoded.push_back(static_cast<char>((hi << 4) | lo));
                i += 2;
                continue;
            }
        }
        decoded.push_back(value[i] == '+' ? ' ' : value[i]);
    }
    return decoded;
}

inline void AppendUtf8(std::string &out, uint32_t cp)
{
    if (cp <= 0x7F) out.push_back(static_cast<char>(cp));
    else if (cp <= 0x7FF)
    {
        out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    }
    else if (cp <= 0xFFFF && !(cp >= 0xD800 && cp <= 0xDFFF))
    {
        out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    }
    else if (cp <= 0x10FFFF)
    {
        out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    }
}

inline std::string DecodeHtml(std::string_view value)
{
    std::string out;
    out.reserve(value.size());
    for (std::size_t i = 0; i < value.size(); ++i)
    {
        if (value[i] != '&')
        {
            out.push_back(value[i]);
            continue;
        }
        const auto semi = value.find(';', i + 1);
        if (semi == std::string_view::npos || semi - i > 16)
        {
            out.push_back('&');
            continue;
        }
        const auto entity = value.substr(i + 1, semi - i - 1);
        if (entity == "amp") out.push_back('&');
        else if (entity == "lt") out.push_back('<');
        else if (entity == "gt") out.push_back('>');
        else if (entity == "quot") out.push_back('"');
        else if (entity == "apos" || entity == "#39") out.push_back('\'');
        else if (entity == "nbsp") out.push_back(' ');
        else if (entity == "ndash") AppendUtf8(out, 0x2013);
        else if (entity == "mdash") AppendUtf8(out, 0x2014);
        else if (entity == "hellip") AppendUtf8(out, 0x2026);
        else if (!entity.empty() && entity.front() == '#')
        {
            uint32_t cp = 0;
            std::size_t at = 1;
            int base = 10;
            if (at < entity.size() && (entity[at] == 'x' || entity[at] == 'X')) { ++at; base = 16; }
            bool valid = at < entity.size();
            for (; valid && at < entity.size(); ++at)
            {
                const int digit = base == 16 ? HexValue(entity[at]) :
                    (entity[at] >= '0' && entity[at] <= '9' ? entity[at] - '0' : -1);
                if (digit < 0 || digit >= base || cp > (0x10FFFFu - static_cast<uint32_t>(digit)) / static_cast<uint32_t>(base))
                    valid = false;
                else cp = cp * static_cast<uint32_t>(base) + static_cast<uint32_t>(digit);
            }
            if (valid && cp) AppendUtf8(out, cp);
            else out.append(value.substr(i, semi - i + 1));
        }
        else out.append(value.substr(i, semi - i + 1));
        i = semi;
    }
    return out;
}

inline std::string Text(std::string_view html)
{
    std::string plain;
    plain.reserve(html.size());
    bool inTag = false;
    for (const char ch : html)
    {
        if (!inTag && ch == '<') { inTag = true; plain.push_back(' '); }
        else if (inTag && ch == '>') { inTag = false; plain.push_back(' '); }
        else if (!inTag) plain.push_back(ch);
    }
    plain = DecodeHtml(plain);
    std::string compact;
    compact.reserve(plain.size());
    bool pendingSpace = false;
    for (const unsigned char ch : plain)
    {
        if (std::isspace(ch)) pendingSpace = !compact.empty();
        else
        {
            if (pendingSpace) compact.push_back(' ');
            compact.push_back(static_cast<char>(ch));
            pendingSpace = false;
        }
    }
    return compact;
}

inline std::string Attribute(std::string_view tag, std::string_view wanted)
{
    std::size_t i = 1;
    while (i < tag.size() && !std::isspace(static_cast<unsigned char>(tag[i])) && tag[i] != '>' && tag[i] != '/') ++i;
    while (i < tag.size())
    {
        while (i < tag.size() && (std::isspace(static_cast<unsigned char>(tag[i])) || tag[i] == '/')) ++i;
        const auto start = i;
        while (i < tag.size() && !std::isspace(static_cast<unsigned char>(tag[i])) && tag[i] != '=' && tag[i] != '>' && tag[i] != '/') ++i;
        if (start == i) break;
        std::string name(tag.substr(start, i - start));
        std::transform(name.begin(), name.end(), name.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
        while (i < tag.size() && std::isspace(static_cast<unsigned char>(tag[i]))) ++i;
        if (i >= tag.size() || tag[i] != '=') continue;
        ++i;
        while (i < tag.size() && std::isspace(static_cast<unsigned char>(tag[i]))) ++i;
        if (i >= tag.size()) break;
        const char quote = tag[i] == '\'' || tag[i] == '"' ? tag[i++] : '\0';
        const auto valueStart = i;
        if (quote)
        {
            while (i < tag.size() && tag[i] != quote) ++i;
        }
        else while (i < tag.size() && !std::isspace(static_cast<unsigned char>(tag[i])) && tag[i] != '>') ++i;
        const std::string value(tag.substr(valueStart, i - valueStart));
        if (quote && i < tag.size()) ++i;
        if (name == wanted) return DecodeHtml(value);
    }
    return {};
}

inline bool HasClass(std::string_view classes, std::string_view wanted)
{
    std::size_t i = 0;
    while (i < classes.size())
    {
        while (i < classes.size() && std::isspace(static_cast<unsigned char>(classes[i]))) ++i;
        const auto start = i;
        while (i < classes.size() && !std::isspace(static_cast<unsigned char>(classes[i]))) ++i;
        if (classes.substr(start, i - start) == wanted) return true;
    }
    return false;
}

inline std::string TargetUrl(std::string href)
{
    if (href.rfind("//duckduckgo.com/l/?", 0) == 0) href.insert(0, "https:");
    const bool ddgRedirect = href.rfind("https://duckduckgo.com/l/?", 0) == 0 ||
                             href.rfind("https://www.duckduckgo.com/l/?", 0) == 0;
    if (ddgRedirect)
    {
        const auto queryAt = href.find('?');
        if (queryAt == std::string::npos) return {};
        std::size_t start = queryAt + 1;
        while (start < href.size())
        {
            const auto end = href.find('&', start);
            const auto part = std::string_view(href).substr(start, (end == std::string::npos ? href.size() : end) - start);
            if (part.rfind("uddg=", 0) == 0)
            {
                href = DecodeQueryComponent(part.substr(5));
                break;
            }
            if (end == std::string::npos) return {};
            start = end + 1;
        }
    }
    if (href.size() < 9 || href.size() > 2048 || href.rfind("https://", 0) != 0 ||
        href.find('\0') != std::string::npos || href.find_first_of("\r\n\t ") != std::string::npos)
        return {};
    const auto authorityEnd = href.find_first_of("/?#", 8);
    const auto authority = std::string_view(href).substr(8, authorityEnd == std::string::npos ? href.size() - 8 : authorityEnd - 8);
    if (authority.empty() || authority.find('@') != std::string_view::npos) return {};
    return href;
}

inline std::vector<Result> ParseResults(std::string_view html, int maxResults)
{
    maxResults = std::clamp(maxResults, 1, 8);
    std::vector<Result> results;
    std::unordered_map<std::string, std::size_t> indexes;
    std::size_t at = 0;
    while (at < html.size())
    {
        const auto open = html.find("<a", at);
        if (open == std::string_view::npos) break;
        const auto tagEnd = html.find('>', open + 2);
        if (tagEnd == std::string_view::npos) break;
        const auto close = html.find("</a", tagEnd + 1);
        if (close == std::string_view::npos) break;
        at = close + 3;
        const auto tag = html.substr(open, tagEnd - open + 1);
        const auto classes = Attribute(tag, "class");
        if (!HasClass(classes, "result__a") && !HasClass(classes, "result__snippet")) continue;
        const auto url = TargetUrl(Attribute(tag, "href"));
        if (url.empty()) continue;
        const auto content = Text(html.substr(tagEnd + 1, close - tagEnd - 1));
        if (content.empty()) continue;
        const auto found = indexes.find(url);
        if (HasClass(classes, "result__a"))
        {
            if (found != indexes.end() || results.size() >= static_cast<std::size_t>(maxResults)) continue;
            indexes.emplace(url, results.size());
            results.push_back({content, url, {}});
        }
        else if (found != indexes.end()) results[found->second].snippet = content;
    }
    return results;
}

inline std::string XmlElementText(std::string_view item, std::string_view name)
{
    const std::string openTag = "<" + std::string(name);
    const auto open = item.find(openTag);
    if (open == std::string_view::npos || open + openTag.size() >= item.size()) return {};
    const char boundary = item[open + openTag.size()];
    if (boundary != '>' && !std::isspace(static_cast<unsigned char>(boundary))) return {};
    const auto tagEnd = item.find('>', open + openTag.size());
    if (tagEnd == std::string_view::npos) return {};
    const std::string closeTag = "</" + std::string(name) + ">";
    const auto close = item.find(closeTag, tagEnd + 1);
    if (close == std::string_view::npos) return {};
    auto content = item.substr(tagEnd + 1, close - tagEnd - 1);
    const auto first = content.find_first_not_of(" \t\r\n");
    if (first != std::string_view::npos && content.substr(first).rfind("<![CDATA[", 0) == 0)
    {
        const auto cdataStart = first + 9;
        const auto cdataEnd = content.find("]]>", cdataStart);
        if (cdataEnd != std::string_view::npos) content = content.substr(cdataStart, cdataEnd - cdataStart);
    }
    return Text(DecodeHtml(content));
}

inline std::vector<Result> ParseRssResults(std::string_view xml, int maxResults)
{
    maxResults = std::clamp(maxResults, 1, 64);
    std::vector<Result> results;
    std::size_t at = 0;
    while (at < xml.size() && results.size() < static_cast<std::size_t>(maxResults))
    {
        const auto open = xml.find("<item", at);
        if (open == std::string_view::npos) break;
        const auto tagEnd = xml.find('>', open + 5);
        if (tagEnd == std::string_view::npos) break;
        const auto close = xml.find("</item>", tagEnd + 1);
        if (close == std::string_view::npos) break;
        at = close + 7;
        const auto item = xml.substr(open, close + 7 - open);
        auto title = XmlElementText(item, "title");
        auto url = XmlElementText(item, "link");
        auto snippet = XmlElementText(item, "description");
        auto published = XmlElementText(item, "pubDate");
        if (!title.empty() && !url.empty())
            results.push_back({std::move(title), std::move(url), std::move(snippet), std::move(published)});
    }
    return results;
}

inline bool SearchWordIsStopWord(std::string_view word) noexcept
{
    return word == "a" || word == "an" || word == "and" || word == "are" || word == "as" ||
        word == "at" || word == "be" || word == "by" || word == "can" || word == "did" ||
        word == "do" || word == "does" || word == "for" || word == "from" || word == "give" ||
        word == "find" || word == "has" || word == "have" || word == "how" || word == "i" ||
        word == "in" || word == "is" || word == "it" || word == "me" || word == "my" ||
        word == "of" || word == "on" || word == "or" || word == "our" || word == "please" ||
        word == "search" || word == "show" || word == "tell" || word == "the" || word == "this" ||
        word == "to" || word == "we" || word == "what" || word == "when" || word == "where" ||
        word == "which" || word == "who" || word == "why" || word == "with" || word == "without" ||
        word == "you" || word == "your" || word == "today" || word == "tomorrow" || word == "latest" ||
        word == "newest" || word == "current" || word == "online" || word == "internet" || word == "web" ||
        word == "official" || word == "repo" || word == "repository";
}

inline std::vector<std::string> SearchQueryTerms(std::string_view text)
{
    std::vector<std::string> terms;
    std::string word;
    const auto appendTerm = [&terms](std::string_view candidate) {
        std::string normalized;
        normalized.reserve(candidate.size());
        for (const auto raw : candidate)
            normalized.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(raw))));
        if (normalized.size() >= 2 && !SearchWordIsStopWord(normalized) &&
            std::find(terms.begin(), terms.end(), normalized) == terms.end())
            terms.push_back(std::move(normalized));
    };
    const auto finishWord = [&]() {
        if (word.empty()) return;
        std::size_t camelBoundaries = 0;
        for (std::size_t i = 1; i < word.size(); ++i)
        {
            const auto previous = static_cast<unsigned char>(word[i - 1]);
            const auto current = static_cast<unsigned char>(word[i]);
            const auto next = i + 1 < word.size() ? static_cast<unsigned char>(word[i + 1]) : 0;
            if ((std::islower(previous) && std::isupper(current)) ||
                (std::isupper(previous) && std::isupper(current) && next && std::islower(next)))
                ++camelBoundaries;
        }
        if (camelBoundaries >= 2)
        {
            std::size_t start = 0;
            for (std::size_t i = 1; i < word.size(); ++i)
            {
                const auto previous = static_cast<unsigned char>(word[i - 1]);
                const auto current = static_cast<unsigned char>(word[i]);
                const auto next = i + 1 < word.size() ? static_cast<unsigned char>(word[i + 1]) : 0;
                if ((std::islower(previous) && std::isupper(current)) ||
                    (std::isupper(previous) && std::isupper(current) && next && std::islower(next)))
                {
                    appendTerm(std::string_view(word).substr(start, i - start));
                    start = i;
                }
            }
            appendTerm(std::string_view(word).substr(start));
        }
        else
            appendTerm(word);
        word.clear();
    };
    for (std::size_t i = 0; i < text.size(); ++i)
    {
        const auto ch = static_cast<unsigned char>(text[i]);
        if (std::isalnum(ch))
            word.push_back(static_cast<char>(ch));
        else if (ch == '.' && !word.empty() && i + 1 < text.size() &&
                 std::isalnum(static_cast<unsigned char>(text[i + 1])))
            word.push_back('.');
        else
            finishWord();
    }
    finishWord();
    return terms;
}

inline bool SearchResultMatchesQuery(const Result &result, std::string_view query)
{
    const auto queryTerms = SearchQueryTerms(query);
    if (queryTerms.empty()) return true;
    std::string text = result.title;
    text.push_back(' ');
    text += result.snippet;
    const auto scheme = result.url.find("://");
    const auto path = result.url.find('/', scheme == std::string::npos ? 0 : scheme + 3);
    if (path != std::string::npos)
    {
        text.push_back(' ');
        text += result.url.substr(path);
    }
    const auto resultTerms = SearchQueryTerms(text);
    std::size_t matches = 0;
    for (const auto &term : queryTerms)
        if (std::find(resultTerms.begin(), resultTerms.end(), term) != resultTerms.end()) ++matches;
    const auto minimumMatches = std::min<std::size_t>(3, queryTerms.size());
    return matches >= minimumMatches;
}
} // namespace maya_agent_search
