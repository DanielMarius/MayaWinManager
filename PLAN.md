# Maya Win-Manager plan

## 0.0.11

See [the 0.0.11 plan and acceptance checks](docs/plan-0.0.11.md).

## 0.0.10 development

The current scope, acceptance checks and deployment boundaries are in [the 0.0.10 plan](docs/plan-0.0.10.md). Maya Engine and existing workloads must remain untouched during isolated validation.

Rev 15 adds grouped plugin controls, a separate local catalog, model switching and an experimental Instant companion. Beta 0.1.0 is prepared from the validated development line. Main remains unchanged until acceptance.

## v0.0.8-dev Rev 80 — Graceful stop — 2026-12-17

- [x] Restore the original ablation default after the live context test. DeepSeek skips saving ablated slots.
- [x] Request and verify model unload before stopping the verified Maya server. Refuse busy or unverified endpoints and cover the decision with native fixtures.
- [x] Build, test and deploy the locally signed Manager. All 14 native regression groups passed. A Manager-controlled restart wrote two slots, and a non-ablated follow-up reused 5,336 tokens from disk. Restore ablation and verify idle health.

- [x] Verify a live GPU Broker image handoff through Win-Manager and restore Maya-only mode with ablation enabled. A non-ablated handoff reused 11,553 cached tokens. DeepSeek skips slot reuse for ablated requests.
- [x] Repeat the counting test at 16 and 20 CPU threads. The 16-thread runs measured 31.28 and 19.68 tok/s, and the 20-thread runs measured 32.94 and 17.80 tok/s. All outputs contained 1-200 in order. Retain the prior 20-thread setting. The two-run averages are similar and do not establish a reliable winner.

## v0.0.8-dev Rev 79 — Image handoff and web tools — 2026-12-17

- [x] Add native image search previews with attribution, persistent attachments and Broker artifact handoff to vision-capable chats. Remove stale Win-Control worker references.
- [x] Verify flower search and a live GPU Broker image generation, inline display and visual description through Win-Manager. Broker MCP tools must be enabled in Chat defaults.
- [x] Fix Windows web-tool fixture creation with unique paths and bounded retries. Run all 14 native regression groups and verify local executable signatures.
- [x] Compare the same counting prompt via Manager. Automatic 24-thread selection produced 18.04 tok/s, 16 threads 31.28, 20 threads 32.94, and 12 threads 16.40 in one run each. All outputs contained 1-200 in order. Keep 20 threads as the best observed setting. Output lengths differed, and throughput varies by workload.
- [x] Restore Maya-only mode after testing through Win-Manager. Keep the 1214 profile, 262144 context, DSpark and ablation settings.

## v0.0.8-dev Rev 77 — Parallel search result limits — 2026-12-17

- [x] Reserve space for each query in a parallel search so a long first result cannot hide later sources or errors. Keep the combined response within the 24 KiB limit and preserve UTF-8.
- [x] Add a regression for long Unicode output, a failed middle query and a successful final query. All 14 native regression groups passed.
- [x] Verify live Project Maya release lookup, general search, page fetch, Oradea forecast and two concurrent news queries using the native Agent tools.
- [x] Verify all 19 offline Broker targets and an isolated real CPU SD 1.5 handoff with gallery hash, fixture vision, streamed continuation and mock Maya restoration.
- [x] Build and verify the locally signed x64 Rev 77 candidate. The existing Rev 76 Manager remains open because the requested Manager-only close was rejected by the execution policy.
- [ ] Deploy and visually verify Rev 77 when the Manager can be closed through an available authorized path. Maya v1.2.21 and its loaded model remain unchanged.
- [ ] Verify a live GPU Broker handoff and matching non-ablated slot reuse in an explicitly authorized idle window.


## Rev 76 — Broker continuity accuracy — 2026-12-17

- [x] Document the engine's ablation restriction on DeepSeek disk slots and distinguish transcript replay from KV reuse.
- [x] Verify 14 native regression groups, 19 offline Broker targets, and isolated real CPU SD 1.5 generation with gallery, fixture vision, streamed continuation and mock Maya restoration.
- [ ] Verify a live GPU handoff and matching non-ablated slot reuse in an explicitly authorized idle window. The running 1214 profile defaults to ablation on.

## v0.0.8-dev Rev 75 — Broker profile compatibility — 2026-12-17

- [x] Accept null optional environment and MCP settings in Broker profiles. All 19 offline Broker checks and 14 native regression groups passed; signed Manager, Worker and Broker were installed and the single Manager window verified.

## v0.0.8-dev Rev 74 — Maya update and profile follow-up — 2026-12-17

- [x] Correct the managed update's Windows process-stop race and update Maya through Win-Manager to v1.2.21. Verify the 1214 model, vision, 262,144-token context and idle health.
- [x] Restore the local 1214 profile's DSpark and `MAYA_DS4_SLOT_KEEP=1` settings for the next launch. The running engine still has DSpark off and was not restarted for this profile change. A verified backup is in Maya's update-backups folder.
- [x] Verify the saved profile using Maya's own settings parser and environment exporter. The 1214 pack contains DSpark tensors.
- [ ] Verify DSpark startup and performance during a separately authorized restart. The previous running engine remains available.
- [ ] Verify the live GPU Broker handoff and recovery when an authorized idle window is available. Offline CPU media generation and mock-Maya recovery passed.

## v0.0.8-dev Rev 74 — Installed model details — 2026-12-17

- [x] Install Qwen4 35B A3B UD-Q8_K_XL and its CUDA engine, with pinned file hashes checked. Keep the existing DeepSeek runtime online.
- [x] Verify installed model card sizes, catalog sources and spacing visually in the signed Manager build. Qwen shows 65 GB and the Unsloth catalog source.
- [ ] Verify Qwen inference in a separately authorized live model switch.

## v0.0.8-dev Rev 73 — Gallery preview — 2026-12-17

- [x] Correct gallery preview geometry and clipping using the same coordinates as the page layout.
- [x] Verify the signed Rev 73 build, all 14 native regression groups, and the full gallery image while scrolling. Maya remained online.

## v0.0.8-dev Rev 72 — Saved chat tool order — 2026-12-17

- [x] Correct saved transcript ordering so the final answer follows its tool calls.
- [x] Verify the signed build and saved live research transcript visually. Tool summaries precede the final answer and the Manager remains open.

## v0.0.8-dev Rev 71 — Broker startup trust — 2026-12-17

- [x] Verify a live Manager chat invoked two web searches and two fetches and returned both cited sources.
- [x] Check the native media runtime's signature before Broker takes over Maya, and report untrusted runtimes as not ready.
- [x] Verify the signed Rev 71 build, all 14 native regression groups and 19 offline Broker targets. Real CPU SD 1.5 generation, gallery SHA-256, fixture vision, streamed continuation and mock Maya restoration passed.
- [ ] Live GPU handoff and exact KV recovery remain unverified. They require a separate authorized live test.


## v0.0.8-dev Rev 70 — Trusted media runtime and update verification — 2026-12-17

- [x] Update Maya to v1.2.21 through Win-Manager, restore the selected 1214 profile, and verify the live API is idle with vision and 262,144-token context.
- [x] Require a locally trusted Authenticode signature for the native media server before any Broker handoff. Sign and verify newly built media runtimes.
- [x] Run all 14 native regression groups and 18 offline Broker targets. Verify real CPU SD 1.5 generation, gallery SHA-256, fixture vision, streamed continuation and mock Maya restoration.
- [x] Install the signed Rev 70 Manager, Worker and Broker with verified backups. Verify one Manager window and a read-only Broker preflight while Maya remains running.
- [ ] Live GPU handoff and exact KV recovery remain unverified. A self-signed local publisher can still produce the Windows Open File warning.

## v0.0.8-dev Rev 69 — Final transcript repaint — 2026-12-17

- [x] Reproduce a live image response leaving stale partial text on screen. Saved history and accessibility text contain one answer.
- [x] Verify the signed build with a fresh live image response. The final transcript displayed one answer and one image preview without stale pixels.

## v0.0.8-dev Rev 68 — Managed update and live Agent verification — 2026-12-17

- [x] Update Maya through Win-Manager to v1.2.21 and verify the loaded 1214 model, vision, 262,144-token context and idle API.
- [x] Fix the verified Windows process shutdown race. Recover a partially stopped runtime when no owned processes or occupied port remain.
- [x] Verify live Agent search and fetch, parallel searches and fetches, and the Oradea two-day forecast.
- [x] Verify the signed candidate with native regressions and isolated Worker update fixtures. Keep one Manager open and Maya running.
- [x] Run offline Broker smoke tests and the native service integration with a mock Maya runtime.
- [x] Run the isolated real CPU media integration. SD 1.5 generation, gallery SHA-256, fixture vision, streamed continuation and mock Maya restoration passed. The live Maya engine remained untouched.
- [x] Verify local media runtime, checkpoint and CUDA preflight from the Manager. The runtime and checkpoint are present.
- [ ] Live GPU media generation and handoff require explicit authorization to unload and reload live Maya. Private Hugging Face repository access remains unverified.

## v0.0.8-dev Rev 65 — Post-update chat recovery — 2026-12-17

- [x] Update Maya to v1.2.20 through Win-Manager and verify the loaded 1214 model, vision, 262,144-token context and idle API.
- [x] Fix the verified-process stop race that prevented the first update attempt. Rev 64 covers already-exited and genuinely inaccessible processes.
- [x] Route read-only health checks outside the foreground job slot. A post-update status check could otherwise leave Chat Send disabled.
- [ ] Verify the signed Rev 65 candidate, native regressions and live Agent chat after the update. Keep Maya running during Manager verification.
- [ ] Live Broker handoff remains pending separate authorization. Offline Broker and public Hugging Face checks are recorded in Rev 63.

## v0.0.8-dev Rev 63 — Startup and tool routing — 2026-12-16

- [x] Verify upstream v1.2.19, the active 1214 model and API health. The update reached the tagged revision; the recorded early status check preceded the eventual startup.
- [x] Wait for a loaded model on Start and Restart and show elapsed startup time. Reject transient updating or reloading health responses as ready.
- [x] Correct tool routing for explicit search, weather questions and no-tool requests.
- [x] Signed Rev 63 passed all 14 native regression groups, the isolated Worker update and lifecycle fixtures, and live Manager search and no-tool chat. One signed Manager remains open. Maya stayed online.
- [x] A signed Broker check listed 275 repositories through the configured Hugging Face account. Downloaded a 520,212-byte public safetensors file with that account and verified its Git blob digest and size against the provenance manifest. No token was returned.
- [x] A gated Llama tokenizer download returned HTTP 403 (GatedRepo) from Hugging Face. The account lacks access to that gated file; no token was returned. Private repository access remains unverified.
- [ ] Complete Broker handoff and restoration against the live Maya engine when explicitly authorized. Preserve the running engine in the meantime.

## v0.0.8-dev Rev 62 — Windows automation verification — 2026-12-16

- [x] A controlled Windows UI Automation fixture passed listing, inspecting, setting text and invoking a button.
- [x] Add an opt-in interactive regression fixture and widen the Windows controls label.
- [x] Verify the locally signed x64 candidate. All 14 native regression groups and the opt-in interactive Windows fixture passed. The fixture runs in its own hidden test process.

## v0.0.8-dev Rev 61 — Windows application controls — 2026-12-16

- [x] Add opt-in native Windows UI Automation tools with per-call approval and control identity checks.
- [x] Build a locally signed x64 candidate.
- [x] Verify supported accessibility controls using a test-owned window. The tools do not inject global input or capture the full desktop.

## v0.0.8-dev Rev 60 — Interactive public pages — 2026-12-16

- [x] Allow public pages to run scripts and load public assets in the private Agent browser. Restrict cross-origin data requests, frame navigation and form submissions to approved interactions.
- [x] Signed Rev 60 passed all 14 native regression groups. Live Manager Chat navigated a dynamic page, clicked its approved button and read the resulting Hello World text. A browser screenshot was sent to the vision-enabled model.
- [x] A live approved workspace command returned the Git version. The original workspace preference was restored. The isolated Worker update and lifecycle fixtures passed, including idempotent Start, Restart and Stop.
- [x] Maya v1.2.19 remained online with the 1214 model and no active requests. No production engine lifecycle action was taken during these tests.
- [ ] Broker live handoff, artifact generation and authenticated HF transfer remain paused. The private browser is signed out and blocks downloads, pop-ups and external permissions.

## v0.0.8-dev Rev 59 — Fast command output — 2026-12-16

The signed Rev 58 live test completed an approved workspace edit and Git command. It exposed a race that could lose the command's final output. Drain the pipe again after the process exits, test real fast Git commands and repeat the live check.

## v0.0.8-dev Rev 58 — Agent job recovery — 2026-12-16

A coding test showed that Maya can emit two ordered calls even with parallel calls disabled. Accept a matching first call and validate and approve each subsequent call. Keep individual engine job IDs available for cancellation, but do not save them as resumable whole Agent turns. Verify the signed build with an approved edit and command.

## v0.0.8-dev Rev 57 — Ordered coding tools — 2026-12-16

A live coding test exposed a model returning two tool calls despite parallel calls being disabled. Require the first call to match the requested tool, then validate and approve each registered call in order. Verify with a signed build and live workspace edit and command tests.

## v0.0.8-dev Rev 56 — Search followed by fetch — 2026-12-16

- [x] Preserve explicit search-first requests when a prompt also names web_fetch. Explicit fetch still takes priority over an implicit request for current facts.
- [x] Signed Rev 56 passed all 14 native regression groups. Live Manager chat executed web_search followed by web_fetch, returned the IANA page title and source, and recorded both successful tool results. Maya remained online and idle after the check.

## v0.0.8-dev Rev 55 — Page-fetch routing and test stability — 2026-12-16

- [x] Signed Rev 53 returned both requested searches in one tool call, with both query results recorded.
- [x] Signed Rev 55 routed the explicit web_fetch request to the requested tool and returned the IANA page title and summary. Rev 54's first native regression run hit an intermittent local MCP HTTP fixture failure; a direct retry passed. Rev 55 reads accepted fixture sockets in blocking mode and reports failures.
- [x] All 14 native regression groups and the isolated Worker update fixture passed. The previous GitHub Windows build completed successfully.
- [x] Visually checked Chat, composer wrapping, Chat Defaults, Usage and About. A bounded workspace test listed sample.cpp; an approved workspace_create produced the requested greet.cpp in a new test folder. Restored the original empty workspace setting.
- [x] Win-Manager's update check and upstream GitHub both report Maya v1.2.19. Health reports the 1214 model loaded with vision and 262,144 context. The historical load failure referenced the old Maya-XS model path; the current launch uses Documents\\Maya. Three tracked upstream edits remain preserved.
- [ ] Broker live handoff, artifact generation and authenticated HF transfer remain paused pending explicit authorization. No Broker lifecycle action was taken for these checks.

## v0.0.8-dev Rev 53 — Explicit search batches — 2026-12-16

The signed Manager returned both requested searches in one tool call, with both query results recorded.

## v0.0.8-dev Rev 52 — Readable browser results — 2026-12-16

Rev 51 visually verified saved chats and tool disclosure. Decode browser snapshots for the expanded display while preserving the original Agent result. Verify the signed build and native tests.

## v0.0.8-dev Rev 51 — Chat transcript visibility — 2026-12-16

Visual validation of Rev 50 revealed that switching from an empty chat could leave the transcript hidden after rendering. Restore visibility after redraw, then verify saved chat and tool disclosure in the signed build.

## v0.0.8-dev Rev 50 — Chat tool disclosure — 2026-12-16

Rev 49 visual testing found that clicking tool details did not open them. Resolve clicks using the current transcript character range and guard against duplicate link events. Rebuild, run native regressions and verify disclosure in the signed Manager. Maya stays running throughout.

## v0.0.8-dev Rev 49 — Engine verification and Chat tool summaries — 2026-12-16

Win-Manager’s update check and GitHub both report Maya v1.2.19 current. The API reports the 1214 model loaded with vision and no queued requests. The earlier failed load referenced the old Maya-XS root. The current process uses Documents\\Maya. Three tracked upstream edits remain preserved.

Visual checks covered About and Updates, Chat defaults and Usage. Collapsed Agent tool cards now show a short action and status while retaining the complete result in the expanded details. Browser navigation shows its URL. Verify the signed build and native regressions before installing it. Broker live handoff remains paused until separately authorized.


## v0.0.8-dev Rev 48 — Engine recovery and Agent acceptance — 2026-12-16

Project Maya v1.2.19 was updated and started through Win-Manager. The selected DeepSeek V4.1 Flash 1214 model is loaded with vision and a 262,144-token context. Health and status were verified after startup. The engine is running independently of the Manager window.

The update path now starts Maya after a successful update even when it was initially stopped, and checks the loaded model before reporting success. Preflight preserves local source changes with verified backups. The Worker fixture now tests the current GitHub-managed update gate and fails closed for an unverified origin.

Native Agent search prioritizes current, relevant evidence and bounds follow-up searches. The plugin catalog lists the available browser tools. Public HTTPS fetch validates redirects. The optional signed-out WebView2 browser supports navigation, snapshots, approved clicks and typing, and vision screenshots. Page JavaScript, downloads and pop-ups are disabled. The main Manager UI remains native.

Acceptance passed 14 native regression groups, the isolated Worker fixture, live search and browser tool checks, and real Manager chat sessions with source links and browser snapshots. One signed Manager window is open. Broker testing remains paused and no live Broker handoff was performed. Dynamic browser sites and full authenticated browsing remain outside the built-in browser's scope.


## v0.0.8-dev Rev 42 — Engine recovery and Agent tools — 2026-12-16

Project Maya v1.2.19 was rebuilt with CUDA and started through the Manager Worker. Health reported the selected 1214 model loaded with vision and no queued requests. The prior updater left Maya stopped when starting from offline. Both Git and archive update paths now start and verify the model after an update.

The Manager now polls health during background work and uses direct connections for loopback. Native Agent tools support parallel web queries, provider fallback and error recovery. Workspace edits create verified timestamped backups. Approved development commands run hidden in a restricted handle list and a bounded job.

The 14 native regression groups and live web search, Oradea forecast and official Maya release lookups passed. Visual chat and full agent acceptance remain to be checked. Broker work stays paused.

## v0.0.8-dev Rev 41 — Isolated Broker acceptance — 2026-12-16

The signed Manager and Maya Engine remain unchanged. The new CPU-only integration fixture exercised the native Broker against Maya's real HTTP server with a scripted mock engine. MCP catalog and generation, gallery byte/hash verification, image delivery to the fixture vision handler, streamed agent continuation, failure recovery, and restoration of the mock service all passed. The run is recorded under builds/Broker/tests/service-20261216-100616-845-2e7f53.

The fixture uses a private Windows job, loopback port and isolated directories. Run it with Broker/tests/build-service-integration.ps1 -MayaRoot <Maya root>. It requires the local signing identity, an existing Broker credential and no Maya API-key override. It does not test GPU inference or real Maya lifecycle changes. A live handoff remains pending explicit permission to interrupt Maya. Private or gated Hugging Face access remains unverified.

> **Current launch rule (2026-12-16): never start an unsigned Maya Win-Manager and never bypass Windows reputation/security prompts.** Launchable revisions require valid Authenticode signatures on both MayaNative.exe and MayaManagerWorker.exe; keep the app manifest at asInvoker. A local self-signature proves the file matches the trusted local publisher certificate but does not create public SmartScreen reputation or guarantee a prompt-free launch. If Windows blocks a signed candidate, record that as a release blocker; do not click Run Anyway or use RunAs to work around it.

> **Desktop input rule:** keep the screensaver from starting during active visual checks. If it appears, send Escape only; never move the cursor or try alternate input to bypass desktop-control denial. If Escape is unavailable, leave visual acceptance pending and continue with non-UI checks.

Keep active development on `dev` only. The current checkout is `VERSION=0.0.8`, `CHANNEL=dev`; do not publish this development release to `beta` or `main`. Move work to `beta` only for the beta stage (starting at `0.1.0-beta`), and to `main` only for stable releases (starting at `1.0.0`), after the corresponding candidate is accepted.

This plan is chronological. Older dated entries are historical; use the latest checkpoint for current status.

## v0.0.8-dev Rev 40 — Reasoning control sizing — 2026-12-16

Reserve space for all supported reasoning labels and account for the drawn pill's inset. This keeps the composer control stable when the effort changes.

## v0.0.8-dev Rev 36–39 — Native Agent and Broker verification — 2026-12-16

The signed x64 Rev 39 Manager is installed and one window is open. Maya remains running from the Maya root. No Maya restart or Broker takeover was performed during these checks.

The native Agent successfully used web search and browser open against the Project Maya release page. The signed Manager was checked visually for Chat thought expansion and hiding, composer layout, and gallery image attachment. Maya described the attached gallery image. The Hugging Face browser now accepts a typed repository even after listing account models and displays readable file sizes.

All 14 native regression groups and 18 offline Broker targets passed. The handoff fixture exercised generation, gallery output, restoration, busy rejection, and failed recovery using synthetic servers. A separate authenticated Broker download verified the SHA-256 of a 65,616-byte public Safetensors file. The account listing returned 275 repositories. Private or gated access remains unverified.

Live GPU media generation and the actual Broker-to-Maya handoff remain pending. They require authorization to interrupt the running Maya API. The current implementation restores conversation state through the existing Maya server and can request disk slot retention. Exact in-memory KV preservation is not guaranteed.

## v0.0.8-dev Rev 35 — Composer alignment and migration follow-up — 2026-12-16

Fixed the Chat header and composer layout to use the same coordinates. The locally signed x64 Manager was built, installed and visually checked with a one-line and multiline draft. All 14 native regression groups passed.

Restored the 1017 vision tower from the pinned upstream BF16 source, verified its SHA256 and tensor layout, and corrected the pack reference. The static pack check passed; no 1017 inference was run. Reconfigured the relocated CMake build cache and verified the existing engine binary was unchanged.

Maya 1.2.18 with DeepSeek 1214 remains running from Documents\Maya; live Broker acceptance is still pending. The 17 offline Broker smoke targets passed. No additional engine restart was performed.

## v0.0.8-dev Rev 34 — Maya root migration verification — 2026-12-16

Maya and WinManager now live under Documents\Maya; the old Maya-XS root was removed after its contents were moved without changing ACLs. The nested WinManager repo remains on dev with zero missing tracked files. Legacy build remnants are preserved under WinManager/builds/legacy-maya-xs-migration-20261216.

The signed Manager started Maya 1.2.18 with DeepSeek 1214 from the new root. Port 8082 reports healthy, images enabled, 262,144 context and idle at the final check. The private Python runtime and launchers now resolve inside Maya. Automatic Maya startup remains off; the per-user Manager startup entry points to the new signed executable. DMS and its Kohya runtime were left untouched.

All 14 native regression groups and 17 offline Broker smoke targets passed. The older 1017 Abliterated pack was not started; its initially missing vision tower was restored and its static pack check now passes (see Rev 35). Live visual, agent and Broker acceptance remain open.

## v0.0.8-dev Rev 33 — Maya root migration — 2026-12-16

Historical checkpoint, superseded by Rev 34. Daniel authorized stopping Maya, renaming Documents\Maya-XS to Documents\Maya, rebasing Win-Manager, and restarting only from the new root. The full Maya checkout was about 702 GB; its files and both dirty Git trees were preserved.

Scope: keep the nested WinManager repo at Maya\WinManager; rebase model profiles and .venv; preserve the LAN endpoint 0.0.0.0:8082; keep Maya update backups inside the Maya root. No Documents ACL change was made.

DMS boundary: C:\DMS\tools\Python311 is used by two Kohya virtual environments. Maya has its own private Python 3.11.9 runtime, so DMS was left untouched.

## v0.0.8-dev Rev 32 — current-source verification and visual acceptance — 2026-12-16

**Current checkpoint:** Maya remains on 1.2.18 with DeepSeek 1214 on port 8082. No Maya settings or processes were changed. Fourteen native regression groups and seventeen Broker offline smoke targets passed against the current dirty source tree. No Broker service or media backend was started; all Broker evidence is offline/synthetic.

The Rev32 x64 candidate was built in `builds/WinManager/v0.0.8-dev-Rev32-web-and-composer/.build-20261216-044817-746-10864f`, signed with the local Maya Win-Manager Local Publisher certificate, and verified `Valid` for both executables. `build.ps1 -CandidateOnly` preserved the root/production executables. The build used the shared embedded `asInvoker` manifest. Root production binaries were not replaced and no Manager process was running at inspection.

The Rev8 recording shows the prior native Chat's web-search failure; it predates the current source path. Current source registers `web_search`, `web_fetch`, and `browser_open` in the built-in Maya Agent and passes offline schema, dispatch, and web-provider tests. That is not live acceptance. The current Maya API `/health` and `/metrics` confirm Maya 1.2.18 / DeepSeek 1214; `/metrics` reports `live.state=idle`, `active=0`, `queued=0` at this check. Recheck immediately before a live request.

**Still required:** launch the signed candidate from Explorer on display 1 or 3 after action-time approval, visually test composer multiline growth/resize/font sizing, thought show/hide, follow-latest, Settings/Usage, and perform one real agent web search plus `browser_open` from Chat. Keep engine controls untouched. Then continue the Maya Web parity and native Broker acceptance work. Keep display 2 free, preserve all local changes, stay on `dev`, and do not commit, push, release, clean or restart Maya.

## v0.0.8-dev Rev 31 — Native Chat, Maya Web parity, and RAM investigation — 2026-12-16

**New user direction:** inspect the current Maya Web application and carry its newest useful features into the standalone native Win-Manager. Resume the Chat/composer work using the prior requirements: a compact floating bottom composer, one editable field that grows with typed lines and font size, reliable follow-latest without forcing the user down after manual scrolling, and thought show/hide that does not repaint or reposition the whole chat. Make buttons and toggles feel current, and use Maya's rounded, data-rich model cards as the reference. Keep Chat and the agent runtime native C++; integrate browser, plugins, and skills as built-in Maya Agent capabilities using useful patterns from DeepSeek Harness and Hermes/Drakula. Do not require or embed those separate applications.

**1214 model check:** the DeepSeek-V4.1-Flash-1214 Maya-XS shards were already fully installed and loaded, so no download, install, or engine reload was needed. Maya 1.2.18 reports the refusal direction available and the server request default enabled. A stateless API sample explicitly set `ablate=true`; while it ran, the engine reported `ablate=1`. A 648-token prompt returned `READY` (7 output tokens); live telemetry reported 31 tok/s prefill and 9.9–12.0 tok/s decode during the short answer. Maya returned to idle (0 active, 0 queued). No profile, process, or runtime settings were changed. The live 8082 page currently shows the 1214 card as Running at 256K, with image support on and the 272K Abliterated profile still installed separately.

**Current Maya Web/upstream review:** the live Models page uses rounded cards with model/provider branding, quant and disk size, setup date, running/switch state, context, draft mode, GPU count and image support, plus Monitor, Unload, Engine settings, Details, Storage and Delete actions. Chat uses one bottom-docked input with attachment and Thinking controls. Settings now includes Token usage separately from Usage and savings. The current public release is v1.2.19 (Dec 15); its release note is a Windows multi-NVIDIA GLM-5.3-Flash throughput fix, not a DeepSeek-1214 fix. Maya on this PC remains at 1.2.18; this task did not update or restart it. See [v1.2.19 release notes](https://github.com/mw00/project-maya/releases/tag/v1.2.19) and the [Project Maya README](https://github.com/mw00/project-maya).

**RAM/CUDA evidence:** Windows now reports 127.77 GiB physical RAM, 5.73 GiB free, 148.53/167.77 GiB committed, and a 40 GiB page file with 3.48 GiB in use. Maya uses about 99.91 GiB working set / 115.35 GiB private bytes; its telemetry reports 103.21 GB expert data in RAM, 3.9 GB disk-backed, and 2.46 GB VRAM. It is not currently using only 56 GB. Another 25 GB committed allocation would exceed current physical free memory and commit headroom. Project Maya reports Windows CUDA host-pinning limits in [DeepSeek Windows issue #589](https://github.com/mw00/project-maya/issues/589) and [issue #521](https://github.com/mw00/project-maya/issues/521); the roughly 90 GB report in [issue #147](https://github.com/mw00/project-maya/issues/147) is a GLM case and should not be treated as a DeepSeek-specific exact cap. A larger page file can increase commit headroom but does not add physical RAM or raise the CUDA pinned-memory cap; unpinned RAM would need a CPU lane or a bounded pinned-staging path. No CUDA, page-file, warm-cap, model, or Maya settings were changed.

**Work order and acceptance:**

1. [x] Verify the 1214 model, the loaded refusal direction, `ablate=true` on a real request, timing, and return to idle.
2. [x] Inspect the live Maya Web Chat and model cards; verify the latest public Project Maya release and separate its GLM-only fix from the active DeepSeek engine.
3. [ ] Trace the current native Chat/composer end to end; correct docking, multiline and font-scaled growth, hover/pressed states, transcript follow behavior, and thought show/hide without full-page repaint. Compare against Maya Web and visually verify when a signed candidate can be opened on display 1 or 3.
4. [ ] Keep the Maya Agent inside the native Win-Manager. Integrate useful browser/plugin/skill behavior from DeepSeek Harness and Hermes/Drakula as native tools, including model-driven tool selection and useful status/results; no external Harness runtime or WebView.
5. [ ] Match Maya Models cards with company icon, model/quant, source, size, setup date, capabilities and clear Download/Switch/Running actions; test installed and catalog states.
6. [ ] Modernize button/toggle states and keep the latest Maya Web Monitor, Chat defaults, Token usage and Usage/Savings behavior aligned with native controls.
7. [ ] Finish read-only Windows/CUDA research and identify DS4-safe ways to use more model data from RAM; do not force a 25 GB allocation, change page-file/CUDA settings, or interrupt Maya without a separate explicit authorization.
8. [ ] Build each review revision with valid signatures on MayaNative.exe and MayaManagerWorker.exe, `asInvoker` manifests, and no unsigned launch or security-prompt bypass. Visually check only displays 1 and 3; keep display 2 free.
9. [ ] Keep the goal active, preserve all local changes/backups, stay on `dev`, and do not clean, commit, push, release, or stop/restart Maya.

The system goal remains active. Its objective field cannot be edited by the goal-status API; this Rev 31 section is the current expanded plan and the running summary records the added scope.

## v0.0.8-dev Rev 30 — Maya Web composer parity, native Agent, and RAM findings — 2026-12-16

**New user direction:** continue from the Rev 8 Chat/composer reports; inspect current Maya Web and bring useful model-card, Chat, tool, settings, and control behavior into the native Manager. The user wants DeepSeek Harness and Hermes/Drakula browser and plugin patterns implemented inside Maya Win-Manager, with no separate Harness installation or runtime. Preserve native C++ architecture, make controls feel modern, keep the Maya Web model-card structure, and investigate a path to more Maya RAM without destabilizing the live engine. The 1214 model install/refusal-ablation smoke check was already completed; do not download or reload it again.

**Current Maya Web reference:** read `serve/web/chat-view.js`, `app.css`, `models.js`, `models.css`, and `settings.js`, plus the live page/API. The desktop Web composer is a single bottom dock, max-width 768px, with 36px add/send controls, a 32px thinking control, one auto-growing textarea, and a 40vh height cap. The native composer now uses a 36px single-line input, 36px toolbar/add/send controls, a 32px thinking control, and keeps its one multiline Rich Edit in the one-row layout down to a 520px composer width. A tall draft or narrow column still moves the input above the anchored toolbar. Maya Web model metadata and actions are already represented by native owner-drawn catalog cards using `/api/catalog`; their icons/data still need visual acceptance against a new signed build.

**Rev 8 video inspection:** inspected all 19.1 seconds and sampled five full-resolution frames from the 1820×980 screen recording. It is the older v0.0.8-dev Rev 8 build and shows Maya 1.2.16. The window changes from maximized to a smaller restored size and back; the composer remains docked at the bottom and stays within the window in the sampled crop. No text is typed, so the clip cannot establish multiline growth, focus, font scaling, or current Rev 30 behavior. The native layout source shows `WM_SIZE` calls layout and height recalculation; desktop-level acceptance is still required.

**Native Maya Agent versus external Harnesses:** production `MayaNative.cpp` uses the in-process C++ Maya Agent and direct Maya API, native tool loop, MCP connector, plugin catalog, and `SKILL.md` loader. The Node/DeepSeek Harness sidecar header is referenced only by tests and is excluded from release packaging. The integrated native web-search test passed through keyless You.com for a Project Maya release lookup and NVIDIA documentation. Direct Bing RSS tests returned some results but ranked irrelevant pages for several realistic queries; keep Bing as a secondary fallback and do not claim it is a dependable provider. DuckDuckGo still challenges automated traffic. The Rev 8 recording predates the You.com/native fallback work. Native `browser_open` reads public HTTPS pages; interactive CDP navigation/click/screenshot remains a gap compared with Drakula's browser CDP escape-hatch and multi-tool browser surface. Skills/MCP/plugins are native and configurable, but a full interactive browser plugin is not complete.

**RAM/CUDA read-only status:** a fresh Windows snapshot shows 127.77 GiB physical RAM, 5.83 GiB available, 148.69/167.77 GiB committed (19.09 GiB headroom), and a fixed 40 GiB `C:\pagefile.sys` with about 3.46 GiB in use. `maya-ds4.exe` uses 99.63 GiB working set and 115.34 GiB private bytes. Maya's own `/metrics` reports 103.21 GB of expert tier in RAM, 3.9 GB from disk, 2.46 GB in VRAM, and an idle server (0 active/queued requests). This is not a 56 GB Maya footprint, and 25 GB additional allocation is not available from current physical or commit headroom. No warm-cap, page-file, CUDA, cache, model, or engine settings were changed. Metrics currently say `dspark=false` with `Lookup` speculation despite the earlier request to keep DSpark on; investigate that discrepancy before changing it, at an authorized reload window. Upstream issue #147 is a GLM Windows case: it reports CUDA host-registration/allocation refusing around 90 GB, while plain `VirtualLock` memory cannot substitute for GPU-DMA registered memory. Do not apply that exact threshold to DeepSeek without DS4-specific logs.

**Upstream check:** Project Maya v1.2.19 is the current GitHub release. Its note fixes GLM-5.3-Flash throughput on Windows PCs with several NVIDIA cards; it does not target the active DS4/RTX 4080 runtime. Maya is at 1.2.18 and remains running. No update, stop, restart, or request was sent to Maya.

**Acceptance order:**

1. [x] Confirm the requested DeepSeek-V4.1-Flash-1214 model is installed/loaded, refusal ablation is enabled, and an exact-string request completes.
2. [x] Inspect current Maya Web and upstream v1.2.19; identify model-card and Chat behavior without embedding WebView or changing Maya.
3. [x] Compact the native composer controls and align desktop sizing/row transition with Maya Web; add boundary/layout assertions.
4. [x] Run all 14 native regression groups and repeat live integrated `web_search` after the composer edits; the official GitHub Releases API returned Maya v1.2.19 and its direct release URL.
5. [x] Build one candidate-only Rev 30 and verify both local Authenticode signatures, x64, file version, and embedded `asInvoker` manifest. The signed candidate is at `builds/WinManager/.build-20261216-030619-499-6d0267`; production binaries were not replaced.
6. [ ] Verify the candidate Chat/composer and model cards on displays 1 and 3 when desktop control is available; keep display 2 free. No typing/multiline or visual acceptance may be inferred from the Rev 8 video.
7. [ ] Continue the native browser/plugin roadmap: preserve web_search/fetch, MCP, skill discovery, and the plugin catalog; design an in-process interactive browser capability based on Drakula's CDP surface. No standalone Harness runtime.
8. [x] Record current RAM/commit headroom and upstream CUDA page-lock findings; no engine tuning or reload.
9. [ ] Preserve the existing worktree and active Maya state. No commit, push, cleanup, binary replacement, or Maya process action.
10. [x] Run all 17 Broker offline smoke targets against current sources; synthetic/local fixtures only. Live activation remains gated on a read-only ownership/preflight check because several Maya-related launchers are present.

## v0.0.8-dev Rev 29 — Maya Web parity, Chat, native tools, and RAM investigation — 2026-12-16

**New user direction:** keep working on Maya Win-Manager Chat/composer and use the live Maya Web page as the behavioral reference. Bring Maya Web's newest useful model, settings, usage, and Chat features into the native C++ app. Keep the Maya Agent native and self-contained: integrate browser/search, skills, plugins/tools and other suitable patterns from DeepSeek Harness and Hermes/Drakula as code or architecture, with no external harness installation or process dependency. Improve the native buttons/toggles and provider-branded model cards so they carry the catalog's actual size, capabilities, install state, and actions. Investigate using at least 25 GB more host RAM for Maya; do not change warm-cap, CUDA pinning, page-file, model, or engine settings while Maya is serving work.

**1214 model check complete:** Maya 1.2.18 is serving deepseek-v4.1-flash-1214 on the existing port 8082. The selected profile is at 262,144 context with images and refusal ablation enabled. /health confirms refusal ablation available and default-on; /api/models confirms the active profile settings. A stateless ablate=true request returned the exact requested string: 42 prompt tokens, 20 generated tokens, 24.6 tok/s prefill, 12.4 tok/s decode, 3.33 seconds. This is a generation/routing smoke test, not a controlled comparison proving a change in refusal behavior. The model was already installed and loaded, so no download, reload, or Maya restart was performed.

**Maya Web/upstream check:** the local page serves Maya's Preact UI and /api/models includes profile size, context choices, images, draft, ablation, and active/running state. Live engine version is 1.2.18. Public v1.2.19 is a GLM-5.3-Flash multi-NVIDIA Windows fix and does not apply to this DeepSeek/RTX 4080 runtime; keep the engine untouched. Continue mirroring useful current Web behaviors in native cards and controls rather than embedding a webview.

**Native web search (Rev 29):** configured providers and the keyless You.com MCP fallback retain priority; Bing RSS and DuckDuckGo are later fallbacks. Fixtures verify fallback ordering and cancellation. The live integrated C++ search passed via You.com for an official Maya release lookup and NVIDIA documentation. Bing RSS can return citations for some broad queries but misranks several realistic Project Maya/CUDA queries, so it is not accepted as a dependable standalone fallback. DuckDuckGo returned HTTP 202 CAPTCHA on this host.

**Composer and UI evidence:** the Rev 8 recording shows the composer docked at the bottom across sampled window heights, but it contains no typed multi-line draft and therefore does not prove grow-on-type, resize/font scaling, or reliable focus. The current native source uses one multiline RichEdit and calculates rows from its font; the user's prior report says the visible behavior remains unsatisfactory. The desktop bridge returned GetCursorPos: Access is denied; do not move the cursor, bypass it, or launch a new candidate through another path. Visual acceptance remains open until the signed candidate can be inspected with accessible desktop control.

**RAM/CUDA read-only evidence:** current Windows sample reports 127.77 GiB physical, 6.36 GiB free, 167.77 GiB commit limit, and 19.75 GiB commit headroom. Maya's process is about 106.97 GB working set / 123.85 GB private bytes. This leaves neither 25 GB of physical free RAM nor current commit headroom for another 25 GB reservation. Upstream issue #147 documents a Windows CUDA page-lock ceiling in a GLM path and explains that VirtualLock-only memory cannot safely substitute for CUDA-registered memory; do not assume its exact cap transfers to DeepSeek. The proposed route for using memory beyond driver-pinned limits is a real CPU-expert or bounded pinned-staging engine path, not increasing MAYA_DS4_WARM_CAP_GB or forcing VirtualLock. Keep this as research pending Maya/Strata DS4-specific evidence and an idle, reversible test window.

**Acceptance order:**

1. [x] Confirm 1214 is installed/loaded, refusal ablation is enabled, and a request completes without altering Maya.
2. [x] Inspect the live Maya Web entry point, model API, and relevant public Maya release notes.
3. [x] Run native regression fixtures and live integrated search; You.com returned cited HTTPS results. Bing relevance limitations remain documented.
4. [ ] Build and Authenticode-verify one unique Rev 29 candidate only; do not replace production binaries or launch while desktop input is inaccessible.
5. [ ] Revisit composer/Chat from the Rev 8 resize evidence, add targeted tests for multiline growth and width/font/monitor changes, then visually verify on displays 1 and 3 when desktop control works. Keep display 2 free.
6. [ ] Reconcile the remaining native Maya Web feature gaps (model catalog cards/actions, Chat defaults, Usage, settings and live update feedback) against the current local Web app.
7. [ ] Audit DeepSeek Harness and Hermes/Drakula interfaces available on this host and choose only the native C++ browser, MCP/plugin, and skills designs that fit Maya Agent. No external harness runtime is required or installed.
8. [ ] Continue read-only, DS4-specific RAM/CUDA research. Do not tune, restart, or otherwise disturb the active Maya API.
9. [ ] Keep the existing local worktree changes; no commit, push, cleanup, binary replacement, or Maya process action.

## v0.0.8-dev Rev 28 — Maya Web parity, built-in browser reader, and RAM limit research — 2026-12-16

**New user direction:** continue on `dev`, preserve the active Maya process and all local work, revisit Chat/composer against Maya Web and the earlier layout/streaming instructions, and implement useful DeepSeek Harness/Hermes/Drakula patterns as native C++ Maya Agent tools/plugins. Do not embed or require any standalone harness program. Make controls/toggles feel modern and retain Maya Web's model-card structure and live catalog data. Do not change runtime memory settings or stop/restart Maya while an active workload may depend on it. If a screensaver appears, press Escape only; never move the cursor. Keep display 2 free.

**DeepSeek 1214 status:** the requested model is already installed, loaded, and was smoke-tested in Rev 26. Current read-only health identifies Maya 1.2.18, profile `maya-deepseek-1214-maya-xs.json`, 262,144 context, images on, refusal ablation on, and an idle slot. No additional download or reload is needed, and no new request is sent while preserving the live service.

**Maya upstream and web review:** live Maya is 1.2.18. The public latest release is now v1.2.19; its release note only fixes GLM-5.3-Flash throughput on Windows systems with several NVIDIA cards, so it does not address the loaded DeepSeek/RTX 4080 path. Do not restart Maya for that unrelated fix. The local Maya Web UI was visually checked: its Chat uses one bottom-docked expanding composer with attachment, thinking, and send controls; Models uses provider-branded cards with size, date, features, current/running state, and actions; Settings exposes Chat defaults, tools/MCP, Token usage, Usage and savings, Data, and About. Keep the Manager native C++ and mirror behavior/data without a webview.

**Native Maya Agent browser work (Rev 28):** added a first-party `browser_open` function to the native C++ Agent/catalog. With a user-provided HTTPS URL it opens and extracts public page text through the existing guarded WinHTTP reader. It is not a full interactive browser: it cannot run JavaScript, click controls, authenticate, submit forms, or capture screenshots; those actions still need a separately configured native/approved MCP capability. Tests must prove direct read requests choose `browser_open` without deferring to Drakula, while interactive requests retain discovery/approval. This is a step toward the requested in-process plugin architecture, not completion of browser automation or the full Harness/Hermes/Drakula feature set.

**RAM/CUDA research:** read-only Windows sample: 127.77 GiB physical RAM total, 6.31 GiB free; Maya working set about 99.56 GiB / private bytes 115.34 GiB. Maya reports 103.21 GB in its RAM tier, 3.9 GB disk-backed, 2.46 GB VRAM, and 14,467/15,013 (96.4%) CPU-lane experts in RAM. There is not 25 GB of safe free headroom to allocate right now. Upstream's Windows issue says CUDA's page-locking budget limits registered host RAM; `VirtualLock` alone is not GPU-DMA-safe for paths that directly read pinned experts. Exceeding that requires engine-side CPU processing or copying through bounded pinned staging, not forcing a larger warm-cap. Maya's Windows guide also says GPU allocations and pinned RAM consume Windows commit (RAM plus page file), and a too-small page file may leave experts on SSD. The earlier 72-GB warm-cap attempt crashed and was restored to 48 GB; do not retry, alter CUDA/pinning/page-file, or claim a hardware limit without fresh logs and a reversible test plan.

**Acceptance order:**

1. [x] Confirm the requested 1214 model is already installed/loaded and preserve the idle Maya server.
2. [x] Inspect live Maya Web Chat, Models, Monitor, Settings, catalog and public release notes.
3. [x] Capture the current RAM/CUDA constraints from Windows, Maya telemetry and upstream owner notes; no settings changed.
4. [ ] Finish `browser_open` dispatch, safety validation, tool selection and catalog tests; run the native regression suite.
5. [ ] Reproduce and correct Chat/composer defects using the existing recording and Maya Web behavior: true bottom docking, one expanding editor with font-matched line height, live streaming, manual-scroll preservation, thought expand/hide without whole-chat refresh, and responsive resize. Verify on displays 1 and 3.
6. [ ] Align native Models cards with the live Maya catalog (provider icon, model size/capabilities/download date/actions) and audit buttons/toggles for clear hover/pressed states.
7. [ ] Write the final RAM guidance with current headroom and the precise difference between pageable RAM, CUDA-registered RAM, pagefile commit, and SSD-backed experts. Keep this research-only.
8. [ ] Build a unique `v0.0.8-dev Rev 28` signed `asInvoker` candidate, verify both executable signatures, and perform desktop checks only with that signed candidate. Never bypass Windows security or run as administrator.
9. [ ] Keep Maya unchanged and leave one verified signed Win-Manager open on display 1 or 3 when desktop validation is complete.

The system goal remains active; this section expands its scope. The goal API only changes status, so this plan records the objective details.

## v0.0.8-dev Rev 27 — Maya Web/Chat and native Agent follow-up — 2026-12-16

**Current instructions:** keep work on `dev`, label this line of work `v0.0.8-dev Rev 27`, preserve the dirty checkout, keep Maya running without restart/reload/config changes, do not launch unsigned Manager files or bypass Windows warnings, use displays 1 and 3 only, and use Escape only if the screensaver can be dismissed. The requested 1214 model was already installed and tested in Rev 26; do not download or reload it again.

**Latest Maya check:** official GitHub `/releases/latest` currently resolves to v1.2.18, the same version returned by the live local `/health` endpoint. The v1.2.18 notes are a DeepSeek expert-placement hotfix for AMD Ryzen AI Max/Gorgon Halo under Linux; it does not add a relevant feature or fix for this Windows RTX 4080. Maya Web's live catalog is API-backed and currently exposes model cards with size/provider/details and Download actions; Win-Manager should keep using `/api/catalog` and preserve its native cards. No Maya update is needed or authorized in this task.

**Native Chat direction:** do not embed, install, launch, or depend on a standalone DeepSeek Harness, Hermes, or Drakula runtime. Win-Manager's own Maya Agent is the product runtime. Port browser/session, plugin discovery, skill, and tool patterns into native C++ capabilities; web search/fetch and native skills already exist, but interactive browser control and end-to-end search acceptance remain unfinished. The prior Chat `type_error.306` has not been reproduced or attributed; do not claim a fix from a generic null guard.

**Composer/Chat:** continue from the user's Rev 8 recording and Maya Web behavior. Keep one bottom-docked Rich Edit input that grows per typed row and follows the selected font, with compact reasoning and attachment controls. Stream into the existing transcript without reloading Chat or losing scroll position; follow newest content only when the user has not manually scrolled away; preserve thought show/hide state. The desktop visual check is currently blocked because the screensaver remained visible and CUA could not send Escape (`GetCursorPos: Access is denied`). No alternate input method was used and no Manager was launched.

**Static Chat trace:** the stream timer drains queued deltas through `FlushStream`; ordinary text and expanded thoughts append to the existing Rich Edit transcript. No full `RenderChat` call was found on the stream timer path. Full transcript renders occur on explicit conversation/history changes and a completion fallback. This does not explain the reported periodic visual refresh by itself; keep runtime reproduction and visual validation open.

**RAM/CUDA:** research only. Current read-only sample: 127.77 GiB total, about 6.86 GiB available; Maya process about 99.56 GiB working set / 115.34 GiB private bytes; model telemetry about 103.21 GB in RAM, 3.9 GB disk-backed, 2.46 GB VRAM. A further 25 GB reservation is unsafe at this headroom. Do not change Maya cache, CUDA, pinning, pagefile, context, profile, or process state. Continue with upstream documentation and measured headroom analysis only.

**Acceptance status:** plan/changelog release facts now match the official v1.2.17 and v1.2.18 notes. The signed Rev 26 candidate and 14 native regression groups passed before this checkpoint. The composer, live search/tool acceptance, interactive browser plugin, and visual inspection on displays 1 and 3 are still open. Keep the existing candidate isolated; do not replace production binaries or publish.

1. [x] Recheck the 1214 model, Maya health, host/RAM telemetry, catalog API, and official latest release without changing the engine.
2. [x] Correct the mistaken latest-release description and attribute catalog features to the live API rather than a nonexistent release.
3. [ ] Trace the Chat `type_error.306` to a reproducible source and test the native Maya Agent's required web-search tool path end to end.
4. [ ] Fix composer/stream behavior only where source and visual evidence identify a defect; then verify multiline growth, resizing, auto-follow/manual-scroll, and thought show/hide on displays 1 and 3.
5. [ ] Continue the native C++ browser/plugin implementation; preserve the Maya Web model card/download data path and make the app independent of standalone harness installs.
6. [ ] Finish read-only RAM/CUDA research; do not raise allocation or pinning settings without measured, reversible headroom.
7. [ ] Run focused regression checks, build and verify a locally signed `asInvoker` candidate, and do not launch it until the screen is accessible without a Windows security bypass.
8. [ ] Keep Maya unchanged and leave one verified signed Manager open on display 1 or 3 when desktop validation is available.

The system goal remains active. The goal API changes status only, so this plan records the expanded objective and current acceptance state.
## v0.0.8-dev Rev 26 — native Maya Agent and composer parity — 2026-12-16

**Current instructions:** continue on `dev`, identify every working revision as `v0.0.8-dev Rev 26+`, and preserve the existing dirty worktree. Keep Maya running and do not restart, reload, or reconfigure its engine. Do not start an unsigned Manager or bypass Run Anyway/RunAs. If a Manager candidate is needed, sign it locally first and validate the signature before attempting a normal-user launch on display 1 or 3. Keep display 2 free. If the screensaver appears, use Escape only; do not move the cursor.

**1214 model status:** the requested DeepSeek-V4.1-Flash-1214 Maya-XS IQ1_S model was already installed and loaded, so no download or reload was needed. Current read-only API state: Maya 1.2.18; profile `maya-deepseek-1214-maya-xs.json`; context 262,144; images on; refusal ablation on; one slot idle. The earlier stateless smoke returned `1214_READY` at 24.5 tok/s prefill and 11.4 tok/s decode with `ablate=true`; that verifies generation and request routing, not a refusal A/B test. No new request was sent in this checkpoint.

**Maya Web/upstream check:** the locally running web UI and engine are 1.2.18. The latest public Project Maya release is v1.2.18, the same version installed locally. Its release note is a DeepSeek expert-placement hotfix for AMD Ryzen AI Max/Gorgon Halo under Linux. Rev 26 maps live Monitor metric families into native labels; this is telemetry parity, not a v1.2.18 release feature. Do not update Maya as part of this work. The native Models page should continue consuming Maya's live catalog/cards instead of maintaining a stale duplicate list.

**Chat and plugin direction:** Maya Win-Manager remains a standalone Win64 C++ app. Extract useful browser, search, skill, plugin and tool patterns from DeepSeek Harness and Hermes/Drakula, then implement the needed capabilities in Win-Manager's own Maya Agent/plugin catalog. Do not install, launch, embed, or require those standalone harnesses. The model should call available tools itself; it must not ask Daniel to invoke tools. Built-in web search/fetch and native skills already exist, but real browser navigation/interaction and reliable end-to-end search acceptance remain open. Keep the Chat Agent default and make the UI describe it as a built-in Maya Agent, not a separate Harness program.

**Composer/Chat acceptance:** use the Maya Web Chat as the behavior reference: one bottom-anchored, single growing input, font-scaled line height, attachment controls, reasoning toggle, and send/stop controls. Streaming and thought expand/hide must preserve the transcript and follow the newest content without repainting the full page. Use distinct You/Maya/thought colors and modern hover/pressed/focus states. The current native source already has a Rich Edit input, font-derived row sizing, a docked panel, local damage invalidation, and per-chat follow behavior; the user's prior visual report means that is not acceptance proof. Rework the simplest failing path and visually validate multiline typing, resize, font changes, streaming, and thought expand/hide on displays 1 and 3. Do not introduce voice in this revision; Whisper remains planned for 0.0.9-dev.

**RAM/CUDA evidence:** the current host sample shows 127.77 GiB total and 6.86 GiB free; `maya-ds4.exe` uses about 99.56 GiB working set / 115.34 GiB private bytes. Maya telemetry reports 103.21 GB in the expert RAM tier, 3.9 GB disk-backed, 2.46 GB in VRAM, and 14,467/15,013 CPU-lane experts resident. This is already much more than the earlier assumed 56 GB and leaves no safe 25 GB extra headroom. The latest active profile has an empty `env`; do not increase warm caps, pinned pools, pagefile, context, or CUDA allocations. Upstream issue #589 documents Windows startup failure when pinned experts leave too little room for CUDA allocations and a 1 GB lockable-headroom fallback; issue #147 documents the Windows NVIDIA driver page-locking ceiling and why plain `VirtualLock` memory is not a GPU-safe replacement. Keep research read-only until there is a measured, reversible test with recovered host/commit headroom.

**Rev 26 implementation:** native Monitor now labels per-token RAM work by execution family, including separate GPU and CPU lanes for Inkling 2; Hy4 reads its CPU counter. Monitor report parsing also normalizes a null `engine` object to avoid calling `value()` on JSON null. This does not yet prove the earlier Chat `type_error.306` has the same cause; reproduce that error in the Manager's Chat path before claiming it fixed.

Work order and acceptance:

1. [x] Recheck the active 1214 profile, idle slot, installed Maya version, RAM and GPU/RAM/SSD tier counters read-only.
2. [x] Review the latest public Maya release and port its execution-aware Monitor labels to native C++.
3. [ ] Trace the Chat `type_error.306` to its actual source; harden the relevant null/stream parsing and confirm the model uses tools without asking the user.
4. [ ] Rework the composer and stream rendering against Maya Web; make multiline/font/resize behavior stable and eliminate whole-page flicker. Preserve manual scroll and thought disclosure state.
5. [ ] Finish the in-process Maya Agent browser/plugin catalog using useful Harness/Hermes/Drakula patterns, with automatic tool calls and no standalone runtime dependency.
6. [ ] Compare live Maya Web Chat, Models, Monitor, Usage and Settings functions with native pages; keep model/provider cards and download/switch flows current.
7. [ ] Run native regression checks for the changes, build a signed Rev 26+ candidate, and verify signature plus `asInvoker`. Visual launch is allowed only after local signing; do not bypass Windows security prompts.
8. [ ] Keep Maya's current engine/model state unchanged, keep display 2 free, and leave one verified signed Manager open on display 1 or 3 when desktop launch is available.

The system goal remains active. Goal tooling changes status only, so this PLAN section records the expanded objective. The active goal has not been marked complete or blocked.

## v0.0.8-dev Rev 25 — 1214 validation, Maya Web parity, and RAM research — 2026-12-15

**Current instructions:** keep work on `dev` at v0.0.8-dev. Rework Chat/composer against the current Maya Web experience and continue the native Maya Agent architecture. The browser, skills, search and other useful agent capabilities must be built into Maya Win-Manager's C++ agent; users must not need a separate DeepSeek Harness, Hermes or Drakula runtime. Keep external MCP servers optional. Modernize controls and model cards to follow Maya Web's behavior. Continue RAM research only; do not raise cache/pinning budgets or alter CUDA, pagefile, model config, or Maya's running state without a safe measured case and explicit authorization.

**1214 model check:** all five `DeepSeek-V4.1-Flash-1214-Maya-XS-IQ1_S` GGUF shards and Maya's verification marker are present; `/api/models` reports `maya-deepseek-1214-maya-xs.json` active at context 262,144, image support on, and refusal ablation enabled. No downloader was active. A stateless `/v1/chat/completions` smoke with `ablate=true` returned exactly `1214_READY`: 40 prompt tokens, 22 completion tokens, 24.5 tok/s prefill, 11.4 tok/s decode, 3.57 s total. `/slots` returned idle with zero active/queued requests afterward. This proves the configured request path and basic generation; it does not prove refusal behavior with a controlled A/B test. Maya was not reloaded or reconfigured.

**Maya Web and upstream review:** local Maya reports v1.2.18. Maya Web's current Models page uses provider/model cards with size and Download actions; Chat uses a single growing textarea docked at the bottom with attachment and reasoning controls; Monitor includes live throughput, drafting, context, GPU and recent-request data; Settings exposes Chat defaults, tools, Token usage and Usage/Savings. Win-Manager already has native model catalog cards/download handling, telemetry cards and usage/settings pages, but native browser navigation/interaction is still missing. Its Maya Agent is native C++ and is the default new-chat runtime with web search enabled; its built-in web tools currently search/fetch rather than control a browser. The legacy remote-Harness transport is not called by the local Maya Agent request path. Public Maya v1.2.18 is the latest release, published 15 Dec 2026; its listed change is an AMD Ryzen AI Max/Gorgon Halo Linux DeepSeek expert-placement hotfix, not a fix for this Windows RTX 4080. Do not update Maya as part of this checkpoint.

**RAM/CUDA evidence:** the live `/metrics` snapshot reports about 103.21 GB of DeepSeek expert data in RAM, 3.9 GB disk-backed, 2.46 GB in VRAM, and 14,467 of 15,013 CPU-lane experts resident (96.4%). The RTX 4080 was at 16.61/17.17 GB GPU memory during the request. Windows showed 127.77 GiB physical RAM total and about 6.9 GiB available. The runtime is not currently using only 56 GB; there is little safe physical headroom for an extra 25 GB. Current profile `env` is empty. Upstream `MAYA_DS4_WARM_CAP_GB` is documented for the optional DS4 helper's host-RAM pool and caps warm copies in mmap mode; it is not a general RAM quota for this active profile. Windows DS4 pinning was changed to leave 1 GB of lockable room for engine buffers, otherwise copies remain unpinned and use staged transfers. Forcing more may exhaust commit/pinned memory or slow transfers; do not repeat the prior 72 GB experiment. See [Maya DS4 settings](https://github.com/mw00/project-maya/blob/main/docs/SETTINGS.md), [Windows DS4 pinning fix](https://github.com/mw00/project-maya/issues/589), and [Maya v1.2.18](https://github.com/mw00/project-maya/releases/tag/v1.2.18).

Work order and acceptance:

1. [ ] Implement a task-scoped native browser plugin for Maya Agent; it must navigate and inspect pages inside Win-Manager, with explicit controls/approval for page actions and no standalone Harness dependency.
2. [ ] Rework Chat and the docked composer to match Maya Web's single expanding input, attachment chips, reasoning toggle, and live streaming; preserve the transcript while thinking expands/hides and while tokens arrive. Add an actual visual multiline/font-size/resizing check on displays 1 and 3 when desktop input is available.
3. [ ] Compare the live Maya Web Models/Monitor/Chat/Settings features against native Manager pages, add any missing supported fields/actions and company logos, and keep model cards with size, provider, capabilities and download/switch state.
4. [ ] Retain the current RAM setup. Use Maya's live metrics and official source/docs for research; do not change CUDA/pinning/pagefile/model settings until a reversible, safe test has measured headroom.
5. [ ] Keep the Manager source and candidates signed; do not launch an untrusted/unsigned binary or bypass Windows security. Keep Maya running and idle after tests. Visual Manager acceptance remains pending because desktop input is currently unavailable.

## v0.0.8-dev Rev 24 — 1214 model check, Chat follow fix, signed candidate — 2026-12-15

**Current goal:** keep Maya Win-Manager a standalone native Win64 application. Continue the Chat and composer work against Maya Web and Daniel's Rev 8 resize clip. Port Maya's current model, monitor, settings and usage features into native cards and controls. Build the browser/plugin capabilities inside the Maya Agent using useful patterns from DeepSeek Harness and Hermes/Drakula; do not install, launch, or embed their standalone runtimes. Research additional RAM use read-only and preserve the running Maya workload.

**1214 model check:** Maya reports 1.2.18, DeepSeek-V4.1-Flash-1214, 262,144 context, images on, and the active profile `maya-deepseek-1214-maya-xs.json` has `settings.ablate=true`, parallel=1, drafting=none, prompt lookup=true and fast_prefill=false. The model was already installed and loaded; no new download or reload was needed. A fresh API check shows it is the only full model profile running, with `busy=false` and `queued=0`. An earlier short arithmetic smoke returned 49,403, but two repeated one-line checks returned the wrong integer `49343` (once with ablate=true, once false). A bounded Max-reasoning request with explicit decomposition returned 49,403: 66 prompt tokens, 166 output tokens, 29.2 tok/s prefill, 12.0 tok/s decode, 16.1 seconds. A shorter 96-token Max run was truncated before its final line. Treat exact arithmetic from short prompts as inconsistent; this is a small smoke check, not a quality benchmark. Maya metrics report `ablate=1`, `ablate_default=0`; an explicit request with `ablate=true` succeeded, consistent with Maya's request-level switch. This verifies the route/configuration, not refusal behavior on a controlled refusal A/B test. Maya remains unchanged.

**Upstream release check:** public Project Maya v1.2.18 is the latest release. Its release note is a DeepSeek-V4.1-Flash expert-placement hotfix for AMD Ryzen AI Max (Strix Halo/Gorgon Halo) under Linux; it does not list a GLM-5.3-Flash Windows/NVIDIA speed fix. Maya v1.2.17 introduced DeepSeek-V4.1-Flash-1214 and refusal ablation, and included faster NVIDIA prompt reading for DeepSeek (benchmarked on three V100s). The active profile has refusal ablation on and the tested request explicitly set `ablate=true`. Maya remains on 1.2.18; no engine update, stop, restart or settings change was made.

**Live Maya Web review:** observed the local Models and Monitor pages and read the served Chat/Settings modules. Models has grouped dynamic offers with model/provider/quant, estimated size, capability/requirement notes and Download actions; installed cards expose running status, context, drafting, GPU/image support, engine settings, details, storage, switch/unload and delete. Monitor now shows decode/prefill, request/cache/context data, expert placement, per-GPU memory categories, hardware, system RAM/disk and Recent requests. Settings includes Appearance, Chat defaults, Global instructions, Connect your tools, MCP tools, a separate Token usage page, Usage and savings, Privacy, and About. The native app should mirror the useful features and card structure while retaining its own C++ controls.

**Active model source:** the open Maya Web sidebar still shows the Abliterated profile at 272K, but read-only `/health` and `/api/models` report DeepSeek 1214 at 262,144. Use the API as the active-state source; do not copy the stale sidebar label into Win-Manager.

**Rev 8 clip and Chat fix:** the supplied 19.1-second, 1820×980 recording is Rev 8. It shows a docked composer at several sizes but does not type multiline text, so it cannot verify row growth or font-scaled height. In Rev 24, `ChatShouldFollowLatestDuringStream` now respects the user's `followLatest` choice: manual scroll-up pauses forced following, while active streaming still follows when enabled. The change also prevents thought expand/hide from needlessly pulling the transcript to the bottom. All 14 native regression groups pass at `builds/native-regressions/run-20261215-203252-997-eeab28`. Composer layout, multiline growth, font scaling and actual visual behavior still need acceptance.

**RAM and transfer limit:** this is a 128 GiB machine. Maya's telemetry shows about 103.21 GB of expert data in RAM, 3.9 GB disk-backed and 2.46 GB in VRAM; 14,467 of 15,013 CPU-lane experts are resident (96%). A fresh Windows sample showed 7.33 GiB physically free, 148.07/167.77 GiB committed, Maya at 98.65 GiB working set / 115.34 GiB private bytes, and `C:\pagefile.sys` fixed at 40 GiB with 3.84 GiB currently used. That leaves about 19.7 GiB of commit headroom; another 25 GB committed allocation would exceed it unless other commitments fall or the page file grows. Maya's log says expert-cache pinning failed and it fell back to staged prompt transfers. A larger page file may raise the commit limit but does not add physical RAM or lift CUDA/Windows pinned-memory limits. Do not change warm-cap, mmap, page-file, or CUDA host-pinning settings without a separate plan and recovery check.

**Native agent direction:** Maya Agent's native C++ loop already exposes search/fetch/weather, MCP, Skills and workspace tools. DeepSeek Harness plugin composition and Hermes/Drakula browser patterns are design references, not separate runtimes or dependencies. Interactive browser control and plugin catalog integration remain incomplete; implement in native C++ with task-scoped permissions, explicit approval for actions, bounded page data, and no secret/cookie extraction.

Work order and acceptance:

1. [x] Verify the 1214 profile and perform one short live smoke request; record exact settings and timing above.
2. [x] Review Maya Web Models/Monitor/Settings, current public release and native C++ chat/model paths.
3. [x] Fix manual-scroll follow behavior and run the 14-group native regression suite.
4. [x] Build and verify one signed x64 Rev 24 candidate; confirm both manifests remain `asInvoker`.
5. [ ] Visually accept Chat/composer on displays 1 and 3: resize, compact and multiline typing, font-scaled height, stable bottom dock, follow-latest/manual scroll, thought expand/hide in place, and no transcript repaint during streaming. Keep display 2 free.
6. [ ] Redesign composer and Chat controls to match Maya Web's compact reasoning toggle, single growing input, and modern hover/pressed/focus/disabled states.
7. [ ] Verify dynamic model cards against Maya: provider branding, quant, size, source, requirements, image support, Download and switch states.
8. [ ] Carry current Monitor, Settings and Usage sections into native UI, including Token usage with usage/savings and smooth updates without flicker.
9. [ ] Implement native Browser plugin and plugin catalog inside Maya Agent; reuse patterns from DeepSeek Harness/Hermes/Drakula but do not launch their apps.
10. [x] Capture RAM counters and research the current Windows/CUDA pinning boundary. [ ] Continue read-only options research; do not force another 25 GB allocation.
11. [ ] When UI control is available, open the signed candidate without elevation on display 1 or 3, verify no RunAs/Run Anyway prompt, and leave one instance for Daniel. Do not bypass a security warning.
12. [ ] Keep all existing edits/backups, stay on dev, and do not clean, reset, commit, push, release, or restart Maya unless separately requested.

The system goal remains active. The goal tool can change status but cannot edit its objective; this PLAN section is the current editable goal. The visual launch remains pending because the UI bridge could not send Escape after the screensaver appeared.

## v0.0.8-dev Rev 23 — Maya Web composer parity and native Maya Agent — 2026-12-15

**Current goal:** keep Maya Win-Manager a standalone native Win64 application. Improve Chat and the bottom composer against the live Maya Web interface, carry Maya's latest UI features into native cards and settings, and implement browser/plugin capabilities inside the Maya Agent. Reuse useful patterns from DeepSeek Harness and Hermes/Drakula, but do not require, launch, or embed those separate agent runtimes.

**Live Maya state:** `/health` reports Maya 1.2.18, DeepSeek-V4.1-Flash-1214, 262,144 context, images on, and refusal ablation available/default-on. `/api/models` reports the 1214 profile running; the two older 1017 profiles remain installed and inactive. No Maya setting or process was changed.

**Web review:** the live Maya Chat has a single compact 768 px bottom composer with a separate Thinking control; the Models page uses large rounded cards with provider/model labels, disk size, setup date, context, drafting, image support and model actions. Settings currently includes Appearance/Thinking, Chat defaults, global instructions, Connect your tools, MCP tools, a new Token usage page, Usage and savings, Privacy, and About and updates. Preserve the native C++ UI and use these layouts and features as references.

**Release check:** the local Maya health endpoint reports engine 1.2.18. The public GitHub releases page currently marks v1.2.16 as latest (Dec 13); treat 1.2.18 as the installed local runtime label, not a confirmed public release tag. The upstream release notes add a Qwen4 multi-GPU ACS/IOMMU hotfix and model-performance fixes; no Maya upgrade/restart is authorized in this task.

**Agent architecture check:** production Chat uses the Manager's native C++ tool loop and Maya's OpenAI-compatible API. The release packaging says no DeepSeek Harness, Node, Python, or duplicate model runtime is required; external MCP and Skills are optional adapters. `harness_sidecar.h` has no runtime call site in `MayaNative.cpp`; keep the current one-program design. A true interactive browser plugin is still missing and must be implemented as native code with explicit opt-in, per-action approval, bounded browser data, and no secret/cookie extraction.

Work order and acceptance:

1. [x] Inspect Maya Web Chat, Models and Settings in the running browser; verify the active 1214 model and current profile data through read-only endpoints.
2. [x] Trace the native Chat/tool path and release packaging. Confirm that Maya Agent is compiled into Win-Manager and does not start a separate DeepSeek Harness/Hermes runtime.
3. [x] Match the composer to Maya Web's centered 768 px dock on wide windows while shrinking responsively on narrow windows; keep its single editor, Thinking toggle, and font-scaled multiline growth.
4. [x] Remove stale user-visible “Harness” wording from native tool/approval cards; preserve legacy metadata parsing for existing chats.
5. [x] All 14 native regression groups pass at `builds/native-regressions/run-20261215-190802-487-737389`. Built one isolated x64 Rev 23 candidate at `builds/WinManager/v0.0.8-dev-Rev23-composer-chat-parity/.build-20261215-210952-557-d90735`; Manager SHA-256 `EBBB65660AB2213EDB408ABAF52C571A03A2FAC235D2452DE2A5655DE42C9943`, Worker SHA-256 `B287782505310AA583F00840F686D09E3FE3680842914FE935369C6F9286DE94`. Both Authenticode signatures validate as `CN=Maya Win-Manager Local Publisher` (thumbprint `FA8B8CCD475B77668926C40DC84A5FEDB6FC08AD`); both manifests request `asInvoker`. Production binaries were not replaced.
6. [ ] Visually inspect the signed candidate on displays 1 and 3 only after action-time confirmation; display 2 stays free. Verify the composer at multiple widths/heights, auto-follow/scroll, thought show/hide, tool-result streaming, and model-card layout. Do not touch Maya controls.
7. [ ] Implement a native optional Browser plugin backed by a user-configured loopback CDP endpoint. Keep it disabled until the user opts in; require approval before navigation, clicks, typing, downloads, or form submission; never expose cookies/tokens to the model. Do not add a separate JS/Python runtime.
8. [ ] Compare the native Models cards against live Maya's current card data (provider icon, model name/quant, size/source/date, capability flags, download/switch state) and carry over current Settings sections and modern toggle/button states.
9. [ ] Finish RAM/CUDA research from current counters and Maya memory guidance. Latest sample: 127.8 GB visible RAM, 8.6 GB available, Maya working set about 98.5 GB, and 20.5 GB commit headroom. An extra 25 GB reservation exceeds commit headroom and available physical RAM; do not change warm-cap, mmap, pinning, or Maya settings. CUDA cannot make additional physical RAM available, and NVIDIA warns that excessive host-page pinning reduces memory available for paging.
10. [ ] Record visual acceptance, remaining browser feature work, signatures, and test results here and in CHANGELOG. Preserve the dirty worktree, stay on `dev`, and do not publish or clean/reset anything unless separately requested.

The system goal currently still contains the older v0.0.7-dev wording. Its goal tool only changes status, not objective text, so this dated PLAN section is the current editable objective; keep the system goal active. The candidate has not been launched for visual acceptance. A valid local self-signature and `asInvoker` avoid an elevation request, but cannot guarantee the absence of a SmartScreen warning for a new build.

## v0.0.8-dev Rev 22 — Chat continuity and Maya parity — 2026-12-15

**Current goal:** continue the native C++ Maya Win-Manager as a standalone Maya Agent. Port useful Maya Web features and the browser/search, MCP/plugin, vision, workspace, and skill patterns from DeepSeek Harness and Drakula/Hermes into the Manager itself. Do not require or run a separate Harness app. Keep Maya's upstream web engine unchanged.

**Live state:** Maya 1.2.18 is the latest official release and is running with the installed DeepSeek-V4.1-Flash-1214 profile. The install and short live response checks were completed before this checkpoint; they showed refusal ablation enabled, 12.3 tok/s decode and 28 tok/s prefill on one short request. These are sample results, not a sustained benchmark. Maya remains untouched; the latest desktop inventory showed no Maya Win-Manager process/window, so a signed candidate still needs a visual launch check. Do not stop or restart Maya. The system goal remains active; this file is the current editable work plan.

**Verified source/UI state:** Maya Web has a bottom composer with one growing editor and a compact reasoning pill; model catalog entries are rounded cards with provider, quant/size, source details, install state, and Download actions; Monitor exposes throughput, context, expert placement, GPU fill, hardware, system RAM, disk activity, and recent requests. Win-Manager source already has owner-drawn model cards, catalog metadata and row Download actions, a native tool loop, built-in search/fetch/weather, local skill catalog, workspace tools, and MCP connectors. Production code does not invoke the DeepSeek Harness sidecar; remote Harness transport headers currently remain as unused/legacy code and are not an app dependency. Visual parity and reliable use of available tools still need live acceptance.

Work order and acceptance:

**Latest Maya catalog and plugin review:** The live v1.2.18 catalog has grouped, downloadable entries with Maya setup formats, community quants, size, provider, requirements/capabilities and notes. Native Win-Manager already reads Maya's `/api/catalog` and paints owner-drawn cards with model-family/quant, size, provider, source/date, description, brand avatar, install/download state and a Download action; keep this dynamic rather than duplicating the catalog. The live `/api/models` endpoint confirms `deepseek-v4.1-flash-1214` is running and the Abliterated/older profiles are not. Maya Web's sidebar still displayed the Abliterated label and 272K, so the sidebar is stale relative to both `/health` and `/api/models`; no runtime setting was changed.

**Native agent plugin direction:** Public DeepSeek Harness describes a Cordis, plugin-first architecture and ships its own web UI; Hermes documents browser tools over CDP. Maya Win-Manager should port the useful browser/session, tool-discovery, skill, and plugin-catalog patterns into its own C++ Maya Agent. No DeepSeek Harness or Drakula/Hermes runtime is to be installed or launched. Existing MCP connectors remain optional integrations, not the native browser implementation. Keep browser access opt-in with task-scoped permissions and approvals.

1. [x] Install and briefly test Maya-XS DeepSeek-V4.1-Flash-1214. Profile `maya-deepseek-1214-maya-xs.json` runs at 262,144 context with images and refusal ablation enabled. Short answers were correct and included reasoning; the latest sample was 12.3 decode / 28.0 prefill tok/s. This does not prove refusal behavior or sustained throughput.
2. [x] Check the current Maya Web pages and upstream release. The `/models`, `/chat`, and `/monitor` layouts were inspected read-only. GitHub identifies v1.2.18 as Latest; its AMD Ryzen AI Max UMA memory-accounting hotfix is not specific to this RTX 4080 host. Keep the current engine; no engine lifecycle action is part of this work.
3. [x] Keep the agent integrated in Maya Win-Manager. The production chat path calls Maya directly from native C++ and runs its own tool loop. Built-in web search, fetch/weather, skills, local workspace tools, MCP and media/vision handoff are native Manager capabilities. Do not package, install, or launch a separate DeepSeek Harness or Drakula/Hermes runtime.
3a. [ ] Add actual browser interaction as a native Maya Agent plugin: inspect a page, navigate and act through a task-isolated browser session; stream progress/results into the existing chat without refreshing the transcript. Add a visible opt-in and approval gates before page data or actions are available. Current `web_search`/`web_fetch` are not browser automation.
4. [x] Fix the successful tool-answer completion path that repainted the whole transcript. Tool summaries are already streamed in-place; finalizing a successful tool answer now keeps that transcript rather than falling back to `RenderChat(true)`. The tool-link message index is kept correct after the assistant answer is persisted. Errors, stops, and file attachments retain the full recovery render.
5. [ ] Continue Chat acceptance: no page/transcript refresh during token streaming, latest answer follows while enabled, thoughts expand and hide in place, colors distinguish You/Maya/thought, and model/reasoning/tool actions work. Verify normal text, tool results, interrupted/error results, and long chat behavior.
6. [ ] Finish the composer against Maya Web and Daniel's Rev 8 resize recording: one field, docked at the bottom, row-by-row growth tied to selected font size, compact single-line state, attachment/reasoning controls, and stable width/height across monitors 1 and 3. Display 2 stays free. No new unsigned build may be opened.
7. [ ] Visually verify owner-drawn model cards against the live catalog: matching provider icons, model family/quant, accurate download size/source/description, install/running state, and actionable Download/Switch controls. The data path and card fields are already dynamic from Maya `/api/catalog`; focus acceptance on layout, clipping and download/switch behavior. Scroll stays under the fixed header.
8. [ ] Modernize and verify Chat controls, reasoning toggles, buttons, hover/pressed/focus/disabled states, and native agent tool controls using Maya Web's current visual language.
9. [ ] Finish the read-only RAM/CUDA investigation. A fresh OS sample shows 127.8 GB visible RAM, 8.1 GB physically free, and 20.1 GB commit headroom; `maya-ds4.exe` is using about 99.7 GB working set. That does not leave safe room for another 25 GB allocation. Do not raise warm-cap or host-pinning settings: the prior 72-GB warm-cap attempt crashed, and Maya docs describe SSD-backed expert reads as the fallback when weights do not fit. `--mmap-experts off` copies only what fits into RAM and is not documented as faster. Explain CUDA pinned host memory separately from ordinary pageable RAM.
10. [x] All 14 native regression groups passed at `builds/native-regressions/v0.0.8-dev-Rev22-chat-tools/run-20261215-182609-211-14ba24`. Built one x64 candidate at `builds/WinManager/v0.0.8-dev-Rev22-chat-tools/.build-20261215-202752-618-d98860`; both executables have valid Authenticode signatures from `CN=Maya Win-Manager Local Publisher`, and the embedded manifest is `asInvoker`. Production binaries were not replaced.
11. [ ] Launch the signed candidate for visual acceptance after the required action-time confirmation. Check whether local signing removes the Windows warnings; do not disable Defender/SmartScreen or use elevation. A valid local signature and `asInvoker` manifest avoid an elevation request, but cannot guarantee public SmartScreen reputation.
12. [ ] Record visual/live acceptance and remaining limits here and in CHANGELOG. Preserve the existing dirty worktree, stay on `dev`, and do not publish or clean/reset anything unless separately requested.

## v0.0.8-dev Rev 20 — Maya parity, model-switch reliability, Chat, and RAM — 2026-12-15

**Current goal:** finish the 1214 DeepSeek model verification, then continue the native C++ Maya Win-Manager work against Maya 1.2.18. Keep the Manager's Maya Agent/tools self-contained; do not install or embed separate DeepSeek Harness or Drakula/Hermes applications. Keep Maya's upstream browser engine unchanged.

**Live state:** Maya 1.2.18 is serving DeepSeek V4.1 Flash 1214 on port 8082 at 256K context. Refusal-direction ablation is configured and reported enabled. The existing Win-Manager Rev 8 window is open, but its profile combo/header still shows the previous Abliterated profile and 272K context. Maya's API reports the 1214 profile running. Keep Maya and the single open Manager alive while changing source; do not use Maya Stop/Restart during this work.

Work order and acceptance:

1. [x] Finish and verify the Maya-XS 1214 install. The pack occupies 278,127,785,565 bytes (about 278.1 GB); profile `maya-deepseek-1214-maya-xs.json` uses 262,144 context, images on, parallel 1, prompt lookup on, DSpark off, and `ablate: true`. `/health` reports the 1214 model and refusal ablation available/default-on. Two short math requests returned correct answers with reasoning present; the latest measured 12.3 decode tok/s and 28.0 prefill tok/s (48 prompt / 41 output tokens, 5.05 s). The earlier sample was 11.5 / 22.8 tok/s. These are short-request samples, not a sustained benchmark. Do not claim the ablation behavior itself is proven by harmless prompts.
2. [x] Inspect Maya's live Models page and official Maya release. The web catalog shows the 1214 model family/quants with sizes and download actions; installed model cards expose running state, context, draft, GPU, image support, settings, details, and storage. Official Project Maya v1.2.18 was released 2026-12-15 and fixes an AMD Ryzen AI Max UMA memory accounting issue; the installed engine reports the same version. Continue mapping newer Chat, Monitor, Usage, settings, and model controls into the native app.
3. [ ] Repair Manager profile state after a Maya model switch. Source now refreshes the local profile list before resolving Maya's returned `to` profile; add/keep regression coverage for a profile created after Manager startup. Acceptance requires a signed Rev 20 Manager to show 1214 / 262K and persist that selection without restarting Maya during validation.
4. [ ] Match the Maya model-card flow. Source now stacks installed models and the full-width catalog vertically, eliminating the blank left half seen in the live Manager at the bottom of its catalog. Verify installed/catalog cards, provider icons, sizes, notes, download/switch actions, and scroll below the fixed app header.
5. [ ] Continue Chat/composer fixes from prior instructions: one font-scaled editor, bottom dock, multiline growth, live stream following, latest-answer visibility, in-place thought show/hide, distinct You/Maya/thought surfaces, reliable tool cards and model/reasoning controls, and no whole-chat/page refresh or flicker. Match the current Maya web composer and verify on the signed candidate.
6. [ ] Integrate browser/search, vision, tools, MCP/plugin, and skill patterns directly in the native Maya Agent. The user must not need a separate Harness app; the model should call available tools itself and return a sourced result. Keep consent/approval boundaries for consequential external tools.
7. [ ] Modernize button/toggle states and cards using Maya's current visual language; verify hover, pressed, disabled, active, focus, and scaling states on display 1 or 3. Leave display 2 available.
8. [ ] Research host RAM versus CUDA/pinned-memory and Maya expert-cache limits with current logs, physical/commit headroom, official Maya/Strata reports, and NVIDIA docs. At the last read the 128-GB host had only 8.9 GB physical RAM free while 1214 was loaded; do not force another 25 GB into Maya or raise warm-cap until a reversible, measured plan has safe headroom. Explain the distinction between ordinary RAM, pinned host RAM, VRAM, and file-backed experts.
9. [ ] Run the requested regression suite, build one x64 candidate under `builds/WinManager/v0.0.8-dev-Rev20-*`, sign Manager and Worker with the local trusted publisher certificate, verify Authenticode and the `asInvoker` manifest, then visually validate from Explorer without elevation. Never launch an unsigned build. Keep only one Manager window, and never close or restart Maya during validation.
10. [ ] Record tested outcomes and remaining limits in PLAN/CHANGELOG. Preserve the existing dirty worktree, stay on `dev`, and do not publish or clean/reset anything unless separately requested.

## v0.0.8-dev Rev 16 — Maya parity, native agent, and memory audit — 2026-12-15

**Goal:** finish the 1214 DeepSeek install/test, then continue the native Maya Win-Manager goal with the newest Maya UI/runtime behavior, a built-in Maya Agent tool layer, a repaired native Chat/composer, and an evidence-led host-memory investigation. Keep development on `dev`, preserve the current uncommitted work, and do not replace production binaries until a signed candidate is verified.

Work order and acceptance:

1. [ ] Let the in-progress `deepseek-1214-maya-xs` download finish without interrupting Maya. Verify all setup checks and the generated model profile before switching.
2. [ ] Use Win-Manager to activate the 1214 model after the download. Enable Maya's 1214 refusal-direction ablation for this standard model, retain Fast Prompt Reading for its profile, and verify the actual loaded settings. Measure health, warm decode tokens/s, prompt prefill tokens/s, RAM/VRAM, and refusal behavior; distinguish it from the already pre-abliterated KiwiMaker profile.
3. [ ] Inspect the current local Maya web app and the latest official release notes. Map newly available model, chat, monitor, usage, settings, and engine controls to the native Win-Manager where applicable; keep the manager native C/C++ and preserve Maya's upstream browser engine.
4. [ ] Continue the native Maya Agent architecture: integrate the useful browser/search, vision, tools, MCP/plugin, and skill patterns from DeepSeek Harness and Drakula/Hermes directly into Win-Manager. Do not require installing or embedding those separate harness applications. Make tool execution available to the model through the Manager's own controlled tool loop.
5. [ ] Rework Chat and its composer against Maya's current page and earlier constraints: one editor, bottom-docked/floating behavior, multiline growth, live stream following, in-place thought show/hide, attachment and reasoning controls, and no whole-chat/page refresh while streaming or expanding thoughts.
6. [ ] Modernize native buttons, toggles, model/catalog cards, and status cards using Maya's current visual language. Preserve catalog metadata and actions (provider/source, quant, size, details, download state, switch) and verify mouse-over, pressed, disabled, and active states.
7. [ ] Research why the 128-GB host leaves RAM unused while Maya relies on SSD expert offload. Trace the actual Maya/CUDA allocation and expert-cache path, available physical/commit limits, and current tuning. Propose a measured, reversible way to increase Maya's RAM use by roughly 25 GB if headroom permits; do not blindly raise warm-cap or change CUDA/system limits during active model work.
8. [ ] Build the next x64 `v0.0.8-dev Rev 16` candidate in the existing builds layout. Sign both Manager and Worker with the local trusted publisher certificate, verify Authenticode and the `asInvoker` manifest, and start only that signed candidate non-elevated from Explorer. Keep one Manager open on monitor 1 or 3; leave monitor 2 free. If a security dialog persists, diagnose it rather than weakening Windows security.
9. [ ] Record findings and acceptance in PLAN/CHANGELOG. Preserve current working changes and stay on `dev`; publish only when the candidate is ready and the existing release instructions authorize it.


## v0.0.8-dev Rev 15 — search result quality — 2026-12-15

- [x] A live Bing RSS query for a Project Maya release returned unrelated ANAF pages. The native Bing fallback now requires at least two distinct query terms to match a result title/snippet; otherwise it discards those results and returns a clear failure instead of evidence that could mislead the model.
- [x] The Project Maya Releases API shortcut now requires explicit recency wording (`latest`, `newest`, `most recent`, `current version`, `new release`, or `up to date`). A request naming a specific version remains on general search rather than silently being answered with the latest release.
- [x] Added an opt-in current-source integrated-search test mode and fixtures for relevant Bing results, irrelevant-result rejection, and the latest-release routing boundary.
- [x] All 14 native regression groups pass at `builds/native-regressions/v0.0.8-dev-Rev14-search-quality/run-20261215-014120-165-254a82`.
- [x] Live native checks: an explicit newest-Project-Maya query returned v1.2.16, its publication date, and the official GitHub tag URL from GitHub Releases metadata. An ordinary CUDA query returned relevant NVIDIA sources once; later DuckDuckGo HTTP 202 and unrelated Bing results were surfaced as a failure, and the unrelated results were discarded. A general Project Maya release query returned the official releases index, but its snippet was stale, so it is not acceptance evidence for the newest release.
- [x] Built isolated x64 candidate at `builds/WinManager/v0.0.8-dev-Rev15-search-quality/.build-20261215-034556-215-9df3ab`. MayaNative SHA-256 `89A784E6A3407019BC02DE9B85D9FD531D39A12F0C092D8EBC7DC85660DF1B55`; Worker SHA-256 `A0D29D3BB59D0D1F4401DA8FA55E0600EBAA48850D31327A356BBADD1EF8D997`. Both are validly signed by `CN=Maya Win-Manager Local Publisher`; production executables were not replaced.
- [ ] Reliable general live search is not yet accepted. No Tavily/Brave key or SearXNG endpoint is configured; no-key providers are intermittent. The model-driven tool loop has not been exercised in the live Manager.
- [ ] Chat, Chat Defaults, Usage, composer and gallery visual acceptance remain open. The only Manager process remains Rev 8 (PID 10804); the signed Rev 15 candidate has not been opened.
- [ ] Maya health remains `ok` with DeepSeek V4.1 Abliterated at 272K context, but `/status` reports `busy:true`, `queued:0`. No model request, Broker activation, media handoff, or Maya lifecycle action was made; live Broker/gallery acceptance remains open.

## v0.0.8-dev Rev 14 — responsive composer width — 2026-12-15

- [x] Reviewed the Monitor 1 recording at ten sampled frames. The dock stayed bottom-aligned while the window resized, but its 920-logical-pixel maximum left it at about 70% of the chat surface on wide sizes.
- [x] Removed the fixed width cap. The composer now tracks the full chat column with a 16 px inset on each side, while preserving the bottom dock, one editor, and multiline growth.
- [x] Added a wide-window layout regression case based on the recorded chat-column geometry; updated the manager-title revision expectation to Rev 14.
- [x] All 14 native regression groups pass at `builds/native-regressions/v0.0.8-dev-Rev14-composer-width/run-20261215-004921-652-83da90`.
- [x] Built isolated x64 candidate at `builds/WinManager/v0.0.8-dev-Rev14-composer-width/.build-20261215-025100-498-0165f4`; both executables have valid local Authenticode signatures under `CN=Maya Win-Manager Local Publisher`. GUI SHA-256: `DC90303C7D54BF1137B1E4EEA506772B58E72017642C830E18CAC89224288042`; Worker SHA-256: `FD7956A3968FD70993CF5C7C7B966C4C9701E2967E37411D174D7BDB0321638D`. Production executables were not replaced.
- [x] Revalidated current Broker source: all 17 offline smoke targets pass at `builds/Broker/tests/v0.0.8-dev-Rev14-current/offline-smokes-20261215-005734-311-905202`. A signed x64 Broker candidate is at `builds/Broker/v0.0.8-dev-Rev14-current/candidate-20261215-005915-197-da1001/MayaBroker.exe` (SHA-256 `34524B2F63B1763F097E54431C4B80CF791DF86D0EDC39BDF5707D44C11037F4`); production Broker was not replaced.
- [x] Read-only Broker checks listed 275 HF model repositories with `token_exposed:false` and no private entries, listed 19 gallery artifacts and the `media_catalog`/`media_generation` MCP tools, and found Maya busy with zero queued requests. The Broker preflight correctly refused activation without changing Maya.
- [x] The current Broker candidate downloaded one account-owned 65,616-byte `.safetensors` file at a pinned commit, verified its SHA-256 and one-tensor Safetensors header, and returned `token_exposed:false`. It was not loaded; this validates the bounded transfer path, not a usable inference model.
- [ ] Live visual acceptance pending. The current single signed Manager window remains open; Maya was not stopped, restarted, or sent a test request.
- [ ] Current-source live media handoff/restoration, Manager gallery visual acceptance, live Maya Agent web search, and Chat/Chat Defaults/Usage visual acceptance remain open. Maya reported `busy:true`; do not run lifecycle/media tests until its workload is idle.

## v0.0.8-dev Rev 13 — chat tool use, streaming, thoughts, catalog — 2026-12-15

Work order:

1. [x] Make Maya Agent choose native web/weather/workspace tools and enabled Broker/MCP tools from one routing path. Browser actions are distinct from web search; ambiguous connected capabilities trigger `tool_search` before the model proceeds. Browser, screenshot, current-information, and case-variant prompts are covered.
2. [x] Keep the active conversation pinned to the latest streamed text even if the user had scrolled up, and restore the latest position after a live transcript edit. Normal reading/scrolling resumes after generation ends.
3. [x] Make expanded thoughts easier to read with a 12 pt non-italic body and consistent live/elapsed labels. Show/Hide remains an in-place transcript edit.
4. [x] Make model-catalog Download actions larger and distinct, keep the model title clear of the action, and show the catalog entry ID when Maya supplies no repository/source field. Preserve catalog-provided sizes, providers, and descriptions without inventing fields.
5. [ ] Review the existing one-editor bottom-docked composer in the signed window. It already sends on Enter, inserts a line on Shift+Enter, and expands from the selected font metrics; the user reports its appearance is still unacceptable, so do not mark composer acceptance until a live visual check and follow-up are complete.

- [x] All 14 native regression groups pass at `builds/native-regressions/v0.0.8-dev-Rev13-chat-agent/run-20261215-003128-262-0c89d2`.
- [x] Built isolated x64 candidate at `builds/WinManager/v0.0.8-dev-Rev13-chat-agent/.build-20261215-023316-775-16e147`; both files have valid local Authenticode signatures under `CN=Maya Win-Manager Local Publisher`. GUI SHA-256: `CB6FC85FE122FC591D7B6AA73C7A04B38266655A8FF7B0C710327BDD1BC0910F`; Worker SHA-256: `995C26DEAB1520D9580F2EDA7E50CDA8CAE04579DA3EFDF9C82D5D5C4DC200B7`. Production executables were not replaced.
- [ ] Visually inspect Chat, composer, thoughts, and model catalog in the signed Manager on display 1 or 3. Display 2 stays free. If desktop control remains unavailable, record that as an acceptance blocker rather than claiming visual verification.
- [ ] Validate an actual agent web-search interaction and connected-tool handoff only when the Maya workload can be safely tested. Maya currently remains running; no live request, stop, or restart was sent for this revision.
- [ ] Complete Broker acceptance and keep exactly one Maya Win-Manager window open after signed visual acceptance. No commits or pushes until requested.

## v0.0.8-dev Rev 9 — tool reliability and chat acceptance — 2026-12-14

- [x] Fix the tool-loop regression that disabled `web_search` after the first result on every request. General research now retains search access for up to three calls; explicit “exactly one” requests still stop after one.
- [x] Expand the bounded tool loop to six rounds and update the agent instructions to use distinct targeted searches only when returned evidence leaves a material gap.
- [x] Add regression coverage for one-search requests and the three-step general search budget.
- [x] All 14 native regression groups pass at `builds/native-regressions/v0.0.8-dev-Rev9-tool-reliability/run-20261214-213142-815-af325c`.
- [x] Built isolated x64 candidate `builds/WinManager/v0.0.8-dev-Rev9/.build-20261214-233342-001-bd13f7`; both PE checks passed and both files have valid Authenticode signatures under `CN=Maya Win-Manager Local Publisher` (thumbprint `FA8B8CCD475B77668926C40DC84A5FEDB6FC08AD`). GUI SHA-256: `D31CE8CDF51C85285CB05BC15F2DD606186AD4D919FF5068228DD07EA84B8CE6`; Worker SHA-256: `0CE69F3B1A3A1743029428634FDBFC1108C6A1365F790AD0C0CF91D0EE646754`. Manifest is `asInvoker`; candidate-only build left production executables unchanged.
- [ ] Audit the standalone native tools against DeepSeek Harness and Hermes. The app already embeds web/weather/fetch, workspace read, skills, Vision-through-Maya, Broker media and MCP compatibility; identify and implement the most useful missing native capabilities. The private Drakula source could not be reached from this Windows shell (`malkah` does not resolve), so do not claim a direct Drakula code port.
- [ ] Visually inspect automatic follow-latest, thought Show/Hide styling, and composer in the signed Rev 9 UI on display 1 or 3. Windows may show its unrecognized-app prompt for this local certificate; the user has authorized Run anyway for signed builds. Display 2 and Maya Engine/API/Broker remain untouched.
- [ ] Leave one signed Manager window open after visual acceptance. Live model tool selection remains unverified while Maya's active workflow must be preserved; do not commit or publish before the acceptance gate.

## v0.0.8-dev Rev 8 — tool completion, chat follow, thoughts, compact composer — 2026-12-14

- [x] Make the agent's built-in tool policy explicit: directly use web search for online/current information, weather for forecasts, page fetch for a named public page, and the relevant workspace/connector tool when requested. Tool discovery adds a found optional schema for the next model round; the agent is instructed to run available tools itself rather than ask the user.
- [x] When the model reaches the tool-call round limit, stop executing further calls and offer one synthesis-only round grounded in completed tool results. The final response is instructed to cite returned URLs and identify gaps instead of inventing missing results.
- [x] Expand search-subject extraction to handle summary/resume phrasing without including the instruction prefix in the query.
- [x] Render expanded and streaming thought text with the same readable, non-italic card style. Preserve the in-place Show/Hide control.
- [x] Restore Maya Web's compact single-line composer row with inline controls; multiline drafts and attachments expand the same bottom dock. Width and vertical position use the selected font's single-line height.
- [x] All 14 native regression groups pass at `builds/native-regressions/v0.0.8-dev-Rev8-chat-rerun3/run-20261214-210259-688-0362d2`.
- [x] Built isolated x64 candidate `builds/WinManager/v0.0.8-dev-Rev8/.build-20261214-230728-956-23765a`; PE checks passed. GUI and Worker Authenticode signatures are both Valid under `CN=Maya Win-Manager Local Publisher` (thumbprint `FA8B8CCD475B77668926C40DC84A5FEDB6FC08AD`). GUI SHA-256: `CB5B9772044CDD111FA98A62F0B45EF96CAF2BB73276E2D5675EFB5B888562FB`; Worker SHA-256: `D0DBC9B5E6F6B1D18BE4F07B4A5D272755C9D17599411333C86828A473C5E6E3`. Candidate-only build left production executables unchanged.
- [ ] Launch the signed candidate and visually inspect Chat, follow-latest, thought Show/Hide, compact and expanded composer, and Models catalog on display 1 or 3. Windows SmartScreen still reports the locally signed build as unrecognized; per action-time confirmation, wait for approval before choosing Run anyway. Do not query or restart Maya Engine/API/Broker; keep display 2 untouched and leave one signed Manager open.
- [ ] Record the candidate path and visible results. Live model tool selection remains unverified because no Maya chat request may be sent during the active workload. Do not commit or publish before the acceptance gate.

## v0.0.8-dev Rev 7 — tool routing, follow-latest, thoughts, composer — 2026-12-14

- [x] Keep the native Agent's built-in tools available, pass only relevant Broker/MCP schemas to Maya initially, and let `tool_search` add a discovered external tool before the next model round. This avoids flooding the model with every optional connector and makes discovery useful.
- [x] Strengthen the native tool-use instruction: the Agent must execute a registered tool itself, not ask the user to run it. Existing built-in search/weather routing, MCP approval gates, and Broker permission checks remain in place.
- [x] Keep the selected chat at its newest message after a transcript rebuild while follow-latest is enabled; preserve the reader's position when they scroll up. Thought Show/Hide remains an in-place transcript edit, with a card-toned background and explicit Hide control.
- [x] Rework the composer into one full-width, font-scaled editor row above its own rounded toolbar row, with larger controls and responsive width. It grows as typed lines are added and stays docked above the chat bottom.
- [x] Verify catalog field mapping against Maya's local `model_pull.py`: `size_gb`, provider (`by`), family/name, note, source, installed status and the per-card Download action are supported. Live download was not exercised because Maya's running API is being preserved.
- [x] All 14 native regression groups pass at `builds/native-regressions/run-20261214-200438-296-db7ed0`.
- [ ] Build and verify a local Authenticode signature on the isolated x64 Rev 7 GUI and Worker candidate; production binaries remain untouched.
- [ ] Visually inspect Chat, streaming follow, thought Show/Hide, composer sizing and the cached Models catalog on display 1 or 3. Do not query or restart Maya Engine/API/Broker, and leave exactly one locally signed Manager open.
- [ ] Record the candidate path and visible results. Do not commit, push, tag or publish before the acceptance gate.

## v0.0.8-dev Rev 3 — chat, tools, and catalog corrections — 2026-12-14

- [x] Make first-party search, weather, page-fetch, and enabled skill tools discoverable to the native Agent. Automatically select the built-in search or weather tool for matching requests; never ask the user to run it. Stop with a visible error instead of presenting a failed search as verified.
- [x] Limit a successful web search to one call per user turn, then synthesize from its results. Make search-provider JSON formatting safe when optional fields are null or absent.
- [x] Show concise, readable native tool summaries with query, location, or URL; keep complete tool arguments available on expansion.
- [x] Keep streaming output at the bottom when the reader is following the conversation, and make Latest jump to the final message. Preserve the reader's position when they have scrolled up.
- [x] Make Show/Hide thoughts update the existing message in place, keep Hide visible at the thought heading, and preserve the conversation position.
- [x] Keep one font-scaled composer editor attached to the chat bottom dock; size it as lines are added and keep its controls aligned.
- [x] Show accurate model catalog size and provider data when Maya supplies it, an explicit unavailable-size label when it does not, and a per-card Download action/status.
- [x] Add the visible `Rev 3` build marker to the Manager title.
- [x] Run all 13 native regression groups successfully at `builds/native-regressions/run-20261214-142836-159-7db902` (captured in `builds/native-regressions/rev3-tests-20261214-162835905.out.log`).
- [x] Build the isolated x64 candidate at `builds/WinManager/v0.0.8-dev-Rev3/.build-20261214-163231-989-b4264c`; both PE checks passed and both Authenticode signatures verified as `CN=Maya Win-Manager Local Publisher` (thumbprint `FA8B8CCD475B77668926C40DC84A5FEDB6FC08AD`). GUI SHA-256: `7631FC2D40CA13D336AD3E52A47A3E9CD5B981DE1826CFCB1C623EA3389288B8`; Worker SHA-256: `850E8690A5B8040E52E61447D627A9961F0E1E56B2837334D66FF4D60B851822`. Production binaries were not replaced.
- [ ] Inspect Chat, live typing/stream follow, thought Show/Hide, composer layout, and model catalog Download controls on display 1 or 3. Keep Maya Engine, API, Broker, and display 2 untouched; leave exactly one locally signed Manager open.
- [ ] Record the candidate path and observed visual results, then close this Rev 3 checkpoint. Do not commit, push, tag, or publish before the acceptance gate.

**Launch blocker:** The old Rev 2 Manager was closed normally to switch versions. Opening the signed Rev 3 candidate through Explorer did not create a MayaNative process; Windows started `CHXSmartScreen.exe` at the same time. Computer-use inspection failed with `GetCursorPos failed: Access is denied (0x80070005)`, so the prompt could not be inspected or accepted. No Manager is currently open. Maya remains the same PID 2672 with listener owner PID 37696 on port 8082. Do not treat Rev 3 as visually accepted until it is launched and reviewed.

## v0.0.8-dev Rev 2 — Maya Agent chat and catalog — 2026-12-14

- [x] Make current-news and online-search requests select the native web-search tool. List real tool capability in Chat Defaults, stop a turn after a failed web tool, and never let an error result be presented as verified research.
- [x] Accept a valid SearXNG base URL supplied alongside an explicit search-engine instruction and route it through the same provider fallback chain. Keep the saved SearXNG setting as the default fallback.
- [x] Keep the chat marked as streaming until the last buffered text and reasoning are flushed, so the final batch follows the latest message.
- [x] Restyle collapsed thoughts with the purple accent and bold disclosure, while retaining the in-place Show/Hide behavior.
- [x] Give the Thinking selector enough width to show the full selected reasoning level; keep the single bottom-docked, font-scaled composer.
- [x] Keep model-card metadata wired to catalog size, provider, quant/family, source/description and the existing Download action.
- [ ] Run the native regression suite and check the catalog metadata/download UI in the signed Rev 2 candidate.
- [ ] Verify the candidate is locally signed, launch one non-elevated Manager from Explorer on display 1 or 3, and inspect Chat and Models. Do not touch Maya's engine/API/Broker or monitor 2.
- [ ] Record the candidate path and signature, confirm the one open Manager, then close this Rev 2 checkpoint.

## Screenshot corrections and Qwen4 acceptance — 2026-12-14

- [x] Make an in-progress Maya update unmistakable: the amber status card names the target, says Maya is rebuilding and Win-Manager is active, animates its trailing dots, and shows elapsed time. The About page also explains that the Manager is monitoring the API return.
- [x] Stop header controls leaving stale/overlapping owner-drawn labels when the row reflows; repaint the header surface and only its controls after placement.
- [x] Match Maya Web's composer layout: short drafts stay on one row; when text or attachments expand it, the single font-sized editor uses a full-width row above the anchored attachment, Thinking, and Send toolbar in the same rounded dock.
- [x] All 13 native regression groups pass after the expanded-layout correction at `builds/native-regressions/composer-maya-web-tall-20261214/run-20261214-051434-872-e9fbc6`. Built an isolated x64 candidate at `builds/WinManager/user-maya-web-tall-composer-20261214/.build-20261214-071600-431-1d83f0`; both PE checks passed. `MayaNative.exe` SHA-256: `4019F39ACCBECFC6FE0D627BDA6A657DA987A96B8033A8183185BD1E5235C1D4`. Production executables and Maya were untouched.
- [ ] Visually inspect the new candidate on monitor 1 or 3 for header alignment, both composer states, live typing, reasoning selection, streaming and page/scroll flicker. Keep the visual gate open until the current build is observed.
- [ ] Through Win-Manager, install and test the strongest Qwen4 model in the live catalog. Current catalog evidence is Qwen4-35B-A3B UD-Q8_K_XL (62.3 GB, text-only, Unsloth); there is no Qwen4-32B entry. The current DeepSeek model remains loaded until a controlled Manager switch is performed.
- [ ] Keep voice/dictation deferred until the v0.0.8 visual and acceptance gates pass.

## Composer and redraw corrective candidate — 2026-12-14

- [x] Matched the native composer to Maya Web's single 16 px multiline field, 1.5× font-derived line height, bottom dock, and `Thinking · {level}` toggle. The native field remains a single Rich Edit control; its height is calculated from its assigned font.
- [x] Move draft-height measurement from Rich Edit's pre-display `EN_UPDATE` notification to post-change `EN_CHANGE`, so the composer follows the committed text after typing and clearing.
- [x] Keep the update status card authoritative while an engine update is active. It shows the target and elapsed time, pulses amber, and reports when Maya's API is offline while Win-Manager monitors for return.
- [x] Use the same `LayoutHeaderControls()` path for normal and compact layouts, avoiding separate placements of the same top-row controls.
- [x] Add an offline regression assertion for update progress text, including target version, offline state, active monitoring, and elapsed time.
- [x] Keep the update phase text compact enough for the header status row; test the offline status line length as well as target, API state, and elapsed time.
- [x] Repaint the owner-drawn header under old and new button bounds after reflow, fixing stale overlapping control labels.
- [x] Keep the composer visibly outlined while unfocused and retain its focus accent when active.
- [x] Fixed the custom placeholder repaint on empty/nonempty transitions. It now invalidates the input once when the first character appears or the field becomes empty, instead of leaving stale placeholder pixels or repainting on every keystroke.
- [x] Aligned the Thinking chip paint and measurement to the button's assigned font; its initial label now matches Maya Web before health data loads.
- [x] Reduced unnecessary full-child redraws during page navigation, scrolling, and composer resizing. Nested layout now invalidates moved controls individually while the parent repaints only the clipped content region.
- [x] All 13 native regression groups passed at `builds/native-regressions/composer-flicker-20261214-retry1/run-20261213-234122-793-05c89a`.
- [x] Built an isolated x64 v0.0.8-dev candidate at `builds/WinManager/composer-flicker-20261214/.build-20261214-014307-587-d22750`. `MayaNative.exe` SHA-256: `700D523C7DE7152922D63D4A66564F5784591636020ACCB4BBEA46435A98ED08`; `MayaManagerWorker.exe` SHA-256: `9DC52A7A96E9B77D10BF7028B53ABE102AADE09668354FA5391E2B82EB8C9AD4`. PE checks passed for x64 and no browser runtime. The candidate is unsigned and production files were not replaced.
- [x] Maya PID 10784, Broker PIDs 30244/37024, and listener `0.0.0.0:8082` were preserved. No Maya Win-Manager process was present at the final process check.
- [ ] Visually verify the candidate on monitor 1 or 3 while typing, clearing the placeholder, growing rows, toggling Thinking, switching pages, scrolling, and observing streaming. Keep the flicker issue open until those live checks pass.
- [ ] Download and test Maya catalog's highest-precision Qwen4 variant through Win-Manager. Do not claim Qwen4-32B: the current catalog reports Qwen4-35B-A3B, and the 62.3 GB UD-Q8_K_XL choice still needs Manager visual acceptance and a safe model-switch window.
- [ ] Keep voice/dictation deferred to v0.0.9-dev until the v0.0.7/0.0.8 composer and no-flicker acceptance passes.

## Latest Broker candidate and offline acceptance — 2026-12-13

- [x] Built current Broker sources as an isolated x64 candidate at `builds/Broker/current-20261213/candidate-20261213-192456-996-4113e3/MayaBroker.exe`. The candidate reports version 0.0.1/x64, passed PE checks with no browser-runtime imports, and has SHA-256 `67E90D7C807A8F5539BC7139D81F0663352005696C54F37EAAF45DA061BCAADF`. It is unsigned; the production Broker was not replaced.
- [x] All 17 current offline smoke targets passed at `builds/Broker/tests/current-20261213/offline-smokes-20261213-192557-053-a4ff29`; fixtures were synthetic and did not invoke Maya or a media backend.
- [x] Post-test process/listener check confirmed Maya PID 10784, Broker PIDs 30244/37024, and listener `0.0.0.0:8082`; no runtime process was restarted or sent a test request.
- [ ] Keep live gallery image/video inspection open. The isolated candidate has not replaced the running Broker; the Manager GUI is closed pending its visual acceptance check.

## Composer and flicker triage — 2026-12-13

- [x] Compared Maya Web's `serve/web/app.css` and `chat-view.js` with the native composer. Current source has one borderless multiline edit, a `Thinking · {level}` toggle/popover, and row-by-row sizing based on that edit's font and visible line count. Keep the Maya Web behavior: 1.5× line-height, compact floating dock, one input, and textarea growth capped at 40% of the chat viewport.
- [x] Identified the version mismatch: the repo-root `MayaNative.exe` is the older 08:20 build (SHA-256 `050923D3C1DF4C54C78FD7A06862DEB8FBCB66B24EFBEB6DE4303012BF2095FF`); the current isolated 0.0.8-dev candidate is 20:57 (SHA-256 `BBFDBC00CE592EB990CD1C824BFF00B6A902D236BA5BF12F9280BDD039581A61`). The candidate has not been visually accepted or promoted. No Manager process is running; Maya PID 10784 and Broker PIDs 30244/37024 remain running.
- [ ] Visually verify the candidate on monitor 1 or 3: single placeholder/text input, font-scaled line growth, reasoning toggle, and page navigation/scroll/stream behavior. The unsigned candidate requires the action-time run confirmation already requested; do not mark the UI gate complete before the live check.
- [ ] Reproduce and eliminate the full-window flicker in the candidate. Source review found no idle one-second full-window repaint timer; health polls are 10 seconds, metrics are at least 2 seconds and repaint clipped regions, and the only explicit whole-window redraw is on theme changes. Keep this gate open until live typing, navigation, scrolling, and streaming show no whole-window flash.
- [ ] Defer Whisper/dictation/voice interaction to v0.0.9-dev, only after all v0.0.7/0.0.8 requirements and visible no-flicker acceptance pass.

## Live composer comparison and flicker gate — 2026-12-13

- [ ] Latest user feedback: the composer still looks wrong and app-wide flicker remains. The code has one native multiline editor, a Maya-Web-style Thinking toggle, and row height measured from the editor font, but earlier source checks and screenshots do not close this gate. Recheck the live window while focusing/typing, changing reasoning, navigating, scrolling, and streaming; keep Whisper/dictation out of scope until all v0.0.7/0.0.8 work passes, then consider it for v0.0.9-dev.
- [ ] Current process inventory found no Maya Win-Manager process. Maya PID 10784 and Broker PIDs 30244/37024 remain running; preserve them. The latest candidate is unsigned and isolated. A fresh action-time confirmation has been requested before opening it from Explorer on monitor 1 or 3.
- [ ] Rebuild and visually verify the compact Maya-Web-style reasoning chip beside the single multiline editor; confirm the placeholder appears once, text never overlaps, and growth remains tied to the editor font. Voice input stays deferred to v0.0.9-dev.
- [ ] Reproduce and eliminate the reported app-wide flicker while typing, navigating, scrolling, and streaming. Keep the release gate open until the visual issue is eliminated and rechecked.
- [x] Compared the live Maya Web chat and the one running v0.0.8-dev Manager window at 1280×720. The Manager keeps one multiline editor, Maya-Web-style reasoning toggle, and bottom dock; its outline now uses the theme divider with a theme focus accent instead of a fixed purple color.
- [x] Confirmed the editor uses its selected `WM_GETFONT` metrics for 1.5× line height. A prior unsent Shift+Enter check showed one editor growing by rows; the draft was cleared without sending.
- [x] Repeated a Settings-page scroll check; the header stayed pinned and content scrolled under it. No flash reproduced in that short check.
- [x] Reduced active Monitor metrics polling from once per second to every 2 seconds; changed-card redraws remain clipped to their card regions.
- [x] Ran all 17 offline Broker smoke targets with synthetic fixtures; artifact/gallery, Hugging Face policy and integrity, vision handoff, MCP cancellation, and SSE proxy checks passed. No media backend or Maya lifecycle action was invoked. Output: `builds/Broker/tests/offline-smokes-20261213-145655-998-712356`.
- [x] A direct live DuckDuckGo smoke returned five HTTPS results for one query; this proves one successful response, not reliable search or Maya Agent invocation from Chat.
- [x] A three-query live check succeeded once and then received HTTP 202 twice from DuckDuckGo. The fallback is intermittent and does not meet the reliable-search acceptance gate.
- [x] Read-only live status: Maya v1.2.11 / DeepSeek V4.1 Abliterated is idle (`active=0`, `writing=0`, `queued=0`); Broker is ready with media runtime available and no active lease. No process was restarted.
- [ ] Reproduce and eliminate the reported flicker during typing, page navigation, scrolling, and a live response. The gate remains open until those live states are inspected; do not describe the issue as fixed from idle frames or a short scroll check.
- [ ] Keep Whisper/voice interaction deferred to v0.0.9-dev until all v0.0.7/0.0.8 acceptance work, including visible no-flicker verification, passes.
- [x] Replaced the composer attachment control's truncated label with a round plus glyph and the Send label with a round up-arrow glyph. The original accessible button names, single multiline editor, “Thinking · level” reasoning toggle, and font-metric-based row growth remain in place.
- [x] Built isolated x64 v0.0.8-dev candidate `builds/WinManager/composer-refresh-20261213/.build-20261213-205648-415-d8727b`; PE checks passed. Candidate SHA-256: `BBFDBC00CE592EB990CD1C824BFF00B6A902D236BA5BF12F9280BDD039581A61`. Production binaries were not replaced or signed.
- [x] All 13 native regression groups passed at `builds/native-regressions/composer-refresh-20261213/run-20261213-185802-528-a8f429`. These are offline/local fixtures and do not verify visual appearance or flicker.
- [ ] Visually inspect the latest candidate while focusing/typing, testing multi-row growth and the reasoning toggle, changing pages, scrolling, and observing streaming. Keep the flicker issue open until the visual checks pass.

## Composer placeholder and visible flicker acceptance — 2026-12-13

- The live v0.0.8-dev Manager window was inspected. It is the older 10:36 build, with one multiline composer editor. Its “Ask anything” hint is absent even while focused because a multiline Win32 EDIT does not reliably render `EM_SETCUEBANNER`.
- Repaint the hint inside that existing EDIT, using the control's font and text margins. Keep one editable text field, Maya Web's `Thinking · {level}` toggle, and row-by-row growth tied to the selected font.
- Build an isolated x64 candidate and run the native regression suite. After that, open one current Manager from Explorer, test short and multiline drafts without sending them, and visually inspect the composer and flicker on allowed displays 1 or 3. Preserve Maya and Broker.
- Daniel reports that the Manager still flashes while changing pages/scrolling and during Chat use. The screenshot confirms the missing placeholder but is not enough to prove the redraw problem fixed; keep flicker acceptance open until observed in the current build while typing, navigating, scrolling, and streaming.
- Whisper dictation and voice interaction are deferred to v0.0.9-dev, after all v0.0.7/0.0.8 acceptance work, including visible no-flicker checks, passes.

## Composer parity follow-up — 2026-12-13

- [x] Rechecked Maya Web's composer source: one 16 px textarea, 1.5 line-height, 768 px maximum width, 28 px corner radius, and one toggle that opens the reasoning-level slider.
- [x] Matched the native card's corner radius to Maya Web (56 px Win32 ellipse diameter = 28 px radius). The single multiline edit grows by rows using its selected font metrics; its native cue banner was later found visually absent and is being replaced with an in-place paint.
- [x] Focus changes now repaint only the cached composer card bounds so its focus outline responds without invalidating the whole Manager window.
- [x] The isolated x64 candidate compiled as v0.0.8-dev and passed all 13 native regression groups. Candidate: `builds/WinManager/composer-radius-focus-20261213T151802324/.build-20261213-151802-456-351fb7/`; MayaNative SHA256 `CDDF409639A18CD278BF349F8194F80144E8C2F3E904416218EC8F8FE0B084A4`; worker SHA256 `33B29F74545E0ECF70070857FD565169D5996BE80275DDA227463F5BABF21DD7`.
- [ ] Visual acceptance of the flicker fix remains open. A read-only process check found one Manager window, PID 29520, running the earlier `.build-20261213-103627-182-fe3963` build; the new candidate is separate, so the active window has not exercised these source changes. Maya PID 10784, Broker PIDs 30244 and 37024, and the 8082 listener were left untouched. Prior desktop input returned access denied, so preserve the current single window and do not claim the visible flicker is fixed until the candidate can be checked in the UI. Daniel already authorized Run Anyway; do not ask again. Keep display 2 untouched.
- [ ] Do not begin v0.0.9-dev or add Whisper/voice interaction until the v0.0.7/0.0.8 acceptance work and the visible no-flicker gate pass.

## Live acceptance checkpoint — 2026-12-13

- [x] Proved the native Maya Agent's live DuckDuckGo search path with `maya_agent_web_tests.exe --live "Maya Win-Manager native agent MCP"`; it returned five HTTPS results. Output: `builds/native-regressions/composer-font-flicker-20261213/run-20261213-104242-301-10df10/obj/live-web-search-fdd470d64781404f846e8acb0fb12e5c.stdout.log`.
- [x] Read-only Maya check: health `ok`, Maya v1.2.11, DeepSeek V4.1 Abliterated loaded at 272,000 context; metrics reported `live.state=idle`, `active=0`, `writing=0`, `queued=0`. No prompt or chat text was read or reported.
- [x] Verified Chat defaults to the native C++ `maya-agent` runtime. Release packaging excludes the optional DeepSeek Harness/Node runtime, so users do not need a separate Harness installation for Maya Agent or its built-in web tools.
- [x] Reconfirmed the Broker offline smoke run reports all 17 targets passed, using synthetic fixtures. Live Broker handoff, media generation, Hugging Face download, and GUI gallery acceptance remain outstanding.
- [x] A later read-only snapshot at 15:14 found one Manager window, PID 29520, from an earlier build; the newer 15:18 candidate is separate. Maya PID 10784, Broker PIDs 30244/37024, and listener `0.0.0.0:8082` PID 37024 were unchanged.
- [ ] Reproduce and resolve the app-wide flicker while typing, navigating, scrolling, and streaming. Source inspection and a successful build are insufficient evidence; keep voice/Whisper out of v0.0.8 until the visible gate passes.
- Maya and both Broker processes remain untouched; no live handoff, stop, restart, commit, push, tag, or release was performed.

## Composer font and repaint follow-up — 2026-12-13

- [x] Compare against the live Maya Web chat: its composer uses one 16 px textarea, a 36 px round Send button, and a `Thinking · {level}` toggle on the same compact row; typing grows the field by its 1.5 line-height.
- [x] Give the native composer its own 12 pt (16 px at 96 DPI) edit font. Derive line height from that edit's LOGFONT, falling back to measured font metrics, so row growth tracks the font instead of the smaller global UI font.
- [x] Remove the input subclass's forced full-client `WM_ERASEBKGND` fill. The standard EDIT erase path uses the existing `WM_CTLCOLOREDIT` composer-card brush.
- [x] Keep the composer to one multiline EDIT and the native cue banner as its only placeholder. Keep the existing Maya-Web-style reasoning toggle and its single-choice popover.
- [x] Run all 13 native regression groups successfully at `builds/native-regressions/composer-font-flicker-20261213/run-20261213-104242-301-10df10`.
- [x] Build an isolated unsigned x64 v0.0.8-dev candidate at `builds/WinManager/composer-mayaweb-font-flicker-20261213-1047/.build-20261213-124406-591-44710a`. GUI SHA-256: `76AB69AEE0B1F49494819DF5F106F8B011F2052AF1DFD0C01C4666ACBDBBD050`; worker SHA-256: `2AC42FE771870431FC3279FDA6BFCC3369240DF103B9344DF627367A8C28D976`. Version resources, x64 architecture, and no-browser-runtime PE checks passed; production executables were not replaced.
- [x] Read-only process check after build: Maya PID 10784, Broker PIDs 30244/37024, and listener `0.0.0.0:8082` PID 37024 remain unchanged; no Win-Manager process is running.
- [ ] Visually compare the latest 15:18 candidate on display 1 or 3 when desktop input is available: verify one placeholder, font-sized row growth, and the reasoning toggle; then reproduce the reported flicker while typing, navigating, scrolling, and streaming. Daniel already authorized Run Anyway; do not ask again. Keep display 2 untouched.
- [ ] The user-reported whole-window flicker is not yet resolved by source inspection alone. Do not start v0.0.9-dev or add voice/Whisper until the visible no-flicker gate and remaining v0.0.7/0.0.8 acceptance work pass.
- Maya and Broker remain untouched; no commit, push, tag, or release is included in this follow-up.

## Flicker candidate checkpoint — 2026-12-13

### Follow-up audit — 2026-12-13 09:37 UTC

- [x] Re-ran the complete native regression suite against the current source; all 13 groups passed at `builds/native-regressions/run-20261213-093415-456-d5fb91`.
- [x] Read-only source audit found no recurring full-window invalidation on Chat: health polls are 10 seconds, Chat metrics polls are 10 seconds, routine status/metrics responses skip parent-wide invalidation, and Broker status refresh invalidates only its Monitor card.
- [x] Ordinary scrolling reuses the viewport with `ScrollWindowEx`; large jumps and page navigation invalidate the content region below the pinned header. A recurring full-window flash still needs a visible reproduction before the cause is confirmed.
- [x] Maya API health is `ok` on v1.2.11 with the 272K Abliterated profile. The latest request finished at 2026-12-13 07:23 UTC; no request is currently running. Maya and both Broker processes were left untouched.
- [ ] Visual acceptance remains open: no Maya Win-Manager window is running. The isolated unsigned candidate remains at `builds/WinManager/.build-20261213-111626-824-87c62c/MayaNative.exe` (SHA-256 `D1B41AA429E159BB75D388F685B08E8868645700C4AEE696D31D8511ED18620D`); the action-time confirmation to run it in Explorer is still pending.

- [x] Add `WS_EX_COMPOSITED` to the native top-level Manager window so child controls repaint as a buffered descendant tree during navigation and layout changes.
- [x] Build an isolated unsigned x64 v0.0.8-dev candidate at `builds/WinManager/.build-20261213-111626-824-87c62c/MayaNative.exe`; SHA-256 `D1B41AA429E159BB75D388F685B08E8868645700C4AEE696D31D8511ED18620D`. Production binaries were not replaced.
- [x] Run all 13 native regression groups successfully at `builds/native-regressions/run-20261213-091852-074-d6802c`. The first run had a transient MCP stdio fixture failure; an isolated retry and the complete rerun passed.
- [x] Run all 17 Broker offline smoke targets successfully at `builds/Broker/tests/offline-smokes-20261213-092110-734-e8168e`; these used synthetic fixtures and left live Maya/Broker process state unchanged.
- [ ] Visually verify the candidate's composer and page/scroll repaint behavior. It remains unlaunched pending action-time confirmation for this unsigned executable; Maya and Broker processes remain untouched.
- [ ] Keep voice/Whisper deferred to v0.0.9-dev until the v0.0.7/0.0.8 acceptance gates, including visible no-flicker confirmation, pass.

### Reasoning selector candidate — 2026-12-13

- [x] Match Maya Web's visible chat control label: `Reasoning: {effort}`. The selector still toggles its effort popover; reasoning selection behavior is unchanged.
- [x] Build an isolated unsigned x64 v0.0.8-dev candidate at `builds/WinManager/.build-20261213-114013-145-c461a5/MayaNative.exe`; SHA-256 `1B2D671BD313C30C538F2FFB941AED52C7556F1114D29CF473DC7CD12CDE4E35`. Production executables were not replaced.
- [x] Verify the candidate contains the new label and not the old `Thinking ·` label; PE checks passed.
- [x] Re-run all 13 native regression groups successfully at `builds/native-regressions/run-20261213-094134-638-4da660`.
- [ ] Visually verify the updated composer, font-based row growth, reasoning toggle, and page/scroll flicker. This candidate has not been launched; its action-time confirmation is pending.

## Current composer and flicker checkpoint — 2026-12-13

- [x] Keep Chat to one growing multiline editor and one Maya-Web-style reasoning toggle; derive row height and text alignment from the edit control's selected font metrics. Keep voice interaction deferred to v0.0.9-dev.
- [x] The previous visible candidate confirmed one edit field, three actual Shift+Enter lines, font-derived row growth, and collapse back to baseline. The newest source matches Maya Web's `Thinking · {level}` label and uses a softer violet focused border.
- [ ] Visually verify the newly built candidate in Explorer after action-time approval; leave only one Manager window open.
- [x] Keep one empty-state prompt: use the native edit cue banner only, hide it while the editor is focused, and remove the extra `GetDC`/`WM_PAINT` overlay that could duplicate text or leave stale pixels.
- [x] Narrow composer-growth repaint damage from the maximum possible composer panel to the measured next and final panel bounds. This avoids repainting most of the chat column for each added row.
- [x] Keep composer editing to the single multiline editor; remove an unused second placeholder control. Match Maya Web's compact dock with 36 px send/input baseline, 12 px total vertical padding, selected-font-derived line height, and row-by-row growth.
- [x] Route typing and line-growth through the chat dock layout only; ordinary scroll uses `ScrollWindowEx` pixel reuse and invalidates the newly exposed strip, with a clipped redraw only for jumps at least one viewport tall.
- [x] Run all 13 native regression groups successfully after the latest composer change: `builds/native-regressions/run-20261213-084203-709-eb736f`.
- [ ] Reproduce and eliminate the remaining user-reported whole-window flicker during composer focus/typing, page navigation, scrolling, and a live response. The earlier stream smoke was limited to one sample and does not close this gate.
- [x] Build the x64 v0.0.8 candidate with PE and no-browser-runtime checks passing: `builds/composer-flicker-acceptance-20261213T050248Z-fdccb2/candidate/.build-20261213-070434-203-a7fc8a`. GUI SHA-256: `8A44D47384661B4604C88616C978C5B725DE66D4D9CDA875C362FB22377BBE40`; worker SHA-256: `80F3A7EF5EDD98EAAA466343C1336559311D13423D151D16D4730CC84CDFA55D`.
- [x] Promote the tested candidate to the root Manager files after verified byte-for-byte backups: `C:\Users\Daniel\Documents\Maya-XS\_codex-backups\MayaNative-20261213T050651Z-ef4b76-before-composer-promotion.exe.bak` and `C:\Users\Daniel\Documents\Maya-XS\_codex-backups\MayaManagerWorker-20261213T050651Z-ef4b76-before-composer-promotion.exe.bak`.
- [ ] Reproduce and eliminate the remaining whole-window flicker while typing, switching pages, and scrolling. Chat↔Monitor navigation and the pinned header were visually checked on the current candidate; static screenshots did not capture a frame-level flash, so the flicker gate remains open and v0.0.9-dev must not start yet.
- [ ] Keep Whisper and voice interaction deferred to v0.0.9-dev until every remaining v0.0.7/0.0.8 acceptance item passes, including visible no-flicker confirmation.
- [x] Preserve Maya and Broker runtime state; no Maya or Broker control was operated. The prior Manager window was closed for candidate replacement; Maya and both Broker processes remain untouched. Reopen one candidate Manager after action-time approval. No commit, push, tag, or release was made.

## Latest composer and redraw pass — 2026-12-13

- [x] Keep one native multiline composer editor with one native cue banner. Source inspection confirms there is no second placeholder control or custom duplicate text overlay.
- [x] Label the composer effort control `Reasoning: {level}` and keep it as a Maya-model-aware, single-choice segmented toggle.
- [x] Derive input line height from the edit control's current font metrics; preserve row-by-row expansion, alignment, and compact collapse behavior. Regression fixtures cover 20 px and 26 px line heights.
- [x] Avoid rebuilding the full transcript after a successful plain streamed answer: finalize the live RichEdit text and message range in place; keep the full-render fallback for errors, stopped turns, tool calls, or answer attachments.
- [x] Keep model-pull status polling in the background and re-layout the Models page only when the pull active state changes, rather than on every progress sample.
- [x] Run all 13 native regression groups successfully: `builds/native-regressions/composer-flicker-final-d8980893/run-20261213-061901-585-d47300`.
- [x] Build an x64 v0.0.8 candidate with PE and no-browser-runtime checks passing: `builds/WinManager/.build-20261213-082017-166-725830`. GUI SHA-256 `050923D3C1DF4C54C78FD7A06862DEB8FBCB66B24EFBEB6DE4303012BF2095FF`; worker SHA-256 `0AEE13AB2BDCF1D0DDDE465D3665D8BCF1C8F2F9D66D7A42932B1F9BC43A25A5`. The outputs are unsigned. They were copied to the root Manager folder only after verified backups at `C:\Users\Daniel\Documents\Maya-XS\_codex-backups\WinManager-composer-refresh-20261213T062304Z-359562`; they are not yet launched.
- [x] Preserve Maya PID 10784, Broker PIDs 30244/37024, and the 0.0.8 dev version. No Maya or Broker action, commit, push, tag, or release was made.
- [ ] Visual acceptance remains open: confirm single prompt text, toggle selection, growth by the chosen font's row height, and no whole-window flash while typing, navigating, and scrolling on display 1 or 3. No Manager GUI/worker was running during this code pass; keep display 2 untouched.
- [ ] Do not begin v0.0.9-dev or add Whisper/voice interaction until the v0.0.7/0.0.8 acceptance gates pass, including the visual no-flicker check.

## Full-goal continuation evidence — 2026-12-13

- [x] Current native Win-Manager source passed all 13 regression groups, including Harness transport, event, web-search, Chat, and layout fixtures. Output: builds/native-regressions/run-20261213-005845-187-d2925f.
- [x] Current Broker source passed all 17 offline smoke targets covering account/download integrity policies, HTTP/MCP, media selection/artifacts, gallery path defenses, and vision payloads. Output: builds/Broker/tests/offline-smokes-20261213-010010-091-935616.
- [x] Built an isolated x64 Broker candidate from current source with no browser-runtime imports: builds/Broker/candidate-20261213-011340-942-67cc30/MayaBroker.exe, SHA-256 B15E72F4F2968E8D5D49782837CAB5C20843D324AAC978324C71744551039EBF. Production Broker was not replaced.
- [x] Used the existing daniel-hf Credential Manager account with that candidate to download madebyollin/taesd/taesd_decoder.safetensors into a unique builds/verification root. The 4,895,612-byte file matches the pinned Hub SHA-256 f0fb51dd10d41c26612c070fa0b52ea0215a5ff90792134b4971109dd713c019; result reports token_exposed:false, and the manifest contains no credential fields. This verifies account-backed transfer/integrity for a public safetensors file; private/gated access was not re-tested.
- [x] Read-only candidate gallery listing reports 19 artifacts: 12 PNG, 6 WebM, and 1 AVI. This verifies metadata enumeration, not Manager gallery rendering or playback.
- [x] Maya v1.2.11 (PID 10784), Broker PIDs 30244/37024, listener 0.0.0.0:8082 (PID 37024), and one Manager instance remain present. /broker/status reports ready, with no media lease. No Maya/Broker restart or live media-generation request was made in this checkpoint.
- [ ] Reliable live web-search acceptance remains open. No Tavily credential is present in the current Windows Credential Manager. Direct DuckDuckGo HTML/lite requests were blocked, Google returned a consent page, Yahoo returned HTTP 500, and Bing RSS produced unrelated results. The native Connect your tools page supports a masked Tavily key; a valid configured search provider is still needed for a reliable model-driven search.
- [ ] Visually accept Chat, Chat Defaults, Usage, and the Broker gallery on permitted displays 1 and 3. Keep the single Manager open and display 2 untouched; no page navigation was performed during this checkpoint.
- [ ] Validate the current Broker candidate's live MCP media handoff/restoration and review actual gallery image/video playback through Win-Manager. Prior Dec. 11 live image-generation evidence is for the then-running Broker; the current candidate has not been activated.


## Composer parity, repaint scope and future voice input — 2026-12-13

- [x] Match Maya Web's composer interaction: one multiline editor grows row by row using the selected control font's metrics, remains in the rounded bottom dock, and caps growth at 40% of the available chat body. A three-line draft rendered in one edit field and normal keyboard deletion returned it to the compact height.
- [x] Restyle the reasoning control as a compact `Thinking · {level}` pill that opens Maya Web's horizontal Off/Low/High/Max selector; choosing a level persists the choice and closes the selector.
- [x] Remove parent-wide redraws from ordinary button hover and batch page scrolling into one clipped content-viewport redraw below the pinned header. Live transcript scrolling and Chat↔Monitor switching kept the header fixed; the remaining `RDW_ALLCHILDREN` call is limited to theme changes.
- [x] Build and install the signed x64 v0.0.8-dev GUI after verifying a byte-for-byte backup. Candidate and installed SHA256: `D884EEE96C72A91DA9A147E727EBF02D490A316B48EB36A7B5E8FFEAEDC80185`; local Authenticode verification passed. All 13 native regression groups passed.
- [x] Leave exactly one Maya Win-Manager open. Maya Engine, both Maya Broker processes, and the 8082 listener retained their prior PIDs; one short UI smoke prompt (“Reply exactly: UI_STREAM_OK”) completed without restarting Maya or Broker.
- [x] Observe one live token stream after the update: the Manager displayed “Maya is writing…” while the request was in flight, then rendered “UI_STREAM_OK” in the same transcript and returned to Connected. No full-page/header refresh was visible in this sample. Source tracing also confirms 200 ms changed-text batching and no routine parent-wide invalidation on Chat; longer mixed-load testing remains outside this smoke check.
- [x] Keep voice dictation and voice interaction out of 0.0.8-dev. Add Whisper or another approved local speech path in 0.0.9-dev only after the 0.0.7/0.0.8 acceptance gates pass.
- [x] Keep the current `0.0.8` dev version on `dev`; no commit, push, tag, or release was made.

## Chat dock anchoring and refresh cadence — 2026-12-12

- [x] Compare the native layout with Maya web's chat source: the composer dock is fixed in the chat flex layout, capped at `--maya-read: 768px`, and the textarea grows only when its content needs more height.
- [x] Fix short-window Chat geometry: the native dock was calculated from the live client height and then scaled again, so it could float above the actual bottom. Chat now bypasses that extra vertical scaling; the transcript still yields space as the composer grows.
- [x] Reduce idle Monitor polling from one second to two seconds while retaining one-second updates during an active request. The existing card-level invalidation stays limited to changed data.
- [x] Restore the composer width to Maya web's 768 px maximum, with the current rounded dock and six-line growth cap.
- [x] Run all 13 native regression groups. The first run exposed a stale width expectation; after a verified fixture backup and correction, the complete suite passed: `builds/native-regressions/run-20261212-163614-958-4fac7f`.
- [x] Build and install signed x64 v0.0.8-dev binaries after a verified pre-install backup: `builds/WinManager/.build-20261212-183924-238-377ee9`; backup at `C:\Users\Daniel\Documents\Maya-XS\_codex-backups\WinManager-build-20261212-183924-238-377ee9`. Both PE/browser-runtime checks and local-publisher signature checks passed.
- [x] Gracefully close only the Manager started for this review and reopen exactly one production Manager from Explorer. The Maya-XS Python process IDs stayed unchanged; Maya and both Broker processes were not restarted.
- [ ] Visually confirm the dock stays at the bottom on monitors 1 and 3, typing does not move the chat or flash the header, and Monitor updates do not repaint the full window. Computer Use currently reports `GetCursorPos: Access is denied`; the app screenshot capture returned only the desktop wallpaper.

## Whole-window refresh and Maya-style composer — 2026-12-12

- [x] Trace the reported near-one-second refresh to the native update paths. The Monitor page polls live metrics every second while visible; when a card's geometry changes, its layout path previously invalidated the entire top-level window, including the fixed header.
- [x] Restrict telemetry-triggered Monitor layout redraws to the content viewport beneath the header. Keep the existing live metrics cadence and child-control ownership.
- [x] Rework Chat's bottom composer to match Maya web: compact inline entry while a short prompt fits, a full-width prompt row above the toolbar when the draft becomes long or multiline, and an expanded attachment layout. Add hysteresis to avoid mode flicker at the width boundary.
- [x] Measure text width against the actual native compact-row control geometry; soft wrapping alone no longer triggers a layout transition on every typed character.
- [x] Re-ran the full native regression suite after one transient MCP fixture failure; all 13 groups passed on the second run, and the fixture also passed standalone.
- [x] Built the x64 candidate and production path. PE checks passed with no browser-runtime imports; both production binaries have a valid local-publisher Authenticode signature and were installed after a verified backup.
- [ ] Visually verify the fixed header, content-only telemetry updates, bottom dock, attachment row, long-line expansion, newline expansion, and collapse after deleting text. Computer Use denied both Explorer input and the app-launch call (`GetCursorPos: Access is denied`); no Manager process was present to inspect. Do not disturb Maya or Broker.
- [ ] Keep the existing v0.0.8-dev version and channel. No commit, push, tag, or release for this fix until the complete acceptance gates pass.

## Latest Chat redraw and composer follow-up — 2026-12-12

- Daniel reports that the whole Manager flashes about once per second while using Chat, preventing reliable composer input. Source tracing found a concrete redraw hotspot: every composer height change invalidated the entire conversation column from the header down. The former build also was not running for direct UI reproduction.
- Removed the generic foreground-job completion invalidation for Chat. Chat's transcript and child controls keep their own targeted redraws, so this path no longer repaints the parent window over the composer.
- Reworked dock geometry so the input bottom aligns exactly with the toolbar and the composer stays pinned while the transcript scrolls. Its floating card now follows Maya web chat's 768 px width and 28 px corners, keeps 42 px controls for Windows usability, and grows up to six lines. Resizing now invalidates only the moving bottom band, not the header and full transcript.
- Validation: all 13 native regression groups passed. Candidate and installed x64 v0.0.8 builds passed PE and no-browser-runtime checks; installed hashes match the build outputs. The verified pre-install executable backup is `C:\Users\Daniel\Documents\Maya-XS\_codex-backups\WinManager-build-20261212-170733-925-5cf08e`.
- Visual acceptance remains pending. The Manager process was absent; Explorer was open inside an older build folder, and Computer Use input failed with `GetCursorPos: Access is denied`, so the new Manager was not launched. The production dev binaries are unsigned. Maya and both MayaBroker processes were preserved and remain running.

## Layout redraw and composer follow-up — 2026-12-12

- [x] Stop layout transactions from forcing every child control to repaint; controls moved during a deferred layout invalidate themselves so unchanged controls remain steady.
- [x] Widen the Maya-style floating composer to a responsive 1040 px maximum and give Send a readable 76 px button while retaining the bottom dock and six-line growth behavior.
- [x] Update the composer geometry and width assertions in the existing native regression fixtures.
- [ ] Complete the native regression run and x64 build for this follow-up.
- [ ] Visually verify no whole-window flash, stable input focus while typing, docked composer, and readable Send on monitor 1 or 3. UI automation currently returns `GetCursorPos: Access is denied`; do not disturb Maya or Broker.

## Current chat usability fix — 2026-12-12

- Stop rebuilding the full Chat transcript for each reasoning batch. Create the live thought row once, append only when expanded, and leave collapsed thought text quiet until a normal answer/final render.
- Restyle the composer as a compact rounded bottom dock inspired by Maya web chat: plus attachment control, a single Thinking/effort button, a wider prompt field, and a circular-feeling compact Send action. Keep it anchored while the transcript scrolls.
- Grow the prompt naturally as lines are added, capped at six visible lines so long drafts do not consume the chat.
- Acceptance: reasoning stream reducer tests, composer sizing/breakpoint tests, native regression suite, signed x64 production build, and visual confirmation in the single Manager window. Preserve the running Maya engine and Broker.
- Current status: 13 native regression groups passed; the signed x64 production build passed PE/browser-runtime checks and was installed after a verified backup. Visual review confirmed the bottom-docked composer and full Thinking control. A six-second draft-retention check passed with Send enabled; the temporary draft was cleared. Exactly one Manager remains open. Maya and Broker were not stopped or restarted.

### Streaming redraw follow-up — 2026-12-12

- The apparent page refresh came from the native stream flush timer: streamed answer updates repainted the live transcript every 100 ms. Routine health polling is every 2 seconds and skips the full-window invalidation path; this is not a browser page reload.
- Coalesced reasoning deltas per flush and changed the stream UI flush cadence to 200 ms, keeping the chat live at five updates per second while reducing redraw pressure.
- Built and installed a signed x64 v0.0.8-dev Manager from Explorer after verifying a byte-for-byte production backup. PE/browser-runtime checks and Authenticode verification passed.
- Visual check on monitor 3: one Manager window; Chat remained stable; the rounded composer stays docked below the transcript, expands with Shift+Enter, and returns to compact height after keyboard deletion. The temporary draft was cleared without sending.
- Maya v1.2.11 and Maya + Broker remained running; live metrics showed idle with zero active and queued requests. No Maya model request was sent for this UI check.
- Limitation: this was a visual check, not a recorded flicker benchmark. If a full-window flash still appears while idle, capture the affected screen and time so its separate paint path can be isolated.

## v0.0.8-dev active fixes — 2026-12-12

- Correct Maya Agent tool behavior: enabled built-in web and skill tools run automatically. Keep the one-call approval dialog for Maya Broker actions and external MCP tools; the saved Deny policy still denies all tools.
- Add a native, bounded Open-Meteo `weather_forecast` tool for geocoding and local-date daily forecasts, with validation, cancellation, timeout, source attribution, and the free API's non-commercial-use notice. Use it for weather questions instead of stale search snippets.
- Bring the native Chat composer closer to Maya's live bottom dock: increase its usable height and spacing, expose a clearer Thinking selector, add prompt padding, and support Enter to send / Shift+Enter for a line break.
- Verify current Maya release and web UI before changing anything. Maya v1.2.11 is already the latest published release and is running; do not stop or restart Maya or Broker.
- Acceptance: unit/regression checks, x64 `-CandidateOnly` build, visual comparison to Maya's Chat, live Oradea tool-call without an approval prompt, and one 0.0.8-dev Manager window. No release, commit, push, Maya restart, or Broker interruption.
- Current status: all 12 native regression groups and the isolated x64 candidate build passed, including PE architecture and browser-runtime checks. Maya v1.2.11 is already current and remains running. The unsigned candidate awaits Windows launch confirmation; then verify the live weather-tool call and composer visually, leaving one Manager window open.

## First-class Maya Agent harness and cross-agent ecosystem — 2026-12-11

Daniel clarified the product target: **Maya Agent must be a native agent harness inside Maya Win-Manager**, using Maya Engine only as its model and vision backend. It must not require a separate DeepSeek Harness, Hermes, Node, or Python runtime and must not route users through another agent application first. Native C++ owns sessions, tool orchestration, approvals, cancellation, skills, and catalog UI.

Borrow selected patterns from [DeepSeek Harness](https://github.com/deepseek-ai/deepseek-harness) (plugin-oriented discovery, context/session assembly and a streaming tool loop), Drakula, and [Hermes Agent](https://github.com/NousResearch/hermes-agent) (separate tool/skill catalogs, portable skills, shared MCP connections, explicit trust controls). Maya Agent implements these ideas in native C++; it does not bundle or copy their runtimes. Interoperate at stable open formats instead. Keep Maya's browser application and engine upstream; Manager may call the supported Maya API and Broker service.

### Capabilities and boundaries

- Maya Agent uses the model selected in Maya. Maya Vision receives image/video attachments through Maya's supported multimodal API. Media generation and artifact return stay in the native Maya Broker lane.
- Native tools and optional plugins must share one catalog and approval path. Web search/fetch, Maya Vision, and Broker media are first-party capabilities; Drakula/Hermes browser, vision, image generation, TTS, and skills are optional MCP-backed capabilities only when a compatible connector is configured and the user enables them.
- MCP is the integration boundary for external tools. Support the common `mcpServers` shape and stable names such as `mcp__drakula__web_search`; discovery must reflect what a server actually offers. Native stdio and Streamable HTTP transports share discovery, catalog namespacing, per-call approval, cancellation and bounded payload handling. Stdio accepts an absolute executable or a safe bare `.exe` resolved from the user's `PATH`; scripts, batch files, shell commands, and implicit package installers are rejected. Streamable HTTP accepts HTTPS endpoints or loopback HTTP only, disables redirects, and stores static auth headers in Windows Credential Manager. It supports modern `2026-07-28` discovery plus the legacy initialize/session family; the deprecated 2024 HTTP+SSE transport is intentionally excluded.
- Skills use portable `SKILL.md` folders. Maya Agent's native catalog combines built-in tools, disabled-by-default MCP connectors, and imported skills. The Manager copies only `SKILL.md` into per-user Maya data; scripts, binaries, and reference files are not copied or run. Full Agent Skills reference/resource loading remains a later phase.
- Treat connector responses and skill instructions as untrusted. External tool calls require the user's configured approval. Skills cannot expand network scope, authorize operations, or override Maya Agent permissions. Do not expose shell, arbitrary file writes, process control, autonomous delegation, or code execution by default.
- Drakula remains at `/home/daniel/Project_Drakula/Mark_1_Sunrise/drakula-hermes` on Malkah. Its inspected bridge is MIT-licensed and exposes web search/extraction, browser actions, vision analysis, image generation, skill listing/viewing, and TTS through stdio MCP. Its delegation/memory tools require its own agent loop, so they cannot be imported as stateless MCP callbacks. Do not attach to or control its live sessions during connector development.

### Work order

1. Finish and validate the native skill slice, including packaged skill files, bounded frontmatter parsing, one-time approval, disabled-tool enforcement, persistence, and Chat Defaults management. Keep the current work on `dev`, `VERSION=0.0.7`, `CHANNEL=dev`; no release bump or push until the full acceptance gate passes.
2. Refactor the native tool path into a small catalog/registry so built-in tools and MCP tools use the same schema, namespacing, argument validation, approval, execution, cancellation, and transcript records.
3. [x] Implement native MCP stdio discovery and dispatch plus Streamable HTTP JSON/SSE request handling, standard `mcpServers` import, disabled-by-default entries, explicit enablement, Windows Credential Manager secrets, safe HTTP header mirroring, and the shared Ask/Deny approval path. Offline fixtures pass modern/legacy discovery, pagination, JSON/SSE responses, a legacy session, header mapping, cancellation, endpoint validation, and secret redaction.
4. Add per-server and per-tool selection, catalog diagnostics and reconnect behavior. Then prove an optional read-only Drakula/Hermes-compatible connector only when the user's existing sessions/workflows are idle and the connector is explicitly enabled. No live Drakula/Hermes endpoint is contacted during offline testing.
5. Add a declarative Maya Agent plugin catalog that groups built-in tools, optional MCP connectors, and skill packs. Include source/revision, license, checksum, platform/dependency needs, trust tier and requested capabilities. Installing a catalog item may add a skill or connector configuration; it must not download or load arbitrary native DLLs or scripts.
6. Add additional adapters only where an open contract exists and the capability adds value: browser/CDP or remote browser MCP, richer local vision/image/video tools via the existing Maya/Broker contracts, and TTS/audio if supported. Keep one approval and transcript pipeline. Keep this compatible with Drakula/Hermes MCP names and `SKILL.md` conventions; do not require either agent runtime.
7. Add fuller Agent Skills progressive disclosure for references/resources only after the base catalog and permissions are accepted. Keep scripts disabled unless a separate capability-specific approval and Windows isolation design is accepted.
8. Continue the existing 0.0.7-dev gates: streamed reasoning/answer, cancellation/history, reliable web search/fetch, Chat/Chat Defaults/Usage/composer visuals, and the authorized Broker artifact/HF/gallery/video checks. Only after all gates pass, bump to `0.0.8-dev` and publish to `dev` only.

## Current architecture direction — Maya Agent standalone chat — 2026-12-11

- Daniel clarified the acceptance target: chat is a native feature of Maya Win-Manager named **Maya Agent**, inspired by DeepSeek Harness architecture, but shipped and run as Maya Win-Manager itself. Users must not need a separate DeepSeek Harness install, `node.exe`, a DSH package tree, or a DSH child process.
- The source now contains a first-party native C++ agent/tool loop bound to Maya's selected model, with streamed output, cancellation, approval handling, web search/fetch, and Broker tool integration. Packaging, installer, and Windows CI no longer stage the Node/DSH runtime. No DeepSeek Harness source has been copied or directly ported yet; this candidate implements the required concepts natively. If upstream code is adopted later, audit its exact license and preserve notices before inclusion.
- The x64 candidate has compiled and passed PE checks without browser-runtime imports, but it has not replaced the open Manager. At the latest process check the live Manager was still the 0.0.6-dev executable under `builds/goal-checks`; Maya and Broker were active. Preserve those processes until live acceptance is safe and explicitly authorized.
- Finish acceptance for live answer/reasoning streaming, cancellation, persisted chat history, per-tool Ask/Deny approval, actual online search/fetch, and Maya Broker MCP tools. Give users a **Maya Agent** label and describe this accurately as a native, Harness-inspired implementation rather than claiming DeepSeek Harness feature parity.
- Provide extensibility through native tool registration and MCP. Do not claim that arbitrary Cordis/JavaScript DSH plugins run in the native build; the upstream package model is Node/npm based. Inventory requested tool capabilities and expose native or MCP equivalents without shipping the DSH runtime.
- Keep existing chats readable and preserve their transcript/reasoning/tool records across the runtime migration. New chats use Maya Agent; old `harness` metadata must migrate without losing messages or changing an active chat on disk.
- Acceptance before release: source/build/package contain no DSH or Node runtime dependency; native streaming/reasoning, cancellation, approval/denial, web search plus authoritative fetch, Broker MCP, and session persistence pass; Chat, Chat Defaults, Usage, and composer are visually checked; then finish the remaining authorized Broker artifact, Hugging Face, gallery, and video checks.
- Only after all requested behavior and tests pass, set `VERSION=0.0.8`, `CHANNEL=dev`, update the changelog, and push the accepted release to the `dev` branch only (keep `main` and `beta` unchanged). Do not bump or publish early.
- Upstream basis: [pinned Harness package architecture](https://github.com/deepseek-ai/deepseek-harness/blob/dsh-v0.2.3-alpha.4/packages/README.md), [core agent/session/tool package map](https://github.com/deepseek-ai/deepseek-harness/blob/dsh-v0.2.3-alpha.4/packages/core/README.md), [out-of-process SDK contract](https://github.com/deepseek-ai/deepseek-harness/blob/dsh-v0.2.3-alpha.4/packages/sdk/README.md), and [MIT license](https://github.com/deepseek-ai/deepseek-harness/blob/dsh-v0.2.3-alpha.4/LICENSE).

## Native Maya Agent implementation checkpoint — 2026-12-11

- Built an isolated x64 Manager/Worker candidate at `builds/agent-native-build-20261211-070200-750-2149f6`; both outputs passed PE checks and the check found no browser-runtime imports. The candidate was not installed, signed, published, or launched.
- The native regression suite passed all eight groups at `builds/native-regressions/run-20261211-050424-221-ef6234`; `git diff --check` passed. Tests cover native chat streaming/tool policy, web input validation, settings, model profile discovery, process ownership, and window geometry. They do not prove a live model search, external service freshness, visual UI acceptance, or package installation.
- Broker's 17 offline smoke targets passed at `builds/agent-ecosystem-broker-smokes-20261211T050948368Z-71bf0bfc/offline-smokes-20261211-050948-588-2dc8ac`, covering HF policy/integrity, HTTP/SSE proxying, MCP cancellation, media artifact/gallery safety, image/video vision handoff, and UI policy. These use synthetic/local fixtures and do not prove a live HF download, Maya request, or media backend generation.
- Live Broker media handoff/restoration also passed on 2026-12-11 using the existing ready runtime and one 512x512 SD 1.5 generation: Broker returned ready, Maya restored the same loaded model and idle queue, and one PNG appeared in the gallery. System-wide GPU use dropped 13,688 MiB and returned near baseline; exact per-process GPU or RAM freed is unverified. Full evidence is in `Broker/PLAN.md`; the Win-Manager gallery UI and live Maya Agent vision/search are still unverified.
- The native search calls Tavily's authenticated Search/Extract API through WinHTTP. The official request contract requires a bearer API key; the earlier keyless request returned HTTP 429 and is removed. A separate Tavily key field under Connect your tools stores the key in Windows Credential Manager, apart from Maya's model API key. Queries and public HTTPS URLs go to Tavily, and search remains unavailable until a user key is configured. Live model-driven search acceptance requires that credential and a current official source result.
- Provider choice checked 2026-12-11: Tavily currently lists a free Researcher plan with 1,000 credits/month and no credit card, making it the lowest-friction initial provider; each API call still sends its query or requested public URL to Tavily. Brave Search is a viable later provider behind the same interface, but its current API onboarding requires payment details/card activation despite monthly free credits. A user-configured self-hosted search MCP server is the no-vendor-key alternative, with extra setup/hosting responsibility. Keep provider choice extensible, but do not add fragile search-engine HTML scraping as a fallback. Sources: [Tavily pricing](https://www.tavily.com/pricing), [Tavily Search API](https://docs.tavily.com/documentation/api-reference/endpoint/search), [Brave Search API](https://api-dashboard.search.brave.com/documentation).
- [x] Added the separate masked Tavily key field, save/clear actions, 8–1024 printable-ASCII validation, independent Credential Manager target, and secure in-memory clearing. The request path checks for a key before opening a network connection. All eight native regression groups pass at `builds/native-regressions-tavily-verified-20261211/run-20261211-054002-393-4647bd`.
- [x] Clean x64 v0.0.7 candidate built at `builds/agent-native-build-tavily-clean-20261211/.build-20261211-074234-652-5f2257`. PE checks passed with no browser-runtime imports and zero compiler warnings. Manager SHA-256: `A3FF96BFF09E1D2C3EA6C13E37BAB70627B239B79D9A1E3F52005A5BAE8D36F0`; Worker SHA-256: `881C611CF8395E8E05AD4A2A2F3D13C10FBE0812D8A3ECB00EB51A42456A938A`. Candidate remains isolated, unsigned, and unopened.
- [ ] Visual acceptance is still open. Computer Use previously returned an Explorer screenshot while the accessibility tree described Maya Win-Manager; no click or input was sent. Keep the existing single Manager instance open and do not replace it until a reliable visual capture path is available. The newly built candidate has not been installed or opened.
- The Maya Agent Catalog, general native MCP client, portable `skills/` library, Drakula/Hermes connector import/export, and browser/vision connector adapters remain planned work; they are not present in this candidate yet. The Broker currently exposes its own MCP server and uses Maya's existing multimodal request path for image attachments.
- Read-only Malkah snapshot on this date found Drakula/Hermes at `/home/daniel/Project_Drakula/Mark_1_Sunrise/drakula-hermes`, branch `dev2`, HEAD `688c32901`, with `deepseek-drakula` and `malkah-drakula` tmux sessions active. No session was attached or modified. Keep real connector acceptance deferred until those workflows are confirmed idle; continue with fake MCP fixtures and offline checks meanwhile.

## Native Streamable HTTP MCP support — 2026-12-11

- Added a native WinHTTP MCP transport alongside stdio. It negotiates current stateless protocol discovery or older initialize/session revisions, handles JSON and request-scoped SSE responses, paginates tools, and applies the same namespaced catalog and Ask/Deny gate as local connectors.
- Remote entries import from `mcpServers` with `url` and optional `headers`. Imports remain disabled, redact secret values from saved settings, and stage static header values in Windows Credential Manager. HTTPS is required for remote hosts; plain HTTP is limited to loopback; URL user-info, query strings, reserved protocol headers, and redirects are rejected.
- The 2026 `x-mcp-header` extension is validated and mirrored for safe string/integer/boolean tool arguments, including base64 sentinel encoding when values cannot be sent as plain visible ASCII. Invalid annotations exclude that tool.
- Local synthetic fixture coverage passes for modern HTTP discovery, older session negotiation, SSE response parsing, header matching, URL security and secret redaction. These tests do not contact Drakula, Hermes, or another remote server. Interactive MRTR/elicitation, OAuth device flows, the deprecated HTTP+SSE transport, browser-control adapters, and live third-party connector acceptance remain open.
- The native regression suite passed all 11 groups after the transport integration. Maya, Broker, Drakula, and the open Manager were not restarted or contacted; no repository release or remote push was made.

## Native Maya Agent tool catalog foundation — 2026-12-11

- [x] Added one native registry for built-in web, skill, and Broker tools. Each definition is bounded and validated for API name, description, object input schema, total size, and duplicate names.
- [x] Added an MCP `tools/list` schema adapter that produces stable `mcp__server__tool` names and retains the original MCP server ID and remote tool name. Invalid IDs/schemas and name collisions fail closed.
- [x] The Agent request sends schemas from that registry and validates streamed tool calls against the same registered-name set before approval and dispatch. The built-in Broker tools keep their existing local execution path.
- [x] Added regression cases for mixed native/MCP catalog entries, schema conversion, source identity, duplicate names, invalid server IDs, invalid input schemas, and registry-backed tool-call acceptance. All eight native regression groups passed at `builds/native-regressions-agent-catalog-20261211/run-20261211-075228-683-5c082d`.
- [x] Built an isolated x64 v0.0.7 candidate at `builds/maya-agent-catalog-20261211/.build-20261211-095359-826-793f8e`; both PE outputs passed x64 and no-browser-runtime checks. The production executables were not replaced, launched, or signed.
- [ ] This is the catalog foundation only: there is no external MCP process/HTTP transport, connector setup/catalog UI, per-server tool selection, or live Drakula/Hermes call yet. Continue with stdio MCP transport and an explicit, reviewable connector configuration before testing real connectors.
- Maya, the current Win-Manager instance, Broker, and Drakula were not restarted or contacted. `VERSION=0.0.7`, `CHANNEL=dev`; no commit, tag, package, or push was created.

## Maya Agent ecosystem research and compatibility plan — 2026-12-11

### Read-only findings

- An earlier read-only checkpoint inspected `/home/drakula/.drakula/drakula-agent` at branch `dev`, HEAD `4d01a34`; treat that as historical, not the active checkout.
- Fresh read-only Malkah inspection on 2026-12-11 found the active checkout at `/home/daniel/Project_Drakula/Mark_1_Sunrise/drakula-hermes`, branch `dev2`, HEAD `688c32901`, clean at inspection time. Its `agent/transports/drakula_tools_mcp_server.py` allowlist includes `web_search`, `web_extract`, browser navigation/actions, `browser_console`, `browser_vision`, `vision_analyze`, image generation, skills, TTS, and gated Kanban tools; the server deliberately excludes shell and general file editing. The exact tool name `browser_c` was not found, so treat that as a UI shorthand until its source is identified.
- The live Malkah read-only snapshot showed `deepseek-drakula` and `malkah-drakula` tmux sessions plus active Drakula processes. Nothing was attached, messaged, stopped, restarted, or modified. Keep live Drakula/Hermes connector tests disabled while those workloads are active.
- Current Hermes documentation describes MCP connections over stdio and HTTP, per-server tool filtering, browser toolsets (`browser_exec`, `browser_cdp`, `browser_dialog`, `browser_vault`), plugins, and portable skills. Reuse these interoperability contracts and progressive tool discovery, not the Hermes runtime or its Python dependencies. Hermes tool names differ from Drakula's, so the Maya catalog should map capabilities and preserve each server-qualified source name rather than assume names are identical.
- MCP is the common boundary: a JSON-RPC protocol for tools/resources/prompts, with stdio and HTTP transports, discovery, cancellation, progress, and explicit consent expectations. DeepSeek Harness' own MCP client uses stable server-qualified tool names. This is a cleaner bridge than embedding either agent wholesale.

### Maya Agent target architecture

- Keep the chat runtime and approval UI native C++; do not ship or require DeepSeek Harness, Hermes Agent, Node.js, or Python for core Maya Agent chat. Keep Maya's selected model as the inference backend and let the native agent loop own tool-call parsing, streamed reasoning/text, approvals, cancellation, and session persistence.
- Implement both sides of MCP behind one native registry: Maya Agent consumes optional Drakula/Hermes/third-party MCP servers, and can expose a curated Maya Agent MCP server for those clients. Import/export common `mcpServers` config where practical. Show transport, executable/endpoint, trust, and each server's tools before enabling it. Drakula's Malkah server may use user-configured SSH stdio; never silently launch remote work or expose it by default.
- Reuse tool behavior through MCP contracts rather than copying Python or JavaScript internals. Preserve stable names such as `mcp__drakula__web_search`; do not assume stateless MCP can support tools that require an agent-loop callback. Keep file/shell/system-control and background/delegation tools out of the default catalog.
- Add a curated **Maya Agent Catalog** in Win-Manager with three kinds of entries: built-in native tools, optional MCP connectors, and portable skills. Start with a small declarative manifest/catalog, not a general executable plugin loader. Each entry records pinned version/commit and digest, license, publisher/trust tier, supported OS, dependencies, capabilities, and requested permissions. Show prerequisites and access before install/enable; cache metadata and support pin/rollback. Do not load arbitrary downloaded DLLs or run imported scripts automatically.
- Start a versioned `skills/` library in this repository rather than creating another repository now. Use the open Agent Skills directory and `SKILL.md` YAML-frontmatter format so skills can move between Maya Agent, Drakula, and Hermes. Load skill descriptions first and full instructions only when selected. Treat imported skill text as untrusted guidance; scripts are not run automatically and remain deferred behind explicit tool approval.
- For vision, prefer the existing Maya multimodal request path: attach the image to the selected local model when its profile and Maya Vision are enabled. Add a `vision_analyze` tool alias only if it improves the model/tool loop; do not introduce a second vision runtime for ordinary chat. Validate image MIME/size, local-model capability, and clear unavailable diagnostics.
- Maya Broker's first-party MCP tools are exposed in the native Maya Agent loop through a loopback-only WinHTTP JSON-RPC adapter. The media catalog and generation tools appear only when Broker is ready and enabled in Chat Defaults, and each call requires one-time approval. If Maya Vision is enabled, image content from Broker is passed as image input on the next model turn. Browser automation remains an optional third-party MCP connector; only build native Chrome/CDP if interoperability tests show MCP is insufficient. The catalog must disclose that browser tools can access logged-in pages and require per-action approval.

### Phased scope and acceptance

1. **Core Maya Agent:** native streaming/tool-call loop, structured tool registry, Ask/Deny approval, cancellation, durable chat history, local Maya web search/fetch, image attachments to Maya Vision, and Broker MCP. No DSH/Hermes runtime dependency in the package.
2. **Portable ecosystem:** add the in-repo `skills/` library and catalog manifest; implement the native MCP client for stdio and Streamable HTTP; support Drakula/Hermes `mcpServers` import/export and explicit connector selection for browser, vision, web, and skills. Start with deterministic fake MCP servers, then opt-in real connectors only after their owners' active sessions are clear.
3. **Later opt-in catalog:** voice/Whisper/TTS, broader memory/session search, additional media providers, and native browser provider. Defer host shell/file control, autonomous delegation, arbitrary code plugins, and the full Hermes tool surface until Maya has a reviewed permission model and Windows sandbox story.
- Acceptance must cover MCP discovery and schema validation, server failure/reconnect and cancellation, stable names, Ask/Deny enforcement, imported config secrecy, skill format/size/path validation, catalog digest/version checks, and cross-agent smoke tests in both directions. Live Drakula/Hermes tests must be opt-in and must not interrupt their existing sessions.
- Only after this architecture and the outstanding v0.0.7-dev chat/Broker/UI acceptance work pass, set `VERSION=0.0.8`, `CHANNEL=dev`, update `CHANGELOG.md`, build/package, and push to `dev` only. Keep `beta` and `main` untouched until Daniel approves later release promotion.

### Research sources

- [Agent Skills specification](https://agentskills.io/specification)
- [Model Context Protocol specification](https://modelcontextprotocol.io/specification)
- [Hermes tools and toolsets](https://hermesagent.com/docs/user-guide/features/tools)
- [Hermes MCP](https://hermesagent.com/docs/user-guide/features/mcp)
- [Hermes browser automation](https://hermesagent.com/docs/user-guide/features/browser)
- [Hermes skills system](https://hermesagent.com/docs/user-guide/features/skills)
- [Hermes official MCP Serve plugin](https://github.com/NousResearch/hermes-official-plugins/tree/main/mcp-serve)
- [Hermes official plugin catalog repository](https://github.com/NousResearch/hermes-official-plugins)
- [DeepSeek Harness MCP client package](https://github.com/deepseek-ai/deepseek-harness/tree/master/packages/mcp/mcp-client)

## Native agent ecosystem follow-up — 2026-12-11

### Architecture decision from Drakula, Hermes, and DeepSeek Harness research

Maya Agent remains a native C++ harness inside Win-Manager. Maya Engine provides the selected model and its multimodal path; it does not become an agent runtime. The native tool registry, streaming/tool-call loop, approval UI, cancellation, history, skills reader, web tools, and Broker adapter are first-party. DSH and Hermes are architectural references only; Maya does not bundle their runtimes, plugin loaders, Node.js, or Python.

Use three extension types in one Maya Agent Catalog:

| Entry type | Contract | Maya direction |
| --- | --- | --- |
| Native capability | Compiled into Win-Manager; typed schema and bounded handler | Web search/fetch, Maya Vision through Maya's API, Broker media/gallery tools |
| MCP connector | Standard MCP JSON-RPC over stdio first, then Streamable HTTP; server-qualified tool names | Optional Drakula/Hermes/third-party browser, search, vision, TTS or domain tools |
| Portable skill | Agent Skills `SKILL.md` instructions, loaded on demand | Shared skill library; no automatic script execution |

The DSH model is useful for per-server lifecycle, stable `mcp__server__tool` names, cancellation, and shared tool dispatch. Hermes contributes explicit per-plugin server allowlists, bounded calls, and separation of plugin code from core. Drakula's curated MCP surface is the practical source for optional browser, image, TTS, and skill capabilities. These systems do not share a binary plugin ABI, so Maya will interoperate through MCP and Agent Skills rather than load their Python or JavaScript plugins directly.

A plugin catalog entry must show provenance, pinned revision/digest, license, publisher/trust tier, supported transport, dependencies, and requested permissions. Imported connectors stay disabled until the user sees the exact executable/endpoint and enables them. Enabling an executable allows it to run with the current Windows account; per-call approval gates model-issued tools, not arbitrary behavior inside that process. Do not fetch or run catalog executables automatically. Do not load arbitrary DLLs, scripts, shell tools, background jobs, or remote-control tools by default.

### Capability map and scope

- **Ready as first-party paths:** native `web_search`/`web_fetch` (search needs a configured Tavily credential); image attachments use Maya Vision when the selected profile supports it; Broker media tools use the existing native MCP adapter and approval flow.
- **Optional compatibility path:** local MCP stdio servers can be imported from `mcpServers`, inspected, enabled, and called through the native tool registry. An optional server may be launched by an absolute `.exe` path, including a user-installed runtime such as `node.exe` with fixed arguments; Maya Agent itself does not need that runtime. Shell wrappers such as `.cmd` are rejected.
- **Browser automation:** keep as an optional MCP connector until we confirm the exact `browser_c` interface and its logged-in browser/session permissions. Web search/fetch are not represented as full browser automation.
- **Skill portability:** keep the repository `skills/` library in Agent Skills `SKILL.md` format. Support discovery, opt-in, and on-demand instruction loading. Scripts and extra files remain non-executable and are not copied as part of skill import.
- **Deferred:** Streamable HTTP MCP, per-tool selection, signed/versioned online plugin-catalog distribution, OAuth/account onboarding, audio/Whisper/TTS, autonomous delegation, memory providers, and native Chrome/CDP control. Add a capability only with an actual user workflow, bounded permission design, and offline tests.

### Current implementation evidence and limits

- Native stdio MCP now starts only enabled connectors when Maya Agent needs tool discovery, negotiates modern or supported legacy protocol, paginates tools, names them by server, forwards supported tool content, and supports cancellation. Imports remain disabled until enabled; environment secrets are kept in Windows Credential Manager.
- The offline MCP fixtures and full native regression runner pass nine groups. The isolated source candidate at `builds/maya-agent-mcp-candidate-20261211T085000Z/.build-20261211-104916-910-34cc93` is x64 and passed PE/no-browser-runtime checks. It is unsigned, not launched, and did not replace production files.
- Malkah SSH was unreachable in this recheck, so the current `/home/daniel/Project_Drakula/Mark_1_Sunrise/drakula-hermes` checkout and `browser_c` name were not revalidated. The earlier read-only source snapshot remains historical; no Drakula session was attached, messaged, or interrupted.
- A fresh local process read showed Maya, Broker, and one Manager still active; the Manager process path is an older 0.0.6-dev candidate. No process was changed. Do not replace/restart it until the separate visual-acceptance and active-workflow gates are resolved.

### Next work order

1. Complete native MCP connector diagnostics, failure/reconnect behavior, selection granularity, result/image handling, and denial/cancellation fixtures.
2. Add the user-facing Maya Agent Catalog for native capabilities, local skills, and optional MCP connectors, with source, readiness, dependencies, and permission summaries.
3. Add Streamable HTTP and standard import/export support only after local stdio lifecycle is accepted; then build curated Drakula/Hermes connector recipes without bundling those runtimes.
4. Verify cross-agent compatibility using isolated fixtures first; make real Drakula/Hermes calls only when Malkah is reachable and its active workflows are confirmed idle.
5. Continue outstanding v0.0.7-dev search freshness, Chat/Chat Defaults/Usage/composer visual checks, and authorized Broker/HF/gallery/video acceptance. Bump/push only after all acceptance gates pass.
## Current continuation checkpoint — 2026-12-11

- [x] The official Project Maya releases page shows v1.2.11 as latest. Win-Manager is the signed x64 v0.0.7-dev build; the latest observed window and health state were Maya 1.2.11, Abliterated profile, Vision ON, and 272K context. No Maya update or restart was done in this continuation.
- [x] One Maya Win-Manager process remains open. Maya Broker service and its MCP stdio child are running; `0.0.0.0:8082` is owned by MayaBroker.exe.
- [x] Fresh Broker offline suite passed all 17 targets at `builds/Broker/tests/offline-smokes-20261211-024814-583-ff4aa3`.
- [x] Fresh native Win-Manager regression suite passed all 8 groups at `builds/native-regressions/run-20261211-024857-842-a1b185`.
- [x] `git diff --check` passed; only the repository's existing LF-to-CRLF notices were reported.
- [x] The 0.0.7-dev Changelog status now reflects Maya v1.2.11. Its byte-for-byte backup is verified under `_codex-backups/Changelog-v0.0.7-current-20261211T042955685/`.
- [ ] Live search acceptance is unresolved: a keyless Tavily `web_search` call returned HTTP 429. Tavily's documented search endpoint requires a bearer key. The native Connect your tools page now has a dedicated masked field saved in Windows Credential Manager; no Tavily key is configured in this account, so live online search cannot yet be validated. `web_fetch` must not be presented as a substitute for search.
- [ ] Visual checks of Chat, Chat Defaults, Usage, and composer; live Broker catalog/handoff and media generation; authenticated HF transfer; gallery/video playback remain open. The live checks require the current Harness approval gate to be resolved before further UI automation.
- [x] Maya, Broker, and the Manager were left running; no stop, restart, or engine update occurred. The dev checkout is `VERSION=0.0.7`, `CHANNEL=dev`; keep development on `dev`, with no promotion to `beta` or `main` before acceptance. The native health-response normalizer and Harness request-settings fix pass all eight regression groups. One signed x64 v0.0.7-dev Manager is open. Maya remains v1.2.11 on port 8082 and was not restarted or upgraded. Daniel confirmed Drakula's Malkah API task is finished. A fresh Harness chat invoked `web_search`, displayed the one-time approval, and completed a result, so the earlier provider-registration error is fixed. Search freshness is still unaccepted: the answer claimed v1.1.27 while [the official v1.2.11 release page](https://github.com/mw00/project-maya/releases/tag/v1.2.11) is marked Latest. The current review also keeps the Chat error reproduction, Chat Defaults/composer visual checks, combined Usage page, Broker tests, and remaining 0.0.7-dev acceptance open.

## Live Harness web-search checkpoint — 2026-12-11

- [x] Pinned `dsh-web-search-plugin` entrypoint is wired as an absolute local file URL in the generated DSH patch; a fresh chat no longer reports “provider isn't registered.”
- [x] End-to-end tool path observed: Harness requested one `web_search`, the native one-time approval prompt appeared, approval was accepted, and the same chat returned a search-based answer. No `web_fetch` fallback was used in this test.
- [x] The prior keyless Tavily query returned HTTP 429 during live model-driven use, and direct `web_fetch` of the GitHub release API succeeded. This exposed that earlier ad-hoc keyless success does not establish a supported or reliable search path. The endpoint now follows Tavily's documented bearer-key contract.
- [ ] Search accuracy/freshness acceptance remains open: the Harness answer stated v1.1.27, whereas the official GitHub release page marks v1.2.11 Latest. Check the returned source list and make sure the model uses a current official source before marking search acceptance complete.
- [x] Maya Engine stayed running on 8082; one Maya Win-Manager instance remains open. No engine update or restart occurred.

## 0.0.7-dev acceptance — 2026-12-10

- Fix and regression-test the Chat failure shown in the screenshot (`json.exception.type_error.306`). Normalize health-response shape and types before storing it globally, and test empty, null, partial, and malformed nested defaults so Chat does not call `value()` on JSON null.
- Apply the latest global Harness Chat Defaults to existing Harness conversations at request time; preserve each conversation's runtime and session. Cover a stale per-chat `web_search=false` snapshot with current global `web_search=true` in the native regression suite.
- Keep Chat native C++; use the pinned DeepSeek Harness sidecar with Maya's selected local model. Expose Harness reasoning, tool approval, MCP, and the pinned Web Search plugin. Keep tool approval at Ask, and prove that the local model can invoke search, receive real online results, and answer in that same chat after the one-time approval.
- Rework native Chat Defaults to follow Maya's information hierarchy: running model, context slider, engine settings, port, sampling presets, thinking choices, sampling sliders, length/repeat controls, and clear switch-style toggles. Compare each visible control and its behavior with `http://127.0.0.1:8082/#settings`; do not embed a web view.
- Keep the chat composer native, compact, bottom-docked, and visually aligned with Maya's composer. Verify Add/files, reasoning selection, and Send at the window sizes used on monitors 1 and 3.
- Keep one native Usage page that combines Token Usage and Usage/Savings data and controls. Verify the period controls, usage chart/cards, savings figures, and pricing editor all load from Maya endpoints.
- Keep the chat transcript and composer responsive to the available width; use a clear round Send affordance, keep Stop separate while streaming, and give the Chat Defaults controls visible switch styling without changing their saved checkbox semantics.
- Build and open one non-elevated v0.0.7-dev Manager candidate. Use only its Win-Manager update flow to update Maya from 1.2.7 to v1.2.11, preserving the three local Maya edits and restoring the previous mode/model. Do this only after Daniel confirms Drakula's Malkah API task is finished; verify the engine health and model afterward.
- Keep generated files under `builds/`. Audit repository dirt and organize only known project-owned outputs; preserve user files, all backups, and prior build results. Do not reset or delete unknown artifacts. Do not publish or promote this dev candidate.
- [x] Native regression suite passes with null/invalid-health, malformed nested defaults/API-key/update-flag, and Harness streaming cases (8 groups).
- [x] Native regression suite covers existing Harness chats whose saved web-search flag is off while current Chat Defaults enable it; all eight groups pass.
- [x] Build signed x64 v0.0.7-dev Manager/Worker executables after the Chat layout/composer/toggle changes; verify version resources, Authenticode, and all eight native regression groups.
- [ ] Visually review the rebuilt Manager on monitors 1 and 3.
- [x] The pinned Harness runtime under `builds/Harness-0.0.7-dev-20261210T141656202Z` contains the web-search plugin and passes manifest, lock-hash, and native integrity checks. The rebuilt x64 `asInvoker` v0.0.7-dev Manager/Worker candidate and repo-root executables verify with the locally trusted publisher certificate.
- [x] Maya Agent chats default to web search enabled with Ask approval. Tavily key presence is reported in Chat Defaults, and the separate masked credential control lives under Connect your tools. Existing conversations use current global agent settings. A live search with a user-configured Tavily key and official-source freshness is still pending acceptance.
- [ ] Chat Defaults, composer, combined Usage page, and live online search are visually and operationally accepted.
- [x] Win-Manager's update preflight reported Maya v1.2.7 → v1.2.11 with `ready=true` and `dependency_ok=true`, without stopping Maya. Refresh that preflight before applying the update.
- [ ] After Daniel confirms Drakula is finished, update and restart Maya through the Win-Manager UI, preserve all 3 tracked Maya edits, verify the same model returns, and leave exactly one v0.0.7-dev Manager open. Do not bypass Win-Manager or modify Maya directly.

## Daniel's Harness Chat and version direction — 2026-12-09

- Win-Manager Chat remains a native C++ interface, but DeepSeek Harness becomes its agent runtime: it owns sessions, reasoning/tool orchestration, MCP and optional web search. The active Maya profile/model remains the inference backend through Maya's loopback OpenAI-compatible API; Harness must not download or load a second copy of the model weights. Keep Direct Maya available as an explicit runtime choice.
- Harness is the default for new chats in packages that include the pinned Windows sidecar. Check readiness before each request; if Harness is missing or incompatible, show an actionable error and never silently fall back. Preserve each existing chat's runtime and keep Direct Maya explicitly selectable.
- Chat Defaults must show the Harness runtime and selected Maya model binding, workspace, reasoning level, tool approval, MCP and optional web-search controls. The compact composer stays anchored at the bottom and follows the Maya Chat composer behavior at `http://127.0.0.1:8082/`. Whisper is deferred.
- Harness must stream answer and reasoning updates into the existing native transcript, support cancellation, preserve session-to-chat mapping, and surface provider/tool errors. Tool execution starts with ask-before-approval and workspace-scoped access; no silent runtime fallback.
- Work in sequence: complete the native opt-in Broker and Windows DeepSeek Harness Chat, then pass isolated acceptance. The existing `VERSION=0.0.6`, `CHANNEL=dev` metadata and `0.0.6-dev` in-development changelog entry are provisional working-tree state; they are not a completed release. Finish the Broker and Harness acceptance gates before packaging, tagging, or publishing `v0.0.6-dev`. This does not claim live Maya/Broker acceptance or authorize promotion to beta/main.
- Version lanes are `0.0.0` baseline, `0.0.x` development on `dev` (starting `0.0.1-dev`), `0.x.0` beta on `beta` (starting `0.1.0-beta`), and stable releases on `main` starting at `1.0.0` and following SemVer thereafter. Keep numeric `VERSION` plus `CHANNEL` aligned with the lane and reject mismatched package/tag/branch combinations.
- Maya remains protected: no Maya stop, restart, upgrade, API request, model inference, or media test until Daniel confirms Drakula's Malkah task is finished.

## Harness integration decision — 2026-12-08

- Pin the first Windows Harness adapter to the official `dsh-v0.2.3-alpha.4` source contract. This is a prerelease/developer preview; do not track an unpinned `latest` tag. Its Node 26 minimum is 26.13.1, so the machine-wide Node 26.2.0 cannot run it. Bundle an integrity-checked Node runtime and Harness install under `MayaWinManager\Harness`; keep the profile, sessions, and logs in Maya's per-user data area. Never install Node globally.
- Keep the chat window and composer native C++. Run Harness as a Manager-owned hidden sidecar. Configure one local OpenAI-compatible provider that points only to Maya's loopback `/v1` API and the currently selected model. Keep Direct Maya Chat explicitly selectable, preserve each existing chat's runtime, and show an actionable error if Harness is selected but unavailable; do not silently fall back. The pinned provider guide documents custom model APIs for self-hosted OpenAI-compatible servers.
- Streaming contract: DeepSeek's supported ACP profile is the safe automation interface for native clients and exposes persistent sessions, model/reasoning selection, MCP, prompts, cancellation, semantic updates and one-shot permission requests. ACP deliberately omits raw provider deltas and Harness-specific presentation. Harness Web Host Remote MUX is the only inspected route that carries live assistant text/reasoning deltas (`session/follow`, `assistantStream: true`), but it is a web-client protocol, not a documented stable native API. Keep the pinned Remote MUX adapter for Maya-like live streaming only with strict version pinning, loopback-only transport, authenticated token-to-cookie exchange, a conformance fixture for the exact request/frame schema, and actionable incompatibility errors. Do not silently downgrade to ACP or Direct Maya. If a pinned Host release breaks the MUX contract, ACP is the functional fallback only after explicitly accepting its less granular streaming behavior.
- Keep the token and cookie in memory, redact them from logs, bind the Harness sidecar to loopback, scope sessions to the selected workspace, and never expose the Maya API key or Harness launch token in the chat transcript.
- Keep Maya credentials out of DSH files and tool/MCP child environments. The pinned alpha.4 subprocess documentation says its managed shell/MCP child execution scrubs ambient credential-shaped variables before launch; if using `apiKeyEnv`, inject the Maya key only into the Harness process environment, never explicitly forward it to a child tool, and audit other plugin paths before enabling third-party plugins. If that boundary cannot be proven for the selected composition, use a loopback-only C++ auth relay with a short-lived inference-only token.
- Chat Defaults will expose runtime, workspace, reasoning, tool approval, MCP selection, and optional web-search settings. Ask-before-tool-execution is the initial policy; web search and MCP remain opt-in. Whisper is deferred. Match Maya's compact, bottom-docked composer while retaining the native Win-Manager rendering and scroll behavior. The first composer sizing change is implemented (36 px base input, 32 px toolbar); keyboard, resize, and visual behavior still need acceptance.
- Do not connect this adapter to the live Maya API, start Harness against Maya, or run live model/media tests while Drakula's Malkah API task is active. First validate protocol framing, approvals, cancellation, permission denial, workspace scoping, secret redaction, and recovery against a synthetic loopback provider.
- Sources: [official Harness release](https://github.com/deepseek-ai/deepseek-harness/releases/tag/dsh-v0.2.3-alpha.4), [custom model API configuration](https://github.com/deepseek-ai/deepseek-harness/blob/dsh-v0.2.3-alpha.4/docs/user/guide/providers.md), [pinned subprocess secret handling](https://github.com/deepseek-ai/deepseek-harness/blob/dsh-v0.2.3-alpha.4/packages/subprocess/subprocess/README.md), [Web Host contract](https://github.com/deepseek-ai/deepseek-harness/blob/dsh-v0.2.3-alpha.4/packages/bundle/web-app/README.md), [Remote MUX protocol](https://github.com/deepseek-ai/deepseek-harness/blob/dsh-v0.2.3-alpha.4/packages/api/gateway/src/stream-protocol.ts), [supported ACP contract and limitations](https://github.com/deepseek-ai/deepseek-harness/blob/dsh-v0.2.3-alpha.4/packages/acp/acp/README.md).

## Expanded goal

Complete and accept the native Broker, then finish acceptance of DeepSeek Harness as the agent runtime in native Windows Chat, using Maya's selected local model through its loopback API. Keep Direct Maya Chat as an explicit fallback. Chat Defaults exposes runtime, workspace, reasoning, tool approval, MCP and opt-in web-search controls; the composer remains compact and bottom-anchored like Maya's `http://127.0.0.1:8082/` Chat. The current development checkpoint is `0.0.6-dev`; its metadata and changelog entry are present. Visual acceptance and live Broker/Maya acceptance remain open. Version stages are `0.0.0` baseline, `0.0.x` development beginning at `0.0.1-dev`, `0.x.0` beta beginning at `0.1.0-beta`, and stable Main beginning at `1.0.0` and following SemVer thereafter. Do not stop or restart Maya or run live model/media tests while Drakula's Malkah API work is active.

## DeepSeek Harness and release-stage plan

- Run DeepSeek's official Harness runtime as a Manager-owned Windows sidecar behind the native C++ Chat UI. Configure its custom OpenAI-compatible provider to Maya's loopback `/v1` endpoint and the currently selected model. Keep Maya's own browser UI and engine startup unchanged; do not embed the Harness or Maya web UI in Win-Manager.
- Preserve the current Direct Maya Chat path as a selectable fallback. Do not silently fall back from Harness when it is unavailable or when a requested tool is denied.
- Chat Defaults will expose the Harness runtime choice, workspace, reasoning level, tool approval policy, MCP tool selection, and opt-in web search. Whisper is explicitly deferred to a later release. The composer will stay native, compact, bottom-anchored, and grow with typed lines like Maya's `8082` chat.
- Live assistant text/reasoning/tool streaming is a release gate. Use the Harness Web Host's documented Remote MUX WebSocket from native C++/WinHTTP because the stdio SDK reports durable session events/status but not the transient per-token stream. Pin the exact Harness revision and capability-check its session-follow, approval, cancellation, and reconnect behavior; do not silently substitute delayed final-at-turn output.
- Keep Harness profile, sessions, and logs under Maya per-user data; install its runtime with Win-Manager under `MayaWinManager\Harness`. Disable session-log upload and telemetry by default. Start with workspace-scoped permissions and ask-before-execution; web search and MCP remain opt-in. Do not enable full machine access by default. DeepSeek labels Harness experimental developer-preview software that has not undergone a security audit, so pin the runtime, verify dependencies and hashes, and require explicit trust before third-party plugins are installed.
- Do not depend on machine-wide Node or Python. The packaged runtime now uses pinned Node `26.14.0` and Harness `0.2.3-alpha.4`; `tools\harness-runtime\build.ps1` verifies the Node archive SHA-256, installs the locked npm tree with scripts disabled, and records executable/lock hashes. The mismatched PyPI `0.2.3a3` wheel is not used.
- Local-route acceptance must prove the selected Maya model and reasoning setting reach the Harness provider, tool calls return to the same conversation, approvals can be allowed/rejected, and failures stay visible. Exercise the bridge with a mock provider offline first; live Maya checks remain blocked until Daniel confirms Drakula is finished.

### Version train

- Keep the working tree on `dev`; `0.0.x` is the development line, `0.x.0` is the beta line on `beta`, and `x.0.0` is stable on `main`.
- Current metadata is `VERSION=0.0.6`, `CHANNEL=dev`, with a `0.0.6-dev` changelog entry. This is a development candidate, not permission to publish, tag, promote, or replace the open Manager. Keep promotion to `beta` or `main` gated on full acceptance and Daniel's approval.
- Update release/package validation to reject a branch/channel/version combination that does not match this stage map. Keep generated builds in the ignored `builds/` directory.

## Scope

- Keep Maya's upstream engine startup and browser UI intact. Do not update, stop, or restart the live Maya engine while Drakula has active API work.
- Finish the opt-in native C++ Broker inside Maya Win-Manager: guarded Maya handoff, media runtime and artifact handling, local/Hugging Face model access, and truthful reporting when live KV state cannot be restored.
- Keep the Manager native and lightweight, with installation paths and generated files contained under the Maya install root.
- Improve Chat live rendering, scrolling, compact composer, model family identity, catalog clipping, runtime switching, Broker Monitor telemetry, and dynamic upstream release notes.
- Preserve the existing one-instance Manager workflow and keep generated builds inside the ignored `builds/` directory.

## Acceptance checklist

- [x] Synthetic Harness-to-Broker acceptance passed on 2026-12-09: the pinned sidecar used the selected fixture model, streamed reasoning and its post-tool answer, executed an approved MCP call, denied a second call, restored a session after sidecar restart, honored web-search credential opt-in without making an external search, cancelled a delayed turn, and returned a valid synthetic Broker PNG as an OpenAI image input to the vision-capable fixture model. The isolated provider and Broker were local fixtures; Maya and a media backend were not contacted.
- [ ] Remaining Harness acceptance: prove the same image, reasoning, and tool path with Maya's actual selected model after Daniel confirms Drakula is finished; verify live provider/API error display, perform an actual opt-in web search only when explicitly selected, and visually accept the installed Chat Defaults and composer.
- [x] The synthetic test confirms pinned runtime hashes, hidden sidecar ownership, loopback binding, and an isolated profile/session home. Native integration targets `Maya\WinManager\Harness` for runtime files and Maya's per-user data area for profile/session/logs; default Maya startup and the user's existing Maya instance remain independent.
- [ ] Install and verify the actual v0.0.6-dev package's runtime and per-user state placement. A new offline resolver fixture now checks the installed `MayaWinManager\Harness` path, repository/staged fallbacks, and LocalAppData home; it does not substitute for verifying an installed package.
- [x] Native Chat Defaults expose Harness runtime, selected-model binding, workspace, reasoning, Ask/Deny, MCP, and opt-in web-search settings; new chats choose Harness and existing chats preserve their chosen runtime. The native composer is implemented as compact, bottom-docked, and line-growing.
- [ ] Visually accept the settings and composer in the installed Manager at supported display sizes.
- [x] Set `VERSION=0.0.6`, `CHANNEL=dev`, added the `0.0.6-dev` changelog entry, and verified the dev/beta/main version-lane rules. Full Broker/Harness acceptance and any publication remain separate gates.

- [ ] Chat follows streaming reasoning and answers only when the view is already at the bottom; manual scroll remains stable across thought/answer transitions and transcript refreshes. New send, regenerate and resume actions now force the first render to the new turn; native regression assertions cover that follow policy. Visual acceptance is still pending.
- [ ] Composer is compact by default and grows with typed new lines, not merely because files are attached.
- [ ] Model catalog controls stay clipped below the fixed header, and catalog/installed/sidebar avatars reflect the detected model family.
- [x] Recognized model families use embedded company marks for all current Maya catalog families: DeepSeek, Qwen, GLM/Z.ai, MiniMax, Hy4, InclusionAI/Ling and Thinking Machines/Inkling. The first five use Maya's matching web artwork; Ling and Inkling use their publishers' marks because Maya's web catalog has no logo entries for them. The two local DeepSeek profiles and their pack directories are present. The standard native regression suite now checks Maya's active-model response shape and verifies that Manager merges both DeepSeek profiles, marks both available, maps both to the DeepSeek icon, routes all seven provider families, and has all seven icon assets. Maya's direct `/api/models` currently returns only the active abliterated profile. The final Manager UI could not be launched through the separate SmartScreen prompt, so actual catalog-row rendering remains unverified.
- [x] Monitor polls through a single-flight, completion-rearmed `/metrics` timer: it waits 1 s while visible and idle or 500 ms during an active request, and backs off while hidden/minimized. A slow metrics response can no longer be followed immediately by another request just because a repeating timer elapsed. GPU-panel invalidation observes `hardware.gpus`; failed metrics reads keep the last good telemetry visible. Health checks use a 3 s timeout. Idle-window verification on 2026-12-07 measured six read-only `/metrics` calls at 2–79 ms; Monitor/Models navigation did not freeze. Freeze behavior during an active model request remains unverified.
- [x] Incomplete rows in expanded “Show all” history now trigger that same single-flight background metrics read instead of setting the foreground busy state and launching another Worker job. Active-request row catch-up was not exercised because Maya was kept idle.
- [x] Monitor change detection compares JSON through const references. It no longer clones the full request-history array on the UI thread every second while “Show all” is active. Six idle `/metrics` checks returned HTTP 200 in 2–79 ms; no freeze was reproduced during Monitor/Models navigation. Active-generation latency remains unverified.
- [x] Broker proxy, media/catalog lease, and stop paths use a shared/exclusive request-admission gate. The exact-profile ownership fix and longer Maya reload timeout passed live image-generation handoff; Maya returned loaded, Broker returned ready, and the media lease cleared. See the latest 2026-12-07 snapshot in `Broker/PLAN.md`.
- [ ] Header reports the live runtime and the switch target; the startup-mode selector is available on the Broker page, not duplicated in the header.
- [x] Monitor shows read-only Broker state, media runtime readiness, media lease, active model and KV-slot retention without claiming a live KV snapshot. Broker status refreshes every two seconds while Monitor is visible, including during chat, using a separate single-flight worker and card-only invalidation; failed reads are identified as stale. The status timer now has its own ID (16), distinct from restart (14) and runtime-switch animation (15); a compile-time assertion prevents collisions. This fixes the observed stale “Starting / Missing / Unknown” card, whose poll had been swallowed by the restart-timer branch. Current API status is ready, but visual confirmation of the fixed card is pending the Manager launch.
- [ ] Latest Maya release/news remains sourced dynamically from Project Maya.
- [x] Built an isolated v0.0.5 x64 Manager/Worker candidate at `builds/WinManager/.build-20261206-205630-965-ce91e2`; PE checks passed with no browser-runtime imports. The three native regression fixtures pass after the Monitor geometry expectations and nonzero-exit handling were corrected.
- [x] Built and installed the x64 v0.0.5-dev candidate from `builds/WinManager/.build-20261207-141414-245-0cccf5` after SHA-verified, timestamped backups. Manager SHA-256 is `2404E639E97C7101639D2B2A74BA838FDB97568BF5602D6FE9675FC43003F003`; Worker SHA-256 is `F681CAC20BC5080FAF3EAD1096543684D20869F1401EA13EA795B4C35EDC6D79`. PE checks passed with no browser-runtime imports, and all five native regression fixtures passed at `builds/native-regressions/run-20261207-123148-433-f5f0be`.
- [ ] Visual acceptance remains pending. Daniel explicitly authorized proceeding through Run Anyway/Run As, but the latest Windows inventory shows Explorer only; no Manager process or security prompt exists. CUA launch and Explorer input failed before sending input with `GetCursorPos: Access is denied`. Maya remains PID 22212; monitor 2 was left untouched.
- [ ] Push accepted work only to `dev` and `beta` on GitHub and Gitea; leave `main` unchanged until Daniel approves release after signing is resolved.

## 2026-12-07 scroll flicker mitigation

- [x] When clipping scrolls page controls, the parent now invalidates only exposed background pixels. The scroll handler already repaints visible children; the previous erase plus full-child redraw could flash the whole page and menu.
- [x] All five native regression fixtures pass at `builds/native-regressions/run-20261207-151127-719-29e31b`.
- [x] Built an isolated x64 v0.0.5 candidate at `builds/WinManager/.build-20261207-171216-684-15a354`; PE checks passed and found no browser-runtime imports. Production binaries were not replaced.
- [ ] Visual acceptance on monitor 3 is pending. The desktop inventory showed File Explorer at `WinManager` and no Manager process; the unsigned candidate has not been launched. Maya and Broker were untouched, and monitor 2 was left untouched.

## 2026-12-07 authorized idle-window verification

- Confirmed Project Maya v1.2.4 is latest and already running; no engine upgrade or restart was needed.
- With Maya idle, the Broker streamed-text probe returned HTTP 200; live still-image acceptance then produced one inspected gallery PNG and restored the same model with Maya idle and Broker ready. Detailed measurements and the KV-cache limitation are recorded in `Broker/PLAN.md`.
- All 5 native Manager fixtures and 12 offline Broker smokes passed. Final Manager window visual inspection remains pending; monitor 2 stayed untouched.

## Chat auto-follow fix and offline v0.0.5-dev candidate — 2026-12-07

- [x] Sending, regenerating or resuming a turn now forces the transcript to the new turn before streaming. Subsequent stream updates preserve deliberate manual scrolling and continue auto-following only when the reader remains at the bottom.
- [x] Added regression assertions for forced new-turn follow, first conversation render, already-at-bottom follow, and manual-scroll preservation. All five native regression fixtures passed at `builds/native-regressions/run-20261207-134233-357-39c20c`.
- [x] Rebuilt an isolated v0.0.5 x64 Manager/Worker candidate at `builds/WinManager/.build-20261207-154313-607-3a1ca5`; PE architecture and browser-runtime checks passed. No production executable was replaced.
- [ ] Visual acceptance on monitors 1 and 3 is blocked: live process inventory shows no Manager window and only the Windows security prompt process. Windows Computer Use rules prohibit operating that security prompt or bypassing it. Maya and Broker were left untouched; monitor 2 was left untouched.

## Broker mode-switch status-poll race — 2026-12-07

- [x] A live switch to Maya-only no longer stays pending when it overlaps the periodic Broker status poll: the poll result now resumes the switch when fresh or cancels it safely when invalid.
- [x] Added native assertions for successful and invalid Broker status-poll results.
- [x] All five native regression fixtures pass at `builds/native-regressions/run-20261207-140721-945-4a4257`. A fresh isolated x64 candidate built at `builds/WinManager/.build-20261207-160823-920-566321`; PE and no-browser-runtime checks passed. Candidate hashes: MayaNative `FD48A2ABC524A21AA9F80FA8055782A084DADFB6A59938A4F3C735E9F1678726`, Worker `4BE23F04AC9C6C68735F53243939078DA27ACDF5D30C050B6DBDD2BCE78DA22A`.
- [x] Production executable hashes remain unchanged: MayaNative `2404E639E97C7101639D2B2A74BA838FDB97568BF5602D6FE9675FC43003F003`, Worker `F681CAC20BC5080FAF3EAD1096543684D20869F1401EA13EA795B4C35EDC6D79`.
- [ ] Visual switch acceptance remains pending because the unsigned Manager is not running and Windows SmartScreen is still active; Maya and Broker were not touched.

## Resumed visual-check follow-up — 2026-12-07

- Re-ran the five native offline regression fixtures successfully at `builds/native-regressions/run-20261207-142131-039-9190ff`.
- Re-verified the isolated v0.0.5 candidate: x64, file version 0.0.5, `asInvoker`, unsigned; SHA-256 values remain MayaNative `FD48A2ABC524A21AA9F80FA8055782A084DADFB6A59938A4F3C735E9F1678726` and Worker `4BE23F04AC9C6C68735F53243939078DA27ACDF5D30C050B6DBDD2BCE78DA22A`.
- Live window and process inventory did not show Maya Win-Manager: only an Explorer window titled `WinManager` was present; MayaNative, MayaManagerWorker and MayaBroker were absent. SmartScreen processes remain, but the security dialog itself was not in the visible-window inventory. No security prompt was bypassed.
- Maya and Broker were not queried or touched. Monitor 2 remained untouched. Visual acceptance on monitors 1 and 3 is still pending.

## Resumed dev verification — 2026-12-07

- [x] Preserved strict root-only model-profile selection while adding an explicit allowlist for Broker's exact private runtime folder. Broker startup and stale-recovery paths now pass that folder; unrelated nested profiles remain rejected.
- [x] All 12 offline Broker smoke targets passed at `builds/Broker/tests/offline-smokes-20261207-144402-952-a9ff06`; the profile path fixture covers accepted Broker runtime profiles and rejected nested, external, junctioned, and shared-settings paths.
- [x] All five Win-Manager native regression fixtures passed at `builds/native-regressions/run-20261207-144516-792-159042`, covering Settings flow, model/profile discovery, process ownership, Chat streaming/model switching, and monitor geometry.
- [x] Built isolated x64 candidates without replacing production files: Manager/Worker at `builds/WinManager/.build-20261207-164611-203-ded2dc` (SHA-256 `32D6C807F1819696D446B022396D429BD18E1FE132B1BA0015A745AA0857DA26` / `DCF827528B5B2D00D354F3AFBC73CFE106B21B159069F06C8DB71A18A24FDC02`) and Broker at `builds/Broker/candidate-20261207-144707-303-9b4768/MayaBroker.exe` (SHA-256 `5ABD444E189789E72F82E5E7B402F9EE3B4A534F90917B2718938C7001C6E1A7`).
- [ ] Visual checks on monitors 1 and 3 remain open. The visible `WinManager` window was File Explorer; no Manager process was present. No security prompt was operated, and Maya/Broker were not started, stopped, restarted, or sent API requests. Monitor 2 was left untouched.

## Program Files Broker stale-recovery path fix — 2026-12-07

- [x] Stale recovery now resolves the private Maya profile from `BrokerWritableDataRoot(managerRoot)`, matching Broker startup. Program Files installs use `UserData\Broker\runtime`; developer installs keep their existing root layout.
- [x] Added an offline path helper and checks for Program Files, x86 Program Files, developer roots, and unsafe profile names.
- [x] All 12 Broker offline smoke targets passed at `builds/Broker/tests/offline-smokes-20261207-152445-568-193158`; all five native Manager regression fixtures passed at `builds/native-regressions/run-20261207-152543-723-c2e9f6`.
- [x] Built x64 candidate `builds/WinManager/.build-20261207-172629-230-42cdef` (Manager SHA-256 `2D8E511E8FBA2D9B0EBA49D61A7DC883899380214861436838CD18E35B44D3C8`; Worker SHA-256 `9FC4777CF3F817BC60A398BA5EFA47826A93A415E8D26215C62957CB06E99B38`) and installed it at the repo root after SHA-verified backups.
- [x] Built an isolated x64 Broker candidate at `builds/Broker/candidate-20261207-154019-745-aa4a45\MayaBroker.exe` (SHA-256 `089A69D2C22E75F0201D1D65EB91BF7370D8940019946E042C500A30C4D5E5CA`); PE checks passed and production Broker was not replaced or started.
- [ ] Visual acceptance is pending. Explorer is open at the repo, but no Manager process/window is present; CUA returned `GetCursorPos: Access is denied` for input. Maya/Broker received no lifecycle or model/media requests; monitor 2 was left untouched.

## 2026-12-07 validated dev candidate and visual-inspection blocker

- [x] All five native regression fixtures pass at `builds/native-regressions/run-20261207-155006-605-8a5e5c`.
- [x] Built and installed Maya Win-Manager v0.0.5 x64 from `builds/WinManager/.build-20261207-175118-133-8878f8`. PE checks confirmed x64 outputs with no browser-runtime imports. Manager SHA-256: `FC7DDE694352FB5F32D177332C8D27F041BE0D2F1F8B4311BA94F806614D63AC`; Worker SHA-256: `3D659ECF217BA3D84B7FE63E2EA003DDE806F8B1677A36E188B8F789EDA663A8`. Both root binaries report version `0.0.5` and are unsigned. The previous binaries were backed up under `backups/` and verified by SHA-256.
- [ ] Visual acceptance remains pending. No MayaNative Manager process existed at start; the visible `WinManager` window was File Explorer. Daniel authorized running the unsigned build, but desktop input failed with `GetCursorPos: Access is denied` during both a fresh activation retry and Explorer click. The Manager was not launched, so no UI checks or Run Anyway/Run As interactions were completed.
- The active Maya engine remained on its existing process (PID 22212); no engine or Broker lifecycle action occurred. Monitor 2 was not interacted with.

## Reasoning disclosure follow-up — 2026-12-07

- [x] Restored “Hide thoughts” below the reasoning body while keeping the in-place expand/collapse path. Live reasoning inserts remain before the disclosure and shift its stored Rich Edit range as tokens arrive.
- [x] Updated the v0.0.5 development changelog.
- [x] Built x64 v0.0.5 candidate `builds/WinManager/.build-20261207-182543-349-0b0b93`; PE checks passed with no browser-runtime imports. Installed the Manager executable at the repo root after a fresh SHA-verified backup. Installed SHA-256: `98F486FDF0EDEF8817430265C7993CD44924E145950FA52850FA69DF6F4D6791`. The Worker was not replaced.
- [ ] Visual acceptance remains pending. Window/process inventory shows Explorer at `WinManager` and Maya only; no Manager process/window. Explorer activation and launching the Manager both failed with `GetCursorPos: Access is denied` before any security prompt appeared. Monitor 2 was left untouched; Maya stayed running as PID 22212, and no Broker/Maya lifecycle action occurred.

## Resumed Manager UI audit — 2026-12-07

- [x] Re-ran the five native offline regression fixtures after the reasoning disclosure change; Settings, model discovery, runtime ownership, Chat/API, and multi-monitor geometry all passed at `builds/native-regressions/run-20261207-164648-386-844080`.
- [x] Re-collected the 12 synthetic Broker offline smoke results from `builds/Broker/tests/offline-smokes-20261207-163544-314-4e8707`; all targets passed.
- [ ] Visual acceptance remains pending. Fresh Windows inventory shows Explorer at `WinManager`, with no Maya Win-Manager window. The Computer Use helper failed both launch and Explorer input with `GetCursorPos: Access is denied`; a fresh window inventory confirmed that no Manager or security prompt appeared. The unsigned executable was not launched, and no Run Anyway or elevation prompt was available to act on.
- Maya remains running as PID 22212. No Maya/Broker lifecycle action or live API request occurred, and monitor 2 was not interacted with.

## Resumed Manager UI audit — 2026-12-07

- Re-ran the five native Manager regression fixtures; all passed at `builds/native-regressions/run-20261207-170438-657-556ff8`.
- Re-ran all 12 offline Broker smokes; all passed at `builds/Broker/tests/offline-smokes-20261207-170621-613-cb7fcc`.
- Built the current x64 Manager/Worker candidate at `builds/WinManager/.build-20261207-190750-957-e249c0`; PE checks passed with no browser-runtime imports. Installed both at the repo root after SHA-verified backups: Manager `6F7B3046CBB92FB5A38C6DCEAEBBA0530DABDCE05B9F7FD552413DFBF5B0156F`, Worker `A3CE0699AF065FD65265052C2EA5FD705300539AFAF20E9FEBF314E217AF97D3`.
- Built an isolated x64 Broker candidate at `builds/Broker/candidate-20261207-170705-536-70a197/MayaBroker.exe`; PE checks passed. SHA-256 `AE3D2FEDB3D5EA8DE94C7FDADA4323AFA5480A1B4020F97F3846815DBA529522`. Production Broker was not replaced or started.
- Visual acceptance is still pending. No Manager process or security prompt appeared in the latest inventory. Computer Use launch and Explorer input returned `GetCursorPos: Access is denied` before any action, despite Daniel's explicit authorization. Maya remained running as PID 22212; no Maya/Broker lifecycle action or API request was made, and monitor 2 was untouched.

## 2026-12-07 targeted Chat and layout fixes

- [x] Normalized the in-place “Hide thoughts” expansion spacing so it matches the full transcript render; the collapse action remains an in-place edit and does not rerender the conversation.
- [x] `Place` now skips `MoveWindow` when the child's existing parent-relative bounds already match. Added assertions for equal and changed position/size cases.
- [x] All five native regression suites passed at `builds/native-regressions/run-20261207-173308-751-f8d13c`.
- [x] Built x64 v0.0.5 candidate `builds/WinManager/.build-20261207-193409-828-fa468c`; PE checks passed with no browser-runtime imports. Installed only `MayaNative.exe` at the repository root after verifying a timestamped backup. Candidate SHA-256: `61C455F2753F4B04DB91D7042991B5268143749B8967803B1EDF39395CCE8A07`.
- [ ] Visual acceptance remains pending: Windows Computer Use returned no usable window inventory, and process inventory showed no Maya Win-Manager instance. No launch or prompt interaction was attempted in this pass. Maya remained running as PID 22212; no Maya or Broker lifecycle action occurred, and monitor 2 was untouched.
- [x] Centered the current-model sidebar label and supporting text while preserving the existing card size and placement.
- [x] After that final source adjustment, all five native regression suites passed again at `builds/native-regressions/run-20261207-173641-557-211b6b`. The final x64 build at `builds/WinManager/.build-20261207-193726-932-15ee52` passed PE checks and was installed as `MayaNative.exe` only (SHA-256 `FE1E0FCF4891938D90D31616EBEA449CBD15858AE8A80E0A1A20B206C4F5516B`); the Worker was unchanged. The replaced executable is backed up and hash-verified at `backups/20261207-173829-537-a4db70-manager-before-centered-card-build/MayaNative.exe`.

## Reasoning scroll anchor and v0.0.5-dev rebuild — 2026-12-07

- [x] Expanding or hiding one reasoning block still edits only that section, and now preserves the character at the transcript viewport top when content above it grows or shrinks. Three scroll-anchor assertions were added to the existing Chat fixture.
- [x] All five native regression suites passed at `builds/native-regressions/run-20261207-180920-462-477c50`.
- [x] Built the x64 candidate at `builds/WinManager/.build-20261207-201018-476-5ba9f9`; PE checks confirmed both outputs are x64 with no browser-runtime imports. Installed `MayaNative.exe` (SHA-256 `762F0A40E4A88346E6E32136C694CCECE4279FC4E4D032ADCBEAF05B2D3B4777`) and `MayaManagerWorker.exe` (SHA-256 `4B515BC3B90BB401ED4C6D17623567BF40F71137CE5343377985C8CD806D5B02`) at the repo root after verifying both byte-for-byte backups in `backups/20261207-180835-416-0e2a3d-before-v0.0.5-dev-install/`.
- [ ] Visual acceptance on monitors 1 and 3 remains pending. The live desktop inventory showed Explorer at `WinManager` and no Maya Win-Manager process. Maya remained running as PID 22212; it was not restarted, and no Maya/Broker API or model/media work was performed. The rebuilt app was not launched because this new unsigned executable requires action-time confirmation at the Windows run warning.
- [ ] Still to verify visually: resizing on the three monitor resolutions, header layering during Settings scrolling, hide/expand without a chat jump, header button hover/edge colors, the live Maya-only/Broker switch, and model avatar/card layout. The corresponding source paths were inspected; this pass did not claim live UI acceptance.

## 2026-12-07 dev binary refresh and offline verification

- Rebuilt the current v0.0.5 dev checkout as x64 at `builds/WinManager/.build-20261207-202756-421-fe0009`; PE checks confirmed x64 outputs with no browser-runtime imports.
- All five native Manager regression fixtures passed at `builds/native-regressions/run-20261207-182948-711-d0a06e`; all 12 offline Broker smokes passed at `builds/Broker/tests/offline-smokes-20261207-183033-275-0442c6`.
- Replaced the two dev-root executables after verifying timestamped byte-for-byte backups at `backups/20261207T183222060Z-77f91102-before-current-dev-build/`. Installed SHA-256: MayaNative `EBFCF7E0B0E2A63FBFB3821A639CD2F4E914A83057E9326FA6F406AA7BE33184`; Worker `C2A26613837558033308CE508EEE93C4B3C05CEB8494C154DF82F2CFF39A88F2`.
- No MayaNative or Worker process/window appeared in the live inventory; Explorer was open at the Manager folder. CUA input was refused with `GetCursorPos: Access is denied` before any action, so no Run Anyway/Run As prompt was available and visual acceptance remains pending.
- Maya stayed on its existing engine process and port 8082. No Maya/Broker lifecycle, API, model, or media test was run in this pass; monitor 2 was not interacted with.
## Resumed dev verification — 2026-12-07 20:51

- [x] All five Win-Manager native regression fixtures passed at `builds/native-regressions/run-20261207-185021-387-39d154`, covering Settings flow, profile discovery, process ownership, Chat streaming/model switching, and multi-monitor geometry.
- [x] All 12 offline Broker smokes passed at `builds/Broker/tests/offline-smokes-20261207-185118-623-de45fd`, including path/reparse protection, Hugging Face policy/integrity, MCP cancellation, media artifact/vision contracts, streaming, and lifecycle policy. Synthetic fixtures and loopback-only traffic were used.
- [x] Built an isolated v0.0.5 x64 Manager/Worker candidate at `builds/WinManager/.build-20261207-205153-338-a0aa1a`; PE checks passed and found no browser-runtime imports. Installed binaries were not replaced.
- [ ] Visual acceptance remains pending. The process inventory showed Maya on PID 22212 listening on 0.0.0.0:8082, plus `CHXSmartScreen.exe`; it showed no MayaNative, Worker, or Broker process. Desktop input had failed earlier, so this pass did not interact with the security prompt or open a second Manager instance. Monitor 2 was left untouched.
- [ ] No Maya/Broker lifecycle, API, model, or media request was run. Drakula's active Malkah API task has not been declared complete.

## Broker credential input hardening — 2026-12-07

- [x] Hugging Face account entry now returns the move-only `SecretText` type and clears its temporary `std::wstring` with `SecureZeroMemory` on success and error paths before the Credential Manager save continues.
- [x] Built isolated x64 Broker candidate `builds/Broker/candidate-20261207-193407-425-038583/MayaBroker.exe`; PE checks passed with no browser-runtime imports. SHA-256: `E4F895B876FEC62ED99D434873011F7295DCCB0128E66C741E48E1D585D8CF1C`. Production Broker was not replaced or started.
- [x] All 12 synthetic Broker offline smoke checks passed at `builds/Broker/tests/offline-smokes-20261207-193457-264-04f531`. These did not call Maya or start a model/media runtime.
- [x] Maya Win-Manager and Maya remained running under the same observed PIDs (`MayaNative.exe` 12812; `maya-ds4.exe` 27580 under Maya's Python server 380). No app was restarted, no Maya API was queried, and no active Malkah workload was touched.
- [x] Source audit confirms the native Manager already contains the v1.2.5 chat refusal-ablation path and model settings for `parallel`; no duplicate UI setting was added. Visual acceptance remains pending.
- [x] Completed a read-only Windows host-RAM/CUDA research pass; findings are recorded below. The Maya profile and runtime were not changed.

## Manager Hugging Face token field cleanup — 2026-12-07

- [x] The account form now clears its password field immediately and wipes the full token-buffer byte length on every branch, including missing account labels and exceptions while creating the request.
- [x] The password control reader wipes its temporary UTF-16 copy after conversion, including exception paths; ordinary edit controls keep their existing behavior.
- [x] `BeginBrokerRequest` wipes a token from its by-value request if status/busy checks reject the submission before ownership moves to the async request state. Existing successful transfer cleanup remains in place.
- [x] Added native assertions for wide and narrow secret-buffer byte clearing. All five Win-Manager regression fixtures passed at `builds/native-regressions/run-20261207-195513-212-ebf92a`.
- [x] Built the isolated x64 Manager/Worker candidate at `builds/WinManager/.build-20261207-215617-342-55d864`; PE checks passed with no browser-runtime imports. Manager SHA-256 `FC281821CB207D64BA7DC74E69305F90A0C489B9811B69A6AC8AA68625D00C90`; Worker SHA-256 `0B11781E5A5C50E5DCE85C88CB33A9B6CA682948560F11E6B026B3C1512A84EA`. Production binaries were not replaced or launched.
- [ ] Live account UI validation remains pending. No Maya/Broker API or lifecycle action was performed; Drakula's active Malkah workload was preserved.

## Offline follow-up validation — 2026-12-07

- [x] Re-ran all five native regression fixtures successfully at `builds\native-regressions\run-20261207-200610-085-e96064` after the HF token reader was updated to erase its temporary UTF-16 buffer.
- [x] Built an isolated x64 v0.0.5 Manager/Worker candidate at `builds\WinManager\.build-20261207-220706-728-bcb661`; PE architecture and no-browser-runtime checks passed. Candidate SHA-256: MayaNative `88EFAA51FEAFE2B6A70E6F8B6DE4BF775DBFC719FC99A5C4AEA6EBE7CB3B2CA2`; Worker `4D11728006C9E3D51111484169EE2C64F1ECCFB0FDD89145323A75E266E8621B`. Production executables were not replaced or launched.
- [ ] Live HF account UI validation remains pending. No Maya/Broker API or lifecycle action was performed; active Drakula/Malkah work was preserved. CUDA/RAM investigation remains deferred.

## Windows host-RAM and CUDA audit — 2026-12-07

- The selected Abliterated profile on disk has --mmap-experts off, --dspark on, MAYA_DS4_WARM_CAP_GB=48, and DS4_LAYER_CACHE_MB=256; no helper GPU is configured. This is profile-file evidence, not proof of the environment inherited by the already-running process.
- Maya's settings and DS4 source define MAYA_DS4_WARM_CAP_GB as a host-side expert warm/copy budget. With --mmap-experts off, it caps how much CPU-lane expert data may be copied into host RAM; it is not a CUDA VRAM allocation request or a hard limit on total process RAM. DS4_LAYER_CACHE_MB=256 is a separate 256 MiB layer-major cache budget, not the complete expert set. The reviewed code shows no fixed 50% system-RAM ceiling.
- Raising this cap from 48 to 72 GB therefore does not ask CUDA to allocate 72 GB. It can increase host RAM and Windows commit pressure; that may indirectly make pinned staging or later CUDA setup fail, but the prior failure's cause is unverified. No repository-local log under Maya data/logs contains the 72 GB failure.
- Daniel reiterates that the 72 GB attempt failed with what appeared to be a CUDA limitation rather than a Maya-side cap. Keep that as an observed but not yet independently verified diagnosis; leave the 48 GB profile value unchanged and do not retry higher values until the exact CUDA error, allocation logs, and Windows commit headroom have been checked.
- NVIDIA documents Windows' limited Unified Memory behavior and says managed-memory GPU oversubscription is unavailable in that mode. The CUDA spill-to-system-memory behavior in NVIDIA's Windows guide is specifically for DGX GB300; it must not be generalized to this GeForce RTX 4080 system. Maya's explicit CPU/RAM expert tier is a separate mechanism, and host-to-GPU traffic remains constrained by the interconnect and host memory path.
- On 128 GB RAM, 75% is 96 GB; 80–90 GB is 62.5–70.3%. Do not choose a cap from the percentage alone. When the Malkah task is finished and Maya is idle, capture the engine's memory-plan/error lines plus Windows available RAM and commit limit, then distinguish a host allocation/commit failure from a CUDA device-allocation failure before changing the cap. If host budget is the blocker, raise it incrementally and preserve OS headroom; if CUDA VRAM is the blocker, tune the GPU/context allocations separately.
- No setting or running process was changed. Live measurement and tuning remain gated until Daniel confirms Drakula's Malkah API task is finished.
- Sources: Project Maya SETTINGS.md and DS4 model source; NVIDIA [CUDA Programming Guide](https://docs.nvidia.com/cuda/cuda-programming-guide/02-basics/understanding-memory.html#limited-unified-memory-support), [CUDA Best Practices Guide](https://docs.nvidia.com/cuda/cuda-c-best-practices-guide/index.html#pinned-memory), and [DGX GB300 Windows oversubscription note](https://docs.nvidia.com/dgx/dgx-station-windows-guide/latest/coherency.html#oversubscription).

## Broker offline regression checkpoint — 2026-12-07

- [x] All 12 synthetic Broker offline smoke targets passed at `builds/Broker/tests/offline-smokes-20261207-211824-803-d202e6`, including AVI/WebM gallery storage and the video default parser assertion. No model or media backend was started.
- [x] Read-only snapshot confirms Maya `1.2.5` remains listening on `0.0.0.0:8082`; Maya and Win-Manager remain running, and no Broker process was started.
- [ ] Live Broker lifecycle, model restoration, and video playback remain gated until Daniel confirms Drakula's Malkah API task is finished.

## Native Manager integration verification — 2026-12-07

- [x] All five native Win-Manager regression fixtures passed at `builds/native-regressions/run-20261207-212316-443-4ebab0`.
- [x] The isolated v0.0.5 Manager/Worker candidate built as x64 without browser-runtime imports at `builds/WinManager/.build-20261207-232428-098-538823`; production binaries were not replaced or launched.
- [ ] Live visual and Broker lifecycle acceptance remain pending; Maya and the open Manager were preserved.

## Broker video vision continuation — 2026-12-07

- [x] Added bounded AVI/MJPEG frame extraction and a separate local Maya vision review for up to three sampled frames; the normal MCP result stays text-based because Maya's MCP adapter strips raw image blocks before the original model turn.
- [x] All 13 synthetic Broker offline smoke targets passed at `builds/Broker/tests/offline-smokes-20261207-215445-588-11dcc7`.
- [x] Built isolated x64 Broker candidate `builds/Broker/candidate-20261207-215541-188-34c3b9/MayaBroker.exe`; PE checks passed and SHA-256 is `3B54FB7361A95BE3800C52D763269EEBC4C29A998B18503782E35FDF2C966C01`. Production binaries were not replaced or launched.
- [x] No Maya API call, engine lifecycle operation, media inference, HF access, or CUDA warm-cap change was made. The observed listener on port 8082 remained running; Drakula's Malkah workload remains protected.
- [ ] Live video vision, video playback, and end-to-end Broker acceptance remain gated until Daniel confirms Drakula's active Malkah API task is finished. CUDA/RAM research remains deferred as requested.

## Broker tool guidance correction — 2026-12-08

- Corrected stale MCP help and README text: source supports separate AVI/MJPEG frame review, while the original MCP turn still receives only the textual description, not frame pixels.
- All 13 offline Broker smokes passed and the isolated x64 candidate built with PE checks passing. Production binaries and the Maya runtime were left untouched.
- Read-only process evidence: Win-Manager PID 12812; Maya engine PID 27580; listener `0.0.0.0:8082` owned by PID 380; no MayaBroker process. The profile warm cap remains 48 GB; no CUDA/RAM experiment was run.
- Live media acceptance remains gated on Daniel's confirmation that Drakula's Malkah API task is finished.

## Native Manager/Broker integration cross-check — 2026-12-08

- All five Win-Manager native regression fixtures passed at `builds/native-regressions/run-20261207-222209-279-b08007`, including Chat streaming/model management, runtime ownership, profile discovery, settings flow, and multi-monitor geometry.
- Built isolated v0.0.5 Manager/Worker candidates at `builds/WinManager/.build-20261208-002302-163-7f37f1`; both are x64 with no browser-runtime imports. Production binaries were not replaced or launched.
- The already-running Manager and Maya processes were left alone. No visual UI, Broker lifecycle, Maya API, model, media, or Hugging Face test was run.
- [ ] Live Broker selection/handoff, model restoration, media gallery acceptance, and the remaining multi-monitor visual checks are still open; do not close this goal until live gates are cleared and each requirement is proven.


## Authenticated Hugging Face transfer checkpoint — 2026-12-08

- The native Broker used the stored Credential Manager account to list 275 repositories and fetch one 1,277-byte JSON metadata file; its pinned Hub Git-blob SHA-1 matched. Separately, a prior acceptance run downloaded a 152-byte safetensors fixture through the authenticated account. The fixture remains present, and a current read-only SHA-256 check matches its download manifest. Full-size model-weight retrieval remains unverified and gated until Drakula's Malkah task is finished.
- Successful download responses now state token_exposed=false; the fresh candidate's already_present response retained that flag, returned no secret-bearing fields, and passed the local integrity comparison.
- All 13 offline Broker smoke targets passed at builds/Broker/tests/offline-smokes-20261207-223616-459-4208db. The isolated x64 candidate and SHA-256 are recorded in Broker/PLAN.md.
- Maya and Win-Manager were not restarted or replaced; no Maya API, model, or media test was run. Live Broker acceptance remains gated on Daniel confirming Drakula's Malkah API task is finished.
- Keep MAYA_DS4_WARM_CAP_GB=48. The earlier 72 GB failure remains unverified as a CUDA-side limit; defer further research and do not retry the higher value in this pass.

## Hugging Face response regression and candidate build — 2026-12-08

- Extracted the download-result JSON construction into one helper and added an offline smoke target for downloaded and already-present outcomes. It asserts token_exposed=false, absence of credential fields, and unchanged SHA-256 metadata.
- All 14 offline Broker smoke targets passed at builds/Broker/tests/offline-smokes-20261207-225158-900-c7be64.
- Built isolated x64 candidate builds/Broker/candidate-20261207-225305-116-7b376e/MayaBroker.exe (1,182,720 bytes; SHA-256 792CDB22161BA6943DB0167BFDA017C1DDEDB66CF28391A7099F54836228E20E). PE checks passed for x64 and no browser-runtime imports. Production was not replaced or launched.
- The smoke suite used synthetic fixtures and loopback-only traffic. No Maya API, engine lifecycle, model-weight download, or media inference was run; live acceptance remains gated on confirmation that Drakula's Malkah task is finished.

## Integrated Manager and Broker verification — 2026-12-08

- All 14 Broker offline smoke targets passed at builds/Broker/tests/offline-smokes-20261207-225158-900-c7be64, including the new successful-download response contract test.
- All five native Win-Manager regression fixtures passed at builds/native-regressions/run-20261207-225537-759-ba041d. They use synthetic configuration and an ephemeral HTTP fixture port; no Maya API call was made.
- Built Maya Win-Manager v0.0.5 x64 candidates at builds/WinManager/.build-20261208-005646-636-9093fb. PE checks passed for the Manager and Worker, and neither imports a browser runtime. Production binaries were not replaced or launched.
- Broker x64 candidate builds/Broker/candidate-20261207-225305-116-7b376e/MayaBroker.exe passed PE checks; SHA-256 792CDB22161BA6943DB0167BFDA017C1DDEDB66CF28391A7099F54836228E20E. Production Broker was not replaced or launched.
- No Maya or Broker process was started, stopped, or restarted. Live Maya handoff, model restoration, media generation/playback, and visual acceptance remain gated until Daniel confirms Drakula's active Malkah API task is finished.

## Broker transcript and KV continuity clarification — 2026-12-08

- Centralized Broker continuity text across status, catalog responses, and the media MCP tool description. It distinguishes Maya's in-flight MCP transcript retained by the still-running API server from the engine state: with `MAYA_DS4_SLOT_KEEP=1`, eligible DeepSeek state may restore from a disk slot after graceful engine unload/reload and reuse a matching prompt/image prefix; Broker does not preserve live RAM/VRAM state itself. Recovery depends on a successful slot save and a compatible engine/model/settings plus matching prompt and image identity. A miss requires prefill from the request history. `kv_cache_persisted=false` means there is no Broker-managed live snapshot; it does not mean Maya disk-slot retention is disabled. Restarting Maya's API server before the tool returns loses that pending turn; direct API clients must retain and replay their own history.
- Added regression assertions for both enabled and disabled slot-retention wording. All 14 Broker offline smoke targets passed at `builds/Broker/tests/offline-smokes-20261207-231232-736-c56ce5`; all five native Manager regression fixtures passed at `builds/native-regressions/run-20261207-231336-302-f599b0`.
- Built isolated x64 candidates only: Broker at `builds/Broker/candidate-20261207-231450-896-b4053f/MayaBroker.exe` (SHA-256 `6D9C82A29A2D66A29F28C825B4DDC19F09E5F7207A9E93C19F221C133BEDC2CA`) and Manager/Worker at `builds/WinManager/.build-20261208-011539-604-d133a1`. Native PE checks passed; no browser runtime was imported. Production binaries were not replaced or launched.
- Read-only process check found Maya Win-Manager PID 12812, Maya engine PID 27580, and listener `0.0.0.0:8082` owned by PID 380; no MayaBroker process. No Maya API/lifecycle, model, media, or Hugging Face test was run.
- Daniel reports that raising `MAYA_DS4_WARM_CAP_GB` to 72 GB failed due to a CUDA limitation. No profile or CUDA change was made; diagnosis/research is deferred per his instruction. Live Broker acceptance remains gated on confirmation that Drakula's Malkah API task is finished.
## Read-only Manager visual check — 2026-12-08

- The existing Maya Win-Manager window is uniquely identified as `MayaNative.exe` PID 12812 and is on monitor 3 (capture origin x=3847, y=0; 1346×761). Two read-only captures showed a mostly black client area with dark green strokes and no readable controls. The accessibility provider explicitly reports the target has higher Windows integrity than the Computer Use helper.
- No window activation, clicks, typing, process start/stop, or Maya API request was performed. The capture is insufficient to distinguish an actual blank Manager render from a high-integrity capture limitation; visual acceptance remains unresolved. Keep monitor 2 untouched.

## Broker continuation checkpoint — 2026-12-08

- Current Broker source compiled as an isolated x64 candidate, and all 15 Broker offline smokes passed. Candidate paths, hashes, and exact scope are recorded in `Broker/PLAN.md`; current v0.0.5 Manager and Worker candidates also compiled x64 without browser-runtime imports.
- No production binary was replaced or launched. Maya remained live (MayaNative PID 12812, engine PID 27580, port 8082 owned by PID 380); no Broker or smoke process remained after validation.
- Preserve the profile's 48 GB warm cap and defer CUDA research. Live Broker handoff/model restoration/media generation/playback and Manager visual acceptance remain gated until Daniel confirms Drakula's Malkah API task is complete.
## Hugging Face transfer checkpoint — 2026-12-08

- The Broker listed 275 repository metadata entries through the saved `daniel-hf` account and downloaded only an 806-byte public tokenizer JSON under `Broker/assets/`; its Git blob SHA-1 matched the Hugging Face tree OID and the Broker response reported `token_exposed:false`.
- This verifies the small-file transfer/integrity path, not private/gated repository access. No model weights, Maya API, engine lifecycle, media inference, or CUDA operation was used. Keep the 48 GB cap and defer CUDA research; live Broker acceptance remains gated on Daniel confirming Drakula's Malkah task is finished.
## Program Files Broker path audit — 2026-12-08

- Source review confirms Program Files Broker user data routes to `MayaWinManager\UserData`, including Hugging Face assets, builds, profiles, and gallery. Developer installs keep the repo root. The existing offline path smoke and latest 15-target suite cover the routing policy; no live Program Files install has been tested.
- No Maya/Broker lifecycle, model/media, HF credential, or CUDA operation occurred. The 48 GB warm cap remains untouched, and CUDA research stays deferred.
## Broker offline verification — 2026-12-08

- All 15 synthetic Broker smoke targets passed; an isolated x64 candidate built with PE checks passing. Production binaries and Maya were untouched.
- Maya Win-Manager PID 12812, Maya engine PID 27580, and port 8082 listener PID 380 remain present; no Broker process was started. The profile warm cap stays at 48 GB.
- Daniel reports the earlier 72 GB failure as CUDA-related. It remains undiagnosed; CUDA/RAM-limit research is deferred. Live Broker handoff/media acceptance is still gated on confirmation that Drakula's Malkah API task is finished.
## CUDA host-pinning research and Broker verification — 2026-12-08

- All 15 Broker offline smoke targets passed at `builds/Broker/tests/offline-smokes-20261208-044514-783-80c050`. They used synthetic fixtures and loopback-only traffic; no Maya request or media model ran.
- Built isolated x64 Broker candidate `builds/Broker/candidate-20261208-044815-342-d6ee40/MayaBroker.exe` (1,184,768 bytes; SHA-256 `B6693921F0C18D30CC75967AA338645B4EB80D1F0F06A9F6155D364E51102F5E`). PE checks passed; production was not replaced or started.
- Local Maya source confirms `MAYA_DS4_WARM_CAP_GB=48` is a host expert-copy budget under the selected `--mmap-experts off` profile, not a 48 GB CUDA allocation. A separate CUDA host-registration step is attempted for copied experts; the reviewed code rolls back partial registration and falls back to driver staging when registration fails. That failure alone does not explain the reported 72 GB crash.
- Windows CUDA host-pinning ceilings are a plausible constraint: see [NVIDIA Developer Forums](https://forums.developer.nvidia.com/t/change-limit-of-50-for-cudahostalloc-pinned-memory-on-windows-10-11/228235) and the similar Windows memory/pinning report in [Project Maya issue #147](https://github.com/mw00/project-maya/issues/147). [Strata PR #4860](https://www.stratat.com/de/pulls/4860) describes a prototype around WDDM limits, not a proven fix for this Maya build.
- The exact 72 GB crash is still unverified without its log/error and commit/pagefile snapshot. Keep the profile at 48 GB; no CUDA, Windows, model, or Maya setting was changed. Live Maya/Broker acceptance remains gated on Daniel confirming Drakula's Malkah API task is finished.
## Native Manager and media preflight checkpoint — 2026-12-08

- All five native Win-Manager regression groups passed at `builds/native-regressions/run-20261208-045458-097-0bf86e`.
- Built isolated Maya Win-Manager v0.0.5 x64 candidate at `builds/WinManager/.build-20261208-065559-236-6e20a7`. PE checks passed for Manager and Worker; neither imports a browser runtime. SHA-256: Manager `1EB9E32FEE70A5DB2BC9BBFA8075A6439F8457ABDBF02ACE5A529E68C39B26AC`; Worker `7B523F13DDA5A795CA557A6369DBB7435BDFA66468B3AB449B247E98E2ADE1CA`. Production files were not replaced or launched.
- The media build preflight passed with Git, CMake, CUDA 12.8 nvcc, Visual Studio x64 tools, NVIDIA CUDA SM 89, and 450 GiB free on C:. The existing pinned stable-diffusion.cpp x64 server hash matches its build manifest; the server process is not running. No media inference was run.
- Maya remains running (MayaNative PID 12812, maya-ds4 PID 27580, port 8082 listener PID 380). No Maya API, Broker lifecycle, model, or media request was made. Live handoff/restoration/media acceptance remains gated on confirmation that Drakula's Malkah API task is finished.
## 2026-12-08 — Maya v1.2.7 recovery and Win-Manager channel updates

### Maya engine update

- [x] Verified the official Project Maya v1.2.7 release. It fixes a Windows NVIDIA compile failure introduced in v1.2.6; the release says the same answers/speed are retained and no model must be downloaded again. See https://github.com/mw00/project-maya/releases/tag/v1.2.7.
- [x] Read-only verification confirms both the Maya source checkout and live API report v1.2.7, with the original Abliterated profile, vision enabled, 272K context, and model weights still present. No model re-download was needed.
- [x] Followed the maintainer's manual Git route with `git pull --ff-only https://github.com/mw00/project-maya.git main`; it returned `Already up to date`. Local `HEAD`, upstream `main`, and the peeled v1.2.7 tag all resolve to `b416f306a0f9167db85a8420e43949cfa6317080`. No Maya source edits were overwritten.
- [x] Post-pull `/health` confirms v1.2.7, the Abliterated DeepSeek profile loaded, vision enabled, 272K context, and `unloaded=false`. The pre-pull idle check reported `busy=false`, `queued=0`. The selected profile stores `MAYA_DS4_SLOT_KEEP=1`, `MAYA_DS4_WARM_CAP_GB=48`, and `DS4_LAYER_CACHE_MB=256`; both standard and Abliterated model directories remain present.
- No `START-MAYA.bat` launch or Maya restart was needed: the manual pull found no source delta, and the live runtime already reported v1.2.7. This avoided creating a second server or interrupting the API. A later `/status` check detected a new active request (`busy=true`, `queued=0`); no Maya lifecycle or model/config action was taken. A future manual update that does change source must be rebuilt and started through Win-Manager. Broker/model/media acceptance remains separately gated until Daniel confirms Drakula's Malkah work is finished.

### Win-Manager identity, channels and self-update

- [x] Add the Win-Manager version/channel to the title and the About and Updates card, with a link to the current Main release page and a separate magenta availability badge.
- [x] Add a persistent Main / Beta / Dev selector, automatic startup/channel-change checks, one explicit update action, and channel-specific release lookup. Beta/Dev select the highest valid semantic version in that channel rather than assuming GitHub's publication order is version order.
- [x] Stage only the x64 installer asset; validate the release channel, asset URL/name, expected size and GitHub SHA-256 digest before opening it. Project checkouts and candidate builds cannot self-replace.
- [x] The packaged Inno installer updates Win-Manager only, uses the current Maya root, and reopens the Manager non-elevated. It does not issue a Maya or Broker stop/restart command. Program Files writes still use Windows' normal UAC flow.
- [x] Built and launched one isolated v0.0.5-dev candidate from Explorer. Candidate: `builds/WinManager/.build-20261208-110731-027-16674d` (Manager SHA-256 `91C7D82F8074485E3AF4FB9D8E48B0B66E53C2C900ECA1BB7EC71FB9A3255AF8`; Worker SHA-256 `9C53AE04776B80D5359CF2AB5EFAABDB9A7833C8E83ED26BD922975CC9E69F5D`). Native build passed x64 and no-browser-runtime PE checks. Visual inspection confirms title `Strata Engine | Maya 1.2.7 | Win-Manager 0.0.5-dev | Vision ON | 272K Context`, About version/channel, and Main release link.
- [x] Read-only release checks resolve Main `v0.0.4`, Beta `v0.0.5-beta`, and Dev `v0.0.5-dev`; Dev is current. The source/candidate correctly refuses in-place self-update for Main/Beta. The current Dev release is up to date, so a live magenta update badge was not exercised.
- [ ] Do not publish or install a released build before Daniel approves the dev/beta release. Validate installer download/hash and the end-to-end close/install/relaunch path from an installed release; this remains pending because the open candidate is a source build.
- [ ] Keep all staging, rollback and update metadata under the Maya install root. Reject malformed manifests, unexpected URLs, hash mismatches, unsupported architectures, and interrupted swaps; leave the old executable intact on failure.
- [ ] Keep signing policy unchanged while the trusted-signing path is unresolved. Dev/Beta channel work may proceed under their existing rules; publishing a stable Main release remains gated by Daniel's release/signing decision.

### Acceptance checks for the next build

- [x] Read-only channel checks resolved the expected Main/Beta/Dev releases and asset metadata without mixing channels; downloadable installers were not staged.
- [ ] Verify no-update and each channel's selected release; use an approved disposable release or controlled fixture to check download/hash failure paths before a public package update.
- [x] Visually verify title/About versions, selected channel, Main release link, and exactly one Manager window; the open candidate is non-elevated and Maya remained running. The update dot was hidden because Dev is current.
- [ ] Verify the visible magenta badge and installed-release relaunch through a controlled available update. Preserve active Maya requests during all Manager-only checks.

## Broker completion, DeepSeek Harness Chat, and version lanes — 2026-12-08

### Order and runtime boundaries

- [x] Finished the Broker offline validation and isolated x64 build first: all 17 synthetic offline smoke targets passed at `builds/Broker/tests/continuation-20261208T114615Z-6a765610/offline-smokes-20261208-114615-474-dd773b`; the isolated x64 candidate passed PE checks at `builds/Broker/verification-20261208T114731Z-8547822e/candidate-20261208-114731-580-15ce67/MayaBroker.exe` (1,186,816 bytes; SHA-256 `E33C54A36755354721E2A018F9063108DAF830C252A6380EB90064F42D99E0CB`). Maya/Broker lifecycle, model, and live media acceptance remains gated until Daniel confirms Drakula's active Malkah API task is finished.
- [ ] Keep Maya 1.2.7 updates on the maintainer's manual route. Do not have the Manager claim that this release can be safely applied by its automatic Maya updater; explain the manual step when it is relevant.
- [ ] Integrate DeepSeek Harness as the primary Chat runtime after Broker acceptance. Keep the existing Direct Maya Chat route available as an explicit fallback and do not change Maya startup or the live engine.
- [ ] Keep Win-Manager's Chat interface native C++ with no WebView. Treat the Harness as an agent runtime controlled by the native UI, not as a page embedded inside the Manager.

### Upstream Harness facts and integration direction

- [x] Reviewed the official [DeepSeek Harness repository](https://github.com/deepseek-ai/deepseek-harness): it is a plugin-based agent runtime in developer preview, not a C++ library. The latest listed CLI release is `v0.2.3-alpha.4` (2026-12-05), a prerelease; `v0.2.3-alpha.2` raised the Node 26 minimum to `26.13.1`. The system Node `26.2.0` is too old for this release line.
- [x] Reviewed the official [SDK wire protocol](https://github.com/deepseek-ai/deepseek-harness/blob/master/packages/sdk/protocol/README.md): it is newline-delimited JSON-RPC with durable session events/status and client-handled one-shot approval requests. `session/prompt` acknowledges queueing, while `session/wait` observes completion. The SDK event stream does not expose the transient per-token assistant chunks required by the existing live-chat requirement, and it has no per-session cancel/close call; `shutdown` closes the entire Harness runtime.
- [x] Verified the live-stream route in the official Harness Web Host architecture and Gateway documentation: the authenticated `/api/remote.mux` WebSocket carries streamed Remote operations, while session-follow publishes transient assistant chunks. The protocol is documented but versioned; pin the exact runtime and test capabilities before use. Do not fall back silently to delayed, end-of-step output.
- [x] Compared Harness's official ACP stdio server as a simpler native-process option. It supports persistent sessions, model/reasoning selection, MCP, images on capable routes, cancellation, and one-shot permission prompts, but intentionally exposes committed semantic updates rather than provider token deltas. Keep it as a future alternative only if the live-stream requirement changes; use the Web Host MUX for this Chat implementation.
- [ ] Implement the native C++ loopback client for the pinned Harness Web Host, including its launch-token-to-session-cookie handshake, session prompt/follow, live assistant text/reasoning/tool events, one-shot approval responses, cancellation and graceful shutdown of only the Manager-owned Harness process. Keep tokens and cookies in memory, bind the host to loopback, and reject unknown protocol versions or missing capabilities with a clear setup error.
- [x] Reviewed the official [model-provider guide](https://github.com/deepseek-ai/deepseek-harness/blob/master/docs/user/guide/providers.md): custom providers can target an OpenAI-compatible local server, so the intended local model route is Maya's loopback API and the model ID exposed by Maya, not a second model download.
- [x] Reviewed the official [safety notice](https://github.com/deepseek-ai/deepseek-harness/blob/master/SAFETY.md): Harness can execute generated commands, access files and network resources, and load plugins; the project warns it is experimental and unaudited.
- [x] Checked current upstream runtime availability: GitHub's newest Harness release is v0.2.3-alpha.4; the newest PyPI Windows x64 native runtime wheel found is v0.2.3a3 (89.3 MB), so the tags are not an exact match. PyPI lists SHA-256 `34808da45bcb777d6b2110ece225d074f0a0d8312a89e5740306ae4a2cfa9991` and reports no provenance attestation. The wheel archive was downloaded under ignored `builds/dependencies/`, its digest matches PyPI, and inspection confirmed the Windows x64 runtime executable, `-rg.exe`, MIT license, and third-party notices. The embedded runtime was extracted for read-only inspection (SHA-256 `631E23C0A8C37095456192DBFDFCCC0C0F73E7DB551F37B145BD82720737D755`); Authenticode reports `NotSigned`. It was not launched. This artifact remains a candidate, not an approved bundled dependency.
- [x] Read-only host inspection found no `dsh` command and no Harness process. Maya PID 27152 and the one existing Manager candidate PID 22392 remain untouched; no Maya or Manager lifecycle action was taken.
- [ ] Before distributing a Harness runtime, confirm the matching upstream tag/version, license, exact Windows wheel digest, and signed/provenance evidence where available. Pin the verified artifact and extract only the required native runtime files; do not use `npx` against an unpinned latest package or require a system Python/Node runtime after installation.
- [ ] Keep Harness binaries, profiles, sessions, and plugin state under the Maya Win-Manager install's writable data directory. Store credentials with Windows Credential Manager and never pass plaintext secrets on the command line or persist them in repo files.
- [ ] Restrict the initial Harness workspace to a user-selected directory. Tool execution and file modification must use explicit native approval; do not enable unrestricted shell, filesystem, network, or third-party plugin access by default.

### Native Chat and Chat Defaults

- [ ] Make DeepSeek Harness the primary Chat runtime, configured through Chat Defaults to use Maya's selected local model and loopback endpoint. Keep direct Maya Chat as an explicit fallback; show the selected runtime, model/provider, endpoint, reasoning setting, and save the choice per profile without changing Maya's engine configuration.
- [ ] Configure Harness to use Maya's OpenAI-compatible loopback endpoint and the selected local model by default. Keep the Chat choice agent-capable (Harness sessions, tools and MCP), not just an alternate plain completion request. Validate actual model IDs and compatible request fields rather than assuming DeepSeek Cloud defaults work with Maya.
- [ ] Add Harness settings for runtime choice, session/workspace, reasoning effort, tool approval, MCP access, and web-search provider. Keep web search explicitly optional and show its credential/network readiness; Maya's local model does not inherit DeepSeek cloud search automatically.
- [ ] Stream assistant text, reasoning, tool-call progress, tool results, approval prompts, and errors into the existing native Chat transcript from the live follow channel. Preserve session history, image attachments, Hide thoughts behavior, and the direct Maya fallback. Stop must cancel the session when the pinned Web API supports it, close only Manager-owned follow streams, and stop only the Manager-owned Harness process; it must not stop or restart Maya.
- [x] Reduced the native Chat input's default height from 42px to Maya's 36px reference, kept its line-driven growth cap, and tightened the toolbar row to 32px with a 6px gap. Visual comparison against Maya at `http://127.0.0.1:8082/` remains pending; the controls stay native C++ with no WebView.
- [ ] Keep Whisper as a later optional feature; it is not part of the 0.0.6-dev acceptance scope.

### Release lanes and repository layout

- [ ] Adopt the requested version mapping: `0.0.0` is the untagged baseline; Dev starts at `0.0.1-dev` and uses the `0.0.N` line (current `VERSION=0.0.5`, `CHANNEL=dev`; next target `0.0.6-dev`); Beta starts at `0.1.0-beta` and advances on the `0.N.0` line; stable Main starts at `1.0.0` and follows SemVer. Keep existing release history intact.
- [ ] Keep `VERSION` as the numeric core and `CHANNEL` as `dev`, `beta`, or `main`; use the channel suffix in the displayed version and prerelease tag (`v0.0.6-dev`, `v0.1.0-beta`), with stable Main tagged `v1.0.0`. Preserve numeric Windows file-version metadata.
- [ ] Keep development on `dev`, candidate releases on `beta`, and stable releases on `main`. Keep one source tree per branch, put generated builds only under ignored `builds/`, and do not add version-named source directories or generated builds to `main`.
- [ ] After Broker and Harness implementation pass their acceptance checks, bump the dev core to `0.0.6`, update the About/version links and add a complete `0.0.6-dev` CHANGELOG entry. Do not publish or merge to Beta/Main before Daniel approves the candidate.
- [ ] Update build, installer, release-check, and self-update validation to enforce the new numeric-core/channel mapping and to reject a package whose branch, channel, tag, or binary metadata disagree.

## Native composer compact pass — 2026-12-08

- [x] Matched the Maya web composer's 36px input minimum in native Chat, retained multiline growth, and reduced the action row to 32px with a 6px gap. Updated the existing layout assertions.
- [x] All five native regression fixtures passed at `builds/native-regressions/run-20261208-141317-119-e9a3db`.
- [x] Candidate-only build passed x64 and no-browser-runtime PE checks at `builds/WinManager/.build-20261208-161457-380-1b7181`. Production executables were not replaced or launched.
- [x] Read-only process check found Maya PID 27152 and the open Manager PID 22392 still present; neither was stopped or restarted. No Harness or Broker was started and no Maya API call was made.
- [ ] Visual inspection of the compact composer remains pending; the currently open Manager is still the earlier executable. Broker and Harness acceptance remain required before advancing to `0.0.6-dev` or writing that release's changelog entry.

### Acceptance gates

- [ ] Offline loopback fixtures prove the native Manager starts/stops the owned Harness runtime, negotiates the pinned Web API protocol, streams live assistant chunks, preserves/resumes a session, routes a mock completion through a mock Maya endpoint, and handles cancellation plus one-shot tool approval without contacting Maya or external services.
- [ ] Verify direct Maya Chat still works when Harness is unavailable or disabled, and Harness mode fails with a specific setup/provider message rather than silently falling back to a different model.
- [ ] Verify tool calls cannot escape the selected workspace or bypass approval; verify web search remains unavailable unless a provider is configured and enabled.
- [ ] Build isolated x64 Manager, Worker, and Broker candidates; check package contents, version/channel metadata, and the 0.0.6-dev changelog. Keep all generated output under `builds/` and leave production binaries untouched until acceptance.
- [ ] Visually verify the native composer, Chat defaults, streamed reasoning, tool cards, and media attachments. Live Maya/model/media checks remain gated on Daniel's confirmation that Drakula's Malkah API task is finished.

## Harness Remote MUX groundwork — 2026-12-08

- [x] Added a native C++ Remote MUX frame builder/parser for the pinned Harness envelope. It constructs `open` and `cancel` messages, validates `item`/`error`/`end` frames against the exact outer schema, and preserves inner assistant-stream payloads for text and reasoning.
- [x] Added synthetic coverage for open/follow shape, text and reasoning delta preservation, permission error frames, stream completion, and malformed JSON/schema rejection. All five Win-Manager native regression fixtures passed at `builds/native-regressions/run-20261208-143237-499-3e55b3`.
- [ ] This is protocol groundwork only. Harness installation/startup, token-to-cookie exchange, WebSocket lifecycle, session create/resume/prompt, UI event rendering, and approvals are not implemented or accepted yet. A native Chat Defaults settings scaffold is now present; it does not activate Harness until those runtime pieces are complete.
- [ ] No production binary was replaced or launched. No Maya API request, Harness process, Broker runtime, or media test was run; Maya and the existing Manager remained running.

## Harness Chat Defaults settings scaffold — 2026-12-08

- [x] Added normalized, persisted Chat Defaults for Direct Maya vs DeepSeek Harness, Maya model reasoning override, user-selected workspace, ask/deny tool policy, MCP permission, and opt-in web search. Defaults remain Direct Maya, model-defined reasoning, empty workspace, ask-before-tool, MCP off, and web search off.
- [x] Added native C++ Chat Defaults controls for those values and a folder picker. Workspace input is saved only after confirming it is an absolute existing directory and canonicalizing it. The selected Maya model is shown as the intended local route.
- [x] Harness selection currently fails closed with a specific status because the sidecar, Maya provider configuration and live MUX client are not installed yet; Chat does not silently send through Direct Maya.
- [x] All five offline native regression groups passed after correcting the NUL-path fixture at `builds/native-regressions/harness-settings-20261208-151946-626/run-20261208-151946-812-d0ac88`.
- [x] Candidate-only x64 build and PE checks passed at `builds/WinManager/harness-chat-defaults-20261208-152133-079/.build-20261208-172133-331-c5c86d`. Manager SHA-256: `5AB9299C402586CCDC8087A2576D5E825FEC7E8BD088D85DB7775EE41E3669A8`; Worker SHA-256: `B9FAB45E8E54A3D39F79E64A5A64576966C8E108C5FC42A6DC36EB81613D3349`. Neither binary was installed or launched.
- [x] Read-only process check found the existing Manager PID `22392` still open and port `8082` still listening on `0.0.0.0` under PID `30156`; no Maya request, restart, or stop occurred.
- [ ] These controls are configuration scaffolding, not Harness acceptance: settings for reasoning, tool approval, MCP and web search are not yet applied to a running Harness session. The next implementation step is the pinned sidecar/provider setup and authenticated loopback MUX transport.
- [ ] No production executable was replaced or launched; no Maya request or lifecycle action, Harness startup, Broker runtime, model/media request, or CUDA change occurred. Keep the existing Maya and Manager instances untouched.
- [ ] Keep `VERSION=0.0.5` and `CHANNEL=dev`; the user-requested `0.0.6-dev` bump and changelog entry remain gated on Broker and Harness acceptance.

## Harness integration contract and release lanes — 2026-12-08

- [x] Confirmed the pinned upstream baseline is DeepSeek Harness `dsh-v0.2.3-alpha.4`. Native Chat will use the official Web Host's authenticated Remote MUX because it exposes `session/follow` assistant text and reasoning chunks; the official SDK stdio profile is a viable native transport for agent tools, but its documented wire surface does not provide the live chunk stream required by this Chat UI.
- [x] Confirmed the Web Host flow: launch `dsh --profile web --no-open` on loopback, capture its tokenized URL, exchange the launch token for the process cookie, then keep the cookie only in memory for `/api/remote.mux`. User/model content and web search remain local/configurable; MCP and web search stay opt-in with tool approval.
- [x] Added native Remote MUX request builders and response validators for `session/create`, `session/prompt` and `session/cancel`, preserving text/image content, queue/steer mode, timezone and request identity. Added offline synthetic fixtures and wired them into the native regression runner.
- [x] Local read-only preflight found no `dsh` command on PATH. The installed Node command reports `26.2.0`, below the pinned upstream minimum `26.13.1` for Node 26, so the Harness sidecar must use an app-contained compatible runtime; do not install or change a machine-wide Node version.
- [ ] Remaining Harness implementation: app-contained Node/DSH installation and integrity checks; managed hidden process lifecycle; token-to-cookie exchange; WinHTTP WebSocket MUX with reconnect/cancel; model provider config targeting Maya's selected local model; durable per-chat DSH session mapping; approvals, MCP/web tools, reasoning/chunk rendering and attachment round-trip.
- [ ] Keep all DSH runtime, profile, logs and sessions under the chosen Maya installation tree. Do not copy secrets into command lines, repo files, DSH config, or logs. Do not use the DSH browser UI inside Win-Manager.
- [ ] Maya `1.2.7` is an explicit manual-update release per Daniel's direction. Do not use the automated Win-Manager updater for `1.2.7`; wait for the safe manual path and Drakula idle confirmation before any Maya lifecycle work.
- [ ] Version lanes from Daniel: baseline `0.0.0`; dev versions `0.0.x` (next planned accepted build `0.0.6-dev`); beta versions `0.x.0` on `beta` (first beta `0.1.0`); stable releases on `main` starting at `1.0.0` and following SemVer. Keep current `VERSION=0.0.5`, `CHANNEL=dev`; do not bump or publish until Broker and Harness gates are accepted.
- [ ] Acceptance gates remain offline protocol/build checks first, then authenticated local Harness+Maya smoke tests only after Daniel confirms Drakula's active Malkah API task is finished. Do not stop, restart, upgrade or send model/media requests to Maya before then.

## Harness loopback authentication transport — 2026-12-08

- [x] Added a native WinHTTP Remote MUX transport with strict launch-URL parsing limited to `http://127.0.0.1:<port>/?token=...`, cookie-header validation, redirects disabled during token exchange, and a cookie-authenticated WebSocket upgrade to `/api/remote.mux`. The launch token and cookie remain in memory; transport errors do not include either secret.
- [x] Added text WebSocket send/receive with a 32 MiB message cap and offline fixtures for loopback-only URL parsing, cookie parsing, query/header injection rejection, and invalid hosts. The fixture compiles against the Windows SDK and uses the existing WinHTTP link dependency.
- [ ] This transport is not yet attached to the Manager's Chat worker and has not connected to a live Harness instance. Harness installation, process ownership/readiness, session restoration, model provider wiring and approval routing remain unimplemented.
- [ ] Offline tests do not establish end-to-end authentication compatibility with the pinned Harness process. Verify the token exchange and WebSocket handshake only against an isolated synthetic loopback server first, then against a contained Harness runtime without Maya, before integrating live Maya routing.

## Native Chat Harness state groundwork — 2026-12-08

- [x] Each chat now persists its runtime and optional Harness session ID. Older chat metadata safely defaults to Direct Maya.
- [x] New chats inherit the Chat Defaults runtime; changing the default does not silently reroute existing conversations. A selected Harness conversation fails visibly until the sidecar and bridge are ready.
- [x] All seven native regression groups passed at `builds/native-regressions/run-20261208-160559-859-fdca01`; an isolated v0.0.5 x64 Manager/Worker candidate built at `builds/WinManager/.build-20261208-180733-601-f3f65b`. PE checks passed; production binaries were not replaced or launched.
- [ ] Chat is not yet converted: hidden Harness sidecar install/start/readiness, dynamic Maya model provider setup, session creation/follow/prompt, streaming text/reasoning, cancellation, tool approvals, MCP/web search, and integration into the Manager transcript remain open.
- Maya was not contacted or restarted. Live Maya/model/media checks remain gated on Daniel confirming Drakula's Malkah task is finished.

## Release-lane enforcement — 2026-12-08

- [x] Added one PowerShell policy shared by native builds, the local release packager, and GitHub Actions. Branches, `CHANNEL`, numeric `VERSION`, and release tags must agree: `dev` uses `0.0.x` and `v0.0.x-dev`; `beta` uses `0.x.0` and `v0.x.0-beta`; `main` uses `x.0.0` and `vX.0.0`. `0.0.0` is reserved for the baseline, not a package/release.
- [x] Added policy fixtures: six valid lane cases and nine invalid combinations passed. The current `VERSION=0.0.5`, `CHANNEL=dev`, branch `dev` remains unchanged.
- [x] Rebuilt the isolated x64 Manager/Worker candidate with the guard active at `builds/WinManager/.build-20261208-181511-627-b032cc`; PE checks passed. Production binaries were not replaced or launched.
- [ ] Do not advance to `0.0.6-dev`, add its release changelog entry, or publish until Broker and Harness acceptance are complete.

## Harness protocol clarification — 2026-12-08

- Rechecked the pinned `dsh-v0.2.3-alpha.4` contracts. ACP exposes persistent sessions, model/reasoning selection, session updates and one-shot approvals, but its automation surface intentionally omits raw provider deltas. It is not a silent fallback for the live-streaming Chat path.
- Keep the pinned Web Host Remote MUX for progressive assistant text and reasoning. The official Web profile supports `--no-open`, loopback binding and token/cookie authentication; it documents the same tool access and safety defaults as other Harness surfaces. Win-Manager must still validate the exact preset, workspace boundary and approval behavior in an isolated offline host before enabling tools.
- Tool/MCP/web-search execution stays disabled or fail-closed until native handling covers the Host `$events` approval round-trip. Correlate by the exact Harness session and call identity, support allow-once/reject, time out or cancel unanswered prompts, and reject malformed, stale, duplicate or unowned approvals. Never infer tool details that the approval wire does not provide.
- Sources: [pinned ACP contract](https://github.com/DeepSeek-ai/deepseek-harness/blob/dsh-v0.2.3-alpha.4/packages/acp/acp/README.md), [pinned Web Host contract](https://github.com/DeepSeek-ai/deepseek-harness/blob/dsh-v0.2.3-alpha.4/packages/bundle/web-app/README.md), [Remote MUX protocol](https://github.com/DeepSeek-ai/deepseek-harness/blob/dsh-v0.2.3-alpha.4/packages/api/gateway/src/stream-protocol.ts).

## Harness approval payload correction — 2026-12-08

- [x] Rechecked the pinned `dsh-v0.2.3-alpha.4` approval contract. `approval/request` returns the string union `allowed-once | rejected | cancelled | unavailable`; it is not an object containing an `outcome` field.
- [x] Corrected the synthetic one-shot approval, rejection, cancellation, and fail-closed result fixtures to use the exact string value wrapped by the Remote MUX `result` envelope.
- [ ] Native approval UI, session/call ownership checks, timeout handling, and end-to-end approval delivery remain unimplemented; keep tool execution disabled or fail-closed until that work is complete.
- Sources: [pinned approval contract](https://github.com/deepseek-ai/deepseek-harness/blob/dsh-v0.2.3-alpha.4/docs/subsystems/approval.md), [approval outcome types](https://github.com/deepseek-ai/deepseek-harness/blob/dsh-v0.2.3-alpha.4/packages/interaction/user-approval/src/types.ts), [Remote MUX event result contract](https://github.com/deepseek-ai/deepseek-harness/blob/dsh-v0.2.3-alpha.4/packages/api/gateway/src/stream-protocol.ts).

## Harness model binding groundwork — 2026-12-08

- [x] Added native Remote MUX request/acknowledgment helpers that select the Maya profile's current model and reasoning level for a Harness session, then reject a Harness response that selects a different provider, model, or requested reasoning level.
- [x] Added a YAML provider-patch builder for a local `127.0.0.1:<Maya port>/v1` endpoint. It safely quotes the model ID, declares the selected image/reasoning capabilities, and refers to a process environment variable for credentials rather than embedding a secret.
- [x] Added regression fixtures for model selection, selection acknowledgment, default reasoning, provider endpoint/capabilities, scalar escaping, and invalid/NUL values. The native regression runner passed at `builds/native-regressions/harness-model-binding/run-20261208-175122-457-ed4fa2`.
- [ ] This is protocol groundwork, not a working Harness Chat route. `SendChat` still fails closed for Harness chats; the Harness runtime is not installed or started, the provider patch is not applied to a live profile, and no prompt was sent to Maya.
- [ ] Next implement the verified, pinned Windows Harness/Node package and Manager-owned hidden lifecycle under the Maya install's writable user-data directory; no system-wide Python or Node dependency. Validate package version, license, origin and integrity before bundling.
- [ ] Wire the native chat send path to create/resume a Harness session, apply the current Maya model/reasoning, verify the selection acknowledgment, send the prompt, follow live text/thinking/tool events, persist Harness session IDs, and route cancellation and errors into the current native transcript.
- [ ] Keep tools, MCP and web search disabled or fail-closed until native approval ownership, allow-once/reject, timeout/cancel and workspace boundaries pass isolated mock-host checks. Keep Whisper deferred.
- [ ] Do not start Harness against Maya, make Maya API requests, or perform model/media acceptance until Daniel confirms Drakula's Malkah API task is finished. Maya and the existing Manager were only inspected read-only during this checkpoint.
- [ ] Keep `VERSION=0.0.5`, `CHANNEL=dev` and the current branch unchanged until Broker and Harness acceptance pass; then add the `0.0.6-dev` changelog entry under the release-lane policy.

## Maya provider compatibility verified — 2026-12-08

- [x] Checked the pinned `dsh-v0.2.3-alpha.4` provider schema and guide. The local Maya provider now explicitly keeps the `system` message role, uses `max_tokens`, and interprets DeepSeek reasoning through `thinkingFormat: deepseek`; it still advertises the selected model's image and reasoning capabilities.
- [x] The focused native fixture passed with exit code 0, and the complete native regression runner reported all eight groups passed at `builds/native-regressions/harness-model-compat/run-20261208-180552-995-4e8bb6`.
- [ ] This provider patch remains uninstalled and unconnected to Maya. No API request, Harness process, model test, or runtime lifecycle operation occurred.
- Sources: [pinned Harness provider guide](https://github.com/deepseek-ai/deepseek-harness/blob/dsh-v0.2.3-alpha.4/docs/user/guide/providers.md), [pinned provider schema](https://github.com/deepseek-ai/deepseek-harness/blob/dsh-v0.2.3-alpha.4/packages/llm/llm-pi-ai/src/config.ts), [pinned model compatibility schema](https://github.com/deepseek-ai/deepseek-harness/blob/dsh-v0.2.3-alpha.4/packages/llm/llm-pi-ai/src/catalog.ts).

## Harness Windows runtime artifact check — 2026-12-08

- [x] Verified npm metadata for `@deepseek-ai/dsh@0.2.3-alpha.4`: MIT license, CLI entry `lib/bin.js`, Node `^24.22.3 || >=26.13.1`, and SRI `sha512-3kGUvztI16kWRm0ThLscWnwH5fPRJeN2I0Ajue+hiTBZPNttctUuW64nP3NpHPELADD8OZG86e6qiyBvKkoIlA==`. Downloaded the 2.6 MB package tarball to ignored `builds/dependencies/harness-cli-alpha4-inspection-20261208/`, verified the SHA-512, and inspected the archive listing and manifest without extracting or running it.
- [x] Rechecked the official Windows runtime wheel: PyPI currently publishes `deepseek-harness-runtime-bin` only through `0.2.3a3`, while the CLI is `0.2.3-alpha.4`; do not combine those versions. PyPI lists no provenance for the wheel.
- [x] Confirmed official Node.js `26.14.0` is an LTS x64 Windows build satisfying the alpha.4 CLI engine range.
- [ ] Package a matching alpha.4 runtime without Python: use the verified npm CLI dependency tree with a pinned Node runtime, or wait for a matching upstream self-contained Windows runtime. Keep runtime files under Maya Win-Manager and run no installer/scripts during static review.
- [ ] Integrate the Manager-owned hidden Harness lifecycle and native Chat session path; keep Maya as the selected local model provider, preserve the current chat's Harness session ID, and keep tools behind explicit approval. Do not connect it to Maya or perform model/media tests until Daniel confirms Drakula's Malkah task is finished.
- Sources: [Harness v0.2.3-alpha.4 release](https://github.com/deepseek-ai/deepseek-harness/releases/tag/dsh-v0.2.3-alpha.4), [CLI package documentation](https://github.com/deepseek-ai/deepseek-harness/blob/dsh-v0.2.3-alpha.4/apps/cli/README.md), [PyPI runtime package](https://pypi.org/project/deepseek-harness-runtime-bin/), [Node.js 26.14.0 archive](https://nodejs.org/en/download/archive/v26.14.0).
- [x] Tightened native Remote MUX assistant-chunk validation to the pinned stream union: text/reasoning deltas, tool-call deltas, block boundaries, usage, and finish frames now require their expected fields; malformed or unknown chunk types fail closed.
- [x] All eight offline native regression groups passed at `builds/native-regressions/harness-stream-chunks-20261208/run-20261208-184218-426-e7c1e7`.
- [ ] Native `SendChat()` still blocks Harness mode. The Manager-owned Harness launch, session/follow integration, live UI event routing, and approval UI remain incomplete; no Harness process or Maya API request was made.

## Harness loopback launch contract verified — 2026-12-08

- [x] The pinned alpha.4 CLI supports the Web profile with `--no-open`, a specific `--host`, and `--port`; it prints a tokenized startup URL after the Web host is ready. `--no-open` avoids browser launches, `--host 127.0.0.1` keeps the listener local, and `--port 0` requests an OS-assigned free port. The native Manager can consume the URL from a hidden sidecar's captured output and exchange the one-use launch token for the authenticated Remote MUX cookie using the existing WinHTTP adapter.
- [ ] Implement a Manager-owned hidden sidecar using the exact pinned CLI and isolated `DSH_HOME` under Maya user data. Keep the token in memory only, apply a local Maya provider patch and selected model/reasoning, and attach process cleanup to Manager ownership. Do not start it during build/fixture checks.
- [ ] Connect session creation/model selection/prompt/follow to `SendChat()` and native stream updates. Keep approval/MCP/web tools disabled until the native approval/event bridge passes isolated mock-host checks; never make a live Maya API request until Daniel confirms Drakula's Malkah task is finished.
- Sources: [pinned Harness Web bundle startup and listener behavior](https://github.com/deepseek-ai/deepseek-harness/blob/dsh-v0.2.3-alpha.4/packages/bundle/web-app/README.md), [pinned CLI profile contract](https://github.com/deepseek-ai/deepseek-harness/blob/dsh-v0.2.3-alpha.4/apps/cli/README.md), [native Harness transport](src/native/harness_transport.h).

## Harness Windows runtime install probe — 2026-12-08

- [x] Staged Node.js `26.14.0` x64 under ignored `builds/dependencies/`; its archive SHA-256 matched the official `SHASUMS256.txt` (`3a86e25cddbf8d669289f91130c59ba6b0d4a0f4726a5a1d85f26ea50806920c`). The locally staged CLI reports `0.2.3-alpha.4`.
- [x] Installed the exact npm CLI and dependency tree with `--ignore-scripts`, a staging-local npm cache, and no global Node/npm changes. The resulting `node_modules` tree is 657,383,166 bytes across 652 packages.
- [x] The full npm tree carries a 189.8 MiB Windows LibreOffice runtime and also includes `node-pty` (25.6 MiB) and `sherpa-onnx-win-x64` (22.4 MiB). This is an installation-size concern for the Windows package; preserve the complete tree in `builds/` while checking an upstream-supported slim profile before designing the shipped runtime. Do not remove packages from this staged tree.
- [ ] A hidden `dsh web --no-open --host 127.0.0.1` host-start probe was rejected before process creation by the execution policy. No Harness host or Maya API request ran. Runtime startup and authenticated MUX verification remain pending; continue with offline protocol/host fixtures and do not bypass the execution-policy block.
- [ ] Package the matching alpha.4 runtime and implement Manager-owned startup, secure Maya provider configuration, session/model/prompt/follow routing, streaming UI updates, cancellation, tool approvals, MCP, and opt-in web search. Keep Maya's live engine and API untouched until Daniel confirms Drakula's active Malkah task is finished.
- Sources: [Node.js 26.14.0 archive and signed checksums](https://nodejs.org/en/download/archive/v26.14.0), [Harness alpha.4 CLI](https://github.com/deepseek-ai/deepseek-harness/blob/dsh-v0.2.3-alpha.4/apps/cli/README.md), [Harness Web bundle](https://github.com/deepseek-ai/deepseek-harness/blob/dsh-v0.2.3-alpha.4/packages/bundle/web-app/README.md).

## Harness Chat Windows runtime safety check — 2026-12-08

- [x] Verified the pinned CLI's exact web-host flags offline: `--profile web --no-open --host 127.0.0.1 --port 0`; `--port 0` asks Windows for a free port, and the startup URL carries a one-use token for the existing native MUX handshake.
- [x] Confirmed the DSH CLI otherwise defaults `DSH_HOME` to `%USERPROFILE%\\.dsh`. A help-only probe initially hit a denied write outside Maya; it created no directory and started no host. A second probe used a unique `builds/`-contained `DSH_HOME` and exited after printing web-host help. All future Manager-owned runs must explicitly set the DSH home to Maya's data area before launching the CLI.
- [x] Read the pinned web profile's default policy: `workspace-write` plus ask-before-tool-approval, with the web-search plugin disabled by default; the Windows Bash sandbox is disabled. Preserve ask-before-approval, scope the working directory to the chosen workspace, and keep tools/web search disabled until native approval routing and Windows execution boundaries are verified.
- [ ] Chat Defaults must show which Maya profile/model is bound to Harness, apply the selected model and reasoning per Harness session, and clearly distinguish runtime readiness from Maya engine readiness. Harness must not mutate Maya's model configuration or issue a second local model request outside the selected session.
- [ ] Do not claim Harness Chat acceptance from offline parser/build results. Acceptance still requires the isolated local Harness host, then Maya-backed text/reasoning/tool flow only after Daniel confirms Drakula's Malkah API task is finished.
- Sources: [pinned CLI profile and DSH home behavior](https://github.com/deepseek-ai/deepseek-harness/blob/dsh-v0.2.3-alpha.4/apps/cli/README.md), [pinned Web profile](https://github.com/deepseek-ai/deepseek-harness/blob/dsh-v0.2.3-alpha.4/packages/bundle/web-app/README.md), [Remote Event result contract](https://github.com/deepseek-ai/deepseek-harness/blob/dsh-v0.2.3-alpha.4/packages/api/gateway/src/stream-protocol.ts).

## Harness Chat and composer continuation — 2026-12-08

- [x] Implemented the native Chat send path for chats explicitly configured to use DeepSeek Harness: it binds the active Maya profile/model through Maya's loopback API, applies the per-chat reasoning/workspace/tool settings, starts only the Manager-owned sidecar when its pinned files are present, persists the Harness session ID, and routes text/reasoning/tool events and cancellation into the native transcript. Direct Maya remains the default and is not changed by this route.
- [x] Added a native one-time tool approval prompt. It shows the requested tool, reason, and call identity, defaults to Deny, and grants only the current action after explicit Yes. The pinned approval contract does not duplicate tool arguments; the chat transcript remains the place to inspect them. See the [pinned approval contract](https://github.com/deepseek-ai/deepseek-harness/blob/dsh-v0.2.3-alpha.4/docs/subsystems/approval.md).
- [x] Changed the single-line native composer to one compact, bottom-docked row with attachment actions, editable input, reasoning controls, optional ablation, and Send/Stop. Multiline input and narrow windows retain a stacked layout. The visual design follows Maya's three-area composer structure while keeping native C++ controls and no WebView.
- [x] Scratch x64 candidate compiled and passed PE checks at `builds/WinManager/.build-20261208-221909-703-ea0927`; production binaries were not replaced or launched.
- [ ] Visual Chat acceptance, native Harness protocol fixtures, tool approval/denial, cancellation, and session restoration have not been run against the packaged runtime. A successful compile alone is not Harness acceptance.
- [ ] The currently staged Harness npm dependency tree is not yet a shippable compact runtime. Resolve the matching Windows runtime/version and package-size question before enabling Harness for users; keep all Harness data under Maya's writable user-data area.
- [ ] MCP server setup is not yet managed by a Win-Manager configuration screen or proven bridge from Maya's existing MCP settings. Keep the feature opt-in and fail closed until the exact Harness-side configuration is supported. Web search requires `DEEPSEEK_API_KEY`; Maya's local API credential is not a substitute. Whisper stays deferred.
- [ ] Keep `VERSION=0.0.5`, `CHANNEL=dev`; after Broker and Harness acceptance, move to `0.0.6-dev` and write its `CHANGELOG.md` entry. Preserve the stage mapping above: `0.0.x` Dev, `0.x.0` Beta, `1.0.0+` Main.
- [ ] No Harness host was started and no Maya API/model/media request was made. Do not stop, restart, or upgrade Maya until Daniel confirms Drakula's Malkah API task is finished.

## Offline validation follow-up — 2026-12-08

- [x] The current x64 native regression runner passed all 8 groups at `builds/native-regressions/run-20261208-202654-063-4c54d2`: settings, profile discovery, process ownership, Chat streaming, Harness MUX protocol/events/approval, local auth transport, and monitor geometry.
- [x] The current Broker offline runner passed all 17 included smokes at `builds/Broker/tests/offline-smokes-20261208-202800-303-92d835`: path/reparse protection, HF policy/integrity/response, loopback HTTP/SSE, MCP cancellation, synthetic artifact/selection/vision handoff, and lifecycle policy.
- [x] Both runs used synthetic inputs; the Broker HTTP checks were loopback-only. They did not call Maya, Hugging Face, a model, or a media backend.
- [ ] The optional `-CredentialStoreSmoke` was not run because it writes and deletes a Windows Credential Manager test entry. `hf_public_access_smoke.cpp`, which enumerates Credential Manager entries, was also not run. No HF credential value was read or changed.
- [ ] Offline tests do not prove the packaged Harness host starts, authenticates to Remote MUX, or completes a Maya-backed tool call. Keep those acceptance items open.
- [ ] Maya remained `maya-ds4.exe` PID 27152, the existing Manager remained PID 22392, and the 8082 listener remained PID 30156. No live Maya API, model, or media work was run; the Drakula/Malkah gate remains in force.

## Current implementation checkpoint — Harness packaging and Chat routing — 2026-12-08

This section supersedes earlier checklist notes above that still say Harness Chat is only groundwork, Direct Maya is the new-chat default, or the Windows Harness runtime is not packaged.

- [x] New chats default to DeepSeek Harness; existing saved chats retain their runtime and Harness settings. Direct Maya stays explicitly selectable. Invalid runtime metadata fails closed to Direct Maya; an unavailable Harness request reports an error instead of silently falling back.
- [x] The native C++ Chat path binds each Harness session to Maya's selected model through the loopback OpenAI-compatible provider, saves the Harness session ID, streams answer/reasoning/tool events into the transcript, supports cancellation, and asks before a tool action. It does not load a second model copy.
- [x] Chat Defaults expose runtime, workspace, reasoning, tool approval, MCP enablement, and opt-in web search. The native composer uses the compact bottom-docked Maya-like layout. Whisper remains deferred.
- [x] The exact Windows runtime is staged under `builds\Harness`: Node.js 26.14.0 plus `@deepseek-ai/dsh` 0.2.3-alpha.4, with 44,284 files / 770,538,159 bytes and an integrity manifest. Install scripts, npm cache, and install logs are not shipped. The matching runtime is included by the installer and portable-package workflow under `MayaWinManager\Harness`; profile/session state remains per-user data.
- [x] All 8 native regression groups passed at `builds/native-regressions/run-20261208-210426-846-461576`; all 17 Broker offline smoke groups passed at `builds/Broker/tests/offline-smokes-20261208-202800-303-92d835`. These used synthetic/local fixtures and did not call Maya, a model, Hugging Face, or a media backend.
- [x] The isolated x64 Manager/Worker candidate compiled at `builds/WinManager/.build-20261208-230548-570-e4c4e5`; PE architecture and no-browser-runtime checks passed. It was not launched and the active Manager was not restarted.
- [x] The x64 Inno installer compiled successfully to `builds/ci/harness-installer-verify/MayaWinManager-0.0.5-Setup-x64-unsigned.exe` (146,137,556 bytes; SHA-256 `68E31A931291AC8D30C2EBEAB21D1E4CDBB53DE5FC47841A9B29DE8F870C6023`). This was a compile-only check; the installer was not run.
- [ ] The packaged Harness Web host has not been started against a synthetic provider yet. Its authenticated Remote MUX, streaming through the installed runtime, tool approval/denial, workspace boundaries, cancellation, and sidecar recovery still need an isolated end-to-end check.
- [ ] The MCP control only enables configured Harness MCP clients; Win-Manager does not yet provide an MCP server-configuration editor. Web search is opt-in and requires a `DEEPSEEK_API_KEY` in the Windows session. Neither setting has been live-verified.
- [ ] Visual acceptance of the updated native Chat/Defaults UI remains pending. The current Manager window was kept open; only one Manager instance remains the target.
- [ ] Maya-backed Chat, Broker lifecycle, model restoration, media generation/gallery, HF download, and vision handoff tests remain gated until Daniel confirms Drakula's active Malkah API task is finished. No Maya request or lifecycle action was made.
- Keep `VERSION=0.0.5` and `CHANNEL=dev` while Broker and Harness acceptance is incomplete. After acceptance, move to numeric `VERSION=0.0.6`, `CHANNEL=dev`, publish/tag as `v0.0.6-dev`, and add the changelog entry. Preserve the lane mapping: `0.0.0` baseline, `0.0.x` dev, `0.x.0` beta, and `1.x` stable on main.

## Active work order — Maya Broker and DeepSeek Harness Chat (2026-12-09)

This section is the current acceptance matrix and supersedes older dated status checklists above. Earlier sections remain as implementation history.

### Objective

- Keep ordinary Maya Engine startup and Direct Maya mode intact. Broker remains an explicit Win-Manager choice and must not silently take over Maya.
- Finish the compact native C/C++ Broker inside this repository, with owned Maya handoff/restore, media-tool jobs, safetensors and related asset management, Hugging Face account support, and a local artifact gallery. Keep secrets in Windows Credential Manager and keep Broker data under the selected Maya installation.
- Make native Windows Chat use DeepSeek Harness as an agent runtime: Harness owns the agent/session/tool loop, while the selected Maya model remains the inference provider through Maya's local API. Do not load a duplicate model or silently fall back to Direct Maya.
- Chat Defaults must expose Harness selection, workspace, reasoning, tool approval, MCP availability, and opt-in web search. Tool approval defaults to Ask; Deny selects a no-tools agent preset. MCP must remain visibly unavailable/fail-closed until a real server configuration exists. Web search receives only its separate `DEEPSEEK_API_KEY` from the Windows process environment when opted in; the Maya-local API credential must never be reused as a web-search credential.
- Keep native streamed answer/reasoning/tool events, cancellation, and durable per-chat Harness session identity. The Chat UI must let the user expand and hide reasoning without re-rendering/jumping the transcript, auto-follow live output, and use a compact bottom-docked composer matching the interaction and growing-input behavior of Maya at `http://127.0.0.1:8082/`.
- Keep Whisper as a later optional capability, outside this acceptance unless Daniel changes scope.

### Release and version lanes

- `0.0.0` is the baseline; no release is cut from it.
- `dev` uses numeric `VERSION=0.0.x` and tags/releases `v0.0.x-dev`. Current files remain `VERSION=0.0.5`, `CHANNEL=dev`; after Broker and Harness implementation plus acceptance, advance to numeric `VERSION=0.0.6`, keep `CHANNEL=dev`, create the `v0.0.6-dev` changelog/release entry, and publish only to the development lane.
- `beta` uses `0.x.0` and the `-beta` tag suffix; the first beta is `0.1.0-beta` on the beta lane.
- `main` begins at stable `1.0.0`; future main releases must follow the repository's release-lane guard. Keep source/build work on `dev` until Daniel accepts the beta candidate; do not push, tag, or publish from this checkpoint.

### Verified in this continuation

- [x] Corrected native Harness selection: tool-enabled sessions explicitly use the Web profile's shipped `standard` agent preset; Deny uses the Manager-owned `maya-no-tools` preset. The ineffective root-level `tool-web` patch was removed; web search is gated by presence of the opt-in DeepSeek key in the sidecar environment, and denied-tool mode does not request that key.
- [x] Added Chat Defaults status text for the combination where web search is checked while tool use is denied.
- [x] All 8 native regression groups passed at `builds/native-regressions/run-20261208-221732-368-71d41d`.
- [x] Isolated Harness host smoke passed at `builds/tests/harness-host-smoke-standard-20261208T222513764Z-c6c815ac`: loopback host, authenticated Remote MUX session creation for both `standard` and `maya-no-tools`, and owned sidecar stop. No Maya request or model prompt was sent. One earlier diagnostic invocation used a relative test state path and failed before host startup; the corrected absolute-path run passed.
- [x] All 17 Broker offline synthetic smoke targets passed at `builds/Broker/tests/offline-smokes-20261208-222724-032-53e9dc`; no Maya, Hugging Face, model, or media backend request was made.
- [x] Candidate-only x64 Manager/Worker build and PE checks passed at `builds/WinManager/.build-20261209-002850-776-1a55f6`. Production binaries were not replaced and the running Manager was not restarted.
- [x] Maya remained PID 27152; the existing Win-Manager remained PID 22392; no Maya API/model/media call, engine lifecycle operation, or production Manager launch occurred.

### Remaining acceptance gates

- [ ] Visually verify Chat, Hide thoughts, bottom composer, settings, and responsive layout on the permitted displays (1 and 3) without touching display 2; verify no page-wide refresh/flicker during streaming or navigation.
- [ ] Complete isolated web-search opt-in/key-omission checks without issuing a search; complete approval allow-once/reject/cancel and Harness session restore fixtures against the contained host.
- [ ] Finish Broker lifecycle/gallery/HF asset checks with synthetic fixtures and verify opt-in mode never changes default Maya startup.
- [ ] Build the final candidate and inspect the complete install/package boundary. Keep production Win-Manager, Maya Engine, and release files untouched until acceptance.
- [ ] Maya-backed chat, image/media generation, vision handoff, model restoration, and live tool acceptance remain blocked until Daniel confirms Drakula's active Malkah API task is finished. Do not stop, restart, upgrade, or send requests to Maya before then.
- [ ] Keep `VERSION=0.0.5` and `CHANNEL=dev` until all Broker and Harness gates are accepted. Then add the complete `0.0.6-dev` entry to `CHANGELOG.md` before creating/publishing that release.
## Daniel direction — Harness agent Chat and release stages (2026-12-09)

### Updated Chat goal

- Convert native Windows Chat to use DeepSeek Harness as the agent runtime, not as a thin chat-model wrapper. Harness owns agent sessions, reasoning, tool orchestration, approvals, cancellation, and session state; the selected Maya model remains the inference backend through Maya's local API. Do not download or load a duplicate model, silently change the selected model, or fall back from Harness without telling the user.
- Chat Defaults must expose the Harness settings needed to control that runtime: Harness enablement/readiness, selected Maya provider/model binding, reasoning level, tool approval policy, workspace scope, MCP availability/configuration, and optional web search. Preserve the separate `DEEPSEEK_API_KEY` requirement for web search; never reuse Maya's local API credential. Keep tools opt-in/approval-gated and fail closed when a provider or tool configuration is missing.
- Harness may call configured tools and web search when enabled and approved. Keep Whisper as a later optional feature; it is not part of this acceptance.
- Keep Chat and its composer native C++. Match the useful behavior of Maya at `http://127.0.0.1:8082/`: compact and bottom-docked, grows with typed lines, follows streamed output, and supports attachments without embedding the web app. Stream answer and reasoning updates; expanding or hiding thoughts must not rerender or jump the transcript.
- Acceptance must cover provider/model binding, streamed answer and reasoning, cancellation, durable session restore, allow/deny approvals, workspace boundaries, optional web-search key omission when disabled, MCP fail-closed behavior, and the composer interaction. Use isolated synthetic/loopback fixtures first. Maya-backed requests remain gated until Daniel confirms Drakula's active Malkah API task is finished.

### Release stages and repository rules

- `0.0.0` is the unreleased baseline. Development releases start at `0.0.1-dev` and continue as numeric `VERSION=0.0.x`, `CHANNEL=dev`, tag `v0.0.x-dev` on `dev`.
- Beta starts at `0.1.0-beta`, using numeric `VERSION=0.1.0`, `CHANNEL=beta`, tag `v0.1.0-beta` on `beta`.
- Stable Main starts at `1.0.0`, using numeric `VERSION=1.0.0`, `CHANNEL=main`, tag `v1.0.0` on `main`; subsequent stable versions follow the main release policy.
- Finish Broker and this Harness Chat implementation and pass the defined acceptance gates before advancing from `0.0.5`. Then set `VERSION=0.0.6`, keep `CHANNEL=dev`, add the complete `0.0.6-dev` entry to `CHANGELOG.md`, verify all displayed links and package metadata, and publish only to the dev lane after Daniel approves. Do not create the changelog release entry or change version metadata before that gate.
- Keep one source tree per branch, generated builds under ignored `builds/`, and Main free of development-only build output. Keep Maya's upstream lifecycle and default startup unchanged; Broker stays an explicit option. Do not upgrade, stop, restart, or send model/media requests to Maya before Daniel's Malkah-task confirmation.

## Harness structured questions and native candidate — 2026-12-09

- [x] Added a native Win32 structured-question flow for Harness `user-questions/request`: sequential grouped prompts, single/multiple choice, option descriptions, custom answers, skipped answers, and cancellation. The native bridge validates request IDs, option labels, selection cardinality, and returned answer shape before replying to Harness.
- [x] All 8 native regression groups passed, including new valid/invalid structured-answer fixtures, at `builds/native-regressions/run-20261208-230741-031-a50f91`.
- [x] Candidate-only x64 Manager/Worker compile and PE checks passed at `builds/goal-checks/candidate-harness-questions-20261208T230915359Z/.build-20261209-010915-717-d8799b`. Production executables were not replaced and the Manager window was not restarted.
- [ ] The structured-question dialog has not been visually exercised; do that with synthetic input on permitted displays 1 and 3, leaving display 2 untouched.
- [ ] Isolated Harness chat acceptance still needs a fake local provider run that exercises streamed answer/reasoning, tool approval and denial, user questions, cancellation, session persistence, workspace boundaries, and web-search-key omission. Keep it loopback-only and separate from Maya.
- [ ] The existing Maya engine remains running (`maya-ds4.exe` PID 27152) and the existing Win-Manager remains open (PID 22392). No Maya API/model/media call or runtime lifecycle operation occurred. Continue to hold all live Maya acceptance until Daniel confirms Drakula's Malkah task is finished.
- [ ] Keep `VERSION=0.0.5`, `CHANNEL=dev`; do not create the `0.0.6-dev` changelog/release entry until Broker and Harness acceptance gates pass.

## Harness event routing follow-up — 2026-12-09

- [x] Separated remote-event decision construction from transport delivery so the waterfall policy can be exercised offline. Matching-session approvals remain allow-once/reject; structured user questions validate both request and answer; unmatched-session events delegate; malformed or unsupported events fail closed.
- [x] Corrected remote cancellation: an incoming Harness cancel frame now reaches the active Chat callback and sets the cancellation state instead of only reading the existing cancellation flag.
- [x] The full native regression suite passed all 8 groups at `builds/native-regressions/run-20261208-231733-907-1cd2d6`, including event outcome fixtures for accepted/invalid/aborted questions, session scoping, and remote cancellation.
- [x] The final candidate-only x64 Manager/Worker compile and PE checks passed at `builds/goal-checks/candidate-harness-events-20261208T231856511Z/.build-20261209-011857-066-92c502`. Production binaries were not replaced and the Manager window was not restarted.
- [ ] Visual interaction with the new question dialog and full fake-provider Harness chat remain unverified. Complete those as isolated synthetic checks before release; do not connect to Maya while Daniel's Drakula/Malkah work is unconfirmed.
- [ ] Do not advance version metadata or add the `0.0.6-dev` release entry until the full Broker/Harness acceptance matrix passes.

## Harness question/approval compatibility — 2026-12-09

- [x] Matched the pinned Web question UI's `(Recommended)` suffix rule. Native Chat displays the provided label, submits the suffix-free value when unambiguous, and preserves the full label when stripping it would collide with another option. Ambiguous post-normalization option sets fail closed.
- [x] Added offline outcome fixtures for tool approval allow-once/reject, structured questions, canceled/unsupported/malformed questions, unmatched-session delegation, and remote cancellation. The final native regression run passed all 8 groups at `builds/native-regressions/run-20261208-232853-455-5d6324`.
- [x] Candidate-only x64 Manager/Worker compile and PE checks passed at `builds/goal-checks/candidate-harness-labels-20261208T232642627Z/.build-20261209-012643-137-f06e6c`. No production binary was replaced or launched.
- [ ] Visual interaction with the new modal question flow and full isolated fake-provider Harness chat remain open. The fake-provider check must not contact Maya or external model services.
- [ ] Keep Maya and the existing Manager running. Live Maya acceptance, Broker handoff/media tests, and version `0.0.6-dev` remain gated by the prior acceptance matrix and Daniel's confirmation that Drakula's Malkah API task is finished.
## Release lane and Harness synthetic-provider verification — 2026-12-09

- [x] Release-lane fixtures passed: 8 valid stage/ref combinations accepted and 9 invalid combinations rejected. The machine execution policy was not changed; the test used a process-only bypass.
- [x] Isolated loopback Harness round-trip passed at `builds/tests/harness-fake-provider-20261208T2345Z`: the `maya-local` provider selected `fixture-model`, received the synthetic prompt, streamed reasoning and answer deltas, used only `synthetic-only-key`, and its owned sidecar stopped cleanly. The endpoint was a local fixture; no Maya request or model was used.
- [x] Confirmed the existing Maya and single Win-Manager processes remained present and unchanged after the isolated test; no test Harness sidecar remained running.
- [x] Latest Broker offline suite passed all 17 synthetic targets at `builds/Broker/tests/goal-run-d6c38d8942d540059f8219f498836b2a/offline-smokes-20261208-235108-090-f341dc`. No live Maya API or media backend was contacted.
- [x] Latest native Windows regression suite passed all 8 groups at `builds/native-regressions/run-20261208-235237-689-3f1ced`, including Chat settings, Harness MUX/events, approvals/questions, transport, model discovery, and streaming.
- [x] Candidate-only x64 Manager/Worker build passed at `builds/goal-checks/manager-candidate-429df52b03a74f698851fc96c6552182/.build-20261209-015924-118-e4a65f`. PE checks confirm x64 and no browser-runtime imports; both file versions are 0.0.5 (Manager 3,122,688 bytes; Worker 972,288 bytes). Production binaries were not replaced or launched.
- [x] Candidate-only x64 MayaBroker build passed at `builds/Broker/goal-candidate-429df52b03a74f698851fc96c6552182/candidate-20261209-000032-289-de7358/MayaBroker.exe`. PE check confirms x64 and no browser-runtime imports; 1,187,840 bytes; SHA-256 `C32DE5178D3E02E7434BAC1DDE17D795EABBD64ECF467185D43A324BFD402132`. Production Broker was not replaced or started.
- [ ] Visual acceptance for native Chat and the structured-question dialog remains open. Live Broker lifecycle, actual media generation, gallery playback, and Maya-backed chat remain gated.
- [ ] Keep `VERSION=0.0.5`, `CHANNEL=dev`; advance to `0.0.6-dev` and add its changelog entry only after Broker and Harness acceptance pass.
- [ ] Live Maya requests and Broker media/model tests remain gated until Daniel confirms the active Malkah API task is finished.

## Harness tool-call stream completion fix — 2026-12-09

- [x] Fixed native Harness Chat completion handling: a committed assistant message containing tool-call deltas no longer ends the turn before Harness dispatches the tool. Native Chat now keeps following events through the tool result and final assistant response.
- [x] Isolated fake-provider tool round-trip passed at `builds/tests/harness-fake-tool-provider-20261209T023000Z`: Harness called `ask_user_question`, native Chat returned the synthetic choice, Harness resumed the selected fixture model, and the final answer streamed. Only the synthetic API key and loopback fake provider were used; Maya was not contacted.
- [x] Native Windows regression suite passed all 8 groups at `builds/native-regressions/run-20261209-003617-386-f31d63`.
- [x] Candidate-only Manager/Worker build passed at `builds/WinManager/.build-20261209-023807-554-da8f6e`; PE checks confirmed x64 outputs with no browser-runtime imports. Production executables and the open Manager were not replaced or restarted.
- [ ] Tool approval allow/deny, cancellation, session persistence, workspace boundaries, web-search opt-in, and visual question-dialog acceptance remain to be verified offline. Live Maya/Broker lifecycle, media generation, and Maya-backed chat remain gated until Daniel confirms Drakula's Malkah task is finished.
- [ ] Keep `VERSION=0.0.5`, `CHANNEL=dev` until Broker and Harness acceptance both pass; only then advance to `0.0.6-dev` and add its changelog entry.

## Harness web-search opt-in enforcement — 2026-12-09

- [x] Corrected the generated Harness profile patch so the Chat Defaults web-search toggle explicitly disables or enables the pinned tool-web plugin. The Maya inference credential remains separate; DEEPSEEK_API_KEY is passed to the Harness sidecar only when web search is opted in.
- [x] The pinned DeepSeek Harness 0.2.3-alpha.4 config dump accepted both explicit plugin states. The current native patch builder asserts both settings.
- [x] The isolated fake-provider tool round-trip passed with web search disabled: native Chat received a structured Harness question, returned the fixture choice, streamed reasoning and the final answer, used only the synthetic provider key, and stopped its own sidecar.
- [x] All 8 native Win-Manager regression groups passed; all 17 offline Broker smoke targets passed. An isolated x64 v0.0.5 candidate compiled successfully under builds/WinManager; production binaries were not replaced.
- [ ] Full Harness denial/cancellation/session-recovery/workspace acceptance and visual interaction remain open. Live Broker handoff, model/media generation, gallery playback, and Manager visual acceptance remain gated until Daniel confirms Drakula's Malkah task has finished.
- [x] Maya and the existing Manager were left running. No Maya API request, inference, media backend, model operation, upgrade, or restart was performed.
## Harness-to-Broker MCP handoff — 2026-12-09

- [x] The pinned Harness 0.2.3-alpha.4 config schema routes managed stdio MCP servers through its MCP manager, with explicit executable, argument, working-directory, timeout, and reconnect settings.
- [x] Chat Defaults' MCP option now adds the Broker stdio bridge only when MCP is enabled, tools are not denied, and a fresh Broker status reports a live, ready service with no media lease. It fails closed otherwise and never starts Broker automatically.
- [x] The bridge is tied to the selected Broker/Maya profile and loopback endpoint. Default Maya startup remains unchanged; no second Maya or separate media runtime is spawned.
- [x] An isolated synthetic Harness/provider/Broker exchange now validates the complete stdio bridge. Live Broker/Maya verification remains gated until Daniel confirms Drakula's Malkah API task has finished.
## Offline Broker candidate rebuild — 2026-12-09

- [x] Rebuilt the current native Broker source as an isolated x64 candidate at builds/Broker/candidate-20261209-011321-941-9a2d6b/MayaBroker.exe (1,187,840 bytes; SHA-256 A6A78C4F86968586A6114C74D3B6F050161925D47C5395C65DF9A9A65A90E2D1). The build's PE checks passed and confirmed no browser-runtime imports.
- [x] The production Broker binary was not replaced or launched. Final process inspection found only the same Maya engine PID 27152 and Win-Manager PID 22392; no MayaBroker or Harness sidecar remained.
- [ ] Live Broker lifecycle/media acceptance remains gated until Daniel confirms Drakula's Malkah API task has finished. No Maya API request, model operation, or media runtime was started.
## Goal and scope amendment — 2026-12-09

- The active work now includes both the native Maya-only Broker and the native Windows DeepSeek Harness Chat implementation. Finish and accept both before advancing the release version.
- Harness is the Chat agent runtime for tool orchestration, reasoning, approvals, cancellation, and session state. The user-selected Maya model remains the inference provider through Maya's local API; do not load a duplicate model or silently fall back.
- Chat Defaults must expose Harness/provider-model binding, reasoning, workspace and approval settings, opt-in tools, web search, and MCP status/configuration. Web search uses only its separate DEEPSEEK_API_KEY; do not reuse Maya's local API key. Connect MCP to the Broker only after its opt-in bridge is accepted. Whisper remains a later optional feature.
- Keep the Chat UI native C++ and make the composer compact, bottom-docked, and expandable with typed lines, following streamed output without rerendering or jumping the transcript. Preserve answer, reasoning, tool, attachment, and cancellation behavior.
- Release mapping: 0.0.0 baseline; 0.0.x development (0.0.1-dev onward); 0.x.0 beta (first 0.1.0-beta); 1.x.x stable main (starting at 1.0.0). Current metadata is VERSION=0.0.6, CHANNEL=dev, following the offline Broker/Harness acceptance checkpoint. Live Maya/Broker acceptance remains a separate gate.
- Keep Maya's ordinary startup unchanged and Broker opt-in. Do not upgrade, stop, restart, or send model/media requests to Maya until Daniel confirms Drakula's active Malkah API task is finished.
## Harness-to-Broker MCP wiring and isolated validation — 2026-12-09

- [x] Native Chat now emits the pinned DeepSeek Harness `@deepseek-ai/dsh-mcp-client` stdio entry for Maya Broker. It points at the installed `MayaBroker.exe`, passes `--mcp-stdio` and the selected Maya profile's configured port (the Broker takes over that same public port), uses the matching three-hour MCP call timeout, and fails visibly if the bridge cannot connect.
- [x] MCP is still opt-in. The entry is created only when Chat MCP is enabled, tool policy is not Deny, and a fresh Broker status says a live Broker process is `ready` with no media lease. Chat does not start Broker automatically. Broker reads its access key from Windows Credential Manager; the YAML and child environment contain no credential value.
- [x] The generated-config fixture checks the Broker entry, port, timeout, failure policy, and absence of embedded keys/unused HTTP fields. All 8 native regression groups passed at `builds/goal-checks/harness-broker-regressions-20261209T014904901Z/run-20261209-014904-997-decfc7`.
- [x] The pinned `@deepseek-ai/dsh-mcp-client` v0.2.3-alpha.4 stdio schema accepted the matching settings object, including the three-hour timeout and fail-on-startup policy.
- [x] Candidate-only x64 Manager/Worker build passed at `builds/goal-checks/manager-mcp-client-schema-20261209T015024107Z`; PE checks confirmed x64 outputs with no browser-runtime imports. Production binaries were not replaced and the open Manager was not restarted.
- [x] A full synthetic Harness-to-Broker stdio exchange passed at `builds/tests/harness-broker-mcp-20261209T022703052Z`; UI acceptance remains open. Live Maya/Broker lifecycle, media jobs, model restoration, and Maya-backed chat remain gated until Daniel confirms Drakula's active Malkah API task is finished. No Maya request or lifecycle action was made in this checkpoint.
- [ ] Keep `VERSION=0.0.5`, `CHANNEL=dev`; only after Broker and Harness acceptance pass should the branch advance to `0.0.6-dev` per the release mapping above.

## Harness-to-Broker synthetic MCP acceptance — 2026-12-09

- [x] The test-only x64 Broker stdio bridge was launched by the pinned DeepSeek Harness 0.2.3-alpha.4 sidecar. The Harness discovered `media_catalog`, invoked it through the real Broker `RunMcpStdioWithKey` implementation, received the synthetic Broker result, and streamed the fixture model's final response.
- [x] The loopback fixture passed at `builds/tests/harness-broker-mcp-20261209T022703052Z`. It used a mock Maya OpenAI endpoint and synthetic Broker access key; no Maya API, model, Hugging Face account, or media runtime was contacted.
- [x] The fake MCP initialize response now includes required `protocolVersion: 2025-06-18`, matching Maya Broker's real initialize result. The first run exposed this fixture-only protocol mismatch; the corrected run passed.
- [x] The test Broker asserted that `MAYA_HARNESS_API_KEY` and `DEEPSEEK_API_KEY` were absent from its inherited environment. The pinned MCP client's environment scrubbing remained effective.
- [x] The test-only runner compiled both native fixtures and Harness runtime in an isolated `builds/tests` directory. No production executable was replaced; no Maya or Win-Manager process was restarted.
- [ ] Remaining offline Harness acceptance: allow/deny, cancellation, durable session restore, workspace boundaries, web-search opt-in/key omission, and native Chat composer/question-dialog visual interaction.
- [ ] Remaining Broker acceptance: synthetic lifecycle/gallery/HF asset management verification. All live Broker/Maya, model, and media checks remain gated until Daniel confirms Drakula's Malkah API task has finished.
- [ ] Keep `VERSION=0.0.5`, `CHANNEL=dev` until Broker and Harness acceptance are complete; then advance to `0.0.6-dev` and add its changelog entry as previously planned.

## Harness pinned-runtime launch verification — 2026-12-09

- [x] New Harness sidecar launches fail closed unless the bundled manifest matches the pinned Node.js 26.14.0 and DeepSeek Harness 0.2.3-alpha.4 metadata, and the Node executable, Harness CLI entry, and dependency lock match compiled SHA-256 pins. An already verified, unchanged Manager-owned sidecar is reused without hashing the runtime on every chat turn.
- [x] Offline tests cover the SHA-256 known value, tampered-runtime rejection, and the staged runtime. All eight native regression groups passed at builds/goal-checks/harness-runtime-integrity-retry-20261209T024726173Z.
- [x] The full x64 Manager/Worker candidate build passed at builds/goal-checks/candidate-harness-runtime-20261209T024907442Z; PE checks passed. Production binaries and the open Manager were left unchanged.
- [ ] Continue the remaining Broker and Harness acceptance gates listed above. Visual acceptance and Maya-backed tests remain gated; do not upgrade, stop, restart, or send model/media requests to Maya until Daniel confirms Drakula's Malkah API task is finished.
- [x] Offline Broker/Harness acceptance is recorded below; current metadata is VERSION=0.0.6, CHANNEL=dev. Live Maya/Broker and UI acceptance remain open and must not be inferred from these offline checks.

## Harness Chat and v0.0.6-dev checkpoint — 2026-12-09

- [x] Set the next development checkpoint to VERSION=0.0.6 and CHANNEL=dev (displayed as v0.0.6-dev). README and changelog now document the dev/beta/main mapping: 0.0.0 reserved, dev 0.0.x, beta 0.x.0, and stable main 1.x.x.
- [x] The full native regression suite passed all 8 groups at `builds/goal-checks/harness-native-final-f1496a6519834cd19b099d048e6511f0/run-20261209-030930-003-5ef52c`.
- [x] All 17 offline Broker smoke targets passed at `builds/goal-checks/broker-offline-final-f1496a6519834cd19b099d048e6511f0/offline-smokes-20261209-031040-633-c5c408`.
- [x] The synthetic DeepSeek Harness-to-Broker MCP round-trip passed at `builds/goal-checks/harness-broker-e2e-final-f1496a6519834cd19b099d048e6511f0`; the selected fixture model received the Broker result and the test-owned Harness sidecar exited.
- [x] Release-lane fixtures passed 8 valid and 9 rejected combinations; `git diff --check` passed.
- [ ] Visual acceptance of the native composer and structured-question dialog remains open. The only open Manager is still the older 0.0.5-dev process; do not restart it as part of this checkpoint.
- [ ] Maya/Broker live handoff, model-state restoration, Hugging Face authenticated transfer, real media generation/playback, and gallery/vision acceptance remain gated until Daniel confirms Drakula's Malkah API task is finished.
- [ ] Do not publish, tag, or replace the open Manager from this checkpoint. Continue on `dev`; only move to beta/main after the user accepts the development work and release checks pass.

## Isolated v0.0.6-dev Broker candidate — 2026-12-09

- [x] Rebuilt the current native Broker as an isolated x64 candidate at `builds/Broker/candidate-20261209-033305-710-254b0a/MayaBroker.exe` (1,187,840 bytes; SHA-256 `A60F4AF31DA5C9FE77B96D7B8F7563745915203411AFD5EF56384937D68638E7`). The build's PE checks passed for x64 with no browser-runtime imports; its version probe reported Broker component version `0.0.1`.
- [x] Production Broker was not replaced or launched. Maya PID `27152` and the existing Win-Manager PID `22392` were unchanged after the build. No Maya API request, Harness sidecar, model inference, Hugging Face transfer, or media runtime was started.
- [x] Current Manager release metadata remains `VERSION=0.0.6`, `CHANNEL=dev`; the v0.0.6-dev changelog entry is present. No commit, tag, package, or remote publication was made.
- [ ] Visual native Chat/composer acceptance and gated live Broker/Maya handoff, model restoration, real media generation/playback, authenticated HF transfer, and gallery/vision acceptance remain open. Do not stop/restart or send requests to Maya until Daniel confirms Drakula's Malkah API task is finished.

## Full offline suite recheck — 2026-12-09

- [x] All 17 isolated Broker smoke targets passed against the current tree at `builds/Broker/tests/offline-smokes-20261209-034833-049-d4a521`, covering path/reparse protection, HF policies and integrity, HTTP/MCP cancellation, gallery artifacts, media selection/results/vision, proxying, and request policy.
- [x] All 8 native Manager regression groups passed at `builds/native-regressions/run-20261209-034949-625-893f93`, including chat streaming, Harness MUX protocol/events, approval and structured-question fixtures, transport, model discovery, settings flow, and monitor geometry.
- [x] Both runs used isolated outputs under `builds/`; no Maya API, live model, media backend, Hugging Face account, or Maya lifecycle action was used.
- [ ] Visual native Chat/composer acceptance and live Broker/Maya handoff, model restoration, real media, authenticated HF, and gallery/vision acceptance remain open. Do not perform live tests until Daniel confirms Drakula's Malkah API task has finished.

## Harness cancellation and x64 candidate — 2026-12-09

- [x] Improved Harness Chat cancellation during a blocking streamed receive. The Manager now uses a separate authenticated loopback MUX connection to send `session/cancel`, so it never closes or concurrently uses the active receive handle.
- [x] The synthetic Harness-to-Broker MCP smoke passed with a delayed provider turn and cancellation check at `builds/tests/harness-broker-mcp-20261209T042114823Z`; cancellation was accepted and the test request returned within its 3-second bound. No Maya/model/media backend was contacted.
- [x] The x64 Manager/Worker candidate build passed at `builds/goal-checks/manager-cancel-20261209-062229-619`; both PE outputs passed x64 and no-browser-runtime checks. Production files were not replaced.
- [x] All 8 native regression groups passed at `builds/goal-checks/native-cancel-9eafd5071f8344ebbae1e48192b10310/run-20261209-042452-847-251eb7`.
- [x] Maya PID `27152` and the existing Manager PID `22392` were preserved; no Maya API call, lifecycle action, or live inference was performed.
- [ ] Native visual acceptance of Chat/composer and structured questions remains open. Live Broker/Maya handoff, authenticated HF transfer, media generation/playback, and gallery/vision acceptance remain gated until Daniel confirms Drakula's Malkah API task has finished.
- [ ] Keep development at `VERSION=0.0.6`, `CHANNEL=dev`; do not publish or promote this work until development acceptance is complete.

## Harness approvals and completion checkpoint — 2026-12-09

- [x] DeepSeek Harness Chat uses the selected Maya model through Maya's local OpenAI-compatible endpoint. Harness remains the agent/tool/session layer; it does not load duplicate model weights. Broker MCP and web search remain explicit opt-ins, with web search using only its separate credential.
- [x] Added a generated per-user Harness approval extension for MCP and web tools. The extension asks once for tool groups and uses Harness's documented `tools/pre-execute` decision hook; it never stores provider credentials. A conflicting pre-existing generated-plugin path fails closed.
- [x] Fixed the native streaming turn-boundary race: a chat request now waits for its durable Harness `turn/end` and ignores events at or behind the session-follow cursor, preventing a delayed prior-turn event from closing the next prompt.
- [x] The full native regression suite passed all 8 groups at `builds/goal-checks/native-final-20261209T053041529-56022f/run-20261209-053041-766-a61382`.
- [x] Harness offline smoke passed at `builds/tests/harness-final-20261209T053155854Z-3baeca75`, covering synthetic allowed/denied Broker MCP calls, session survival across sidecar restart, prompt cancellation, and web-search credential opt-in without performing a search. The 17 offline Broker smokes also passed. Synthetic fixtures only; Maya was not contacted.
- [x] Current Manager/Worker sources compiled as an isolated x64 v0.0.6 candidate at `builds/goal-checks/harness-candidate-20261209T073508/artifacts/.build-20261209-073508-750-e3ec78`. PE architecture/browser-runtime checks passed. Candidate hashes: MayaNative `943A130EE92C043037BF7F9BC05EA4BD0FECE1AC667BE18014FE16171D7FE16C`; Worker `74C4D472EF51D4249845075D5BE391827C30FD2DE4DF515C1529A0367E7E910E`. Production binaries were not replaced or launched.
- [x] Release metadata is already `VERSION=0.0.6`, `CHANNEL=dev`; the changelog has an in-development v0.0.6-dev entry. The lane validator reserves 0.0.0, accepts 0.0.x for dev, 0.x.0 for beta, and 1.x.x for main. No tag, package, commit, or remote publication was made in this checkpoint.
- [ ] Still open: Windows visual acceptance of the chat composer and structured dialogs; broader workspace/tool-policy coverage; Broker lifecycle/model-state restoration; authenticated Hugging Face transfer; real media generation/playback/gallery/vision; and live Harness-to-Maya use. These live Maya checks remain blocked until Daniel confirms Drakula's Malkah task is finished. Do not stop, restart, upgrade, or send model/media requests to Maya before then.
- [x] Maya PID 27152 and the existing Win-Manager PID 22392 remained unchanged. No Maya API request, inference, model/media operation, or service lifecycle action was performed.

## DeepSeek Harness all-tool approval gate — 2026-12-09

- [x] Corrected the `Ask before each tool` implementation. It now installs a generated Harness `tools/pre-execute` policy in Ask mode even when Broker MCP and web search are disabled, and asks for every tool name. Deny mode continues to select the no-tools agent preset. The previous MCP-only policy file is left in place and unused; no existing user file is overwritten.
- [x] Native regression coverage verifies the Ask policy is included for a default Chat with no optional tools, generated module contents match, and a conflicting user-owned module causes a fail-closed error without changing its bytes.
- [x] The isolated Harness-to-Broker smoke passed at `builds/goal-checks/tool-approval-harness-20261209T075145557/outputs`; its Node policy fixture confirmed that built-in workspace tools, Broker MCP tools, and web tools all return an ask decision without dispatching `next()`. The synthetic MCP allow/deny, session restart, cancellation, and web-key opt-in checks passed; no search or Maya API call was made.
- [x] All 8 native regression groups passed at `builds/goal-checks/tool-approval-native-20261209T075017319/outputs/run-20261209-055017-487-ec10c3`. `git diff --check` passed with only existing LF/CRLF normalization notices.
- [x] The latest Manager/Worker sources built as an isolated x64 v0.0.6 candidate at `builds/goal-checks/tool-approval-candidate-20261209T075255295/artifacts/.build-20261209-075255-562-9fa453`. PE checks confirmed x64 and no browser-runtime imports. Manager SHA-256 `036A50E0D20DFF8A2478811EF5A1C74974A75ED3834BA69D3A9A949321044341`; Worker SHA-256 `AA8B17D36BFADDB4EB67803DB10BFBA69C1B6AE283B21E6E87B052E79BC5C3F5`. Candidate was not launched and production binaries were not replaced.
- [x] Maya PID 27152 and Win-Manager PID 22392 remained present. No Broker, Harness sidecar, model, or media process remained after the synthetic checks.
- [ ] Still open: visual Chat/composer and dialog acceptance; real Harness Chat against Maya; Broker lifecycle and model-state restoration; authenticated Hugging Face transfer; real media creation/playback and gallery/vision flow. Live Maya/model/media checks remain gated until Daniel confirms Drakula's Malkah task is finished. Do not stop, restart, upgrade, or send model/media requests to Maya before then.
- [x] Release metadata remains `VERSION=0.0.6`, `CHANNEL=dev`; this checkpoint made no release, tag, commit, or remote publication.

## Harness Chat approval clarity and release lanes — 2026-12-09

- [x] Kept the requested Chat architecture explicit: native C++ UI and compact bottom composer; pinned Windows DeepSeek Harness owns agent sessions, reasoning, and optional tool orchestration; the selected Maya model remains the inference backend over Maya's loopback OpenAI-compatible API. No duplicate model weights are loaded.
- [x] Chat Defaults includes runtime, selected-model binding, workspace, reasoning, Ask/Deny tool approval, optional Broker MCP, and optional web-search settings. Web search remains separate-credential opt-in; Whisper remains deferred. The v0.0.6-dev metadata and changelog entry are already present.
- [x] Corrected the approval dialog wording: it shows the tool name, reason, and call identity, but the current chat stream does not display full tool arguments. The prompt no longer claims otherwise. Full argument visibility remains an acceptance item before relying on the approval UI for consequential tool calls.
- [x] Corrected the release-lane validation error to match the actual stable policy: `0.0.0` reserved, dev `0.0.x`, beta `0.x.0`, and stable main `1.x.x` or later. Current metadata remains `VERSION=0.0.6`, `CHANNEL=dev` (`v0.0.6-dev`).
- [ ] Visual acceptance of Chat Defaults and the composer remains open. Live Harness-to-Maya use, Broker handoff/model restoration, authenticated Hugging Face transfer, and real media/gallery/vision acceptance remain gated until Daniel confirms Drakula's Malkah API task is finished. No Maya lifecycle action or live request is authorized by this checkpoint.

## Harness tool-call visibility — 2026-12-09

- [x] Harness tool-call name, call ID and argument deltas now stream into the native Chat transcript as expandable tool cards. Approval is correlated to the same call ID and tool name; the approval dialog shows the complete, parsed argument object before an allow/deny choice.
- [x] Unmatched, malformed, truncated or oversized tool arguments fail closed. Captured arguments are capped at 32 KiB and each incoming argument delta is capped at 256 KiB; the UI refuses approval when it cannot show the full JSON.
- [x] Synthetic native and Harness-to-Broker assertions now cover argument assembly, call-ID matching, display bounds, and approval correlation.
- [ ] Visual card/approval review and live Maya acceptance remain open. No live Maya API request, model inference, media test, engine restart, or Broker lifecycle action was performed. Live acceptance stays gated until Daniel confirms Drakula's Malkah task is finished.
- The requested release lanes are `0.0.0` reserved, `0.0.x` dev, `0.x.0` beta, and `1.x.x` stable main beginning at `1.0.0`. Local and both remote `beta` branches already exist. Current `0.0.6-dev` metadata is provisional; do not package/tag/publish until the remaining Broker and Harness gates pass.

## Current offline acceptance checkpoint — 2026-12-09

- [x] Release-lane fixtures passed: 8 valid cases and 9 rejected cases, including the reserved `0.0.0` baseline and branch/version mismatches.
- [x] Built the latest isolated x64 Manager/Worker candidate from the current `dev` tree at `builds/WinManager/candidate-20261209T071705510Z-current-tree/.build-20261209-091705-642-743507`. Both version resources report `0.0.6`; Manager SHA-256 `0A8A4B05C8B0A342DAFB1801ED84F6EB82F49EBBAB66EA6F6DDEC317C16B5C77`; Worker SHA-256 `1A3307F9E8090B53ECBD0E9D43A4C61A5D9B21BC410DE4739B9D72F677B6F302`.
- [x] `git diff --check` passes; Git reported only the repository's existing LF-to-CRLF normalization notices.
- [x] Maya and the existing Manager were left running. No Broker, Harness sidecar, Maya API, model, or media process was started; no Maya upgrade/restart, commit, tag, package, or remote publication occurred.
- [ ] Visual Manager acceptance and gated live Broker/Harness/Maya handoff, model restoration, real media generation/playback, authenticated HF transfer, and gallery/vision acceptance remain open. Live work stays gated until Daniel confirms Drakula's Malkah API task is finished.
- Release metadata remains `VERSION=0.0.6`, `CHANNEL=dev`; v0.0.6-dev is still provisional and unpublished.

## Harness install-path acceptance — 2026-12-09

- [x] Extracted `HarnessUserDataHome` and used it in native Chat startup. The Harness profile, sessions, and logs remain under the signed-in user's LocalAppData, not in Program Files or the Maya model directory.
- [x] Extended the existing Harness transport fixture to verify packaged `MayaWinManager\Harness` priority, repository and staged development fallbacks, and the per-user home path. The full 8-group native regression suite passed at `builds/goal-checks/harness-layout-regressions/run-20261209-073028-175-9e7c89`.
- [x] Measured the package payload from the same Node/Harness/manifest files included by the installer: 770,538,657 bytes (about 770 MB / 0.72 GiB). The separate 191 MB npm staging cache is not included.
- [x] Rebuilt the current x64 v0.0.6 Manager/Worker candidate at `builds/WinManager/.build-20261209-093124-611-5d565c`. PE checks passed; both version resources report `0.0.6`. Manager SHA-256 `E5FB9B3B0C7477DAF06BCBEB0235F9957E8B245BF7CD1BE57774D918CD5B9FBC`; Worker SHA-256 `42F508EDB02E320A98EF3A98B6D0F2F70018917A29F55F845E473803334672BF`.
- [ ] The actual packaged installation and visual acceptance remain open. No installer was run and no Manager/Maya process was restarted. Live Maya/Broker/Harness model and media checks remain gated until Daniel confirms Drakula's Malkah API task is finished.

## Refreshed Broker and Harness offline acceptance — 2026-12-09

- [x] All 17 Broker offline smoke targets passed against the current tree at `builds/Broker/tests/offline-smokes-20261209-073447-278-688407`.
- [x] The current Broker source compiled as an isolated x64 candidate at `builds/Broker/candidate-20261209-073546-349-7c7368/MayaBroker.exe`; its `--version` check and PE checks passed. The candidate was not started as a service and did not contact Maya.
- [x] Harness-to-Broker synthetic MCP acceptance passed at `builds/tests/harness-broker-mcp-20261209T073747949Z`, including allowed/denied calls, approval policy, responsive cancellation, web-key opt-in without an external search, and synthetic image input. Maya was not contacted.
- [x] The native 8-group suite also passed after adding packaged-runtime path and per-user LocalAppData fixtures. No production executable was replaced.
- [ ] Visual acceptance, installed-package validation, live Broker handoff/restoration, authenticated HF transfer, and real media/gallery/vision acceptance remain open. Keep live work gated until Daniel confirms Drakula's Malkah API task is finished.

## Manager candidate visual-attempt result — 2026-12-09

- [x] Read-only Computer Use located the sole open Manager on the third display (window origin 3875,24). It is v0.0.5-dev, reports `Maya only`, and has no child Worker or Harness process. The Maya engine remains a separate running process.
- [ ] Switching to the isolated v0.0.6 candidate could not proceed: Computer Use returned `GetCursorPos failed: Access is denied. (0x80070005)` on both close-button attempts. A fresh app listing confirmed the original window remained open. No fallback process kill or PowerShell launch was used; candidate visual review and restart remain unverified.
## Current continuation check — 2026-12-09

- [x] Read-only Computer Use confirms one open Manager window on Monitor, titled `Win-Manager 0.0.5-dev`; its accessibility state reports `Maya only`, the Abliterated DeepSeek profile, and 500 Recent Requests. Maya remains a separate running process (PID 27152) with the 8082 listener owned by PID 30156. No UI input or Maya request was sent.
- [ ] Visual inspection remains unavailable: the Manager screenshot capture returned a black image with a diagonal white artifact, so this is not visual acceptance. The v0.0.6 candidate remains isolated and unlaunched; keep the single existing Manager open and do not touch Maya while Drakula's Malkah API task remains unconfirmed complete.

## Maya Win-Manager v0.0.6-dev polish — 2026-12-10

- [x] `VERSION=0.0.6` and `CHANNEL=dev` show as Win-Manager v0.0.6-dev in the window title and About card.
- [x] About's Latest Main release target is the repository `main` branch; the selected-channel explanation has wrapped space. Startup and hourly checks cover Maya and the selected Manager channel; hourly checks defer while work or updates are active and never auto-install or restart Maya.
- [x] The Broker Engine card contains its full action row at wide layout. Savings shows full model names, provider-family icons, and the rounded model price cards.
- [x] Isolated x64 Manager/Worker build passed PE/browser-runtime checks at `builds/goal-checks/maya-manager-0.0.6-dev-polish-20261210T052104195Z/.build-20261210-072104-749-8da1af`. MayaNative SHA-256 `3C7B8CA4FDF8300245E2306E6DF9C315BB4B30F635FCD2A24C15801492274965`; Worker SHA-256 `D4FC3D51FBA2FC972C12C0385EE2EA78ECD650E54A41311050650EBE8DA027BF`.
- [x] The candidate was opened from Explorer after Daniel's standing SmartScreen approval. Visual review confirmed the title/version, About update notice, complete Broker card, and Savings cards. Exactly one Win-Manager window is open.
- [x] Maya remains running as PID 27152; no Stop, Restart, Update, model switch, chat, or Broker lifecycle action was used. `git diff --check` passed.
- [ ] The actual 60-minute interval has not elapsed during this review; hourly behavior is verified from the built code and startup version check, not a waited one-hour cycle. The Main link target was verified in code without opening another browser window.
- [ ] This is a development candidate only: no commit, tag, package, push, or promotion was made. Live Broker/Maya/model/media acceptance remains gated until Daniel confirms Drakula has finished.

## Harness Chat and Maya update continuation — 2026-12-10

- [x] Confirmed the repository is `dev`, `VERSION=0.0.7`, `CHANNEL=dev`; the screenshot is from a v0.0.6-dev window, not the current v0.0.7-dev build.
- [x] The current 0.0.7 source contains per-request Harness defaults, pinned web-search integration, the unified Usage page, native Chat Defaults controls, and a compact bottom-docked composer. The exact screenshot error remains unverified until the current build is exercised live.
- [x] All eight native regression groups passed against the pinned Harness package at `builds/goal-checks/harness-chat-20261210T192355Z/run-20261210-192355-540-aaf1b4`.
- [x] Read-only Maya health check reports engine 1.2.7, selected Abliterated DeepSeek profile, 272K context, images enabled, and no queued request. The official Maya release page reports v1.2.8 as latest.
- [x] Daniel confirmed Drakula's Malkah API task is finished; live Maya update/search acceptance is now authorized through Win-Manager.
- [ ] Use Win-Manager to update Maya to v1.2.8, then verify the engine returns healthy and the selected model is loaded. Preserve the existing model files and saved runtime configuration.
- [ ] Reproduce the `.306` Harness Chat failure on v0.0.7-dev, identify and fix its source, then verify a model-driven online search through the bundled web tool and confirm the search/tool result appears in Chat.
- [ ] Visually inspect Chat, Chat Defaults, Usage, and the composer against Maya's web app using the 0.0.7-dev build. Do not claim pixel or behavior parity until reviewed.
- [ ] Inventory build and working-tree artifacts without deleting user data; keep development outputs under `builds/`, retain `0.0.7-dev`, and leave exactly one Manager window open on monitor 1 or 3.

## Agent ecosystem research update — 2026-12-11

This addendum narrows the implementation order in the ecosystem plan above. It does not change the existing v0.0.8-dev acceptance/release gate.

### Findings and practical limits

- Project Maya already provides OpenAI-compatible tool calls, image/video input, a Responses API, and configured MCP tools. Maya Agent can therefore use Maya as its inference and vision backend; it does not need to recreate Maya's browser app or bundle another vision model. See [Project Maya README](https://github.com/mw00/project-maya/blob/main/README.md).
- Hermes separates its native agent/plugin runtime from MCP connectors and portable skills. Its official plugin catalog pins reviewed commits, but many plugins are Python or require their own runtime. Reuse MCP and skill formats; do not install Hermes plugin code or Python into Win-Manager. Hermes' optional mcp-serve --tools is stdio-based and has a fixed allowlist that includes web, browser, vision, image generation, skills, and TTS while excluding terminal, file, code execution, process, and delegation tools. Its browser tools can reach local/LAN URLs, so browser access needs an explicit network-scope permission. See the [Hermes plugin catalog](https://github.com/NousResearch/hermes-official-plugins), [MCP Serve tool list and limits](https://github.com/NousResearch/hermes-official-plugins/blob/main/mcp-serve/README.md), and [Hermes MCP guide](https://github.com/NousResearch/hermes-agent/blob/main/website/docs/user-guide/features/mcp.md).
- Agent Skills is a portable directory format centered on SKILL.md with YAML frontmatter; scripts, references, and assets are optional. The standard supports progressive loading, but script execution is implementation-specific. Maya should import the instructions and references without running skill scripts automatically. See the [Agent Skills specification](https://agentskills.io/specification).
- MCP standardizes tools, resources, and prompts over JSON-RPC, plus progress and cancellation. The current specification also defines optional Tasks, Skills over MCP, and MCP Apps. Use core MCP now; defer those extensions until the native chat and permissions are stable. See the [MCP specification](https://modelcontextprotocol.io/specification).
- The earlier Malkah inspection recorded a Drakula stdio MCP bridge with web search/extraction, browser navigation and interaction, browser vision, image analysis/generation, skills, and TTS. The browser_c label was not found as an exact tool name. A fresh read-only check on 2026-12-11 could not traverse /home/drakula/.drakula as daniel, and passwordless sudo was unavailable. That earlier tool inventory and HEAD are historical, not verified current state. No Malkah file, process, service, or session was changed.

### Implementation order — replaces the broader both-sides-of-MCP first pass above

1. **Native Maya Agent core:** keep the C++ agent loop and selected Maya model. Finish streamed reasoning/text, tool-call parsing, user approval, cancellation, durable conversations, web search/fetch, image attachments through Maya Vision, and Broker media tools. Keep existing chats readable. No DSH, Hermes, Node, or Python runtime dependency.
2. **MCP client compatibility:** build the client before a Maya Agent MCP server. Support stdio first and Streamable HTTP where available; import/export the common mcpServers shape; use stable names such as mcp__<server>__<tool>; discover tools on demand; filter servers and individual tools; show full arguments and request consent before calls. Start with offline fake-server fixtures. Test Drakula and Hermes connectors only when their existing endpoints are available and explicitly enabled; never launch or alter their sessions/services as a side effect.
3. **Small curated Maya Agent Catalog:** keep the catalog in this repository and make it metadata/configuration, not an arbitrary code installer. Entries cover built-in native tools, MCP connectors, and skills. Record source, pinned version/commit and digest, license, publisher, platform, dependencies, capabilities, and data/network permissions. Show prerequisites and permissions before enabling; keep credentials out of catalog files and logs. Do not load downloaded DLLs or scripts into the Manager process.
4. **Portable skills library:** place reviewed skills under WinManager/skills/<skill-name>/SKILL.md using the Agent Skills format. Load descriptions first and full instructions only when selected. Keep scripts disabled by default, display their requirements, and require explicit approval before any supported execution. This is enough for cross-agent skill sharing without a separate skills service or repository.
5. **Compatibility test adapters:** use Drakula's MCP bridge and Hermes mcp-serve --tools as optional providers, not embedded applications. Discover the actual tool list at connection time; do not assume browser_c is a canonical name. Keep browser access opt-in and disclose that it can act on logged-in pages and local/LAN sites.
6. **Later, after acceptance:** expose Maya Agent itself as an MCP server; add a native browser/CDP provider only if existing MCP browser connectors fail a required workflow; then consider voice/Whisper/TTS, broader memory/search, extra media backends, MCP Tasks/Apps, and delegation. Keep shell, unrestricted file access, and autonomous delegation out of the default catalog until Windows isolation and a per-action permission model are demonstrated.

### Added acceptance gates

- Validate catalog pins/digests, license and permission display, skill metadata/path/size limits, and prove imported scripts do not run automatically.
- Verify MCP discovery, namespace stability, per-server/per-tool filtering, approval/denial, timeout/cancel, reconnect, and secret redaction using offline fixtures.
- For optional Drakula/Hermes interoperability, verify tool discovery and one approved read-only call in each connector; do not message their agents or restart/stop their services.
- Keep the existing release rule: only after this work and all outstanding Chat, Usage, Broker, media, HF, and gallery acceptance pass, set VERSION=0.0.8, CHANNEL=dev, and publish to dev only.


## Maya Agent plugin catalog and cross-agent integration decision — 2026-12-11

This decision supersedes older dated instructions below that describe installing DeepSeek Harness as a Maya Win-Manager sidecar. “Harness-inspired” now means the native agent loop and interaction concepts only; the standalone Maya Agent must not require Harness, Hermes, Node.js, or Python.

### Verified integration surface

- Project Maya already accepts MCP server configuration, including the common mcpServers shape, and its chat can call configured MCP tools. Its OpenAI-compatible and Responses APIs support streamed function calls, cancellation, and image/video input. Reuse those supported APIs and Maya’s vision path; do not fork or patch the Maya web application. Sources: [Project Maya README](https://github.com/mw00/project-maya/blob/main/README.md), [Maya MCP implementation](https://github.com/mw00/project-maya/blob/main/serve/mcp.py).
- In the current Win-Manager source, Maya Agent exposes built-in web_search and web_fetch. Broker media tools are a separate existing integration. MCP status display reads Maya runtime status; it is not a general Maya Agent MCP client or plugin catalog. Build the client and catalog as explicit future scope rather than claiming they already work.
- Hermes’ current official mcp-serve plugin is an optional stdio MCP server. With --tools it exposes its configured web search/extract, browser, vision, image generation, skills, and TTS tools; terminal, file, code execution, process, Kanban, and delegation tools are excluded. It uses the chosen Hermes profile’s installed providers and credentials, so users who want this connector need their own Hermes install. Do not bundle Hermes or Python into Win-Manager. Sources: [Hermes MCP Serve plugin](https://github.com/NousResearch/hermes-official-plugins/tree/main/mcp-serve), [Hermes tools](https://github.com/NousResearch/hermes-agent/blob/main/website/docs/user-guide/features/tools.md).
- Hermes browser automation runs through Python and CDP. Treat it as an optional connector capability, not a native Windows dependency. A later native CDP adapter is justified only if MCP cannot satisfy an agreed browser workflow. Source: [Hermes browser docs](https://github.com/NousResearch/hermes-agent/blob/main/website/docs/user-guide/features/browser.md).
- A read-only SSH check reached Malkah, but the current SSH identity received Permission denied for /home/daniel/Project_Drakula/Mark_1_Sunrise/drakula-hermes. I therefore could not verify its current branch, commit, source allowlist, or connector readiness. A process snapshot showed Drakula gateway/API/profile processes, Hugging Face MCP processes, and tmux attach clients. I did not inspect conversations, attach to or send anything through tmux, or alter any process. Treat the previously recorded source inventory and commit as historical; do not run a live connector test while these workflows are active.

### Recommended catalog and compatibility design

- Make the Maya Agent Catalog a small, native UI over a declarative manifest. Its entries are built-in Maya Agent tools, optional MCP connector configurations, and portable skills—not arbitrary DLLs, downloaded plugin programs, or another application installer.
- Keep one native C++ MCP client and tool registry. Start with stdio; add Streamable HTTP after stdio discovery, approval, cancellation, timeout, reconnect, and secret-redaction behavior is covered. Import/export the familiar mcpServers configuration. Preserve server-qualified tool names such as mcp__hermes__web_search so tools from different agents cannot collide.
- Offer optional connector templates for a generic MCP server, Hermes mcp-serve, and the Drakula Malkah bridge only after its current endpoint/configuration can be inspected. Connecting must be explicit; never attach to or control a running agent session. Discover each server’s actual tools at connection time and allow the user to enable specific tools.
- Keep core capabilities native where Maya already supplies them: web search/fetch through the configured provider, image/video input through the selected Maya model, and media generation/artifact handling through Broker. Do not add a second vision model or duplicate media runtime just to imitate another agent.
- Add a reviewed in-repository skills library at WinManager/skills using the Agent Skills directory and SKILL.md YAML-frontmatter format. Load descriptions first and instructions only when selected. Keep imported content untrusted; validate names, paths, size, source, license, and digest. Never execute skill scripts automatically. Source: [Agent Skills specification](https://agentskills.io/specification).
- Each catalog entry should show its source/pinned version, publisher/license, platform and prerequisites, capabilities, transport, data/network reach, and required approvals. Store credentials separately from the manifest. Default to Ask before external tool calls; keep logged-in browser access, local/LAN browsing, write tools, shell, process control, and delegation off until explicitly enabled and reviewed.
- MCP is the shared compatibility layer for tools, resources, and prompts over stdio or Streamable HTTP. Keep the first implementation to core MCP; defer Tasks, Apps, a Maya Agent MCP server, TTS/Whisper, native browser/CDP, and broader memory/delegation until the existing chat and permission model are accepted. Sources: [MCP architecture](https://modelcontextprotocol.io/docs/learn/architecture), [MCP transports](https://modelcontextprotocol.io/specification/2026-07-28/basic/transports).

### Updated order and acceptance

1. Finish the current v0.0.7-dev gates first: Maya Agent streaming/reasoning, cancellation and persisted chats; reliable model-driven web search; Chat, Chat Defaults, Usage, and composer visuals; and the remaining Broker, authenticated HF, gallery, and video checks.
2. Add the small native catalog/skills format and an offline-tested stdio MCP client. Verify discovery, schemas, namespacing, per-tool selection, Ask/Deny, cancellation, timeout, reconnect, malformed/oversized metadata, and redaction using local fake servers.
3. Add Streamable HTTP and mcpServers import/export after the stdio path passes. Do not launch arbitrary configured commands without showing them and getting explicit user enablement.
4. Add optional Hermes and Drakula compatibility checks only when the user-configured servers are available and the existing Drakula workflows are idle. Acceptance is tool discovery plus one approved read-only call per connector; never stop/restart, message, or attach to their agent sessions.
5. Keep script execution, arbitrary plugins, shell/file/process tools, autonomous delegation, and broad browser permissions out of the default catalog. If adopted later, they need a separate Windows isolation and consent review.
6. Do not bump early: after all current and added acceptance gates pass, set VERSION=0.0.8 and CHANNEL=dev, update CHANGELOG.md, package, and publish to dev only. Keep beta and main unchanged.


## Live Maya Win-Manager acceptance observation — 2026-12-11

- Read-only Win32 inventory and the visible window agree: one MayaNative window is open on monitor 1 with title Maya 1.2.11 / Win-Manager 0.0.7-dev / Vision ON / 272K. Maya and both Broker processes remain running. I used navigation only; no Start, Stop, Restart, profile switch, update, chat send, or approval action was performed.
- The live Chat Defaults page still exposes a DeepSeek Harness runtime selector and says the pinned Harness runtime is present. This is the current UI behavior, not acceptance of the requested standalone Maya Agent design. The existing chat also contains a pending approval for a second web_fetch request; it was left untouched.
- The live Usage candidate remains labeled Savings. At this screen size it shows totals for saved amount, token count, and request count, one model summary, and editable prices; it does not yet show the requested combined Token Usage history/period view. Keep the Usage requirement open.
- In the captured 1440x960 view, the fixed header stayed above Settings and Chat Defaults content; this observation did not exercise every scroll position or monitor resolution. Do not mark the broader scroll/responsive audit complete.
- Native Maya Agent core, the catalog registry, portable Skills library, and local stdio MCP client are implemented. The chat loop sends inference directly to Maya and executes approved tools inside Win-Manager. Remote Streamable HTTP MCP and a downloadable plugin registry remain open; no active Malkah session was attached.


## Maya Agent source comparison and tool-loop correction — 2026-12-11

- A fresh read-only SSH check reached Daniel's active Drakula checkout at `/home/daniel/Project_Drakula/Mark_1_Sunrise/drakula-hermes`, branch `dev2`, commit `688c32901`, clean at inspection. No process, tmux session, conversation, or file was changed. The MCP bridge contains web search/extract, browser actions and vision, image generation, skills, and TTS. The literal `browser_c` name is absent; the source has names such as `browser_click`, `browser_console`, and `browser_vision`.
- The DeepSeek Harness repository describes an everything-is-a-plugin Cordis architecture and remains a Node/pnpm application in developer preview. Reuse its separation of agent loop, provider, session events, and tool registry; do not copy or ship its runtime. Hermes provides useful optional plugin catalogs, server-qualified MCP tools, per-server selection, and portable skills. Maya Agent remains the single native Win-Manager program.
- Maya Engine's `strata_mcp: true` flag injects configured Engine MCP tools and lets the Engine execute them server-side. The native Maya Agent must own its tool list, approval, execution, and transcript loop, so Agent requests now omit that flag; Direct Maya requests keep the existing behavior.
- The native Broker adapter's streamed tool-call accumulator now accepts the Broker names it advertises. Agent web and Broker requests use a separate cancellable handle. Broker calls publish their MCP request ID; Stop aborts the local wait and sends `notifications/cancelled` so Broker can cancel its media work. Completed model-stream IDs are cleared before tools run to avoid attempting cancellation against a finished Maya request.
- Broker tool descriptions now match Win-Manager behavior: the chat transcript is resubmitted after Broker returns, active KV is not snapshotted, still-image MCP results can be attached when Maya Vision is on, and videos remain in the gallery with optional frame-review text.
- Native regression fixtures passed all eight groups, including the Broker validator, notification payload, and the existing synthetic chat cancellation fixture. An isolated x64 v0.0.7 candidate build succeeded without replacing or signing production binaries. No live Maya API, Broker media generation, or UI action was used.
- The in-repo skills library, local SKILL.md import/selection, native tool registry, and Chat Defaults Agent catalog menu are implemented. Offline stdio MCP covers discovery, namespacing, pagination, cancellation, safe import, and approval gating. All 10 native regression groups passed at builds/native-regressions/maya-agent-architecture-20261211/run-20261211-100202-790-e3749c. Remote Streamable HTTP MCP is the next interoperability gap. Keep browser access and remote Drakula/Hermes connectors opt-in, and never attach to or control their active sessions.
- Still open for 0.0.7-dev: live model-driven search with a configured Tavily key, the real Broker catalog/media handoff, Gallery/video and authenticated Hugging Face checks, and visual acceptance of Chat/Chat Defaults/Usage. The live Manager still holds an unresolved web-fetch approval, so do not close or replace that window as part of this checkpoint. Do not update Maya or promote/push this candidate.


## v0.0.7-dev executable provenance correction — 2026-12-11

- The live window title says Win-Manager 0.0.7-dev, but the process executable is under builds/goal-checks/maya-manager-0.0.6-dev-polish and its embedded FileVersion/ProductVersion are both 0.0.6. SHA-256: 3C7B8CA4FDF8300245E2306E6DF9C315BB4B30F635FCD2A24C15801492274965.
- The isolated native candidate at builds/agent-native-build-tavily-clean-20261211/.build-20261211-074234-652-5f2257/MayaNative.exe has embedded version 0.0.7 and SHA-256 A3FF96BFF09E1D2C3EA6C13E37BAB70627B239B79D9A1E3F52005A5BAE8D36F0. It is not the executable currently displayed.
- Therefore, the visual observations above describe the live 0.0.6 binary and do not accept the native 0.0.7 candidate. Correct the binary/title mismatch, then repeat visual acceptance on the candidate before release. At this check one Manager, Maya, and both Broker processes remained running; no lifecycle control was used.

## Native harness and executable identity checkpoint — 2026-12-11

- [x] Daniel clarified that Maya Win-Manager must own the agent harness in native C++; Drakula/Hermes patterns are references and optional interop, not required installations. User-provided Drakula source location for future read-only compatibility review: `~/Project_Drakula/Mark_1_Sunrise/drakula-hermes/`.
- [x] Fixed the title/About version source: MayaNative reads its own embedded FileVersion and build-channel resource instead of the adjacent checkout's VERSION/CHANNEL files. The build stamps and checks channel metadata for candidate and production outputs.
- [x] Isolated v0.0.7 x64 candidate built at `builds/manager-version-identity-final/.build-20261211-113024-750-1bb8ba`; resource check reports 0.0.7/dev, PE checks pass, and all 9 native regression groups pass at `builds/native-regressions/version-identity/run-20261211-091640-515-526793`.
- [x] Read-only transcript inspection confirms the failed online-search chat had `runtime=harness`, `web_search=false`, no tool calls, no answer ID, and the `.306` exception before output. This proves that chat had no search tool enabled, but does not establish the exception's root cause.
- [ ] The sole open Manager still runs its older 0.0.6 executable. Do not claim live/title acceptance until a replacement is explicitly authorized and visually reviewed. Maya and Broker remain running; no lifecycle action was taken.
- [ ] The earlier .306 chat failed before an answer ID and had web_search=false; its exception root cause is still unproven. No Tavily credential was found, so live model-driven search and its approval path remain unaccepted.
- [ ] Add dual-era Streamable HTTP MCP support and then validate an explicitly configured Drakula/Hermes-compatible connector with a read-only tool. Preserve the no-external-runtime install requirement.
- [ ] Rebuild and visually review the current candidate only when the open chat's pending web-fetch approval can be preserved; keep Maya and both Broker processes running.

## Native Maya Agent no-key search checkpoint — 2026-12-11

This checkpoint supersedes earlier notes that web search is unusable without a Tavily credential. The product direction remains a native C++ Maya Agent: Maya supplies model inference/vision, while Win-Manager owns sessions, streaming, the bounded tool loop, approvals, skills, and MCP/Broker connectors. DeepSeek Harness, Drakula, and Hermes are architecture/interop references; their separate agent runtimes are not required or packaged.

- [x] Added a no-key DuckDuckGo HTML search fallback through WinHTTP. When a Tavily key exists, Tavily remains preferred for search and `web_fetch`; without it, Maya Agent exposes `web_search` only and calls DuckDuckGo. Results are size/time bounded, non-HTTPS result links are discarded, redirects are disabled, and the query is disclosed in the UI/provider copy. DuckDuckGo's HTML page is not a documented search API; an anti-bot challenge or markup change can stop the fallback.
- [x] Added offline parser/schema fixtures for DuckDuckGo result links and snippets, HTML entities, query encoding, unsafe URL rejection, and the no-Tavily tool list. All 11 native regression groups passed at `builds/native-regressions/maya-agent-search-20261211/run-20261211-102743-038-6e6f12`.
- [x] Ran a live native WinHTTP search smoke with the non-sensitive query `Maya Win-Manager native agent MCP`. It returned three HTTPS source links and snippets. This confirms search transport/parser behavior, not a model-driven chat approval turn.
- [x] Built an isolated x64 v0.0.7 candidate at `builds/candidate-maya-agent-search-20261211/.build-20261211-122933-223-82dfa6/MayaNative.exe`; SHA-256 `29B7FD9721F092BBFC733863347A8B589A7B583E7F890C6B9652FBCEFF3C6938`. The build passed PE checks; production executables were not replaced.
- [ ] Restart the sole open Manager onto that candidate and visually check Chat, Chat Defaults, Usage, and the composer. Maya and the two existing Broker processes remain running; no Maya/Broker process was stopped or restarted in this checkpoint.
- [ ] Prove one model-driven `web_search` tool call and approval in the live Manager, then finish the remaining Broker and gallery/HF acceptance gates. Only after every acceptance gate passes, advance to `0.0.8-dev` and publish to `dev` only.
- [ ] Streamable HTTP MCP and a live read-only Drakula/Hermes connector call remain future acceptance work. This turn's SSH probe could not resolve the Malkah host, so no remote session or connector was touched.

## Maya Agent architecture decision - 2026-12-11

Daniel confirmed that Maya Win-Manager should provide its own native agent harness over Maya inference. The product feature is **Maya Agent**; DeepSeek Harness, Drakula, and Hermes are design and interoperability references, not installed or packaged runtimes.

- Reuse the DeepSeek Harness separation of model provider, session/event loop, tool registry, and bounded execution rounds. Win-Manager owns those pieces in C++ and sends inference to the selected Maya model.
- Reuse Drakula/Hermes patterns for namespaced MCP tools, per-connector enablement, portable `SKILL.md` skills, and catalog-style discovery. Skills and remote tool results are untrusted; they never grant permission.
- Keep native built-ins for web search/fetch, Maya Broker media tools, and skill lookup. The existing MCP stdio connector path is the interoperability baseline. Remote Streamable HTTP MCP and browser-control plugins remain separate opt-in follow-up work until a safe Windows-native transport and live compatibility fixture are available.
- Do not copy upstream runtimes, add Node/Python dependencies, attach to Drakula's active sessions, or change Maya Engine for this feature. Maya remains the inference and optional image-vision backend.
- Acceptance for this slice: clean package runs without DeepSeek Harness/Node/Hermes; user can choose Direct Maya or Maya Agent; tool schemas, streamed tool calls, user approvals, cancellations, skills, search, MCP namespacing, and Broker tool gating pass native fixtures; the live manager is visibly the candidate build.

## Native Agent and Broker verification checkpoint - 2026-12-11

- All 11 native Win-Manager regression groups passed at `builds/native-regressions/maya-agent-review-retry-20261211/run-20261211-104337-789-12e44f`. This covers the Agent catalog/runtime migration, streamed chat, web tools, MCP stdio fixtures, settings, and responsive window geometry.
- A current x64 v0.0.7 candidate built at `builds/candidate-maya-agent-mixed-check-20261211/.build-20261211-124502-651-60b43a`; PE checks passed and no production binaries were replaced. It was signed as an isolated pair with the local trusted publisher certificate under `builds/candidate-maya-agent-signed-local-20261211T105802914Z`; local Authenticode verification passed. This certificate has no timestamp and is not a public CA identity.
- All 17 offline Broker smoke targets passed at `builds/Broker/tests/maya-agent-continuation-20261211/offline-smokes-20261211-110353-205-398d88`, including Hugging Face policy/integrity, gallery image/video handling, vision payload validation, MCP cancellation, and lifecycle policy. The tests used synthetic fixtures and did not connect to port 8082 or start a model backend.
- The only Manager window was the older 0.0.6 executable. After its authorized close, Windows blocked both candidate launches in its application-reputation path. CUA returned `GetCursorPos: Access is denied`; no prompt window was exposed, so the authorized Run Anyway action could not be completed. No bypass or Defender setting change was attempted. A manual local approval is still needed before the signed candidate can be opened and visually accepted.
- Maya PID 35788 and Broker PIDs 37024/30244 remain running with the same model and command lines; no engine/Broker lifecycle action was taken. Do not mark visual, model-driven web search, or live Broker/media/HF/gallery acceptance complete yet. Do not advance version or push until those gates pass.
- The read-only SSH attempt to the user-provided Drakula host path was refused; the earlier same-day source comparison remains the latest available evidence. No Drakula process, session, or remote file was touched.

## Maya Agent ecosystem architecture and expansion - 2026-12-11

Daniel confirmed the target: Maya Win-Manager owns a standalone native Maya Agent harness. Maya Engine supplies selected-model inference and optional vision; it is not itself the agent harness. Drakula and Hermes remain optional interoperability targets, not prerequisites or processes that Maya Win-Manager launches.

### Research decision

- DeepSeek Harness separates the agent spine into sessions/history, prompt assembly, tool registry, agent events, and a swappable loop. Adopt those boundaries in native C++; do not bundle its Node packages.
- Hermes demonstrates a broad capability surface assembled from built-in toolsets, MCP servers, plugins, and portable skills. Adopt progressive discovery and capability gating rather than copying Hermes' Python runtime or every tool.
- Use one Maya Agent catalog for built-ins, installed skills, and configured MCP connectors. Keep source identity as `mcp__<server>__<tool>`; display origin, readiness, required credentials, and approval behavior. The current native menu is a first catalog slice, not a marketplace.
- Treat skills as task guidance, not executable plugins or permission grants. Keep the current SKILL.md-only import behavior for now; never execute skill scripts or linked resources implicitly.
- The current MCP import/config path targets stdio programs that are installed native executables. Add Streamable HTTP as a later opt-in transport for remote Drakula/Hermes-compatible servers, with TLS validation, credential storage, timeouts, cancellation, and explicit server trust. Do not silently connect to Daniel's live Drakula Agent.
- Keep web search/fetch as first-party Maya Agent tools. Use Maya Vision by attaching images to Maya inference when available; offer external vision only through a separately configured MCP provider. Keep Broker media tools gated by Broker readiness and per-call approval.

### Work sequence

1. Finish v0.0.7-dev acceptance: native Maya Agent chat, streamed reasoning/answer, cancellation, saved chat, per-tool approval, actual web search, correct settings/catalog UI, and regression coverage. Keep Direct Maya chat as a separate user choice.
2. For the next development slice, turn the existing menu into a proper catalog view with categories for Built-in, Skills, MCP, and Broker; make enablement and prerequisites obvious and keep tool namespaced identity stable.
3. Add Streamable HTTP MCP only after the native stdio lifecycle and approval path pass acceptance. Test against a local deterministic fixture first; only connect to a real remote Drakula/Hermes connector with a configured endpoint and Daniel's explicit request.
4. Add a curated skills index only after the local catalog is stable. Downloaded skills must show source/license and integrity details, remain disabled until enabled, and load instructions progressively. Import/export the standard SKILL.md folder shape so compatible skills can be shared.
5. Add browser-control connectors as optional MCP tools. A first-party Windows browser backend is a later project requiring a clear profile/session permission boundary; do not imply that ordinary Maya image vision can control a browser.
6. Consider voice, long-term memory, delegation, scheduling, and code execution later. They are separate capabilities with distinct privacy and lifecycle risks, not automatic features of a chat/tool loop.

### Compatibility and current limits

- Provide MCP config import/export where the transport and credential model can be represented safely. Preserve server-qualified tool identity and show unsupported fields instead of silently dropping them.
- Keep plugin discovery separate from plugin execution. No arbitrary downloaded DLLs, scripts, shell commands, or marketplace code will run as part of the core native Manager.
- The requested Drakula checkout `~/Project_Drakula/Mark_1_Sunrise/drakula-hermes/` is not present at the Windows `Y:` mapping checked this turn, and the Malkah read-only source probe remains unavailable. No Drakula process, session, or remote file was touched; the compatibility design currently relies on the earlier source comparison plus official DeepSeek Harness/Hermes/MCP/Agent Skills documentation.

References: [DeepSeek Harness core package map](https://github.com/deepseek-ai/deepseek-harness/blob/master/packages/core/README.md), [Hermes tool reference](https://hermesagent.com/docs/reference/tools-reference), [Hermes MCP import and connector docs](https://github.com/NousResearch/hermes-agent/blob/main/website/docs/user-guide/features/mcp.md), [Agent Skills format](https://agentskills.io/specification), and [MCP Streamable HTTP transport](https://github.com/modelcontextprotocol/modelcontextprotocol/blob/main/docs/specification/2026-07-28/basic/transports/streamable-http.mdx).
## Native Maya Agent architecture and Broker acceptance update - 2026-12-11

Daniel reaffirmed the product boundary: Maya Win-Manager owns a native Maya Agent harness in the same C++ application. Maya Engine provides the selected model's inference and optional image input. DeepSeek Harness, Drakula, and Hermes supply design and interoperability ideas; their agent runtimes are not a required middle layer, and model requests are sent directly from Maya Agent to Maya Engine.

- Current first-party tool path includes web search, page extraction when Tavily is configured, Maya Vision through Maya's image input, Broker media tools when Broker is ready, portable SKILL.md instructions, and optional stdio MCP connectors. Tool execution and approvals remain in Maya Win-Manager.
- The Agent Tools popup is the first native catalog slice, not a downloadable plugin marketplace. Catalog growth should add reviewed capability metadata and clear permissions without installing arbitrary scripts or runtimes. Streamable HTTP MCP and a curated skills index remain follow-up work.
- The native regression suite passed all 11 groups at builds/native-regressions/run-20261211-112517-075-991b32. The Broker offline suite passed all 17 targets at builds/Broker/tests/offline-smokes-20261211-112632-035-6b84bd.
- The bounded live Broker media acceptance passed with Maya Engine 1.2.11 and the Abliterated DeepSeek profile. Maya unloaded while the media process ran; GPU use dropped by 13,642 MiB, one 512x512 gallery artifact was created, the same model returned, and Maya was idle with queue 0, Broker ready, and media lease false. The artifact was visually inspected: Broker/gallery/artifact-EFA2716932A14DCDA6A7004846C7624C.png (SHA256 104dc0b654286246a57eee675be659c6e3622552754644b85af023fd72d481c1).
- Authenticated Hugging Face account listing, repository tree lookup, and a 2.45 MB safetensors download passed. The file hash matched the Hub revision metadata and local integrity record; no token value was printed or included in command arguments.
- After model restoration, Maya's sampled working set was about 53.9 GiB with about 52 GiB of physical memory available. The API was idle and GPU allocation was back near the pre-handoff level. The exact reason for the higher resident set is not established; no cache setting was changed.
- Current live status remains healthy: Maya 1.2.11, selected Abliterated model, images enabled, busy false, queue 0; Broker ready with media lease false.
- Visual acceptance is still open. The desktop has no Maya Win-Manager window. Explorer accessibility is unavailable to Computer Use and the prior Explorer launch attempt hit an input-access denial; no security prompt was bypassed and no shell launch was attempted. Therefore Chat/Chat Defaults/Usage/composer/gallery UI review and a model-driven web-search approval turn remain unverified. Keep VERSION at 0.0.7/CHANNEL dev and do not publish or advance until those gates pass.

## Native transcript redraw checkpoint - 2026-12-11

- [x] Wrapped `RenderChat` transcript rebuilds in a Win32 redraw guard so Rich Edit does not paint the cleared intermediate transcript. Existing scroll-follow and selection restoration logic is unchanged; hidden controls retain their visibility state.
- [x] Verified the source backup at `backups/MayaNative.cpp.before-render-chat-redraw-20261211T120902178Z-94b12dcd.bak` (SHA-256 `FEB06CE9F14CA6FDA98EABF12FB9EE50BD78E7DEAF8098569A8F23218AE9870A`).
- [x] Built isolated x64 v0.0.7/dev candidate `builds/candidate-transcript-redraw-20261211-1209/.build-20261211-141041-758-53a168/MayaNative.exe`; PE checks passed, SHA-256 `B78FA1EC8B57C02236DA3E7BDFFDD7E3DA6DEC2016570C51E432A10259DC36BC`. Production binaries were not replaced or launched.
- [x] All 11 native regression groups passed at `builds/native-regressions/run-20261211-121201-019-0387cb`.
- [ ] Visual acceptance remains open. A fresh process read found Maya and the two Broker processes running, but no MayaNative Manager process; the prior CUA launch attempt returned `GetCursorPos failed: Access is denied`. No launch workaround or Maya/Broker lifecycle action was attempted.

## Maya Agent ecosystem integration priorities - 2026-12-11

Daniel reaffirmed that the goal is a capable agent experience built into Maya Win-Manager. Maya Engine remains the direct model and vision provider; users should not need to route requests through DeepSeek Harness, Drakula, or Hermes.

### Integrate in Maya Agent

- Keep the native C++ turn loop, session history, tool registry, streaming, approvals, cancellation, and Maya API client as the core. DeepSeek Harness documents a similar separation of sessions, prompt assembly, tools, agent events, and loop; borrow those boundaries, not its Node runtime.
- Grow the existing Agent catalog into one discoverable list for built-ins, Skills, MCP connectors, and Broker capabilities. Each entry should state its source, readiness, prerequisites, data sent, and approval behavior. Keep the model-facing MCP name `mcp__<server>__<tool>` stable.
- Preserve the portable `skills/` library. Add an optional curated index later with repository, version, license, and integrity metadata. Use the Agent Skills directory/frontmatter format and progressive loading, but do not execute skill scripts or automatically copy assets/references.
- Treat a portable plugin package as a reviewed manifest that may contribute SKILL.md instructions and MCP server declarations. Install disabled, validate component paths and server configuration, keep credentials in Windows Credential Manager, and ask before enabling. Do not load downloaded DLLs or scripts into the Manager.
- Keep Maya Vision native: attach the user's image to the selected Maya model when Maya reports vision available. An external vision connector may be offered through MCP, but must be an explicit capability with its own provider and disclosure.
- Use optional MCP connectors for Drakula/Hermes browser, vision, image generation, and TTS where a compatible server actually exposes those tools. Do not claim that `browser_c` exists by that literal name; the inspected Drakula snapshot exposed browser actions under names such as `browser_click`, `browser_console`, and `browser_vision`.

### Sequence and boundaries

1. Finish v0.0.7-dev acceptance before changing the version or publishing: repair the failed chat path, prove model-driven web search and approval, visually review the current build, and close the remaining Broker/HF/gallery checks.
2. Make the native catalog readable and useful, then add a small, explicit portable-plugin import format based on `plugin.json`, `skills/`, and `mcp.json`. Import only supported fields; report unsupported fields instead of silently ignoring them.
3. Add Streamable HTTP MCP as an optional connector after stdio lifecycle/approval tests are accepted. Start with a local deterministic server fixture; only test Drakula/Hermes after Daniel provides/reaffirms a reachable endpoint and no live agent session is affected. Validate TLS, redirects, timeouts, cancellation, credential handling, and per-call approval.
4. Add a curated skills index after the importer/catalog is stable. Show provenance and license, pin downloaded content by revision/hash, and leave new skills disabled until the user enables them.
5. Add browser control through an isolated optional connector before considering a native browser backend. Do not attach automation to Daniel's normal browser profile or treat image vision as browser control.
6. Defer voice, persistent memory, delegation, scheduled work, shell/filesystem/code execution, and automatic plugin installation. Each needs its own Windows permission boundary and acceptance tests; none is required to make Maya Agent a useful chat/research agent.

### Research basis

- [DeepSeek Harness core package map](https://github.com/deepseek-ai/deepseek-harness/blob/master/packages/core/README.md) separates sessions/history, prompt assembly, guarded tools, agent events, and the swappable loop.
- [Hermes plugin documentation](https://hermesagent.com/docs/developer-guide/plugins) documents portable packages containing `plugin.json`, `skills/`, and `mcp.json`, and warns that the portable format itself does not define trust or permissions. Reuse its package/catalog ergonomics only with Maya's stricter disabled-by-default approval model.
- [Hermes tool-search documentation](https://hermesagent.com/docs/user-guide/features/tool-search) uses progressive disclosure to avoid sending large plugin/MCP schemas on every turn. Consider native tool search only if the catalog grows enough to consume meaningful context.
- [Agent Skills specification](https://agentskills.io/specification) defines a portable folder centered on `SKILL.md`, with optional scripts, references, and assets. Maya's current safe subset reads only skill instructions; retain that boundary until each optional resource type has a separate policy.
- [MCP Streamable HTTP specification](https://github.com/modelcontextprotocol/modelcontextprotocol/blob/main/docs/specification/2026-07-28/basic/transports/streamable-http.mdx) is the compatibility target for remote connectors. Support for older MCP variants must be explicit and fixture-tested, not guessed from a server URL.

- This is a roadmap update only. No Drakula process/session was attached or changed; no Maya or Broker process was stopped, restarted, or modified. The supplied Drakula source path remains the read-only compatibility target for the next reachable source review.

## Native Maya Agent continuation checkpoint - 2026-12-11

Daniel confirmed the product boundary again: Maya Agent is a built-in native Win-Manager harness that calls Maya directly. It may borrow DeepSeek Harness session/tool-loop boundaries and Hermes/Drakula plugin, skill, and browser patterns, but users must not need a separate Harness, Hermes, or Drakula runtime installed.

- [x] Rebuilt the production x64 Win-Manager v0.0.7 binaries from the current `dev` worktree. Authenticode verifies both files with the local publisher certificate `CN=Maya Win-Manager Local Publisher`; this is local-signing evidence, not public trust/reputation.
- [x] Verified production SHA-256: `MayaNative.exe` `24DBB7EE5FB71A209F50FDFDD3BFEEBEB55FDE1FB5E72B81022C66B3725363FA`; `MayaManagerWorker.exe` `FF28E4AF44161C2C658FD0AEBBCADA84AE441B4F57B331FCF120AEA83FFCD709`. Both report file/product version `0.0.7`; the build script preserved the replaced binaries in the external `_codex-backups` folder.
- [x] Native regression suite passed all 11 groups at `builds/native-regressions/goal-check-20261211/run-20261211-123603-180-412235`; Broker offline suite passed all 17 targets at `builds/Broker/tests/goal-check-20261211/offline-smokes-20261211-123808-076-bca076`.
- [x] `git diff --check` reported no whitespace errors. Its output only included Git's configured LF-to-CRLF notices.
- [x] Process snapshots before and after the build showed Maya PID `16268` and Broker PIDs `37024` and `30244` still running. No Maya or Broker lifecycle action was taken.
- [ ] Visual acceptance remains open. No `MayaNative.exe` window/process was present after the build. Computer Use could not launch the app (`GetCursorPos failed: Access is denied`); no shell launch workaround was attempted. Chat, Chat Defaults, Usage/composer, and gallery must still be visually reviewed, with one Manager window left open.
- [ ] Model-driven web-search approval has not been re-run in the rebuilt Manager. Do not spend Maya's single inference slot until a read-only check confirms no user request is active.
- Keep `VERSION=0.0.7` and `CHANNEL=dev`; do not commit, push, tag, or publish until the open visual and live acceptance gates pass.

## Native Maya Agent web-search smoke and UI access status - 2026-12-11

- [x] Rebuilt and ran the current native x64 regression suite: all 11 groups passed at `builds/native-regressions/agentic-continuation-20261211/run-20261211-131229-687-638722`.
- [x] Ran `maya_agent_web_tests.exe --live` from that build. The exact WinHTTP DuckDuckGo implementation returned three parsed HTTPS sources; its fixtures also passed. No model request or Maya lifecycle action was part of this test.
- [x] With Maya confirmed idle (`active=0`, `queued=0`) before and after, made one bounded OpenAI-compatible smoke using the loaded Abliterated model, `tool_choice=auto`, and the same `web_search` schema used by Maya Agent. The model chose `web_search`, issued a relevant query, received five live results, and returned a source-linked answer. The smoke's 192-token output cap truncated the final answer; it proves the model/API/search round trip, not the Win-Manager approval UI.
- [ ] Visual acceptance and a real Maya Agent chat/approval turn remain open. Process inventory and Computer Use show no MayaNative window. The permitted Computer Use launch attempt failed with `GetCursorPos failed: Access is denied`; no terminal/shell launch workaround was used. Keep Maya and both Broker processes as-is, and leave the Manager window requirement open until the UI can be opened through Computer Use.
- The requested architecture remains one standalone native C++ Maya Agent that calls Maya directly. DeepSeek Harness, Drakula, and Hermes are architecture/format references; optional interoperability uses skills and MCP connectors under Maya's own approval policy, never a required external Harness/Node/Python runtime. Keep version `0.0.7-dev` on `dev`; no commit, push, tag, or release was made.

## Maya Agent ecosystem research update - 2026-12-11

Daniel clarified that Maya Agent should grow into Win-Manager's own practical agent harness. It must call Maya Engine directly and remain usable without DeepSeek Harness, Drakula, Hermes, Node, or Python installed. Their architecture and capability conventions are references; compatibility is optional and should use portable interfaces where possible.

### Findings and design choices

- DeepSeek Harness is explicitly an everything-is-a-plugin system built on Cordis. Its architecture separates durable session events, prompt/schema assembly, tool registration and guarded execution, the model adapter, and the turn loop. Its official README also calls the project a developer preview with breaking changes and lists MIT licensing. Maya Agent should keep these seams in native C++ rather than depend on the fast-changing Node runtime or copy its package tree.
- Hermes demonstrates useful capability grouping: built-in toolsets, MCP connectors, portable skills, and optional plugins can be discovered and enabled independently. Borrow this catalog and progressive-disclosure pattern; do not make Maya users install Hermes or import its Python runtime.
- MCP is the narrowest compatibility boundary for external tools. Maya Agent should preserve server-qualified tool identity, discover actual schemas, handle structured and multimodal result blocks, and keep user-visible approval for calls. The existence of a browser capability must be learned from the connected server's tools, not assumed from a name such as `browser_c`.
- Agent Skills is the portable instruction format. Maya can import the `SKILL.md` subset and load instructions on demand. A skill is untrusted text; optional scripts, assets, and references are not executable authority and should not be run or loaded implicitly.

### Updated roadmap

1. **Finish v0.0.7-dev first.** Complete Manager visual acceptance and the real in-app Maya Agent search/approval turn, plus the outstanding Broker/gallery acceptance. Keep the existing direct Maya chat choice. No version advance or publication while these gates are open.
2. **Next: Maya Agent capability catalog.** Extend the current built-in/Skills/MCP/Broker list into a user-facing catalog with category, maintainer/source, version or revision, license, required credentials, readiness, data sent, and approval impact. The catalog is for discovery/configuration; install and enable are separate user actions. Pin imported content by revision/hash and show unsupported manifest fields instead of silently dropping them.
3. **Portable package format.** Start with metadata plus `skills/` and MCP declarations. Import skills as disabled instructions. Only launch a configured MCP process after the user explicitly enables that connector; validate its executable path, environment-variable names, and server identity. Never load arbitrary downloaded DLLs or scripts into MayaNative.
4. **Remote interoperability.** After stdio and approval fixtures pass, add optional Streamable HTTP MCP with TLS validation, credential storage, bounded redirects/timeouts, cancellation, and explicit trust. Use a local fixture before connecting to any Drakula or Hermes endpoint. Offer MCP import/export and disclose unsupported vendor-specific fields.
5. **Capability additions by value and risk.** First expose already-compatible browser, external vision, image generation, and speech tools when a configured MCP server actually provides them. Keep Maya's own image input as the default vision path and Broker media as a separately gated capability. Consider a Maya-owned browser backend only later, with an isolated profile and explicit navigation/login boundaries. Defer shell/code execution, filesystem mutation, persistent memory, delegation, scheduling, and voice until each has a distinct sandbox, consent flow, and acceptance suite.

### Research references

- DeepSeek Harness [README](https://github.com/deepseek-ai/deepseek-harness) and [architecture](https://github.com/deepseek-ai/deepseek-harness/blob/master/docs/architecture.md).
- Hermes Agent [tools](https://github.com/NousResearch/hermes-agent/blob/main/website/docs/user-guide/features/tools.md), [plugins](https://github.com/NousResearch/hermes-agent/blob/main/website/docs/user-guide/features/plugins.md), and [plugin catalog](https://github.com/NousResearch/hermes-agent/blob/main/website/docs/user-guide/features/plugin-catalog.md).
- [Agent Skills specification](https://agentskills.io/specification).
- MCP [tool safety and approval guidance](https://github.com/modelcontextprotocol/modelcontextprotocol/blob/main/docs/specification/2025-11-25/server/tools.mdx) and [Streamable HTTP transport](https://github.com/modelcontextprotocol/modelcontextprotocol/blob/main/docs/specification/2025-11-25/basic/transports.mdx).

Read-only inspection of `~/Project_Drakula/Mark_1_Sunrise/drakula-hermes/` succeeded through the `daniel-malkah` SSH profile. The checkout was clean on branch `dev2` at `688c32901`. Its README describes this tree as a Drakula backend/runtime fork while naming a different active backend workspace, so this checkout is treated only as an architecture reference. Its stdio MCP server exposes a deliberate subset: web search/extract, browser navigation/actions/vision, image generation, skills, text-to-speech, and selected Kanban operations. It deliberately omits shell/filesystem tools and agent-loop-only delegation/memory tools because a stateless MCP call cannot safely dispatch them. Browser implementations use a provider interface and plugin metadata rather than one fixed browser backend. This reinforces an MCP-first adapter boundary and capability-by-capability opt-in; it does not justify importing the Python runtime or claiming that every Drakula tool can be used as a stateless MCP tool. No agent session, remote service, or checkout contents were modified. Maya and Broker remain untouched; the current open gates and `0.0.7-dev` version remain unchanged.

## Native MCP null-event rendering fix - 2026-12-11

- [x] Both stream consumers now enqueue `strata_mcp` only when the payload is a JSON object; `null` placeholders are discarded before they reach the transcript renderer.
- [x] `McpProgressText`, `McpCompactText`, and `McpSavedText` return safely for non-object records, and `AppendToolSummary` skips malformed tool records before reading fields.
- [x] Added regression fixtures for null frames, missing MCP fields, a valid tool-call event, and null renderer inputs. All 11 native regression groups passed at `builds/native-regressions/null-mcp-guard/run-20261211-135950-366-4331a3`.
- [x] Isolated x64 candidate build passed at `builds/candidate-null-mcp-guard/.build-20261211-160219-796-d9b11f`. Production v0.0.7 binaries were then rebuilt from the same source, locally signed, and replaced only after verified backups at `C:\Users\Daniel\Documents\Maya-XS\_codex-backups\WinManager-build-20261211-160535-254-0df919`.
- [x] The replacement did not touch Maya or either Broker. Maya PID `16268` and Broker PIDs `37024` and `30244` remained unchanged; production binary hashes were unchanged during candidate-only compilation and updated after the authorized Manager build.
- [ ] Visual and in-app live acceptance remain open. No Manager window was present in the desktop app inventory; the Explorer launch attempt returned `GetCursorPos failed: Access is denied`. No shell launch workaround was used. Keep the Manager requirement open and leave Maya/Broker running.
- Keep `VERSION=0.0.7` and `CHANNEL=dev`; do not commit, push, tag, or publish before the open acceptance gates pass.

## Native Maya Agent labels and candidate revalidation - 2026-12-11

- Daniel reaffirmed that the product should combine useful DeepSeek Harness, Drakula, and Hermes patterns while remaining a standalone Maya Win-Manager feature. Keep the native C++ Maya Agent loop, shared tool approval, portable `SKILL.md` support, and optional MCP interoperability; do not require or bundle the other agents' runtimes. Drakula's reference checkout remains `~/Project_Drakula/Mark_1_Sunrise/drakula-hermes/` on Malkah; do not attach to its live agent session.
- Updated the visible Agent-mode and user-question strings to say **Maya Agent**, and persist the canonical `maya-agent` runtime value while continuing to accept older `harness` aliases.
- Rebuilt an isolated candidate at `builds/maya-agent-native-candidate-20261211-164207-062-82762ca8/.build-20261211-164207-197-2d3f05`. Both executables are x64, report v0.0.7/dev, and are unsigned; the build passed its no-browser-runtime PE checks. Manager SHA-256: `8319D25C6DCCB7A19E0CB98F26DF764C1DE775C7C2A812AB72DC51654364BE52`; Worker SHA-256: `56182BB7592457483D2B392F36C31F13207780B617AAD04C6447273C8D58927E`. Production binaries were not replaced and the candidate was not launched.
- All 11 native regression groups passed at `builds/native-regressions/run-20261211-144638-296-fe4963`; `git diff --check` passed.
- Read-only process check found Maya PID `16268` and Broker PIDs `30244` and `37024` still running. No Maya Win-Manager window appeared in the desktop app inventory; Computer Use returned no launchable target after its earlier `GetCursorPos failed: Access is denied`. Do not switch to a shell launch workaround. Visual Manager acceptance remains open; Maya and Broker remain untouched.
- Keep `VERSION=0.0.7` and `CHANNEL=dev`; no commit, push, tag, release bump, or publication until visual and remaining live acceptance gates pass.

## Separate Maya Agent Skill import and enablement - 2026-12-11

- [x] Local skill import now copies the validated `SKILL.md` into per-user Maya data without adding the skill to the enabled selection. The new entry appears off in the Agent tools catalog; users explicitly enable it there. Existing enabled skills are unchanged.
- Updated `skills/README.md` to document the separate import and enable actions, the one-file copy behavior, and the approval required before loading full skill instructions.
- Isolated x64 v0.0.7/dev candidate built at `builds/maya-agent-skills-candidate-20261211-165345-955-43a9f9f3/.build-20261211-165346-088-210b02`. Build PE checks passed; production executables were not replaced and the candidate was not launched.
- All 11 native regression groups passed at `builds/native-regressions/run-20261211-145448-673-101042`. Visual confirmation of the skill menu still depends on a targetable Manager window.

## Remote MCP transport research and Manager window recheck - 2026-12-11

- The current official MCP revision (`2026-07-28`) changes Streamable HTTP: clients POST each JSON-RPC message to one endpoint, accept JSON or request-scoped SSE, carry protocol metadata on each request, and cancel by closing the response stream. It removes the older GET event stream and protocol sessions. A dual-era client needs version detection and explicit fallback for `2025-11-25` session-based HTTP and, if desired, deprecated `2024-11-05` HTTP+SSE. Implement this as a separate native transport after stdio; do not assume the previous SSE/session design is current.
- Source: [MCP Streamable HTTP specification](https://modelcontextprotocol.io/specification/2026-07-28/basic/transports/streamable-http), [MCP protocol versioning](https://modelcontextprotocol.io/specification/2026-07-28/basic/versioning). This research changes the transport design; no remote MCP client code has been added yet.
- Read-only recheck found one already-running `MayaNative.exe` PID `31844` from `builds/candidate-maya-agent-signed-local-20261211T105802914Z`, with the v0.0.7-dev title. Its desktop window was visible on Chat and captured without input. The Computer Use window object does not expose monitor placement, so no page navigation or click was performed; do not assume which display it occupies.
- Maya PID `16268` and Broker PIDs `30244` and `37024` remained running. This Manager process appeared independently of the current isolated build; it was not launched or replaced by this work. Preserve it as the single open window.

## Maya Agent research follow-up and web-search resilience - 2026-12-11

- DeepSeek Harness describes a plugin-composed agent with a session/tool registry, guarded execution pipeline, and an explicit model/loop seam. Its current upstream README labels it developer preview and warns of breaking changes. Maya adopts those boundaries in native C++ without shipping or requiring its runtime.
- Hermes separates core toolsets from optional plugins and exposes a reviewed plugin catalog; Agent Skills uses portable folders with a required `SKILL.md`. Maya already imports Skills as disabled instructions and MCP connectors as disabled, out-of-process tools. The product direction is a curated Maya Agent catalog that installs declarative Skills/MCP packages, pins revisions and hashes, records license and permissions, and leaves each connector disabled until the user enables it. Do not load downloaded DLLs or scripts into MayaNative.
- Compatibility target: standard MCP import/export and Agent Skills, not private DeepSeek/Hermes/Drakula runtime configuration. Add current Streamable HTTP MCP (2026-07-28) with explicit compatibility handling for older session-based Streamable HTTP where needed. Do not attach to Drakula's live agent session. Reference checkout path on Malkah: `~/Project_Drakula/Mark_1_Sunrise/drakula-hermes/`.
- Sources checked 2026-12-11: [DeepSeek Harness README](https://github.com/deepseek-ai/deepseek-harness), [DeepSeek Harness architecture](https://github.com/deepseek-ai/deepseek-harness/blob/master/docs/architecture.md), [Hermes plugin catalog](https://github.com/NousResearch/hermes-agent/blob/main/website/docs/user-guide/features/plugin-catalog.md), [Hermes tools](https://github.com/NousResearch/hermes-agent/blob/main/website/docs/user-guide/features/tools.md), [Agent Skills specification](https://agentskills.io/specification), and [MCP Streamable HTTP specification](https://modelcontextprotocol.io/specification/2026-07-28/basic/transports/streamable-http).
- Live Chat exposed a concrete search reliability gap: with Tavily configured, source called Tavily only; the fallback to DuckDuckGo ran only when no Tavily key existed. The visible tool trace showed Tavily HTTP 429. GitHub API fetch subsequently succeeded, but that did not prove the configured search tool was resilient.
- Source now falls back to native DuckDuckGo when Tavily errors, returns malformed/empty results, or is rate-limited; it reports the primary failure and identifies the provider used. If both providers fail, both errors are retained. A cancelled request does not start fallback. Regression coverage was added for primary success, Tavily 429 fallback, dual failure, and cancellation; run the suite and build an isolated x64 candidate before considering production replacement.
- One existing Manager window is visible on Chat and reports `Running: Maya + Broker`; Maya PID `16268` and Broker PIDs `30244` and `37024` were unchanged in the read-only check. The Computer Use window API does not expose its monitor index. No controls were clicked because the current display could not be proven to be monitor 1 or 3. Preserve the window and runtime.
- [x] All 11 native regression groups passed, including the new primary-success, Tavily HTTP 429 fallback, dual-provider failure, and cancelled-search cases. A direct live DuckDuckGo provider test returned three HTTPS results with titles/snippets and completed successfully.
- [x] Isolated x64 candidate built at `builds/candidate-maya-agent-search-fallback-20261211-171706-214/.build-20261211-171706-342-a2d355`; PE checks passed and both binaries report product/version 0.0.7/dev. MayaNative SHA-256 `6026D848085EA3F2AD71AB24732C57171EBEF84FE5C538A5A8EDB9996A27A80B`; Worker SHA-256 `9CD1907F2527354EF89059B39DD699C07C16EF114DCFA47A63660F66AD1995AB`. Candidate-only build did not replace production files or launch a second Manager.
- [x] Post-build read-only process check still found Maya PID `16268`, Broker PIDs `30244` and `37024`, and the same open Manager PID `31844`.
- [ ] Perform an in-app search regression after the candidate is targetable on monitor 1 or 3; verify tool approval, Tavily failure fallback, result provenance, citations, cancellation, and live streaming.
- [ ] Continue remaining Chat Defaults, Usage, composer, video/gallery, Broker, skills, and remote MCP acceptance gates. Keep `VERSION=0.0.7` and `CHANNEL=dev`; do not publish until the entire v0.0.7-dev checklist is proven.

## Maya Agent compatibility follow-up — 2026-12-11

### User clarification and current implementation evidence

- The product goal is a standalone native Maya Agent harness inside Maya Win-Manager. Maya Engine serves the selected model; the Manager owns the agent loop, streaming, session mapping, tool catalog, approvals, cancellation and connectors. DeepSeek Harness, Drakula and Hermes are architectural references and optional interoperability targets. Their agent runtimes must not be required, launched or bundled for ordinary Maya Agent chat.
- Read-only inspection of the open v0.0.7-dev Manager found no child process under MayaNative.exe, and its running directory contains only MayaNative.exe and MayaManagerWorker.exe. The production request loop in `src/native/MayaNative.cpp` builds native tool schemas, calls Maya through `MayaHttp::Stream`, and dispatches approved built-in/MCP tools in C++. `package-release.ps1` verifies the archive does not ship a DeepSeek Harness or Node runtime. No Manager or Maya restart was performed.
- Some internal state names and historical chat records still use `harness_*` fields and `harness_tool` metadata for migration compatibility. Treat that as legacy naming, not a runtime dependency; new user-facing identity remains **Maya Agent**. Preserve existing chat data while reducing this naming in new UI and records.

### Fresh ecosystem evidence

- Read-only Malkah checkout: `/home/daniel/Project_Drakula/Mark_1_Sunrise/drakula-hermes`, branch `dev2`, HEAD `688c32901`, clean at inspection. No tmux session was attached and no connector request was sent. Its `agent/transports/drakula_tools_mcp_server.py` exposes an explicit subset through stdio MCP: web search/extraction; browser navigation, click/type/press, snapshot, scroll, back, image retrieval, console and vision; vision analysis; image generation; skill view/list; TTS; and gated Kanban operations. It deliberately does not expose shell or general file editing. The source says delegation, memory, cross-session search and todo need Drakula's live agent-loop context and are not available through that stateless MCP bridge. The exact identifier `browser_c` is absent from this allowlist; use the actual published tool names or identify the intended adapter before adding one.
- Hermes' current tool documentation describes namespaced MCP tools, per-server tool filtering/toolsets, browser tool groups and plugins; its skill authoring uses the portable `SKILL.md` form. Reuse those stable interfaces and capability separation, not the Hermes Python runtime or internal plugin loader.
- DeepSeek Harness contributes the useful product pattern: small composable tools/plugins, a single session-aware orchestration loop and progressively discovered capabilities. Its Cordis/JavaScript plugin runtime is not part of Maya Win-Manager.
- The open Agent Skills format is a folder with `SKILL.md` metadata/instructions and optional resources. Maya's current importer intentionally copies only `SKILL.md`; references/assets and executable scripts are not yet imported. Add read-only references later with path/size bounds. Never auto-run skill scripts.

### Updated integration sequence

1. Keep first-party tools native: reliable web search/fetch, Maya Vision image/video inputs, and Maya Broker media remain C++ adapters under one Maya Agent registry and Ask/Deny pipeline.
2. Make the local Maya Agent catalog declarative and typed: built-in tool, optional MCP connector, or portable skill. Record version/revision, digest where there is a downloadable artifact, license, publisher/trust tier, OS/dependencies, capabilities and requested permissions. A catalog entry may install a skill document or enable a connector config; it may not load arbitrary DLLs, JavaScript, Python or shell plugins.
3. Offer optional Drakula Tools and Hermes MCP connector recipes through the existing `mcpServers` import flow. They stay disabled until a user reviews/enables them, preserve server-qualified tool names, and require per-tool selection plus the normal one-time approval. A connector requiring an external runtime remains optional and is never mistaken for a Maya dependency.
4. Extend `SKILL.md` in stages: descriptions first, full instructions only when selected, then bounded read-only references. Keep script execution, shell/file writes, process control, autonomous delegation and cross-session memory out of the default catalog until a separate Windows isolation and consent design is accepted.
5. Integration priorities after current v0.0.7-dev acceptance: (a) reliable search/fetch provider and visible source evidence; (b) per-server/per-tool MCP selection and health diagnostics; (c) browser/CDP through an optional MCP server; (d) additional image/video analysis and TTS adapters where contracts are explicit. Do not copy Drakula's Kanban operations into Maya's generic catalog.
6. Validate with synthetic MCP servers first: imports, stable names, per-tool enablement, denial, cancellation, failure/reconnect and secret handling. Run a real Drakula/Hermes connector only after their owner confirms the live workflow is idle; never attach to, message, or alter the Malkah session as part of connector testing.
7. Keep this within `0.0.7-dev` until the existing Chat, Chat Defaults, Usage, web-search and Broker acceptance gates pass. Only then follow the existing plan to prepare `0.0.8-dev` on `dev`; no `beta` or `main` publication in this work.

### Research references

- [DeepSeek Harness](https://github.com/deepseek-ai/deepseek-harness/) and its [MCP client](https://github.com/deepseek-ai/deepseek-harness/tree/master/packages/mcp/mcp-client)
- [Drakula MCP server at inspected revision](https://github.com/Project-Drakula/Drakula-Agent/blob/688c32901/agent/transports/drakula_tools_mcp_server.py)
- [Hermes tool reference](https://github.com/NousResearch/hermes-agent/blob/main/website/docs/reference/tools-reference.md) and [plugins](https://github.com/NousResearch/hermes-agent/blob/main/website/docs/user-guide/features/plugins.md)
- [Agent Skills open format](https://agentskills.io/specification)
- [MCP transports](https://modelcontextprotocol.io/specification/2025-11-25/basic/transports)

## Native Agent catalog implementation checkpoint — 2026-12-11

- Added a typed native catalog for Maya Agent web search/fetch, Maya Vision, Broker media, portable `SKILL.md` instructions, and optional Drakula Tools, Hermes-compatible, and generic MCP connectors. The catalog records revision, license note, checksum/integrity policy, platform/dependencies, capabilities, permissions, and a trust tier. It rejects duplicate IDs, incomplete metadata, trust/kind mismatches, enabled-by-default external items, and MCP items without approval.
- The existing **Agent catalog** menu now shows live status for first-party tools and opens connector details before routing into the existing MCP configuration importer. It does not install, bundle, or launch DeepSeek Harness, Drakula, or Hermes. External server code remains external; the existing approval and namespaced tool path is reused.
- Skill import now retains `SKILL.md` and bounded text documents from `references/`; Maya Agent reads those through `skill_reference`. Paths are confined to the skill's references folder, links and traversal are rejected, each file is capped at 48 KiB, and the aggregate import is capped at 256 KiB. Scripts and other assets are neither copied nor executed.
- Offline native regressions passed (12 fixtures), including Skill reference bounds, traversal rejection, and script exclusion. Broker offline smoke tests passed (17 targets), including HF download/integrity policy, MCP cancellation, image/video artifact gallery, and synthetic vision handoff. The isolated x64 `CandidateOnly` build passed PE checks; this candidate is unsigned and production executables were not replaced.
- Remaining acceptance: inspect the new catalog and chat flow in the current allowed-monitor window; prove live web search through the in-app approval flow; complete the Chat/Chat Defaults/Usage visual pass; and finish authorized live Broker handoff/gallery/Hugging Face checks without interrupting Maya or an active agent. The candidate launch hit Windows SmartScreen, so no visual acceptance is claimed until the app can be opened through the supported desktop workflow.
- Integration order remains: optional browser/CDP through a clear MCP adapter; further plugin catalog and Skill metadata work after acceptance; additional image/video/audio tools only when their APIs and permission scopes are explicit. `browser_c` was not found in Drakula's inspected MCP allowlist, so do not add a guessed alias.

## Maya Agent capability library follow-up — 2026-12-11

- Daniel reaffirmed that Maya Agent is the standalone agent harness in Maya Win-Manager. DeepSeek Harness, Drakula, and Hermes contribute design ideas; none is a required runtime or a proxy in front of Maya. The selected Maya model provides inference, while Win-Manager owns sessions, tool dispatch, streaming, approvals, Skills, and connector lifecycle.
- Current compatibility path is native MCP plus portable Agent Skills. Maya Agent discovers tool names and schemas from each enabled connector, so browser, vision, and other tools work only when a configured server actually advertises them. `browser_c` was not found in the inspected Drakula MCP allowlist and must not be invented as an alias. Do not attach to Drakula's live Malkah session.
- Added local starter Skills for browser MCP, Maya Vision, and Broker media; the local `skills/` folder is the curated Skills repository. Skills provide task guidance only. MCP connectors remain separate, disabled until enabled, and require per-call approval. No downloaded executable plugin marketplace is part of this version.
- Fixed product docs that still described Streamable HTTP MCP as future work and claimed the skill importer copied only `SKILL.md`. The release packager now requires the bundled starter Skills.
- Current machine read-only check: Maya 1.2.11 serves the Abliterated model with images enabled and 272K context; metrics report idle, active 0, queued 0. Both Broker processes remain running. No Manager process was present, so visual acceptance and the one-open-Manager handoff remain outstanding.
- Next acceptance sequence: keep Maya/Broker IDs stable, open exactly one signed v0.0.7-dev Manager through Explorer on monitor 1 or 3, then inspect Agent catalog and Chat/Chat Defaults/Usage/composer. Run the in-app web-search approval test and only the remaining already-authorized Broker/HF/gallery checks. Do not publish or bump the version until all gates pass.

## Live Broker acceptance recheck — 2026-12-11

- [x] Current-tree Broker live image test passed using the native MCP interface, with Maya idle before the test. Maya unloaded during generation, the media backend was observed, one 512x512 PNG appeared in the gallery with matching JSON metadata and SHA-256, and the same Maya model returned loaded and idle. Full memory/GPU measurements and process IDs are in `Broker/PLAN.md` under the current-tree live media regression.
- [x] Post-test process/API check: Maya 1.2.11, Abliterated DeepSeek, Vision ON, 272K context, active 0, queued 0; Broker `ready`, no media lease. Broker PIDs stayed 30244/37024; Maya restarted through its authorized Broker handoff and returned as PID 27692.
- [ ] Maya Win-Manager visual acceptance remains the main blocker. The latest candidate is unsigned, no Manager process is running, and the user-facing launch approval question is pending. Do not claim Chat, Chat Defaults, Usage/composer, Agent catalog, or gallery visuals are verified until they are inspected in the live window.
- Keep `VERSION=0.0.7` and `CHANNEL=dev`; no commit, push, tag, or release was made.

## Maya Agent harness clarification and extension roadmap — 2026-12-11

Daniel clarified that Maya Agent must provide the agentic experience directly in Maya Win-Manager. Maya Engine serves the selected model; the native C++ Manager owns the agent loop, session state, tool selection, streaming, approvals, cancellation, and connector lifecycle. Calling Maya's local inference API is the model backend boundary, not a separately installed Harness proxy. Do not require or bundle DeepSeek Harness, Drakula Agent, Hermes Agent, Node.js, or Python for core Maya Agent.

### What to reuse from each project

- **DeepSeek Harness:** composable capabilities and a replaceable, session-aware orchestration loop. Recreate the useful boundaries in native C++; do not copy Cordis, its JavaScript plugins, or its runtime.
- **Hermes:** clear separation among tools, MCP servers, skills, providers, and browser automation; expose only selected tools and keep privileges visible. Do not import its Python plugin loader or terminal/browser execution model.
- **Drakula Agent:** its curated MCP surface is the practical optional source for web, browser, vision, image generation, skills, and TTS capabilities. Use the actual MCP names and schemas. The inspected server did not advertise `browser_c`; do not invent that alias or assume the Malkah browser can control a user's Windows browser.
- **Agent Skills:** keep a repository-local library of portable `SKILL.md` folders. Skills add task instructions, not executable permissions. Preserve bounded reference reads; never auto-run scripts from imported skills.
- **MCP:** the compatibility contract for optional external tools. Discover tools from a user-configured connector, retain server-qualified names, allow per-tool selection, then apply Maya Agent's normal approval to each call. No remote plugin code is downloaded or loaded into Win-Manager.

### Integration order

1. **0.0.7-dev acceptance:** finish the native loop, dependable web search, Maya Vision attachment path, Broker media integration, local Skills, and stdio/Streamable HTTP MCP checks. Prove the existing catalog menu and Chat controls in one live Manager window; keep the version on `dev` until all gates pass.
2. **Next development increment:** make the Agent Catalog easier to manage with searchable capability cards, live readiness/dependency details, per-server and per-tool selection, and connector diagnostics. Keep first-party tools compiled into Win-Manager and catalog metadata declarative.
3. **Optional browser integration:** first try a user-configured MCP browser server with explicit session scope and approvals. Build a native Windows/CDP adapter only if real Windows workflows show MCP is insufficient. Search/fetch remains the lighter first choice for ordinary research.
4. **Later capabilities:** signed/versioned catalog metadata, remote Skill indexes, audio transcription/TTS, richer memory/session search, and delegation can be evaluated separately. Each needs a concrete use case, update provenance, bounded permissions, and offline fixtures before it enters the default install.

### Architecture constraints

- There is no binary plugin ABI in this version. Do not load downloaded DLLs or execute catalog JavaScript, Python, shell commands, or Skill scripts. External executable MCP servers remain opt-in, shown with their path/endpoint and run under the user's account.
- Treat connector descriptions, results, and Skill text as untrusted input. MCP discovery is not consent; the existing per-call approval gate remains authoritative.
- The Malkah checkout `~/Project_Drakula/Mark_1_Sunrise/drakula-hermes/` is reference material only. Do not attach to its tmux sessions, message it, or use it for a live test without an explicit idle confirmation.

### Fresh upstream references

- [DeepSeek Harness architecture](https://github.com/deepseek-ai/deepseek-harness/blob/master/docs/architecture.md) describes its plugin-composed Cordis services, events, and ordered profiles/bundles; Maya borrows the composability idea, not that runtime.
- [Hermes MCP documentation](https://hermesagent.com/docs/user-guide/features/mcp) describes local stdio and remote HTTP servers, discovery, and tool filtering. Its [browser documentation](https://hermesagent.com/docs/user-guide/features/browser) confirms the browser toolset uses Python over CDP, so it is not a native C++ plugin to copy.
- [Agent Skills specification](https://agentskills.io/specification) defines portable skill directories with required `SKILL.md` metadata and optional scripts/references/assets; Maya intentionally supports safe text guidance and bounded references only.
- [MCP Streamable HTTP specification](https://modelcontextprotocol.io/specification/2026-07-28/basic/transports/streamable-http) defines POST requests with JSON or request-scoped SSE and recommends authentication and localhost binding for local servers. Keep backwards compatibility explicit when negotiating older protocol versions.

## Maya Agent ecosystem and live-search validation — 2026-12-11

- The standalone harness remains native C++ in Maya Win-Manager: Maya Engine is the inference/vision backend; the Manager owns agent sessions, tool registry, streaming, approvals, cancellation, Skills, MCP connections, and the Broker handoff. DeepSeek Harness, Drakula, and Hermes are design references and optional interop targets, never required runtimes or proxies.
- Read-only Malkah inspection confirmed the Drakula checkout at `~/Project_Drakula/Mark_1_Sunrise/drakula-hermes`, branch `dev2`, commit `688c32901`, clean at the check. Its `agent/transports/drakula_tools_mcp_server.py` exposes `web_search`, `web_extract`, `browser_navigate`, `browser_click`, `browser_type`, `browser_press`, `browser_snapshot`, `browser_scroll`, `browser_back`, `browser_get_images`, `browser_console`, `browser_vision`, `vision_analyze`, `image_generate`, skill tools, and TTS. The literal `browser_c` is not present. It omits shell/filesystem and loop-bound delegation/memory tools from its MCP bridge. No tmux session, conversation, process, or remote file was touched.
- Current architecture takeaway: borrow DeepSeek Harness's replaceable agent-loop/tool/session seams; Hermes's capability filtering, namespaced MCP tools, and optional plugin catalog; Drakula's curated web/browser/vision/image/TTS MCP surface. Do not copy Cordis/JavaScript or Python plugin runtimes. Skills stay portable `SKILL.md` instructions with bounded text references; scripts are never executed. Current catalog metadata is not an executable plugin marketplace.
- No-key search was rechecked with the native WinHTTP probe. DuckDuckGo HTML returned HTTP 202; DuckDuckGo Lite returned 403; Mojeek returned a JavaScript challenge. Bing RSS returned XML but includes a personal/non-commercial RSS-use restriction, so it is not selected for a distributable client. Brave's HTML page returned a current Maya result, but scraping that UI is brittle; its supported API requires a user API key. No Tavily credential exists in Windows Credential Manager. The existing native Tavily client remains the recommended route; its current free tier is 1,000 credits/month without a credit card. A user-configured SearXNG/MCP endpoint remains an optional alternative, not a required package.
- Updated tool and settings copy so no-key DuckDuckGo is labeled best-effort, and added a regression assertion for that contract. A provider probe now prints the actual error rather than terminating without diagnostics. A release-specific query against Brave's public UI showed Maya v1.2.11 in the results, but this was a provider inspection, not proof of the Maya Agent's supported tool path.
- Remaining gates: add/configure a supported Tavily or trusted SearXNG/MCP endpoint and pass the in-app Ask/approval web search; finish visual verification of Chat, Chat Defaults, Usage, and the Agent catalog in the live Manager; keep the version at 0.0.7-dev until those gates and the existing Broker acceptance are complete.
- References: [Drakula MCP source at the inspected revision](https://github.com/Project-Drakula/Drakula-Agent/blob/688c32901/agent/transports/drakula_tools_mcp_server.py), [DeepSeek Harness architecture](https://github.com/deepseek-ai/deepseek-harness/blob/master/docs/architecture.md), [Hermes MCP](https://hermesagent.com/docs/user-guide/features/mcp), [Hermes browser](https://hermesagent.com/docs/user-guide/features/browser), [Tavily pricing](https://www.tavily.com/pricing), [SearXNG search API](https://github.com/searxng/searxng/blob/master/docs/dev/search_api.rst), and [MCP Streamable HTTP](https://modelcontextprotocol.io/specification/2026-07-28/basic/transports/streamable-http).

## Maya Agent research and current candidate checkpoint - 2026-12-11

Daniel's clarified target is one native Maya Win-Manager agent harness over Maya Engine. Maya supplies model inference and its available vision path; Maya Agent owns the turn loop, conversation/session state, streamed events, tool schemas and dispatch, approval/denial, cancellation, local Skills, MCP connections, and the optional Broker handoff. A separate DeepSeek Harness, Drakula, Hermes, Node.js, or Python installation is not a dependency for Maya Agent.

### Reuse and compatibility boundary

- DeepSeek Harness contributes composable sessions, model adapters, tool registration, events, and an orchestration loop. Reproduce those seams in C++; do not embed its Cordis/JavaScript runtime.
- Hermes contributes discoverable toolsets, optional connector filtering, Skills, and catalog ergonomics. Do not copy its Python plugin loader or browser runtime.
- Drakula contributes a useful curated browser, vision, image-generation, search/extract, and speech tool surface. Interoperate only through an explicitly configured MCP server using the schemas it actually advertises; the inspected server did not expose a `browser_c` tool and its stateless MCP bridge does not expose loop-bound memory/delegation. No Drakula session or process was contacted.
- Portable `SKILL.md` folders are the Skills repository format. Skills are untrusted instructions; bounded `references/` text is read-only. Scripts and DLLs are never imported or executed.
- A future plugin catalog entry should be declarative metadata plus Skills and MCP server declarations, installed disabled and displayed with source/revision, license, dependencies, capabilities, data flow, and permissions. This is not a binary plugin ABI or an executable marketplace.

### Capability sequencing

1. Finish v0.0.7-dev visual and in-app live acceptance before changing version or publishing.
2. Keep first-party Maya search/fetch, Maya Vision, and Broker media as native C++ tools. A supported search API key or trusted SearXNG/MCP endpoint is needed for reliable live search; the no-key DuckDuckGo fallback is explicitly best-effort.
3. Improve the existing Agent catalog with per-server and per-tool enablement and clear readiness/credential/approval diagnostics.
4. Add optional browser, external vision, image generation, and TTS through discovered MCP tools first. Use a native Windows browser/CDP adapter only if real Windows workflows show MCP is insufficient.
5. Defer shell/code execution, general filesystem mutation, unattended memory/delegation, scheduling, voice input, and automatic executable-plugin installation until each has a separate Windows permission boundary and acceptance suite.

### Current evidence and remaining gates

- Native regression suite passed all 12 groups. The isolated x64 candidate at `builds/candidate-agent-ecosystem-search-20261211-1832` passed PE architecture and no-browser-runtime checks; production executables were not replaced or signed.
- Maya read-only health check returned `1.2.11`, model `deepseek-v4.1-flash-abliterated`, Vision enabled, 272K context, `active=0`, `queued=0`; Maya and both Broker processes were preserved.
- Supported no-key search providers were challenged or unsuitable for a distributable client; no Tavily credential is present in Credential Manager. A supported provider must be configured before reliable live web search can pass.
- The desktop UI inspection is still blocked by Computer Use returning `GetCursorPos failed: Access is denied`; the read-only process snapshot found no MayaNative Manager window. Chat, Chat Defaults, Usage/composer, and Agent catalog visual acceptance therefore remain open.
- Keep `VERSION=0.0.7`, `CHANNEL=dev`; do not commit, push, tag, release, or bump until the open gates pass.

## Chat refresh and composer visual recheck — 2026-12-12

- [x] Reopened one Maya Win-Manager v0.0.8-dev from Explorer and left it on Chat on monitor 3 (\\.\DISPLAY9). Maya 1.2.11, the Abliterated DeepSeek profile, Vision ON, 272K context, and both Broker processes remained running.
- [x] The Chat composer is docked to the bottom of the conversation pane. Live UI inspection showed the plus button, Ask anything, Thinking · Max, and Send in one rounded neon panel. A draft was entered, cleared without sending, and the placeholder returned when empty. Existing sizing grows with typed lines and caps at six visible lines.
- [x] Chat Defaults scrolls beneath the fixed header; its Save Maya Agent settings action is fully visible within its card at the tested 1280x720 display size.
- [x] Inspected the native repaint and polling path: health checks run every two seconds; Chat metrics checks run every ten seconds; routine health/metrics completions are excluded from whole-window invalidation. The parent suppresses WM_ERASEBKGND and paints through its buffered WM_PAINT path. Stream deltas update the transcript control.
- [ ] The reported app-wide flash was not reproduced in the live checks; stable captures from the prior pass and the current screenshots showed no full-window refresh. Treat the cause as unconfirmed rather than declaring the symptom fixed. If it persists during normal use, capture a short screen recording with the exact page and action so the repaint source can be isolated.
- [ ] The broader v0.0.8-dev acceptance remains open: complete the remaining Usage/tool-catalog visual checks and the authorized Broker/Hugging Face/gallery acceptance. No version bump, commit, push, tag, or release was made.

## Stream repaint and composer redesign follow-up — 2026-12-12

- [x] Rechecked live process ownership before editing. No MayaNative or MayaManagerWorker process was present in the process snapshot; Maya Engine and both existing MayaBroker processes remained running. No Maya or Broker lifecycle action was issued.
- [x] Compared two loopback `/health` reads one second apart; their payloads were identical. The status timer is two seconds, while the Chat metrics timer is ten seconds. Routine `J_STATUS` and `J_REFRESH` completions skip whole-window invalidation, so the idle health poll does not explain a one-second full-app refresh.
- [x] Found the repeated stream redraw: answer updates replace the unfinished Rich Edit tail every 100 ms and then invalidate the entire transcript; expanded thought updates also invalidated the entire transcript. Batched answer-tail editing and limited redraw to the changed character's visible rows through the bottom of the transcript.
- [x] Kept redraw batching off hidden Rich Edit controls so changing `WM_SETREDRAW` cannot reveal a hidden page. Thought expansion/hide and appended reasoning use the same changed-area invalidation.
- [x] Matched Maya web chat's dock more closely: 40 px compact input, 36 px toolbar, equal 44 px attachment/send buttons, an 18 px card corner, and a subtle card edge. The composer remains pinned to the bottom, centered within the conversation width, and grows up to six lines.
- [x] Built and signed the x64 candidate; all 13 native regression groups passed. The single non-elevated Manager window is the rebuilt v0.0.8-dev binary. Live visual inspection confirmed the bottom dock, two-line growth, and compact empty state after clearing the draft.
- [ ] The reported idle full-window flash was not reproduced in this static inspection. Two loopback health reads were identical, the two-second routine status poll skips whole-window invalidation, and streamed text now invalidates only the changed transcript region. No live generation was started during this check, so a separate flash during normal use remains unverified.
- [ ] The overall v0.0.8-dev gates remain open: finish Chat/Chat Defaults/Usage/catalog visual acceptance and the authorized Broker/media/Hugging Face/gallery acceptance. Keep the existing Maya and Broker state, and do not bump, commit, push, tag, or release yet.

## Composer redraw follow-up - 2026-12-12

- [x] Reproduced the bad multiline layout in the prior running executable: a two-line draft expanded into a tall stacked panel and visibly displaced the composer controls. The unsent draft was cleared without sending.
- [x] Installed the existing source fix: retain the centered bottom dock while growing to six visible lines, keep the toolbar attached, and constrain layout invalidation to the chat content below the fixed header.
- [x] Rebuilt and signed the x64 Manager and Worker after verifying timestamped executable backups. PE/browser-runtime checks passed; Authenticode reports Valid for the local publisher.
- [x] All 13 native regression groups passed.
- [x] Relaunched from Explorer as a standard user. One Manager is open (PID 8004, 28.8 MB working set). A live two-line draft expanded the dock from roughly 48 px to 68 px; the header, sidebar, and transcript remained in place, the toolbar stayed attached, and clearing the draft returned the dock to compact height.
- [x] Read-only Maya health check returned status=ok, with the model idle and no queued request. Maya and both Broker processes were preserved.
- The full-window refresh was not reproduced during the live resize. Status polling remains at two seconds and routine health/metrics completions skip full-window invalidation. If a separate idle flash continues, capture its page and timing; this test establishes the composer resize path and its repaint behavior.
- Keep VERSION=0.0.8, CHANNEL=dev; no commit, push, tag, or release was made. Other v0.0.8-dev acceptance gates remain open.

## Composer empty-state and idle-poll guard follow-up — 2026-12-12

- [x] Rebuilt the current x64 Manager candidate and verified the PE checks. Signed the candidate with the existing local publisher certificate, verified the signature, and replaced only `MayaNative.exe` after a timestamped byte-for-byte backup. The Worker was left untouched.
- [x] Restarted the single Maya Win-Manager from Explorer as a standard user. The live title remains Maya 1.2.11 / Win-Manager 0.0.8-dev; Maya and both Broker processes were preserved.
- [x] Matched the empty focused composer to Maya web chat by keeping its “Ask anything” hint visible. The existing native composer is centered, bottom-docked in the Chat pane, rounded, and expands with the input up to six lines.
- [x] Made the model action's enabled state and About support link visibility idempotent, avoiding repeated no-op window state changes on completion/poll paths. The top-level title already uses the equality-checking `SetText` helper.
- [x] A draft remained in the composer across a 3.5-second idle interval and was cleared without sending. The live Maya `/health` payload was identical across two reads two seconds apart.
- [ ] The reported whole-app refresh still was not reproduced in the bounded live inspection. Routine status and metrics completions skip full-window invalidation; treat any remaining flash as unconfirmed until captured during the exact page/action where it occurs.
- Keep `VERSION=0.0.8`, `CHANNEL=dev`; no commit, push, tag, or release was made. The broader v0.0.8-dev acceptance gates remain open.

## Chat repaint and composer dock — 2026-12-12

- Root cause found: each debounced `/api/tokens` response finished as `J_TOKENS`, then the generic completion handler invalidated the entire native window. That caused a visible full-window repaint during ordinary drafting. Token updates now redraw only the meter control.
- Composer sizing now follows explicit newline count rather than the edit control's wrapped visual line count, so a long line does not resize/reflow the chat on every width wrap. It remains bottom-docked, centered, capped at Maya's observed 768 px composer width, and uses the 28 px panel radius.
- Candidate is built as x64 and signed with the local Maya Win-Manager publisher certificate. Maya and Broker were not stopped or restarted.
- Acceptance remains pending: open the corrected candidate on monitor 3, visually compare the dock with Maya's web composer, type a long wrapped draft plus explicit newlines without sending, and confirm the window does not flash while token count updates. Do not claim the live issue is resolved until this is observed.
## Production composer refresh fix — 2026-12-12

- [x] Installed the current x64 v0.0.8-dev source build into the WinManager root. It includes the chat context-meter redraw fix and the Maya-web-style floating dock: centered 768 px maximum width, 28 px panel radius, one-row tools/input layout, and input growth based on explicit newlines.
- [x] MayaNative.exe and MayaManagerWorker.exe are versioned 0.0.8 and signed by the local Maya Win-Manager Local Publisher certificate; the build verified both signatures and x64/no-browser-runtime checks.
- [x] build.ps1 verified the timestamped pre-replacement copies in `Maya-XS\_codex-backups\WinManager-build-20261212-144107-161-87960f`; compiler scratch was retained under `WinManager\builds`.
- [x] Maya 1.2.11 and both existing MayaBroker.exe processes remained running; no Maya or Broker lifecycle action was taken.
- [ ] Live visual acceptance is still pending. The process/window snapshot found no Maya Win-Manager process. Explorer UI automation returned `GetCursorPos failed: Access is denied`, so no Manager window was launched or interacted with; retry the visual chat/composer check when desktop control works.
- Keep VERSION 0.0.8 and CHANNEL dev. No commit, push, tag, or release was made.

## Composer floating layout and refresh follow-up — 2026-12-12

- [ ] Trace the reported near-second full-window redraw against the live process and source. Do not treat the one-second Monitor metrics poll as proof of a page reload; routine Chat token updates must repaint only the context meter.
- [x] Fix a confirmed cross-page repaint/visibility defect: a late Monitor metrics response could show the “Show all requests” button after navigation or scrolling. Monitor layout now owns its visibility; metrics updates only change its label while Monitor is active.
- [ ] Rebuild and install the x64 Manager candidate, replacing only the Manager executable after a verified timestamped backup. Maya Engine and Broker processes must remain untouched.
- [ ] Visually compare Chat's native composer with Maya web chat: centered, floating at the bottom of the chat pane, compact one-row controls when width allows, and height growth only for explicit new lines. Keep the input draft intact through background token updates and confirm the rest of the window does not flash.
- Keep VERSION 0.0.8 and CHANNEL dev. No commit, push, tag, or release until the remaining v0.0.8-dev acceptance gates pass.

## Chat refresh and floating composer follow-up — 2026-12-13

- Installed the signed x64 v0.0.8-dev candidate from Explorer after verifying the existing production backup byte-for-byte. Candidate and installed SHA256: EBF747A7FD179FADDE06B4B634B6B498834456EA2CEF3866BBB4B9AEAF085E56; Authenticode verifies with the local Maya Win-Manager publisher. File version remains 0.0.8; channel remains dev.
- Visual check on monitor 3: the rebuilt sidebar no longer shows the stale duplicate Broker/About entries. The composer is a separate rounded dock at the bottom of Chat. A safe unsent one-line draft expanded with Shift+Enter; its panel grew upward while the bottom edge stayed pinned. Clearing it restored compact height; nothing was sent.
- No whole-window flash reproduced during the typing, expansion, and clear checks. Earlier idle screenshots were identical. The paint path routes ordinary Chat refreshes to child controls and stream deltas to the transcript; this is bounded visual evidence, not a recorded flicker benchmark, so the user's near-second refresh report is not claimed fully disproven.
- Maya health remained HTTP 200 / ok, Maya v1.2.11, model deepseek-v4.1-flash-abliterated. Broker PIDs 37024 and 30244 and port 8082 listener PID 37024 stayed unchanged. Only the Manager was restarted; it is open once from Explorer on Chat.
- The 13 native regression groups passed before installation. No source was changed in this focused acceptance pass; no commit, push, tag, or release was made. Continue with the remaining Harness/web-search, Usage, Broker, and full visual acceptance gates before release.

## Composer parity, repaint batching, and voice sequencing — 2026-12-13

- [x] Update the native composer to keep one editable text field, render a Maya-Web-style Thinking pill with a visible open/closed state, size the pill from its current font and effort label, and size composer rows from the edit control's measured font. Preserve the existing wrapped-text/newline growth and bottom dock.
- [x] Batch non-Chat child invalidation into the clipped page repaint on navigation, layout, and scroll; retain Chat's changed-region streaming repaint.
- [x] Run all 13 native regression groups (`builds/native-regressions/run-20261213-022204-939-f5abb8`) and build a fresh x64 v0.0.8-dev candidate from the current source at `builds/candidate-composer-popover-20261213T022704756Z`; PE architecture and browser-runtime checks passed. Candidate is unsigned, and production files/processes were not changed.
- [ ] Visually verify composer wrapping/font sizing, the Thinking popover, and the flicker fix on the existing Manager instance. CUA input currently fails with `GetCursorPos failed: Access is denied`; the user-reported near-second flicker remains open and is not claimed fixed.
- [ ] Keep Whisper/voice interaction deferred to v0.0.9-dev. Do not start that version until flicker is visually closed and the current v0.0.7/v0.0.8-dev feature and acceptance gates are complete.

## Composer font alignment and resize redraw follow-up — 2026-12-13

- [x] Keep one multiline composer editor. Match the placeholder and typed text to its measured formatting rectangle; center one-line text and use a consistent top inset after it wraps, following the active edit font metrics.
- [x] Match the editor erase brush to the composer field, avoid invalidating the whole editor on every non-empty keystroke, and use the rounded Maya-Web-style composer surface and Thinking pill.
- [x] Batch child layout and painting during `WM_SIZE` so controls do not repaint in intermediate positions. Chat streaming and page scrolling remain limited to the transcript or clipped content viewport in the audited source paths.
- [x] Run all 13 native regression groups successfully (`builds/native-regressions-composer-fontfix-20261213-03/run-20261213-031152-397-0e05af`). Build a candidate-only x64 v0.0.8-dev at `builds/candidate-composer-fontfix-20261213-01/.build-20261213-051342-808-c054c0`; PE and no-browser-runtime checks passed. Candidate SHA256: `82AE4A5A0E2CBFC435A58A7467B8A4B66371060C2BDD9EFC4D79C16E16E4757D`. Production files were not replaced.
- [ ] Visually accept the current composer and flicker fix. The open Manager is elevated: CUA can read its accessibility tree but screenshot/Raise fails with `GetCursorPos failed: Access is denied`, so the live visual fix remains unverified.
- [x] Keep Whisper/voice interaction out of v0.0.8-dev and defer it to v0.0.9-dev only after flicker is visually closed and the current acceptance gates pass. No voice work or version bump started.

## Composer parity and flicker release gate — 2026-12-13

- [x] Keep the composer to one multiline edit and one Maya-Web-style `Thinking · {effort}` toggle. Accessibility inspection of the open Manager found one composer field and one reasoning button.
- [x] Use the active edit font's measured line height for the one-row layout threshold as well as row growth, text alignment, and the bottom-docked panel. A larger selected font must not force a one-line draft into the expanded layout.
- [x] Add regression coverage for a 32 px font: its 56 px one-line composer remains inline, aligns to the dock, and uses the inline control spacing.
- [ ] Visually accept the rebuilt Manager composer on monitor 3: one input surface, matching Maya Web's compact row and Thinking toggle, per-font sizing, and one font-height added per new wrapped/explicit row. The screenshot API returned an unusable mostly black image, so visual acceptance is still open.
- [ ] Reproduce the reported whole-window flicker during a live stream and verify that streaming only paints the changed transcript area and typing does not flash the composer or page. Do not start v0.0.9-dev until this is closed.
- [x] Keep Whisper/voice interaction deferred to v0.0.9-dev; no voice code or version bump is part of this work.
- No Maya Engine or Broker process was changed. No commit, push, tag, or release was made.

## Composer parity correction and no-flicker gate — 2026-12-13

- [x] Match Maya Web's composer surface more closely: one rounded card, one multiline edit, text background merged into the card, and a subtle blue edge that brightens on focus.
- [x] Use the Maya Web `Thinking · {level}` click-toggle and its reasoning popover. Draw Add as one accessible plus icon and use the round purple Send arrow.
- [x] Keep input rows tied to the active edit font metrics; the existing layout grows for wrapped text and explicit new lines while keeping the bottom dock fixed.
- [x] Re-run all 13 native regression groups successfully: `builds/native-regressions/run-20261213-065015-511-445045`.
- [x] Build an isolated x64 v0.0.8-dev candidate at `builds/WinManager/.build-20261213-085147-783-d26d7c`; PE architecture and no-browser-runtime checks passed. Candidate GUI SHA256: `A0364F48E9991E6B0F8AAC09C166995CCA549520823E6C7D4D58C6CFE13413D2`; it is unsigned.
- [ ] Visually compare the candidate composer with Maya Web on monitor 1 or 3, including one-line and multiline typing, focus/hover, and the reasoning toggle. No Maya Win-Manager process was present at the last read-only process check, so this acceptance remains pending.
- [ ] The user-reported whole-window flicker remains open. Current source routes Chat token results to the context meter and streams to the transcript; the remaining flash has not been reproduced live. Keep Whisper/voice out of 0.0.8-dev and do not begin 0.0.9-dev until the flicker is visually closed.
- Maya and Broker were left running. Production Manager binaries were not replaced or launched; no commit, push, tag, or release was made.

## Composer token-poll redraw suppression — 2026-12-13

- [x] Make Chat action-button visibility and enabled state idempotent, and avoid recalculating chat actions or the model-switch button for context-token-only replies. The context meter now calls `ShowWindow` only when its visibility actually changes.
- [x] Run all 13 native regression groups successfully: `builds/native-regressions/run-20261213-070246-256-d6ba3d`.
- [x] Build an isolated x64 v0.0.8-dev candidate at `builds/WinManager/.build-20261213-090246-353-2d2798`; PE architecture and no-browser-runtime checks passed. Candidate GUI SHA256: `CCE4BC606C6A40A2868F9500300F277364A7843A700001B711AE20BBF6C0A55D`. Production binaries were not replaced.
- [ ] Visually verify the composer and whole-window flicker on monitor 1 or 3 during typing and a live response. The Manager was not running at the last process check, so the visual acceptance gate remains open.
- Keep Whisper/voice deferred to v0.0.9-dev; do not start it until flicker is visually closed and v0.0.7/v0.0.8-dev acceptance is complete.
- Maya and Broker remain running. No Manager was launched, and no commit, push, tag, or release was made.

## Composer parity and flicker follow-up — 2026-12-13

- [x] Make the composer use one multiline input, Maya-Web-style reasoning toggle, and font-metric row sizing; the native reasoning control remains a toggle/popover rather than a second text field.
- [x] Fix the stale-pixel cause found in the relayout path: invalidate the area above the moving composer panel that contains the shifted transcript bottom, action row, and context meter.
- [x] Update the affected native regression expectations; the prior run passed all 13 native regression groups.
- [ ] Rebuild and visually verify one-line and multiline drafts, selected-font sizing, reasoning toggle, and clean repaint on monitor 3. Keep the candidate window single-instance and leave Maya and Broker untouched.
- [ ] Reproduce and visually verify no full-window flicker while streaming and typing before calling the visual gate complete.
- [x] Defer Whisper/voice input and voice interaction until v0.0.9-dev, after all v0.0.7-v0.0.8-dev acceptance gates pass. No voice implementation or version bump in this scope.
- No Maya or Broker lifecycle action, commit, push, tag, or release is authorized by this entry.

## Maya Web composer parity and unresolved flicker — 2026-12-13

- [x] Re-read Maya Web's composer source and CSS. Its compact dock uses a single one-row textarea, 36 px send control, `Thinking · {level}` pill that opens a single-choice reasoning popover, 9 px outer padding, 6 px row gaps, and 1.5 line-height. Tall mode uses 12/10 px top/bottom padding and 6 px text inset.
- [x] Match the native composer to those measurements: one native EDIT control with its cue banner as the only placeholder, the Maya Web `Thinking · {level}` label, 6 px gaps, 9/9 px compact padding, 12/10 px expanded padding, 4/6 px edit margins, and line growth derived from the active edit font at 1.5 line-height.
- [x] Remove the whole-window `WS_EX_COMPOSITED` style from the next candidate. The window already has a buffered parent paint and clipped layout transitions; the user still saw flicker with the global descendant-compositing candidate, so test the simpler repaint path before choosing another fix. This is a candidate hypothesis, not a confirmed flicker fix.
- [x] Run all 13 native regression groups successfully: `builds/native-regressions/run-20261213-100217-773-a035bc`.
- [x] Build an isolated unsigned x64 v0.0.8-dev candidate at `builds/WinManager/.build-20261213-120335-383-d3a9bd`. GUI SHA-256: `BBC6643F442D7D02C31F44B63AFC9D657A2CF6F97B318D2533871BA0047F899D`; worker SHA-256: `79213F196D9BB61486663D600AB608588605BBCC675E72F3AE055F7E0036ECAA`. PE architecture and no-browser-runtime checks passed; production files were not replaced.
- [ ] With action-time confirmation, inspect this exact candidate in Explorer on monitor 3: confirm a single placeholder/text stream, correct reasoning toggle, growth/collapse by font-sized rows, and no whole-window flash while typing, switching pages, scrolling, and streaming. Keep monitor 2, Maya, and Broker untouched.
- [ ] Keep voice/Whisper deferred to v0.0.9-dev until the 0.0.7/0.0.8-dev acceptance gates, including visible no-flicker proof, are complete.
- No Maya/Broker lifecycle action, commit, push, tag, release, or voice implementation is included in this correction.

## Composer repaint correction — 2026-12-13

- [x] Keep one multiline composer EDIT, a single placeholder, the Maya Web `Thinking · {level}` single-choice toggle, and row height derived from the assigned input font.
- [x] Clip custom placeholder and rounded edit-border drawing to the EDIT control's actual invalidation rectangle; the previous `GetDC` drawing could paint beyond a partial repaint.
- [x] Build an isolated x64 v0.0.8-dev candidate at `builds/WinManager/composer-paint-clip-20261213/.build-20261213-181513-230-b93ea7`. GUI SHA-256: `A7DB7CE82A521F6770E6D38C53546014DEA82ACF7A01DCE372E2E1A91C51EE54`; worker SHA-256: `463F3D11D792F04F3AE745923C3EB9377E6AD99E33C667FCCC54FD342493731C`. x64 and no-browser-runtime PE checks passed; production binaries were not replaced.
- [ ] Open the candidate from Explorer on monitor 1 or 3 and compare empty, focused, one-row, and multiline composer states with Maya Web. Check one placeholder only, font-scaled row height, bottom docking, and the Thinking choice. Explorer input is currently blocked by `GetCursorPos: Access is denied`; the candidate was not launched.
- [ ] Reproduce the reported app-wide flicker while typing, switching pages, scrolling, and streaming. Health polling is 10 seconds and live chat metrics poll every 5 seconds during a response; neither routine path should invalidate the whole window, and transcript deltas should repaint the transcript only. Keep the flicker gate open until live visual proof confirms it is gone.
- [x] Defer Whisper/voice dictation and voice interaction until v0.0.9-dev, after v0.0.7-v0.0.8-dev acceptance and the no-flicker gate. Do not implement voice in this work.
- Preserve the Maya and Broker runtime. Do not bump version, replace production binaries, commit, push, tag, or release as part of this composer correction.


### Composer and flicker validation checkpoint — 2026-12-13

- [x] Built isolated x64 composer repaint candidate: uilds/WinManager/composer-paint-clip-20261213/.build-20261213-181513-230-b93ea7/ (MayaNative SHA256 A7DB7CE82A521F6770E6D38C53546014DEA82ACF7A01DCE372E2E1A91C51EE54).
- [x] All 13 native regression groups passed under uilds/WinManager/composer-paint-clip-20261213/regressions/run-20261213-163055-612-ab488f/.
- [x] All 17 offline Broker smoke targets passed with synthetic fixtures under uilds/Broker/tests/offline-smokes-20261213-162305-011-337d13/.
- [ ] Live visual acceptance is still open: no Maya Win-Manager process is currently present, and desktop input to the Explorer window was denied earlier. The whole-app flicker is not claimed fixed until verified while typing, navigating, scrolling, and streaming.
- Voice/Whisper remains deferred to v0.0.9-dev after v0.0.7/0.0.8 acceptance and visible no-flicker verification.

## Composer toolbar and flicker release gate — 2026-12-13

- [x] Keep one multiline editor with one placeholder, a flat textarea surface inside the rounded dock, and the Maya Web Thinking toggle. In expanded mode, place Thinking beside Send at the right edge, matching Maya Web's tools group.
- [x] Keep composer row height derived from the assigned input font at Maya Web's 1.5 line-height; line breaks and wrapped rows grow the same single editor.
- [x] Build an isolated v0.0.8-dev x64 candidate at `builds/WinManager/scroll-flicker-20261213/.build-20261213-201238-042-2a8e87`; x64 and no-browser-runtime PE checks passed. MayaNative SHA256: `C7FED194616BF22C10F07A3A9C8F34E9CF999F7FD96AFFC5980BCCE0CC692262`. All 13 native regression groups passed at `builds/native-regressions/scroll-flicker-final-20261213/run-20261213-181237-960-1f735e`.
- [x] Fix the confirmed scroll repaint cause: clip-region changes now invalidate only exposed parent strips and newly visible child strips, clipped to the content viewport; they no longer invalidate the whole page viewport on every scroll.
- [ ] Visually verify composer font sizing, one-field behavior, reasoning toggle open/close, and no flicker while typing, navigating, scrolling, and streaming. Live acceptance is pending action-time approval to run this unsigned candidate from Explorer; do not claim the whole-window flicker is resolved until observed.
- [ ] Keep voice/Whisper deferred to v0.0.9-dev until the v0.0.7-v0.0.8 acceptance gates, including the no-flicker gate, are complete. Finish and visually verify the current composer and flicker fix before beginning voice work.
- Preserve Maya and Broker runtime state. No version bump, production binary replacement, commit, push, tag, or release in this correction.

## Composer font metrics and flicker acceptance — 2026-12-13

- [x] Keep a single multiline composer editor and Maya Web-style Thinking choice; use the existing Rich Edit runtime for font-derived 1.5 line spacing and row growth, and preserve the current text selection when spacing is applied.
- [x] Build an isolated x64 candidate at `builds/WinManager/composer-rich-edit-20261213-2244/.build-20261213-224525-503-06ebc3`; all 13 native regression groups passed and `git diff --check` passed. Production Manager binaries were not replaced.
- [x] Inspect repaint scheduling: health polling is 10 seconds, Monitor metrics poll at 2 seconds, and normal stream deltas update the transcript Rich Edit control. Routine status/metrics polling avoids generic whole-window invalidation in the inspected code.
- [ ] Keep live visual acceptance open. The Manager process is absent and Explorer input/screenshot access was denied, so typing, font-scaled height, focus/placeholder behavior, Thinking toggle, and flicker still need observation in the actual window. Do not claim flicker fixed from source inspection alone.
- [ ] Keep Whisper/voice deferred to v0.0.9-dev until the v0.0.7-v0.0.8 acceptance gates and visible no-flicker check pass.
- Maya's engine and Broker processes were observed and left untouched; no runtime lifecycle action is part of this checkpoint.
- [x] Rebuilt current v0.0.8-dev sources as an isolated x64 candidate at `builds/WinManager/composer-review-20261213/.build-20261213-232119-671-65f404`; GUI SHA-256 `164259A49034A52454060521961D979A6F57DA0CA26F1F12E3FF2C21222A263C`, Worker SHA-256 `399A560B35DD22D003EEAA588145D48FFCCD757288AE887BDA549A1AA8018397`. Production files were not replaced.
- [x] All 13 native regression groups passed; a direct live smoke of the built-in DuckDuckGo provider returned five HTTPS results for a benign query. This verifies the provider path, not the full model-to-tool loop.
- [ ] Visually verify the candidate's composer and the reported flicker in the real window. Use Daniel's prior authorization to launch the unsigned candidate from Explorer as a standard user; do not claim the flicker is fixed until visual verification.

## Composer parity and flicker gate reopened — 2026-12-14

- [x] Reopened acceptance because Daniel reports the live composer still looks wrong and the whole app still flickers. Earlier source checks and isolated builds do not count as visual acceptance.
- [ ] Compare the live native composer against Maya Web's single rounded dock: one editable text field, one placeholder only, the Thinking effort pill/popover, and icon-only attach/send actions on the same compact row.
- [ ] Verify wrapped text and Shift+Enter grow that same field one font-sized row at a time; the dock stays bottom-aligned and grows upward using the selected font's actual metrics.
- [ ] Diagnose and fix the reported repeated whole-window flash, then visually verify typing, streaming, page changes, and scrolling with the header fixed above content. Use monitors 1 and 3 only; leave monitor 2 untouched.
- [ ] Do not implement Whisper or voice interaction until v0.0.7-v0.0.8-dev acceptance and the visible flicker gate pass; voice remains v0.0.9-dev work.
- Preserve Maya and Broker runtime state. No release bump, production replacement, commit, push, tag, or release in this gate.

### Implementation checkpoint — 2026-12-14

- [x] Removed the `ScrollWindowEx(..., SW_SCROLLCHILDREN, ...)` pixel-copy path from page scrolling. It moved live child controls before `Layout()` placed them at their final positions; scrolling now batches one redraw clipped below the fixed header and outside the sidebar.
- [x] Built an isolated x64 v0.0.8 candidate at `builds/WinManager/acceptance-scrollfix-20261214/.build-20261214-001737-146-8b29ed`. MayaNative and Worker compiled; x64 and no-browser-runtime PE checks passed. Production binaries were not replaced.
- [x] All 13 existing native regression groups passed at `builds/native-regressions/run-20261213-221837-457-5a5fb0`, including composer font/row sizing and Harness web-search fixtures.
- [x] Source inspection confirms one multiline Rich Edit composer, one placeholder painter, a `Thinking · {level}` reasoning toggle/popover, and row sizing based on that edit's font metrics.
- [ ] Visual acceptance remains open. Explorer was confirmed on monitor 3, but both input attempts failed with `GetCursorPos failed: Access is denied (0x80070005)`. No Manager window was running, so the candidate's composer and repaint behavior could not be visually checked. Do not claim the flicker fix is accepted until that check succeeds.
- Maya Broker remained the listener on port 8082 (PID 37024); no Maya, Broker, or Manager lifecycle action was performed.

## Page-transition repaint batching — 2026-12-14

- [x] Traced page navigation: `ShowPage` already batches layout, but `SetPageControls` synchronously hid and showed 66 child controls with `ShowWindow`, bypassing the deferred child invalidation and exposing intermediate paints.
- [x] Added `SetPageControlVisible`; during the existing page transition it changes child visibility with `SetWindowPos(... SWP_NOREDRAW ...)`, then the clipped `RedrawWindow` coalesces page content repaint below the header. Outside transitions, it retains normal `ShowWindow` behavior.
- [x] `git diff --check` passed; all 13 native regression groups passed at `builds/native-regressions/run-20261213-223735-186-d50f27`.
- [x] Built isolated x64 v0.0.8 candidate at `builds/WinManager/page-visibility-batch-20261214/.build-20261214-003735-272-53e49d`; PE architecture and no-browser-runtime checks passed. MayaNative SHA-256: `062201DA415593D0AC24F02FF87B762DBC35A704484B0A2D4A26537849F6A9BB`; Worker SHA-256: `FEE07C0C4BDD1451761D31A90625697278948BF9A78D30902672B33DB21BED6C`. Production files were not replaced.
- [ ] Visual acceptance remains open: no Manager window was running and Explorer input had previously failed with `GetCursorPos: Access is denied`. This is a stronger source-level flicker fix, not proof the visible flash is gone. Check typing, streaming, page changes, scrolling, focus, font-sized row growth, and the Thinking toggle on monitors 1 or 3 before promoting it.
- [ ] Keep voice/Whisper deferred to v0.0.9-dev until the current composer and no-flicker visual gates pass. Maya and Broker were left untouched; no production replacement, version bump, commit, push, tag, or release was made.

## Composer typing and flicker follow-up — 2026-12-14

- [x] Confirmed Chat has one multiline Rich Edit composer, one in-place placeholder, and the Maya-Web-style single reasoning toggle; line spacing and dock height are calculated from the editor's assigned font.
- [x] Found why ordinary typing did not reliably grow the dock: Rich Edit defaults to `ENM_NONE`, while row growth is handled by the parent's `EN_CHANGE` notification.
- [x] Enabled `ENM_CHANGE` for the one composer editor so existing row-growth logic runs as the user types. No second editor or duplicate placeholder was added.
- [x] Built isolated x64 v0.0.8 candidate `builds/WinManager/composer-change-notification-20261214/.build-20261214-010017-432-a15097`; PE checks passed. MayaNative SHA-256: `565E891EFFD4092640740EF25F9FC09C8CEACB0C558C8CE07A622B17B0B71F7E`; Worker SHA-256: `05027B510131A6560139C3C926DA37D7B363DEDB5A1A831CAA93E6B31119F5BB`. Production files were not replaced.
- [x] All 13 native regression groups passed at `builds/native-regressions/composer-change-notification-20261214/run-20261213-225859-759-4c9ab6`. `git diff --check` passed; Git reported only existing LF-to-CRLF working-copy warnings.
- [ ] Visually verify the composer and reproduce the remaining app/page flicker while typing, navigating, scrolling, and streaming. No Maya Win-Manager process was present during this source check, so the visual gate remains open.
- [ ] Keep Whisper/dictation/voice interaction deferred to v0.0.9-dev until the current composer and visible no-flicker acceptance gates pass.
- Preserve Maya and Broker state. Do not promote production binaries, bump the version, commit, push, tag, or release from this checkpoint.

## Composer resize before paint — 2026-12-14

- [x] Changed the single Rich Edit composer to resize on `EN_UPDATE`, after Rich Edit formats a change but before it paints it; retained `EN_CHANGE` for context-meter updates and empty-placeholder redraw.
- [x] Set the Rich Edit event mask for both notifications. This avoids showing a newly wrapped row clipped at the old editor height before the dock grows.
- [ ] Rebuild and run native regression checks in an isolated candidate; verify typing, explicit newlines, selected-font row height, reasoning toggle, and the reported flicker.
- [ ] Live visual acceptance remains open until the current candidate is observed in Maya Win-Manager on monitor 1 or 3. No Maya/Broker lifecycle action or production binary replacement is included.
- Whisper and voice remain deferred until v0.0.9-dev; do not begin them before composer and no-flicker acceptance pass.

## Flicker repaint batching follow-up — 2026-12-14

- [x] Traced page navigation, scrolling, and composer resizing through `NativeLayoutTransition` and `Place`. Transitions moved controls with redraw disabled, then invalidated child HWNDs one by one before the clipped parent repaint, exposing intermediate layouts.
- [x] Changed layout transitions to defer child invalidation and repaint affected children in one clipped `RDW_NOERASE | RDW_ALLCHILDREN` pass. Applied this to page navigation, page scrolling, and composer row growth while keeping the header outside content damage.
- [x] All 13 native regression groups passed on the full rerun at `builds/native-regressions/run-20261214-000339-525-026997`. The first run failed once in the MCP stdio group; that fixture passed standalone and on the full rerun.
- [x] Built isolated x64 candidate `builds/WinManager/.build-20261214-020453-215-a610aa`; PE checks passed. MayaNative SHA-256: `C42F1B9BC8B59D94EA448BA5F36685F5BE2AAFEE35C3062C5B25A0BB79342B5A`; Worker SHA-256: `8F43BBE0DBF51FC60C1EF625FEEE0F3CEBA220142181F73A4FA4DE7C53E9B2A1`. Production binary hashes stayed unchanged.
- [x] Left the single Manager process already running from the December 13 candidate untouched. No Maya or Broker lifecycle control was issued during this work.
- [ ] Visually verify no flash while typing, growing the composer, switching pages, scrolling, and streaming. Computer Use was stopped by the user with Escape, so the new candidate was not opened and the existing older window was not inspected. Live acceptance on monitor 1 or 3 remains required before starting v0.0.9-dev voice work.
- Whisper and voice remain deferred until composer parity and the no-flicker gate pass.

## Signed-only launches and Brave Search provider — 2026-12-14

- [x] Enforced fail-closed startup: both `MayaNative.exe` and `MayaManagerWorker.exe` must pass Windows Authenticode validation, and the exact signer certificate must also exist in the current user's Personal store with its private key. The update path refuses an unsigned or untrusted installer before requesting elevation; Program Files data provisioning checks both signatures before launching its helper.
- [x] Kept the build `asInvoker`; signing is not used to conceal elevation. Protected Program Files install/update or first-run provisioning can still show UAC. A local self-signed certificate only establishes trust on machines where that certificate is installed and cannot provide SmartScreen reputation to other PCs.
- [x] Built signed x64 candidate `builds/WinManager/signed-only-brave-20261214T082026246Z-a410d3/.build-20261214-102026-457-6b6922`. PE/browser-runtime checks passed; both executables were signed by `CN=Maya Win-Manager Local Publisher` (thumbprint `FA8B8CCD475B77668926C40DC84A5FEDB6FC08AD`). A native runtime smoke accepted the signed Manager and rejected an unsigned source file.
- [x] Installed that signed candidate into the standard `WinManager` root after byte-for-byte backups in `backups/pre-install-signed-launch-gate-20261214T084311791Z-faa52022`. The deployed GUI and Worker hashes match the signed candidate and both remain Authenticode-valid. No process used the root files during replacement; the single already-open signed Manager and Maya were not restarted.
- [x] Updated the Chat web-search provider chain and settings status for Tavily, DuckDuckGo, optional Brave Search, and optional SearXNG. Added a masked Brave key field backed by Windows Credential Manager; expanded native fixtures for Brave result filtering and provider fallback.
- [x] All 13 native regression groups passed at `builds/native-regressions/local-signer-search-confirmed-20261214T083113551Z-61afd6/run-20261214-083113-615-791f74`. `git diff --check` passed.
- [x] Read-only live-state check found one Manager window, PID 34628, on its earlier signed candidate; Maya remains listening on `0.0.0.0:8082` under PID 37696. No Manager or Maya restart was performed.
- [ ] Keep the unsigned Manager launch policy in force for all future builds; use only signed candidates. No new candidate was opened because desktop input returned `GetCursorPos: Access is denied`; retain the existing one Manager instance until visual testing can use the supported UI path.
- [ ] Live web search through Maya Agent remains pending: no supported API key is configured, and the SearXNG upstreams previously challenged/rate-limited this host. Do not claim online search acceptance until the in-app tool returns dated, cited results.
- [x] Rebuilt the current native x64 Broker candidate at `builds/Broker/current-signed-policy-20261214T083947853Z-055d5b/candidate-20261214-083947-922-a3eefb/MayaBroker.exe` (1,189,888 bytes; SHA-256 `3C362863B49DB7FAE79D82C44575F749445331D5FB1A87212B47D96110FC29A9`). PE architecture and no-browser-runtime checks passed; the production Broker was not replaced or started.
- [x] All 17 current Broker offline smoke targets passed at `builds/Broker/tests/current-signed-policy-20261214T083549362Z-021353/offline-smokes-20261214-083549-411-85b4d8`. The HF token authenticated read-only as `DanielMarius`; the token value was not emitted. `D:` has 207.5 GiB free.
- [x] Read-only Maya health returned `ok`, Maya v1.2.16, model `deepseek-v4.1-flash-abliterated`; listener PID 37696 remained on `0.0.0.0:8082`. One signed Manager process (PID 34628) remains open from the earlier signed candidate. Its Maya parent chain uses the Maya-XS virtual environment; the interpreter path under `C:\DMS\tools` is not evidence that the DMS project is running.
- [ ] Live Broker activation, media artifact creation/handoff, model restoration, gallery image/video playback, and HF download must be triggered through the Manager UI; CUA returned `GetCursorPos: Access is denied`, so no Broker process or model switch was started from a side path.
- Do not bump version, replace running binaries, commit, push, tag, or release until the outstanding visual, live search, and Broker acceptance gates pass.

## Composer, update progress, header reflow, and Qwen catalog — 2026-12-14

- [x] Keep Chat's editor, attachment controls, Thinking control, and Send button in one rounded dock. Short drafts stay inline on wide layouts; expanded drafts get a full-width editor row above the bottom toolbar, matching Maya Web. Added regression coverage for the expanded geometry.
- [x] During Maya upgrades, show an amber status pill with the target version, elapsed time, and whether Maya's API is temporarily offline or responding. Do not present expected compile downtime as a dead Manager/server.
- [x] Keep update tracking alive when the update request loses its HTTP response during Maya's shutdown/rebuild. Suppress transient “Server Non Reachable” status over the progress pill, then verify the target version or query Maya's updater state after it returns.
- [x] Reflow the header when the Update button label changes, show an amber disabled “Updating…” button and a pulsing status while Maya rebuilds, and repaint the header background before moved controls so stale labels cannot remain painted.
- [x] All 13 native regression groups passed; an isolated x64 v0.0.8 candidate compiled with PE checks; production executables were not replaced.
- [ ] Visually verify composer typing/growth, Thinking popover, page switches, scrolling, live streaming, and header buttons on monitor 1 or 3. Keep voice/Whisper deferred until the visual gate passes.
- [ ] Add Maya catalog's highest-precision practical Qwen4 model through the Manager. Current live catalog identifies it as Qwen4-35B-A3B UD-Q8_K_XL (62.3 GB, text-only, one request at a time); verify download and installation without switching the active Maya model until runtime-idle state is confirmed.
- Preserve Maya and Broker runtime state. No production replacement, version bump, commit, push, tag, or release in this checkpoint.
- [x] Shorten the update status line so the target, API state, active Manager label, and timer fit the header without wrapping.

## Current-tree Broker and UI acceptance checkpoint — 2026-12-14

- [x] All 17 current Broker offline smoke targets passed at `builds/Broker/tests/current-goal-20261214/offline-smokes-20261214-023128-084-da26ea`. Coverage includes Hugging Face policy/integrity, media selection/artifacts, gallery metadata, vision handoff, MCP cancellation, and SSE proxy streaming; fixtures were synthetic.
- [x] Built the current native x64 Broker as an isolated candidate at `builds/Broker/current-goal-candidate-20261214/candidate-20261214-023300-063-5c4587/MayaBroker.exe` (1,189,888 bytes; SHA-256 `CB47FA1A067AA18542F4E2502BE7DCA63B074FAD36C95474441515A33CA75328`). PE, no-browser-runtime, version, and architecture checks passed. Production Broker was not replaced or started.
- [x] Rechecked Maya after the tests: engine PID 2672 and listener `0.0.0.0:8082` owner PID 37696 remained present. The offline suite made no Maya request and changed no Maya or Broker process.
- [x] Re-read the live catalog: it offers Qwen4-35B-A3B UD-Q8_K_XL (62.3 GB, text-only, one answer at a time); Qwen4-32B is not listed. No Qwen download or model switch was performed.
- [ ] Keep live visual acceptance open for the unsigned Win-Manager candidate, including composer, header, scrolling, page changes, and streaming. The action-time launch confirmation is still pending; use monitors 1 or 3 and leave monitor 2 untouched.
- [ ] Through Win-Manager, download and test Qwen4-35B-A3B UD-Q8_K_XL only in an authorized model-switch window. Keep the existing Maya runtime intact until then.
- [ ] Live Broker activation, media handoff/restoration, gallery image/video playback, and current-candidate vision acceptance remain open. Do not start Broker outside Win-Manager.
## Official Project Maya release search route — 2026-12-14

- [x] Confirmed the upstream endpoint `https://api.github.com/repos/mw00/project-maya/releases/latest` returns a dated release and canonical release page without credentials.
- [x] Added a direct, HTTPS-only GitHub Releases API route for Maya latest-release/version queries, with strict repository URL validation, bounded response size, cancellation, timeout, and clear rate-limit errors. Generic web queries still use the existing provider chain.
- [x] Added fixture coverage for query routing, release tag/date/link formatting, and rejection of off-domain release URLs; added a native live-lookup option for acceptance.
- [x] All 13 native regression groups passed and the live native Project Maya release lookup returned `v1.2.16`, its publication timestamp, and the canonical release URL.
- [x] The live no-key Bing RSS test returned five HTTPS results for `OpenAI`, including the official OpenAI homepage and product pages. Generic results remain best-effort; the direct Maya release route avoids search-ranking ambiguity.
- [ ] Verify the official-release result in Maya Agent UI without sending a request through Maya's currently active API; current UI automation is blocked by `GetCursorPos: Access is denied`.
- [ ] The no-key general-search fallback remains best-effort; the supplied SearXNG instance currently returned no results from Bing/Google and was rate-limited by Brave.
## Harness, search, and Broker continuation — 2026-12-14

- [x] Added an official GitHub Releases API route for Project Maya latest-release/version queries. Native live lookup returned `v1.2.16`, publication time `2026-12-13T14:18:21Z`, and the canonical release page. Generic queries still use the existing provider chain.
- [x] All 13 native regression groups passed at `builds/native-regressions/project-maya-release-20261214-1223/run-20261214-102331-725-5f3b95`, including Harness/web-search fixtures.
- [x] Built signed x64 Win-Manager and Worker candidates at `builds/WinManager/project-maya-release-api-20261214/.build-20261214-122527-115-a472e9`; signatures verified. Production binaries and the one running Manager were not replaced or restarted.
- [x] All 17 Broker offline smoke targets passed at `builds/Broker/tests/current-goal-followup-20261214/offline-smokes-20261214-103110-692-45fa01`. Synthetic tests covered HF policy/integrity, artifacts/gallery metadata, media selection, vision payloads, Maya handoff shape, HTTP/SSE streaming, and reparse-safe paths; no live Broker or model was started.
- [ ] UI automation remains unavailable: after fresh Manager window selection, `GetCursorPos` returned `Access is denied`; screenshots captured only a black field with a colored stroke. Do not claim visual acceptance from the accessibility tree alone.
- [ ] Continue Chat/Chat Defaults/Usage/composer visual checks and Maya Agent in-app search validation when the Manager UI can be controlled. Keep Maya's active API untouched.
- [ ] Live Broker activation, media handoff/restoration, real HF transfer, and gallery image/video playback remain open and must run through Win-Manager; do not start Broker from a side path.
- No production replacement, version bump, commit, push, tag, or release was made. Preserve the current Maya/Manager state.
## Search dispatcher acceptance — 2026-12-14

- [x] Routed native live-search acceptance through the registered Maya Agent tool entry point, `MayaAgentExecuteWebTool("web_search", ...)`, so the test covers tool dispatch as well as the provider implementation.
- [x] Re-ran all 13 native regression groups at `builds/native-regressions/project-maya-release-dispatch-20261214/run-20261214-103841-700-c83978`; all passed.
- [x] Recompiled the native web-search test and ran its live dispatch option at `builds/native-regressions/run-web-tool-entry-20261214-105148-498-26c8cc`; it returned official tag `v1.2.16`, publication timestamp `2026-12-13T14:18:21Z`, and the canonical release page. This used the Windows HTTPS client and did not send a request to Maya's model API.
- [x] A separate native harness called the same registered `web_search` entry point for the generic query `OpenAI`; it returned five HTTPS results through DuckDuckGo at `builds/native-regressions/run-generic-tool-web-20261214-105634-349-a7b6a6`.
- [ ] In-app model-driven tool use and all visual UI gates remain pending. Computer Use could read accessibility state on the single Manager but failed input with `GetCursorPos: Access is denied`; screenshots were not visually usable.

## Resumed native and Broker verification — 2026-12-14

- [x] Re-ran all 13 native regression groups on the current working tree at `builds/native-regressions/goal-resume-20261214/run-20261214-150216-601-221bc6`; chat streaming, harness transport/events, MCP, Skills, catalog, settings, and window geometry fixtures passed.
- [x] Re-ran all 17 Broker offline smoke targets at `builds/Broker/tests/goal-resume-20261214/offline-smokes-20261214-145859-644-4b8fc9`; all passed using synthetic fixtures.
- [x] Built and signed a current x64 Broker candidate at `builds/Broker/goal-resume-candidate-20261214/candidate-20261214-150137-240-eca7dc/MayaBroker.exe` (1,193,264 bytes; SHA-256 `D6F40C68918C4E176A46D610A790CF2F1E8D89A8869E02C87FEF2147CD249870`). PE and no-browser-runtime checks passed; production Broker was not replaced or started.
- [x] Rechecked the isolated Manager and Worker candidate signatures: both are valid under the local Maya Win-Manager publisher certificate. Manager SHA-256 `7631FC2D40CA13D336AD3E52A47A3E9CD5B981DE1826CFCB1C623EA3389288B8`; Worker SHA-256 `850E8690A5B8040E52E61447D627A9961F0E1E56B2837334D66FF4D60B851822`. The manifest is `asInvoker`.
- [x] Native `web_search` live tests returned the official Project Maya release tag, publication date, and URL, plus five HTTPS results for a generic Bing RSS query. No Tavily credential is configured, so generic no-key results remain best-effort; the model-driven in-app tool loop has not been exercised.
- [x] A current-tree C++ probe called the registered `MayaAgentExecuteWebTool("web_search", ...)` path for three generic queries. DuckDuckGo returned five HTTPS results for OpenAI API documentation; two provider failures fell through to Bing RSS, which returned five results each for Microsoft WinHTTP and NVIDIA CUDA documentation. The probe used no Maya model/API request. This is sample coverage, not proof of long-term provider availability or model-driven tool selection. Output: `builds/native-regressions/goal-resume-20261214/live-tool-dispatch-20261214-151513-612-0aec91`.
- [x] Maya remains healthy on v1.2.16 with `deepseek-v4.1-flash-abliterated`; engine PID 2672 and the `0.0.0.0:8082` listener owner PID 37696 were preserved. No Maya request or lifecycle action was issued.
- [ ] Visual acceptance is still open: no Manager process is running. Computer Use returned `GetCursorPos: Access is denied` both when interacting with Explorer and when attempting to launch the signed candidate. Do not claim Chat, Chat Defaults, Usage, composer, scrolling, or gallery visuals are verified.
- [ ] Live Broker activation, media handoff/restoration, authenticated HF transfer, and gallery image/video playback remain open and must be initiated through Win-Manager; do not start Broker from a side path.
- No production binary was replaced; no version bump, commit, push, tag, or release was made.
- Current-state recheck: no Maya Win-Manager or Broker process is running. Maya listener `0.0.0.0:8082` remains owned by PID 37696. Computer Use could not launch the signed candidate (`GetCursorPos: Access is denied`). No Manager or Maya lifecycle action was performed.

## v0.0.8-dev Rev 4 — Chat follow, tools, thoughts, composer — 2026-12-14

- [x] Traced transcript updates and found that streaming always forced the view to the end, while answer completion also unconditionally jumped down. Added a follow-latest latch: new messages and changed chats follow automatically; scrolling up pauses it; reaching the bottom or pressing `Latest` resumes it.
- [x] Reworked expanded reasoning text to use the normal readable transcript color and remove the inconsistent italic styling. Kept the existing in-place expand/collapse path so opening or hiding thoughts does not rebuild the whole conversation.
- [x] Made the single native composer shorter: 40 px minimum input/toolbar, 8 px single-line vertical padding, with multiline sizing still tied to the selected font. It remains one editor and grows by row.
- [x] Strengthened Maya Agent instructions so a registered tool is called in the current turn instead of asking the user to run or enable it. Tool activity now names the tool and shows running/completed/failed status; common built-ins and MCP names display as readable labels.
- [x] Clear explicit web-search, weather, and direct-URL requests now dispatch the matching native built-in before relying on Maya's function-call formatting. The same tool execution, visible status/result, and answer-synthesis path is used; successful calls are not repeated for the same turn.
- [x] Selecting a chat resets its follow-latest latch and opens at the latest message. The native follow latch tracks streaming while at the bottom and pauses when the reader scrolls away. Thought expansion/hiding remains an in-place transcript update; the composer remains one font-sized editor which grows by line.
- [x] All 13 native regression groups passed after the forced-tool change at `builds/native-regressions/v0.0.8-dev-Rev4-agent-autodispatch-chat/run-20261214-161927-392-7d33f9`.
- [x] Ran the native `web_search` executor's live official-release check; it returned Maya v1.2.16, published `2026-12-13T14:18:21Z`, with the canonical GitHub release URL from GitHub Releases metadata. This validates the search executor without sending a Maya model/API request; automatic tool selection inside the live Manager still requires UI acceptance.
- [x] Built a locally signed x64 Rev 4 candidate at `builds/WinManager/v0.0.8-dev-Rev4/.build-20261214-182143-154-014292`. Manager SHA-256: `A31A5BB8AD4B624DD2B5AD0F8B9F7ADD2B29056C41D6843D0D323743CDE0F47B`; Worker SHA-256: `B1DD037E796DDDB88EC49DC08A1813747A22482B8C01789892190FC1F0275488`. Both signatures validate under `Maya Win-Manager Local Publisher` (thumbprint `FA8B8CCD475B77668926C40DC84A5FEDB6FC08AD`).
- [x] Investigated the remaining Windows run warning. The candidate has no `Zone.Identifier` stream; its Authenticode signature validates, and its self-signed publisher certificate is in the current user's Root and TrustedPublisher stores, yet Windows still starts `CHXSmartScreen`. Microsoft documents self-signed signing as equivalent to unsigned for SmartScreen; even a public OV/EV signature can still warn until publisher or file reputation builds. Store distribution is Microsoft's listed path that avoids SmartScreen download warnings. [Microsoft SmartScreen reputation guidance](https://learn.microsoft.com/en-us/windows/apps/package-and-deploy/smartscreen-reputation).
- [x] Researched the no-cost distribution route: Microsoft documents that Store-packaged MSIX Win32 apps get complimentary Microsoft signing and hosting, and its current Partner Center guide says individual developer accounts have no registration fee. This could remove the end-user SmartScreen warning without the rejected paid SignPath subscription. Packaging is not yet adopted; compare Store install behavior with Maya Win-Manager's custom install-path and runtime-data requirements before changing the release channel. [Win32 Store distribution](https://learn.microsoft.com/en-us/windows/apps/distribute-through-store/how-to-distribute-your-win32-app-through-microsoft-store), [developer account setup and fees](https://learn.microsoft.com/en-us/windows/apps/publish/partner-center/open-a-developer-account), [SmartScreen reputation](https://learn.microsoft.com/en-us/windows/apps/package-and-deploy/smartscreen-reputation).
- [ ] Verify `Hide thoughts`, scroll-away/pause/resume, automatic follow to the newest answer, composer typing/newlines/font scaling, and tool-call streaming in the signed Manager UI. Source/regression checks are not visual acceptance.
- [ ] Exercise model-driven tool selection only when Maya's active workflow allows a request. No Maya API request, stop, restart, or Broker start is authorized here.
- [x] Refreshed all 17 Broker offline smoke targets against the current tree at `builds/Broker/tests/offline-smokes-20261214-164627-195-23e7ad`; all passed using synthetic fixtures. No Maya, Broker service, ComfyUI, model backend, or authenticated HF request was started.
- Current native tool scope is built-in web search, page fetch, weather, selected Agent Skills, Maya Broker media when ready, and tools advertised by configured MCP servers. The Drakula/Hermes tool suites are still optional MCP integrations, not copied standalone implementations; the Malkah repository could not be read because the host alias and SSH authentication were unavailable. This Rev 4 change makes clear web/weather/page requests deterministic; broad Hermes/Drakula tool parity and live-model tool acceptance remain open until each capability has an implementation and acceptance test.
- Preserve Maya and other active workloads. Do not bump version, commit, push, tag, or release until the open UI and Broker acceptance gates pass.

## Rev 8 recording clarification and current window check — 2026-12-15

- [x] Daniel clarified that `MayaNative_HIOSSy5qbX.mp4` shows Win-Manager v0.0.8-dev Rev 8. Frame samples at 5, 7, 9, 11, 14, and 18 seconds show the transcript widening to about 1,315 px while the composer stays near 920 px, leaving large side gutters. The composer remains bottom-docked; this recording does not cover typing, multiline growth, or streaming/flicker, and is not acceptance evidence for newer code.
- [x] The current `NativeComposerBounds` implementation removes that 920 px cap and follows the chat column with 16 px side insets. Added regression assertions for 820 px and 1,500 px chat columns, including the wide panel's left/right bounds.
- [x] All 14 native regression groups passed after the composer-width assertions at `builds/native-regressions/run-20261215-035852-546-a60641`.
- [x] Read-only inventory confirms one Win-Manager process (PID 10804, Rev 8) on `\\.\DISPLAY1`; display 2 is 1280×720 and Explorer windows are on `\\.\DISPLAY9` (monitor 3). The isolated Rev 17 candidate has a valid local Authenticode signature. CUA reads the Manager accessibility tree but screenshots return wallpaper; Explorer keyboard input failed with `GetCursorPos: Access is denied`, so Rev 17 was not launched. No Maya or Broker lifecycle action was taken.
- [ ] Keep the Rev 17 visual gate open: verify single-field composer behavior, newline growth, Hide thoughts, scroll/follow, page transitions, and streaming in the signed candidate on monitor 1 or 3. Preserve the single-window requirement and leave Maya untouched.

## Search relevance follow-up — 2026-12-15

- [x] Fixed CamelCase tokenization so multi-boundary names such as `MayaWinManager` split while single-boundary brands such as `GitHub` remain intact. Added result-path matching and a stronger minimum match count; the built-in You.com MCP results now pass through the same query relevance filter as Bing RSS.
- [x] All 14 native regression groups passed at `builds/native-regressions/search-relevance-20261215-052338/run-20261215-032338-950-cd5ba8`, including valid repository/CUDA matches and rejection of an unrelated “NCT Win Manager” result.
- [x] The integrated native `web_search` returned HTTPS results for `weather Oradea Romania today` and the official Project Maya v1.2.16 release API returned its tag, publication time, and URL. Search transport is verified without sending a Maya model/API request.
- [ ] Weather search snippets included stale-looking 28–29°C values for December, so source relevance is not weather-accuracy acceptance. The exact Win-Manager repository query now fails closed rather than returning unrelated results; during the live check You.com was rate-limited, DuckDuckGo returned HTTP 202, and Bing RSS had no relevant hit. A stable configured provider or better fallback coverage remains needed for reliable generic search.
- [ ] Model-driven tool selection, visual Manager acceptance, and the live Broker tests remain open. No Maya request or lifecycle action was issued.

## Short-query and weather validation — 2026-12-15

- [x] Tightened relevance matching for short searches to require every remaining query term; added fixtures that reject Târgoviște for an Oradea query while accepting Oradea sources. The full 14-group suite passed at `builds/native-regressions/search-short-query-20261215-053347/run-20261215-033347-147-d2eab5`.
- [x] Live Bing RSS returned five Oradea-specific pages for the concise query `weather Oradea`. The longer `weather Oradea Romania today` query was rejected after Bing returned Târgoviște, rather than passing the wrong city.
- [x] Added a direct live-test entry for `weather_forecast` through `MayaAgentExecuteWebTool`; all 14 native regression groups passed at `builds/native-regressions/live-weather-cli-20261215-053816/run-20261215-033816-868-6f5342`. The live tool returned dated Bucharest-local forecasts for 2026-12-15 and 2026-12-16 from Open-Meteo. This validates the forecast executor, not model tool selection.
- [ ] Keep model-driven tool selection, visual Manager acceptance, and live Broker tests open. No Maya model/API request or lifecycle action was issued.

## Broker candidate and offline smoke check - 2026-12-15

- [x] All 17 offline Broker smoke targets passed against the current tree at builds/Broker/tests/offline-smokes-20261215-040547-436-62f36e. Tests used synthetic/local fixtures and did not contact Maya or Hugging Face, mutate Credential Manager, or start Maya, Broker service, ComfyUI, or a model backend.
- [x] Built an isolated x64 Broker candidate at builds/Broker/candidate-20261215-040730-638-d76c26/MayaBroker.exe (1,193,264 bytes; SHA-256 1FD598DE8F263C4C0C1F696341552DEDA2A0C1D51B070C09960068F5223F7D75). PE checks passed with no browser-runtime imports; Authenticode is valid for CN=Maya Win-Manager Local Publisher. A hidden --version self-test returned 0.0.1, x64, exit code 0.
- [x] Maya remains maya-ds4.exe PID 2672; listener 0.0.0.0:8082 remains owned by PID 37696; the single Win-Manager remains Rev 8, PID 10804. The candidate self-test exited; no Broker service or ComfyUI process was left running.
- [ ] Live Broker activation, Maya unload/restore and context handoff, real artifact generation, authenticated HF transfer, and gallery playback remain open. Rev 17 visual acceptance is also open because desktop input returned GetCursorPos: Access is denied. No Maya API request or lifecycle action was issued.

## v0.0.8-dev Rev 18 - search-provider reliability - 2026-12-15

- [x] Reordered the native web-search fallback chain so configured Tavily, Brave Search, and SearXNG run before keyless You.com MCP, DuckDuckGo, and Bing RSS. Updated the tool description, chat settings status, and saved-key message to match.
- [x] All 14 native regression groups passed at `builds/native-regressions/run-20261215-042518-305-b50d32`.
- [x] Live integrated `web_search` for `weather Oradea` returned five city-specific HTTPS sources through Bing RSS after You.com rate-limited and DuckDuckGo returned HTTP 202.
- [ ] Live generic repository search for `Maya Win-Manager DanielMarius GitHub` and `MayaWinManager GitHub` failed: You.com was rate-limited or had no relevant result, DuckDuckGo returned HTTP 202, and Bing RSS had no sufficiently relevant result. No Tavily or Brave key and no SearXNG endpoint are configured. Tavily's current documentation reports a free Researcher plan with 1,000 monthly credits and no card ([pricing and usage limits](https://help.tavily.com/articles/8298987937-billing-credits-usage-limits)); a user-owned key is still needed to live-verify that provider.
- [x] Built and verified the signed x64 candidate at `builds/WinManager/.build-20261215-063213-128-b87b23`. Manager SHA-256: `C67D630BAB267E8407DDD8F1F679620DCD165B45355A39B9EACC4CA1958640A9`; Worker SHA-256: `12C3E496F9FAF6A935DAE29C6B1B8A2B79BBC47CF2D3967C3CF34B26FC3E757C`. Both are version `0.0.8`, signed and verified by `CN=Maya Win-Manager Local Publisher`, x64, with no browser-runtime imports.
- [x] The running Maya process (PID 2672), 8082 listener (PID 37696), and single Rev 8 Manager (PID 10804) remain unchanged. Candidate was not launched; no Maya API request or Broker service was started.
- [ ] Model-driven web-search acceptance, visual Manager acceptance, and live Broker handoff/gallery acceptance remain open. Desktop interaction previously returned `GetCursorPos: Access is denied`; preserve the current Manager and Maya processes.

## v0.0.8-dev Rev 19 - GitHub repository lookup and Rev 8 resize review - 2026-12-15

- [x] Reviewed `MayaNative_HIOSSy5qbX.mp4` as Rev 8 reference footage. It shows the outer window being resized: the transcript widens while the old composer remains bottom-docked at a 920 px cap, leaving side gutters. No typed draft is shown, so this footage does not verify multiline growth, streaming, or the current source visually.
- [x] The current composer layout already removes that cap, follows the chat column with 16 px side insets, and has wide-window geometry assertions. All 14 native regression groups passed at `builds/native-regressions/run-20261215-050931-101-3f872e`.
- [x] Added an official public GitHub repository Search API path for GitHub repository intent. It tries at most two serial query variants, validates canonical repository links and relevance, and falls back to the general web-search providers when GitHub is rate-limited or unhelpful.
- [x] The live `web_search` test returned `DanielMarius/MayaWinManager` and its official URL directly from GitHub's Search API. No Maya model/API request was sent.
- [x] Updated the native web-search user-agent labels to `0.0.8-dev`; corrected the title revision from stale Rev 16 to Rev 19 and updated its fixture.
- [x] Built signed x64 candidate `builds/WinManager/.build-20261215-071133-701-50624b`; both executables have valid local Authenticode signatures. PE x64 and no-browser-runtime checks passed; the standard-user manifest is `asInvoker`. Production files were not replaced and the candidate was not launched.
- [x] Rechecked workflow ownership: the single Rev 8 Manager is PID 10804; Maya's `0.0.0.0:8082` listener remains PID 37696. No Broker process was started; Maya received no request and was not stopped or restarted.
- [ ] Visual acceptance remains open because the signed Rev 19 candidate was not launched. Keep the existing Manager open until desktop input is available; preserve the rule against launching unsigned builds.
- [ ] Model-driven tool selection, current Chat/Chat Defaults/Usage/composer visuals, and live Broker handoff, artifact, HF transfer, and gallery playback remain open. Do not disturb Maya's active workflow to test them.

## Current continuation check — 2026-12-15

- [x] Maya's read-only `/slots` endpoint reports `is_processing: true`; no model request, Broker startup, or Maya lifecycle action was issued.
- [x] Re-ran the 17-target offline Broker smoke suite against the current tree at `builds/Broker/tests/offline-smokes-20261215-052220-246-75bf23`; all targets passed with synthetic fixtures. The runner did not contact Maya or Hugging Face, mutate Credential Manager, or start Broker, ComfyUI, or a model backend.
- [ ] Visual Manager acceptance and live Broker handoff/restoration, artifact generation, authenticated HF transfer, and gallery playback remain open. Keep live work routed through Win-Manager and wait for Maya to be idle before any request-bearing test.

## Native general-search fallback check — 2026-12-15

- [x] The integrated native `web_search` executor returned five HTTPS results for `Windows C++ AI agent tool calling` through its DuckDuckGo fallback; four were directly about Windows agent tools or C++ agent frameworks. You.com was rate-limited. Output: `builds/native-regressions/live-checks/20261215-053720-882-888c87`.
- [x] A first invocation accidentally passed only `Windows` because `Start-Process` split the unquoted test argument. That broad result is excluded; the quoted rerun confirmed the full query reached the search tool.
- [ ] This validates the standalone search executor, not model selection inside Maya Agent. Maya still reports `is_processing: true`, and Computer Use input still fails with `GetCursorPos: Access is denied`; preserve the active runtime and keep live in-app validation open.

## Runtime isolation and standalone Agent audit — 2026-12-16

- [x] Verified the Maya-local Python 3.11.9 runtime at `runtime/Python311`; `.venv/pyvenv.cfg` and the venv interpreter both resolve to that Maya-owned path. `START-MAYA.bat` launches through `.venv` and the launch source has no hardcoded `C:\DMS` runtime path.
- [x] Current Maya child processes still show `C:\DMS\tools\Python311\python.exe` because they were launched before the local runtime switch. Left the live engine and DMS files untouched; do not move the old runtime while those processes may still load from it. Confirm the next authorized Maya launch stays under `Maya-XS`.
- [x] Classified the remaining `C:\DMS` contents: InfiniteYou weights and Kohya tools are DMS assets; the Python runtime is generic and is still used by the current Maya process tree. No Maya model, config, or engine binary is stored there.
- [x] Confirmed Maya Agent is native C++ in the Manager release path. `package-release.ps1` excludes the DeepSeek Harness and Node runtime; the pinned Harness package under `tools/harness-runtime` is for development/integration tests only.
- [ ] Visual Chat, Chat Defaults, Usage, composer and monitor acceptance remain open. No Manager process was present in the current process check; Maya stays running.
- [ ] In-app model-driven web-search acceptance and Broker live handoff, artifact generation, authenticated HF transfer, and gallery review remain open; perform them through Maya Win-Manager when its signed candidate can be opened safely.

## Maya runtime separation follow-up - 2026-12-16

- [x] Read-only process trace showed Maya command lines under `Maya-XS`, while Python child images resolved to `C:\DMS\tools\Python311\python.exe` (PIDs 35544, 24788, 29076, and 42056). The children started before the Maya-local runtime switch; this is a stale live process dependency, not Maya files stored in the DMS project.
- [x] Verified `.venv` now reports `Maya-XS\runtime\Python311\python.exe` as its base executable. The Maya-owned Python 3.11.9 and virtual environment are already in the Maya directory.
- [x] `C:\DMS` contains `models\infiniteyou` and `tools\installers`, `tools\kohya_ss`, and `tools\Python311`; no Maya model, config, or engine binary was found there. Left these DMS assets and the active Python runtime untouched.
- [x] Updated `START-MAYA.bat` and Win-Manager fresh-install preflight to validate and prefer Maya's bundled `runtime\Python311` before system Python. Added fixture coverage for bundled-runtime preference while preserving the system-Python fallback case.
- [x] Built signed isolated x64 candidate `builds\WinManager\.build-20261216-053700-881-2e31c6`; PE and Authenticode checks passed. The Worker update fixture passed, including the new Maya-local runtime case. It did not contact the production Maya API.
- [x] Final read-only check: Maya still owns the listener on `0.0.0.0:8082` (PID 29076). No Maya or DMS process was stopped, restarted, or modified. No Win-Manager process was present at the final check.
- [ ] The currently running Maya tree still has open processes using the DMS Python executable. Do not move that Python directory while those processes are live. After an explicitly authorized Maya restart, confirm every Maya child resolves under `Maya-XS`; only move an item if it is proven Maya-owned and not needed by DMS.

## Maya Agent workspace and connected tools - 2026-12-21

The goal is a standalone native Windows agent with a selectable workspace and explicit access modes. Maya Engine continues to provide inference. DeepSeek Harness, Drakula and Hermes remain optional references.

- [x] Add composer workspace selection and per-chat Normal/Full access. Normal asks for changes, commands and desktop interaction. Full allows enabled tools to run without per-call approval. Workspace shell commands can access the wider system and network.
- [x] Add workspace file listing, search, read, log tail, backed-up edits, creation, development commands, PowerShell and Git status, selected-file commits, push and GitHub pull requests.
- [x] Add Windows app discovery, launch, accessible window controls and desktop screenshots. Screenshot content is attached to chat and passed to a vision-capable model when available.
- [x] Normalize place names with accents and country matching for Open-Meteo forecasts. Ask for the country when results are ambiguous.
- [x] Add per-user DPAPI-encrypted preferences, local calendar events, reminders and Windows notifications. Scheduled notifications require Win-Manager to be running with the plugin enabled.
- [x] Add opt-in AdGuard Home status, statistics, query log, custom rules and filter subscription controls for private IPv4 addresses. Configure the endpoint and optional credentials in Plugins/Skills. HTTP credentials travel unencrypted, so use HTTPS where available.
- [x] Add Hugging Face inference, public and authenticated file access, model cards, dataset samples, paper search, account/repository listing, repository creation, file upload and Space pause/restart. Configure accounts in Plugins/Skills without starting Broker. Tokens use Windows Credential Manager. Transfers stream to new workspace files up to 100 GiB; basic LFS uploads support files up to 5 GiB. Unsupported transfer methods fail explicitly.
- [x] Run isolated native regression tests, including private desktop/UI Automation, workspace boundaries, approvals, encrypted local data and transfer URL validation. Check public Hugging Face and Open-Meteo endpoints and read-only Windows app discovery. Build a locally signed x64 candidate without replacing the running application.
- [ ] Verify model-driven selection and live desktop screenshot, notifications, authenticated Hugging Face writes/inference, GitHub writes and AdGuard access with the user's own configured services. These require explicit in-app actions and were not performed by the isolated fixtures.
