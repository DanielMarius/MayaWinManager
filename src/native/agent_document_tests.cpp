#include "agent_document.h"
#include <cassert>
#include <iostream>

int wmain(int argc, wchar_t **argv)
try
{
    assert(argc == 2);
    assert(maya_agent_document::Supported(L"test.PDF"));
    assert(!maya_agent_document::Supported(L"test.exe"));
    for (const auto *name : {L"sample.docx", L"sample.pdf", L"sample.xlsx", L"sample.pptx", L"sample.png", L"sample.csv"}) {
        std::wcout << L"Testing " << name << std::endl;
        const auto text = maya_agent_document::Read(std::filesystem::path(argv[1]) / name);
        std::wcout << L"Extracted: " << text << std::endl;
        assert(text.find(L"Document fixture alpha") != std::wstring::npos);
        if (std::wstring(name) == L"sample.xlsx") {
            assert(text.find(L"A1=Document fixture alpha") != std::wstring::npos);
            assert(text.find(L"B1=42") != std::wstring::npos);
        }
        if (std::wstring(name) == L"sample.csv") assert(text.find(L"R2C2=a,\"b\"") != std::wstring::npos);
    }
    std::cout << "Windows document extraction fixtures passed (DOCX, PDF, XLSX, PPTX and PNG OCR).\n";
    return 0;
}
catch (const std::exception &error)
{
    std::cerr << "Document fixture failed: " << error.what() << '\n';
    return 1;
}
