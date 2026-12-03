# Maya Win-Manager changelog

Each section describes the user-facing changes in a tagged release and how to use them. The v0.0.1–v0.0.3 notes are reconstructed from signed tags and repository history.

## [0.0.4] - 2026-12-03

### Added

- Added a runtime selector for Maya-only or Maya + Broker operation, with guarded state checks and a visible transition state.
- Added a fresh Maya install flow that fetches current Project Maya source, offers a destination folder, defaults to `%ProgramFiles%\Maya-XS`, runs Maya's own checks, and hands setup to its upstream launcher.
- Added optional Comfy Desktop installation from Broker > Packages. Preflight checks Windows 10+, x64, staging space, and reports detected display hardware. A dedicated GPU is recommended but CPU-only use is allowed. The official installer is opened only after its Authenticode chain and publisher are verified; the native Broker does not require Comfy Desktop.
- Added image and video opening in Chat, artifact gallery preview/open controls, and gallery-to-Chat attachment support.
- Added discovery of installed model profiles so regular and abliterated profiles appear together.
- Added Maya update orchestration that records the selected profile and runtime mode for restoration after an update.
- Added `package-release.ps1` to verify signed binary versions and make a release archive from tracked Manager/Broker source and documentation. Local runtime folders, profiles, models, and generated media executables are excluded.

### Changed

- Updated Chat thought toggles to replace the affected disclosure range in place while preserving the transcript viewport, selection, and other message links.
- Kept the header visible while page content and the Settings submenu scroll beneath it; reduced full-page redraws during navigation and live monitor refresh.
- Reworked the Monitor cards and legends for throughput, context, expert placement, GPU and VRAM use, and recent requests.
- Improved multi-monitor resizing and scaling, centered the full model label in the sidebar, and made the Maya/Maya + Broker switch state easier to read.
- Grouped secondary configuration pages under Settings and refined field alignment, readable theme colors, and button hover/press states.
- Updated Maya release-note navigation to use the current release page instead of a fixed old tag.
- Added dependency and package guidance in REQUIREMENTS.md. The first-install package copies the Manager source and Broker build inputs, not machine-specific Broker runtime data or generated binaries.
- Kept the header's Maya release links on the current upstream release and Win-Manager's About link on the latest GitHub release.

### How to use

- **Install Maya:** open About and updates, run the preflight, choose a destination or keep the Program Files default, then follow Project Maya's setup prompts. Program Files may request one-time folder permission; the Manager itself remains non-elevated.
- **Install optional Comfy Desktop:** open Broker > Packages, run the check, review detected hardware and staging space, then choose Download and install. Comfy's setup selects the local build and storage location; models use additional space.
- **Choose Maya or Broker mode:** use the header's runtime switch. Broker activation checks that Maya is idle and has no queued request.
- **Open media:** click an image or video in Chat, or select a gallery artifact to preview/open it or attach it to Chat.

### Release checks

- Built and verified the x64 candidate; PE checks found no browser-runtime imports.
- Built a separate native Broker candidate; its x64 PE checks passed and the live Broker was not replaced.
- Offline checks passed for Comfy preflight rules, multi-monitor geometry, Broker transition policy, Hugging Face account/asset policies, and Manager UI policy smoke cases.
- Verified Hide thoughts in the live Chat: it collapses only the selected block, leaves other disclosures collapsed, and preserves later tool/media messages.
- Updated and tested the Comfy preflight against the official Windows requirements. The current official installer download is Authenticode-valid and signed by Drip Artificial Inc; it was not run.
- Verified the first-install package boundary: only the Manager/Worker, documentation, Manager source, Broker source, and Broker build scripts are copied into a new Maya checkout; local Broker runtime, assets, profiles, and generated binaries are excluded.
- Release executables use the local self-signed publisher certificate; Git commits and tags are GPG-signed. The local Authenticode certificate does not establish public publisher trust on another PC.
- Maya and Broker were not stopped, switched, or updated during this release work. Live Maya/Broker switching, multi-monitor visual acceptance, first-time setup, Comfy installation, and Broker-active Maya update restoration remain unverified here.

## [0.0.3] - 2026-11-30

### Changed

- Flattened the distribution: the current MayaNative.exe and MayaManagerWorker.exe are at the repository root instead of under version-named directories.
- Kept v0.0.1 and v0.0.2 in Git history, and updated the build and run instructions for the flat production layout.
- No new runtime feature was introduced by this packaging-only release.

### How to use

- Run `MayaNative.exe` from the repository root with `MayaManagerWorker.exe` beside it. v0.0.3 no longer requires version-named executable folders.

## [0.0.2] - 2026-11-30

### Added

- Added the native C++ Maya Broker and its Worker integration for guarded Maya handoff and restoration.
- Added the Broker's MCP endpoint and media-generation backend, model/artifact catalog, and local media-artifact gallery.
- Added Hugging Face account management, repository browsing and asset download, Windows Credential Manager storage, integrity checks, and user-selected model roots.
- Added Broker build and media-runtime preflight scripts and setup documentation.

### Changed

- Expanded the native Manager and Worker to manage Broker status and lifecycle while keeping ordinary Maya startup unchanged unless the user selects Broker mode.

### How to use

- Open Broker and run its preflight before enabling it. Maya must be idle with an empty queue. The Manager builds the native Broker on the host when needed; media models and Comfy Desktop are optional.

## [0.0.1] - 2026-11-27

### Added

- First tagged release: a native C++17 Windows x64 Manager and helper Worker for Project Maya.
- Added the native Chat, Monitor, Models, Settings, Savings, Connect Your Tools, About, and update pages, with model/profile controls and streaming reasoning display.
- Added image attachments, local chat storage, Windows Credential Manager support for the API-key override, Windows startup and compact-controller settings.
- Added the x64 build script, embedded Maya and DeepSeek icons, standard-user manifest, and version-resource metadata.

### How to use

- Keep `MayaNative.exe` and `MayaManagerWorker.exe` together and start the Manager as the signed-in user. Select an installed Maya profile, then use Chat, Monitor, Models, or Settings; closing the Manager does not stop Maya.
