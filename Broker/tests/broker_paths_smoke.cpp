#include "../src/broker_paths.h"
#include "../../src/config.h"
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
    if (BrokerPrivateRuntimeProfilePathFor(BrokerWritableDataRootFor(installed, programFiles, programFilesX86),
                                           L"maya-qwen.json") !=
            expectedUserData / L"Broker" / L"runtime" / L"maya-qwen.json" ||
        BrokerPrivateRuntimeProfilePathFor(BrokerWritableDataRootFor(x86Installed, programFiles, programFilesX86),
                                           L"maya-qwen.json") !=
            x86Installed / L"UserData" / L"Broker" / L"runtime" / L"maya-qwen.json" ||
        BrokerPrivateRuntimeProfilePathFor(BrokerWritableDataRootFor(developer, programFiles, programFilesX86),
                                           L"maya-qwen.json") !=
            developer / L"Broker" / L"runtime" / L"maya-qwen.json") {
        std::cerr << "The private Broker profile did not follow its writable data root.\n";
        return 1;
    }
    for (const auto* invalid : {L".", L"..", L"../outside.json", L"nested\\profile.json", L"C:\\outside.json"}) {
        bool rejectedProfileName = false;
        try {
            (void)BrokerPrivateRuntimeProfilePathFor(expectedUserData, invalid);
        } catch (const std::runtime_error&) {
            rejectedProfileName = true;
        }
        if (!rejectedProfileName) {
            std::cerr << "An unsafe private Broker profile filename was accepted.\n";
            return 1;
        }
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
            const auto profileRoot = fs::u8path(argv[1]);
            const auto externalRoot = fs::u8path(argv[2]);
            const auto writeProfile = [](const fs::path& path) {
                std::ofstream file(path, std::ios::binary);
                file << "{}";
                return file.good();
            };
            fs::create_directories(profileRoot / L"nested");
            const auto validProfile = profileRoot / L"maya-qwen.json";
            const auto nestedProfile = profileRoot / L"nested" / L"maya-nested.json";
            const auto brokerRuntimeDirectory = profileRoot / L"Broker" / L"runtime";
            fs::create_directories(brokerRuntimeDirectory);
            const auto brokerProfile = brokerRuntimeDirectory / L"maya-qwen.json";
            const auto outsideProfile = externalRoot / L"maya-outside.json";
            const auto junctionProfile = profileRoot / L"Broker" / L"maya-junction.json";
            const auto sharedSettings = profileRoot / L"maya-test.shared-settings.json";
            if (!writeProfile(validProfile) || !writeProfile(nestedProfile) || !writeProfile(brokerProfile) ||
                !writeProfile(outsideProfile) || !writeProfile(sharedSettings) ||
                !SamePath(ResolveMayaProfilePath(profileRoot, L"maya-qwen.json").wstring(),
                          fs::canonical(validProfile).wstring()) ||
                !MayaModelProfileFilename(L"maya-qwen.json") ||
                MayaModelProfileFilename(L"maya-test.shared-settings.json")) {
                std::cerr << "A Maya-discoverable model profile did not resolve inside its root.\n";
                return 1;
            }
            {
                std::ofstream file(validProfile, std::ios::binary | std::ios::trunc);
                file << R"({"model_name":"qwen-test","port":8123})";
                if (!file.good()) {
                    std::cerr << "The synthetic Maya model profile could not be written.\n";
                    return 1;
                }
            }
            const Configuration loadedProfile(profileRoot, validProfile, false);
            if (loadedProfile.model != L"qwen-test" || loadedProfile.port != 8123) {
                std::cerr << "Shared Maya configuration rejected a generic model profile.\n";
                return 1;
            }
            {
                std::ofstream file(brokerProfile, std::ios::binary | std::ios::trunc);
                file << R"({"model_name":"qwen-broker-test","port":8124})";
                if (!file.good()) {
                    std::cerr << "The synthetic private Broker profile could not be written.\n";
                    return 1;
                }
            }
            const Configuration loadedBrokerProfile(profileRoot, brokerProfile, false, brokerRuntimeDirectory);
            if (loadedBrokerProfile.model != L"qwen-broker-test" || loadedBrokerProfile.port != 8124 ||
                !SamePath(ResolveMayaProfilePath(profileRoot, brokerProfile, brokerRuntimeDirectory).wstring(),
                          fs::canonical(brokerProfile).wstring())) {
                std::cerr << "The explicitly trusted private Broker runtime profile did not resolve.\n";
                return 1;
            }
            const auto rejectedProfile = [&](const fs::path& path) {
                try { (void)ResolveMayaProfilePath(profileRoot, path); }
                catch (const std::exception&) { return true; }
                return false;
            };
            const auto rejectedFromBrokerRuntime = [&](const fs::path& path) {
                try { (void)ResolveMayaProfilePath(profileRoot, path, brokerRuntimeDirectory); }
                catch (const std::exception&) { return true; }
                return false;
            };
            if (!rejectedProfile(nestedProfile) || !rejectedProfile(outsideProfile) ||
                !rejectedProfile(junctionProfile) || !rejectedProfile(profileRoot / L"settings.json") ||
                !rejectedProfile(sharedSettings) || !rejectedFromBrokerRuntime(nestedProfile) ||
                !rejectedFromBrokerRuntime(outsideProfile) || !rejectedFromBrokerRuntime(junctionProfile) ||
                !rejectedFromBrokerRuntime(sharedSettings)) {
                std::cerr << "A nested, external, junctioned, or non-model profile path was accepted.\n";
                return 1;
            }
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
