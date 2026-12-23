#pragma once

#include <windows.h>
#include <filesystem>
#include <fstream>
#include <string>
#include <stdexcept>

namespace maya_agent_document
{
inline std::wstring ReadCsv(const std::filesystem::path &path)
{
    if (std::filesystem::file_size(path) > 1024 * 1024)
        throw std::runtime_error("CSV files must be at most 1 MiB.");
    std::ifstream input(path, std::ios::binary);
    if (!input) throw std::runtime_error("Could not open the CSV file.");
    std::string bytes((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    if (bytes.compare(0, 3, "\xEF\xBB\xBF") == 0) bytes.erase(0, 3);
    if (bytes.find('\0') != std::string::npos) throw std::runtime_error("CSV must be UTF-8 text.");
    const int size = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, bytes.data(), static_cast<int>(bytes.size()), nullptr, 0);
    if (!size) throw std::runtime_error("CSV must be UTF-8 text.");
    std::wstring text(size, L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, bytes.data(), static_cast<int>(bytes.size()), text.data(), size);
    std::wstring result, cell;
    bool quoted = false, afterQuote = false;
    unsigned row = 1, column = 1;
    const auto emit = [&] {
        result += L"R" + std::to_wstring(row) + L"C" + std::to_wstring(column) + L"=" + cell + L" | ";
        cell.clear(); afterQuote = false;
    };
    for (size_t i = 0; i < text.size(); ++i) {
        const wchar_t c = text[i];
        if (quoted) {
            if (c == L'"') {
                if (i + 1 < text.size() && text[i + 1] == L'"') { cell += L'"'; ++i; }
                else { quoted = false; afterQuote = true; }
            } else if (cell.size() < 2000) cell += c;
        } else if (c == L',' || c == L'\r' || c == L'\n') {
            emit();
            if (c == L',') ++column;
            else { if (c == L'\r' && i + 1 < text.size() && text[i + 1] == L'\n') ++i;
                   result += L'\n'; ++row; column = 1; }
        } else if (c == L'"' && cell.empty() && !afterQuote) quoted = true;
        else if (afterQuote || c == L'"') throw std::runtime_error("Invalid quoted CSV field.");
        else if (cell.size() < 2000) cell += c;
        if (row > 100 || column > 64 || result.size() >= 10000) return result.substr(0, 10000);
    }
    if (quoted) throw std::runtime_error("Unterminated quoted CSV field.");
    if (!cell.empty() || afterQuote || column > 1) emit();
    return result.substr(0, 10000);
}
} // namespace maya_agent_document
