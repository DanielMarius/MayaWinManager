# Maya Win-Manager and Broker requirements

This document separates requirements for the native Manager, the Maya engine, and optional media runtimes. The Broker must not treat an optional media package as a Maya prerequisite.

## Maya Win-Manager

- Windows 10 or 11, x64.
- The Manager and Worker are native C++17 Win64 executables. They do not need Python, a browser runtime, or CUDA to open. The optional Agent browser needs Microsoft Edge WebView2 Evergreen Runtime.
- Building from source needs Visual Studio C++ Build Tools, a Windows SDK, .NET Framework 4.x compiler and access to the pinned WebView2 and Bouncy Castle NuGet packages. An offline build can use `MAYA_WEBVIEW2_NUPKG` and `MAYA_BC_NUPKG` with the SHA-256 hashes checked by the respective build scripts. The mobile bridge embeds Bouncy Castle and its license.
- The Manager must run at the same integrity level as Maya for normal lifecycle controls. The app itself stays non-elevated.
- Maya Agent Chat is implemented in the native Win64 Manager and uses Maya's selected model through its local OpenAI-compatible API. It does not need a separate agent harness. Native web search, public HTTPS fetching, weather and skill reading are available under the configured approval policy. Search providers are external services and their availability and quotas may change.
- Maya Agent imports portable `SKILL.md` folders and standard `mcpServers` configurations. Imported Skills and MCP servers start disabled; enabling external MCP servers allows their configured process or endpoint to run under the current user. stdio and Streamable HTTP transports are supported. Skills are untrusted instructions: the Manager reads only bounded text and never runs skill scripts or loads skill binaries. The native Agent implements its own tool loop and adapters; it does not install or embed the DeepSeek Harness, Hermes, or Drakula runtimes.
- The optional built-in Agent browser uses WebView2 Evergreen Runtime. It opens a private signed-out profile, disables page JavaScript, and blocks downloads and pop-ups. Clicks and typing require approval. Vision screenshots need a vision-capable selected model. Additional browser and vision tools can be supplied through enabled MCP servers.
- Optional local dictation requires a separately installed whisper.cpp CLI and model. The optional Android app needs Android SDK 35, JDK 17 and Gradle 8.14.2 to build. Pairing is enabled explicitly on a trusted LAN.

## Project Maya engine

The Project Maya setup runs its own read-only hardware/dependency check before building. On Windows, the upstream instructions currently list:

- 64-bit Python 3.10 or newer.
- Git for Windows to clone/update, or the upstream source archive as an alternative.
- Visual Studio 2022 Build Tools with Desktop development with C++, MSVC v143 x64/x86 tools, and a Windows SDK.
- An NVIDIA driver and CUDA Toolkit compatible with the selected GPU. Upstream documents CUDA 12.8, with CUDA 13 for RTX 20-series and newer; the setup check determines whether the installed toolchain is usable.
- Sufficient system RAM, page-file capacity, GPU memory, and free disk space for the selected model, context, private Python environment, and build artifacts.

The upstream launcher creates `.venv` beside the Maya checkout, installs its Python packages plus CMake/Ninja in that environment, builds the engine, and asks before downloading the model. Run `START-MAYA.bat --check` before setup; `--check` does not download the model or build the engine.

## Maya Broker and native media backend

- The Broker executable is native C++17 x64 and does not require ComfyUI or Python.
- Current Broker media generation uses pinned `stable-diffusion.cpp` as `sd-server.exe`; the build requires Git, CMake, Visual Studio x64 tools, and a compatible CUDA Toolkit.
- `Broker\build-media.ps1 -PreflightOnly` reports the local build dependencies before compilation. Broker preflight also checks the Maya checkout and current Maya workload state.
- Media model files are separate downloads. A model file is usable only with a supported recipe and its required text encoder, VAE, LoRA, or other components. Model licensing remains specific to each repository.
- Hugging Face access is optional. Tokens are entered through the native UI and stored through Windows Credential Manager; never put tokens in release files or configuration examples.

## Optional Comfy Desktop package

- Win-Manager v0.0.4 has a Broker > Packages page for the official Comfy Desktop application. It is optional and is not required by Maya or the native Broker.
- The preflight requires 64-bit Windows 10 or later and 2 GiB free on the installer staging drive. It reports detected display hardware; a dedicated NVIDIA or AMD GPU is recommended, but Comfy Desktop also offers CPU-only operation. The Manager does not claim that a particular GPU driver, VRAM amount, model, or workflow is compatible.
- Comfy Desktop's own first-use setup detects the available hardware and lets the user choose its local build and storage location. Its current Windows guide lists at least 4.85 GB free for each build; model and workflow storage is additional. The Win-Manager preflight reports the staging-drive space and reminds users about the per-build requirement, but the destination is selected in Comfy Desktop.
- The user must click the install action. Win-Manager downloads the official Windows installer, verifies its Authenticode chain and expected publisher, then opens the vendor installer. It does not bundle Comfy Desktop or start its engine automatically.
- Comfy Desktop provisions its own hardware-specific environment when the user confirms a build in its setup. That environment and model files use extra storage; they are not installed as Maya dependencies and do not share Maya's model cache.
- Keep Maya idle before launching a large Comfy workflow on a memory-constrained PC; the two apps use independent runtimes and GPU allocations.
- Comfy Desktop is licensed separately by Comfy Org. Review its current license and conditions before using or redistributing it.

## Install location and elevation

- The first-install dialog must offer a folder picker and default the Maya root to %ProgramFiles%\Maya; Win-Manager belongs in MayaWinManager under that root.
- Maya's official setup writes its private `.venv`, build files, configuration, and logs inside the checkout. A Program Files destination therefore needs an explicit, per-user writable-folder setup before Maya setup runs.
- Win-Manager itself remains non-elevated. If the selected destination needs elevation, request it only for the small install helper that prepares that folder; show this in preflight. Never start Maya elevated.
- If the writable-path check or the required helper is unavailable, stop before cloning/building and explain the blocker. Keep the existing Maya install and model directory untouched.
- The installer must keep its own Win-Manager files separate from the upstream Maya checkout and preserve Maya's upstream `START-MAYA.bat --check` / `--setup` flow.

## Release and package requirements

- Every tagged release has a `CHANGELOG.md` entry that says what changed and how the feature is used. Entries are written from verified code and release history; unreleased work stays explicitly marked as pending.
- The v0.0.4 hosted ZIP and installer contain the x64 Manager, Worker, Broker, embedded icons, license, README, changelog, dependency requirements, Manager source, Broker source, and Broker build scripts; they are unsigned for Authenticode and uploaded as temporary workflow artifacts, not published as GitHub Releases. The local package-release.ps1 accepts only root Manager and Worker binaries with a valid local Maya Win-Manager Local Publisher Authenticode signature and matching version. A self-signed local certificate is not a trusted public publisher. MayaBroker.exe is built on the user's PC when needed; generated Broker runtimes are not bundled. Packages must not include build scratch, user settings, API keys, Hugging Face tokens, model weights, gallery artifacts, or a duplicate Maya engine checkout.
- GitHub and Gitea `dev` and `main` branches, the release tag, package checksums, and in-app release links must agree on the same published version.

## Official references

- [Project Maya Windows installation](https://github.com/mw00/project-maya/blob/main/docs/WINDOWS.md)
- [Project Maya README](https://github.com/mw00/project-maya/blob/main/README.md)
- [Comfy Desktop README](https://github.com/Comfy-Org/Comfy-Desktop/blob/main/README.md)
- [Comfy Desktop Windows hardware check](https://github.com/Comfy-Org/Comfy-Desktop/blob/main/src/utils.ts)
- [Comfy Desktop install and Windows requirements](https://docs.comfy.org/installation/desktop/overview)
- [Comfy Desktop license](https://github.com/Comfy-Org/Comfy-Desktop/blob/main/LICENSE)
