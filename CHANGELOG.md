# Maya Win-Manager changelog

Each section describes the user-facing changes in a tagged release and how to use them. The v0.0.1–v0.0.3 notes are reconstructed from signed tags and repository history.

## [0.0.5] - In development

### Added

- Chat follows live reasoning and answer output when the reader is already at the bottom, while preserving manual scroll when they read above. The composer starts compact and grows only for typed new lines.
- Model cards use family-specific avatars, the loaded-model sidebar follows Maya's active model, and Monitor shows read-only Broker and media-runtime telemetry.
- Monitor change detection now reads metrics by reference instead of copying the request-history array on the UI thread, reducing stutter when “Show all” is active.
- The header reports the active runtime and the destination of the switch button; the startup-mode selector is moved into the Broker page.
- About and Updates fetches the latest Maya release notes dynamically instead of pinning a release snapshot.
- Broker now forwards a saved Hugging Face token only across redirects that remain on the exact huggingface.co origin. CDN/storage redirects and lookalike hosts receive no account token; offline regression cases cover both.
- The isolated Broker smoke suite now covers the still-image vision-review request contract and passes 12 synthetic checks without contacting Maya or starting a media backend.
- For generated still images, Broker optionally performs a separate, tool-free local Maya vision request when the active model reports vision enabled, then returns its description with the MCP result and gallery link. Maya's current MCP adapter still does not pass image pixels to the original agent turn, and the follow-up request can require another prompt read; video-frame inspection remains unsupported.
- Fresh-install hardware preflight now reports DXGI-enumerated hardware GPU adapters with dedicated VRAM and shared-memory capacity. It clearly distinguishes capacity from free VRAM and leaves CUDA compatibility to Maya's dependency check.
- The preflight also identifies the Windows release/build and CPU model from local registry data.
- The Windows installer now asks for the Maya root (default `C:\Program Files\Maya`) and installs the Manager under `MayaWinManager`, preserving the existing root when upgrading from the previous installer layout.
- Broker runtime output, media assets, gallery files and generated tools now use `MayaWinManager\UserData` for Program Files installs; custom writable and developer installs keep their current layout.
- Maya source archives and verified update backups now stay under the Manager's `builds` data directory instead of `%LOCALAPPDATA%`; existing staged files are left untouched.

### Changed

- GitHub Actions runs native builds and offline checks for relevant source pushes to `dev`, `beta`, and `main`; release ZIP/installer packaging runs only for `v*` tags or an explicit manual workflow request. Version tags publish the unsigned ZIP and installer as GitHub releases; documentation-only commits remain excluded.
- The optional CUDA media backend detects the installed NVIDIA GPUs' compute capabilities, verifies each target against the selected Toolkit, and separates build caches by Toolkit version and SM set.
- Updated the README for v0.0.5 with the opt-in Broker flow, Hugging Face and local-model handling, artifact gallery, and the limits of Maya KV/context restoration.

### Fixed

- The active native Manager embeds the same recognizable publisher marks used by Maya's web catalog for DeepSeek, Qwen, GLM/Z.ai, MiniMax and Hy4, plus official InclusionAI and Thinking Machines marks. Catalog, installed-model and current-model cards resolve the mark from provider metadata instead of showing initials; unknown families use a neutral generic mark.
- The native Monitor uses a single-flight, completion-rearmed `/metrics` poll: it waits one second while visible and idle or 500 ms during an active request, and backs off while hidden or minimized. A slow response no longer leaves the repeating timer poised to fire another request immediately on completion. GPU-panel invalidation includes `hardware.gpus` sensor readings; failed reads keep the last good telemetry visible, and Recent Requests updates only its changed rows and scroll range. `/health` has a 3 s timeout.
- The Chat greeting now distinguishes an online Maya API from a loaded model. Maya's `unloaded` health flag controls the loaded-model sidebar and the card reports “Model not loaded” while the engine is reachable without an active model.
- The native regression runner now fails on every nonzero Windows process exit, including assertion-crash status codes; Monitor fixtures cover the current collapsed and expanded GPU-card geometry.
- Broker telemetry now refreshes every two seconds while the Monitor is visible, including during chat generation. It uses a separate single-flight background worker and repaints only the Broker card; failed reads are labeled stale while retrying.
- Broker telemetry now uses its own timer ID. It previously shared Maya's restart timer ID, so the restart handler swallowed the two-second status poll and left Monitor showing startup defaults.
- Maya model reload after media work now has a 15-minute response window, matching the engine startup allowance; a slower reload no longer gets reported as a failed restoration after a fixed 30-second wait.
- Expanded-request catch-up now uses the same non-blocking single-flight metrics poll. An in-progress request in “Show all” no longer starts a foreground Worker job or holds the Manager busy while the list catches up.
- Broker media-generation, catalog, and stop transitions now close API request admission atomically, so requests already handed to Maya drain before the lease or stop gate is committed and racing requests are rejected.
- Broker runtime, Hugging Face downloads, and gallery reads/writes now reject a junction or reparse point anywhere from the volume or share root through the configured data root.
- Chat previews, gallery selection, gallery listings, and MCP image attachments now resolve only existing regular files beneath a validated gallery path; reparse-point metadata and media files are skipped.
- Broker runtime, gallery, asset, log, and media paths now fail closed on junctions or other reparse points in Broker-managed directory components.
- Broker shutdown failures now retain the service lock while private Maya is still owned, expose a retryable failure state, and prevent Win-Manager from waiting 15 minutes or reporting Maya-only mode prematurely.
- Maya update checks now preserve the Broker's plain-string HTTP 423 media-gate message and fall back to a read-only GitHub release check. The Manager reports the installed version accurately while keeping installation blocked until the Broker releases its lease.
- If a Broker-owned media server cannot be stopped, Broker retains its process handle and keeps Maya's API gated. Win-Manager can retry the media shutdown, verify Maya's prior loaded state, and then restore Maya instead of leaving the session permanently stranded.
- Broker media and catalog failures before the initial model-state snapshot no longer treat an already-unloaded Maya model as a failed restoration. Broker returns to ready only after its private Maya process is still owned and healthy with a valid loaded-state flag; after a snapshot, the previous state must match or the API stays gated. Early cancellation text no longer claims Maya was restored when no handoff began.
- Program Files installs now resolve gallery previews, Chat image/video links, and gallery-to-Chat attachments from Broker's `UserData` folder.
- Fresh Program Files Maya installs now place the mutable Maya engine and model data in `MayaWinManager\UserData\MayaEngine`. A one-time Worker helper grants the requesting user's data rights only to `UserData`, leaving the Manager executables protected.

## [0.0.4] - 2026-12-05

### Added

- GitHub Actions Windows x64 build for the Manager, Worker, and Broker, with unsigned portable ZIP and installer artifacts for later trusted signing.
- The build pipeline runs on dev and main only when build, source, installer, version, license, or workflow files change. Documentation-only commits do not trigger it. Generated CI builds remain workflow artifacts and are not committed to either source branch or published automatically as GitHub Releases.
- Added three native Manager regression fixtures to GitHub Actions for settings flow, Chat streaming/model catalog behavior, and monitor geometry.
- Added a reusable offline Broker smoke runner. Eleven offline Broker targets run in CI, including a synthetic Credential Manager save/list/read/delete round-trip. Compiler output stays under ignored builds/Broker/tests/.
- A single ignored `builds/` root for generated Manager, Broker, media-build cache, and verification outputs; Broker startup and test paths now use `builds/Broker/MayaBroker.exe`.

- Added a runtime selector for Maya-only or Maya + Broker operation, with guarded state checks and a visible transition state.
- Added a fresh Maya install flow that fetches current Project Maya source, offers a destination folder, defaults to %ProgramFiles%\Maya, keeps Win-Manager under MayaWinManager, runs Maya's own checks, and hands setup to its upstream launcher.
- Added a read-only fresh-install hardware summary for CPU architecture and logical processors, physical RAM, install-volume free space, and Windows display-adapter names. Adapter names do not establish VRAM or compute capability; Maya's --check remains the install gate.
- Added optional Comfy Desktop installation from Broker > Packages. Preflight checks Windows 10+, x64, staging space, and reports detected display hardware. A dedicated GPU is recommended but CPU-only use is allowed. The official installer is opened only after its Authenticode chain and publisher are verified; the native Broker does not require Comfy Desktop.
- Added image and video opening in Chat, artifact gallery preview/open controls, and gallery-to-Chat attachment support.
- Added discovery of installed model profiles so regular and abliterated profiles appear together.
- Added a **My models** picker under Broker > Hugging Face. It lists model repositories for a saved account and opens the selected repository's files for role-based downloads; account tokens remain in Windows Credential Manager.
- Added Maya update orchestration that records the selected profile and runtime mode for restoration after an update.
- Added `package-release.ps1` to verify signed binary versions and make a release archive from tracked Manager/Broker source and documentation. Local runtime folders, profiles, models, and generated media executables are excluded.

### Changed

- Kept the generated native media server and its manifest under the ignored `builds/Broker/bin/` directory, alongside the other build outputs.
- Hardened transient Hugging Face, Broker, and Maya control authorization headers: build them in wipe-on-destruction buffers, avoid token-bearing concatenation temporaries, and clear the buffers after the request is sent.
- Hardened resumable Hugging Face downloads by validating the complete `Content-Range` start, end, and total against the selected file before accepting resumed bytes.
- Anchored relative Broker build paths to the Win-Manager repository and reject output paths outside its `builds/` directory.
- Match Broker private-runtime ownership against the exact selected config path, and include Broker profiles in the native regression fixtures. The live acceptance check also reports MCP JSON-RPC `result.isError` separately from transport errors.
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
- **Browse Hugging Face models:** under Broker > Hugging Face, select a saved account, click **My models**, choose a repository, then click **Browse repository files**. Choose a file role before downloading.
- **Open media:** click an image or video in Chat, or select a gallery artifact to preview/open it or attach it to Chat.

### Release checks

- Built and verified the x64 candidate; PE checks found no browser-runtime imports.
- Built a separate native Broker candidate; its x64 PE checks passed and the live Broker was not replaced.
- The final candidate validation passed all 12 Broker offline smoke targets and all four native Manager regression fixtures. The Broker checks cover HF account/asset policy and integrity, authenticated API redirect validation, loopback HTTP/SSE proxy, MCP cancellation, gallery metadata, vision request validation, and Broker/UI policy. An isolated Worker fixture reported host hardware and accepted a synthetic Maya --check; it did not install or run Project Maya. No Maya or media workload was used.
- The authenticated HF check listed 275 repositories and read a 36-file tree at a pinned revision, then downloaded only an 806-byte tokenizer configuration file. Its Hub Git SHA-1 matched, and the download manifest contained no token field; no model weights were downloaded or loaded.
- Verified Hide thoughts in the live Chat: it collapses only the selected block, leaves other disclosures collapsed, and preserves later tool/media messages.
- Updated and tested the Comfy preflight against the official Windows requirements. The current official installer download is Authenticode-valid and signed by Drip Artificial Inc; it was not run.
- Verified the first-install package boundary: only the Manager/Worker, documentation, Manager source, Broker source, and Broker build scripts are copied into a new Maya checkout; local Broker runtime, assets, profiles, and generated binaries are excluded.
- The local v0.0.4 Manager and Worker executables are Authenticode-signed with the self-signed publisher certificate; that certificate is trusted only on this machine. GitHub Actions ZIP and installer artifacts are unsigned for Authenticode. GPG signatures on commits and tags do not sign the Windows executables or establish a publicly trusted Windows publisher.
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
