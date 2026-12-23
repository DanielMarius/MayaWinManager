#include "agent_document.h"
#include <cassert>
#include <iostream>

int wmain(int argc, wchar_t **argv)
try
{
    assert(argc == 2);
    assert(maya_agent_document::Supported(L"test.PDF"));
    assert(!maya_agent_document::Supported(L"test.exe"));
    for (const auto *name : {L"sample.docx", L"sample.pdf", L"sample.xlsx", L"sample.pptx"}) {
        std::wcout << L"Testing " << name << std::endl;
        const auto text = maya_agent_document::Read(std::filesystem::path(argv[1]) / name);
        assert(text.find(L"Document fixture alpha") != std::wstring::npos);
    }
    std::cout << "Windows document extraction fixtures passed (DOCX, PDF, XLSX and PPTX).\n";
    return 0;
}
catch (const std::exception &error)
{
    std::cerr << "Document fixture failed: " << error.what() << '\n';
    return 1;
}
