# Maya Win-Manager

> **Independent project.** Maya Win-Manager is not affiliated with or endorsed by [Project Maya](https://github.com/mw00/project-maya). It uses the upstream Maya Engine and provides a separate native Windows management application.

**Branch:** Dev | **Version:** 0.0.11 | **Maintainer:** DanielMarius

Update recovery, in-chat controls, paired devices and Android release verification are described in [Recovery, chat and mobile](docs/recovery-chat-mobile.md).

The optional `MayaPluginCatalog` repository sits beside `WinManager`. It supplies independently updated skill instructions, descriptions and reviewed HTTP MCP connector manifests. Built-in tool implementations remain in the Manager. Plugins/Skills groups Web, GitHub and Hugging Face controls. See the catalog README for the manifest format.

Companion and Android are experimental. Companion Settings offers optional Instant setup for a local CPU-only Qwen3 4B model, with a separate main-model thinking level and a **Continue on main** handoff. Setup downloads approximately 2.6 GB and verifies pinned hashes. On a Program Files installation, the model lives in the current user's local application data. Instant mode does not use Maya's GPU or replace its model. Latency depends on the CPU and prompt.

This branch is the active development line. Revisions may change frequently and are tested before promotion.

In Plugins/Skills, open Web, GitHub or Hugging Face to control each tool. The group switch must also be on. Green indicates enabled and yellow indicates disabled.

[GitHub releases](https://github.com/DanielMarius/MayaWinManager/releases) · [Project wiki](https://github.com/DanielMarius/MayaWinManager/wiki) · [Changelog](CHANGELOG.md) · [Requirements](REQUIREMENTS.md)

## What it does

Win-Manager is a native C++17 Windows x64 application for installing and managing Maya, running models, chatting with the native Maya Agent and optionally using Maya Broker for media generation. The Maya Engine remains a separate upstream process. The optional private Agent browser uses WebView2.

## Using the application

| Page | What to do |
| --- | --- |
| Chat | Select or create a conversation, choose a model and reasoning level, attach supported images or files, and send. Streaming answers, tool activity and expandable thoughts appear in the conversation. Vision requires a capable running model. |
| Monitor | Inspect live throughput, prefill, context, GPU and memory data, expert placement and recent requests. The Broker card shows its status when enabled. |
| Models | Browse installed profiles and the Maya catalog. Open a card for details, download a supported model and switch to its profile when ready. Switching can interrupt inference. |
| Settings | Save the Maya endpoint and Windows behavior. Engine options may require a controlled restart. The Settings menu also opens the pages below. |
| Plugins and skills | Inspect discovered skills, native tools and configured MCP connectors. Open a card's settings to view details and enable or disable it. Connectors require their own configuration and approval. |
| Companion | Choose a persona, response style and speech, show or hide the floating companion, and optionally schedule an idle task. Right-click the tray icon to wake a hidden companion. |
| Mobile | Choose Android or iOS. Android offers a temporary pairing QR and release-channel links. iOS is planned. |
| Usage | Review token usage and estimated savings. Edit model prices or restore built-in prices. |
| Chat defaults | Set reasoning, context, sampling and tool approvals. Configure local Whisper paths here. Open the Agent catalog to inspect tools, skills and connectors. |
| Connect your tools | Copy the API endpoint, manage the optional key override and configure trusted MCP servers. The override is stored in Windows Credential Manager. |
| Data | Review and manage local conversation data. Model weights are managed separately. |
| Broker | Run preflight, select Maya + Broker, manage compatible media assets and Hugging Face accounts, and open the artifact gallery. |
| About and updates | Read project credits and release notes, check Maya and Manager updates, and choose a Manager release channel. |

Maya Agent is integrated into the Manager. It includes web search and fetch, weather, private browser controls, workspace tools, optional Windows controls, public GitHub and Hugging Face tools, exported mail search, MCP connectors and portable skill instructions. Enable a capability in Settings → Plugins and skills. Mail access also needs a selected workspace containing EML files and asks for each call. Live mail accounts require a separately configured MCP connector. The Chat catalog gains tools and skills on Dev, then in approved Main releases. Availability and permissions vary by version. See [Agent, tools and skills](docs/wiki/Agent-tools-and-skills.md) and [Broker and gallery](docs/wiki/Broker-and-gallery.md).

### Voice and Android

Install [whisper.cpp](https://github.com/ggml-org/whisper.cpp) and a compatible Whisper model separately. In Chat defaults, select `whisper-cli.exe` and the model file, then save. The microphone button records locally and inserts a draft for review. The CPU path keeps GPU resources available for Maya. A local validation used the Windows x64 b5907 build and the multilingual base model. Runtime files and models are excluded from Git.

For spoken companion replies, optionally run `powershell -File .\tools\install-companion-voice.ps1` from the repository root, then restart Win-Manager. The script verifies pinned downloads and installs the English Kokoro voice under `runtime\voice\kokoro-v1`. Windows speech is used if the optional runtime is unavailable. In Settings → Companion, open the companion chat and select Voice for hands-free turns. Listening resumes after playback. Drag the character to save its position on that monitor.

Build the Android app with Android SDK 35, JDK 17 or newer and Gradle 8.14.2. From the repository root run `pwsh -File src/android/build-app.ps1 -Variant Debug`. The script places output in a new directory under `builds/` and verifies the APK signature. For a release, supply the keystore path, alias and passwords through the four `MAYA_ANDROID_*` environment variables described in [the Android build notes](docs/agent-0.0.10-research.md#android-packaging), then run the same command with `-Variant Release`. Keep signing material outside Git. Updates to an installed Android app require the same signing identity.

Enable Android pairing in Mobile, show the pairing QR and scan it in Maya Mobile. Manual pairing with the PC address, port, fingerprint and one-time code is also available. The bridge is off by default and accepts only private IPv4 LAN connections. Disable and re-enable it to issue a fresh single-use code. The Windows identity and API key persist, so existing paired devices remain authorized. Keep both devices on a trusted LAN and do not forward the port. To allow a paired phone to review pending agent tool calls, separately enable the mobile approval option in Mobile and save. Each call still requires a one-time decision. Android dictation sends audio over the pinned TLS connection to the PC's configured Whisper installation. A separate headless test package passed Keystore and bridge checks on a physical A51. The production UI and audio pipeline passed isolated emulator checks. Live microphone capture on the phone remains to be checked.

The Android client supports chat, thoughts, reasoning selection, images, live interruption and follow-up messages, dictation, skill toggles and a read-only model, monitor and usage overview. Long messages can be opened in pages. Plugin status is visible on the phone; tool permissions stay on the PC. Click the optional floating companion to expand its chat, type or dictate a message, or open full Chat. Close it or right-click to hide it. A bounded Windows microphone probe also reached the local Whisper process. Windows installation, Broker lifecycle and system settings remain on the PC. See [design and validation notes](docs/agent-0.0.10-research.md).

The Companion page provides ten portrait cards. Enable the companion and show it on the desktop, then use the controls beneath it for chat, voice and settings. The close button or right-click menu hides it to the system tray. Right-click its tray icon to wake it. Optional scheduled tasks run only while the Manager is open and the PC is idle. See [companion and pairing details](docs/companions-0.0.10.md) for voice, animation and artwork limitations.

## Install and build

GitHub Actions publishes unsigned x64 ZIP and installer packages for version tags. The Manager requires trusted local Authenticode signatures for its executables, so an unsigned download cannot run successfully as shipped. Read the signing policy below before installing. The published 0.0.9 and 1.0.9 ZIPs omit the starter skills. The installers include them, and future ZIPs will include them. For those ZIPs, copy the skills folder from the matching source tag beside MayaNative.exe. The installer defaults to Program Files\Maya\MayaWinManager and may require UAC. The Maya Engine is installed separately using the Manager's preflight and upstream setup.

For a local build, install Visual Studio 2022 C++ x64 tools and the Windows SDK, place the source under the Maya root and prepare your local code-signing certificate. Run **.\build.ps1 -CandidateOnly -KeepBuildScratch** to build a signed candidate without replacing a running Manager. Build Broker with **.\Broker\build.ps1 -CandidateOnly** when needed. See [Installation and building](docs/wiki/Installation-and-building.md) for details. The current locally signed executables are published directly in the WinManager directory. Open MayaNative.exe there to launch the latest Manager. The matching MayaManagerWorker.exe and MayaMobileBridge.exe belong beside it. The default production build publishes to this directory. Use -CandidateOnly only for staging and verify the signed outputs before publishing.

## Build storage

Builds are retained in the configured storage directory. On Daniel’s PC this is `D:\maya\WinManager\builds` through the ignored `local-data/build-storage.json`. Set `MAYA_WINMANAGER_BUILD_ROOT` to an absolute path to override it. Other machines default to `builds/` beside the source. Run `tools/build-retention.ps1` to count retained revision directories. Automatic deletion is disabled. A production build copies the latest signed Manager, Worker and Mobile Bridge beside the source. Broker runtime copies remain at their installed paths. See [builds/README.md](builds/README.md).

### Agent personalization

Chat Defaults provides separate user and agent card colors. Data shows saved agent memories with Edit and Delete controls. Edit SOUL.md on Data to set the agent name and response style for new agent requests. The per-user copy is stored with agent data and existing identities are backed up before editing. Plugins/Skills → Hooks & activity shows lifecycle attachment points and recent events from this Manager session. Tool arguments and results are excluded from the hook log. Broker is available under Settings.

## Code signing policy

Local builds use the self-signed **Maya Win-Manager Local Publisher** certificate. Build scripts sign the Manager, Worker and Broker and verify their signatures. The application requires a valid Authenticode signature and the matching certificate with a private key in the current user's Personal store. The build checks the certificate in the current user's Root and TrustedPublisher stores as well. Protect the private key and never commit or share it.

GitHub Actions has no signing key. Its ZIP and installer names include **unsigned**. A signed Git commit or tag does not sign a Windows executable. Local signing establishes trust only on machines where the certificate is explicitly trusted. It does not create public SmartScreen reputation. The in-app updater verifies the download digest and blocks an installer without a locally trusted Authenticode signature. Build and verify locally until a suitable trusted distribution is available.

For certificate preparation, exact build commands and signature checks, see [Code signing and Windows issues](docs/wiki/Code-signing-and-Windows-issues.md).

## Issues

- **Defender detection** may be genuine or a false positive. Check Protection history, source, SHA-256 and signature. Submit suspected false positives to [Microsoft Security Intelligence](https://www.microsoft.com/en-us/wdsi/filesubmission). Do not disable Defender or allow an unverified file.
- **Run anyway / Open File warning** depends on origin, reputation and policy. A self-signed file can still warn on another PC. See [Microsoft SmartScreen guidance](https://learn.microsoft.com/en-us/windows/apps/package-and-deploy/smartscreen-reputation).
- **Run as administrator / UAC** concerns privileges. The Manager uses an asInvoker manifest. Installing to Program Files may require approval even for a signed file.

Building reviewed source and signing locally gives you a signer you control. It does not guarantee no Defender alert, remove UAC or establish public reputation. Report reproducible problems in [GitHub Issues](https://github.com/DanielMarius/MayaWinManager/issues) with version, channel, Windows version, file hash, signature status and redacted logs. Never include tokens.

## Release workflow

VERSION uses v{main}.{dev}.{rev}. CHANNEL identifies dev or main. Dev releases are prereleases and Main releases are stable. REVISION tracks local build iterations. The former beta branch is retired. Tags use the numeric version without a channel suffix. Published tags are immutable. See [Release workflow](docs/wiki/Release-workflow.md) for promotion and verification.

The GitHub workflow runs on relevant code/build changes and release tags. Documentation-only commits do not start a build. Release tags produce unsigned Windows x64 artifacts. Local signing is a separate step. Generated builds and credentials stay outside the source history.
