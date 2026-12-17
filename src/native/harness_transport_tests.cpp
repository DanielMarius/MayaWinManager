#include "harness_sidecar.h"
#include "harness_chat.h"
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <system_error>

// Each fixture file is new. Windows security scanning can briefly hold a
// just-created directory or file, so retry transient sharing/access failures.
static void WriteFixtureFile(const std::filesystem::path &path, const std::string &contents)
{
    HANDLE file = INVALID_HANDLE_VALUE;
    DWORD error = ERROR_SUCCESS;
    for (int attempt = 0; attempt < 8; ++attempt)
    {
        file = CreateFileW(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_NEW,
                           FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file != INVALID_HANDLE_VALUE) break;
        error = GetLastError();
        if (error != ERROR_SHARING_VIOLATION && error != ERROR_ACCESS_DENIED) break;
        Sleep(50 * (attempt + 1));
    }
    if (file == INVALID_HANDLE_VALUE)
        throw std::runtime_error("Could not create fixture file " + path.u8string() + ": " +
                                 std::system_category().message(error));
    DWORD written = 0;
    const bool ok = WriteFile(file, contents.data(), static_cast<DWORD>(contents.size()), &written, nullptr) &&
                    written == contents.size();
    error = ok ? ERROR_SUCCESS : GetLastError();
    CloseHandle(file);
    if (!ok) throw std::runtime_error("Could not write fixture file " + path.u8string() + ": " +
                                      std::system_category().message(error));
}

static void Expect(bool condition, const char *message)
{
    if (!condition) throw std::runtime_error(message);
}

static void ExpectInvalid(const std::function<void()> &fn, const char *message)
{
    bool threw = false;
    try { fn(); } catch (const std::exception &) { threw = true; }
    Expect(threw, message);
}

static void WriteRuntimeLayout(const std::filesystem::path &root)
{
    const auto node = root / L"node" / L"node-v26.14.0-win-x64" / L"node.exe";
    const auto cli = root / L"harness" / L"node_modules" / L"@deepseek-ai" / L"dsh" / L"lib" / L"bin.js";
    std::error_code ec;
    std::filesystem::create_directories(node.parent_path(), ec);
    Expect(!ec, "could not create fixture Node runtime directory");
    std::filesystem::create_directories(cli.parent_path(), ec);
    Expect(!ec, "could not create fixture Harness CLI directory");
    WriteFixtureFile(node, "layout-only fixture");
    WriteFixtureFile(cli, "layout-only fixture");
}

static void WritePinnedRuntimeMetadata(const std::filesystem::path &root)
{
    const auto pluginPath = root / L"harness" / L"node_modules" / L"dsh-web-search-plugin" / L"package.json";
    std::error_code ec;
    std::filesystem::create_directories(pluginPath.parent_path(), ec);
    Expect(!ec, "could not create fixture web-search plugin directory");
    WriteFixtureFile(pluginPath, Json{{"version", HarnessPinnedWebSearchPluginVersion}}.dump());
    Json manifest = {
        {"schema", 1},
        {"nodeVersion", HarnessPinnedNodeVersion},
        {"nodeArchiveSha256", HarnessPinnedNodeArchiveSha256},
        {"nodeExeSha256", HarnessPinnedNodeExeSha256},
        {"harnessCliVersion", HarnessPinnedCliVersion},
        {"harnessCliEntrySha256", HarnessPinnedCliEntrySha256},
        {"harnessWebSearchPluginVersion", HarnessPinnedWebSearchPluginVersion},
        {"harnessPackageLockSha256", HarnessPinnedPackageLockSha256},
        {"installScripts", "disabled"}
    };
    WriteFixtureFile(root / L"runtime-manifest.json", manifest.dump());
}

static void VerifyRuntimeLayoutSelection()
{
    namespace fs = std::filesystem;
    const auto fixtureRoot = fs::temp_directory_path() /
        (L"mwm-harness-" + std::to_wstring(GetCurrentProcessId()) + L"-" +
         std::to_wstring(GetTickCount64()));
    std::error_code ec;
    const bool created = fs::create_directory(fixtureRoot, ec);
    Expect(created && !ec, "could not create a new isolated Harness layout fixture root");

    const auto installedMaya = fixtureRoot / L"installed" / L"Maya";
    const auto installedManager = installedMaya / L"MayaWinManager";
    const auto installedRuntime = installedManager / L"Harness";
    WriteRuntimeLayout(installedRuntime);
    WritePinnedRuntimeMetadata(installedRuntime);
    HarnessRuntimeFiles files;
    Expect(FindHarnessRuntimeFiles(installedManager, installedMaya, files),
           "packaged Harness runtime was not discovered beside the installed Manager");
    Expect(files.root == installedRuntime,
           "installed Manager did not prefer its packaged Harness runtime");

    const auto repoMaya = fixtureRoot / L"repository" / L"Maya";
    const auto repoManager = fixtureRoot / L"repository" / L"Manager";
    const auto repoRuntime = repoMaya / L"WinManager" / L"Harness";
    WriteRuntimeLayout(repoRuntime);
    WritePinnedRuntimeMetadata(repoRuntime);
    Expect(FindHarnessRuntimeFiles(repoManager, repoMaya, files),
           "repository Harness runtime fallback was not discovered");
    Expect(files.root == repoRuntime,
           "repository Harness runtime fallback resolved to the wrong directory");

    const auto stagedMaya = fixtureRoot / L"staged" / L"Maya";
    const auto stagedManager = fixtureRoot / L"staged" / L"Manager";
    const auto stagedRuntime = stagedMaya / L"WinManager" / L"builds" / L"Harness";
    WriteRuntimeLayout(stagedRuntime);
    const auto versionedStagedRuntime = stagedRuntime.parent_path() / L"Harness-0.0.7-dev-fixture";
    WriteRuntimeLayout(versionedStagedRuntime);
    WritePinnedRuntimeMetadata(versionedStagedRuntime);
    Expect(FindHarnessRuntimeFiles(stagedManager, stagedMaya, files),
           "staged Harness runtime fallback was not discovered");
    Expect(files.root == versionedStagedRuntime,
           "staged Harness discovery did not skip the stale unpinned folder for the versioned runtime");

    const fs::path localAppData(L"C:\\Users\\Fixture\\AppData\\Local");
    const auto harnessHome = HarnessUserDataHome(localAppData);
    Expect(harnessHome == localAppData / L"MayaXS" / L"WinManager" / L"DeepSeekHarness",
           "Harness profile/session home is not scoped to the signed-in user's LocalAppData");
    Expect(HarnessNodePathForIntegrity(files.node, harnessHome, SECURITY_MANDATORY_LOW_RID) ==
               harnessHome / L"runtime" / L"node-v26.14.0-14c768f33959dd56" / L"node.exe",
           "low-integrity packaged Node is not routed to the user-data runtime cache");
    Expect(HarnessNodePathForIntegrity(files.node, harnessHome, SECURITY_MANDATORY_MEDIUM_RID) == files.node,
           "normal-integrity packaged Node was needlessly copied into user data");

    const auto webProfile = fixtureRoot / L"user-data" / L"profiles" / L"web";
    fs::create_directories(webProfile, ec);
    Expect(!ec, "could not create fixture Harness web profile directory");
    HarnessEnsureWebProfileBootstrapFiles(webProfile);
    Json manifest;
    {
        std::ifstream input(webProfile / L"package.json", std::ios::binary);
        Expect(static_cast<bool>(input), "Harness web profile manifest was not initialized");
        input >> manifest;
    }
    Expect(manifest.is_object() && manifest.value("name", std::string()) == "dsh-profile-web" &&
               manifest.contains("dsh") && manifest["dsh"].is_object() &&
               manifest["dsh"].contains("profile") && manifest["dsh"]["profile"].is_object() &&
               manifest["dsh"]["profile"].contains("bundles") &&
               manifest["dsh"]["profile"]["bundles"] ==
                   Json::array({"@deepseek-ai/dsh-base", "@deepseek-ai/dsh-web-app"}),
           "Harness web profile manifest does not match the official template");
    {
        std::ofstream patch(webProfile / L"cordis.patch.yml", std::ios::binary | std::ios::trunc);
        patch << "# user-owned profile patch\n[]\n";
        Expect(static_cast<bool>(patch), "could not write fixture user-owned profile patch");
    }
    HarnessEnsureWebProfileBootstrapFiles(webProfile);
    {
        std::ifstream patch(webProfile / L"cordis.patch.yml", std::ios::binary);
        const std::string content((std::istreambuf_iterator<char>(patch)), std::istreambuf_iterator<char>());
        Expect(content == "# user-owned profile patch\n[]\n",
               "Harness profile initialization overwrote an existing user patch");
    }
    const Json safeHealth = HarnessChatHealthSnapshot(Json());
    Expect(safeHealth.is_object() && safeHealth.value("model", std::string()).empty() &&
               !safeHealth.value("images", true),
           "Harness Chat did not normalize a null health response before reading fields");
}

int main()
{
    try
    {
        const auto line = HarnessFindLaunchUrl("dsh web: http://127.0.0.1:3080/?token=abc-123._~\r\n");
        const auto launch = ParseHarnessLaunchUrl(line);
        Expect(launch.port == 3080 && launch.token == "abc-123._~", "local DSH launch URL parsed incorrectly");

        const auto cookie = HarnessCookiePairFromSetCookie(
            "dsh-auth-aB_123=v1.abc.def; Max-Age=2592000; HttpOnly; SameSite=Strict");
        Expect(cookie == "dsh-auth-aB_123=v1.abc.def", "DSH cookie attributes were not safely removed");

        Expect(HarnessFindLaunchUrl("Harness ready on 127.0.0.1:3080") == "",
               "untrusted non-URL startup text was treated as a launch credential");
        Expect(HarnessSafeStartupDiagnostic("Error: the Web profile could not load its default bundle.\r\n") ==
                   "Error: the Web profile could not load its default bundle.",
               "safe Harness startup errors were discarded");
        Expect(HarnessSafeStartupDiagnostic("dsh web: http://127.0.0.1:3080/?token=do-not-show") == "",
               "Harness startup diagnostics exposed the launch credential");
        Expect(HarnessSafeStartupDiagnostic("Error: authorization token=do-not-show") == "",
               "Harness startup diagnostics exposed credential-bearing output");
        ExpectInvalid([] { ParseHarnessLaunchUrl("http://example.com:3080/?token=abc"); },
                      "non-loopback Harness URL was accepted");
        ExpectInvalid([] { ParseHarnessLaunchUrl("http://127.0.0.1:0/?token=abc"); },
                      "port zero was accepted");
        ExpectInvalid([] { ParseHarnessLaunchUrl("http://127.0.0.1:3080/?token=abc&host=remote"); },
                      "additional launch query parameters were accepted");
        ExpectInvalid([] { ParseHarnessLaunchUrl("http://127.0.0.1:3080/?token=abc%0d%0aX: y"); },
                      "escaped token injection was accepted");
        ExpectInvalid([] { HarnessCookiePairFromSetCookie("session=not-dsh; HttpOnly"); },
                      "non-DSH cookie was accepted");
        ExpectInvalid([] { HarnessCookiePairFromSetCookie("dsh-auth-test=bad\r\nInjected: yes"); },
                      "cookie header injection was accepted");

        VerifyRuntimeLayoutSelection();

        std::cout << "Harness local auth, transport, installed-runtime layout, and per-user path fixtures passed.\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
