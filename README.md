# Maya Win-Manager

**Version:** 0.0.4

**Maintainer:** DanielMarius

**Release notes:** [CHANGELOG.md](CHANGELOG.md) · [Latest Win-Manager release](https://github.com/DanielMarius/MayaWinManager/releases/latest)

**Dependencies and package requirements:** [REQUIREMENTS.md](REQUIREMENTS.md)

## What is Project Maya?

[Project Maya](https://github.com/mw00/project-maya) is the open-source local AI runtime that this Manager controls. Maya runs supported AI models on your own computer and provides the inference engine, browser chat and monitoring pages, and an OpenAI- and Anthropic-compatible API. Maya Win-Manager is a separate native Windows application for managing a Maya installation; it is not the Maya engine itself.

Maya Win-Manager is a native C++17 Windows x64 desktop application. It recreates Maya's management screens as native Windows UI and adds Windows controls. It does not embed Maya's web app, WebView, Electron, or another browser runtime.

## Run

Keep MayaNative.exe and MayaManagerWorker.exe together in the repository root. Double-click MayaNative.exe. The file properties show the current Win-Manager version. The Manager runs as the signed-in user and does not request administrator elevation.

For engine lifecycle controls, run Maya at the same Windows integrity level as Win-Manager. A standard-user Manager can display and use Maya's API while an elevated engine is running, but Windows may prevent it from terminating or replacing that elevated process.

The Manager searches parent directories for the Maya checkout markers maya.py and serve\web. It reads installed model profiles from that root. Keep the Worker beside the Manager executable; the Manager starts it as a hidden helper for engine lifecycle and update operations.

The Maya engine remains a separate process. Starting or closing the Manager does not by itself start or stop Maya.

## Install Maya

When Maya is not installed, open About and updates and run the install preflight. The Maya setup flow fetches current Project Maya source, offers a destination folder, defaults to %ProgramFiles%\Maya, runs Project Maya's own hardware/toolchain check, then hands setup to the upstream START-MAYA.bat flow. Maya creates its private Python environment and builds its engine there. The Manager is installed separately under MayaWinManager inside the selected Maya root. The upstream setup may ask before downloading a model and can take a long time.

Win-Manager itself stays non-elevated. If the selected Program Files folder needs write access, only the small folder-provisioning helper requests elevation. The existing Maya checkout and model files are left untouched when installing into a separate destination.

## Optional Comfy Desktop package

The Broker's native media backend does not require ComfyUI. Broker > Packages offers Comfy Desktop as a separate optional app: it checks for Windows 10 or later, x64, and enough staging space, and reports detected display hardware. A dedicated GPU is recommended but not required; Comfy Desktop's own setup detects the hardware and offers the available local build choices. Win-Manager downloads the official installer and verifies its Authenticode chain and publisher before opening it. Comfy's first local build needs at least 4.85 GB at the location selected in its setup, and models need additional storage. Win-Manager does not bundle ComfyUI or silently start it.

## Build

Requirements:

- Windows x64
- Visual Studio 2022 C++ build tools and Windows SDK
- The Manager folder placed under the selected Maya root (the normal install layout is Maya\MayaWinManager)

Run build.ps1 from PowerShell in this folder. Manager build scratch and Broker outputs are kept under the ignored `builds/` directory; production Manager binaries remain beside this README.

The build compiles the native Manager and Worker with the static MSVC runtime, embeds the Maya and DeepSeek icons, embeds the standard-user execution manifest and version metadata, checks that both outputs are x64, and writes the current executables directly beside this README. If replacing existing executables, the script first makes and verifies timestamped backups.

Pass the -KeepBuildScratch switch to retain compiler diagnostics under `builds/WinManager`. The Worker links Windows URLMon and trust libraries for the optional Comfy Desktop package check and verified installer handoff.

GitHub Actions runs 11 offline Broker smoke checks and three native Manager regression fixtures, then builds the unsigned Windows x64 Manager, Worker, Broker, portable ZIP, and Inno Setup installer. It runs on dev and main only when build, source, installer, version, license, or workflow files change; documentation-only commits do not start a build. Hosted outputs are workflow artifacts, not commits or automatic GitHub Releases. Generated builds/ci/ files stay on the hosted runner and are not committed to either source branch. The installer defaults to %ProgramFiles%\Maya\MayaWinManager and starts the Manager with the original user's non-elevated credentials. Artifacts are unsigned for Authenticode; no signing key or certificate is stored in CI.

The one vendored build dependency is nlohmann/json 3.12.0, included under src/third_party/nlohmann with its MIT license. The executables use Windows system libraries; they do not bundle Python, model weights, CUDA, a browser, or third-party DLLs.

## What it does

- Native Chat, Monitor, Models, Settings, Savings, Connect Your Tools, About, and update pages.
- Maya profile selection, server controls, model switching, status and update preflight.
- Streaming responses, reasoning display, image attachments, video playback, and request monitoring.
- Optional Maya-only C++ Broker controls, Hugging Face model assets, a media-artifact gallery, and gallery-to-Chat attachments.
- Windows startup and compact-controller options.
- A companion Worker for Maya engine operations and optional package installation.

Maya's own web app and its engine implementation remain in the Project Maya repository. Manager source and binaries are maintained separately here.

## Local data and network behavior

- Chat history is stored under %LOCALAPPDATA%\MayaXS\WinManager\chats.
- An optional API-key override is saved in Windows Credential Manager under MayaXS.NativeManager.ApiKey; it is sent to the Maya host configured by the selected profile.
- Maya profiles and model files stay in Maya-XS and are not part of this repository.
- The Manager connects to the configured Maya endpoint and to GitHub when checking project updates. Additional destinations are used only when a user selects a feature that needs them.
- Enabling “Add when Windows starts” writes a per-user Windows Run entry. Turn the setting off before uninstalling to remove that entry; then close the Manager and remove this folder.

## Development branches

Work on dev. Generated build output is kept under the local, ignored `builds/` directory and is never committed to `main`. The production main branch contains only release source and supporting files at the repository root. GPG-signed release tags and downloadable packages point to the current release.

## Code signing policy

The v0.0.4 distribution ZIP and installer produced by GitHub Actions are unsigned for Authenticode. A local development build may be signed with the self-signed certificate “Maya Win-Manager Local Publisher”; that signature is trusted only on machines where the certificate has been explicitly installed and may still trigger SmartScreen or an unknown-publisher prompt elsewhere. Git commits and tags are separately signed with DanielMarius's GPG key. No signing private key or certificate is stored in this repository.

The project has not been accepted by SignPath Foundation and does not claim Foundation signing. If a trusted public signing service becomes available, release signing and publisher wording will be updated before claiming that trust.

References: [SignPath Foundation conditions](https://signpath.org/terms), [SignPath GitHub trusted-build documentation](https://docs.signpath.io/trusted-build-systems/github), and [SignPath signing workflow](https://docs.signpath.io/signing-code).
