# Maya Win-Manager

**Version:** 0.0.3

**Maintainer:** DanielMarius

## What is Project Maya?

[Project Maya](https://github.com/mw00/project-maya) is the open-source local AI runtime that this Manager controls. Maya runs supported AI models on your own computer and provides the inference engine, browser chat and monitoring pages, and an OpenAI- and Anthropic-compatible API. Maya Win-Manager is a separate native Windows application for managing a Maya installation; it is not the Maya engine itself.

Maya Win-Manager is a native C++17, Win32 x64 desktop application for operating a Maya-XS installation on Windows. It recreates Maya’s management screens as native Windows UI and adds Windows controls. It does not embed Maya’s web app, WebView, Electron, or another browser runtime.

## Run

Keep MayaNative.exe and MayaManagerWorker.exe together in the repository root. Double-click MayaNative.exe. The file properties show the current Win-Manager version. It runs as the signed-in user and does not request administrator elevation.

For engine lifecycle controls, run Maya at the same Windows integrity level as Win-Manager. A standard-user Manager can display and use Maya's API while an elevated engine is running, but Windows may prevent it from terminating or replacing that elevated process.

The Manager searches parent directories for the Maya-XS root markers maya.py and serve\web. It reads installed model profiles from that root. Keep the Worker beside the Manager executable; the Manager starts it as a hidden helper for engine lifecycle and update operations.

The Maya engine remains a separate process. Starting or closing the Manager does not by itself start or stop Maya.

## Build

Requirements:

- Windows x64
- Visual Studio 2022 C++ build tools and Windows SDK
- The Manager folder placed under the Maya-XS root

From PowerShell in this folder, run:

```powershell
.\build.ps1
```

The build compiles the native Manager and Worker with the static MSVC runtime, embeds the Maya and DeepSeek icons, embeds the standard-user execution manifest and version metadata, checks that both outputs are x64, and writes the current executables directly beside this README. Compiler scratch is temporary. If replacing existing executables, the script first makes and verifies timestamped backups.

Pass the -KeepBuildScratch switch to retain compiler diagnostics instead of removing the scratch directory.

The one vendored build dependency is nlohmann/json 3.12.0, included under src/third_party/nlohmann with its MIT license. The executable uses Windows system libraries; it does not bundle Python, model weights, CUDA, a browser, or third-party DLLs.

## What it does

- Native Chat, Monitor, Models, Settings, Savings, Connect Your Tools, About, and update pages.
- Maya profile selection, server controls, model switching, status and update preflight.
- Streaming responses, reasoning display, image attachments, and request monitoring.
- Optional Maya-only C++ Broker controls, Hugging Face media assets, an artifact gallery, and gallery-to-Chat attachments.
- Windows startup and compact-controller options.
- A companion Worker for Maya engine operations.

Maya’s own web app and its engine implementation remain in the Maya-XS repository. Manager source and binaries are maintained separately here.

## Local data and network behavior

- Chat history is stored under %LOCALAPPDATA%\MayaXS\WinManager\chats.
- An optional API-key override is saved in Windows Credential Manager under MayaXS.NativeManager.ApiKey; it is sent to the Maya host configured by the selected profile.
- Maya profiles and model files stay in Maya-XS and are not part of this repository.
- The Manager connects to the configured Maya endpoint and to GitHub when checking project updates. Additional destinations are used only when a user selects a feature that needs them.
- Enabling “Add when Windows starts” writes a per-user Windows Run entry. Turn the setting off before uninstalling to remove that entry; then close the Manager and remove this folder.

## Development branches

Work on dev. The production main branch contains only the current version at the repository root; version-named build directories stay off main. Signed release tags and downloadable archives point to the current release.

## Code signing policy

The v0.0.3 binaries are **not Authenticode-signed**. GPG-signed Git commits and tags do not sign Windows executables. No signing key, certificate, or signing token belongs in this repository.

We are evaluating SignPath Foundation’s free open-source program. Its published conditions include an OSI-approved license, active maintenance, a published release, documented functionality, source-verifiable builds, MFA for repository and SignPath accounts, defined author/reviewer/approver roles, and manual approval for each signing request. Its GitHub trusted-build integration requires a GitHub-hosted Actions workflow. If accepted, the signing policy and publisher wording will be updated before a signed release. The Foundation’s certificate identifies SignPath Foundation as publisher, not DanielMarius.

References: [SignPath Foundation conditions](https://signpath.org/terms), [SignPath GitHub trusted-build documentation](https://docs.signpath.io/trusted-build-systems/github), and [SignPath signing workflow](https://docs.signpath.io/signing-code).
