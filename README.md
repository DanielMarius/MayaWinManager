# Maya Win-Manager

**Version:** 0.0.8-dev (in development, Rev 48)

## Win-Manager updates

The About and Updates page checks the selected **Main**, **Beta**, or **Dev** GitHub release channel on startup. A magenta dot marks an available Win-Manager release. Select **Update** to download the x64 installer and verify its size and SHA-256 digest against GitHub release metadata before Windows opens it. The installer updates Win-Manager only; Maya and Broker keep running. On Program Files installs Windows may show its normal UAC prompt. The installer reopens Win-Manager non-elevated after it finishes.

The channel choice is saved for the current Windows user. Main always points to the latest stable release; Beta and Dev use their corresponding prerelease tags. A source/development build is intentionally not replaced in place; install a packaged release under `Maya\\MayaWinManager` to use in-app self-update.

**Maintainer:** DanielMarius

**Release notes:** [CHANGELOG.md](CHANGELOG.md) · [Latest Win-Manager release](https://github.com/DanielMarius/MayaWinManager/releases/latest)

**Dependencies and package requirements:** [REQUIREMENTS.md](REQUIREMENTS.md)

## What is Project Maya?

[Project Maya](https://github.com/mw00/project-maya) is the open-source local AI runtime that this Manager controls. Maya runs supported AI models on your own computer and provides the inference engine, browser chat and monitoring pages, and an OpenAI- and Anthropic-compatible API. Maya Win-Manager is a separate native Windows application for managing a Maya installation; it is not the Maya engine itself.

Maya Win-Manager is a native C++17 Windows x64 desktop application. It recreates Maya's management screens as native Windows UI and adds Windows controls. The optional Maya Agent browser runs in a separate WebView2 window. The Manager UI does not embed Maya's web app.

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

GitHub Actions runs 11 offline Broker smoke checks and three native Manager regression fixtures, then builds the unsigned Windows x64 Manager, Worker, Broker, portable ZIP, and Inno Setup installer. Build and offline checks run on relevant code/build/installer/version/license/workflow changes; documentation-only commits do not start a build. ZIP/installer packaging runs only on `v*` tags or an explicit manual workflow request. Hosted outputs are workflow artifacts, not commits or automatic GitHub Releases. Generated `builds/ci/` files stay on the hosted runner and are not committed to either source branch. The installer defaults to %ProgramFiles%\Maya\MayaWinManager and starts the Manager with the original user's non-elevated credentials. Artifacts are unsigned for Authenticode; no signing key or certificate is stored in CI.

The build uses vendored nlohmann/json 3.12.0 and the Microsoft WebView2 SDK. The build downloads the pinned SDK package from NuGet and verifies its SHA-256 hash before linking the static x64 loader. Set `MAYA_WEBVIEW2_NUPKG` to a matching local package for offline builds. The optional Agent browser requires the WebView2 Evergreen Runtime on the user's PC. The Manager itself opens without it. Python, model weights, CUDA and the browser runtime are not bundled.

## What it does

- Native Chat, Monitor, Models, Settings, Usage, Connect Your Tools, About, and update pages.
- Maya profile selection, server controls, model switching, status and update preflight.
- Streaming responses, reasoning display, image attachments, video playback, and request monitoring.
- Optional Maya-only C++ Broker controls, Hugging Face model assets, a media-artifact gallery, and gallery-to-Chat attachments.
- Windows startup and compact-controller options.
- A companion Worker for Maya engine operations and optional package installation.

Maya's own web app and its engine implementation remain in the Project Maya repository. Manager source and binaries are maintained separately here.

## Maya Agent

Maya Agent is Maya Win-Manager's native C++ agent harness. It uses the model selected in Maya for inference and Maya Vision for image/video input; it does not install or launch DeepSeek Harness, Hermes, Node.js, Python, or another copy of model weights. The Manager owns the agent loop, tool approvals, streaming, and session UI. Maya Broker supplies the optional media-generation and artifact lane.

Built-in web search uses the official Project Maya release API for matching release questions and prioritizes dated Bing RSS results for news. General searches can use configured Tavily, Brave or SearXNG, the keyless You.com MCP endpoint, Bing RSS and DuckDuckGo as fallbacks. Provider availability and quotas can change. Searches run under the Chat Defaults approval policy. API keys are stored in Windows Credential Manager. The native `web_fetch` tool reads public HTTPS pages and validates each redirect. The private browser supports navigation, snapshots, approved clicks and typing, and screenshots when Maya Vision is available. It is signed out, blocks downloads and pop-ups, and disables page JavaScript. Some dynamic sites will not work. Treat all returned page content as untrusted.

Maya Agent supports portable `SKILL.md` instructions. The repository includes starter skills for web research, browser MCP use, Maya vision, and Broker media. Use **Agent tools** in Chat Defaults to import a local skill folder; imported skills remain disabled until enabled. The Manager copies `SKILL.md` and bounded text documents from `references/` into per-user Maya data, loads descriptions first, and reads instructions or references only after the model requests them and the user approves. It does not copy or execute scripts, binaries, or other skill assets. Skill text is untrusted guidance and cannot change tool permissions.

When Maya Broker is ready, enable **Broker MCP tools** in Chat Defaults to add its `media_catalog` and `media_generation` tools to Maya Agent. The Manager calls Broker's local JSON-RPC endpoint directly; each call uses the same one-time approval gate. Catalog inspection and media generation can temporarily unload and reload Maya. When Maya Vision is enabled, Broker's returned image is included in the next Maya model turn as image input. With Vision off, the Agent receives the artifact description and gallery result as text.

Maya Agent's native catalog includes stdio and Streamable HTTP MCP connectors. Import the standard `mcpServers` configuration, inspect the discovered tools, then explicitly enable a server; calls use server-qualified names and the same per-call approval path. This is the compatibility boundary for Drakula, Hermes, and other MCP tools, including browser or external vision tools when a connected server actually advertises them. The Manager does not guess aliases such as `browser_c`, run another agent's JavaScript/Python harness, or load arbitrary plugin DLLs. External MCP servers may have their own runtime requirements; built-in Maya Agent does not require DeepSeek Harness, Hermes, Node.js, or Python. The plugin catalog is local and curated; an online marketplace that downloads executable plugins is not included.

The Usage page combines Maya's token usage and request-source view with the existing savings and pricing cards. Chat defaults uses segmented preset and reasoning controls, and the composer stays native, compact, and docked at the bottom of Chat.

## Maya + Broker mode

Maya-only remains the default. Start uses Project Maya's normal runtime unless you select Maya + Broker. To opt in, open the Broker page, run its preflight, then enable Broker. The Broker starts a private Maya session and keeps the configured API address available while routing Maya requests to its private loopback endpoint.

Broker uses the same `maya-*.json` model profiles discovered by Win-Manager; it is not limited to the currently installed DeepSeek profiles. Profiles must be JSON files directly inside the selected Maya root. The Manager and Broker reject nested, outside-root, and junction-escaped profile paths.

Maya receives `media_catalog` and `media_generation` through its own MCP support. Before a catalog or media job, Broker checks that Maya is idle. It unloads a loaded model when needed, uses the native `stable-diffusion.cpp` backend with compatible installed model files, saves generated output in the gallery, and restores Maya's prior model-loaded state and selected profile. It does not move or delete existing Maya models. A `.safetensors` extension alone does not make a file compatible with a media recipe.

Hugging Face accounts are stored through Windows Credential Manager. Browse repositories and choose compatible files to download; tokens are not written to repository configuration or logs, and are not forwarded to CDN/storage redirect hosts. Local safetensors and other Maya model files remain in place.

The Broker does not save Maya's active in-memory KV cache. Its private Maya profile enables `MAYA_DS4_SLOT_KEEP=1`, which may restore matching DeepSeek conversation slots from disk after a reload. During Maya's own MCP call, the still-running Maya API server retains the in-flight transcript in memory and prepares a new prompt after the tool returns; the KV is rebuilt, not resumed. Restarting Maya's API server before the tool returns loses that pending turn. Direct API clients must keep and replay their own message history. Generated media appears in the gallery. If the previously loaded Maya model reports vision enabled, Broker can review a generated still or sample the first, middle, and final JPEG frames from a generated AVI/MJPEG video in a separate local vision request; the textual description is returned through MCP, while the original tool result still does not deliver image pixels to Maya's turn. To have Maya inspect a gallery image directly in a later turn, attach that image to Chat.

## Local data and network behavior

- Chat history is stored under %LOCALAPPDATA%\MayaXS\WinManager\chats.
- An optional API-key override is saved in Windows Credential Manager under MayaXS.NativeManager.ApiKey; it is sent to the Maya host configured by the selected profile.
- Maya profiles and model files stay in the selected Maya installation folder and are not part of this repository.
- The Manager connects to the configured Maya endpoint and to GitHub when checking project updates. Additional destinations are used only when a user selects a feature that needs them.
- Enabling “Add when Windows starts” writes a per-user Windows Run entry. Turn the setting off before uninstalling to remove that entry; then close the Manager and remove this folder.

## Development branches

Release versioning is `0.0.0` for the reserved baseline, `0.0.x` for Dev (starting at `0.0.1`), `0.x.0` for Beta (starting at `0.1.0`), and `1.x.x` for stable Main (starting at `1.0.0`). Work on `dev`; generated build output stays under the local, ignored `builds/` directory and is never committed to `main`. The production `main` branch contains release source and supporting files at the repository root. GPG-signed release tags and downloadable packages point to the current release.

## Code signing policy

GitHub Actions packages are unsigned for Authenticode. A launchable local build must be signed with the self-signed certificate “Maya Win-Manager Local Publisher”. At startup, Win-Manager fails closed unless `MayaNative.exe` and its sibling `MayaManagerWorker.exe` have valid Authenticode signatures and the matching signer certificate is installed in the current user's Personal certificate store with its private key. The local build script signs both files. The native Broker build uses the same local certificate; Worker verifies the Broker signature before every invocation, and Broker verifies its own signature at entry. Unsigned CI packages are packaging artifacts only and must not be launched directly. The certificate is trusted only on machines where it has been explicitly installed. A self-signed certificate does not establish SmartScreen reputation on other PCs, and Windows may still show an unknown-app warning there. Git commits and tags are separately signed with DanielMarius's GPG key. No signing private key or certificate is stored in this repository.

Win-Manager uses an `asInvoker` manifest for ordinary launch. Authenticode signing does not suppress UAC for operations that need administrator access, such as installing or updating under Program Files or provisioning protected folders. Those Windows prompts are separate from the unsigned/unknown-publisher warning.

The project has not been accepted by SignPath Foundation and does not claim Foundation signing. If a trusted public signing service becomes available, release signing and publisher wording will be updated before claiming that trust.

References: [SignPath Foundation conditions](https://signpath.org/terms), [SignPath GitHub trusted-build documentation](https://docs.signpath.io/trusted-build-systems/github), and [SignPath signing workflow](https://docs.signpath.io/signing-code).
