#include "../src/broker_paths.h"
#include <iostream>

using namespace maya_broker;
namespace fs = std::filesystem;

int main(int argc, char** argv) {
    if (argc != 1 && argc != 3 && argc != 4) {
        std::cerr << "Expected either no arguments or the reparse fixture roots.\n";
        return 1;
    }

    const fs::path programFiles = L"C:\\Program Files";
    const fs::path programFilesX86 = L"C:\\Program Files (x86)";
    const fs::path installed = L"C:\\Program Files\\Maya\\MayaWinManager";
    const fs::path x86Installed = L"c:\\PROGRAM FILES (X86)\\Maya\\MayaWinManager\\";
    const fs::path developer = L"C:\\Users\\Tester\\Documents\\Maya-XS\\WinManager";
    const fs::path expectedUserData = installed / L"UserData";

    if (!BrokerPathUnderRoot(installed, programFiles) ||
        !BrokerPathUnderRoot(programFiles / L"Maya", programFiles / L"" ) ||
        !BrokerPathUnderRoot(L"C:\\Maya", L"C:\\")) {
        std::cerr << "Program Files path boundary check failed.\n";
        return 1;
    }
    if (BrokerPathUnderRoot(L"C:\\Program Files-old\\Maya", programFiles)) {
        std::cerr << "A similarly named sibling directory was treated as protected.\n";
        return 1;
    }
    if (BrokerWritableDataRootFor(installed, programFiles, programFilesX86) != expectedUserData ||
        BrokerWritableDataRootFor(x86Installed, programFiles, programFilesX86) != x86Installed / L"UserData") {
        std::cerr << "A protected install did not use the per-user data root.\n";
        return 1;
    }
    if (BrokerGalleryFile(BrokerWritableDataRootFor(installed, programFiles, programFilesX86), L"render.webp") !=
        expectedUserData / L"Broker" / L"gallery" / L"render.webp") {
        std::cerr << "Program Files gallery path did not use the writable data root.\n";
        return 1;
    }
    if (BrokerWritableDataRootFor(developer, programFiles, programFilesX86) != developer) {
        std::cerr << "A developer install changed its existing data layout.\n";
        return 1;
    }
    if (BrokerGalleryFile(developer, L"render.png") != developer / L"Broker" / L"gallery" / L"render.png") {
        std::cerr << "Developer gallery path changed.\n";
        return 1;
    }
    for (const auto* invalid : {L".", L"..", L"../outside.png", L"nested\\render.png", L"C:\\outside.png"}) {
        if (!BrokerGalleryFile(developer, invalid).empty()) {
            std::cerr << "An unsafe gallery filename was accepted.\n";
            return 1;
        }
    }

    bool rejectedRelativeManagerRoot = false;
    try {
        (void)BrokerWritableDataRootFor(fs::path(L"relative"), programFiles, programFilesX86);
    } catch (const std::runtime_error&) {
        rejectedRelativeManagerRoot = true;
    }
    if (!rejectedRelativeManagerRoot) {
        std::cerr << "A relative Manager root was accepted.\n";
        return 1;
    }

    if (argc >= 3) {
        const auto junctionRoot = fs::u8path(argv[1]);
        const auto safeRoot = fs::u8path(argv[2]);
        bool rejectedJunctionParent = false;
        try {
            (void)BrokerEnsureDirectories(junctionRoot, {L"Broker", L"runtime"});
        } catch (const std::runtime_error&) {
            rejectedJunctionParent = true;
        }
        if (!rejectedJunctionParent) {
            std::cerr << "A Broker directory path followed a junction parent.\n";
            return 1;
        }

        const auto safeNestedPath = BrokerEnsureDirectories(safeRoot, {L"safe", L"nested"});
        if (safeNestedPath != safeRoot / L"safe" / L"nested" || !fs::is_directory(safeNestedPath)) {
            std::cerr << "A valid Broker data directory path was not created.\n";
            return 1;
        }

        const auto galleryRoot = BrokerEnsureDirectories(safeRoot, {L"Broker", L"gallery"});
        const auto galleryFile = galleryRoot / L"render.png";
        HANDLE file = CreateFileW(galleryFile.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
                                  FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file == INVALID_HANDLE_VALUE) {
            std::cerr << "The safe gallery fixture file could not be created.\n";
            return 1;
        }
        const BYTE marker = 0x41;
        DWORD written = 0;
        const bool wroteMarker = WriteFile(file, &marker, sizeof(marker), &written, nullptr) && written == sizeof(marker);
        CloseHandle(file);
        if (!wroteMarker || BrokerExistingGalleryFile(safeRoot, L"render.png") != galleryFile) {
            std::cerr << "A regular existing gallery file was not resolved safely.\n";
            return 1;
        }
        if (!BrokerExistingGalleryFile(junctionRoot, L"render.png").empty()) {
            std::cerr << "The gallery file resolver followed a child junction.\n";
            return 1;
        }

        bool rejectedTraversalComponent = false;
        try {
            (void)BrokerEnsureDirectories(safeRoot, {L"..", L"outside"});
        } catch (const std::runtime_error&) {
            rejectedTraversalComponent = true;
        }
        if (!rejectedTraversalComponent) {
            std::cerr << "A Broker data path accepted a traversal component.\n";
            return 1;
        }

        if (argc == 4) {
            const auto ancestorJunctionRoot = fs::u8path(argv[3]);
            bool rejectedAncestorJunction = false;
            try {
                (void)BrokerEnsureDirectories(ancestorJunctionRoot, {L"Broker", L"runtime"});
            } catch (const std::runtime_error&) {
                rejectedAncestorJunction = true;
            }
            if (!rejectedAncestorJunction) {
                std::cerr << "A Broker data path followed a junction in an ancestor directory.\n";
                return 1;
            }
            if (!BrokerExistingGalleryFile(ancestorJunctionRoot, L"render.png").empty()) {
                std::cerr << "The gallery file resolver followed an ancestor junction.\n";
                return 1;
            }
        }
    }

    std::cout << "broker_paths_smoke=passed\n";
    return 0;
}
