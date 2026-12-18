# Maya Broker plan

## Rev 76 — Continuity verification — 2026-12-17

- The signed native build passed 19 offline Broker targets. Isolated real CPU SD 1.5 generation, gallery SHA-256, fixture vision, streamed continuation and mock Maya restoration passed in builds/Broker/tests/service-20261217-073938-060-c0e09e.
- Maya was untouched during this integration test. Live GPU handoff and matching non-ablated slot reuse remain unverified.

## Startup trust — v0.0.8-dev Rev 71 — 2026-12-17

- Require a trusted native media runtime before Broker takes over Maya. Report untrusted runtimes as not ready.
- The 19-target offline suite verifies rejection before any mock Maya request. The signed Rev 71 service passed the real CPU SD 1.5 integration with mock Maya, gallery SHA-256, fixture vision and streamed continuation at `builds/Broker/tests/service-20261217-015818-456-d02efb`.
- Live GPU handoff and exact KV recovery remain unverified.


## Verification checkpoint — v0.0.8-dev Rev 70 — 2026-12-17

- Require a trusted locally signed media server before handoff. The build script signs and verifies the server; synthetic fixtures use a test-only exception.
- The isolated real CPU SD 1.5 integration passed after this change. Evidence is in `builds/Broker/tests/service-20261217-005731-194-de492a`. Live GPU handoff and exact KV recovery remain unverified.

## Verification checkpoint — v0.0.8-dev Rev 69 — 2026-12-17

- Win-Manager's Broker preflight passed against Maya v1.2.21 with the 1214 model loaded and idle. CUDA 12.8 and the local SD 1.5 checkpoint were present.
- The isolated native service integration generated a real SD 1.5 image on CPU, verified gallery SHA-256, fixture vision, streamed agent continuation and restoration of mock Maya. Evidence is in `builds/Broker/tests/service-20261217-004115-018-738340`.
- The test used a bounded Windows job and a mock Maya server. Live GPU handoff and restoration remain unverified and would interrupt the live engine. Exact in-memory KV preservation is not guaranteed.
## Verification checkpoint — v0.0.8-dev Rev 41 — 2026-12-16

- The isolated native Broker integration suite passed against the Maya HTTP server using a scripted CPU-only engine. It verified authenticated MCP tools, synthetic media generation, gallery SHA-256, fixture vision, streamed agent continuation, failure recovery, and restoration of the mock service.
- Evidence is in builds/Broker/tests/service-20261216-100616-845-2e7f53. Reproduce with Broker/tests/build-service-integration.ps1 -MayaRoot <Maya root>. The test uses a private Windows job and loopback port.
- The production Maya engine and Manager were not restarted. Live GPU media generation and actual Maya stop, load and restoration remain unverified and require explicit authorization. Exact in-memory KV preservation is not guaranteed.

## Verification checkpoint — v0.0.8-dev Rev 39 — 2026-12-16

- The signed native Broker is installed. Maya remains running in Maya-only mode. The Manager's read-only prerequisites check passed.
- All 18 offline targets passed, including a synthetic HTTP handoff covering media output, gallery, restoration, busy rejection, and failed recovery.
- The Broker read the saved Hugging Face account and listed 275 repositories. A pinned public Safetensors file of 65,616 bytes downloaded successfully and matched its published SHA-256. Private and gated access remain unverified.
- The signed Manager displayed historical gallery artifacts and attached an image to Chat for a successful vision response. The repository browser was checked with a typed ID and file-size labels.
- Live GPU generation, Broker activation, and Maya restoration are still unverified for this revision. A live handoff interrupts Maya and needs explicit authorization. Disk slot retention is conditional and exact in-memory KV persistence is not guaranteed.

## Native Broker candidate build — v0.0.8-dev Rev 32 — 2026-12-16

- Current Broker sources compiled as a native x64 executable at `builds/Broker/candidate-20261216-025905-561-401e58/MayaBroker.exe`; SHA-256 `6ED5E6FCD1F66301BAA3B7A10251E2C72DD482E4F28E660CD2E1A9B7AC78A131` (1,193,264 bytes).
- Authenticode validated as `CN=Maya Win-Manager Local Publisher`. The candidate-only build's `--version` self-check passed. The root/production Broker executable was not replaced and the candidate was not started as a service.
- The 17 current-source offline smokes passed immediately before the build. They use local/synthetic fixtures; no Maya handoff, media backend, Hugging Face asset download, or gallery UI was exercised.
- Continue live checks only through Win-Manager after signed-candidate launch and a safe Maya-idle preflight. Keep Maya's current lifecycle unchanged until that gate passes.

## External Hugging Face account check — 2026-12-16

- Using the user-authorized token file `C:\Users\Daniel\Documents\HF.txt`, the official Hugging Face `whoami-v2` endpoint authenticated as `DanielMarius`; the token was read into process memory and was not printed.
- The authenticated model-list request returned 275 repositories. The response included the `private` field and reported 0 private and 0 gated entries for this account query.
- This verifies the account token and repository listing only. It does not prove that the Broker reads its Credential Manager alias, accesses a private/gated repository, downloads an asset through its own client, or presents that asset in the Manager gallery. No model file was downloaded.
- Keep authenticated Broker-download and gallery acceptance open; perform it through Maya Win-Manager when the signed candidate is available for UI testing.

## Current offline validation — 2026-12-16 (Win-Manager v0.0.8-dev Rev 30)

- All 17 Broker offline smoke targets passed at `builds/Broker/tests/rev30/offline-smokes-20261216-011928-041-e27fc2`. Coverage included artifact/gallery path safety, HF redirect and integrity policy, video frame parsing, vision/Maya handoff payloads, HTTP/MCP cancellation, and streamed proxy behavior.
- Tests used synthetic/local fixtures; no Maya or Broker service, ComfyUI, external media backend, or Hugging Face transfer was started.
- Live Broker activation/handoff remains pending. Current inventory found multiple Maya-related Python launchers; resolve listener/process ownership and perform a read-only Broker preflight before any lifecycle-changing live test.

## Current-source validation — 2026-12-15 (Win-Manager v0.0.8-dev Rev 14)

- The current native offline smoke suite passed all 17 targets at `builds/Broker/tests/v0.0.8-dev-Rev14-current/offline-smokes-20261215-005734-311-905202`. The run covered gallery/path defenses, HF policies and integrity, HTTP/MCP cancellation, vision payloads, and streamed proxy behavior; it used synthetic fixtures and did not start a media backend.
- The current Broker source compiled as x64 with no browser-runtime imports and a valid local Authenticode signature. Isolated candidate: `builds/Broker/v0.0.8-dev-Rev14-current/candidate-20261215-005915-197-da1001/MayaBroker.exe`, 1,193,264 bytes, SHA-256 `34524B2F63B1763F097E54431C4B80CF791DF86D0EDC39BDF5707D44C11037F4`. Production Broker was not replaced.
- The read-only candidate preflight returned `maya_busy:true`, `maya_queued:0`, `ready:false` and declined activation. It made no Maya lifecycle changes. Current-source live handoff was therefore not attempted.
- The candidate read the existing `daniel-hf` Credential Manager alias without returning token material. Its account-specific model repository request returned 275 entries, `token_exposed:false`, and zero private entries. Authenticated/private repository access cannot be proven from this account's currently listed repositories.
- The current candidate also downloaded one account-owned 65,616-byte `.safetensors` file using a pinned 40-character commit. The resulting file matched Hub SHA-256 metadata, its Safetensors header parsed with one tensor, and the Broker reported `token_exposed:false`. The asset was not loaded and is only a bounded downloader/format check, not an inference model.
- Read-only local Broker queries returned 19 gallery artifacts, the registered `media_catalog` and `media_generation` MCP tools, and one configured media-root entry. These CLI results do not prove the Win-Manager gallery UI or current-source media generation/restoration.
- Current live Broker acceptance and visual Manager gallery acceptance remain open. Earlier live generation/restoration evidence from 2026-12-11 is retained above and is not being presented as a test of this candidate.

## Offline validation — 2026-12-12

- The native offline Broker smoke suite passed all 17 targets. Output is retained under `builds/Broker/tests/offline-smokes-20261212-021004-141-a90b04`; the fixtures cover media selection/artifacts, gallery path and reparse defenses, Hugging Face account/download/integrity policies, loopback HTTP and MCP cancellation, vision request/handoff, and streamed proxy responses. Tests used synthetic fixtures and did not start a media model backend.
- A read-only post-suite Maya health check reports `ok`, v1.2.11, and `deepseek-v4.1-flash-abliterated`. The Maya Engine and Broker were not stopped or restarted. Manager gallery UI acceptance remains open.

## Latest live validation — 2026-12-11 (MCP media handoff and restoration passed)

- Read-only preflight through the existing Broker on port 8082 reported `ready`, no media lease, Maya idle with zero queued requests, and health `ok` with `deepseek-v4.1-flash-abliterated` loaded.
- `live_media_memory_acceptance.ps1 -RunLiveMediaTest -Steps 18` completed one 512x512 SD 1.5 image request through the native MCP stdio bridge. The request succeeded without timeout cancellation; Maya unloaded for media generation and the media process was observed.
- Broker returned to `ready`, the media lease cleared, and Maya health returned `ok` with the same model loaded, `busy:false`, and `queued:0`.
- System-wide GPU use was 14,740 MiB before, 1,052 MiB minimum during handoff, and 14,733 MiB after (13,688 MiB observed drop). WDDM telemetry is aggregate and does not prove per-process GPU release. Maya working set measured 5,384 MiB before and 55,175 MiB after; available RAM measured 52,997 MiB before, 52,712 MiB minimum, and 53,125 MiB after. These samples do not establish exact RAM freed or a stable post-load baseline.
- The gallery grew from 14 to 15 artifacts. New PNG: `gallery/artifact-EFA2716932A14DCDA6A7004846C7624C.png`, 352,907 bytes, SHA-256 `104dc0b654286246a57eee675be659c6e3622552754644b85af023fd72d481c1`; manifest records the synthetic blue-sphere prompt, SD 1.5 checkpoint, seed 43, and 512x512 dimensions. The image was visually inspected. This run did not verify the Win-Manager gallery UI or a Hugging Face download.
- This live handoff supersedes the incomplete restoration state recorded on 2026-12-07. It does not restart the Broker service, prove live chat web search, or validate vision through Maya Agent.

## Historical live validation — 2026-12-07 (recovery incomplete at that time)

- Maya `VERSION` and private `/health` both report v1.2.4, which is the latest Project Maya release; no engine update or restart was needed.
- The authorized idle media run created `Broker/gallery/artifact-213237AD24DC4E62AD93BE94B7BD7322.png`. Maya's model unloaded for media generation and returned loaded; sampled GPU use fell from 14,481 MiB to 896 MiB and returned to 14,410 MiB.
- Overall acceptance failed after generation: the running Broker remained `failed` with `media_lease=true` because its process-ownership check recognized only root profiles, while Broker's private Maya command uses `Broker/runtime/maya-ds4-abliterated.json`.
- Source now matches the exact selected config path. Four native regression fixtures passed, a read-only probe recognized the five actual private-runtime processes, and an x64 Broker candidate compiled. At that time, the production Broker was still the old in-memory build and its API remained in recovery. No process was force-stopped outside Win-Manager.
- The live MCP acceptance script checks JSON-RPC `result.isError` as well as top-level errors. Parser and success/error payload checks passed. The unresolved recovery condition from this dated snapshot was subsequently cleared by the 2026-12-11 live acceptance above.
- Rebuilt the native Broker candidate at `builds/Broker/candidate-20261207-121015-478-5a0721` (x64, SHA-256 `7B1E56009E03BB264673C4A839D22259C5864D3C1114BCB106A2B75757A08EF2`); all 12 offline smoke targets pass. Production Broker was not replaced, and no media request was sent.

## Read-only runtime recheck — 2026-12-07

- Maya `/health` is responding on `0.0.0.0:8082` with v1.2.4 and the selected DeepSeek abliterated model loaded. `GET /broker/status` returns 404 and no `MayaBroker.exe`, `MayaNative.exe`, or `MayaManagerWorker.exe` process is present, so Broker is currently inactive; this supersedes the older observation that its process remained failed in memory.
- The current candidate's read-only `--preflight` reports Maya v1.2.4 running, model loaded, `busy:false`, `queued:0`, and `can_stop_current_maya:true`. It made no lifecycle changes. This is preflight evidence only; Broker activation, media acceptance, and restoration remain unverified in the current session.
- Manager and Broker now share the `maya-*.json` model-profile rule instead of hardcoding the two DeepSeek files. Canonical path checks keep profiles directly under Maya's root; the offline path smoke rejects nested, outside-root, junction-escaped, shared-settings, and non-profile JSON files.
- The updated Manager/Worker candidate at `builds/WinManager/.build-20261207-141414-245-0cccf5` compiled as x64 without browser-runtime imports; all five native Manager regression fixtures pass. Candidate SHA-256 values are `2404E639E97C7101639D2B2A74BA838FDB97568BF5602D6FE9675FC43003F003` (Manager) and `F681CAC20BC5080FAF3EAD1096543684D20869F1401EA13EA795B4C35EDC6D79` (Worker). Production executables were not replaced.

## Historical live validation snapshot — 2026-12-01

- Maya v1.1.86 is running through Broker with profile `maya-ds4-abliterated.json`, model `deepseek-v4.1-flash-abliterated`, images enabled, and 272K context. Broker is `ready` on `0.0.0.0:8082`; read-only `/status` reports `busy:false`, `queued:0`, and `/health` reports the model loaded. The latest process check found Broker PIDs 20264/206920 and Maya engine PID 86996; no media server is running. Win-Manager is closed. CUA input returned `GetCursorPos failed: Access is denied`, so the Explorer prompt could not be operated.
- The production Broker binary is native x64 at `Broker/build/MayaBroker.exe`, 1,070,592 bytes, SHA-256 `F2DC85F5A17E06472B7FE03033114C81A798C6F8F2B6CEA490EB48122AFB15EB`. Its compact catalog source/build and the displaced runtime binary are preserved in timestamped `audit-backups` folders; no Git commit or push was made.
- The compact `media_catalog` result completed once through Manager Chat at 17,007 characters, below Maya's 20,000-character tool adapter limit. Maya answered correctly; the stream stayed connected through a 122-second reasoning cycle. It reported 106 recipes and one local file, `checkpoints/v1-5-pruned-emaonly.safetensors`.
- That local safetensors file is 4,265,146,304 bytes. Its 156,444-byte header parses and lists 1,145 tensors including U-Net, VAE, and text-encoder groups. Two live `sd1-checkpoint` image generations using the catalog's `model` slot succeeded at 512×512; the artifacts are visible in the gallery. The later 100-step request was not cancelled and produced an image.
- Vision handoff passed: a gallery PNG was attached to a new Manager Chat request, and Maya correctly described the teapot and setting. During a media lease, a test OpenAI chat request received HTTP 423 with the Broker's retry message; Maya remained unqueued. The generation path returned Broker to `ready`, restored the DeepSeek model, and ended with `busy:false`, `queued:0`.
- The Broker CLI still reports no configured HF accounts; no local HF token file, environment token, or matching Windows credential was found. The connected `@DanielMarius` HF MCP identity is a separate OAuth credential and is not copied into Broker. The native downloader selects LFS SHA-256, Git blob SHA-1/SHA-256, or explicit size-only verification from Hub metadata; local digest/file-stream checks pass. Authenticated transfer remains untested until a read token is entered locally. Wan 2.1 text-to-video is configured and has generated accepted WebM artifacts through the Broker. RAM/VRAM was sampled during handoffs; GPU use fell below 1 GiB while Maya reported unloaded, though exact per-process RAM freed is not established.
- Manager Chat Escape did not stop the earlier 100-step request, which completed and created an artifact. Live cancellation through the native MCP stdio bridge is now accepted: a real 1024×1024, 100-step SD 1.5 job returned MCP error `-32800`; Broker returned to `ready`, Maya reloaded the same model, busy/queued were false/zero, the media server exited, and the gallery stayed at three artifacts. Re-run with `Broker\tests\live_media_cancel_acceptance.ps1 -RunLiveMediaTest`. This proves the live Broker cancellation/restoration path, but not Manager Chat Escape behavior.
## Progress since that snapshot — 2026-12-05

- HF credential redirect handling now uses an explicit exact-origin forwarding policy: the bearer token is retained only when both the current and next host are exactly huggingface.co; a redirect to CDN/storage or a lookalike host drops it. The offline account-policy smoke test covers same-origin, case-insensitive origin, tokenless, CDN, spoofed-host, and return-to-origin cases. All 10 offline Broker smoke targets pass, and an isolated x64 candidate build passed PE/browser-runtime checks. This validates credential routing, not a full private/gated model-weight transfer.

- The native Broker follows authenticated Hugging Face model-API redirects only when they remain on HTTPS `huggingface.co` and under `/api/models/`. Other origins, insecure redirects, unrelated API paths, and fragments are rejected. This fixes authenticated tree requests that previously failed before redirect validation.
- Using the existing `daniel-hf` Windows Credential Manager entry, the native CLI listed 275 repositories and retrieved a 36-file tree at a pinned commit. It then downloaded only the 806-byte `tokenizer/tokenizer_config.json` from a Stable Diffusion 1.5 repository as a transfer check; no model weights were downloaded or loaded. The file matched the Hub's Git SHA-1 integrity metadata, the manifest contains no token field, and the CLI reported `token_exposed:false`.
- All 10 offline Broker smoke targets passed. The run exposed a stale Program Files path assertion and an MSVC CRT assertion that the runner had mistaken for success; the expected default is now `Program Files\Maya`, and the runner now fails if assertion text appears even when a test process returns zero.
- The Manager/Worker fresh-install preflight now adds a read-only CPU, RAM, install-volume free-space, and Windows display-adapter summary. Its x64 candidate build passed PE checks; this report has not yet been exercised in the live Manager UI.
- An isolated Worker fixture now exercises the fresh-install preflight response: it reports CPU, RAM, install-volume space, and display-adapter names, then accepts a synthetic Maya `--check` successfully. This confirms Worker response integration only; the fixture is not Maya, so a real Maya install/check and live Manager UI remain unverified.
- No Maya engine, Broker service, media backend, or model/media workload was started, stopped, or changed during these checks. Live Broker handoff/media acceptance remains subject to Daniel's active-work gate.
- Program Files Broker output now resolves to `MayaWinManager\UserData` for native build products, runtime MCP profiles, Hugging Face media assets, gallery artifacts, logs and backups. Developer/custom writable installs keep the existing repository-root layout. This is a path-routing change only; it has not been exercised against a live Program Files install.

## Goal

Add an opt-in, native x64 C/C++ Broker to Maya Win-Manager. Normal Maya startup, the Maya browser application, and ordinary API use keep their current behavior when Broker is off. Broker manages Maya only; the media runtime is a separate native C++ component.

## Design decisions

1. **Keep the boundary at Win-Manager.** Put Broker code, project documentation, generated builds, and gallery metadata under this repository. Do not patch Maya's browser UI or engine source.
2. **Make the switch opt-in.** Win-Manager remains the ordinary Maya launcher by default. Enabling Broker runs dependency/profile checks, builds or locates its native components, then starts one Broker-owned Maya session using the selected profile.
3. **Keep a stable API address.** Broker owns the configured Maya API port with an exclusive native Winsock bind that requires no HTTP.sys URLACL, and forwards normal Maya traffic to a private loopback Maya port. The gateway limits itself to four request workers, 64 KiB headers, and 64 MiB request bodies; it supports content-length and chunked request bodies and chunked streaming responses. During a media lease, Broker gates model-loading and generation traffic so a second client cannot auto-load Maya into VRAM while the media backend is running. API streaming, authentication, CORS, and route behavior still need end-to-end validation before normal use.
4. **Use a native media engine.** Build pinned upstream `stable-diffusion.cpp` as `sd-server.exe` for recipes that the backend actually supports, including compatible diffusion safetensors, checkpoints, VAE, and LoRA components. The Broker starts a loopback-only process for a single media lease and stores successful output in the gallery. MCP calls remain synchronous. Live cancellation through the stdio bridge, native job-cancel endpoint, media-process exit, and Maya restoration passed once; Manager Chat Escape behavior remains a separate UI acceptance item. Compatibility is recipe-specific: arbitrary safetensors do not become image/video models just because they are downloadable. Keep the build x64/CUDA with bounded compiler parallelism and no model loaded during compilation.
5. **Expose tools through Maya's own MCP support.** Maya supports `--mcp-config`; Broker starts the documented `serve/server.py` entry point only for its private session, with a generated config that starts the native `MayaBroker.exe --mcp-stdio` bridge. It passes a private copy of the selected run profile with `mcp.timeout_s` set to at least three hours; the user's normal profile and normal `maya.py` startup remain unchanged. The bridge calls Broker over loopback with a Credential Manager key and allows three hours for the bounded media job and Maya restoration. Bind Broker's public listener before starting Maya, because Maya initializes MCP and requests `tools/list` during startup. Maya releases its generation FIFO before running the MCP tool, so Broker can unload the model while Maya's API request remains open. Keep an idle check to refuse unrelated requests.
6. **Preserve the Maya transcript and use DeepSeek disk slots when eligible.** Maya's built-in `run_with_mcp` loop keeps the message transcript in the API process, appends the media-tool result, and continues. Broker does not snapshot live RAM/VRAM state itself. Its private DeepSeek profile enables `MAYA_DS4_SLOT_KEEP=1`, which lets Maya save eligible conversation state to its slot directory and restore a matching state after graceful engine unload/reload, avoiding a full-prefix reread. This is conditional on a successful slot save and a compatible engine/model/settings plus matching prompt and image identity; if no compatible slot exists, Maya prefills from the request history. External MCP/API clients must retain and replay their own transcripts. `kv_cache_persisted=false` means there is no Broker-managed live snapshot, not that Maya disk-slot retention is disabled. Live handoff acceptance is still required.
7. **Protect assets and credentials.** Inventory existing local model directories without moving or deleting files. Add multiple Hugging Face account entries backed by Windows Credential Manager, with per-account tokens used only for Hub REST requests and never logged or written to repository JSON. Browse repository metadata first; download only user-selected, compatible files. Pin revisions, support resumable downloads, validate size/hash when Hub metadata provides them, and write to a temporary file before promoting it into the selected asset folder.
8. **Keep artifacts user-owned.** Store generated media and metadata under `WinManager\Broker\gallery`; show it in the native Win-Manager gallery. A vision-capable agent can inspect a result when its MCP/API client sends the artifact back as image input; the gallery itself does not make Maya's browser read local files.
9. **Treat Unsloth as a source, not a media format.** Broker may browse and download user-selected Hugging Face files, but a repository label or `.safetensors` extension does not establish media-backend compatibility. Use only model files listed by a compatible media recipe. Unsloth fine-tunes and exports must be classified by architecture and intended runtime before download or use; they are not automatically media checkpoints.
10. **Treat an Unsloth media recipe as a candidate until measured.** Unsloth's [Qwen-Image tutorial](https://unsloth.ai/docs/models/tutorials/qwen-image-2512/stable-diffusion.cpp) uses a Q4_K_M diffusion GGUF, a Qwen2.5-VL text-encoder GGUF, and a matching VAE safetensors file. However, upstream [issue #1385](https://github.com/leejet/stable-diffusion.cpp/issues/1385) reports Qwen-Image-2512 Q4_K_M degrading to black output on a ROCm build and remains open. Do not label that preset or quant as working by default. After Daniel releases the test gate, validate the pinned CUDA build with Q4_K_M plus the issue's Q5_0/Q8_0 comparison controls, the matching component files, and measured memory use before exposing a recommended preset.

## Work phases

### Phase 1 — source and contracts (implemented; static review continues)

- Map existing Win-Manager worker, Maya lifecycle, API client, local-data and native UI paths.
- Confirm Maya's local model-management, MCP and Responses behavior from source/docs without making calls to the running server.
- Record file ownership, process identity checks, HTTP streaming constraints, model compatibility and no-Python/no-Maya-source boundaries.

### Phase 2 — native Broker core (source present; native build passed; API routing, live startup, lease gating, and live MCP stdio cancellation/restoration tested)

- Add a small x64 Broker executable with an explicit state machine, single-instance ownership, status/diagnostic output and authenticated Manager IPC.
- Reuse the existing Maya process identity checks and model unload/load endpoints. Broker mode starts Maya's documented `serve/server.py` entry point with the unchanged selected profile plus `--mcp-config`; it does not patch Maya's profile or upstream source. Default Start remains on `maya.py`.
- The Broker-owned server receives `--parent-pipe`; stopping Broker closes that pipe and lets Maya finish server shutdown before process-identity-checked fallback termination. The public listener starts first to serve MCP initialization, then gates ordinary API calls until Maya is ready.
- Implement and compile the API gateway before wiring any live engine to it. Add bounded request bodies/queues, streaming passthrough, auth-header forwarding and fail-closed behavior.

### Phase 3 — media tool and assets (source present; pinned native media build passed; catalog, image generation, gallery, and live MCP stdio cancellation have historical acceptance; automatic still/video-frame review is source-only; authenticated download and live media-review acceptance remain pending)

- Provide `media_catalog` and `media_generation` MCP contracts, input validation, safe paths, gallery metadata, and artifact links. Maya's own MCP adapter converts returned image blocks into text. The Win-Manager Harness MCP route now admits Broker image blocks as durable attachments and sends them to the selected vision-capable Maya provider; the offline 2026-12-09 synthetic PNG round-trip passed. Live model/media acceptance remains gated on Daniel's confirmation that Drakula is finished. For other Maya MCP clients and AVI/MJPEG video review, Broker can still make a separate, tool-free local vision request (sampling the first, middle, and final JPEG frames for video) when the previously loaded model reports vision enabled, then add its text description to the MCP result.
- The MCP call is synchronous and has no progress UI. Live cancellation through the native stdio bridge stopped a real media job, returned the MCP cancellation error, exited the media server, restored the same loaded Maya model, and created no artifact. Manager Chat Escape still did not cancel its earlier request and needs its own UI event test.
- Add a native `stable-diffusion.cpp` dependency preflight/build or verified binary acquisition path. Keep media-model weights outside Git and preserve existing local files.
- Add multi-account Hugging Face credentials, repo/file catalog, gated-access errors, resumable selected downloads, compatibility recipes and per-file verification.

### Phase 4 — Win-Manager UX (source present; Manager and worker compile-only checks passed)

- Add a Broker page with Enable/Disable, dependency/build preflight, lifecycle status, selected profile/model, GPU lease status, account/model asset controls, active job and a native image/video gallery.
- Lock ordinary Start/Stop/Restart, Update, and profile selection while the Broker's local ownership mutex exists; refuse conflicting worker actions with a direct explanation.
- Add image attachment/vision handoff affordances for agents without changing Maya's browser app.

### Phase 5 — checks and acceptance (runtime tests in progress)

- Offline stop-failure handling now keeps the Broker service and ownership lock when its private Maya process cannot be verified stopped. Win-Manager surfaces that active failure and allows a safe stop retry; live failure injection and runtime restoration remain untested.

- Additional offline verification on 2026-12-01: the HF asset-role/extension policy smoke test joined the existing suite; all six offline Broker smoke targets passed. The current Broker source compiled to an isolated x64 executable, passed the no-browser-import check, and returned version `0.0.1` (`Broker/build/asset-policy-smokes-20261201-000923-053-75edf7`). The current Manager source also compiled and passed x64/no-browser-import checks in an isolated output directory (`Broker/build/verify-manager-3display-20261201-021701-997-2dff36`). Production binaries and the live Manager were not replaced or restarted.
- Offline verification on 2026-12-01: the current Win-Manager native source and Manager Worker compiled to isolated x64 executables; the Broker source compiled to an isolated x64 executable, passed the no-browser-import check, and returned version `0.0.1`. All five Broker smoke-test targets passed from current source (the HTTP smoke target ran twice, both using and stopping their own ephemeral loopback listeners). The HF download UI explains digest versus size-only validation and reports the method returned by the downloader. The Manager clears the password edit control on submission; the Worker now wipes token buffers on both success and exception paths. Outputs are retained under `Broker/build/offline-smoke-20261130-235543-355-88e878` and `Broker/build/verify-MayaNative-20261130-235145-520-693dc3.exe`; production executables were not replaced. This does not verify authenticated Hub downloads, live media cancellation, video, memory release, or all-page display rendering.
- Runtime lifecycle checks and Maya state changes were performed through Win-Manager. The Manager was launched from Explorer at normal integrity; the user-authorized Windows publisher prompt was accepted. Maya/Broker currently remain active and idle.
- Passed in the current run: Broker start/restore; authenticated MCP catalog call; compact tool-result size and streamed continuation; OpenAI API lease rejection (HTTP 423) while media was reserved; two native 512×512 PNG generations from the local checkpoint; gallery listing and preview; attachment of a gallery image to Chat and correct visual description; model restoration after generation. Earlier tests also passed authenticated MCP discovery, unauthenticated MCP rejection, OpenAI-compatible SSE, `strata_mcp:true` call/continuation, empty generation rejection, and native x64 HTTP smoke checks.
- Not accepted: Manager Chat Escape cancellation; video generation; RAM/VRAM release measurement; vision payloads larger than the tested gallery image; authenticated Hugging Face download; and explicit external-client transcript replay. Live external stdio cancellation/restoration is accepted by the test recorded below. The HF page had no configured accounts at its last check. A local image checkpoint is present and has generated successfully.
- Security/interop remains as previously observed: ordinary `/v1/*` routes are unauthenticated when the selected Maya profile has no API key; `/broker/mcp` requires its separate bearer key. CORS preflight currently returns 403, and public traffic is plain HTTP. Keep the endpoint on a trusted LAN until an API auth/CORS/TLS policy is selected.
- Win-Manager's Win32 error 5 was caused by Mandatory Integrity Control. Chat files and attachments now use the sibling LocalLow store, with a non-overwriting migration from the former Local folder; originals remain in place. The Manager stays at `asInvoker`/normal integrity.
- The earlier `Running` label during Maya startup still lacks a live startup-transition test. Source shows the successful `/health` path can set `g_online` without checking `unloaded`; do not restart Maya for this test while preserving the current session.
## Acceptance criteria

- Broker is a native Windows x64 executable; no Python process is used for Broker or image/video inference.
- All Maya update/start/restart/stop and Broker lifecycle operations are performed through Maya Win-Manager.
- Broker-off startup and Maya's browser source remain unchanged. Broker mode uses upstream `--mcp-config` support and the normal public API address.
- Maya's `strata_mcp:true` API path discovered/called Broker tools and completed a continuation after model restoration. Win-Manager Chat was tested end-to-end after moving its local store to LocalLow: prompt persistence and exact model reply passed.
- Broker cannot stop or control a Maya process it cannot positively identify as its own session.
- OpenAI-compatible list and streamed chat endpoints work through the public Broker address. MCP bearer auth is enforced, but the normal Maya API is open when the selected profile has no API key; CORS preflight returns 403. Media-lease bypass protection, large vision requests, and the full route matrix still need testing.
- Media catalog and generation are exposed over MCP; jobs return an artifact path and metadata, and the native gallery displays produced images/videos.
- MCP tool calls use a Broker-only profile timeout of at least three hours; generation is synchronous and the Broker restores Maya after successful media jobs. Live request-ID cancellation, media-process exit, and Maya restoration passed once through the native stdio bridge. Profile-copy semantics, Maya Chat Escape, and full three-hour timeout behavior remain unverified.
- Local assets are discovered in place; HF secrets stay in Windows Credential Manager; selected downloads are validated and resumable.
- HF model files are placed in an explicit `stable-diffusion.cpp` search directory (for example `diffusion_models`, `text_encoders`, or `vae`) instead of only an HF repository-named folder. A correct folder does not imply that a recipe supports the file.
- Build/static checks pass; Broker is live under Daniel's normal user token without `RunAs`. Confirm graceful ownership handoff, cancellation, and actual media generation before marking acceptance complete.

## Additional Win-Manager acceptance requested 2026-11-30

- [ ] Chat reasoning summaries expand and collapse by mouse click, with the reasoning body visible after expansion.
- [ ] Users can choose and persist `Maya only` or `Maya + Broker` as the start mode. Start, restart, and explicit Windows sign-in autostart follow the selected mode; changing the preference alone does not interrupt a live session. Broker's active status remains visible.
- [ ] The About and Updates Win-Manager link opens GitHub's latest release endpoint rather than a fixed tag.
- [ ] The native window remains resizable, fits the 1280×720, 1360×768, and 1920×1080 displays, and every menu page is visually checked at each display size.

Latest read-only geometry check (2026-12-01): Windows reports three active displays left-to-right: primary `\\.\DISPLAY10` at x=0, 1920×1080; `\\.\DISPLAY11` at x=1920, 1280×720; and `\\.\DISPLAY5` at x=3840, 1360×768. One live Manager window (PID 21420) is restored, not maximized, with outer bounds `(1920,0)-(3136,683)` and remains entirely within `\\.\DISPLAY11`; it does not currently overlap monitor 3. This is a point-in-time geometry probe, not proof of behavior while dragging or resizing. The source now applies the existing single-monitor clamp after `WM_EXITSIZEMOVE`; visual verification across all three displays remains pending.

## Known risks and remaining runtime tests

- Maya unload/reload drops in-memory KV state. Maya's own MCP loop retains text and re-prefills; external clients must replay their transcript. Exact KV restore is not available through Maya's public API.
- Maya's MCP tool-result adapter does not pass returned image pixels into the vision encoder. Generated artifacts are visible in Win-Manager's gallery and can be fetched by an external vision-capable agent, but Maya's own web chat cannot inspect the pixels without an upstream change.
- Broker mode bypasses the `maya.py` wrapper only to pass Maya's documented `--mcp-config` option to `serve/server.py`. Keep it aligned with upstream launcher flags; model-specific launch migrations/calibrations need explicit preflight and runtime verification before using this path generally.
- The public Broker MCP/API endpoint currently uses HTTP. A bearer credential on an unencrypted LAN connection can be observed by a network peer; restrict use to a trusted LAN or add TLS before exposing it to untrusted networks.
- The native Winsock gateway passed loopback parser/stream checks and local end-to-end model-list/SSE requests. CORS preflight returns 403; auth is not enforced on normal API routes when the profile has no API key. Large vision requests, other routes, lease-time gating, and an independent LAN client remain untested.
- The native media runtime compiled for CUDA 12.8/SM 89 and the local SD checkpoint generated images successfully. No video model is configured. RAM/VRAM release and shutdown during a job remain unverified. Live MCP cancellation timing, media-process exit, and Maya model restoration passed once through the native stdio bridge.
- Media generation remains synchronous. The private profile and WinHTTP bridge each allow three hours, above the backend's two-hour job cap. The live cancellation test does not verify profile-copy behavior, Maya's Escape handling, or timeout behavior at the full job limit.
- `stable-diffusion.cpp` supports model families and components through recipes, but support changes upstream; record a pinned upstream revision and validate each recipe before showing it as compatible.
- Upstream has published parser vulnerabilities in both its safetensors loader and legacy PyTorch checkpoint parsing. The media backend must use a revision at or beyond the published fixes (`master-764-e22272e` for safetensors offsets and `master-584-0a7ae07` for checkpoint parsing); never pin an older tag. Default downloads to safetensors and do not auto-load legacy `.ckpt`/`.pt` files or `.imatrix` data from an untrusted repo.
- Hugging Face may redirect large objects through Xet/CDN hosts. The downloader must follow HTTPS redirects safely and use the Hub-provided metadata rather than assuming one storage backend.
- Maya's MCP loop was exercised through a `strata_mcp:true` API request and Manager Chat. The image tool completes and restores Maya. Manager Chat Escape did not cancel its earlier media request; the separate live stdio cancellation acceptance now passes.

## Mid-check UI corrections added 2026-12-01

- [x] Provide a clear, persistent choice between starting Maya only and Maya + Broker; the header now exposes the saved start mode, while Broker Enable/Disable remain the live-session switch.
- [x] Measure the header's `Broker active` label and resize its button to fit within the available row.
- [x] Give enabled buttons immediate, high-contrast hover feedback while retaining the red treatment for destructive actions.
- [x] Merge Maya-root local profiles into the Models response when Broker exposes only its runtime profile; the non-abliterated profile remains profile-only while Broker owns Maya, and no profile or credential is copied into `Broker\runtime`.
- [x] Fit the complete current-model label into the existing sidebar card without changing its dimensions.
- [x] Keep page-level scrolling available for Settings, Savings, Chat Defaults, Connect, About, Data, and Broker where content exceeds the viewport.
- [x] Clip child controls to the page viewport below the fixed header using window regions, without resizing or permanently hiding controls during scroll.
- [ ] Keep a restored Manager window confined to one display after cross-monitor moves; verify the 1920×1080, 1280×720, and 1360×768 displays.
- [x] Isolated native x64 build and UI mid-check policy smoke passed. The candidate GUI was not launched and production binaries were not replaced; the live Manager and Maya/Broker runtime were left untouched.
- [ ] All-page, all-display visual acceptance remains pending while Daniel is manually checking the live window.

Read-only cause found: Broker writes its selected MCP-enabled profile into `WinManager\Broker\runtime`, then Maya's `/api/models` endpoint lists configs next to that copy. Win-Manager now supplements that response from the Maya root using sanitized card metadata only. The original profiles remain the source of truth; no model profile or credential is copied into Broker runtime by this UI fix.

## Daniel's follow-up mid-check — 2026-12-01

- [x] Page-wheel routing now includes single-line edits and closed combo boxes, while open dropdowns and list controls keep their own scrolling. The focused smoke checks these routing rules.
- [x] The compact controller reallocates width for `Broker active` and `Start + Broker`; normal and compact layouts recalculate when the start label changes. The model name wraps inside the existing sidebar card dimensions.
- [x] On a display topology or resolution change, a restored Manager window is re-fitted to its nearest monitor work area. The read-only probe still places the one live window wholly on DISPLAY11 (1280×720); cross-display visual checks remain pending.
- [x] Isolated candidate `MayaNative_midcheck2-20261201-040503-901-a8cc81.exe` built as x64 v0.0.3, passed the no-browser-import check, and was not launched or copied over production (SHA-256 `0D16A6E0045CE0575C8C260B02A847FE0B0A88A2B7552BB780C8D0958BD365AA`). `ui_midcheck_smoke` passed, including a scan that found both local profiles and kept their secrets out of the merged card data.
- [ ] Production Manager refresh and all-page visual checks wait until Daniel finishes the active mid-check. Maya, Broker, and the live Manager have not been stopped, moved, or restarted.
- [x] Broker policy now permits only `POST /v1/strata/cancel` during a media lease (plus the existing safe GET allowlist). Maya's handler accepts JSON requests without a foreign Origin, and Win-Manager sends JSON with its configured API key. Isolated policy/stdio tests pass; a live media cancellation and full restoration also passed through the native MCP stdio bridge. Manager Chat Escape remains unverified.

## Daniel's additional mid-check corrections — 2026-12-01

- [x] The main header now keeps a `Start mode` selector visible on regular and compact layouts. It controls the next Start action; the Broker page still owns live Build & enable / Disable & restore actions.
- [x] The Start button width follows the measured label, including `Broker active` and `Start + Broker`, and the row budget reduces neighboring widths before clipping that label.
- [x] Owner-drawn enabled buttons repaint immediately on pointer enter/leave with stronger hover contrast.
- [x] The sidebar uses the full health model label, adds the `Abliterated` profile distinction when needed, wraps within the existing card, and falls back to a smaller font only when the text needs it.
- [x] The profile smoke starts with an API response containing only the abliterated runtime profile, merges both Maya-root DeepSeek profiles, and verifies the standard profile is ready without exposing profile environment values.
- [x] Scroll clipping now uses a child window region instead of shrinking or hiding controls. Scrolling back restores full controls; page viewport clipping remains below the fixed header.
- [x] Isolated v0.0.3 x64 candidate built at `Broker\build\verify-midcheck-20261201-050248292`; SHA-256 `3DB9B32958A6671EB2F8CE086C9ECEA4F63E1C9DC642F477DC7923C276B7181C`. PE checks passed (x64, no browser runtime imports), and `ui-midcheck-smoke` passed with `MAYA_XS_ROOT` set to the Maya repository.
- [ ] Candidate remains isolated: it was not launched or copied over the live Manager. One Explorer-launched production Manager (PID 21420) and both observed Broker processes remain untouched.
- [ ] Visual acceptance on all pages and all three display resolutions remains pending while Daniel is manually checking the current Manager window.

## Native Broker verification checkpoint — 2026-12-01

- [x] Re-ran seven existing isolated native smoke binaries with no Maya API access: lifecycle/lease policy, UI profile and scroll checks, MCP stdio cancellation forwarding, proxy SSE, HTTP server framing, HF asset policy, and HF integrity. All seven passed. The first HF integrity invocation used the wrong working directory and failed to open its relative source fixture; rerunning the same binary from `WinManager` passed.
- [ ] Hugging Face account listing returned zero configured accounts (`tokens_returned: false`). No Credential Manager entries were created or changed. Authenticated repository listing and asset download therefore remain unverified until an account is configured.
- [x] Broker's MCP response includes a standard image content block for generated images up to 12 MiB, plus an artifact resource link. Maya's local `serve/mcp.py` `result_text` implementation converts image/audio blocks to a size note ending in `not shown to the model` and caps the text result. The current Maya MCP agent therefore cannot receive generated pixels through this path; the Win-Manager gallery and MCP clients that preserve image blocks remain available. Meeting Maya-agent vision handoff would require a Maya adapter change, which is outside the Broker-only/upstream-preservation constraint.
- [x] Broker does not snapshot the active in-memory KV (`kv_cache_persisted: false`). The selected DeepSeek profile can separately enable `MAYA_DS4_SLOT_KEEP=1`, which keeps matching conversation slots on disk across reloads. That can restore a matching prompt/tool history, but does not guarantee restoration of an arbitrary client's context; external API clients still need to retain and replay their transcript.
- [x] Live MCP stdio media cancellation/restoration passed once. The request returned `-32800`, Broker was `ready` with no media lease, Maya was healthy and loaded with the prior model, busy/queued were false/zero, the media server process had exited, and no gallery artifact was added.
- [ ] Authenticated HF download and visual acceptance on all three monitor resolutions remain open. Maya and the Manager window were not manually stopped or restarted; Broker performed the tested model handoff and restoration.

## Live MCP cancellation acceptance — 2026-12-01

- [x] Added `Broker\tests\live_media_cancel_acceptance.ps1`, guarded by `-RunLiveMediaTest`. It checks Broker/Maya idle state, starts one hidden native MCP bridge, waits until the loopback media server is ready, sends `notifications/cancelled` for its own request, and verifies Maya restoration plus no new gallery artifact.
- [x] Ran against the live Broker on port 8082 using the existing local SD 1.5 checkpoint at 1024×1024 and 100 steps. The call returned MCP error `-32800`; Broker returned to `ready` with `media_lease:false`; Maya returned healthy, loaded as `deepseek-v4.1-flash-abliterated`, `busy:false`, `queued:0`; the gallery stayed at three artifacts; no `sd-server.exe` remained.
- [ ] Manager Chat Escape cancellation remains separate and is not accepted. Authenticated HF download, video, RAM/VRAM release measurement, external-client history replay, and all-display visual acceptance also remain open.

## Monitor-span report — 2026-12-01

- [ ] Daniel reports the open Manager appears to expand across displays 2 and 3. Read-only inspection found one Explorer-launched MayaNative window, currently restored (not maximized), with bounds `(1920,0)-(3136,683)`. Its nearest display is `DISPLAY11`, work area `(1920,0)-(3200,720)` (1280×720); `DISPLAY5` is `(3840,0)-(5200,768)` (1360×768). This snapshot did not reproduce a cross-display window.
- [ ] Visual acceptance must reproduce the report on each of the three displays at their distinct resolutions, checking restored, maximized, and compact/expand states. Keep the header and page content within the selected display. Do not mark the monitor fix accepted from the current bounds snapshot alone.
- Current source clamps restored windows to the nearest work area and leaves maximized bounds to Windows' default multi-monitor handling. No live window movement, restart, or speculative maximize override was performed.

## Daniel's latest UI mid-check — 2026-12-01

- [x] Added the requested follow-up items to the active Win-Manager acceptance plan: Maya-only/Maya + Broker mode clarity, complete Broker-active header text, hover feedback/help, both DeepSeek profiles, the existing-size current-model card, page scrolling, and a fixed header above scrolled content.
- [x] Read-only cause check: the live MayaNative process started at 00:36 and loaded the 00:32 v0.0.3 binary; the model-discovery and page-scroll source had later 02:53 and 04:56 timestamps. Both Maya-root DeepSeek profile files and their model directories exist. This explains why the live UI had not picked up source-level fixes.
- [x] Read-only monitor snapshot: the single window is contained on DISPLAY11 (1280×720), bounds `(1920,0)-(3136,683)`; it does not currently cross onto DISPLAY5. The reported span still needs visual reproduction.
- [x] Source now shows `Run mode`, explains that the selector chooses the next Start while Broker-page actions switch a live session, measures a wider Broker-active button, gives main buttons and selectors hover tooltips, and raises hover contrast.
- [x] Multiline edit panels retain their own wheel scrolling; other controls forward wheel input to the page when it can scroll. Existing clipping keeps content below the fixed header.
- [x] Built isolated x64 v0.0.3 candidate `Broker\build\verify-ui-20261201-060019-787-ae420a`; PE checks passed (x64, no browser-runtime imports). `ui_midcheck_smoke` passed, including profile merge and viewport clipping (`3F4A05FA38501E21A481185F0884CD3E5DBF2165C02BB479C9BB953B4492B78`).
- [x] Installed candidate `MayaNative.exe` after verified binary backup. Production SHA-256 is `B7022E776579A0EEDFBFF893F17D4239361E09F4D2C99842E0EABEDFE6C50F46`; the Manager Worker was left unchanged.
- [ ] Reopen the installed Manager and visually verify the Model list, hover tips, Broker-active label, existing sidebar-card dimensions, and below-header scrolling. The CUA launch attempt returned `GetCursorPos failed: Access is denied`; Explorer shell launch also did not create a Manager process. No Manager process is currently running.
- [ ] Verify restored/maximized/compact window containment on all three displays (1920×1080, 1280×720, 1360×768); do not claim this from a single geometry snapshot.

## Display-specific expand fix — 2026-12-01

- [x] Traced the compact-to-full transition: it restores the saved `WINDOWPLACEMENT`, which can be wider than the compact controller's current monitor. The restored normal window is now clamped to the work area of the monitor where the compact controller is currently located. Maximized windows remain under Windows' normal monitor-specific maximize behavior.
- [x] Extracted and tested the work-area clamp policy. The 1440×960 saved-window case is constrained to the 1280×720 work area at x=1920, and a window already inside that work area is unchanged. `ui_midcheck_smoke` passed.
- [x] Built the x64 v0.0.3 Manager candidate in `Broker\build\verify-monitor-restore-20261201-042635-328-34d3b0`; PE checks passed and no Worker or Maya runtime was replaced. Production `MayaNative.exe` SHA-256 is `515C24EA7587B8AD2959F0BDAF46B325131D77C4B947A7E517B866B08ED34BE1`.
- [x] Current display geometry was read from Windows: DISPLAY10 1920×1080 at x=0, DISPLAY11 1280×720 at x=1920, and DISPLAY5 1360×768 at x=3840; all report 96 DPI. There is a 640-pixel horizontal gap between DISPLAY11 and DISPLAY5.
- [ ] Visual acceptance on all three displays, including expand, restore, maximize, and compact states, is still pending. Maya Win-Manager is closed; the Computer Use input API still returns `GetCursorPos failed: Access is denied`. Maya and Broker remain running.

## Daniel's monitor 2 / monitor 3 follow-up — 2026-12-01

- [x] Reproduced the likely cause from source and current display geometry: the main window was created at a fixed 1440×960. That exceeds both DISPLAY11 (1280×720) and DISPLAY5 (1360×768), allowing the initial window to overlap an adjacent display.
- [x] Startup now centers a size capped at 95% of the work area on the display under the pointer. The window's maximize position/size and resize maximum are explicitly set from that display's work area; the existing restored-window clamp remains in place.
- [x] The geometry smoke covers the live layout: DISPLAY10 at (0,0), 1920×1080; DISPLAY11 at (1920,0), 1280×720; DISPLAY5 at (3840,0), 1360×768. Expected startup rectangles are 1440×960, 1216×684, and 1292×729 respectively; maximize bounds match each monitor's own work area.
- [x] Built isolated x64 v0.0.3 candidate at `Broker\build\verify-monitor-bounds-20261201-052218-950-52c6b9`; `ui_midcheck_smoke` passed and PE checks confirmed x64 with no browser-runtime imports. Candidate SHA-256: `E1215A2942E937AF4FFF75E0F04811E4970CF24608326200313A5D6906F7EF20`.
- [x] Installed the candidate as production `MayaNative.exe` after copying and SHA-256 verifying the prior executable to `..\audit-backups\MayaNative-pre-monitor-bounds-20261201-072346711-f3179a1d.exe.bak`. Production is v0.0.3 with the candidate SHA-256 above; MayaManagerWorker was not changed.
- [x] Confirmed Maya PID 166648 and Broker PIDs 20264 and 206920 stayed running with their existing command lines. Maya engine, model, and Broker were not restarted or modified.
- [ ] Visual checks on all three displays remain pending. The confirmed WinManager Explorer folder is available, but the Computer Use input call returned `GetCursorPos failed: Access is denied` before the Manager opened. The process check confirms MayaNative is still closed; no shell or alternate UI launch was attempted. Daniel can open `WinManager\MayaNative.exe` from Explorer for visual confirmation.

## Native maximize follow-up -- 2026-12-01

- [x] All three displays report 96 DPI; their work areas are DISPLAY10 1920x1040, DISPLAY11 1280x720, and DISPLAY5 1360x768. The second and third displays have a 640-pixel desktop gap.
- [x] Updated `WM_GETMINMAXINFO` to preserve the maximize position and size supplied by `DefWindowProc`, allowing Windows to apply its native per-monitor maximize adjustment. The app still limits restored-window resizing to the active monitor work area, and the startup rectangle remains capped to 95% of that work area.
- [x] Updated the geometry smoke test for per-monitor resize limits and all three display sizes. The v0.0.3 x64 build passed the smoke test, PE x64 check, and no-browser-runtime-import check. Candidate: `.build-monitor-spill-20261201T054732539Z-12bb48\MayaNative.exe`; SHA-256 `513F3241F28E33D50537F2B85ADA1A7971591AFC9AE9BEB24FDBD2C017E18116`.
- [x] Installed the candidate as production `MayaNative.exe` after verifying the previous executable backup at `..\audit-backups\MayaNative-pre-native-maximize-20261201T054910123Z-87c385d1.exe.bak`. The Worker was not changed. The Manager was closed at replacement time.
- [x] Maya PID 166648 and Broker PIDs 20264 and 206920 remained running with unchanged commands; Maya and Broker were not restarted.
- [ ] Visual acceptance remains pending. Reopen the Manager from Explorer and check restored, maximized, and compact/expand states on all three monitors. The current process probe found no MayaNative window, and the CUA input API remains unavailable (`GetCursorPos failed: Access is denied`); no shell or PowerShell UI-launch fallback was used.

## HF credential and video recheck -- 2026-12-01

- [x] Rechecked local credential sources without reading or printing any token: no HF token environment variables, no default Hugging Face token file, and no `MayaXS.WinManager.Broker.HF.*` Windows Credential Manager entries were found. The connected Hugging Face tool is authenticated as `@DanielMarius`, but its OAuth credential is isolated from this Windows process and was not copied or exposed.
- [x] Source review confirms Broker HF tokens are stored in Windows Credential Manager, secret buffers are wiped, metadata requests disable redirects, and file downloads omit the bearer token after the initial Hugging Face URL and accept only HTTPS `huggingface.co`/`hf.co` storage redirects. This is source-level evidence only; a local authenticated download remains untested until a token is saved through the Manager.
- [x] Both cached stable-diffusion.cpp builds have `SD_WEBM=ON`; the bundled server advertises `--offload-to-cpu` and `--vae-tiling`. No compatible video weights were found under Broker assets or Maya's model folder, so no video generation was attempted.
- [x] Added a video-only `--offload-to-cpu` launch policy for the native media server; image jobs keep their existing launch settings. The isolated x64 Broker candidate and policy smoke passed at `Broker\build\verify-video-offload-20261201T060749588Z-38fc14` (SHA-256 `E53BB430B2BF2469D371C6E071B8BD75B2A430397E3321659ED6CCDFF4910D36`). The running Broker binary was not replaced or restarted.
- [x] Read-only media preflight: Maya reported `busy:false`, `queued:0`, health `ok`, and the Broker reported `ready` with no media lease. C: had 446.3 GiB free, D: 207.5 GiB free, system RAM had 9.8 GiB free, and the RTX 4080 had 14,258 MiB in use at the time. No model/media workload was started in this check.
- [ ] Save an HF read token in Win-Manager's Broker account page for an authenticated repository/download test; do not send the token in chat. Video model acquisition and video generation remain pending.


## Daniel mid-check UI follow-up -- 2026-12-01

- [x] Maya-only and Maya + Broker remain selectable from the Run mode control; the Broker page retains the live enable/restore actions.
- [x] Increased the Broker Active top-button minimum width to 220 px across the full and compact header layouts so the full status label fits.
- [x] Added hover feedback for disabled owner-drawn buttons, including Broker Active, and clear the hover state when the pointer leaves the button or Manager window.
- [x] Kept the sidebar model card geometry unchanged; the model label wraps and falls back to a smaller font within the card.
- [x] Confirmed Models merges local Maya profile files with the API response, exposing both the standard and abliterated DeepSeek profiles when both profile files exist.
- [x] Settings, Savings, Chat Defaults, Connect, About, Data, and Broker use the page-scroll path; content controls are clipped below the fixed header. Existing ui_midcheck_smoke passed profile merge, scroll, and clipping checks.
- [x] Built and installed the x64 v0.0.3 MayaNative.exe candidate after verifying the prior executable backup. Installed SHA-256: 1E1B6D8D258988276FFB8D6419FE48C76A08D7C4245D2D174A4C13FCCD9721DA.
- [x] Confirmed Maya PID 166648 and Broker PIDs 20264 and 206920 remained unchanged; no Maya or Broker restart was performed.
- [ ] Live visual acceptance remains pending: the CUA launch attempt failed with GetCursorPos failed: Access is denied, so the Manager is still closed. Check hover, complete labels, both model cards, scrolling under the fixed header, and the existing sidebar card dimensions after opening it from Explorer. Do not treat source smoke tests as visual proof.
- [ ] The broader Broker goal remains open for its remaining end-to-end acceptance items.

## Daniel's follow-up after the UI mid-check — 2026-12-01

- [x] Keep the visible Maya-only / Maya + Broker startup selector and live Broker enable/restore actions.
- [x] Give the disabled Broker Active header button a 240 px minimum so its full label remains visible in full and compact layouts.
- [x] Initialize Windows tooltip common controls so the existing navigation and button hover help can appear.
- [x] Use the friendly model name in the existing sidebar card without changing its size; keep local discovery of both `maya-ds4.json` and `maya-ds4-abliterated.json`.
- [x] Scroll painted cards and controls together inside the page viewport below the fixed header; avoid the extra child-window blit on these pages to reduce flicker.
- [x] Built and installed Maya Win-Manager v0.0.3 x64. `MayaNative.exe` SHA-256: `3E7A22C882AE4A8AFF8DAB6F8F0AC6B51205CB73E8F2782C4077862CDE56864D`; `MayaManagerWorker.exe` SHA-256: `6EBF68C36AFF2E172A211A35E9247A5BE112A8754950CFD9F28A891702D9B209`. PE checks passed (x64, no browser-runtime imports); tests were not run.
- [x] Verified the previous binaries in `..\\_codex-backups\\WinManager-build-20261201-101555-769-cbf9ea`; the Manager was not running during replacement. Maya PID 49488 and Broker PIDs 20264/206920 stayed running with unchanged command lines.
- [ ] Visually verify hover text, full model labels, both model profiles, page scrolling, and header clipping on all three displays. The Manager is closed and the prior CUA input attempt was denied, so visual acceptance is still pending; Daniel can open it from Explorer.
- [ ] The broader Broker goal remains open for authenticated Hugging Face download, video generation acceptance, external-client history replay, and remaining UI acceptance.

## DPI and scrolling follow-up — 2026-12-01

- [x] Reproduced the display spill from live geometry: DISPLAY11 is 1280×720 at 150% scaling; MayaNative is `UNAWARE_GDISCALED` and its visible maximized frame measured 1920×1080. The process was applying display scaling after using the unadjusted monitor work-area dimensions.
- [x] Adjusted monitor work-area sizing for the selected display's scale in the GDI-scaled context. The same calculation now constrains maximized, restored, and compact/expand window sizes; 100%-scaled displays keep their prior dimensions.
- [x] Extended the existing below-header scrolling layout to all generic pages, including Data and Broker. Hover repaint now invalidates the owner-drawn button through its parent, including disabled controls.
- [x] Kept the Maya-only / Maya + Broker selector and fixed-size sidebar card behavior. The active model label wraps in that card; local model discovery merges the API's active profile with Maya-root profile JSON files.
- [x] Confirmed both `maya-ds4.json` and `maya-ds4-abliterated.json` exist with their pack directories. The live Maya API returns only the active abliterated profile; the Manager adds the other local profile from disk.
- [x] Built and installed Maya Win-Manager v0.0.3 x64. PE checks passed (x64, no browser-runtime imports); tests were not run. `MayaNative.exe` SHA-256: `D6F37478B4BC35B7527FDC141E1BFA79BAF243722692C0F0CAEB739CC61C2C2C`; `MayaManagerWorker.exe` SHA-256: `CB3E921ADBBFDF3E9447B2862BFB538B55B2253D7B1C4DEC27A2FF7675E72442`.
- [x] Replaced only the idle Maya Win-Manager and its Worker. Maya PID 49488 and Broker PIDs 20264 and 206920 remain running; API health is `ok`, with `active:0` and `queued:0`.
- [ ] Visual acceptance remains pending. The Manager was left closed after replacement; check the Broker Active label/hover, both DeepSeek profile cards, sidebar label, scrolling below the header, and restored/maximized/compact bounds on all three monitors.
- [ ] The broader Broker goal remains open for authenticated Hugging Face download, video generation acceptance, external-client history replay, and remaining UI acceptance.

## Three-display maximize spill recheck — 2026-12-01

- [x] Rechecked the active display topology: DISPLAY10 is 1920×1080 at 100%, DISPLAY11 is 1280×720 at 150%, and DISPLAY5 is 1360×768 at 100%. DISPLAY5 begins at desktop X=3840, after the 640-pixel gap following DISPLAY11.
- [x] Tested translating the maximize position to the target monitor, then disproved that approach with a live maximize check: Windows applies the target-monitor offset itself. The extra translation moved a DISPLAY11 window to DISPLAY5 and is reverted in the correction below.
- [x] Expanded the geometry regression assertions for the current primary work area, the 150%-scaled second display, and the third display's actual X=3840 placement. MSVC x64 compile and test execution passed.
- [x] Built and installed Maya Win-Manager v0.0.3 x64. PE checks passed (x64, no browser-runtime imports). Installed `MayaNative.exe` SHA-256: `45544B1FAA89D5632D662462F1991608925240908D1E9CF20380637F83EFB2C4`; `MayaManagerWorker.exe`: `AD3E382BF34BD981D4044223C4853B62489370EB3872CB5CC8F6DE69DF42EC18`. Verified the prior binaries in `..\\_codex-backups\\WinManager-build-20261201-114630-812-c136b3`.
- [x] Maya and Broker were not stopped, restarted, or modified. A read-only process check found no Maya Win-Manager process during this verification.
- [ ] Visual acceptance remains pending: open the installed Manager from Explorer and check maximize, restore, and compact/expand on all three displays. The geometry tests do not substitute for visual confirmation.
- [ ] The broader Broker goal remains open for authenticated Hugging Face download, video generation acceptance, external-client history replay, and remaining UI acceptance.

## Maximize offset correction — 2026-12-01

- [x] Reproduced the reported spill with the first candidate: starting on DISPLAY11, maximizing placed the window at DISPLAY5 X=3840. `DwmGetWindowAttribute` reported physical frame `{3840,0,4739,499}` while DISPLAY5 is `{3840,0,5200,768}`; the window retained DISPLAY11's smaller size.
- [x] Root cause: Windows already adjusts `DefWindowProc`'s primary-relative `ptMaxPosition` for the monitor containing the window. Manually adding the target origin applied the offset twice.
- [x] Removed the custom `ptMaxPosition` translation. The Manager now leaves the default position intact and sets only the active monitor's converted max-size and max-track limits.
- [x] Rebuilt the production v0.0.3 x64 Manager/Worker from the corrected source; the installed binaries match the verified build output. `MayaNative.exe` SHA-256: `A6733A55B5F7BAA566994DCD1BEC13B555E1BC0C6290C05FBF78881750C56360`; `MayaManagerWorker.exe`: `1D899C271B02DB1995EDDD778ABE8FD56F669807C8188D57A10E6388BDBC108C`.
- [x] Compiled and ran `Broker\tests\ui_midcheck_smoke.cpp` with `MAYA_XS_ROOT` set to the live Maya directory. Page clipping/scroll policy, all three display work areas, both local DeepSeek profiles, and credential non-copy checks passed.
- [ ] Live visual acceptance is pending an action-time decision at Explorer's Open File – Security Warning for the unsigned `MayaNative.exe`. After launch, verify DISPLAY11/DISPLAY5 maximize, restore, compact/expand, hover, header clipping and both profile cards; leave one Manager open. The read-only process check found Maya PID 277940 and Broker PIDs 20264/206920 unchanged.

## Mid-check follow-up — 2026-12-01

- [x] Added the Maya-only / Maya + Broker startup selector, measured the Broker Active button width, wired owner-draw hover repaint, merged local Maya profile JSON files into Models, and wrapped the active model name inside the existing sidebar card.
- [x] Added generic scrolling to Settings, Savings, Chat Defaults, Connect, About, Data, and Broker pages. Content controls and custom-painted cards are clipped to the body viewport; the header and its controls stay fixed. The focused `ui_midcheck_smoke.cpp` had already passed for scroll/clipping and both local DeepSeek profiles. The installed v0.0.3 x64 binary was built after the source changes (`MayaNative.exe` SHA-256 `A6733A55B5F7BAA566994DCD1BEC13B555E1BC0C6290C05FBF78881750C56360`).
- [x] Re-ran the bounded live Wan 2.1 text-to-video acceptance as part of the context handoff check. Artifact `artifact-A9AC7165B6FF4A458E13A2D57CD80E31.webm` is 49,938 bytes, starts with the WebM EBML signature, and matches its metadata SHA-256 (`878C66E5C85922A8ED762A01F9E71A191F3700A8AFD7BFCFA9FAC88A3BAE2EEF`). Broker returned `ready` with no media lease; Maya returned healthy with the same abliterated profile/model loaded; `sd-server.exe` exited.
- [x] Proved a non-empty conversation slot survives Broker's media handoff. The diagnostic request read 4,281 prompt tokens with 0 reused; after Wan generation and Maya reload, the follow-up read 4,299 prompt tokens with 4,280 reused, recalled the unique marker, and produced a new valid slot (`slot-1796125270770-1.meta`, 4,287 tokens; 17,601,820-byte state). This confirms on-disk DeepSeek KV restoration for this text-only conversation/profile; it does not prove multimodal-image slot restoration.
- [x] During 21 media samples, available RAM bottomed at 12,456 MiB, media process working set peaked at 1,374 MiB, and GPU use ranged from 784 to 14,374 MiB. GPU use reached 784 MiB while Maya reported unloaded. These are system-level snapshots; they do not prove an exact amount of RAM freed by Maya.
- [ ] An authenticated Hugging Face download and explicit external-client transcript replay remain untested.
- [ ] Visual acceptance remains pending. The Manager is not running; CUA returned `GetCursorPos failed: Access is denied`, so the new layout was not visually checked and the Explorer launch prompt could not be operated. Maya and Broker remain running; no Maya engine source or configuration was changed.
- [ ] Remaining Broker acceptance: authenticated Hugging Face download after a local read token is configured, external-client history replay, and visual Manager verification on all three displays.

## Multimodal slot handoff acceptance — 2026-12-01

- [x] Used the existing 352,907-byte gallery PNG `artifact-68F9D295CB8A4D82BCCA9CF76F7B437A.png` (SHA-256 `104DC0B654286246A57EEE675BE659C6E3622552754644B85AF023FD72D481C1`) in an OpenAI-compatible image request. Maya identified the main object as a blue sphere and returned the diagnostic identifier after the media handoff.
- [x] Proved image-inclusive KV reuse: the initial prompt was 4,479 tokens with 0 reused; after a Wan 2.1 media lease and model reload, the follow-up prompt was 4,507 tokens with 4,478 reused. Maya recalled the identifier and object description.
- [x] Verified the new DS4 slot `slot-1796125976400-2.meta`: 4,489 tokens, 17,788,492-byte state, and one image mark. Its paired `.bin` exists and is 17,788,492 bytes.
- [x] Verified generated WebM `artifact-33FC80C870E34FEBA60D5FCF5CB8CAE5.webm` is 49,938 bytes and its actual SHA-256 matches gallery metadata (`C8DAD5558DDA36B4ED5855186A2D32B8C7028175296EC9F461A74BB692DE505F`). The existing live acceptance script passed; Broker returned ready, Maya restored the same model, and the media server exited.
- [x] Post-test status is Broker `ready`, `media_lease:false`, Maya healthy and loaded as `deepseek-v4.1-flash-abliterated`, `busy:false`, `queued:0`. No Maya configuration or engine source was changed.
- [ ] Authenticated Hugging Face download still needs a read token entered locally in Win-Manager's Broker account page. The token must not be sent in chat.

## Daniel's latest UI mid-check — 2026-12-01

- [x] Kept the Maya-only / Maya + Broker selector, adaptive `Broker Active` width, button hover redraw, local standard + Abliterated profile discovery, and header-clipped page scrolling in the native Manager.
- [x] Changed the bottom model card to prefer the canonical loaded model ID (`DeepSeek V4.1 Flash` / `DeepSeek V4.1 Flash Abliterated`) over Maya's long pack label, while preserving the card dimensions and existing word wrap.
- [x] Recompiled and ran `Broker\\tests\\ui_midcheck_smoke.cpp` with `MAYA_XS_ROOT` set to the live Maya directory; model naming, both local profiles, scroll clipping, and the three monitor work-area assertions passed.
- [x] Maya and Broker remained running during inspection; no engine or Broker lifecycle action was issued.
- [ ] Visual acceptance on all three displays remains pending because CUA desktop access returned `GetCursorPos failed: Access is denied`. No Manager window is currently open.

## Streamed transcript replay and build — 2026-12-01

- [x] Rebuilt Maya Win-Manager v0.0.3 x64 from the updated source. PE checks passed; `MayaNative.exe` SHA-256 is `B208372D6CEF8C07ACCE8925E51993A55036BC9334766C98ADD7BB8DA6D12AFB`. The build script verified its replacement backups.
- [x] Replayed a four-message external-client history through `POST /v1/chat/completions` with streaming enabled: HTTP 200, 30 SSE data events, `[DONE]`, and the unique test marker recovered.
- [x] Confirmed Broker `ready`, no media lease, Maya health `ok`, `busy:false`, and `queued:0` after the request.
- [ ] Visual verification on all three displays is still blocked: the supported Computer Use backend returned `GetCursorPos failed: Access is denied` on state capture and launch. Explorer shell launch also produced no `MayaNative.exe` process; no alternate launch or security bypass was used.
- [ ] Authenticated Hugging Face download remains pending a local read token in Win-Manager; do not send the token in chat.

## Resumed Manager and Maya update acceptance — 2026-12-01

The current objective is to complete the native Win-Manager fixes, verify the existing Broker lifecycle controls, and update Project Maya through Win-Manager while preserving the loaded DeepSeek profile and user data.

- [ ] Fix thought collapse using one RichEdit link event path; preserve click-to-expand and make Hide thoughts work.
- [ ] Allow the resizable Manager window to shrink on scaled displays 2 and 3, keep content clipping below the fixed header, and center the complete DeepSeek model label inside the existing sidebar card.
- [ ] Add a live Switch action to apply the selected Maya-only or Maya + Broker mode; persist the selected startup mode reliably.
- [ ] Apply distinct header action styling: Stop red, Restart yellow, Update magenta, Compact and Switch blue/cyan. Keep Broker Active at natural text width.
- [ ] Open chat image thumbnails in the full native image preview, clamp the preview to the current monitor, and use the native Media Foundation player for video links and gallery artifacts.
- [ ] Use Win-Manager's managed update route to install the verified latest Project Maya release; confirm Maya returns healthy with the same model, vision, context and an empty request queue.
- [ ] Build and visually verify the Manager on all three displays, leaving exactly one non-elevated Manager open. Do not bypass SmartScreen or Windows security prompts; the current executable is unsigned and uses an asInvoker manifest.

Verified at resume: Maya 1.1.86 is healthy and idle on port 8082 with DeepSeek V4.1 Flash Abliterated, vision enabled, 272K context, and zero active/queued requests. The single Manager window is open. GitHub latest was verified as Project Maya v1.1.88.


## Current-source verification checkpoint - 2026-12-01

- [x] Rebuilt the current native Maya Broker as x64; Broker/build/MayaBroker.exe is 1,083,392 bytes with SHA-256 3EFF284E0E222EC97D3AD3892B86C6CF3D6A01DDB6D51B3D96A3AC6C7744C61A. The build passed PE architecture and no-browser-runtime checks.
- [x] Compiled and passed nine current-source isolated tests: lifecycle policy, proxy/SSE, MCP cancellation forwarding, HTTP framing, HF asset policy, HF integrity, LFS OID normalization, tokenless public-account protection, and UI profile/scroll checks.
- [x] Recompiled and passed the full native settings_flow_tests.cpp fixture suite after including its required urlmon library.
- [ ] Authenticated Hugging Face repository/download acceptance, live Manager visual acceptance on all three displays, and live media end-to-end acceptance remain open.
- [ ] Maya remains untouched in this checkpoint; no model/media test or Maya update was run while the active Malkah task completion is unconfirmed. The unsigned Manager launch still awaits action-time confirmation; no Windows security control was bypassed.

## Native Manager follow-up - 2026-12-01

- [x] "Hide thoughts" clicks now apply the action represented by the rendered link, so a streamed auto-expanded thought can be explicitly collapsed.
- [x] Resize handling no longer repositions the window for every restored `WM_SIZE` event. It clamps after interactive movement ends; the minimum track size now allows shrinking to 60% of the current monitor work area. The existing monitor geometry test passed with the 1280x720 and 1360x768 display cases.
- [x] The Maya-only / Maya + Broker Switch control can be clicked when the selected mode differs. It reports whether counts are missing, active requests exist, or a media lease is held. The live-mode and Broker service checks still refuse unsafe handoff.
- [x] The current native source includes the fixed header layer, centered/wrapped sidebar model label, red/yellow/magenta/cyan controller styling, a GDI+ full-image preview, and Media Foundation video playback.
- [x] Rebuilt Maya Win-Manager v0.0.4 x64; PE checks passed. The geometry test passed. `git diff --check` found no whitespace errors (only the repository's existing LF/CRLF notices).
- [ ] Visual acceptance is pending. The current Computer Use inventory showed Explorer windows but no MayaNative Manager window; the new executable is unsigned. No GUI launch or Windows security bypass was attempted.
- [ ] Maya update is pending: local version is 1.1.86; the official latest release is v1.1.88. Maya remains running. Malkah's `deepseek-drakula` tmux pane still has a live Python process, so the active Maya API workload was preserved.
- [ ] No Hugging Face token was read or used in this UI-only checkpoint. Broker/media end-to-end testing remains open.

Correction to the previous status note: the current live UI inventory does not show a Maya Win-Manager window open. The earlier note saying one Manager window was open is stale.

## Daniel's follow-up corrections — 2026-12-01

- [x] Streamed reasoning now advances its Hide thoughts link from RichEdit's actual post-insert character selection, rather than the input fragment's raw UTF-16 length.
- [x] The fixed-header boundary is now a single 136-pixel value. Scrolled page children, parent painting, scrollbar track, and scrollbar viewport use that boundary; the thumb no longer counts header space as scrollable viewport.
- [x] Narrow controller rows reserve readable widths for Stop, Restart, Update, and Compact before shrinking the model-profile selector. The Broker state button uses measured text plus normal padding, and the run-mode action is labeled Switch mode with a wider control.
- [x] The sidebar model title is centered more evenly beside its icon and uses the bold UI font while retaining the existing card.
- [x] Added regression coverage for insertion-range lengths, fixed-header clipping/viewport size, and minimum-versus-maximum resize bounds on 1280x720 and 1360x728 work areas. `ui_midcheck_smoke` and `settings_flow_tests` passed from current source.
- [x] Maya Win-Manager v0.0.5 built as x64; PE and no-browser-runtime checks passed. Both binaries have v0.0.5 version resources. Verified replacement backup: `C:\Users\Daniel\Documents\Maya-XS\_codex-backups\WinManager-build-20261201-191339-068-ae277d`.
- [ ] Visual inspection and leaving one Manager window open remain pending: Computer Use returned `GetCursorPos failed: Access is denied`, and the current process inventory contains no MayaNative window/process.
- [ ] The user-requested Maya upgrade is pending. GitHub now lists v1.1.88 as latest; local Maya remains v1.1.86. The `deepseek-drakula` tmux pane still has a live Python process, so the active remote workflow was preserved. Upgrade and restart must use Win-Manager.
- [ ] The new Manager binaries are `asInvoker` and have no `RUNASADMIN` compatibility flag, but Authenticode reports `NotSigned`; signing and SmartScreen reputation are still needed to reliably avoid an Open File/Run anyway prompt.
- [ ] Image preview and Media Foundation video playback are present in native source; their live visual behavior remains unverified in this pass.

## Daniel's follow-up corrections — 2026-12-01 (current)

- [x] Streamed reasoning now explicitly clears RichEdit's hyperlink effect before inserting thought text, so “Hide thoughts” stays a separate link; collapse follows the rendered link label.
- [x] Generic page extent now uses each child's unscrolled bottom, so content scrolled above the fixed header cannot shrink the scrollbar range. Changed clip regions are invalidated together without background erase.
- [x] Startup now respects Explorer's show state instead of always maximizing; normal launches use the fitted, resizable window on the cursor's monitor. The sidebar model text now leaves clear space for the icon, and header buttons center their labels.
- [x] The mode action now names its target (“Switch to Maya only” / “Switch to Maya + Broker”) and reserves enough width; Broker Active uses measured text plus icon/padding space without a 240 px fixed width.
- [x] Build version is v0.0.6. `build.ps1` can sign the native app and worker with the local current-user development certificate when installed; the app manifest remains `asInvoker`.
- [x] Existing `ui_midcheck_smoke` and settings-flow checks passed from current source; the three-monitor geometry executable passed again for the 1920x1080, 1280x720, and 1360x768 work-area cases. Visual inspection is still pending because Computer Use returned `GetCursorPos failed: Access is denied`, and process inspection shows no `MayaNative.exe` window.
- [x] Updated Project Maya through the Win-Manager Worker to v1.1.89 (the direct GitHub tag page marks v1.1.89 Latest). It rebuilt the native engine, restored 39 tracked local edits, and reports the abliterated profile loaded with vision ON, 272K context, and no newer update. Update backups and the preserved-edits patch are under `C:\Users\Daniel\Documents\Maya-XS-update-backups\maya-1.1.86-to-v1.1.89-20261201-212023-108516`.
- [x] MayaNative and Worker v0.0.6 now carry SHA-256 Authenticode signatures from the local Maya Win-Manager publisher certificate. The certificate is in this user's TrustedPeople and TrustedPublisher stores, but Authenticode still reports an untrusted root. CurrentUser Root import stalled without changing the store; all stalled import processes started by this run were stopped after ownership checks. The app manifest remains `asInvoker`.
- [x] `build.ps1` now selects a signer by the Code Signing EKU extension, signs and verifies candidate files before replacing production executables, and fails closed on the default production path without trusted signing. `-AllowUnsigned` is an explicit opt-in for builds whose publisher warnings are accepted.
- [ ] A self-signed local signature cannot guarantee removal of SmartScreen's Run anyway warning. Finish trust/signing with a public CA or an explicit Windows trust confirmation before claiming prompt-free Explorer startup.
- [ ] Image preview and Media Foundation video playback are present in native source, but remain visually unverified. No Hugging Face token was read and no model/media-generation test was run in this checkpoint.

## Resumed UI and launch corrections — 2026-12-01

- [x] “Hide thoughts” now toggles from the thought link's stored expanded state. It no longer infers the action by reading rendered RichEdit text.
- [x] The Maya / Maya + Broker switch now acts on the selected target in one click, persists that target first, and keeps the existing fail-closed checks for unknown/busy requests and active media leases. A failed registry save blocks the switch.
- [x] Centered the active model label within the existing sidebar card and reduced the “Broker Active” minimum width/padding while retaining its full label. Existing header colors and hover redraw remain in the native source.
- [x] The geometry helper now permits the full monitor work area. The geometry test and `ui_midcheck_smoke` pass for all three configured display sizes; the UI test expectation was updated from the former 95% fit.
- [x] Maya Win-Manager v0.0.7 candidate compiled as x64 with no browser-runtime imports. Both candidate binaries were SHA-256 Authenticode-signed with the local publisher certificate. Candidate hashes: MayaNative `A7CE226FADAA0632D15D1AB2254A60478EE3270FA62A0928A791D68133CEFC59`; Worker `6D89B2E749F8CE055C89051F3F6E8EAD7935AFEF493C289353C867BB36C57B92`.
- [x] Read-only Maya checks show v1.1.89 (the current official latest release), health `ok`, vision enabled, 272K context, and `/metrics` idle with zero active, queued, and writing requests. The running process uses Maya's normal `maya.py` entry point. No Maya update or restart was needed during this checkpoint.
- [ ] Production binaries are not replaced and the Manager is not open yet. `Get-AuthenticodeSignature` reports `UnknownError` because Windows does not yet trust the self-signed publisher as a root. The Windows trust warning shows the expected SHA-1 thumbprint `FA8B8CCD 475B7766 8926C40D C84A5FED B6FC08AD`; Computer Use input returns `GetCursorPos failed: Access is denied`. The root store is unchanged and the two task-owned import processes were stopped.
- [ ] After the local trust confirmation, verify the signature chain, install the signed v0.0.7 pair with a checked replacement backup, and launch one non-elevated Manager from Explorer. Verify running status and monitor-specific resizing visually.
- [ ] Image preview and Media Foundation video playback remain implemented in native source; their visual playback check is still pending. No model or media-generation test ran in this checkpoint.

## Daniel's additional Manager corrections — 2026-12-01

- [x] RichEdit now explicitly marks ordinary text as non-link text. This prevents a previous “Hide thoughts” or attachment hyperlink style from leaking into later transcript text.
- [x] Removed the second DPI-scale division from monitor work-area geometry. MayaNative runs in GDI-scaled DPI-unaware coordinates, so monitor work rectangles must remain in the same virtualized coordinate space used by its window; dividing again made resize limits too small on secondary displays.
- [x] The header's Maya / Maya + Broker switch button now measures its current target label and reserves enough width; the “Broker Active” start state uses a tighter measured width.
- [x] Centered the full model label in the available text area beside its icon while keeping the existing sidebar card.
- [x] The chat already opens full-size image previews when an image link or inline thumbnail is clicked, and includes a native Media Foundation player for clicked video attachments. The Broker gallery's video hint now names Win-Manager's player.
- [ ] Fixed-header z-order and child clipping remain present in source. Visual verification of scrolling, collapse/expand, image preview, video playback, and resizing across the three monitors is pending because the desktop snapshot/input API returns `GetCursorPos failed: Access is denied`.
- [ ] GitHub currently marks Project Maya v1.1.89 as the latest release, and the live Maya health endpoint already reports v1.1.89 with an idle engine. No engine update or restart is needed for version currency; starting the running instance through Win-Manager remains unverified.
- [ ] Do not bypass SmartScreen or Windows security. The local self-signed publisher is not yet a trusted root; the trust prompt and Explorer launch still need verification before claiming prompt-free startup.
- [ ] No model/media-generation test was run, and the active Malkah workflow remains untouched.

## Daniel's UI follow-up — 2026-12-01

- [x] Transcript link ranges now use RichEdit's precise character count for thought summaries, Markdown links, attachment links, code blocks, message ranges, and live answer insertion. A hidden multiline RichEdit probe confirmed the offset bug: `EM_GETTEXTLENGTHEX` and `EM_EXGETSEL` both returned 28 characters, while `GetWindowTextLengthW` returned 32 because it counted the CRLF paragraph breaks differently.
- [x] Reduced the `Broker Active` width floor from 140 to 112 px; measured text plus normal padding still determines the final width. The live-mode switch now stays disabled while Maya is offline unless Broker owns the running process, and its hint explains how the next-start mode differs from a live switch.
- [x] Rebuilt an isolated v0.0.7 x64 candidate at `.build-20261201-232841-054-50d950`. The compiler's PE checks passed for x64 architecture and no browser-runtime imports. Production files were not replaced.
- [x] Read-only API checks still report Maya v1.1.89, vision enabled, 272K context, and zero active/queued/writing requests. This is already the latest Project Maya release; no engine upgrade was needed.
- [ ] Production Manager files still report v0.0.6 and no MayaNative process/window was found. Computer Use returned `GetCursorPos failed: Access is denied`, so visual checks of the fixed header, scrolling, model label, mode switch, buttons, image preview, video player, and all three display layouts remain pending.
- [ ] The local publisher certificate is self-issued and absent from CurrentUser\Root; the existing binaries' Authenticode chain is untrusted. The candidate is unsigned. Do not bypass SmartScreen/Run anyway; prompt-free Explorer launch requires a trusted public signer/reputation or a Windows trust confirmation.
- [ ] Maya is running from the normal `maya.py` entry point. Whether Win-Manager started that process cannot be established because no Manager process is running. No stop, restart, model inference, or media-generation request was made.

## Current checkpoint — 2026-12-02 (UI, signed build, HF transfer)

- [x] Current native source contains the Hide thoughts toggle state, fixed-header clipping/scroll policy, monitor-aware minimum/maximum window geometry, Broker mode switch, full Broker Active label sizing, hover action colors, full-image preview, and Media Foundation video player. The existing source was rebuilt for verification without changing the Maya engine.
- [x] `ui_midcheck_smoke.cpp`, `monitor_window_geometry_tests.cpp`, and `settings_flow_tests.cpp` compiled and passed from current source. The build also compiled the full MayaNative and Worker v0.0.7 candidates as x64 and passed no-browser-runtime PE checks.
- [x] A real authenticated Hugging Face transfer completed from the configured `daniel-hf` credential entry: a 1,795,303-byte tokenizer JSON file from a public test repository. The asset is pinned to the returned commit and verified with Git SHA-1; no token was printed. This did not download model weights or run inference.
- [ ] Production Manager was not replaced. `build.ps1` stopped before installation because SignTool rejected the self-signed publisher chain as untrusted; production `MayaNative.exe` and `MayaManagerWorker.exe` remain v0.0.6. Candidate signature is intact but `Get-AuthenticodeSignature` reports `UnknownError`.
- [ ] The expected Code Signing-only public certificate was exported with no private key into `audit-backups`. Two task-owned attempts to trust it in CurrentUser\Root stalled; both commands were interrupted, and read-only verification confirmed no trust-store change and no lingering certificate helper. No Defender, SmartScreen, or machine-wide policy was changed.
- [x] Read-only Maya checks report v1.1.89, which is still the latest official Project Maya release; health is `ok`, DeepSeek V4.1 Flash Abliterated is loaded with vision and 272K context, and live metrics show idle with zero active/queued/writing requests. No Maya upgrade was needed.
- [ ] Maya was not restarted or reassigned to Win-Manager. The active goal still requires Daniel to confirm the Drakula/Malkah work is finished before lifecycle or media-inference tests. The desktop automation API returned access denied; process inspection found no MayaNative Manager process, so Manager ownership and visual layout were not verified.
- [ ] Remaining acceptance: a trusted signing identity or working user-scoped trust flow, install/launch the v0.0.7 Manager without elevation/security prompts, visually inspect all three displays and real Hide thoughts interactions, verify image/video playback, and complete authorized Maya/Broker lifecycle and media tests.
## Daniel's follow-up Manager corrections — 2026-12-02

- [x] Make the thought disclosure action read the actual linked label. Clicking “Hide thoughts” now collapses even if the cached expanded-state flag is stale; “click to expand” opens it.
- [x] Measure the header update button text in compact and regular layouts so “Check updates” is not clipped. Keep the existing red, yellow, magenta and cyan action styles and measured Broker Active label.
- [x] Confirmed the open Manager is a single non-elevated instance and Maya is connected, idle and running Project Maya v1.1.89 with vision on and 272K context. The official latest release is v1.1.89, so no engine update or restart is needed.
- [x] Built the v0.0.8 x64 candidate. Native compilation and PE checks passed; `ui_midcheck_smoke` and the three-display geometry smoke test passed. The candidate is unsigned and production remains untouched.
- [x] Confirmed the open Manager has a resizable `WS_OVERLAPPEDWINDOW` style and the source geometry helpers pass for the three display sizes.
- [ ] Visually verify resizing, fixed-header scrolling, centered sidebar model text and header controls on all three displays using the v0.0.8 UI.
- [ ] Verify the live Maya-only ↔ Maya + Broker switch with the Maya idle, and confirm the selected startup mode persists. Do not run generation/model tests while Drakula's Malkah task is unconfirmed.
- [ ] Verify image click-to-full-preview and native video playback in Chat without running media generation.
- [ ] Confirm startup ownership from the active Manager run. Maya's API is healthy and idle, and its process tree includes the Maya `.venv` `maya.py` launcher, but that launcher's recorded worker parent has exited; no lifecycle action was taken to recreate it.
- [ ] Prompt-free Explorer startup remains dependent on a trusted Authenticode publisher/signing identity. The local self-signed certificate is not trusted by Windows; do not bypass SmartScreen/Defender or alter trust stores to hide the warning.

## Live visual and ownership recheck — 2026-12-02

- [x] One Maya Win-Manager process is open, non-elevated, launched by Explorer. Its production executable is v0.0.6; the embedded manifest is `asInvoker`, and no `RUNASADMIN` compatibility flag is present.
- [x] On the open v0.0.6 window, maximize/restore and movement between the connected displays worked. At restored size, “Check updates” and “Switch to Maya + Broker” are clipped. Scrolling Settings visibly moves page fields over the header controls.
- [x] The isolated v0.0.8 source/candidate already contains measured header-label widths and page-child clipping. Candidate build and focused smoke checks passed in the previous checkpoint; it has not been installed or opened.
- [x] Loopback Maya health is `ok`, version 1.1.89, model `deepseek-v4.1-flash-abliterated`, context 272K. Metrics report `idle`, active 0, queued 0, writing 0. v1.1.89 is the current upstream latest, so no engine update is needed.
- [ ] Maya's `maya.py` launcher started before this Manager instance; its recorded worker parent PID has exited. Current startup ownership by this Manager cannot be proven without a Maya handoff/restart, which remains deferred until the active Malkah workflow is confirmed finished.
- [ ] Production Manager replacement is blocked by its self-signed certificate chain ending in an untrusted root (`Get-AuthenticodeSignature: UnknownError`). No trust-store or Defender changes were made, and the unsigned v0.0.8 candidate was not launched. A local `asInvoker` manifest removes UAC elevation but cannot suppress SmartScreen/Defender warnings.
- [ ] Full visual acceptance of the v0.0.8 candidate, Hide thoughts interaction, Broker mode handoff, image preview, and video playback remain pending. No HF token was read, no model/media request was run, and Maya was not changed.

## Daniel's resumed UI, media, and launch follow-up — 2026-12-02

- [ ] Fix “Hide thoughts” using the stored disclosure state so collapsing is independent of RichEdit text extraction.
- [ ] Keep every header control fully visible at restored sizes. Give the Switch, Check updates/Update, and Broker Active controls measured label widths without oversized fixed buttons.
- [ ] Visually verify restored-window resizing and header-safe scrolling on all three displays: 1920x1080, 1280x720, and 1360x768. Content must remain clipped below the fixed header.
- [ ] Verify the current-model sidebar card centers the full model name while preserving its existing card dimensions.
- [ ] Verify the Maya-only / Maya + Broker selector and live switch path; do not interrupt an active Malkah request.
- [ ] Verify Chat image clicks open the full-size native preview and the native video player opens and plays an existing local video; no media generation is needed for this UI check.
- [ ] Keep MayaNative non-elevated (`asInvoker`) and confirm no `RUNASADMIN` compatibility flag. A trusted public Authenticode identity is still required to promise zero Windows publisher/SmartScreen prompts; do not bypass Defender or SmartScreen.
- [x] Checked the latest Project Maya release on GitHub and Maya `/health`: both report v1.1.89. Maya is healthy and idle (`/status`: busy false, queued 0), so there is no newer Maya engine to install.
- [ ] After Win-Manager acceptance, start Maya through Win-Manager only if its idle check still passes; preserve the active Malkah workflow and avoid model/media-generation tests.

## Current continuation checkpoint — 2026-12-02

- [x] Rechecked GitHub's latest Project Maya release and the local Maya API: both are v1.1.89. Maya is healthy on port 8082 with DeepSeek V4.1 Flash Abliterated, images enabled, 272K context, and live metrics show idle with zero active, queued, or writing requests. No Maya upgrade is needed.
- [x] The v0.0.9 x64 Manager candidate builds from current source, and the focused UI, geometry, and settings-flow tests passed. The root production Manager and Worker still report v0.0.6; no production replacement occurred.
- [x] The source includes the requested fixed-header clipping, monitor-aware resizing, mode switch, full model label, action styling, full-size image preview, and native video player. Runtime visual/interaction acceptance remains pending.
- [x] Explorer launch reached Windows SmartScreen for the locally built candidate. Authenticode is signed with the local Maya publisher certificate, but Windows reports an untrusted root. No SmartScreen/Defender bypass or trust-store change was made.
- [x] Current process/UI inspection found no Maya Win-Manager process. Maya remains running independently; its current start ownership by Win-Manager is not established.
- [ ] Action-time confirmation is pending before selecting SmartScreen's “Run anyway” for the v0.0.9 candidate. Until then, do not launch or replace production binaries.
- [ ] After the candidate can be opened safely, inspect all three display layouts, Hide thoughts collapse, mode switching, chat image preview, and video playback. Then use Win-Manager to manage Maya only after a fresh idle check.

## Resumed verification — 2026-12-02

- [x] Fixed the native Chat Stop race for Maya strata_resume: when Stop arrives before Maya sends the resumable job ID, keep the stream open until the ID arrives, then send server cancellation. This prevents a client disconnect from leaving the resumable job running.
- [x] Corrected two settings-flow test assertions that compared string-literal addresses rather than prompt text. The focused settings-flow suite, UI scroll/model/profile smoke test, and three-monitor geometry test all pass from current source.
- [x] Built Maya Win-Manager v0.0.9 as x64; PE checks confirm both binaries are x64 with no browser-runtime imports. Candidate outputs are isolated in .build-20261202-031930-031-186528; production remains v0.0.6.
- [x] The local engine is healthy and idle on Project Maya v1.1.89, which matches the latest official GitHub release. No engine update or restart was needed.
- [ ] No Maya Win-Manager process is currently running. The candidate reached Windows' security warning and was not launched; do not claim visual acceptance or Maya startup through Win-Manager until that launch can be completed.
- [ ] Visual acceptance on all three displays, Hide thoughts collapse, mode switching, full-size image preview and native video playback remain pending. No generation or media test was run in this checkpoint.
## Broker source acceptance — 2026-12-02

- [x] Rebuilt an isolated x64 MayaBroker candidate from current source. PE checks passed for x64 and no browser-runtime imports; SHA-256 AE89A880E1EF37CAAED13528F4E921DE1C828E55D7975CCA2E4BED03B4B98F18. Production Broker was not replaced.
- [x] Current-source offline smoke tests passed for lifecycle policy, loopback proxy/SSE, MCP cancellation forwarding, HTTP framing, HF asset policy, HF SHA-256/Git OID integrity, and Manager profile/scroll behavior.
- [x] Current Maya API health is ok and metrics are idle with zero active/queued/writing requests. No Maya Win-Manager or MayaBroker process is running.
- [ ] Did not run the HF public-access smoke because it issues a Credential Manager delete call (expected to reject the reserved alias); no credentials were changed or read.
- [ ] Did not start Broker or run live media in this pass because no Manager UI was available to own the Maya lifecycle. Broker mode switching, end-to-end media cancellation/restoration, gallery preview/player, and Manager-started Maya remain unverified.

## Sidebar layout follow-up — 2026-12-02

- [x] The thought disclosure action reads the stored expanded state before toggling, and the Maya / Maya + Broker switch supports changing the saved startup mode while Maya is stopped. Focused settings-flow tests pass.
- [x] The sidebar navigation now reduces row height and spacing to fit above the unchanged model card; inverse GDI scaling keeps the intended row geometry. New assertions cover the measured 645px client layout and 432px compact layouts for open and collapsed navigation.
- [x] Current source builds as an isolated v0.0.9 x64 candidate. PE checks passed; `settings_flow_tests`, `monitor_window_geometry_tests`, and `ui_midcheck_smoke` passed. `git diff --check` reports only existing LF/CRLF notices.
- [x] Maya v1.1.89 remains healthy and idle on port 8082; it matches the latest official GitHub release. No engine update or restart was done.
- [ ] Production Manager and Worker remain v0.0.6. A test-command mistake invoked the candidate GUI with `--version` from a hidden command process; Windows SmartScreen appeared. No warning was accepted or bypassed, and no production files were replaced. Recheck the single Manager process before any next launch.
- [ ] Visual checks on the three monitors, Hide thoughts click behavior, switching the live engine mode, full-size image preview, and video playback remain pending. The candidate is not yet a production install.
- [ ] The Maya engine remains running independently from Maya's `maya.py` process tree; Manager ownership/startup was not verified. Do not restart Maya until a fresh idle check and the Manager UI can own the operation.

## Daniel's resumed Manager and upstream update request — 2026-12-02

- [x] Make Hide thoughts explicitly set the collapsed state from the clicked disclosure label. Repeated delivery of the same click is idempotent, so it cannot reopen the panel.
- [x] During a resize drag, use the display under the pointer for min/max bounds and fall back to the display containing the Manager when pointer/monitor data is unavailable. The fixed header clipping, centered model label, header action colors, mode selector, image preview, and Media Foundation video player are already present in native source.
- [x] Built an isolated Win-Manager v0.0.9 x64 candidate from the updated source; PE checks passed with no browser-runtime imports. Focused disclosure/resize smoke, three-display geometry, and UI policy tests pass. Production binaries were not replaced.
- [x] Verified the live Maya API is healthy and idle: Project Maya v1.1.89, DeepSeek V4.1 Flash Abliterated, vision enabled, 272K context, and zero active/queued/writing requests.
- [x] Verified official Project Maya latest is v1.1.90, released 2026-12-02. Release notes are at https://github.com/mw00/project-maya/releases/tag/v1.1.90.
- [ ] Visual acceptance is pending. One older v0.0.9 candidate process is open from `.build-20261202-040733-091-b85581`; the newly built candidate at `.build-20261202-050223-250-e11df3` is not open. Do not treat either as production v0.0.6.
- [ ] The user requested no RunAS or Run Anyway prompts. The app manifest is `asInvoker`, but the candidate is unsigned and Windows previously displayed a SmartScreen warning. Prompt-free Explorer startup requires a trusted, reputation-backed publisher certificate. Do not bypass SmartScreen or alter security stores.
- [ ] Upgrade Maya to v1.1.90 and start it through Win-Manager after the Manager launch/security blocker is resolved. No Maya lifecycle action or media/model inference test was run during this checkpoint.
- [ ] Verify all three displays, header-safe scrolling, model-label appearance, button hover colors, live Maya-only / Maya + Broker handoff, full-size image preview, and video playback through a visibly usable Manager before claiming UI acceptance.
- [x] No HF token file was read. Maya, its API listener, and the active workload were left untouched.

## Daniel's navigation and live-switch follow-up — 2026-12-02

- [x] The latest official Project Maya release is v1.1.90. The live API on port 8082 reports v1.1.90, DeepSeek V4.1 Flash Abliterated, vision enabled, 272K context, and a loaded model. `/status` is idle (`busy:false`, `queued:0`); Broker is `ready` with no media lease.
- [x] Built and installed Maya Win-Manager v0.0.9 and Worker as x64 binaries signed by the local Maya Win-Manager publisher. The signature verifies on this Windows user after trusting the exact certificate in `CurrentUser\\Root`; launch is `asInvoker` and the production executable opened through the existing Explorer folder without a RunAS/Run Anyway prompt. This local self-signed trust does not provide public reputation or trust on other computers.
- [x] One production Manager window is open from the repository root. The live window fits display `\\.\\DISPLAY11` at 1280x720; the title reports Maya v1.1.90, Vision ON, and 272K context.
- [ ] Fix and verify the live `Switch to Maya only` / `Switch to Maya + Broker` actions through Win-Manager. Refuse transitions if Maya has active/queued/writing requests or a Broker media lease. Keep Maya-only as the saved startup default after round-trip acceptance.
- [x] Make long pages follow Monitor's fixed-header scroll behavior so Chat defaults, Connect your tools, Settings, and About and updates remain clipped beneath the header while scrolling; visually verified on the open Manager.
- [x] Simplify the sidebar into top-level Chat, Monitor, Models, Settings, Broker, and About and updates. Savings, Chat defaults, Connect your tools, and Data are in the expandable Settings submenu; visually verified.
- [ ] Visually verify Hide thoughts collapse, header-safe scrolling, responsive window resizing across all three displays, the full model name, full-size image preview, and native video playback. Geometry and UI smoke tests pass, but these interactions still need live visual acceptance.
- [ ] The live switch round-trip remains unverified. The reported long-page overlap is visually checked and no longer appears on Settings, Chat defaults, Connect your tools, or About and updates.

## Daniel's Settings navigation and runtime-switch follow-up — 2026-12-02

- [x] Keep Chat, Monitor, Models, Settings, Broker, and About and updates at the top level; Savings, Chat defaults, Connect your tools, and Data remain under the expandable Settings item.
- [x] Fix native Settings-page controls painting over the pinned header by applying sibling clipping to the page controls, matching Monitor's clipped child-window behavior.
- [x] Keep the mode switch usable during routine metrics polling: wait for the fresh metrics result, then fail closed if Maya is busy or its activity cannot be verified.
- [x] Treat Broker ok:false and non-ready replies as a failed switch with a visible reason. Persist the next-start choice only after the live runtime transition is confirmed.
- [x] Rebuild and visually verify Chat defaults, Connect your tools, Settings, and About and updates scrolling below the fixed header.
- [ ] Verify Maya-only to Maya + Broker and back on an idle engine. Do not interrupt Maya or a Drakula/Malkah workload; that live round trip remains unverified until authorized.
- [ ] Keep this goal active until the runtime round trip and remaining Broker acceptance checks are verified.

## Daniel's sidebar and live-switch verification — 2026-12-02

- [x] On the open Win-Manager window, verified the main navigation is Chat, Monitor, Models, Settings, Broker, and About and updates. Clicking Settings expands Savings, Chat defaults, Connect your tools, and Data beneath it.
- [x] Visually checked scrolling on Settings, Chat defaults, Connect your tools, and About and updates. Their content scrolls beneath the pinned header; the header stays visible and unobscured.
- [x] The live mode switch is present and enabled. Broker reports `ready` for `maya-ds4-abliterated.json`; the button currently targets Maya only. The adjacent selector is the saved next-start mode and currently says Maya only.
- [x] Read-only Maya checks report v1.1.90, the abliterated model loaded, and `busy:false`, `queued:0`.
- [ ] Do not run the live Maya + Broker ↔ Maya-only round trip yet. Two MayaBroker processes are present under separate parent trees, and Drakula's active Malkah task has not been confirmed finished. Identify the owning runtime and confirm the workload gate before any live transition.
- [ ] Keep the overall Broker goal active until the live round trip and remaining acceptance checks are completed.

## Daniel's fixed-header and live-switch follow-up — 2026-12-02

- [x] Add this request to the active Win-Manager/Broker plan: keep Chat, Monitor, Models, Broker, and About and updates at the top level; make Settings expand Savings, Chat defaults, Connect your tools, and Data in the sidebar.
- [x] Current Manager visual check confirms the Settings submenu is already in that shape. Content remained clipped beneath the pinned header while I scrolled Settings and About; Chat defaults started at the header boundary, 14 logical pixels closer than Monitor.
- [x] Align generic pages' card/content origin and scroll thumb to Monitor's 150px content start while keeping the header clipping boundary fixed. Settings, Chat defaults, Connect your tools, Data, Broker, and About use the same inset.
- [x] Fix mode-switch feedback: show the requested Maya-only or Maya + Broker transition while it runs, and do not replace the completed transition result with the generic connection label or a follow-up snapshot request.
- [x] The switch route is wired to Broker `enable`/`disable`, checks fresh API activity and media lease, and only saves the next-start mode after the Broker reports the target state. Maya-only restoration checks the normal Maya runtime and its previous loaded/unloaded state.
- [ ] Rebuild and visually verify the new page inset and switch progress/status on the single open Manager. Run focused UI policy tests; leave Maya and Broker runtime untouched.
- [ ] Live Maya + Broker ↔ Maya-only round-trip remains unverified. `/status` reports idle and Broker reports ready with no media lease, but that does not confirm Drakula has finished its Malkah API task. Do not execute a switch until Daniel confirms.
- [x] Correct the earlier process-inventory note: current read-only inspection found one `MayaBroker.exe --serve` service and one `MayaBroker.exe --mcp-stdio 8082` bridge launched under Maya's MCP tree. These have separate roles; this alone is not evidence of duplicate Broker services.
- [x] No Maya update/restart, Broker transition, model inference, media generation, or Hugging Face credential access was performed.
- [ ] Keep the overall Broker goal active until live runtime round-trip, media generation/restoration, gallery, downloads, and remaining UI acceptance checks are complete.

## Daniel's Settings navigation and runtime-switch follow-up — 2026-12-02 (continued)

- [x] Keep Chat, Monitor, Models, Broker, and About and updates at the top level. Expand Settings to reveal Savings, Chat defaults, Connect your tools, and Data.
- [x] Reopened one signed Maya Win-Manager v0.0.11 window from Explorer. The app remains non-elevated; no Maya or Broker process was restarted.
- [x] Visually checked Settings, Chat defaults, Connect your tools, and About and updates. Their contents begin below the header; page scrolling moves content beneath the pinned header, with no overlap reproduced.
- [x] Read-only API check reports Maya v1.1.90, Broker ready, zero active/queued/writing requests, and no media lease.
- [x] The header currently shows Broker Active and an enabled "Switch to Maya only" action. The button was not activated during this check.
- [x] Confirmed one MayaNative window plus the existing Broker service and MCP bridge. All were left running.
- [ ] Verify a live Maya + Broker to Maya-only and back round trip only after Daniel confirms Drakula's Malkah API task is finished. An idle API snapshot does not establish that the external workload is complete.
- [ ] Keep the Broker goal active until the runtime switch, media restoration, gallery, downloads, and remaining acceptance checks are complete.

## Daniel's navigation and runtime-switch follow-up — 2026-12-02

- [x] Add the requested menu contract to the active goal: Chat, Monitor, Models, Broker, and About and updates stay at the top level; Settings expands to Savings, Chat defaults, Connect your tools, and Data.
- [x] Visually rechecked the open Manager on Settings, Chat defaults, Connect your tools, and About and updates. The submenu is already in the requested order; current scrolling keeps the header pinned and page content below it. The reported overlap did not reproduce in this check, so no additional page-layout change was made.
- [x] Audited the live switch path. The header action dispatches Broker `enable`/`disable`, waits for fresh request metrics, refuses active requests or a media lease, and saves the next-start mode only after a confirmed transition. The selector is the next-start preference; the adjacent button is the live switch.
- [x] Fixed a false-completion path in Broker disable: an unavailable status endpoint alone no longer means Broker stopped. Disable now waits for both the endpoint and named ownership mutex to be released, then confirms Maya is healthy and its model loaded/unloaded state matches the state before handoff.
- [x] Worker failures now display Broker's human-readable `status` when no `error` field is present, instead of exposing the raw JSON response as the UI error.
- [x] Added offline assertions for the Settings submenu order and Broker stop/restoration confirmation rules. `ui_midcheck_smoke` passed; the Broker candidate compiled and passed x64/no-browser-runtime PE checks; the updated Worker source compiled.
- [x] Read-only process check found one MayaNative UI, one MayaBroker service, and one MayaBroker MCP bridge. All existing processes were left running.
- [ ] Production Broker and Worker binaries were not replaced. The running Broker service still uses its already-loaded executable; rebuild/deploy of the new switch confirmation path and a live Maya-only ↔ Maya + Broker round trip remain pending.
- [ ] Do not run that live transition until Daniel confirms Drakula's Malkah API task is finished. API idle counters alone do not prove the external workload has ended.
- [ ] No Maya upgrade/restart, live switch, model inference, media generation, HF token access, or credential changes were performed.
- [ ] Keep the Broker goal active until live runtime round-trip, media restoration, gallery, downloads, and remaining acceptance checks are complete.

## Daniel's Settings navigation, scroll repaint, and live-switch follow-up — 2026-12-02

- [x] Keep Chat, Monitor, Models, Broker, and About and updates at the top level. Settings expands to Savings, Chat defaults, Connect your tools, and Data.
- [x] Compare Monitor, Chat defaults, Connect your tools, and About and updates in the open Win-Manager. The header stayed pinned. Scrolling About exposed stale sidebar rows, while Monitor repainted cleanly.
- [x] Remove duplicate child-window movement from generic page scrolling. `ScrollWindowEx(... SW_SCROLLCHILDREN)` moved controls before `Layout()` moved them to the new offset again; scrolling now uses the deferred layout and buffered viewport redraw.
- [x] Rename the selector caption from “Run mode” to “Next start”. The selector controls the saved startup preference; the adjacent button performs the live Maya ↔ Maya + Broker transition.
- [x] Build an isolated Broker candidate at `Broker/build/candidate-20261202-091311-591-255f69/MayaBroker.exe` (x64, no browser-runtime imports); production Broker was not replaced.
- [x] Build an isolated Maya Win-Manager v0.0.11 candidate at `.build-20261202-111349-965-88d67f` (x64, no browser-runtime imports); production files were not replaced or signed.
- [x] Run the existing offline `ui_midcheck_smoke`; it passed. This does not substitute for a live runtime transition.
- [ ] Deploy the Manager candidate and visually recheck long-page scrolling on all three displays. The open window is still running the earlier executable.
- [ ] Install the Broker candidate only after the current Broker service can be safely handed off; the running service still uses the older image.
- [ ] Verify Maya + Broker → Maya only → Maya + Broker only after Daniel confirms Drakula's Malkah API task is finished. Do not interrupt the active workload to perform this check.
- [ ] Keep the Broker goal active until runtime round-trip and remaining media, gallery, download, and UI acceptance checks are complete.

## Daniel's Settings menu and runtime-switch follow-up — 2026-12-02 (latest)

- [x] Keep Chat, Monitor, Models, Settings, Broker, and About and updates at the top level; expand Settings to Savings, Chat defaults, Connect your tools, and Data.
- [x] Visually inspect the current Manager on Chat defaults, Connect your tools, and About and updates. In this window the pages scroll below the fixed header; the reported overlap did not reproduce. The Settings submenu opens in the requested order.
- [x] Trace the live switch through the header button, metrics gate, Manager Worker, and Broker stop command. Found that the Manager Worker wrapper timed out at 3 minutes while its Broker stop request allowed Maya restoration to take 16 minutes; the wrapper could report failure before the requested switch completed.
- [x] Set Broker Worker timeouts through one policy helper; `disable` now gets 17 minutes, leaving one minute beyond the Broker stop timeout. Offline smoke checks cover both switch directions, stopped-mode preference toggling, and all operation timeout classes.
- [x] Focused `ui_midcheck_smoke` passed. Maya Win-Manager v0.0.11 x64 candidate compiled with no browser-runtime imports; it is unsigned and isolated, and production binaries were not replaced.
- [ ] Update and reopen the production Manager after it can be closed cleanly. Computer Use could capture the current window but rejected close-button input, so it remains open on the prior build.
- [ ] Do not click the live Maya-only / Maya + Broker switch until Daniel confirms Drakula's Malkah API task is finished. No Maya or Broker process was changed.
- [ ] Keep the Broker goal active until a permitted live round-trip and remaining Broker/media acceptance checks are verified.

## Daniel's Broker path hardening and continued UI follow-up — 2026-12-02

- [x] The Settings submenu remains Savings, Chat defaults, Connect your tools, and Data beneath Settings. Current visual checks had the pages scrolling below the pinned header; the earlier reported overlap did not reproduce. The active plan retains this as an acceptance requirement.
- [x] Trace found the Manager-side runtime switch could time out after three minutes although Broker disable permits Maya restoration for up to sixteen minutes. The shared Worker timeout policy now allows seventeen minutes for disable; focused mode/timeout smoke checks passed.
- [x] Hardened Hugging Face asset directory creation: check the Win-Manager root and every directory component below it for reparse points, creating one component at a time before descending. This closes the static junction/symlink redirection gap between `WinManager` and the selected asset path.
- [x] Compiled the current Broker source as x64 and passed the PE check for absence of browser-runtime imports. Isolated candidate: `.verify-ui-20261201-182239-104-33cd2c\MayaBroker-hfpath-20261202-115201.exe` (SHA-256 `B8827D58EEFDE11E66C6315946A593CC50DED79C0FA6DFB41ADB58662203EE2A`). It was not installed or launched.
- [x] Eight offline smoke tests passed: HF asset policy, HF integrity, LFS OID handling, HTTP server framing, MCP cancellation with a synthetic key, Broker lifecycle policy, proxy/SSE forwarding, and Manager UI policies.
- [x] Read-only process inspection found the Broker service PID 145040 owns the API listener on port 8082, Maya server/runtime processes use the Maya `serve\server.py` and abliterated profile, and PID 273556 is the MCP stdio bridge. The Python interpreter path under `C:\DMS\tools` is only the interpreter used for Maya's server/telemetry commands in this process tree; no process was changed.
- [ ] Win-Manager was absent from the process and window-title inventory at the latest check, despite the earlier report that it was open. No Manager was launched and production binaries were not replaced.
- [ ] Do not switch live runtimes, restart Maya/Broker, run model/media acceptance, access `HF.txt`, or issue private Hub requests until Daniel confirms Drakula's Malkah API task is finished. The HF smoke that writes/deletes a reserved Credential Manager alias and all live-media acceptance scripts were intentionally skipped.
- [ ] Keep the goal active until a permitted live switch round-trip, media generation/restoration, gallery, downloads, and remaining UI acceptance checks are verified.
## Daniel's Broker stop-timeout correction — 2026-12-02

- [x] Tracing the full `StopBroker` implementation showed two sequential waits: up to 15 minutes for Broker endpoint/ownership release, then up to 15 minutes for Maya health and prior loaded-model state. The earlier 17-minute estimate only covered the first wait and was insufficient.
- [x] Raise the Broker CLI wait to 31 minutes and the Manager's Worker wait to 32 minutes, preserving one minute of headroom at each wrapper boundary.
- [x] Rebuild Maya Win-Manager v0.0.11 as an isolated x64 candidate at `.build-20261202-115315-788-219cd5`; x64 and no-browser-runtime PE checks passed. Production binaries were not replaced or launched.
- [x] Recompile and run `ui_midcheck_smoke.cpp`; the 32-minute timeout policy, switch direction, saved-mode toggle, sidebar order and page-scroll checks passed.
- [ ] The live runtime round trip remains gated until Daniel confirms Drakula's Malkah API task is finished. No Maya or Broker process was stopped, restarted, or switched.

## Daniel's Settings navigation and disabled runtime switch follow-up — 2026-12-02

- [x] Add to the active goal and plan: keep Chat, Monitor, Models, Broker, and About and updates at top level; put Savings, Chat defaults, Connect your tools, and Data beneath the expandable Settings item.
- [x] Recheck Chat defaults, Connect your tools, and About and updates in the one open Manager window. Their page content remained below the pinned header while scrolling; the overlap was not reproduced.
- [x] The current accessibility state showed Broker Active with the header's “Switch to Maya only” button disabled. Source traced this to disabling the action for every non-refresh Manager job, including read-only status work.
- [x] Keep the switch clickable except while a switch, metrics confirmation, or Maya update is already in progress. Read-only Broker status operations may finish before a clicked switch proceeds; active generation, downloads, model/settings changes, and other mutations still fail closed with a visible reason. Maya request counts and the Broker media lease are checked again before the transition.
- [x] Added offline policy assertions for read-only Broker operations, mutations, and switch-button gating. The focused ui_midcheck_smoke passed.
- [x] Compiled an isolated Maya Win-Manager v0.0.11 x64 candidate with no browser-runtime imports. Compiler scratch and test output are retained under .build-20261202-121151-193-00d5be.
- [ ] Production replacement and visual verification of the updated switch remain pending: Computer Use could read the open window but failed to deliver close/focus input (foreground window did not report a process id). The existing Manager stays open; no shell kill or alternate forced close was used.
- [ ] Do not perform the live Maya + Broker ↔ Maya-only round trip until Daniel confirms Drakula's Malkah API task is finished. Maya v1.1.90 and the Broker service/MCP bridge were left running.
- [ ] Keep the overall Broker goal active until a permitted live round trip and media, gallery, download, and remaining UI acceptance checks are completed.

## Production Win-Manager v0.0.11 checkpoint — 2026-12-02

- [x] Rebuilt and installed the production x64 Manager and Worker from the current dev source. Build checks confirmed no embedded browser runtime; both installed binaries verify with the locally installed Maya Win-Manager publisher certificate.
- [x] Verified installed versions are 0.0.11 and recorded SHA-256 values in the task report. The pre-replacement production backup remains under ..\_codex-backups\manager-production-replace-20261202-121500433-cef07c.
- [x] Read-only runtime check confirms Maya v1.1.90, both MayaBroker processes, and the 0.0.0.0:8082 listener remain present. No Maya or Broker process was changed.
- [ ] Open and visually verify the new Manager switch state. Explorer is displaying its Windows Open File Security Warning; the user confirmation is pending before clicking Run. Do not start it through PowerShell or another route.
- [ ] Do not exercise Maya-only ↔ Maya + Broker while Drakula's Malkah API task remains unconfirmed finished.
- [ ] Keep the overall Broker goal active until a permitted live mode round trip and media, gallery, Hugging Face download, and remaining UI acceptance checks are verified.

## Daniel's Settings navigation and mode-switch follow-up — 2026-12-02

- [x] Add this request to the active Broker goal plan: Chat, Monitor, Models, Broker, and About and updates stay at the top level; Savings, Chat defaults, Connect your tools, and Data remain under expandable Settings.
- [x] Visually rechecked the open v0.0.11 Manager while About and updates was scrolled. The fixed header stayed fully visible, and the page content remained clipped below it. Earlier visual checks in this session also confirmed the same behavior on Settings, Chat defaults, and Connect your tools.
- [x] Source review confirms `NativeSidebarNavIndexAt` maps the requested Settings submenu, while `ClipPageContentChildren` clips scrolled page controls and `RaiseHeaderControls` reasserts the header layer after layout.
- [x] Source review confirms the switch button routes to Broker `enable` or `disable` based on current Broker ownership, refreshes Maya activity counts, refuses unknown/busy work and an active media lease, and only persists the next-start mode after the transition is confirmed.
- [x] The open UI currently reports Broker Active, a visible/enabled `Switch to Maya only` action, and `Maya only` as the next-start mode.
- [ ] Do not live-switch between Maya-only and Maya + Broker until Daniel confirms Drakula's Malkah API task is finished. A UI/source check is not runtime acceptance; the requested round trip is still unverified.
- [x] No Maya or Broker process was stopped, restarted, updated, or switched during this check. No media/model test or HF credential access was performed.
- [ ] Keep the overall goal active until the permitted runtime round trip and Broker/media acceptance checks are completed.


## Daniel's Settings scroll and runtime-switch follow-up — 2026-12-02

- [x] Add to the active Broker goal: Chat, Monitor, Models, Broker, and About and updates stay at the top level; Settings expands Savings, Chat defaults, Connect your tools, and Data.
- [x] Keep the Settings submenu in that order. Align generic-page clipping, scroll invalidation, and scrollbar track with the 150 px content origin, leaving Monitor's existing 136 px viewport unchanged.
- [x] Fix the live switch waiting path: when the button encounters an in-flight background metrics poll, its success and failure handlers now resume or safely cancel the queued switch instead of leaving the button disabled.
- [x] Focused `ui_midcheck_smoke` passed for the page clipping boundary and existing switch policies. The Manager and Worker were rebuilt as signed x64 v0.0.13 binaries with no browser-runtime imports.
- [x] Reopened v0.0.13 from Explorer as one non-elevated Manager instance. Visually checked Settings, Chat defaults, Connect your tools, and About while scrolling: the header remained pinned and page content stayed beneath it; the enabled switch label is visible.
- [ ] Investigate the remaining Windows “Open File - Security Warning” prompt. The v0.0.13 binaries are signed and signature-valid, and no UAC/RunAs prompt appeared; Explorer still showed a generic Run/Cancel warning. Do not weaken Windows security globally to suppress it.
- [ ] Keep the Maya-only ↔ Maya + Broker round-trip pending until Daniel confirms Drakula's Malkah API task is finished. No Maya or Broker process was stopped, restarted, updated, or switched.
- [ ] Keep the active Broker goal open until the permitted runtime round-trip, media generation/restoration, gallery, and Hugging Face download acceptance checks are complete.

## Daniel's scroll-edge and live-mode switch correction — 2026-12-02

- [x] Add this request to the active Broker goal: compare Chat defaults, Connect your tools, and About and updates scrolling against Monitor; preserve the top-level Chat, Monitor, Models, Broker, About and updates links; keep Savings, Chat defaults, Connect your tools, and Data inside the Settings dropdown.
- [x] Recheck the open Manager. The header stayed pinned on the inspected pages, but generic Settings pages left black strips at the scroll viewport edge while Monitor repainted cleanly. The generic clip update invalidated children with `RDW_NOERASE`, leaving newly exposed parent pixels unpainted.
- [x] Trace the live switch completion path. It refreshed button state before clearing `g_brokerModeSwitchOperation`, which kept the control disabled after a handoff and prevented the return switch. The early Worker-busy path could also leave the transition flag set.
- [x] Fix generic scroll repaint to erase the exposed page background and re-render children. Clear a mode-switch flag if a handoff cannot start, guard against duplicate clicks while switching, and refresh lifecycle buttons after every Broker operation has cleared its transition state.
- [x] The scroll-edge follow-up was built into the current v0.0.16 Manager. The focused offline UI smoke checks pass; live visual inspection confirmed generic pages stay below the fixed header.
- [x] Leave Maya and Broker running unchanged. Do not live-switch Maya-only ↔ Maya + Broker or run media/model tests until Daniel confirms Drakula's active Malkah API task is finished.
- [ ] Keep the goal active until a permitted live round-trip and remaining Broker/media acceptance checks are verified.

## Daniel's Settings scrolling and runtime-mode switch follow-up — 2026-12-02

- [x] Add to the active Broker goal: keep Chat, Monitor, Models, Broker, and About and updates at the top level; put Savings, Chat defaults, Connect your tools, and Data beneath expandable Settings.
- [x] Visually inspect the open v0.0.16 Manager with Connect your tools and About and updates scrolled. The fixed header remained visible and page content stayed beneath it. Chat defaults was also checked in the same window; the overlap did not reproduce.
- [x] Use one generic-page viewport origin for clipping, scrollbar drawing, scrollbar hit-testing, and thumb dragging. NativePageScrollTrackTop keeps generic Settings pages below their header while Monitor retains its existing viewport. The focused ui_midcheck_smoke assertions pass for both viewport types.
- [x] Trace the live switch path from the header button through Manager and Worker to Broker enable/disable. Offline policy checks cover Maya-only to Maya + Broker, the return direction, stopped-mode preference changes, and busy/update gating. The current UI exposes an enabled Switch to Maya only button while Broker is active.
- [x] Confirm the current production Manager is v0.0.16 and remains open as one non-elevated instance. Maya and Broker were not changed during this check.
- [ ] Do not click the live switch until Daniel confirms Drakula's active Malkah API task is finished. The live Maya-only ↔ Maya + Broker round trip is not yet verified.
- [ ] Keep the overall Broker goal active until the permitted live switch round trip and remaining media, gallery, and Hugging Face acceptance checks are complete.

## Daniel's Hide thoughts and build follow-up — 2026-12-02

- [x] Add an event-time/key guard between the transcript hit-test and Rich Edit notification paths so one physical click cannot collapse and immediately reopen a reasoning disclosure. A new mouse-down clears the marker for the next deliberate click.
- [x] Add focused duplicate-event policy assertions to ui_midcheck_smoke and run them successfully.
- [x] Fix the generic scrollbar helper compile error by deriving viewportTop from the same page policy used for track drawing and hit-testing.
- [x] Build and install signed x64 Maya Win-Manager v0.0.17. Both Manager and Worker signatures verify as Maya Win-Manager Local Publisher; the build's x64 and no-browser-runtime PE checks passed. The verified pre-replacement executable backup is under ..\_codex-backups\WinManager-build-20261202-145810-933-c2cb26.
- [ ] Visually click Hide thoughts to confirm the transcript collapses in the installed app. No Maya chat request was sent; the prior CUA attempt could read the UI but could not deliver app input.
- [ ] Explorer's Open File - Security Warning for the signed v0.0.17 Manager is awaiting action-time confirmation before launch. Do not weaken Windows security settings to suppress it.
- [ ] Keep the live Maya-only ↔ Maya + Broker round trip gated until Daniel confirms Drakula's Malkah API task is finished.

## Daniel's fixed-header, Settings-menu, and runtime-switch follow-up — 2026-12-02

- [x] Add the requested menu structure to the active Broker goal: Chat, Monitor, Models, Broker, and About and updates stay at the top level; Savings, Chat defaults, Connect your tools, and Data remain under the expandable Settings item.
- [x] Recheck the open v0.0.18 Manager at 1800x1020. Settings, Chat defaults, Connect your tools, and About and updates all scrolled beneath the fixed header; the header stayed visible. Monitor was also checked as the reference page. No overlap reproduced.
- [x] Confirm ShowPage resets the shared Settings-page scroll offset on navigation, and the scaled viewport is used for page clipping and scrollbar geometry.
- [x] Confirm the visible Switch to Maya only header action is enabled while Broker is active. Source routes the action through the common guarded live-switch path and Worker enable/disable operations; offline smoke covers target direction and busy/update gating.
- [x] Compile the current Broker sources as an isolated x64 candidate. PE checks passed and confirmed no browser-runtime imports; production Broker executable was not replaced. Candidate: Broker/build/candidate-20261202-140134-795-68ed97/MayaBroker.exe.
- [x] Compile and run eight offline smoke tests: Broker lifecycle policy, HF asset policy, HF integrity/LFS OIDs, loopback HTTP, proxy/SSE, MCP cancellation, and Win-Manager UI policy. All passed; tests used synthetic credentials and local loopback only. No Maya request or media generation was run.
- [x] Read-only runtime checks show Maya health ok, the DeepSeek model loaded at 272,000 context, Broker ready, and no Broker media lease. One non-elevated v0.0.18 Manager window is open; its local-publisher signature is valid.
- [ ] Live Maya + Broker ↔ Maya-only switching remains unverified. Do not exercise it until Daniel confirms Drakula's active Malkah API task is finished. No Maya or Broker process was stopped, restarted, updated, or switched during this follow-up.
- [ ] Keep the overall goal active until the permitted live mode round trip and remaining Broker/media, gallery, and Hugging Face acceptance checks are complete.

## Daniel's repeated fixed-header, Settings navigation, and runtime-switch follow-up — 2026-12-02

### Goal acceptance criteria

- Keep Monitor as the reference layout. Chat defaults, Connect your tools, and About and updates must scroll inside the content viewport beneath the pinned header; scrolled cards must never paint over the header.
- Keep Chat, Monitor, Models, Broker, and About and updates at the top level. Settings expands Savings, Chat defaults, Connect your tools, and Data.
- The mode switch must complete both live directions through the guarded lifecycle path: Maya + Broker to Maya only, then Maya only back to Maya + Broker. Show a clear progress or failure state and save the next-start mode only after the runtime transition is confirmed.

### Read-only check on the current production window

- Rechecked the single open v0.0.18 Manager at its current display size. Settings expands to the requested children. Scrolled Chat defaults, Connect your tools, and About and updates: their contents stayed below the pinned header. Monitor remains the matching reference. The reported overlap was not reproduced in this window.
- Read-only Broker status on 127.0.0.1:8082 returned ready, no media lease, profile maya-ds4-abliterated.json, and the original Maya/model state as running/loaded before Broker handoff. This status does not establish that Drakula's Malkah task is finished.
- The header switch button is visible and enabled. Source routes it through BeginLiveModeSwitch, fresh Maya activity checks, Worker enable/disable, and Broker's verified restore path. Existing offline policy coverage exercises target direction, busy gating, and transition timeouts; it does not prove a live runtime round trip.
- A MayaBroker MCP stdio bridge remains present under a Python parent. No switch was triggered; preserve the active API workflow until Daniel confirms the Malkah task is finished. Capture the live status/error during the eventual round trip before deciding whether another code change is needed.
- No UI/source change was justified by this visual check, because the header overlap was not reproducible. The live switch complaint remains unverified and is still an acceptance item.

## Daniel's Settings navigation and live-mode switch follow-up - 2026-12-02

### Acceptance criteria added to the active Broker goal

- Keep Monitor as the reference for fixed-header scrolling. Settings, Chat defaults, Connect your tools, and About and updates must keep all scrolled content below the pinned header.
- Keep Chat, Monitor, Models, Broker, and About and updates as top-level links. Expand Settings to reveal Savings, Chat defaults, Connect your tools, and Data.
- Make the live switch change the running session in both directions: Maya + Broker to Maya only, then Maya only back to Maya + Broker. Show progress or a clear failure reason and save the next-start mode only after the runtime transition is confirmed.

### Verification in this follow-up

- [x] Inspected the one open Manager window. The Settings submenu is in the requested order; Broker and About and updates remain top-level.
- [x] Scrolled Settings, Chat defaults, Connect your tools, and About and updates at the current 1800x1020 window size. The fixed header stayed visible and page content remained beneath it; overlap was not reproduced.
- [x] Traced the switch button from its native click handler through fresh metrics checks and the Worker `enable`/`disable` operation. The button was visible and enabled while Broker was active. Existing offline smoke assertions cover the two target directions, busy gating, Settings navigation order, and page clipping.
- [x] Ran the existing `ui_midcheck_smoke.exe`; it exited 0 with `ui-midcheck-smokes=passed`.
- [ ] Do not live-switch Maya or Broker until Daniel confirms Drakula's active Malkah API task is finished. A visible enabled button and offline policy tests do not prove the live round trip.
- [ ] If the live switch still fails after authorization, capture the Manager status text and Worker/Broker result for that attempt before changing the guarded lifecycle path.
- No source change was justified in this review: the reported overlap was not reproduced and the current source already contains the requested navigation and switch routing. Maya, Broker, and the active API workload were left untouched.

### Latest continuation check — 2026-12-02

- [x] Rechecked Chat defaults, Connect your tools, and About and updates at the currently resized Manager window. Scrolling stayed below the pinned header, matching Monitor; overlap was not reproduced.
- [x] Confirmed the top-level menu remains Chat, Monitor, Models, Broker, About and updates; Settings expands Savings, Chat defaults, Connect your tools, and Data.
- [x] Read-only Maya health and metrics report v1.1.90, Broker-served Maya, and `active=0`, `queued=0`, `writing=0` at check time. This snapshot does not confirm Drakula's Malkah task is finished.
- [x] Confirmed one MayaNative v0.0.18 window and two MayaBroker processes: the Broker service and its MCP stdio bridge. Both were preserved. The Manager signature verifies as Maya Win-Manager Local Publisher.
- [x] Built an isolated MayaBroker v0.0.1 x64 candidate from current source at `Broker/build/candidate-20261202-152715-408-d3ff71`; PE checks confirmed no browser-runtime imports. Production Broker was not replaced.
- [x] Built isolated Maya Win-Manager and Worker v0.0.18 x64 candidates at `.build-20261202-172233-357-387748`; PE checks confirmed no browser-runtime imports. They were not signed, installed, or launched.
- [x] Extracted Hugging Face alias validation and the tokenless public label into `Broker/src/hf_account_policy.h`; a credential-free smoke test verifies the reserved `@public` alias and allowed alias shape.
- [x] Freshly compiled and ran eleven offline tests: Broker asset policy, account policy, integrity, LFS OID, lifecycle, HTTP server, proxy/SSE, MCP cancellation, Manager UI policy, settings flow, and display geometry. All passed. Local loopback tests used ephemeral ports and synthetic data.
- [ ] Kept `hf_public_access_smoke` skipped because it enumerates real Windows Credential Manager and invokes write/delete methods. No HF token file or private Hub endpoint was accessed.
- [ ] Keep the live Maya + Broker ↔ Maya-only round trip pending Daniel's explicit confirmation that Drakula's API task is finished. Source routing and offline tests are not live runtime acceptance; do not click the switch yet.

## Daniel's fixed-header and live-mode switch follow-up — 2026-12-02

### Acceptance criteria added to the active Broker goal

- Keep Monitor's pinned-header scrolling consistent on Chat defaults, Connect your tools, and About and updates. Content must remain clipped beneath the header while scrolling.
- Keep Chat, Monitor, Models, Broker, and About and updates as top-level links. Keep Savings, Chat defaults, Connect your tools, and Data inside the expandable Settings item.
- Make the Maya-only / Maya + Broker control perform a guarded live transition in either direction. Refresh Maya activity and Broker lease state first, show progress and a specific reason when blocked, and save the next-start mode only after the switch is confirmed.

### Work completed in this continuation

- [x] Confirmed the active goal already covers native Broker UI integration; appended these UI and mode-switch acceptance criteria to its working plan.
- [x] The Settings submenu is already in the requested order; Broker and About and updates remain top-level.
- [x] Visually compared Chat defaults, Connect your tools, About and updates, and Monitor on the open v0.0.18 window at its current 1200x677 size. The header stayed pinned and content stayed below it during scroll. The reported overlap was not reproduced at this size; other monitor sizes remain to be checked.
- [x] Hardened the live switch path: it now requires a fresh Broker status/lease check before leaving Broker mode, fails closed if Broker is not ready or a media lease is active, and labels the button while Maya metrics, Broker status, or the runtime switch is in progress.
- [x] Queue a switch behind the Manager's read-only refresh/status jobs instead of dropping the action at that point. The pending button state is cleared on status failure and explains that no runtime changed.
- [x] Added offline assertions for ready/no-lease, active media lease, disabled Broker, and unknown Broker status.
- [x] Built an isolated Win-Manager v0.0.18 x64 candidate from current source at `.build-20261202-174642-016-7d773e`; PE checks passed and found no browser-runtime imports. Production binaries were not replaced or launched.
- [x] Compiled and ran `Broker/tests/ui_midcheck_smoke.cpp`; it exited 0 with `ui-midcheck-smokes=passed`.
- [ ] Do not live-switch Maya or Broker until Daniel confirms Drakula's active Malkah API task is finished. No runtime switch, Maya request, model operation, or media test was run here.
- [ ] After that confirmation, test both switch directions through Win-Manager and verify Maya health, loaded model, API listener ownership, Broker status, and saved next-start mode after each transition.
- [ ] Verify the fixed-header scroll behavior at the other display sizes before calling the visual issue fully accepted.
## Daniel's Settings navigation and runtime-switch follow-up - 2026-12-02 (v0.0.19)

### Acceptance criteria

- Keep Monitor as the reference for fixed-header scrolling. Chat defaults, Connect your tools, Settings, and About and updates must scroll inside the content viewport; cards stay beneath the pinned header.
- Keep Chat, Monitor, Models, Broker, and About and updates at the top level. Settings expands to Savings, Chat defaults, Connect your tools, and Data.
- Make the live Maya + Broker to Maya-only and return switch reliable. Refresh request and Broker lease state, show progress and a specific failure reason, and save the selected next-start mode only after runtime success.

### Work and verification

- The Settings submenu and requested top-level links are already present. Scrolling was visually checked on v0.0.18 at the available 1200x677 and 1800x1020 layouts; no header overlap reproduced. Keep the report scoped to those tested sizes.
- Hardened the switch path to use a fresh Broker status and media-lease check before leaving Broker mode; it fails closed on unknown, disabled, or leased Broker state.
- The switch action now waits behind the Manager's read-only metrics/status refresh, presents progress text, and clears the pending state with an explanation if refresh fails.
- Added offline assertions for ready/no-lease, active media lease, disabled Broker, and unknown Broker status. ui_midcheck_smoke.exe passed.
- Rebuilt and installed signed x64 Maya Win-Manager v0.0.19. Manager and Worker signatures verify as Maya Win-Manager Local Publisher; x64 and no-browser-runtime PE checks passed. The previous production binaries were backed up before replacement.
- Maya engine, Broker service, MCP bridge, and API listener were preserved. No Maya model/media request or live mode switch was issued.
- Explorer opened the Windows SmartScreen prompt for the new Manager. The window has not yet been relaunched; the action-time confirmation is pending.

### Remaining acceptance

- Do not click either live switch direction or run model/media tests until Daniel confirms Drakula's active Malkah API task is finished.
- After that confirmation, verify both runtime switch directions through Win-Manager and check Maya health, loaded profile, API listener ownership, Broker status, and saved startup mode.
- Recheck header clipping and resizing on the remaining monitor layouts; those display layouts have not been verified in this continuation.
- Keep the overall Broker goal active until the runtime round trip and remaining Broker/media, gallery, and Hugging Face acceptance checks are complete.

## Daniel's Settings dropdown and runtime-switch follow-up - 2026-12-02

### Acceptance criteria

- Match Monitor's pinned-header behavior on Settings, Chat defaults, Connect your tools, and About and updates. Scrolled content stays clipped beneath the header.
- Keep Chat, Monitor, Models, Broker, and About and updates at the top level. Settings expands Savings, Chat defaults, Connect your tools, and Data.
- The header switch changes the live runtime in both directions: Maya + Broker to Maya only, then Maya only to Maya + Broker. Show progress or a clear reason, and save the next-start selection only after runtime confirmation.

### Read-only findings and offline work

- Source review confirms all requested Settings pages use the generic content viewport beneath the fixed header; the Settings submenu and top-level Broker/About links are wired through the native navigation map.
- Source review confirms the switch button routes to the guarded enable/disable path, checks fresh activity and Broker lease state, and validates the Worker result before saving startup mode. Offline policy coverage checks both switch directions and the busy/status gates.
- A read-only local check reported Maya healthy, Broker ready, no media lease, and `active=0`, `queued=0`, `writing=0`. The Manager process/window was not present in the process/UI inventory at this check, so no visual verification or live switch was performed.
- The selected `maya-ds4-abliterated.json` profile has `MAYA_DS4_SLOT_KEEP=1`; `maya-ds4.json` leaves it unset. The Broker reports retention from the profile it loaded at startup.
- Corrected Broker status and tool descriptions to report profile-based DeepSeek disk-slot retention separately from an active in-memory KV snapshot. `MAYA_DS4_SLOT_KEEP=1` can restore matching prompt/tool histories from disk; it does not guarantee preservation of arbitrary external context.
- Rebuilt isolated x64 Broker and Manager candidates from current source; both passed their PE checks and no-browser-runtime checks. Recompiled and ran `ui_midcheck_smoke` and `policy_smoke`; both passed. Production binaries and live runtimes were not replaced.
- Do not live-switch or run media/model tests until Daniel confirms Drakula's active Malkah API task is finished. Keep the goal open until the runtime round trip and remaining Broker/media, gallery, HF download, and visual acceptance checks are completed.

## Daniel's Settings scroll and live mode-switch follow-up - 2026-12-02

### Acceptance added to the active goal

- Make Chat defaults, Connect your tools, About and updates, and every Settings child scroll like Monitor: the header stays fixed and scrolled content is clipped beneath it.
- Keep Chat, Monitor, Models, Broker, and About and updates at the top level. Put Savings, Chat defaults, Connect your tools, and Data under the expandable Settings item.
- Make the live mode control switch Maya + Broker to Maya only and back. The handoff must run the selected runtime, verify it is healthy, and only then save the next-start mode.

### Root cause and implementation

- The Settings child map already matched the requested menu order. Its click policy now has direct assertions for expanding from another page and toggling the Settings group while on one of its pages.
- All page scroll clipping uses `NativePageHeaderBottom`; the generic Settings pages retain their 150px card inset while the scroll viewport begins at the fixed header edge. The smoke check covers the header gap and scaled layout cases.
- The Maya-only header action previously used ordinary Broker disable. Ordinary disable intentionally restores Maya's state from before Broker started, so if Broker had started while Maya was stopped, selecting Maya only stopped Broker and left Maya stopped.
- Added a distinct `switch-to-maya` operation. It asks Broker to start the selected Maya profile on its normal configured address after releasing the port. The Worker waits for healthy Maya and a loaded model before returning success. Ordinary disable still restores the original running/stopped and loaded/unloaded state.
- The Manager saves the new startup mode only after the Worker confirms the runtime transition, then refreshes lifecycle controls so the reverse switch remains available.

### Offline verification

- [x] `ui_midcheck_smoke` passed with coverage for fixed-header clipping, Settings submenu mapping/toggle behavior, both mode-switch operation targets, and Maya restoration versus Maya-only startup.
- [x] Built isolated Maya Win-Manager v0.0.19 x64 candidate; PE checks passed and found no browser-runtime imports. Candidate was not installed or launched.
- [x] Built isolated Maya Broker v0.0.1 x64 candidate; PE checks passed and found no browser-runtime imports. Production Broker was not replaced.
- [x] `git diff --check` passed.
- [x] Read-only process check found the Maya engine and Broker service/MCP bridge still running; none were stopped or restarted.

### Remaining acceptance gates

- [ ] Visually verify Settings, Chat defaults, Connect your tools, About and updates, and Monitor while scrolling in the running Manager and at the remaining display sizes. The Manager window was not present in the process inventory during this check, so no UI was launched.
- [ ] Do not live-switch Maya or Broker until Daniel confirms Drakula's Malkah API task is finished. Offline build and policy checks do not prove the live handoff.
- [ ] After that confirmation, test both directions through Win-Manager and verify the selected profile, Maya health/model state, API listener ownership, Broker status, and saved startup mode.
- Keep the overall Broker goal active until the runtime round trip and remaining Broker media, gallery, and Hugging Face acceptance checks are complete.

## Daniel's Broker offline audit continuation - 2026-12-02

### Offline evidence added

- [x] Source review confirmed an absent `BrokerOnStart` registry value defaults to Maya-only. The ordinary Maya start path remains the default; Broker starts through the explicit Broker mode branch.
- [x] Runtime ownership review confirmed Maya process selection uses executable, command-line/root, parent, and creation-time checks and holds verified process handles before any stop. The Broker-owned server gets its parent-pipe shutdown path; the existing-Maya handoff checks status and unloads the model before stopping.
- [x] Ran eight current-source offline smokes: Broker lifecycle/lease policy, HF account aliases, HF asset policy, LFS OID parsing, file integrity hashes, HTTP server protocol, streaming proxy, and MCP cancellation. All eight passed. The two HTTP tests used isolated ephemeral loopback listeners.
- [x] No model inference, media runtime, HF token file, Credential Manager, or Hugging Face network request was used. Maya, Broker, and the 8082 listener were left running.

### Remaining goal gates

- [ ] After Daniel confirms Drakula's Malkah API task is finished, perform the Win-Manager owned Maya-only ↔ Maya + Broker round trip and verify actual listener ownership, selected model/profile, loaded state, and startup-mode persistence.
- [ ] Perform authorized live media generation/cancellation/restoration, gallery image/video handling, and authenticated Hugging Face download acceptance. Offline tests do not prove GPU/runtime or private Hub behavior.
- [ ] Reconcile the Manager-window inventory and complete visual acceptance on the three displays. The latest process inventory still did not find MayaNative/MayaManagerWorker; no desktop interaction or launch was made.
- Keep the overall Broker goal active until these runtime and media acceptance gates are proven.

## Daniel's fixed-header and runtime-switch follow-up - 2026-12-02 (source and production alignment)

### Acceptance added to the active goal

- [ ] Chat defaults, Connect your tools, About and updates, and every Settings child must scroll like Monitor: the header remains fixed and content stays clipped below it.
- [ ] Keep Chat, Monitor, Models, Settings, Broker, and About and updates as the visible top-level navigation. Expand Settings to reveal Savings, Chat defaults, Connect your tools, and Data; collapse those children when Settings is collapsed.
- [ ] The live switch must complete Maya + Broker → Maya only and back, confirm the destination runtime before saving the next-start mode, and report a specific reason without changing either runtime when preconditions fail.
- [ ] Before switching away from Broker, verify the running service advertises the Maya-only handoff capability. An older service must be blocked with a clear update/restart explanation rather than timing out after a stop request.
- [ ] Visually verify the pages and mode control in the actual Manager window. Do not claim visual acceptance from source or build checks alone.

### Findings and work in this continuation

- [x] Read-only comparison found the installed Manager executables were older than the current source: the installed Manager/Worker were built at 15:56 UTC while the source's layout and mode-switch fixes were modified around 17:05 UTC. The installed Broker executable was built at 03:55 UTC while its current source contains later live-switch handoff behavior. This explains how a stale Manager build could show old layout and why a switch request could reach an older Broker service. The Manager process was not present when checked.
- [x] The current source already maps the collapsed sidebar to Chat, Monitor, Models, Settings, Broker, About and updates; Settings expands Savings, Chat defaults, Connect your tools, and Data. Its child-window clipping and page-paint clip share the fixed header boundary used by Monitor.
- [x] Added `supports_live_maya_only_switch` to the current Broker status response. The Manager now refuses Maya-only switching when the active service lacks that capability and reports that an idle-window Broker update/restart is required. Offline `ui_midcheck_smoke` passed with both capability-present and capability-missing cases.
- [x] Built current Manager/Worker v0.0.19 and Broker v0.0.1 x64 candidates. PE checks passed; no browser-runtime imports were found. The Manager and Worker candidates were signed by the local Maya Win-Manager Publisher and verified before installation. The Manager/Worker files were installed only after a byte-for-byte backup and SHA-256 verification.
- [x] Built a Broker candidate under `Broker/build/candidate-20261202-174855-619-65bedf`; it was not copied over the active Broker executable.
- [ ] Windows opened an `Open File - Security Warning` when the installed Manager was launched through Explorer. The app process did not appear, and Computer Use could not capture or dismiss the dialog (`GetCursorPos failed: Access is denied`). No PowerShell UI automation was used. The current window therefore has not been visually verified or left open yet.
- [ ] The live Maya + Broker runtime remains active, with Maya and Broker processes still using the existing Broker executable. No live switch, Maya restart, model request, or media test was run. Replace/restart Broker and verify both switch directions only after Daniel confirms Drakula's Malkah API task is finished.

### Remaining acceptance gates

- [ ] Resolve the Explorer security prompt and verify the installed Manager window visually; compare scroll on Monitor, Settings children, Connect your tools, About and updates, and the collapsed/expanded Settings navigation.
- [ ] Once Daniel confirms the active Malkah task is finished, update/restart the Broker through Win-Manager, then test Maya + Broker → Maya only → Maya + Broker. Verify process ownership, health, loaded profile/model, API listener ownership, Broker status, and saved startup mode after each transition.
- [ ] Keep the overall Broker goal active until live runtime switching, media generation/restoration, gallery handling, authenticated Hugging Face download, and remaining visual acceptance are proven.

## Daniel's Settings navigation, fixed-header, and live-switch follow-up - 2026-12-02

### Acceptance added to the active goal

- [ ] Chat defaults, Connect your tools, About and updates, and every Settings child scroll like Monitor: the header stays pinned and content clips beneath it.
- [ ] Keep Chat, Monitor, Models, Settings, Broker, and About and updates at the top level, with About and updates last. Settings expands Savings, Chat defaults, Connect your tools, and Data.
- [ ] Make the visible live switch complete Maya + Broker -> Maya only -> Maya + Broker, with destination health/model state confirmed before saving the next-start mode.
- [ ] Keep Maya and the active Broker untouched until Daniel confirms Drakula's Malkah API task is finished.

### Evidence from this continuation

- [x] Current native source maps the collapsed menu to Chat, Monitor, Models, Settings, Broker, About and updates; expanding Settings inserts Savings, Chat defaults, Connect your tools, and Data beneath Settings. Existing offline smoke assertions cover both layouts and the Settings toggle.
- [x] Current native source routes generic Settings pages through the same fixed-header scroll viewport and sibling clipping used by Monitor. The source path is present, but this turn could not visually confirm it because MayaNative was absent and a Windows Open File - Security Warning window was present.
- [x] The current switch implementation has distinct `switch-to-maya` and `enable` operations, checks idle request counts and media lease, and verifies the destination before saving startup mode.
- [x] Read-only binary inspection found the active Broker process is using the older `Broker\\build\\MayaBroker.exe` (03:55 UTC) without `supports_live_maya_only_switch` / `--broker-switch-maya`; the current isolated Broker candidate contains both markers. This version mismatch explains why the active Maya-only transition cannot complete against the Broker currently serving port 8082. Win-Manager now reports the incompatibility and blocks before changing runtime state.
- [x] Maya, Broker, MCP bridge, and the 0.0.0.0:8082 listener were left running. No live switch, Maya restart, model request, or media test was run.

### Remaining acceptance gates

- [ ] Resolve the Manager launch warning through the already-authorized Explorer path and visually inspect Monitor, Settings, Chat defaults, Connect your tools, and About and updates while scrolling. Do not claim visual acceptance from source inspection alone.
- [ ] After Daniel confirms Drakula's Malkah task is finished, update/restart only the Broker as needed through Win-Manager, then verify the two live switch directions, process/listener ownership, loaded model, and persisted startup mode.
- [ ] Keep the overall Broker goal active until runtime switching, media generation/restoration, gallery handling, authenticated Hugging Face download, and visual acceptance are proven.

## Legacy Broker Maya-only switch compatibility - 2026-12-02

### Change

- [x] For a Broker that lacks `supports_live_maya_only_switch`, Win-Manager may use the existing `disable`/restore path only when fresh Broker status confirms Maya was already running and its model was loaded before Broker took ownership.
- [x] Keep the transition blocked for an old Broker if either prior-state flag is absent, false, or malformed. The normal supported `switch-to-maya` path remains preferred when the service advertises it.
- [x] Require a successful disabled result and, for the compatibility path, `maya_running=true` and `maya_restored=true` before persisting Maya-only as the next-start mode.
- [x] Added offline policy assertions for new Broker support, safe old Broker restoration, unsafe prior states, and Maya + Broker selection.

### Current runtime evidence and remaining gate

- [x] Read-only `GET /broker/status` on the existing session reported `ready`, no media lease, `maya_was_running_before_broker=true`, and `maya_model_was_loaded_before_broker=true`. The active old executable also contains the existing `--broker-stop` restore path and result fields.
- [x] Recompiled and ran `ui_midcheck_smoke.cpp`; `ui-midcheck-smokes=passed`, including the legacy restore decision and fail-closed prior-state cases.
- [x] Built Maya Win-Manager/Worker v0.0.19 from current source in isolated x64 candidate `.build-20261202-201549-222-61c5ed`; PE checks passed and found no browser-runtime imports. The candidate was not installed or launched.
- [ ] The compatibility switch has not been executed. Keep preserving Maya, Broker, and Drakula's Malkah task until Daniel confirms the task is finished; then verify the live round trip through Win-Manager.

## Daniel's Settings navigation, scroll, and runtime-switch follow-up - 2026-12-02

### Added to the active Broker goal

- [ ] Keep Chat, Monitor, Models, Settings, Broker, and About and updates at top level, with About and updates last. Make Settings expand and collapse Savings, Chat defaults, Connect your tools, and Data.
- [ ] Make Chat defaults, Connect your tools, About and updates, and every Settings child scroll inside the Monitor-style content viewport; the header stays fixed and scrolled content stays clipped below it.
- [ ] Make the live mode control switch Maya + Broker to Maya only and back. Verify fresh activity counters, Broker readiness, no media lease, and the destination runtime/model before saving the next-start mode.
- [ ] Visually verify navigation and scrolling in the live Manager at the available display sizes. Keep live runtime switching gated on Daniel's confirmation that Drakula's Malkah task is finished.

### Implementation evidence

- [x] Current native source maps the requested top-level and Settings-child order and includes About and updates last.
- [x] Current source routes Settings pages and About through the shared fixed-header scroll viewport and child clipping used by Monitor.
- [x] Current source provides a Maya-only compatibility handoff for an older Broker only when fresh status proves Maya and its model were running before Broker took ownership; otherwise the operation fails closed. The supported Broker switch operation remains preferred.
- [x] Rebuilt and installed Maya Win-Manager v0.0.19 plus Worker from current source. Build verified x64, no browser-runtime imports, version resources, signatures, and a byte-for-byte production backup.
- [ ] Visual acceptance is pending. The Manager process was absent in the process inventory; the Manager has not yet been opened for visual checks.
- [ ] The live Maya/Broker round trip remains pending Daniel's Malkah-task completion confirmation. No Maya/Broker process or model/media workload was touched.
## Daniel's Settings navigation, scroll boundary, and runtime switch follow-up - 2026-12-02

### Added to the active Broker goal

- [x] Keep Chat, Monitor, Models, Settings, Broker, and About and updates at top level, with About and updates last. Settings expands Savings, Chat defaults, Connect your tools, and Data.
- [x] Keep generic Settings pages below the pinned header while scrolling; retain Monitor's existing viewport behavior.
- [ ] Complete Maya + Broker -> Maya only -> Maya + Broker through the Manager switch control. Verify idle counts, Broker readiness/media lease, loaded destination model, API listener ownership, and next-start mode after each transition.
- [ ] Verify menu expansion, scroll clipping, and both switch directions in the actual Manager window. Keep all live Maya/Broker transitions gated until Daniel confirms Drakula's Malkah API task is finished.

### Findings and offline verification

- [x] The collapsed navigation already maps to Chat, Monitor, Models, Settings, Broker, About and updates; the expanded Settings list inserts Savings, Chat defaults, Connect your tools, and Data. Existing smoke assertions cover both menu orders and Settings expansion.
- [x] Found the scroll regression: `NativePageScrollViewportTop` ignored its generic-page argument, so Chat defaults, Connect, About, Data, Savings, and Broker clipped at 136 px instead of their 150 px content origin. Generic cards could enter the reserved header gutter as they scrolled.
- [x] Restored separate boundaries: generic pages use the scaled 150 px content origin; Monitor retains its 136 px header edge. Child-window clipping, background painting, scroll invalidation, and scrollbar layout all use this shared policy.
- [x] Updated and ran `Broker/tests/ui_midcheck_smoke.cpp`; `ui-midcheck-smokes=passed`, including generic/Monitor viewport bounds, scaled positions, scroll clipping, Settings menu order, switch policy, and monitor geometry.
- [x] Built an isolated Win-Manager v0.0.19 x64 candidate. PE checks passed and no browser-runtime imports were found. Candidate-only build did not replace production files or launch a UI.
- [x] Read-only process check found Maya (`maya-ds4.exe`) and two existing Broker processes still running. The active Broker image lacks the newer `supports_live_maya_only_switch` and `--broker-switch-maya` markers but does contain prior-state restoration markers; the Manager source has a fail-closed legacy restore path. No switch was executed.
- [ ] The candidate has not been installed or visually checked; the current process inventory had no `MayaNative.exe`, and Computer Use remains unavailable.
- [ ] Live switch acceptance remains pending Daniel's confirmation that Drakula's active Malkah task has finished. Do not restart Maya or the active Broker before that confirmation.

## Daniel's Settings dropdown and runtime mode follow-up - 2026-12-02

### Added to the active goal

- [ ] Keep Chat defaults, Connect your tools, About and updates, and every Settings child clipped below the fixed header while scrolling, matching Monitor.
- [ ] Keep Broker and About and updates as top-level links. Group Savings, Chat defaults, Connect your tools, and Data under a collapsible Settings menu.
- [ ] From a Settings child, clicking Settings returns to the Settings home and leaves the child menu expanded; from Settings home, clicking Settings collapses the child menu.
- [ ] Make the live mode button switch Maya + Broker to Maya only and back, and verify the actual destination runtime before saving the next-start mode.
- [ ] Upgrade Maya only through Win-Manager to the current upstream release and start it through Win-Manager after the active-work gate is released.
- [ ] Visually verify these pages and mode controls in the actual Manager window. Keep Maya and Broker live transitions gated on confirmation that Drakula's Malkah API task is finished.

### Current evidence and remaining gates

- [x] The requested navigation ordering and shared fixed-header scroll viewport are present in native source; offline UI smoke assertions cover scroll bounds and expanded/collapsed menu ordering.
- [x] Fixed the Settings-parent action from a child page: it now returns to Settings home without collapsing the submenu. Settings home itself still toggles the submenu.
- [x] The live mode control has explicit Maya-only and Maya + Broker operations, preflight checks, idle counters, Broker status verification, and startup-mode persistence after destination verification.
- [x] Read-only Broker status on 2026-12-02 reports `ready`, `media_lease=false`, and that Maya plus its model were running before Broker took ownership. The active Broker does not advertise the newer `supports_live_maya_only_switch` capability; the Manager's guarded compatibility path selects the older `disable`/restore operation only for that verified prior state.
- [ ] Do not exercise the live switch or update Maya until Daniel confirms the active Malkah API job is finished. Maya and Broker remain untouched.
- [ ] The Manager window could not be visually inspected through desktop control (`GetCursorPos: Access is denied`); the current process inventory did not contain `MayaNative.exe` or `MayaManagerWorker.exe` despite Daniel reporting the window open.
- [ ] Upstream GitHub's latest release endpoint currently resolves to Maya v1.1.91 (released 2026-12-02); the running engine remains v1.1.90. Upgrade is still pending the active-work gate and a usable Win-Manager UI session.

## Daniel's latest navigation and runtime-switch follow-up - 2026-12-02

### Added to the active goal

- [x] Keep Savings, Chat defaults, Connect your tools, and Data inside the expandable Settings menu; leave Broker and About and updates at top level, with About and updates last.
- [x] Use the same pinned-header scroll viewport for Settings children, Connect, About and updates, and Monitor.
- [x] Prevent the routine status poll from taking the Worker slot while a Maya/Broker switch is pending or active.
- [ ] Complete Maya + Broker -> Maya-only -> Maya + Broker through the Manager, and save next-start mode only after verifying each destination.
- [ ] Visually verify the Settings dropdown and below-header scrolling in the running Manager window.

### Findings and acceptance gates

- [x] Native navigation already has the requested Settings submenu and ordering; the current UI smoke checks assert both expanded and collapsed item orders.
- [x] The scroll policy already clips generic pages at the same 136 px pinned-header boundary as Monitor. Corrected the stale paint comment; the first generic card remains placed at 150 px.
- [x] Found the switch race: the periodic health timer could start a status Worker job while the switch waited for its separate metrics response, repeatedly deferring the switch. The timer now skips routine status polls while any switch stage is pending or active, with offline assertions for each state.
- [x] Read-only local checks show active=0, queued=0, writing=0 in `/metrics`, and Broker `/broker/status` reports ready with no media lease. This was a point-in-time read only; no runtime was switched.
- [ ] The running Broker is an older build without the explicit `supports_live_maya_only_switch` capability. Its legacy restore path is eligible because Broker reports Maya and its model were running before handoff; do not exercise it until Daniel confirms the Malkah task is finished.
- [ ] Daniel reports Manager is open, but the Windows process and visible-window query found no MayaNative or ManagerWorker process/window. Live UI proof remains pending; do not treat source smoke checks as visual acceptance.
- [x] Built an isolated Win-Manager v0.0.19 x64 candidate at `.build-20261202-221750-586-e4eb25`; PE checks passed and found no browser-runtime imports. CandidateOnly left production binaries unchanged and produced an unsigned candidate that was not launched.
- [x] Compiled and ran `Broker/tests/ui_midcheck_smoke.cpp` against the updated source in that candidate directory; result `ui-midcheck-smokes=passed` (SHA-256 `1E79588C4EB438A18C531F53ED62BFC43C6D84DEAB111A2A6267F6272C4C822C`).
- [x] `git diff --check` passed; Git reported only its existing LF-to-CRLF normalization warning for `Broker/PLAN.md`.
- [ ] Do not switch runtimes or upgrade Maya until Daniel confirms Drakula's active Malkah API task is finished.

## Daniel's Settings scroll, navigation, and runtime-switch follow-up - 2026-12-02

### Acceptance added to the active goal

- [ ] Chat defaults, Connect your tools, About and updates, and every Settings child must keep the header pinned and clip page content beneath it while scrolling, matching Monitor.
- [ ] Keep Chat, Monitor, Models, Settings, Broker, and About and updates at top level. Put Savings, Chat defaults, Connect your tools, and Data under the collapsible Settings item.
- [ ] The switch control must hand off Maya + Broker to Maya only and back, verify the destination engine/model before saving the next-start mode, and show a useful failure reason.
- [ ] Visually verify page scrolling and both switch directions in the live Manager after Daniel confirms Drakula's active Malkah API task is finished.

### Current-source review and offline evidence

- [x] Current native source already maps the requested top-level links and Settings children; the plan and policy smoke cover the expanded and collapsed orders.
- [x] Current source applies the shared pinned-header viewport and child clipping to Settings, Savings, Chat defaults, Connect, About, Data, and Broker pages. The policy smoke includes viewport, clipping, and scaled-layout assertions.
- [x] Current source routes the Maya-only operation through the Broker stop path with ensure_maya_running; the Worker waits for normal Maya health and verifies model-loaded state before returning success. The reverse operation uses Broker enable and requires Broker readiness before saving startup mode.
- [x] Built one fresh isolated Win-Manager v0.0.19 x64 candidate from current source at .build-20261202-223254-596-190a72. PE checks passed; no browser-runtime imports were found. Candidate hashes: MayaNative.exe 1DEFAFED2FC36C41294548D2AF291D69DDA851560A6BB85F7C189E3AC3DE85E0; MayaManagerWorker.exe 15A6BB95D108CE6E6B377D4C57735DBCFD6A5E01DD589E366C841522B6FECD59.
- [x] Compiled and ran Broker/tests/ui_midcheck_smoke.cpp; ui-midcheck-smokes=passed.
- [ ] Production executables remain v0.0.19 and were not replaced in this checkpoint. The process inventory did not find MayaNative or MayaManagerWorker, while desktop inspection failed with GetCursorPos: Access is denied; therefore the reported overlap and switch behavior could not be visually or live verified here.
- [ ] Do not live-switch, upgrade, restart, or run model/media tests until Daniel confirms the active Malkah API task is finished.
- Keep the overall Broker goal active until live mode round-trip, visual acceptance, and the remaining Broker/media, gallery, and Hugging Face checks are proven.
### Signed production deployment follow-up - 2026-12-02

- [x] Rebuilt and deployed current native source as signed Maya Win-Manager v0.0.19 x64. Both Authenticode signatures verify under CN=Maya Win-Manager Local Publisher; no browser-runtime imports were found.
- [x] The build script created and hash-verified a rollback backup at C:\Users\Daniel\Documents\Maya-XS\_codex-backups\WinManager-build-20261202-223742-441-8b32c4. The installed executables were hash-verified after copy.
- [x] Read-only runtime checks after deployment show Maya PID 257828 and Broker PID 145040 unchanged, Broker ready, media lease false, Maya idle, and port 8082 still owned by Broker. No Maya/Broker lifecycle action was issued.
- [x] The active Broker reports v0.0.1 and omits supports_live_maya_only_switch, but its status confirms Maya and its model were running before handoff. Current Manager source therefore selects the older disable/restore path; this path has not been live-tested.
- [ ] The Manager window was not found in the process inventory and desktop control returned GetCursorPos: Access is denied. No live window restart or visual acceptance was performed in this checkpoint.
- [ ] Do not live-switch or restart Broker until Daniel confirms the active Malkah API task is finished. Then verify both directions, model/profile restoration, API ownership, and startup-mode persistence in the updated Manager.
## Offline Broker candidate and regression smokes - 2026-12-02

- [x] Built an isolated MayaBroker v0.0.1 candidate at Broker/build/candidate-20261202-204445-345-6c565d. The candidate is x64, passed PE checks, has no browser-runtime imports, and has SHA-256 2F1B4F106B57A19DDB8E6689CB8522FAAF61E187922A07D97CD74095CE259875. Production Broker was not replaced.
- [x] Eight Broker-only offline smokes passed: lifecycle/media-lease policy, loopback HTTP framing, streaming proxy/SSE, MCP cancellation with a synthetic key, HF account alias policy, HF asset policy, file-integrity hashes, and LFS OID parsing.
- [x] The UI midcheck smoke passed after correcting the test harness link library name to wbemuuid.lib. The earlier linker error was limited to that harness command; no application source change was needed.
- [x] Network tests used ephemeral loopback listeners and synthetic request data only. No Hugging Face account, credential, external Hub request, Maya API request, model, or media runtime was used by these smokes.
- [x] Read-only checks after the candidate build still show Maya PID 257828, Broker PID 145040, Broker state ready, no media lease, active/queued/writing all zero, and port 8082 owned by the existing Broker process.
- [ ] Keep the live switch, Maya update, model/media tests, private Hugging Face download, and Broker deployment gated until Daniel confirms the active Malkah API task is finished.
- Keep the overall Broker goal active until live runtime round-trip, actual media restoration, gallery/video handling, authenticated Hugging Face download, and visual Manager acceptance are proven.
## Daniel's reopened Settings scroll, dropdown, and runtime-switch report - 2026-12-02

### Acceptance added to the active Broker and Win-Manager goal

- [ ] Chat defaults, Connect your tools, About and updates, and every Settings child keep the header pinned and clip all scrolling content below it, matching Monitor in normal, restored, and maximized layouts.
- [ ] Settings remains a collapsed-by-default dropdown. Clicking Settings opens Savings, Chat defaults, Connect your tools, and Data; Broker and About and updates remain top-level, with About last.
- [ ] The live header switch performs Maya + Broker to Maya only and back, verifies idle counts and Broker media-lease state first, confirms the destination runtime and loaded model, and reports a useful failure reason.
- [ ] Visually verify the scroll and dropdown behavior in the actual Manager, then verify both live switch directions only after Daniel confirms Drakula's Malkah API task is finished.

### Current-source audit and limits

- [x] Source inspection confirms the Settings dropdown is collapsed by default and expands when navigating to Settings. Savings, Chat defaults, Connect your tools, and Data are the four child links; Broker and About and updates remain top-level, with About last.
- [x] Generic-page controls and painted cards use the pinned header viewport and scroll offset shared with Monitor. This is source inspection plus the existing offline UI-policy smoke, not proof of the current window's pixels.
- [x] The switch source checks idle metrics, Broker readiness and media lease, selects the compatible stop/restore operation, then verifies Maya or Broker before persisting the next-start mode. This is source inspection only; no live runtime transition was issued.
- [ ] Daniel reports the generic pages still cross the header and the live Maya-only switch appears ineffective. That report reopens these acceptance items despite earlier source/UI-smoke claims.
- [ ] Desktop inspection returned `GetCursorPos failed: Access is denied`; therefore the visible overlap, click target, and actual button state could not be inspected from this session.
- [ ] Keep live switching, Maya upgrades/restarts, media tests, and Broker lifecycle changes gated until Daniel confirms the active Malkah API task is finished.
- [ ] After that gate is released, capture the switch result and destination health/model state in both directions. If the operation fails, use the displayed worker/status evidence to fix the specific failing stage before claiming acceptance.
## Daniel's Chat, transition redraw, and Broker-aware update follow-up - 2026-12-02

### Acceptance added to the active goal

- [ ] Expanding or hiding one Thought section changes only that section; preserve the rest of the transcript and its scroll position.
- [ ] Give You, Maya, and Thought clearly distinct text/background colors. Match the transcript surface to the composer surface.
- [ ] During a Maya/Maya + Broker handoff, animate a rainbow edge on the switch control; stop the animation when the verified transition completes or fails.
- [ ] Runtime-switch completion updates the header smoothly without rebuilding the chat, menu, or current page.
- [ ] Scrolling Settings moves its content without hiding/showing or repainting the full sidebar menu.
- [ ] Maya updates work from either Maya-only or Maya + Broker mode. Preserve the active profile, loaded-model state, and selected runtime mode; after update, verify and restore the same mode.
- [ ] Keep live update and runtime-switch acceptance gated until Daniel confirms Drakula's Malkah API task is finished.

### Current evidence and remaining work

- [ ] User reports Thought toggles roll the transcript, runtime switching repaints the whole app, and Settings scrolling repaints the menu; visually verify and fix each from the live Manager.
- [ ] Inspect and remove unnecessary nav hide/show and whole-page layout from scroll and switch completion paths while keeping control geometry correct.
- [x] `src/worker.cpp` now routes `update-start` through `UpdateWithActiveBroker` when Broker owns Maya. It checks readiness, media lease, profile and loaded model; waits for idle; hands off to Maya-only; verifies the same model before updating; then restores and verifies Broker. Recovery errors report when restoration is incomplete.
- [x] The current-source native regression fixtures passed on 2026-12-04, including the Broker-aware update policy assertions in `src/native/settings_flow_tests.cpp`. Live engine handoff and update acceptance remain gated below.
## Daniel's Settings menu, Chat redraw, runtime update, and v0.0.4 release requirements - 2026-12-02

### Acceptance added to the active goal

- [ ] Keep Chat, Monitor, Models, Settings, and Broker visible as top-level navigation. Settings expands to Savings, Chat defaults, Connect your tools, and Data; About and updates remains top-level and last.
- [ ] Scrolling any Settings child or About and updates keeps the header pinned and the sidebar stable; no full menu hide/show or page repaint on each scroll.
- [ ] Expanding or hiding one Thought section edits that disclosure in place, preserving transcript contents, scroll position, selection, and links elsewhere in the chat.
- [ ] Give You, Maya, and Thought clearly distinct colors; make the transcript surface match the composer surface.
- [ ] Show an animated rainbow edge only while a Maya / Maya + Broker transition is pending; stop it on verified success or failure, then update only the header without rebuilding the current page.
- [ ] Make both runtime directions complete and verify the actual destination plus loaded-model state before saving the selected startup mode.
- [ ] Allow Maya source upgrades from Maya-only or Broker-active mode. Record the prior profile, runtime mode, and model-loaded state; perform guarded preflight and update; restore and verify the same mode and profile, with a specific recovery message if any stage fails.
- [ ] Add a release CHANGELOG.md and maintain it for every release. For v0.0.4, document all prior released changes using repository/project memory and verifiable Git history.
- [ ] Package v0.0.4 with source and required runtime assets, publish the verified release to GitHub and Gitea, update dev and main branches and release links, and create matching tags/packages only after acceptance checks pass.
- [x] Added the one-click Maya bootstrap flow with a location chooser defaulting to `C:\Program Files\Maya-XS`, dependency preflight, and a short-lived elevated helper that grants the current user access to the chosen Program Files folder. First-install runtime acceptance remains pending.
- [x] Added optional Comfy Desktop under Broker packages. The native Manager checks Windows/x64 and staging space, reports detected display adapters, verifies the official installer's Windows signature and publisher, then opens the vendor installer; Comfy Desktop chooses and provisions its GPU-ready environment. It is not bundled or started with Maya. Live install acceptance remains pending.

### Implementation and evidence gates

- [ ] The Settings submenu exists in source, but Daniel reports scroll redraw and overlap; verify/fix behavior from the actual Manager after a candidate can be inspected.
- [ ] Fix direct redraw causes in Chat disclosure toggles, sidebar visibility/layout, and lifecycle header refresh. Add offline regression checks for local-range updates, scroll stability, and transition animation state.
- [x] Broker-aware update orchestration and failure recovery are implemented and covered by offline policy assertions; live update remains gated by the active-work rule.
- [x] Rechecked official ComfyUI guidance on 2026-12-04: Comfy Desktop is recommended for regular Windows installs, and the desktop project is licensed AGPL-3.0-or-later or commercially. Win-Manager launches the official installer instead of redistributing the desktop app. [ComfyUI installation guidance](https://github.com/Comfy-Org/ComfyUI) · [Comfy Desktop license](https://github.com/Comfy-Org/Comfy-Desktop)
- [ ] Keep live switches, Maya updates/restarts, media tests, Broker deployment, and model downloads gated until Daniel confirms Drakula's active Malkah API task is finished.

## Daniel's Maya installer, changelog, and optional ComfyUI package follow-up - 2026-12-02

### Release history and implementation status

- [x] Created `CHANGELOG.md` from the signed v0.0.1, v0.0.2, and v0.0.3 Git tags and release commits. The v0.0.4 section remains marked unreleased until acceptance passes.
- [x] Verified the current Broker media path in source: it launches pinned `stable-diffusion.cpp` as `sd-server.exe`; ComfyUI is not a Broker prerequisite.
- [x] Read official ComfyUI install and license docs. ComfyUI recommends its Desktop app for regular users; a vendor-specific portable Windows package exists. The ComfyUI repository is GPL-3.0, so we should not bundle its code/binaries into Maya Win-Manager without satisfying the corresponding-source and notice obligations.
- [x] Added Comfy Desktop as a separate optional package entry, pinned to Comfy's official Windows installer URL. Preflight checks Windows 10+, x64, and staging space, reports display adapters, and the Manager verifies Windows trust plus the Drip Artificial Inc signer before opening the vendor setup. Comfy is not bundled and is not a native Broker dependency; its setup makes the hardware-specific build choice.
- [x] Added a fresh-install flow that fetches the latest official Project Maya release when no checkout exists, lets the user choose a folder (default `%ProgramFiles%\Maya-XS`), runs Maya's own preflight, provisions only that target's write access when needed, and continues through Maya's upstream setup. No existing Maya checkout or model is overwritten.
- [x] Updated `CHANGELOG.md` with v0.0.4 user-facing changes and usage notes, plus v0.0.1–v0.0.3 history reconstructed from the signed tags.
- [x] Built the v0.0.4 x64 Manager/Worker candidate and Broker candidate; both passed PE checks. Six offline policy/layout smoke checks passed for Comfy preflight, monitor geometry, Broker transition policy, HF account/asset policy, and UI policy.
- [ ] Replace the production Manager/Worker after gracefully closing the one Manager window, verify its signatures and visual state, inspect the release ZIP, then publish the same signed commit/tag and package to GitHub and Gitea `dev` and `main`/release pages.
- [ ] Live Maya/Broker switching, Maya updates while Broker is active, first-time Maya setup, and Comfy installation remain unverified. Keep these out of runtime tests while a Malkah API workload may be active.

## v0.0.4 release candidate checkpoint - 2026-12-03

- The native Manager and Worker build as x64 without browser-runtime imports. Current candidate source includes the Maya bootstrap, local release package validation, optional Comfy Desktop handoff, Chat media viewing, and the in-place thought-collapse fix.
- The release archive must include the signed Manager and Worker, docs, Manager source, Broker source, and Broker build scripts. The Broker executable is compiled on the user's PC when needed; generated Broker binaries, runtimes, model files, gallery artifacts, account settings, and Hugging Face credentials must not ship in the ZIP.
- Keep the v0.0.4 release unpublished until the signed binaries, policy/layout checks, archive contents, GPG commit/tag, GitHub/Gitea branches, and release assets agree.
- The broader Broker goal remains active after the release: do not claim live runtime handoff/update acceptance until a safe idle window is confirmed and the required behavior is exercised end to end.

### Official references

- ComfyUI install: https://github.com/Comfy-Org/ComfyUI/blob/master/docs/installation.md
- ComfyUI README: https://github.com/Comfy-Org/ComfyUI/blob/master/README.md
- ComfyUI license: https://github.com/Comfy-Org/ComfyUI/blob/master/LICENSE

## Release documentation and Chat disclosure correction - 2026-12-03

- [x] Added `REQUIREMENTS.md` for Manager, Maya, Broker, optional ComfyUI, install location, and package requirements; fixed the documented Broker script path.
- [x] Expanded the unreleased v0.0.4 `CHANGELOG.md` section and kept v0.0.1–v0.0.3 history tied to Git tags. Do not tag or publish v0.0.4 until remaining checks pass.
- [x] Fixed the thought disclosure replacement to measure Rich Edit's actual inserted ranges after newline normalization. Preserve scroll/selection and suppress redraw while changing one disclosure.
- [x] Built an isolated Win-Manager v0.0.19 x64 candidate; PE checks passed. Candidate hashes: MayaNative.exe `0587E4D08E9CF40C09A8B25059D6366782422950D7813944FD9EDD34CC226BC2`, MayaManagerWorker.exe `393B8582C1D0A761FF3292341B5774E9EB2FF6E8ADF48C3795BD9AEC971A1762`.
- [x] `Broker/tests/ui_midcheck_smoke.cpp` compiled and ran with the normal `/DNOMINMAX` build flag; result `ui-midcheck-smokes=passed`.
- [ ] Hide thoughts and scroll behavior still need live visual verification. MayaNative PID 178520, Maya PID 45568, and Broker PID 176168 were present and unchanged; do not restart the Manager, Maya, or Broker while the active Malkah workload remains gated.
- [x] Maya bootstrap, install-folder chooser, Program Files write policy, and optional Comfy Desktop package decision are implemented in source. First-install and Comfy installation remain live acceptance items, gated below.

## Broker-aware update implementation and offline verification - 2026-12-03

- [x] Worker source implements guarded Maya + Broker updates: preflight checks Broker readiness, no media lease, matching profile, loaded model and Maya idleness; it hands off to Maya-only, updates through the Manager path, then restores and verifies Broker readiness, profile and model. Failure handling attempts Broker recovery and reports when recovery fails.
- [x] Offline policy assertions cover the supported handoff/legacy-restore decision, preflight blockers and restored-state matching.
- [x] Ran all 10 Broker C++ offline smoke tests and five focused Manager native tests; all passed. Test outputs were isolated under the user Temp directory. No live Maya update, Broker switch, model, or media operation was executed.
- [ ] Live Broker-aware update and round-trip acceptance remain pending Daniel's confirmation that Drakula's active Malkah task is finished.

## Generated build layout and GitHub Actions - 2026-12-03

- [x] Moved 100 generated build, verification, Broker-output, and CUDA-cache directories (18,975 files; about 6.19 GiB) under the single ignored `builds/` root. File counts and total byte sizes matched after each move; an inventory is recorded in the ignored local migration JSON.
- [x] The root Manager build script now keeps compiler scratch in `builds/WinManager`; the Broker compiler, media-build cache, Manager lookup, MCP bridge, and live acceptance scripts use `builds/Broker`.
- [x] Added a GitHub Actions workflow for x64 Manager/Worker/Broker compilation, a portable ZIP, and a Program Files Inno Setup installer on pushes to `dev` and `main`. The Manager launch after install uses the original user's non-elevated credentials.
- [x] GitHub Actions run 3 (`47188186392`, commit `d9b5a9c9e71f0c77c9d0a0be510ec577774c9d6f`) succeeded: Manager/Worker and Broker compiled, all nine offline smoke checks passed, and the unsigned x64 ZIP/installer artifact uploaded as artifact `15767408264` (8.8 MB; expires 2027-01-02). No signing secrets were used.
- [ ] `main` remains at the last published release and contains no generated `builds/` content. The v0.0.4 tag/release is still pending final acceptance.

## Offline smoke runner and root artifact relocation - 2026-12-03

- [x] Added `Broker/tests/run-offline-smokes.ps1`; it compiles and runs nine offline Broker/UI checks with all compiler output inside `builds/Broker/tests/`. It clears `MAYA_XS_ROOT` for isolation and does not read Hugging Face credentials, contact Maya, or invoke media models.
- [x] Wired the same runner into the `dev` and `main` GitHub Actions job before packaging; generated `builds/ci/` files are not committed to source branches.
- [x] Ran all nine targets locally: HF account/asset policy, HF SHA-256/Git OID integrity, HTTP framing, MCP cancellation with a synthetic key, Broker lifecycle policy, streaming proxy, and Manager UI policy. All passed; the HTTP tests used ephemeral loopback listeners.
- [x] Moved 37 untracked compiler object files and build logs (50,909,524 bytes) from the repository root to `builds/root-generated-20261203T160213Z-8049c686/`. SHA-256 and length were checked after every move; the folder is ignored by Git and has a local migration manifest.
- [x] GitHub Actions run 3 and artifact upload completed successfully. The live Maya engine remains untouched; Maya/Broker switching, Maya updates, and model/media acceptance stay gated on Daniel's active-workload confirmation.

## Read-only Hugging Face account probe - 2026-12-03

- [x] The authorized token file authenticated against Hugging Face's identity API, and an authenticated first-page model catalog request returned one entry. The token and account name were not printed or stored by this probe.
- [ ] This confirms Hugging Face account/network access only. It does not verify Maya Win-Manager's Credential Manager-backed account flow, private repository access, download integrity, or a full asset download. No token was added to Credential Manager and no model or media file was downloaded.
## Native Hugging Face metadata browse checkpoint - 2026-12-03

- [x] The isolated native Broker candidate enumerated the existing `daniel-hf` Credential Manager alias and explicitly returned `tokens_returned:false`; no credential was created, replaced, or removed.
- [x] The candidate read that alias and listed the public repository `DanielMarius/Realistic_Vision_V6.0_NV_B1_verified_20260704.safetensors` at pinned commit `ba86d7821477686bebf470a0501a9e37e10ae397`; six file entries returned with `token_exposed:false`. No asset was downloaded or model/media runtime started.
- [ ] This verifies the native Credential Manager read and catalog request path, but the repository is public, so it does not prove Hugging Face accepted the token or that private repository access works. Full token validity, downloader/resume/integrity promotion, and private access remain unverified.

## Authenticated Hugging Face model repository picker — 2026-12-03

- [x] Added native Broker `--hf-repositories <account-alias>` support using Hugging Face's authenticated `/api/settings/repositories` endpoint. Pagination is limited to the HTTPS Hugging Face host and the expected repository-list route; only model repositories are returned, without token material.
- [x] Routed the operation through Maya Manager's hidden Worker and added a **My models** button. Selecting a listed repository and clicking **Browse repository files** loads its existing file tree; manual `owner/model` entry remains supported. Changing the selected account clears stale list results.
- [x] Increased the Worker output bound for repository catalog JSON to match the existing file-tree listing bound.
- [x] Built isolated x64 Broker and Manager/Worker candidates under `builds/validation/`. The Broker is 1,109,504 bytes and passed its x64/no-browser-runtime PE checks. Manager/Worker candidates passed their x64/no-browser-runtime checks and did not replace production files.
- [x] Ran all nine offline Broker/UI smoke targets after the final UI adjustment; all passed. A read-only native call through the stored `daniel-hf` alias returned 275 model repositories with `token_exposed:false`. A second candidate-only Worker-to-Broker call returned the same count and flag. No repository names or credentials were printed, and no files were downloaded.
- [ ] The account returned no private model repositories; private-repository file listing and any asset download/integrity promotion remain unverified. Visual acceptance of the Manager picker is also pending.
- [x] GitHub Actions run 3 and uploaded artifacts are verified. The workflow is present on `dev`, triggers on pushes to `dev` and `main`, and does not commit generated `builds/` files. Do not upgrade/restart Maya or run model/media tests until Daniel confirms Drakula's Malkah API task is finished.

Official Hugging Face reference for the authenticated endpoint and pagination: https://github.com/huggingface/huggingface_hub/blob/main/src/huggingface_hub/hf_api.py#L2948-L2983

## Comfy Desktop preflight policy checks — 2026-12-03

- [x] Added offline assertions for NVIDIA and AMD detection, CPU-only fallback, the x64 and Windows 10 gates, the 2 GiB installer-staging minimum, and the 4.85 GiB alternate-build-location warning.
- [x] Re-ran `Broker/tests/run-offline-smokes.ps1`; all nine targets passed, including the expanded Comfy preflight assertions.
- [ ] No Comfy installer download, installation, or runtime launch was performed. Live hardware setup remains with the signed official installer.
- [x] Ran `Broker/build-media.ps1 -PreflightOnly`: Git, CMake, CUDA 12.8, and Visual Studio x64 tools are present; 438 GiB is free on `C:`; configured target is CUDA SM 89. This check made no build or runtime changes.
- [ ] Native media-server compilation and generation remain gated; no Maya or media workload was touched.
- [x] Redirected media runtime output and lookups from ignored `Broker/bin/` to ignored `builds/Broker/bin/`; moved the existing inactive `sd-server.exe` and manifest there, with both SHA-256 values unchanged.
- [x] Built an isolated x64 Broker candidate after the path update; PE checks passed and the production Broker was not replaced.

## Authorization-header memory hygiene — 2026-12-03

- [x] Extended `SecretText` with capacity reservation and direct append operations, and wipe moved-from input buffers after construction.
- [x] HF catalog/download, MCP, Broker control, and Maya control authorization headers now avoid token-bearing concatenation temporaries and are cleared immediately after `WinHttpSendRequest` returns.
- [x] Built isolated candidate `builds/validation/post-send-wipe/candidate-20261203-185730-656-3e70b9/MayaBroker.exe`; x64/no-browser PE checks passed, size was 1,108,992 bytes, SHA-256 `54B45B319C9AAA6867BEE66042643CEB48BB8FDF01E3752CB96D253A3222F0B4`, and production binaries were not replaced.
- [x] Re-ran the offline Broker smoke runner after the final buffer-lifetime adjustment; all nine targets passed at `builds/Broker/tests/offline-smokes-20261203-185757-096-addfef`.
- [ ] This source-level hardening does not verify authenticated private repository download or live credential use. No Maya, HF transfer, model, or media runtime was started.

## Windows Actions failure and branch-promotion requirement — 2026-12-03

- [x] Investigated Windows Actions run 2 (`47187284184`, commit `58fb1b4`). The Manager/Worker compiler completed and PE checks passed; the PowerShell workflow then failed because it inspected a stale `$LASTEXITCODE` after `build.ps1` had already reported a successful candidate build. This was a workflow exit-handling bug, not a C++ compilation failure.
- [x] The existing `d9b5a9c` `dev` fix removed that stale check and relies on the build script's terminating errors and exit checks. GitHub Actions run 3 (`47188186392`) then passed Manager/Worker, Broker, all nine offline checks, packaging, and artifact upload (artifact `15767408264`).
- [x] Maya and Broker were not stopped, restarted, or modified during CI diagnosis.
- [ ] GitHub currently returns 404 for `.github/workflows/windows-x64.yml` on `main`; carry the workflow onto `main` during the planned promotion after `dev` acceptance. Keep generated `builds/ci/` outputs out of both source branches and do not promote unfinished `dev` work.

## Native Hugging Face safetensors download acceptance — 2026-12-03

- [x] Used an isolated x64 Broker candidate and the existing `daniel-hf` Credential Manager alias to download `hf-internal-testing/tiny-random-bert/model.safetensors` at pinned revision `f171d7baecaf37b5da5a3616d8833b9969753535`. The 520,212-byte file was written only under ignored `builds/validation/hf-download-acceptance-20261203T202718649Z/`; no Maya, Broker service, or model runtime was started.
- [x] Broker selected the Hub Git SHA-1 integrity metadata. An independent Git blob hash over the completed file matched `0473a084265e924a69db9c05daaea027c7129156`; the pinned revision and size are recorded in the download manifest, the manifest exists, and no partial file remains.
- [x] Repeating the same native download returned `already_present` after verifying the existing asset. The response did not contain a `token_exposed` field; the account-list and catalog responses reported `tokens_returned:false` / `token_exposed:false`.
- [x] Later range-resume acceptance is recorded below. This public transfer does not prove private/gated access; the account catalog currently contains no private model repositories.
- [ ] Private/gated repository access and live Manager download UI transfer remain unverified.

## Native Hugging Face partial-resume acceptance — 2026-12-03

- [x] Obtained the first 65,536 bytes of the same pinned safetensors fixture through an actual Hugging Face HTTP `206` range response and seeded the exact matching partial-state manifest in a separate ignored validation root.
- [x] The native Broker downloader resumed from the partial offset using the saved `daniel-hf` alias, completed the 520,212-byte file, promoted it with the pinned manifest, and left no `.partial` files. An independent Git blob SHA-1 matched the Hub digest.
- [x] Validation output is isolated under `builds/validation/hf-resume-acceptance-20261203T203406223Z/`; no Maya/Broker service or model runtime was started.
- [x] The native downloader refused a 4 KiB partial with metadata for a different repository and a full-size corrupt partial. In both cases it returned a clear error, preserved byte-for-byte partial and state files, and created no final asset or download manifest. Fixtures are isolated under ignored `builds/validation/hf-partial-*` roots.
- [x] These checks prove resume from a valid partial on a later invocation and fail-closed handling of stale metadata and corrupt complete partials. They do not prove recovery if the process or machine crashes during an active transfer.
- [ ] Private/gated repository access and live Manager UI transfer remain unverified.

## CI and authenticated Hub follow-up — 2026-12-03

- [x] Rechecked the failed Windows Actions run 2 logs and successful run 3 job steps. The `d9b5a9c` stale-`$LASTEXITCODE` fix is active on `dev`; the successful Windows run built Manager/Worker and Broker, passed all nine offline checks, packaged the ZIP/installer, and uploaded the artifact.
- [x] Used the saved `daniel-hf` Credential Manager alias to list model repositories. The Hub returned 275 repositories, all marked public, with `token_exposed: false`. No private/gated repository is available in this account listing; no further file was downloaded.
- [ ] Private/gated repository download remains unverified until an accessible private or gated repository is available. The live Manager download UI also remains unverified.
- [ ] Visual Manager acceptance remains blocked because Computer Use returned `GetCursorPos failed: Access is denied` on the initial activation and refreshed retry. No Manager was launched, and no Maya or Broker lifecycle action was taken.

## Current-tree Windows build verification — 2026-12-03

- [x] Built the current working tree into isolated x64 candidates under `builds/validation/ci-current-20261203-231438-302-b4e108/`. Manager/Worker passed x64 and no-browser-runtime PE checks; Broker passed the same checks. Their SHA-256 values are recorded in the local build output.
- [x] Ran the existing offline Broker smoke suite from the current source; all nine targets passed under `builds/validation/ci-current-20261203-231438-302-b4e108/tests/`.
- [x] Production executables and the running Maya/Broker lifecycle were untouched. No model or media runtime test was run.
- [ ] These isolated build/smoke results do not replace end-to-end live acceptance, visual Manager checks, private/gated HF access, or video acceptance.

## Win-Manager native regression coverage in Windows Actions — 2026-12-03

- [x] Added `src/native/run-regression-tests.ps1` to build and run the Manager settings-flow, chat stream/model-management/catalog/switch HTTP fixture, and monitor window-geometry regression checks. Build output is confined to `builds/`.
- [x] Wired the native regression runner into `.github/workflows/windows-x64.yml` after the Broker offline smoke step.
- [x] The Chat fixture opts out of reading the Windows Credential Manager override; production configuration keeps that read enabled by default. This prevents CI tests from touching a developer's saved API key.
- [x] Ran all three native regression fixtures successfully and rebuilt the Manager/Worker x64 candidate with no embedded browser runtime. Outputs are isolated under `builds/validation/manager-regressions-ci-test/` and `builds/validation/manager-regressions-current-build/`.
- [x] GitHub Actions run 5 (`47217989379`, job `144652460751`) exercised this regression step; all three native fixtures passed on the Windows x64 runner.
- [x] Maya and the active Maya/Broker lifecycle were left untouched; no model/media runtime test was run.

## Windows Actions timeout follow-up — 2026-12-04

- [x] GitHub Actions run 4 (`47209119359`, commit `433a095`) built Manager/Worker and Broker successfully, then ended as `cancelled` at 45 minutes while the existing Broker offline smoke step was still running. The new Manager regression step and packaging were skipped.
- [x] The workflow configured `timeout-minutes: 45`; the run ended 45 minutes after it started. This identifies the workflow timeout as the cause of the cancellation, not a reported compiler or test failure.
- [x] Raised the job timeout to 90 minutes to allow the sequential native builds and both offline test suites to finish on slower hosted runners.
- [x] Signed commit `9a2ce3549eda298b079e9f0676346eda59b1344d` raised the job limit to 90 minutes and was pushed to GitHub and Gitea `dev`.
- [x] GitHub Actions run 5 (`47217989379`, job `144652460751`) completed successfully on that commit. Manager/Worker and Broker builds passed, all nine Broker offline smokes passed, all three Win-Manager native regression fixtures passed, and the portable ZIP plus installer packaged and uploaded.
- [x] Uploaded artifact `15785460994` (`MayaWinManager-windows-x64-9a2ce3549eda298b079e9f0676346eda59b1344d`) is 8,805,216 bytes with SHA-256 `a23220c1d945a31cc4a5666d7a55efa3d5fa0b905f2f43ba14882be28042775b`; it expires 2027-01-02.
- [x] The Broker/UI and release-documentation changes were reviewed in signed commit `947949ae6f099a91fb8faa34b63b223ae56a2963`, pushed to GitHub and Gitea `dev`, and verified on both remotes.
- [x] GitHub Actions run 6 (`47229700746`, job `144693219016`) completed successfully on that commit. Manager/Worker and Broker builds passed, all nine offline Broker smokes passed, all three Win-Manager native regression fixtures passed, and the portable ZIP plus installer packaged and uploaded.
- [x] Run 6 artifact `15789693665` (`MayaWinManager-windows-x64-947949ae6f099a91fb8faa34b63b223ae56a2963`) is 8,825,204 bytes with SHA-256 `594d1cb0b03326a4112ad6ac3252c5e7c026da45d006ab8f2781385cc5484bf2`; it expires 2027-01-03.
- [ ] v0.0.4 promotion to `main` and release publication remain gated on the remaining live and user acceptance; keep `main` at its last accepted release until then.
- [ ] Include `.github/workflows/windows-x64.yml` in `main` during v0.0.4 promotion; current `origin/main` does not contain the workflow, so release pushes there would otherwise skip Windows Actions.
- [x] Maya and Broker were not touched. No model or media runtime test was run.

## Native Chat early-stop follow-up — 2026-12-04

- [x] Traced the Escape/Stop path and found that stopping before Maya sent a resumable job ID marked cancellation as already sent, preventing the stream callback from cancelling the job once its ID arrived.
- [x] The Stop path now leaves cancellation unsent until a real job ID exists, and the request worker exits before opening a stream if Stop arrived during local preparation.
- [x] Rebuilt the patched Manager/Worker as a non-production x64 candidate under `builds/validation/chat-stop-fix-20261204T0115Z/`; compilation and PE architecture/browser-runtime checks passed. Production files were not replaced.
- [x] Rebuilt and ran all three native regression fixtures against the current source under `builds/validation/chat-stop-regressions-20261204T0322Z/`; the `NativeChatCancelReady` assertions and Chat HTTP fixtures passed. The fixture used its own ephemeral loopback port and disabled Credential Manager reads.
- [x] GitHub Actions run 7 (`47243232075`, commit `b39b504`) passed the current-source Windows build, offline Broker smokes, native regression fixtures, and packaging.
- [ ] Live Maya API/media cancellation acceptance remains gated until Daniel confirms Drakula's active Malkah task is finished.

## Thought disclosure scroll-jump follow-up — 2026-12-04

- [x] Disable Rich Edit redraw before selecting the thought section for replacement, so its automatic caret scroll cannot visibly move the transcript before the saved scroll position is restored.
- [x] GitHub Actions run 9 (`47260603056`) built this source revision and passed all three native regression fixtures. Visual confirmation remains pending; the Manager was not restarted, and Maya stayed running to protect the active Malkah workload.
- [x] Fixed live thought-collapse range drift: streamed reasoning now advances both the Hide thoughts link and its enclosing section range, so collapsing replaces the complete current section.
- [x] The existing UI regression fixture asserts that streaming text shifts the section end and Hide thoughts link together. All nine offline Broker smoke targets passed after the change.
- [x] An isolated v0.0.4 Manager candidate compiled as x64 and passed the no-browser-runtime PE check. Production files were not replaced.
- [ ] Visual confirmation of Hide thoughts remains pending because the desktop snapshot is black; no Manager UI or Maya lifecycle action was performed.

## Windows Actions build investigation — 2026-12-04

- [x] Added Daniel's request to the active goal: investigate and fix the Windows x64 GitHub Actions build, then verify the hosted result.
- [x] GitHub Actions run 7 (`47243232075`, commit `b39b504`) completed successfully in about 63 minutes. Manager/Worker and Broker both built as x64 without browser-runtime imports; all nine offline Broker smokes and all three Win-Manager native regression fixtures passed; the unsigned portable ZIP and installer were packaged and uploaded.
- [x] Artifact `15801646291` (`MayaWinManager-windows-x64-b39b504cd413f29a99c70e0586893faa3c529fe3`) is 8,823,813 bytes with SHA-256 `134155bec45402cd5f03a50c979e187de41915eaff01f79b858cb93faef5298d`.
- [x] Runs 1 (`47183301243`) and 2 (`47187284184`) both compiled Manager/Worker and passed the PE checks, then failed because the workflow tested `$LASTEXITCODE` after invoking `build.ps1`. That variable was stale because the PowerShell build script had already handled its native child-process exit code and returned successfully.
- [x] Signed commit `d9b5a9c` fixed the false failure by removing those stale `$LASTEXITCODE` checks and setting `$ErrorActionPreference = 'Stop'` in the PowerShell build steps. Run 3 (`47188186392`) then passed; expanded runs 5, 6, and 7 also passed.
- [x] Run 4 was canceled at the earlier timeout ceiling. Signed commit `9a2ce35` raised the job limit from 45 to 90 minutes; run 7 completed the full native, Broker, regression, packaging, and upload workflow in about 63 minutes.
- [x] Run 8 (`47252294565`, commit `1722552`) completed successfully on 2026-12-04: Manager/Worker build, Broker build, all nine offline Broker smokes, all three native regression fixtures, packaging, and artifact upload passed. Artifact `15805054817` is 8,823,613 bytes.
- [x] Run 9 (`47260603056`) completed successfully for signed commit `b8d367692e121e57f44be97d27c233fccdf17562`: Manager/Worker and Broker builds, all nine offline Broker smokes, all three native regression fixtures, packaging, and artifact upload passed. Artifact `15809839297` (`MayaWinManager-windows-x64-b8d367692e121e57f44be97d27c233fccdf17562`) is 8,824,025 bytes. This also validates the thought-disclosure scroll fix on the hosted Windows x64 runner.
- [x] GitHub Actions run 10 (`47273151725`) completed successfully for current `dev` commit `acbcf855096abaef1c0782416aad45d3e0e0fc03`: Manager/Worker, Broker, all nine offline Broker smokes, all three native regression fixtures, portable ZIP/installer packaging, and artifact upload all passed. The Windows build failure is resolved on the active development branch.
- [x] The existing build scripts buffer command output until each native build/test process exits, which explains the quiet gaps in Actions logs. The run did make progress and ended successfully, so no extra heartbeat code was added.
- [x] Daniel's Windows Actions investigation request is addressed. Keep the original Broker goal active for its remaining UI, authenticated-download, live acceptance, and release gates.

## Authorized Hugging Face credential probe — 2026-12-04

- [x] Read the user-authorized token from `C:\Users\Daniel\Documents\HF.txt` inside a hidden PowerShell job and call the Hugging Face identity endpoint. The token was not printed, copied to Credential Manager, or added to source.
- [x] Hugging Face accepted the token. The authenticated owner catalog returned 275 entries, including 19 with safetensors metadata; the owner query returned no private or gated repositories.
- [ ] This does not verify Win-Manager's Credential Manager account flow or access to third-party private/gated repositories. No model files were transferred, and model/media testing remains gated until Daniel confirms the active Malkah API task is finished.

## Broker-only DeepSeek slot retention — 2026-12-04

- [x] Broker now adds `MAYA_DS4_SLOT_KEEP=1` to its generated private Maya profile, leaving the selected on-disk Maya profile unchanged. Broker mode reports that disk-slot retention is not an in-memory KV snapshot; direct API clients still own replay of their request history.
- [x] Added offline assertions that Broker profile preparation preserves the source and unrelated environment values, creates a private `env` object when absent, and rejects malformed `env` data.
- [x] Built an isolated native x64 Broker candidate and passed the PE architecture/browser-runtime checks. All nine existing offline Broker smoke targets passed under `builds/validation/slot-retention-smokes-20261204T051657Z/`.
- [ ] Maya was not restarted and no model/media request was run. End-to-end continuation through the active Malkah API workflow remains gated until Daniel confirms that work is finished.

## Authenticated HF token audience and Windows Actions checkpoint — 2026-12-04

- [x] Rechecked failed GitHub Actions run 2 (`47187284184`) from its job log: Manager/Worker compilation and x64/no-browser-runtime PE checks passed and produced the v0.0.4 candidate; only afterward the workflow wrapper evaluated stale `$LASTEXITCODE` and incorrectly threw `The Manager/Worker build failed.` The existing signed `d9b5a9c` fix removes that false failure.
- [x] Current `dev` commit `90f81fb1cdb6d29c7bb4f5c047dccd8483b35a1d` passed GitHub Actions run 11 (`47284920276`): Manager/Worker and Broker builds, all nine offline Broker smokes, all three native regressions, unsigned ZIP/installer packaging, and artifact upload. Artifact `15820691565` is 8,828,518 bytes, SHA-256 `95794c243e7e23647ff965c6071ff8bb4e9b2ad5ef1b16d10ac86ea803e1100c`; it expires 2027-01-03.
- [x] Made the Hugging Face download token-audience rule explicit: the downloader can attach an account token only to the exact case-insensitive ASCII host `huggingface.co`; CDN hosts, suffix lookalikes, alternate domains, and trailing-dot names are rejected. The redirect path now uses this shared policy helper.
- [x] Built an isolated native x64 Broker candidate under `builds/validation/hf-token-host-policy-20261204T080617558Z-cf2b497d/`; it passed the no-browser-runtime PE check. All nine offline Broker smoke targets passed under `builds/validation/hf-token-host-policy-smokes-20261204T080652257Z-e634dfa6/`.
- [ ] This policy change has not been tested against a private/gated repository or an actual download. No HF token was read or sent in this checkpoint; private access and download acceptance remain open.
- [ ] No Maya lifecycle or model/media test was run. Maya remained listening on `0.0.0.0:8082` (PID 151484); Broker deployment and live acceptance remain gated until Daniel confirms Drakula's active Malkah API task is finished.
## GitHub Actions run 12 verification - 2026-12-04

- [x] Signed `dev` commit `b2f546d383a3e01e8ddc169b84a4ea2c88b92f32` completed GitHub Actions run 12 (`47295503857`) successfully on Windows x64.
- [x] Manager/Worker and Broker compilation, all nine offline Broker smoke checks, all three Win-Manager native regression fixtures, portable ZIP and installer packaging, and artifact upload all passed.
- [x] GitHub artifact `15825966621` (`MayaWinManager-windows-x64-b2f546d383a3e01e8ddc169b84a4ea2c88b92f32`) is 8,829,508 bytes and expires 2027-01-03. GitHub reports the commit signature as verified and valid.
- [x] The Actions failure investigation is closed: earlier failures were the stale `$LASTEXITCODE` check after `build.ps1`; removing that check fixed the workflow. The 90-minute timeout also accommodates the roughly 63-minute full run.
- [ ] This does not validate the Hugging Face account flow against a private or gated repository, nor download a model/media asset. No Maya lifecycle or media runtime test was run; those remain gated until Daniel confirms the active Malkah API task is finished.
## Windows Actions recheck requested — 2026-12-04

- [x] Added Daniel's renewed Windows x64 Actions investigation to the active Broker goal. Read-only GitHub logs confirm runs 1 (`47183301243`) and 2 (`47187284184`) failed after successful Manager/Worker compilation because an obsolete wrapper checked stale `$LASTEXITCODE` after `build.ps1`.
- [x] The existing signed `dev` fix (`d9b5a9c`) removes that stale check and keeps PowerShell terminating errors as failures. Later Windows run 12 (`47295503857`) passed the full build, offline smokes, native regressions, packaging, and upload; no additional workflow source change is justified by those historical failures.
- [x] Run 13 (`47305377775`, docs-only commit `10b2cf7`) completed successfully: Manager/Worker and Broker builds, the hosted nine-target offline suite, native regression fixtures, packaging, and artifact upload all passed. Artifact `15830391804` is 8,829,308 bytes, SHA-256 `0551d148d69872bcde3eb33065932d3b7e0ac59c7ccd55b36db1049b4568da73`, and expires 2027-01-03.
- [x] Added a synthetic gallery artifact smoke covering image/video metadata, SHA-256, byte preservation, and gallery listing. The local offline runner now passes all 10 targets; its only media fixtures are synthetic and it does not call Maya or a media backend.
- [x] Run 14 validates the gallery smoke, Maya restoration guard, and fail-closed media-lease recovery changes on Windows; all 10 offline Broker smoke targets passed before release acceptance.
- [x] Fixed a media lifecycle restoration bug: cancellation before Maya unload no longer triggers a model load. After an unload attempt and media-server shutdown, Broker checks `/health` and reloads only when Maya confirms it is unloaded; unknown state fails closed.
- [x] Re-ran all 10 offline Broker smokes and built an isolated native x64 candidate after the restoration guard change. No Maya lifecycle, model, HF download, or media-backend test was run.
- [ ] Live unload/restore and artifact generation acceptance remains gated until Daniel confirms Drakula's active Malkah API task is finished.

## Media lease recovery failure gate - 2026-12-04

- [x] A media-server stop failure or unverified Maya restoration now raises a dedicated recovery error. Broker marks itself `failed` and retains the media lease so API writes remain gated even when Maya was already unloaded before the media request.
- [x] Offline policy checks verify a failed Broker rejects chat API writes with either lease flag state. All 10 Broker smoke targets passed under `builds/Broker/tests/offline-smokes-20261204-103154-179-cf295b`.
- [x] An isolated native x64 Broker candidate passed PE and browser-runtime checks: `builds/Broker/candidate-20261204-103225-420-a7b220/MayaBroker.exe`, SHA-256 `86984BE227C7210ED9D5AA79B09C7AC5DFF67932BAB942580E982B7CE8B852DB`. Production Broker was not replaced.
- [ ] No media-stop failure was injected into a live service, and no Maya/media runtime test was run. Live recovery acceptance remains gated until Daniel confirms Drakula's active Malkah API task is finished.

## Windows GitHub Actions failure follow-up - 2026-12-04

- [x] Added Daniel's Windows Actions investigation and repair request to the active Broker goal. The latest red runs are historical: runs 1 and 2 failed after `build.ps1` completed successfully because the workflow checked stale `$LASTEXITCODE`; signed commit `d9b5a9c` removed that false failure and run 3 passed. Runs 5 through 13 also passed; run 4 was canceled at 45 minutes and the workflow timeout was raised to 90 minutes.
- [x] Re-read run 2 logs: the Manager/Worker candidate build and x64/no-browser-runtime checks passed; only the wrapper's stale exit-code check threw `The Manager/Worker build failed.` No new workflow-source defect was found, so no workflow code change was warranted.
- [x] Run 14 (`47318315734`, job `144990970197`, commit `151a4cd1f1439eefaaae198548c6ac277e66acf6`) completed successfully. Artifact `15836839845` (`MayaWinManager-windows-x64-151a4cd1f1439eefaaae198548c6ac277e66acf6`) is 8,835,605 bytes, SHA-256 `b6470077c03c64160ff3eb6f097b9eec23bcaca7502b1deadb4fad22a193da36`, and expires 2027-01-03.
- [x] The hosted run compiled Manager/Worker and Broker, passed all 10 offline Broker smoke targets and all three native regression fixtures, packaged the unsigned ZIP and installer, and uploaded the artifact. The test image/model fixtures were synthetic; this was not live Maya or media acceptance.
- [x] No Maya/Broker process, engine, API, model, or media runtime was changed for this investigation.

## Hugging Face LFS size metadata hardening - 2026-12-04

- [x] Hugging Face catalog normalization now rejects malformed LFS `size` metadata instead of silently omitting it. Download preflight accepts only nonnegative integer values and compares LFS size with the file size.
- [x] Extended the existing HF integrity smoke for signed and unsigned sizes plus rejection of negative, fractional, and text values. The targeted offline smoke passed.
- [x] Built an isolated native x64 Broker candidate at `builds/validation/hf-lfs-size-metadata-20261204T1204Z/candidate-20261204-120404-534-c69613/MayaBroker.exe`; PE checks passed with no browser-runtime imports. SHA-256: `F109E5445D74E0D2826DF1DC9CD8B2C8A18F6BF204F66F7F535B100E98268CE0`.
- [x] GitHub Actions run 15 (`47331388846`) passed on commit `9f6015dbd8ae8fa8748a7d4edbb7aa3ef6f87890`. The LFS-size integrity smoke rejected malformed metadata; all 10 offline Broker smokes, three native regressions, x64 builds, packaging, and artifact upload passed.
- [x] Artifact `15842833811` is 8,836,194 bytes with SHA-256 `68f98a3efebc0c4141b0cea70b614d29e3551ebcb97c195664999528c60ed5f1`; it expires 2027-01-03.
- [ ] This does not verify authenticated private/gated repository access or any Maya/model/media runtime. No HF token was read and no file was downloaded in this verification. Those acceptance checks remain gated until Daniel confirms the active Malkah API task is finished.

## Hugging Face Credential Manager round-trip smoke - 2026-12-04

- [x] Added an opt-in Windows-native smoke for the real `HfAccountStore` save/list/read/delete path, using only a synthetic non-token string and a unique CI alias. Cleanup is scoped to the credential created by this smoke.
- [x] The hosted Windows workflow opts into this smoke. The normal local offline runner does not touch Daniel's Credential Manager unless explicitly passed `-CredentialStoreSmoke`.
- [x] The smoke compiles locally as x64. Its executable was not run on Daniel's Windows profile.
- [x] GitHub Actions run 16 (`47344497022`, commit `d7f642ccdd432cf1a073e5d1fd145dcf240a5d78`) passed on the hosted Windows runner, including the synthetic Credential Manager save/list/read/delete round-trip. All 11 Broker offline smoke targets, three Manager regression fixtures, native builds, packaging, and artifact upload passed. Artifact `15851841722` is 8,835,783 bytes, SHA-256 `e99bfc1a5c1e96c8ca96c745373d505fa7e60bc57659ea76959505ab31447f06`, and expires 2027-01-03.
- [ ] This does not verify private/gated repository access or download a model file. No real HF token was read and no Maya/Broker runtime was changed. Live download acceptance remains open.

## Hugging Face resumed byte-range validation - 2026-12-04

- [x] Replaced the prefix-only `Content-Range` check with strict parsing of byte start/end/total, rejecting overflow, wrong offsets, invalid ends, and mismatched file totals.
- [x] Added synthetic initial/resume coverage for valid and malformed ranges, including wildcard totals, end-of-file offsets, and decimal overflow.
- [x] The targeted `hf_integrity_smoke` compiled and passed. An isolated native x64 Broker candidate also passed PE/no-browser-runtime checks at `builds/validation/hf-content-range-broker-20261204T134808109Z-c432f6/candidate-20261204-134808-142-c89f3a/MayaBroker.exe` (SHA-256 `D217DAB66CC69844524BB13DA4C16176D7765D3253D8B8EFB9567C01C5324010`).
- [ ] No live Hugging Face download, Maya lifecycle, model, or media test was run; those acceptance checks remain gated until Daniel confirms Drakula's active Malkah API task is finished.

## Broker build output containment — 2026-12-04

- [x] Anchor relative `Broker/build.ps1 -OutputRoot` values to the Win-Manager repository instead of the caller's current directory.
- [x] Reject output paths outside `WinManager/builds/` before creating output folders, preventing accidental candidate builds elsewhere on disk.
- [x] Create and verify timestamped backups of the build script, changelog, and plan before editing.
- [x] A focused smoke confirmed relative output resolves under `WinManager/builds/` even when launched from another working directory, and an absolute outside path is refused before creating any folder.
- [x] The local default offline Broker suite passed all 10 targets using synthetic fixtures. The optional Credential Manager target was skipped locally; its synthetic round-trip remains covered by hosted CI.
- [x] Built an isolated x64 Broker candidate from an external working directory; it landed under `WinManager/builds/validation/`, passed the no-browser-runtime PE check, and did not replace production.
- [x] Signed commit `8944b23b821649e5446eefc7d3d540f947da2b3e` was verified with DanielMarius's GPG key and pushed to `dev` on GitHub and Gitea. `main` was not changed.
- [x] GitHub Actions run 17 (`47355881695`) compiled Manager/Worker and is still building the Broker from its prior commit (`c0fc176`); its remaining checks are pending.
- [x] GitHub Actions run 18 (`47360358661`, commit `8944b23`) completed successfully on Windows x64: Manager/Worker and Broker builds, all 11 offline Broker smokes, all 3 native regressions, packaging, and artifact upload passed. Artifact `15853869359` is 8,838,744 bytes, SHA-256 `43e550a04c54b1657aee8b9c8ceabb66d61ac6e645f7ff221c685cfb5e641a51`, and expires 2027-01-03.
- [x] A candidate executable from an earlier relative-path invocation remains outside the Maya repo. It was invoked only with `--version` and left untouched under the no-delete rule.

## Windows Actions recheck added to the active Broker goal — 2026-12-04

- [x] Added Daniel's renewed instruction to investigate and fix failed Windows GitHub Actions runs to the active goal. Daniel authorized use of the already-configured local GPG signing wrapper and passphrase handling; no signing secret is to enter repository files or logs.
- [x] Re-read failed runs 1 (`47183301243`) and 2 (`47187284184`): the Manager/Worker compilation and PE checks completed successfully, then an obsolete workflow wrapper treated a null `$LASTEXITCODE` as failure after `build.ps1` returned. A PowerShell reproduction confirms the old comparison evaluates as failure when that variable is null.
- [x] Verified the existing signed fix `d9b5a9c` removed those post-script checks while preserving terminating errors from the build scripts. GitHub runs 3–16 passed after the repair; no additional workflow source change is justified by the evidence so far.
- [x] At the latest check, run 17 (`47355881695`, commit `c0fc176`) had passed Manager/Worker and Broker builds and was running offline smokes. Run 18 (`47360358661`, commit `8944b23`) was still compiling Manager/Worker. Both were in progress, not failed.
- [x] Run 18 finished successfully with the full package uploaded; no Windows workflow source change was needed because the stale-exit-code fix is already in place.
- [x] Run 17 (`47355881695`, commit `c0fc176`) later completed successfully, including Broker smokes, Manager regressions, packaging, and artifact upload.
- [x] No Maya, Broker, model, media, or user-facing process was stopped or restarted for this Actions investigation.

## Manager chat cancellation and Windows Actions recheck — 2026-12-04

- [x] Added Daniel's renewed Windows Actions investigation/fix request to this active goal. The historical Windows failure is confirmed as the stale `$LASTEXITCODE` check after `build.ps1`; that workflow fix is already on `dev`, and no new failure has been found on the current commit.
- [x] Run 17 (`47355881695`, commit `c0fc176`) has now completed successfully, including native builds, all 11 offline Broker smokes, Manager regressions, packaging, and artifact upload.
- [x] Rechecked run 19 (`47364629969`, commit `405233f`): Manager/Worker build, Broker build, and all 11 Broker offline smokes passed; native regression fixtures were still running at this check. This run predates the Manager chat-cancellation changes below.
- [x] Found a Manager cancellation routing bug: profile selection remains enabled while a chat is active, but Escape used the newly selected `g_profile` rather than the profile captured by the active stream.
- [x] Found a cancellation failure mode: the Manager discarded the cancellation response and disconnected its resumable stream immediately. If Maya did not confirm the cancel, the server could keep running the request after the UI had closed its stream.
- [x] Updated only Win-Manager: preserve the active request's profile, arm stream-ID waiting with a cancellation recheck, close the stream only after Maya returns `cancelled: true`, and keep the response visible with a retry message when cancellation is rejected or fails.
- [x] The offline native regression fixtures passed (settings flow, chat stream, monitor geometry). A non-production x64 Manager candidate compiled and passed PE checks; production files and the Maya runtime were not touched.
- [x] GitHub Actions run 20 (`47374054898`, commit `195cdc3`) completed successfully on hosted Windows: Manager/Worker and Broker builds, all 11 offline Broker smokes, all three native regression fixtures, ZIP/installer packaging, and artifact upload passed. Artifact `15869195721` is 8,844,475 bytes, SHA-256 `0b02fbb838730b8cf71995f82234c8dd289d1b658d30ff6710b36a48c632d584`, and expires 2027-01-03.
- [x] Corrected the release workflow gap: `main` had no Windows workflow. The unified workflow now builds the v0.0.3 release layout using a sparse upstream Maya checkout, keeps main build outputs in runner temp/ignored scratch, and keeps dev candidates under `builds/ci`. Inno Setup source lists include changelog/requirements only when present.
- [x] Dev run 23 passed the unified workflow. The Windows workflow and installer source were added to `main` in signed commit `ea5f33f`; the v0.0.3 main build and installer were verified by run 24. No generated build output was committed to `main`.
- [ ] Manager Chat Escape still needs live UI acceptance after Daniel confirms Drakula's Malkah API task is finished; do not run a live Maya/model/media test before that confirmation.

## Windows regression output path fix — 2026-12-04

- [x] Run 21 (`47388367934`, commit `f1b7a21`) passed Manager/Worker and Broker builds plus all 11 offline Broker smoke targets; the native regression step failed before compilation because its relative output path resolved under the Actions workspace root instead of the Win-Manager repository. Packaging and artifact upload were skipped.
- [x] Fixed `src/native/run-regression-tests.ps1` to resolve relative output paths from its repository root while preserving support for absolute paths and the existing `builds/` containment guard.
- [x] Signed commit `8bee21b` pushed the regression output-path fix to `dev` on GitHub and Gitea. Run 23 passed all three native regression fixtures, packaging, and artifact upload.
- [x] After dev passed, only the Windows workflow and installer source were published to `main`; run 24 verified the v0.0.3 release build and installer. Generated `builds/` output was not committed to `main`.
- [x] Maya, Broker, model/API service, and user-facing app processes were not changed during this CI investigation.
- [ ] Live Maya/Broker, model, media, and Manager UI acceptance remains gated until Daniel confirms Drakula's active Malkah API task is finished.

## Windows release packaging path fix — 2026-12-04

- [x] Run 22 (`47397634014`, commit `8bee21b`) passed Manager/Worker and Broker builds, all 11 offline Broker smokes, and all three native regression fixtures. The regression output path fix passed its containment check and completed successfully.
- [x] Packaging then failed because `build.ps1 -BuildRoot builds\ci\manager` resolved the relative path from the Actions workspace instead of the repository. The candidate was written under the workspace root, while the packager correctly searched within the repository's `builds/ci/manager`.
- [x] Fixed `build.ps1` to resolve relative build roots from its own repository root, while preserving absolute-path handling.
- [x] Signed commit `3faa96b` pushed the relative build-root fix to `dev` on GitHub and Gitea. Dev run 23 passed the hosted package and artifact upload. Signed commit `ea5f33f` then added the workflow and installer to `main` on both remotes without committing generated build output.
- [x] Maya, Broker, model/API service, and user-facing app processes were not changed during the CI investigation.
- [ ] Live Maya/Broker, model, media, and Manager UI acceptance remains gated until Daniel confirms Drakula's active Malkah API task is finished.

## Main-branch Windows Actions verification - 2026-12-04

- [x] GitHub and Gitea `main` both point to signed commit `ea5f33f57c5034f8ba45390a6b3ec4497ac46de8`; GitHub reports the signature valid.
- [x] Run 24 (`47421386071`) first ended as cancelled during Broker compilation. The log had no compiler diagnostic and recorded only `The operation was canceled`; this session did not issue a cancellation.
- [x] Reran that cancelled job once. The retry completed successfully: Manager/Worker build, Broker build, portable ZIP and installer packaging, and artifact upload all passed.
- [x] Main-branch smoke and regression steps were skipped because the legacy v0.0.3 `main` tree does not contain those test scripts. Dev run 23 exercised all 11 Broker offline smokes and all 3 native regression fixtures successfully.
- [x] Run 24 artifact `15893053139` (`MayaWinManager-windows-x64-ea5f33f57c5034f8ba45390a6b3ec4497ac46de8`) is 8,269,831 bytes, SHA-256 `6f947a7d365c9d7a1118e39633c6f17e8491bfaf40464bc68fc5626bc72bd1eb`, and expires 2027-01-03.
- [x] The main commit contains no `builds/` output. Maya and the active API workload were left untouched; live Maya/Broker/model/media/UI acceptance remains gated until Daniel confirms Drakula's Malkah task is finished.

## Windows Actions recheck and explicit video encoder configuration — 2026-12-05

- [x] Added the renewed Windows Actions investigation to the active Broker goal. The historical failures are already fixed: stale `$LASTEXITCODE` checks after PowerShell build scripts were removed, and relative native-test/package output paths now resolve from the repository root.
- [x] Verified GitHub run 23 (`47409344378`) passed all dev build, Broker smoke, Manager regression, packaging, and artifact steps. Main run 24 (`47421386071`) also passed its release build, packaging, and artifact upload on retry; its Broker smoke and regression steps are absent from legacy `main` and were covered by dev run 23.
- [x] No new Windows workflow failure is present on the current `dev` checkout; the current documentation-only tip skips Actions. No further Windows workflow edit was needed.
- [x] Checked the pinned stable-diffusion.cpp API contract: this Broker requests `output_format=webm`; upstream requires WebM encoder support and returns HTTP 400 without it. The media build already initializes upstream submodules, but had relied on their CMake defaults.
- [x] Made `SD_WEBP=ON` and `SD_WEBM=ON` explicit in the native media build configuration, so CMake fails clearly if the encoder submodules are unavailable rather than silently building a server that cannot serve the Broker's requested video format.
- [ ] Did not run the heavy CUDA media build or any model/media generation test. Live Maya/Broker and UI acceptance remains gated until Daniel confirms Drakula's active Malkah API task is finished.

## v0.0.5 Windows install and host-readiness scope — 2026-12-05

### Release sequence

- [x] v0.0.4 source promotion is complete: signed `dev` commit `0df9d9e` and signed `main` merge `a295eda` are on GitHub and Gitea; Windows Actions runs 31 and 32 passed; `main` has no tracked `builds/` directory.
- [ ] Publish the v0.0.4 GitHub release page and assets. The previous release-write attempt was automatically rejected; do not bypass that review. The CI artifacts are available separately.
- [x] The Windows workflow filters by relevant source, build, installer, version, license, and workflow paths, so docs-only commits do not consume Actions minutes.
- [ ] Keep all v0.0.5 implementation on `dev`; do not change the Maya engine/runtime during this work.

### v0.0.5 progress

- [x] Fresh-install preflight reports Windows release/build, CPU model and logical processor count, RAM, free install-volume space, and DXGI GPU memory capacities. The isolated Worker fixture verifies these fields and the capacity limits; CUDA/model compatibility still comes from Maya's own `--check`.
- [ ] Installer is being updated to make the destination represent the Maya root, keep `MayaWinManager` as the child directory, default to `{autopf}\Maya`, and retain the prior root across upgrades. Hosted installer compilation and layout verification are pending.

### Install layout and Maya selection

- [ ] Replace the checkout-specific default with a user-selectable Maya root. Default the Windows installer to `C:\Program Files\Maya` and place the Manager at `<MayaRoot>\MayaWinManager`; preserve an explicitly chosen install directory.
- [ ] Let Win-Manager install Project Maya from its official repository into the chosen root and present the upstream-supported Maya distribution/model choices available at install time (for example Maya-S, Maya-S24, Maya-L only when the current upstream catalog actually provides them).
- [ ] Keep Manager UI non-elevated. Design installation writes for protected roots explicitly: provision only necessary writable runtime/data subdirectories, explain privilege boundaries, and do not silently grant broad write access to the whole Program Files tree.
- [ ] Keep Maya source, private Python environment, models, build scratch, Broker/media runtimes, caches, downloaded installers, and generated artifacts under the selected Maya root where supported. Identify OS-wide prerequisites that vendor installers require outside that root rather than pretending they can be relocated safely.

### Hardware and dependency readiness

- [ ] Add read-only host inventory and an advisory compatibility report covering Windows architecture/version, CPU, physical RAM, GPU(s), VRAM, driver, CUDA toolkit/compiler availability, free disk space, and selected Maya/model/quant requirements.
- [ ] Reuse Project Maya's own `START-MAYA.bat --check` and release/model metadata where possible; distinguish engine distribution from model and quant selection, and label recommendations as estimates rather than guarantees.
- [ ] Before installation, show the selected target, download/build footprint, available disk, external prerequisites, and required user actions. Fail before writes when hardware, space, network, or toolchain checks fail.
- [ ] Provide guided install/check flows for Python and Maya's private `.venv`, compatible CUDA/toolchain, and optional Broker/media dependencies. Keep Python environments and media/model packages under the chosen root where supported. Treat NVIDIA drivers, Visual Studio Build Tools, and other system components as OS-level prerequisites with vendor-managed paths and a separate explicit confirmation step.
- [ ] Keep ComfyUI/Comfy Desktop and other media packages optional. The current Broker backend uses native stable-diffusion.cpp; do not make an unrelated media UI a mandatory Maya dependency.

### Upstream compatibility and signing

- [ ] Keep the Manager's Maya-specific integration behind a small upstream adapter and derive supported releases/catalog entries from current upstream metadata; document any compatibility mapping and avoid hard-coding stale model names.
- [ ] Before each upstream update, compare installer/check/catalog contracts and run offline compatibility checks; keep changes isolated from upstream Maya source.
- [ ] SignPath Foundation assessment: this repository is MIT-licensed and public, satisfying the license gate. Before applying, verify the remaining published-project, active-maintenance, privacy/code-signing-policy, role separation/MFA, reproducible-build, and manual-approval requirements. Do not claim SignPath acceptance or signing until approved and working; do not submit an application in this task.

### Acceptance for v0.0.5

- [ ] Clean x64 installer defaults to `C:\Program Files\Maya`, allows a custom destination, and lays out Manager at `MayaWinManager` beneath that root.
- [ ] Installer/setup preflight is read-only until the user confirms; reports exact blockers and estimated disk needs; supports install/update while Maya is either running or stopped without losing the prior run state.
- [ ] Maya release/distribution selection and model/quant recommendation come from current upstream metadata plus measured host inventory; unsupported choices are clearly disabled with a reason.
- [ ] Python/CUDA/compiler/media dependency actions are scoped, resumable, integrity-checked, and keep app-owned payloads inside the selected Maya root; system-wide changes are explicit and use vendor installers.
- [ ] Offline tests cover path selection, path spaces, permissions, low-disk and missing-toolchain preflight, catalog refresh/failure, and install rollback. Hosted Windows x64 CI builds the installer and artifacts.
- [ ] SignPath readiness checklist is complete before any public signing claim or application.

### Known constraints to resolve during implementation

- Program Files is protected. A non-elevated Manager cannot freely create/update its own engine files there; the installer must provision narrowly scoped write permissions or route only install/update operations through a verified elevated helper while keeping the Manager UI non-elevated.
- NVIDIA driver and some compiler/toolkit installations are machine-wide/vendor-managed. Payload/cache placement can stay under Maya root, but a universal promise that every dependency's actual installation stays there is not technically reliable.

### Program Files ACL audit - 2026-12-05

- [x] Read-only review found `MayaBootstrapProvisionRoot` grants the current user `FILE_ALL_ACCESS` with object and container inheritance on the entire Maya root before copying upstream Maya and the Manager package. This violates the least-privilege acceptance requirement and makes the nested Manager/Worker payload user-writable too; treat the current ACL behavior as unfinished.
- [x] Upstream startup/write paths were checked against Project Maya's [`START-MAYA.bat`](https://github.com/mw00/project-maya/blob/main/START-MAYA.bat), [`maya.py`](https://github.com/mw00/project-maya/blob/main/maya.py), and [`setup.py`](https://github.com/mw00/project-maya/blob/main/setup.py): `.venv`, `build`, `build-vision`, `third_party`, `models` (Win-Manager passes `<MayaRoot>\models`), root-level model configs and `run-maya-*` launchers, and setup/build logs are mutable. Strata's separate settings file lives under `%APPDATA%\Strata\settings.json`.
- [x] Fresh Program Files installs now place the mutable Maya checkout, `.venv`, profiles, model files, builds, and runtime data under `MayaWinManager\UserData\MayaEngine`; Maya source updates and profile writes stay within that writable engine tree. Custom writable installs retain their selected root.
- [x] The one-time elevated Worker helper validates the installed Manager folder and rejects reparse-point paths. It grants the original requesting user's read/write/execute/delete rights only on `MayaWinManager\UserData`; it does not grant `FILE_ALL_ACCESS` to the Maya root or make Manager/Worker binaries user-writable. Both Program Files locations are recognized.
- [x] Offline path/permission assertions cover the managed engine layout, Program Files roots, and an ACL mask that excludes `FILE_ALL_ACCESS` and `WRITE_DAC`. The v0.0.5 Manager/Worker and Broker candidates build as x64; all three Manager regression fixtures and all 11 offline Broker smoke targets pass.
- [ ] A live Program Files install and Maya setup/update remain unverified. No Maya engine, Broker service, model, or media backend was started for this check; live tests remain gated on Daniel's confirmation that Drakula's Malkah API task is finished.
- No ACL, install, Maya launch, or Broker/model test was changed or run during this audit.
- Maya upstream release names, model catalog and supported quant metadata must be rechecked when implementing; examples in the request are not assumed to be current offerings.

### v0.0.4 and Actions status - 2026-12-05

- [x] The signed v0.0.4 tag is present on `main`; its workflow path-filters code/build/installer/version/license changes, so documentation-only commits do not start a build.
- [ ] The v0.0.4 workflow on `main` still packages ZIP/installer artifacts on each matching push. The tag/manual-only packaging gate is currently only in the uncommitted `dev` worktree; promote it after the v0.0.5 development branch is ready for release.
- [ ] GitHub has no published Release for tag `v0.0.4` (the read-only release lookup returned 404). The previous automatic review rejected release-asset publication; that write was not retried through another route. CI artifacts remain separate from a public Release.

### SignPath free OSS readiness findings — research only

- [x] The repository uses MIT (OSI-approved), is public, documents its functionality, and already has a v0.0.3 release. Those project-level gates are met; v0.0.4 still needs its own release publication after Windows CI passes.
- [x] Current release artifacts are our Manager, Worker, Broker, installer, documentation, and source. Maya is built locally from upstream source; Comfy Desktop is offered as a separately downloaded vendor installer, not bundled. The packaged source lists nlohmann/json under MIT and uses Windows system libraries.
- [ ] The existing README `Code signing policy` describes the local self-signed certificate, not a SignPath Foundation policy. After acceptance, add SignPath's required wording, named team roles, and a privacy policy/statement to the project home and release pages; do not claim the Foundation certificate before approval.
- [ ] Confirm MFA for GitHub and SignPath, define author/reviewer/approver responsibilities (including who manually approves each release), and confirm whether a one-maintainer project satisfies SignPath's role-separation expectations.
- [ ] Tighten GitHub Actions for source-to-binary origin verification: pin third-party Actions by immutable commit, pin installer/toolchain inputs where possible, avoid unverified caches, and keep every build/release script reviewable in GitHub. Hosted GitHub runners and artifact upload are already in use.
- [ ] Confirm how SignPath treats the statically linked MSVC runtime and document the prior Defender ML false positive before applying. Signing may improve publisher identity but cannot be promised to silence SmartScreen or Defender.
- [x] No SignPath application or signing request has been submitted. Acceptance remains SignPath Foundation's decision; the Foundation certificate would name SignPath Foundation as publisher, not DanielMarius.

### Authenticated Hugging Face account read check - 2026-12-05

- [x] Built an isolated x64 Broker candidate from the current `dev` worktree at `builds/validation/auth-repo-read-latest-20261205/candidate-20261205-085623-680-f18d1e/MayaBroker.exe` (SHA-256 `9F955F8F05C6ED4E70EF5E2FD38EA5F5BBF460972EA72F94907158511C93E52A`); architecture/browser-runtime checks passed. Its authenticated Hugging Face repository-list request succeeded with exit code 0 and `token_exposed: false`. Repository names and token contents were not printed or persisted.
- [x] Using the same current-source candidate and saved HF credential, downloaded a 111-byte tokenizer JSON from a public test repository into an isolated `builds/validation/.../WinManager/Broker/assets` sandbox. The Broker pinned the commit and verified the content with Git SHA-1; no token or repository/path name was printed. The artifact remains in the isolated build sandbox.
- [ ] Private/gated repository access remains unverified; no model weights were loaded and no Maya engine, model inference, or media generation was started.

### Hugging Face visibility follow-up — 2026-12-05

- [x] Rechecked the saved `daniel-hf` account using the isolated current-source Broker candidate. The authenticated listing returned 275 repositories, each with a visibility field; all 275 were marked public. The command emitted only aggregate counts, did not print or persist repository names or token values, and returned `token_exposed: false`.
- [ ] This account listing provides no private repository to use for a private-transfer check. Repository visibility does not establish whether a public repository is gated or whether the account has accepted its terms, so gated-repository access remains unverified. No model/media weights were downloaded or loaded.

### Manager Chat Escape priority fix — 2026-12-05

- [x] Escape now stops an active chat before clearing a stale, unfocused sidebar search query. A focused search still clears first, and edit cancellation keeps its existing priority.
- [x] All three native offline regression fixtures passed after the change; no Maya or Broker process was started or stopped.
- [x] An isolated x64 v0.0.5 Manager/Worker candidate built at `builds/validation/winmanager-chat-escape/.build-20261205-114935-783-7901dd`; PE/browser-import checks and version resources passed. Both binaries are unsigned and were not launched or installed. SHA-256: `MayaNative.exe` `6C71D111C14297F96B3C96C34658F8EBFBC65D15797A9F336380E3C71BD5811F`; `MayaManagerWorker.exe` `6991D45D8DAA616809A5C9DDAFBB512DA4060960CE872A38FDD5496025974C3B`.
- [ ] Live Manager Escape-to-media cancellation remains unverified and is gated until Daniel confirms the active Drakula/Malkah workload is finished.

### v0.0.5 update routing and workflow triggers — 2026-12-05

- [x] GitHub Actions already uses `push.paths` for source, build scripts, installer, release version, license, and workflow changes; documentation-only edits do not start a build. No Actions run was started for this continuation.
- [x] Maya source archive installs now have a Manager update route when the upstream API reports that the install is not a Git checkout. Preflight checks both source archives against the installed and GitHub release versions, checks update path conflicts, and reports the staged file count.
- [x] Archive updates back up each replaced/removed source file byte-for-byte, use atomic file replacement, preserve profiles/models/build/runtime data and locally edited source, and refuse collisions. Maya's prior stopped state remains stopped; an online update follows the existing stop, update, restart, and health-check route.
- [x] Offline regression coverage checks archive staging lookup, changed/added/obsolete source files, exact backups, profile/model/custom-file preservation, conflict rejection, and stopped-state status text. All three native regression fixtures pass; an x64 v0.0.5 candidate build passed PE and browser-runtime checks.
- [ ] Live Maya/API/Broker update verification remains gated until Daniel confirms the active Drakula/Malkah work is finished. No Maya service, model, or Broker was started, stopped, or updated.
- [x] Maya source archives now stage under the Manager writable data root's `builds\install-staging` directory; byte-for-byte update backups use a sibling `builds\update-backups` directory. Program Files installs keep both under `MayaWinManager\UserData`; developer installs keep them under the repo's ignored `builds` directory. Existing `%LOCALAPPDATA%` staging data is not moved or deleted.

### Program Files Broker gallery path alignment - 2026-12-05

- [x] Native Manager Chat artifact links and gallery preview/open/attach now resolve through the same Broker writable-data-root helper. Program Files installs use `MayaWinManager\UserData`; developer/custom writable installs keep the existing layout.
- [x] Extended the offline path smoke to verify Program Files and developer gallery paths and reject traversal, nested, and drive-qualified filenames.
- [x] Rebuilt the v0.0.5 x64 Manager/Worker and native Broker candidates; PE checks passed for x64 and no browser-runtime imports. Broker candidate SHA-256: `45030E8DCB02D5DF9AAAEF50FD4196028E46FC9691E5C8C2469F1FCAD1268A36`. All 11 Broker offline smoke targets and all 3 native Manager regression fixtures passed.
- [ ] This validates the path policy and compiled callers only. No Program Files install, Maya/Broker lifecycle, model load, or media generation was exercised; live acceptance remains gated on Daniel confirming Drakula's active Malkah API task is finished.

### Broker gallery parent reparse protection - 2026-12-05

- [x] Media artifact save and listing now inspect the Maya data root, `Broker`, and `gallery` directories in order, and reject reparse points or non-directory path components. Gallery directories are created one component at a time.
- [x] The offline gallery fixture creates a directory junction in `Broker` and verifies both save and list fail closed before following it. The x64 Broker candidate passed PE/browser-runtime checks; all 11 offline Broker smoke targets passed.
- [ ] This is offline path-policy validation only. No live Maya API, media generation, Manager GUI, or model workload was exercised; those checks remain gated on Daniel confirming the active Drakula/Malkah task is finished.

### Broker runtime data path reparse protection - 2026-12-05

- [x] Added one checked directory helper for fixed Broker data paths. It verifies the configured data root and each child is an ordinary directory, creates one child at a time, and rejects reparse points, missing parents, files, and traversal components.
- [x] Runtime profile/MCP configuration, runtime-profile backups, Broker assets/gallery, logs, and media startup now use the checked path helper. HF downloads keep their existing per-component checks; gallery files retain their separate save/list guards.
- [x] Extended the offline junction fixture to verify Broker refuses a junction parent and can create a valid nested directory. All 11 Broker offline smoke targets passed with synthetic fixtures; the native x64 Broker candidate build passed PE checks and contains no browser runtime imports.
- [ ] Offline validation only. The Broker was not launched against Maya, and no model/media workload ran; live acceptance remains gated on Daniel confirming the active Drakula/Malkah task is finished.

### Maya MCP image handoff boundary - 2026-12-05

- [x] Reviewed the local Project Maya MCP path: `run_with_mcp` adds tool output back as a plain-text `role=tool` message, and the MCP adapter renders image/audio blocks as text placeholders. Broker cannot make the active MCP continuation inspect generated image pixels through the current upstream contract.
- [x] The supported user path remains gallery preview or attach-to-Chat; a later vision-enabled Chat request can receive the artifact through the normal image input path. No Project Maya source was modified.
- [ ] Do not claim automatic agent-side vision from Broker media results until Maya exposes an image-aware MCP result path or equivalent upstream handoff. Live vision verification remains gated on Daniel confirming the active Drakula/Malkah task is finished.

### CUDA media architecture detection - 2026-12-05

- [x] The optional media builder now reads NVIDIA compute capabilities, validates every reported SM against the selected `nvcc --list-gpu-arch` list, and passes the supported architecture set to CMake. Build directories and reusable manifests include the Toolkit version and SM set.
- [x] `Broker/build-media.ps1 -PreflightOnly` passed on this host: CUDA Toolkit 12.8, NVIDIA SM 89, Visual Studio x64 tools, and 442 GiB free on `C:`. The parser self-check passed. Preflight made no build or runtime changes.
- [ ] Actual native media-server compilation and media generation remain gated on Daniel confirming Drakula's active Malkah API task is finished; no model, server, or Maya workload was started here.

### Broker data-root ancestor reparse protection — 2026-12-05

- [x] Added `BrokerRequireSafeDirectoryChain` to validate every existing path component from the volume/share root through the configured data root. Runtime directories, Hugging Face download roots, and gallery reads/writes use the same guard.
- [x] The offline fixtures use a parent junction whose child data-root path is an ordinary directory. They verify runtime directory creation is rejected and gallery save/list refuse access without writing to the junction target. All 11 offline Broker smoke targets passed.
- [x] The full native x64 Broker candidate compiled and passed PE/browser-runtime checks at `builds/validation/broker-allpath-reparse-build-20261205/candidate-20261205-164242-456-7484f2/MayaBroker.exe`; SHA-256 `F9879BD80FDBE579CAA26EF9C3E637A913FE82512860BBE3C1402C0387ED76AA`.
- [ ] This remains offline path-policy validation. No live Maya API, Broker handoff, model load, or media generation was exercised; live acceptance remains gated on Daniel confirming Drakula's active Malkah task is finished.

### Gallery artifact read-path reparse protection — 2026-12-05

- [x] Added `BrokerExistingGalleryFile` to resolve a single gallery filename only after validating the full parent directory chain and confirming the target is an existing ordinary file.
- [x] Native Chat previews and gallery selection, Broker gallery listing, and MCP image attachment now use the validated resolver. Gallery listing skips reparse-point metadata and media files.
- [x] The offline path fixture accepts a normal file and rejects files reached through child and ancestor junctions. All 11 Broker offline smoke targets passed.
- [x] An x64 Broker candidate passed PE/browser-runtime checks at `builds/validation/broker-gallery-read-build-20261205/candidate-20261205-165104-990-e38667/MayaBroker.exe`; SHA-256 `7AF8FA1C21AFBF00C1E8389112C6C4B68DFAE489804A539E4825EC2551BBB780`.
- [x] An x64 Maya Win-Manager/Worker candidate passed PE/browser-runtime checks at `builds/validation/winmanager-gallery-read-20261205/.build-20261205-185137-178-4ff04c`; all three native Manager regression fixtures passed.
- [ ] Live Chat/gallery UI and MCP image delivery remain unverified. No Maya engine, Broker service, model, or media workload was started; live acceptance remains gated on Daniel confirming Drakula's active Malkah task is finished.

### Media-server stop failure recovery - 2026-12-05

- [x] Static review found that a failed media-server termination left Broker in `failed` with the API gated, but the request-local process handle was discarded and the Manager's stop action was disabled for the media lease.
- [x] The Broker service now owns the media process handle across requests. A recover-and-stop retry terminates that same Broker-owned process, verifies Maya is idle, restores its previous loaded/unloaded state, and only then releases the API and restores Maya-only operation.
- [x] Offline smoke assertions cover rejecting stop during an active media lease, permitting retry only for a recoverable media failure with private Maya still owned, and allowing the failed-to-ready transition only for the verified recovery path.
- [x] Built an isolated x64 Broker candidate at `builds/Broker/candidate-20261206-134422-594-2903d4/MayaBroker.exe`; PE checks passed and no production Broker binary was replaced. SHA-256: `84737C6BCFC171CDBB8FA808E34824E9382EBEF1B7035EF49834D42408AC479C`.
- [x] Ran `Broker/tests/run-offline-smokes.ps1`; all 11 offline targets passed, including `policy_smoke`. The fixtures used synthetic files and ephemeral loopback ports.
- [ ] Live media-process failure injection remains gated until Daniel confirms Drakula's active Malkah API task is finished. No Maya API, media server, model, or media workload was touched in this check.

## MCP image-result handoff source audit — 2026-12-06

- [x] Re-ran the offline Broker suite on 2026-12-06: all 11 targets passed using synthetic fixtures and ephemeral loopback ports; the optional Credential Manager test stayed disabled.
- [x] Built an isolated native x64 Broker candidate at `builds/Broker/candidate-20261206-153423-658-33c3d7/MayaBroker.exe`; PE checks passed with no browser-runtime imports. SHA-256: `CD22EBBC77E0F4E919E79DA330C57C97F4DBAB22C322F2245A181C72B5C6182E`. Production Broker was not replaced or started.
- [x] Maya's current `serve/mcp.py` converts MCP image/audio result blocks to text notes saying the content is not shown to the model; `run_with_mcp` adds that text to the next model round. Broker alone cannot deliver returned image pixels into the same MCP turn without changing Maya's upstream MCP adapter.
- [x] Win-Manager already has a manual vision path: selecting a gallery image and choosing **Attach to Chat** queues it as a standard user image attachment, which the user can send through Maya's normal vision input.
- [x] The Broker `media_generation` tool now tells agents not to claim visual inspection and directs users to the Gallery → Attach to Chat flow when image analysis is requested.
- [ ] Live UI and vision acceptance of that manual handoff remains gated until Daniel confirms Drakula's active Malkah API task has finished. No Maya, model, media, or gallery workload was started for this source audit.

## Optional Broker still-image review — 2026-12-06

- [x] When a media tool generates a still image and the previously loaded Maya model reports vision enabled, Broker now sends the gallery image to a separate local `/v1/chat/completions` request with tools and MCP disabled. It appends the written description to the MCP result and holds the media lease until review ends.
- [x] The request accepts PNG/JPEG/WebP up to 12 MiB. An unloaded model or disabled vision skips review; failures say the artifact remains available but its pixels were not analyzed. Video-frame review is explicitly unsupported.
- [x] The tool description now explains that this is a second inference: the original MCP turn receives a textual description, not the image pixels, and may need to re-read its prompt. No Maya source or browser files were changed.
- [x] Built an isolated native x64 Broker candidate at `builds/validation/broker-media-vision-20261206-181220-377-1197a8/candidate-20261206-161220-666-3b25a4/MayaBroker.exe`; PE checks passed with no browser-runtime imports. SHA-256: `70ABB026CC64C8BFD6439FFB4EA2E0055E08A04E660BEB5D6A850FA3923690FC`. Production Broker was not replaced or started.
- [x] Built an isolated native x64 Win-Manager/Worker candidate at `builds/validation/manager-brand-monitor-20261206-181038-575-fcc925/.build-20261206-181039-388-236805`; PE checks passed with no browser-runtime imports. Production executables were not replaced and no Manager process was launched.
- [x] Offline media-vision smoke coverage was added and passed within the 12-target suite. Live generated-image review remains gated until Daniel confirms Drakula's active Malkah API task has finished; no model or media request was run for this change.

## Loaded-model status follows Maya health — 2026-12-06

- [x] Maya's `/health` reports `unloaded` independently of API reachability. Win-Manager previously treated an online `/health` response as “Ready” and could show its loaded-model sidebar while the engine had no model loaded.
- [x] The Chat greeting now labels the API connection separately from model state, and the model sidebar appears only when Maya reports a loaded model. Older Maya health responses without a loaded-state field retain their prior compatibility behavior.
- [ ] Visual verification of loaded, unloaded, and transitional states remains pending; Maya and Broker were not restarted, and no model/media request was run.

## Request admission race hardening — 2026-12-06

- [x] Ordinary API forwarding now holds a shared admission lock until Maya returns response headers; the stream body is written after the handler returns, so a built-in MCP tool call from that stream can acquire the exclusive media lease without deadlocking.
- [x] Media generation, catalog reads, and Broker stop acquire the exclusive admission lock, recheck readiness/stop state, and close admission atomically. Maya's busy/queued check remains in place for already accepted requests.
- [x] Compiled the updated x64 Manager/Worker candidate at `builds/validation/.build-20261206-194348-354-2f1c9f`; PE checks confirmed x64 outputs with no browser-runtime imports. Installed the two local outputs after SHA-256 verified backups: Manager `8504B218D1C8C49BA6FB85ADE15425AD2D2C5F604702235DEF89022ACB8AA79A`, Worker `6FF9B593F974ECEFEE70CA2A45631285EF8889EFABC7B5E69893CD1B1007A144`. No Broker process was started.
- [ ] Live Broker/model/media checks remain gated until Daniel confirms Drakula's Malkah API task is finished. Manager visual inspection is also pending because CUA input failed with `GetCursorPos failed: Access is denied (0x80070005)`; monitor 2 was left untouched.

## Offline vision contract coverage — 2026-12-06

- [x] Added `media_vision_smoke` to `Broker/tests/run-offline-smokes.ps1`; it checks supported image MIME types, prompt-size limits, image-part request shape, tool isolation, and response parsing.
- [x] All 12 offline Broker targets passed with synthetic fixtures and loopback-only traffic. The optional Credential Manager test remained disabled; no Maya API, account credential, model, or media runtime was accessed.
- [x] Built isolated x64 Broker candidate `builds/Broker/candidate-20261206-181538-294-b9af14/MayaBroker.exe`; PE checks passed with no browser-runtime imports. SHA-256: `9E3C92F70C4F9834FB97E1A202A886922AEF70A92C7039EAB91FBAED91B197F7`. Production Broker was not replaced or started.
- [ ] Live Broker/model/media verification remains gated until Daniel confirms Drakula's active Malkah API task is finished. No Maya lifecycle action or model/media workload was run.

## Current-tree offline verification — 2026-12-06

- [x] Re-ran all 12 offline Broker smoke targets; all passed with synthetic fixtures and ephemeral loopback traffic. No Maya API, account credential, model, or media runtime was accessed.
- [x] Built current Broker sources as x64 at `builds/Broker/candidate-20261206-185547-908-df8e2b/MayaBroker.exe`; PE checks passed with no browser-runtime imports. SHA-256: `BF23CE131180341E27F75BF76FFB577C9DD9758E88F71E432641ACC07A53AD35`. Production Broker was not replaced or started.
- [x] Corrected the Manager regression runner so NTSTATUS assertion crashes fail the suite instead of being treated as non-failing negative exit codes. Updated Monitor fixture expectations for collapsed and expanded card heights; all three native fixtures now pass.
- [ ] Live Maya/Broker/model/media acceptance remains gated until Daniel confirms Drakula's active Malkah API task is finished. Manager visual inspection on monitor 1 or 3 is still pending; monitor 2 was left untouched.

## Pre-handoff cancellation state recovery — 2026-12-06

- [x] Static review found that a failed or cancelled catalog/media request before Maya's loaded-state snapshot used `MayaLoaded()` as a recovery check. If Maya was already unloaded, that returned false and could mark a healthy Broker failed even though Broker had not started a model handoff.
- [x] Recovery now requires Broker to still own its private Maya process and receive a healthy `/health` response with a valid `unloaded` flag. Before a snapshot, that confirms the unchanged service can return to ready; after a snapshot, Maya must match the exact prior loaded/unloaded state. Unverified state remains failed and API-gated.
- [x] Early cancellation responses now say that no Broker model handoff began instead of claiming restoration. Added offline policy cases for healthy unloaded state, a missing health state, and matching/mismatching prior-state snapshots.
- [x] The focused `policy_smoke` compiled and passed. An isolated x64 Broker candidate compiled and passed PE/no-browser-runtime checks at `builds/Broker/candidate-20261206-202708-203-1633fc/MayaBroker.exe`; SHA-256 `785BC56DC184B345CA559C69F72A1C01B49AA69F366EB77DCC99BD8ABEC7D924`.
- [ ] No Maya API, Broker service, model, or media runtime was invoked for this change. Live media failure/cancellation acceptance remains gated until Daniel confirms Drakula's active Malkah API task has finished.

## Authorized Maya idle window — 2026-12-07

- [x] Checked Project Maya's official latest release and the local checkout: GitHub latest is v1.2.4, `VERSION` is 1.2.4, and the live API is v1.2.4. The loaded DeepSeek V4.1 Flash Abliterated model reports vision on and 272K context, so no engine update or restart was needed.
- [x] Read-only live status reports Maya healthy and idle (`busy:false`, `queued:0`). A one-token chat probe through the Manager's 8082 API returned HTTP 423 because the Broker still holds a failed media lease; Maya remained idle afterward.
- [x] The Broker status remains `failed`, with `media_lease:true`, `media_recovery_available:true`, and `stop_failed:true`. The Manager's **Recover & stop** action was attempted on the existing Manager window but the old Broker binary again reported that it could not verify its private Maya process; the API stayed gated. No process was force-stopped and the existing runtime was preserved.
- [x] Read the saved Hugging Face account list without returning credentials; authenticated repository listing succeeded for 275 repositories. An isolated x64 Broker candidate downloaded the 520,212-byte `hf-internal-testing/tiny-random-bert/model.safetensors` fixture under ignored `builds/`; the file's Git blob SHA-1 matched the Hub object metadata.
- [x] All 12 Broker offline smoke targets and all 4 native Win-Manager regression fixtures passed. The working tree and production executables were not replaced; no Maya model or media generation test was run because the Broker API remained gated.
- [ ] Live Broker recovery and media acceptance remain open. The next safe step is to stage the exact-profile Broker fix through Win-Manager, then verify the restored Maya session before running another idle-window media test.

## Authorized Maya idle window follow-up — 2026-12-07

- [x] Confirmed Project Maya v1.2.4 is the latest GitHub tag and matches the local `VERSION` and running API. Maya stayed healthy and idle; no engine update or reload was needed.
- [x] Installed the isolated v0.0.5-dev Manager/Worker build from Explorer after making and hashing fresh backups. The Manager is one non-elevated Explorer child on monitor 3; its update check now reports Maya v1.2.4 as up to date.
- [x] Re-ran all 12 offline Broker smoke checks and all 4 native Manager regression fixtures. The focused run includes provider-family routing and monitor polling policy. Six read-only `/metrics` calls completed in 2–79 ms; Monitor/Models page switching stayed responsive with Maya idle.
- [ ] Live Broker recovery remains blocked: `/broker/status` reports `state=failed`, `media_lease=true`, `media_recovery_available=true`, and `stop_failed=true`. The model list stayed empty behind this gate. No Broker restart, runtime switch, Maya restart, model inference, or media generation was attempted in this follow-up.

## Authorized idle-window recovery and media acceptance — 2026-12-07

- [x] Rechecked the official Project Maya releases page: v1.2.4 is the latest listed release. The local `VERSION` and running `/health` both report 1.2.4, so Maya required no engine upgrade or restart.
- [x] Fixed the Broker-owned Maya process verification path and increased the Maya model-load response window to 15 minutes. The previous 30-second timeout expired while DeepSeek was still restoring, incorrectly reporting a failed handoff even though loading continued.
- [x] Rebuilt the native x64 Broker candidate and installed the verified Manager Worker candidate. All 12 offline Broker smoke checks and all five native Manager regression fixtures passed.
- [x] Repeated the authorized idle-window still-image MCP acceptance. The request completed without transport or MCP result errors, created one gallery artifact, observed Maya unload and the media process start, and observed Maya return loaded with Broker `ready` and `media_lease=false`. GPU memory fell by about 13.5 GiB during media work and returned after Maya reloaded; Maya working set stayed about 49.7 GiB and available system RAM stayed near 59 GiB.
- [x] Current read-only health check: Maya 1.2.4 is healthy with `deepseek-v4.1-flash-abliterated` loaded; Broker is `ready`, media runtime is ready, and no media lease is held. `MAYA_DS4_SLOT_KEEP=1` is enabled, but `/broker/status` reports `kv_cache_persisted=false`: this is not a live in-memory KV snapshot. Maya's MCP loop retains its tool-turn history; independent API clients must keep and replay their own conversation history.
- [x] Read-only idle resource sample: the `--serve` process used 14.4 MiB working set / 5.3 MiB private bytes; the `--mcp-stdio` process used 8.6 MiB / 1.8 MiB. Over a five-second idle interval, their combined CPU time increased by 0.031 seconds. This is a point sample, not a sustained benchmark.
- [x] Fixed the Win-Manager Monitor Broker-status timer collision: its polling timer is now ID 16, distinct from restart ID 14 and switch-animation ID 15, with a compile-time uniqueness assertion. The final x64 Manager candidate builds; the latest native run passes all five regression fixtures, including local profile merge and provider-logo routing.
- [ ] Visual verification of the final Monitor card and local model list remains pending because SmartScreen presented a separate `CHXSmartScreen.exe` dialog that the available UI automation could not target. The Manager executable is installed, but not running; Maya and Broker remain healthy and were not restarted for this visual check.

## Authorized idle-window repeat acceptance — 2026-12-07

- Project Maya v1.2.4 is still the latest official release and the running API reports v1.2.4; no Maya upgrade or restart was needed.
- Before the live test, Maya reported `idle`, `active=0`, `queued=0`, and `writing=0`; Broker was `ready` with no media lease. The existing SD 1.5 checkpoint was present under `Broker/assets`; no Hugging Face credential or network download was used.
- Ran the bounded 512×512, 18-step still-image acceptance through the Broker MCP tool. It returned without MCP/transport errors, observed Maya unload and the media process start, and created exactly one gallery item: `Broker/gallery/artifact-E278EBA521DB4E639DFE4C30510919F9.png` (352,907 bytes; SHA-256 `104DC0B654286246A57EEE675BE659C6E3622552754644B85AF023FD72D481C1`). The PNG was opened and visually inspected.
- Resource sample: GPU used memory was 14,563 MiB before, fell to 948 MiB while Maya was unloaded (13,615 MiB freed), and returned to 14,467 MiB after reload. Maya working set was 52,280 MiB before and 49,547 MiB after; media-process peak working set was 1,393 MiB. Available RAM was 56,009 MiB before and 59,011 MiB after. The test captured 46 samples.
- Post-test checks passed: same Abliterated DeepSeek profile loaded, Maya idle with zero queued requests, Broker `ready`, and no media lease. `kv_cache_persisted=false`; this verifies process/model restoration, not preservation of the active in-memory KV snapshot. External clients still need to retain/replay their history.
- Re-ran native Win-Manager regressions (5 fixtures) and Broker offline smokes (12 targets); all passed. A single streamed text request through Broker returned HTTP 200 and `OK`; it completed with 8 SSE events (first event 3.247 s after request, total 3.252 s).
- The current `MayaNative.exe` is unsigned and no MayaNative UI window is open. Final visual inspection on monitors 1 or 3 remains pending; monitor 2 was left untouched. Windows Computer Use policy requires action-time confirmation before running an unrecognized unsigned executable and prohibits automating the Windows security prompt, so the app was not launched in this check.

## Program Files stale-recovery profile path — 2026-12-07

- Stale recovery previously built its private profile path directly under the Manager install directory. Broker startup writes the profile under `BrokerWritableDataRoot(managerRoot)`, which resolves to `UserData` for Program Files installs. Recovery now uses the same path helper as startup; developer installs retain their current layout.
- The helper rejects non-leaf profile names. Offline fixtures cover Program Files, x86 Program Files, developer roots, and traversal/rooted names.
- All 12 Broker offline smoke targets passed at `builds/Broker/tests/offline-smokes-20261207-152445-568-193158`. No live Maya/Broker handoff or media request was run.
- Built isolated x64 Broker candidate `builds/Broker/candidate-20261207-154019-745-aa4a45/MayaBroker.exe` (SHA-256 `089A69D2C22E75F0201D1D65EB91BF7370D8940019946E042C500A30C4D5E5CA`); PE checks passed, and the production Broker was not replaced or launched.

## Daniel resumed v0.0.5-dev UI fixes — 2026-12-07

- [x] Narrowed page scrolling redraws: layout still updates the scrolled page, but redraw invalidation is limited to the viewport and visible page child controls; the pinned header and sidebar are excluded.
- [x] Multi-monitor resize sizing now falls back to the current message position when `GetCursorPos` fails, so a denied cursor query does not force the current monitor's maximum size during a drag.
- [x] Source already contains in-place thought disclosure, pinned-header scrolling, model-family icons, the Maya-only/Maya + Broker switch, adaptive header labels, and per-action hover/outline colors. No runtime switch or Maya lifecycle action was used.
- [x] Rebuilt the v0.0.5 x64 Manager/Worker candidate at `builds/WinManager/.build-20261207-150159-527-132f26`. PE checks passed with no browser-runtime imports. Manager SHA-256: `BFF2FB7E2B5A49A5F217AE7DFC5EBCFFB75FE6B1312F155AE900364D324977BE`; Worker SHA-256: `3096AD4AB3022E0D90B83C95BE7FFD9C758344C34156CA211CD1BEE814E0B182`. Production binaries were not replaced or started.
- [x] All five Win-Manager native regression fixtures passed at `builds/native-regressions/run-20261207-130058-278-ecb422`; all 12 offline Broker smokes passed at `builds/Broker/tests/offline-smokes-20261207-130403-239-da4df3`. These runs used local/synthetic fixtures and did not call Maya or start model/media workloads.
- [ ] Visual acceptance on monitors 1 and 3 remains pending: process inventory still shows only `CHXSmartScreen.exe`, not MayaNative or its Worker. The candidate was not installed or launched, no SmartScreen control was automated, and monitor 2 was left untouched. Maya and Broker lifecycle were not changed.

## Generic Maya model profile support — 2026-12-07

- Broker profile resolution now uses the same `maya-*.json` profile rule as Win-Manager, allowing selected Maya model profiles while rejecting nested paths, external paths, junction escapes, shared-settings JSON, and other non-profile files.
- The 12-target Broker offline smoke suite passed at `builds/Broker/tests/offline-smokes-20261207-143029-430-d81876`, including profile containment, Hugging Face host/redirect policy, artifact reparse protection, vision-request shape, MCP cancellation, HTTP streaming, and proxy behavior. All fixtures were synthetic; no Maya, model, HF account, or media runtime was accessed.
- Built an isolated native x64 candidate at `builds/Broker/candidate-20261207-143109-324-5b68a7/MayaBroker.exe`; PE checks passed with no browser-runtime imports. SHA-256: `68718E21620E5D68B6BCA9E684FAE3EE0BFB3E9086886A87A7882C1E25F9F053`. Production Broker was not replaced or started.
- Current process inventory shows no MayaNative, MayaManagerWorker, or MayaBroker process. No Maya API/lifecycle operation was performed. Live Broker activation, media acceptance, and restoration remain gated until Daniel confirms the active Drakula/Malkah API task is finished.

## Private Broker runtime profile path fix — 2026-12-07

- `Configuration` and `MayaRuntime` still reject nested profiles by default. Broker startup and stale recovery now explicitly provide the canonical private runtime directory, allowing only a direct `maya-*.json` file in that exact folder.
- The 12-target offline suite passed at `builds/Broker/tests/offline-smokes-20261207-144402-952-a9ff06`, including the private-profile allow/reject cases. All test inputs were synthetic.
- Rebuilt isolated x64 Broker candidate `builds/Broker/candidate-20261207-144707-303-9b4768/MayaBroker.exe` (SHA-256 `5ABD444E189789E72F82E5E7B402F9EE3B4A534F90917B2718938C7001C6E1A7`); PE and no-browser-runtime checks passed. Production Broker was not replaced or started.
- The active Drakula/Malkah API task has not been declared complete, so Broker/Maya live handoff, model, and media checks remain gated.

## Authenticated Hugging Face download acceptance — 2026-12-07

- Used the existing `daniel-hf` account stored in Windows Credential Manager; no credential was read into output, copied to a command line, or returned by the Broker. The x64 candidate successfully listed the account's 275 model repositories and returned `token_exposed:false` on account/tree responses.
- The candidate downloaded the pinned 152-byte `training_state.safetensors` fixture from `DanielMarius/training_state.safetensors-sha-75d7a6423d` at commit `d4fbf8b7e649a2811ce1e4c67267556c76ada396` into the ignored `builds/Broker/tests/hf-auth-transfer-20261207-1919` data root. The downloaded file and manifest are present; SHA-256 `75d7a6423d9d61d5d1909589d0c501647a621b0beb84ff1fad37d3d3500cecfd` matches the manifest, and the 128-byte Safetensors JSON header parses.
- A second authenticated Broker download request returned `already_present` for the same repository and pinned commit after validating the existing bytes. The success response contains no token, authorization, or access-key fields.
- This verifies the saved-account catalog/tree and native resumable-download path on a tiny public safetensors fixture. It does not yet verify gated/private repository authorization, large model transfers, or Manager UI download flow. No model/media inference or Maya/Broker runtime lifecycle action was performed.

## Resumed current-tree Broker verification — 2026-12-07

- All 12 current Broker offline smokes passed at `builds/Broker/tests/offline-smokes-20261207-174444-518-2a10e8`, covering profile containment, HF token redirect policy and integrity, artifact safety, MCP cancellation, streaming, and lifecycle policy.
- Built the current sources as an isolated x64 candidate at `builds/Broker/candidate-20261207-174528-231-d4ba4b/MayaBroker.exe`; PE checks confirmed x64 and no browser-runtime imports. SHA-256: `E92920781F65C47D59EEB23D3E10BDAD20A0AE5A21445A517BC3986B5902E64E`. The production Broker was not replaced or started.
- The candidate's read-only `--preflight` against `maya-ds4-abliterated.json` returned ready: Maya v1.2.4 API reachable at `0.0.0.0:8082`, DeepSeek V4.1 Flash Abliterated loaded, `busy:false`, `queued:0`, and `can_stop_current_maya:true`. The command reported that it performed only local/API health and process-access checks; no Maya lifecycle action occurred.
- Current process inventory shows Maya PID 22212 and no Win-Manager, Worker, or Broker process. The previous still-image acceptance remains evidence for the earlier deployed candidate; end-to-end live acceptance of this freshly built candidate through Win-Manager is still pending. No new model/media request was run in this pass.

## Current-tree Broker offline build — 2026-12-07

- [x] Rebuilt the current native Broker source as an isolated x64 candidate at `builds/Broker/candidate-20261207-185908-814-d2887d/MayaBroker.exe`; PE checks passed with no browser-runtime imports. Size: 1,166,336 bytes; SHA-256: `25EB50C24E09A6ABC177E58D1F7D506C0B512E239DFB3D0F9F2D949FB2A94EE9`. Production Broker was not replaced or started.
- [x] The adjacent current-tree verification passed all 12 offline Broker smokes and all five native Win-Manager regression fixtures. Output paths are recorded in the root `PLAN.md` checkpoint.
- [ ] This was compile/offline validation only. The live process snapshot has Maya PID 22212 on port 8082 and no MayaNative, Worker, or Broker process. No Maya API, lifecycle, model, or media test was run; live acceptance remains gated on Daniel confirming Drakula's active Malkah task is finished.
## Offline Broker verification — 2026-12-07

- [x] All 12 current offline Broker smoke targets passed at `builds/Broker/tests/offline-smokes-20261207-201053-670-ecc1f5`. Fixtures use synthetic data and owned loopback listeners; no Maya or Hugging Face request was made.
- [x] Current Broker source built as an isolated native x64 candidate at `builds/Broker/candidate-20261207-201139-113-6e58fc/MayaBroker.exe` (1,166,848 bytes; SHA-256 `49E70F1501A69DE7186A616A2964EED0359F8989531D003C982E82B1466AB9BF`); architecture and no-browser-runtime checks passed. Production Broker was not replaced or launched.
- [ ] Authenticated Hugging Face download, visual Manager acceptance, and live video/media acceptance remain gated or pending. No engine/model/media lifecycle operation was performed; CUDA/RAM research is deferred.

## Maya DS4 graceful unload and slot persistence source audit — 2026-12-07

- Read-only review of the local Maya source confirms `/models/unload` refuses while requests are busy or queued, then calls the engine close path. That path sends `QUIT` and waits for engine exit; Maya's model-unload handler then waits for GPU release. DS4 handles graceful `QUIT` by checkpointing eligible conversation state and flushing resident slots to its slot directory. This is disk-backed recovery, not preservation of live in-memory VRAM/RAM state.
- Slot recovery is conditional: `MAYA_DS4_SLOT_KEEP=1`, a writable slot directory, nonzero capacity, a conversation meeting `MAYA_DS4_SLOT_MIN` (default 1,024 tokens), and a later prompt/image sequence that matches the saved state. DS4 source also skips `slot_put` while its runtime ablation projection is active. That runtime flag is distinct from merely selecting a separately abliterated model pack; do not conflate them without launch evidence.
- Broker status remains deliberately conservative: the profile flag indicates configuration only, `kv_cache_persisted` stays false for a live snapshot, and external API clients must retain/replay their own history. No new runtime or API check was made; an end-to-end reuse claim still requires an authorized idle test after Daniel confirms Drakula's Malkah work is finished.
- No Maya source, configuration, process, or runtime was changed. The requested CUDA/RAM investigation remains deferred; no warm-cap setting was changed.

## Native gallery video compatibility — 2026-12-07

- Broker video requests now default to AVI/MJPEG, matching the Windows Media Foundation path used by Win-Manager's built-in video player. The gallery continues to accept existing WebM and WebP files as well as AVI.
- Added offline parser coverage for the AVI/MJPEG default and gallery storage coverage for AVI while retaining the existing WebM case. Compilation and local synthetic file fixtures do not call Maya or start a media backend.
- Live video generation and playback remain unverified and gated until Daniel confirms Drakula's active Malkah API task is finished. No Maya settings or processes were changed.

## AVI gallery-storage regression and runtime snapshot — 2026-12-07

- All 12 synthetic Broker offline smoke targets passed at `builds/Broker/tests/offline-smokes-20261207-211824-803-d202e6`. This includes the AVI default parser check, gallery persistence for synthetic AVI and WebM bytes, SHA-256 metadata, HTTP/SSE framing, API proxy policy, and HF credential-routing tests. No Maya API, HF account, model, or media backend was accessed.
- The native x64 Broker candidate at `builds/Broker/candidate-20261207-210119-535-1119e2/MayaBroker.exe` passed PE architecture and no-browser-runtime checks; SHA-256 `0F41617A35A6CB2FD3478CAE5579C9D1B0320C19E9F5B25D719BB149FB69CFB2`.
- A read-only post-suite snapshot shows Maya version file `1.2.5`, Maya's listener on `0.0.0.0:8082` owned by PID 380, Maya engine PID 27580, and Manager PID 12812. No Broker process is running. No Maya API or lifecycle action was performed.
- Live Broker start/switch, media generation/playback, model restoration, and visual Manager acceptance remain open. Drakula's Malkah API task has not been confirmed finished.

## Native Manager and Broker integration verification — 2026-12-07

- All five native Win-Manager regression fixtures passed at `builds/native-regressions/run-20261207-212316-443-4ebab0`, covering settings flow, model-profile discovery, runtime ownership, chat streaming/switch logic, and monitor geometry. The fixtures did not start or interact with the live Manager.
- Built isolated x64 v0.0.5 candidates at `builds/WinManager/.build-20261207-232428-098-538823`. PE checks passed with no browser-runtime imports, and both version resources report `0.0.5` / `Maya Win-Manager`. SHA-256: Manager `CB7933AA729D0B66A7F323D4B5D637D819F221D1535ADB964093FB2E5148E637`; Worker `A746B0792CC9D865830088DE5C8CED983051B5D689B7B3FAC3FBFBF474CB382D`.
- Production Manager/Worker binaries were not replaced or launched. The read-only process snapshot still shows the existing Manager and Maya engine on port 8082, with no Broker process.
- This validates native compilation and fixture behavior only; live Broker selection, switch/handoff, model restoration, media generation/playback, and visual acceptance remain gated until Daniel confirms Drakula's Malkah API task is finished.

## Broker AVI video-frame vision review — 2026-12-07

- Maya's DS4 encoder accepts multiple ordered image blocks, but `serve/mcp.py` converts MCP image results to placeholder text before the calling model turn. Broker therefore keeps its separate local vision-review path and now samples the first, middle, and final JPEG frames from its generated AVI/MJPEG artifact, sending up to three images in one tool-free Maya request.
- Added a bounds-checked classic RIFF/AVI reader. It validates RIFF/list/chunk lengths, caps the file to classic RIFF's 4 GiB range, caps generated video at 81 frames and at 1,024 chunks, selects no more than three frames, verifies JPEG markers, and limits sampled image bytes to 12 MiB before base64 encoding.
- The MCP result now includes a text description of the sampled video frames when Maya reports vision enabled. If the original model was unloaded or has no vision encoder, or parsing/review fails, the artifact remains in the gallery and the result explains why frame review was skipped or failed.
- All 13 synthetic Broker offline smoke targets passed at `builds/Broker/tests/offline-smokes-20261207-215445-588-11dcc7`, including first/middle/final selection, malformed chunk rejection, and multiple-image request ordering.
- Built isolated x64 Broker candidate `builds/Broker/candidate-20261207-215541-188-34c3b9/MayaBroker.exe` (1,182,208 bytes; SHA-256 `3B54FB7361A95BE3800C52D763269EEBC4C29A998B18503782E35FDF2C966C01`); PE architecture and no-browser-runtime checks passed. Production binaries were not replaced or launched.
- No Maya API, media backend, model, or Hugging Face service was accessed. The observed Maya listener on port 8082 remained in place, no Broker process was started, and live video review/playback remains gated until Daniel confirms Drakula's active Malkah API task is finished.

## Broker video-review guidance and offline verification — 2026-12-08

- Corrected the `media_generation` MCP description, README, and Phase 3 status: generated AVI/MJPEG review is supported in source by sampling first/middle/final JPEG frames through a separate local vision request. The tool returns a text description; Maya's original MCP turn still does not receive those pixels. Disabled vision, an unloaded prior model, or review failure leaves the artifact in the gallery with an explanation.
- Added a policy smoke assertion to catch the stale “video inspection is not available” description. All 13 offline Broker smoke targets passed at `builds/Broker/tests/offline-smokes-20261207-221245-510-ac733d`.
- Built isolated x64 candidate `builds/Broker/candidate-20261207-221334-007-90b6f0/MayaBroker.exe` (1,182,208 bytes; SHA-256 `5DC61BB29E0FE9F38DFB11AF82ED03C30EAC59D8895A642E80F4CAED1C2C2555`); PE architecture and no-browser-runtime checks passed. Production Broker was not replaced or launched.
- Read-only process check found Win-Manager PID 12812 and Maya engine PID 27580; Python PID 380 owns listener `0.0.0.0:8082`; no MayaBroker process is running. No Maya API was called, and no engine/lifecycle, model, media, or Hugging Face test was run.
- Profile-file evidence remains `MAYA_DS4_WARM_CAP_GB=48`; no setting changed. Daniel reports the earlier 72 GB attempt hit a CUDA limitation; preserve that as his observation and defer diagnosis/research until later.
- [ ] Live video vision/playback, authenticated HF download, and full Broker acceptance remain gated until Daniel confirms Drakula's active Malkah API task is finished.

## Authenticated Hugging Face metadata transfer — 2026-12-08

- Used the already-saved Hugging Face account through the native Broker Credential Manager path. The repository listing returned 275 entries without outputting an account token.
- Downloaded one 1,277-byte JSON metadata file to ignored scratch under builds/Broker/hf-auth-smoke-20261207T223355446Z-11d26e. The pinned Hub Git-blob SHA-1 matched locally. Separately, a prior acceptance run downloaded a 152-byte safetensors fixture using the authenticated account; it remains present and a current read-only SHA-256 check matches its manifest. Full-size model-weight retrieval remains unverified and gated until Drakula's Malkah task is finished.
- Fixed successful download responses to include token_exposed=false. The rebuilt candidate returned already_present with token_exposed=false, no secret-bearing response fields, and a matching integrity check.
- All 13 offline Broker smoke targets passed at builds/Broker/tests/offline-smokes-20261207-223616-459-4208db.
- Built isolated x64 candidate builds/Broker/candidate-20261207-223715-838-9f6c79/MayaBroker.exe (1,182,720 bytes; SHA-256 B7E88A5DCBB7967D79A4FA76426B9BF1898D4204978D9C149A2D913C3D5BD489). Production binaries were not replaced or launched.
- No Maya API/lifecycle operation, model-weight download, or media inference was run. Live Broker acceptance remains gated on confirmation that Drakula's Malkah API task is finished.

## Hugging Face response regression and candidate build — 2026-12-08

- Extracted the download-result JSON construction into one helper and added an offline smoke target for downloaded and already-present outcomes. It asserts token_exposed=false, absence of credential fields, and unchanged SHA-256 metadata.
- All 14 offline Broker smoke targets passed at builds/Broker/tests/offline-smokes-20261207-225158-900-c7be64.
- Built isolated x64 candidate builds/Broker/candidate-20261207-225305-116-7b376e/MayaBroker.exe (1,182,720 bytes; SHA-256 792CDB22161BA6943DB0167BFDA017C1DDEDB66CF28391A7099F54836228E20E). PE checks passed for x64 and no browser-runtime imports. Production was not replaced or launched.
- The smoke suite used synthetic fixtures and loopback-only traffic. No Maya API, engine lifecycle, model inference, or media inference was run. The separate 152-byte authenticated safetensors fixture described above remains on disk and passed a current SHA-256-versus-manifest check; full-size model-weight transfer remains gated until Drakula's Malkah task is finished.

## Broker transcript and KV continuity clarification — 2026-12-08

- Centralized Broker continuity text across status, catalog responses, and the media MCP tool description. It now distinguishes Maya's in-flight MCP transcript retained by the still-running API server from model KV: when the tool returns, Maya prepares the resumed prompt; its DeepSeek engine may restore a matching saved slot instead of rebuilding the whole KV, but Broker itself does not preserve live RAM/VRAM state. Restarting Maya's API server before the tool returns loses that pending turn; direct API clients must retain and replay their own history. With `MAYA_DS4_SLOT_KEEP=1`, eligible DeepSeek slots can persist under the pack and restore only when the engine/model layout, settings and prompt/image identity match; without a compatible slot, the request must prefill from its available history. `kv_cache_persisted=false` means there is no Broker-managed live snapshot; it does not mean Maya disk-slot retention is disabled.
- Added regression assertions for both enabled and disabled slot-retention wording. All 14 Broker offline smoke targets passed at `builds/Broker/tests/offline-smokes-20261207-231232-736-c56ce5`; all five native Manager regression fixtures passed at `builds/native-regressions/run-20261207-231336-302-f599b0`.
- Built isolated x64 candidates only: Broker at `builds/Broker/candidate-20261207-231450-896-b4053f/MayaBroker.exe` (SHA-256 `6D9C82A29A2D66A29F28C825B4DDC19F09E5F7207A9E93C19F221C133BEDC2CA`) and Manager/Worker at `builds/WinManager/.build-20261208-011539-604-d133a1`. Native PE checks passed; no browser runtime was imported. Production binaries were not replaced or launched.
- Read-only process check found Maya Win-Manager PID 12812, Maya engine PID 27580, and listener `0.0.0.0:8082` owned by PID 380; no MayaBroker process. No Maya API/lifecycle, model, media, or Hugging Face test was run.
- Daniel reports that raising `MAYA_DS4_WARM_CAP_GB` to 72 GB failed due to a CUDA limitation. No profile or CUDA change was made; diagnosis/research is deferred per his instruction. Live Broker acceptance remains gated on confirmation that Drakula's Malkah API task is finished.
## Read-only Manager visual check — 2026-12-08

- The existing Maya Win-Manager window is uniquely identified as `MayaNative.exe` PID 12812 and is on monitor 3 (capture origin x=3847, y=0; 1346×761). Two read-only captures showed a mostly black client area with dark green strokes and no readable controls. The accessibility provider explicitly reports the target has higher Windows integrity than the Computer Use helper.
- No window activation, clicks, typing, process start/stop, or Maya API request was performed. The capture is insufficient to distinguish an actual blank Manager render from a high-integrity capture limitation; visual acceptance remains unresolved. Keep monitor 2 untouched.

## Current-tree candidate builds — 2026-12-08

- [x] Rebuilt the current Broker source as an isolated x64 candidate at `builds/Broker/candidate-20261207-234536-959-07a0bb/MayaBroker.exe` (1,183,232 bytes; SHA-256 `3D07DD4A376985B201B85AE1E56FD54F627AB72860622B9B3EBC4C1E13CCE976`). Its build script verified x64 architecture, no browser-runtime imports, and the Broker version response.
- [x] Rebuilt the current Win-Manager and Worker source as x64 v0.0.5 candidates at `builds/WinManager/.build-20261208-014610-734-45a8bc`: Manager SHA-256 `3F203319D9FA93724C60A05306C66188DD0B07FD3919DD188BB79BAD8BAA8A39`; Worker SHA-256 `E5E28AF4748DB94B39E04D1A24D0B53C686140658F8C8CE280A552ABA3F00843`. Both version resources identify Maya Win-Manager v0.0.5; PE checks passed and neither imports a browser runtime.
- [x] Source and live setting check confirm Broker remains opt-in: missing `BrokerOnStart` resolves to Maya-only, and the normal Start path uses the existing Maya launcher. The current user setting is absent; `AutoStartMaya=0`.
- [ ] This checkpoint was build/source validation only; no tests, Maya API calls, Broker start, model inference, media workload, or Hugging Face operation ran. Production binaries were not replaced or launched. Current read-only inventory showed Maya Win-Manager PID 12812, Maya engine PID 27580, listener `0.0.0.0:8082` owned by PID 380, and no MayaBroker process.
- [ ] Live Broker selection/handoff, model restoration, media generation/playback, and visual Manager acceptance remain open and gated until Daniel confirms Drakula's active Malkah API task is finished. The reported 72 GB warm-cap failure remains attributed by Daniel to CUDA but is not independently diagnosed; keep the profile at 48 GB and defer research until later.

## Gallery-to-chat and current-tree Broker verification — 2026-12-08

- [x] Source trace confirms the Broker gallery Attach to Chat action adds the selected artifact to normal chat attachments. Win-Manager serializes images as image_url data URLs and videos as video_url data URLs; Maya source tests cover video_url parsing and frame conversion. This verifies request construction, not a live model response.
- [x] All 14 Broker offline smoke targets passed under builds/Broker/tests/offline-smokes-20261207-235808-390-60a9f7. Fixtures and HTTP traffic were synthetic and loopback-only.
- [x] Built the current Broker sources as an isolated x64 candidate at builds/Broker/candidate-20261207-235936-417-acd409/MayaBroker.exe (1,183,232 bytes; SHA-256 185D2F26B70AB5AF23E2AF2B59A93D86D563C03C551D3FA512AEB60E48FADEE4). PE checks confirmed x64 and no browser-runtime imports; production was not replaced or launched.
- [x] git diff --check reported no whitespace errors.
- [ ] Live Broker handoff, model restoration, actual image/video request, media generation/playback, and visual Manager acceptance remain gated until Daniel confirms Drakula's Malkah API task is finished. No Maya API call, engine lifecycle action, media job, or Maya setting change occurred in this checkpoint.
- [ ] Maya Win-Manager regression runner was not run: its fixture hard-codes port 8082, which is currently listening, so it was not safe to assume it could not touch the live engine.
- [ ] Keep MAYA_DS4_WARM_CAP_GB at 48. Daniel reports the earlier 72 GB attempt hit a CUDA limitation; do not raise it or investigate CUDA/RAM tuning until later.
## Native regression runner loopback isolation — 2026-12-08

- [x] Reviewed `src/native/run-regression-tests.ps1` and its fixtures. The fixture profile's `port: 8082` is test data only. The HTTP fixture binds its own loopback listener to port 0 and points `MayaHttp` at that ephemeral port; settings and model-discovery tests use fake API data and isolated files.
- [x] Ran all five native Win-Manager regression fixtures in hidden/background execution. Settings flow, model-profile discovery, runtime ownership, chat/API streaming, and monitor geometry all passed at `builds/native-regressions/run-20261208-002739-440-4933fe`.
- [x] The tests did not connect to Maya or alter a Maya/Manager process. Maya remains live on port 8082; no API request was sent.
- [ ] Live Broker handoff, model restoration, media generation/playback, and Manager visual acceptance remain gated until Daniel confirms Drakula's active Malkah API task is finished.
- [ ] Keep `MAYA_DS4_WARM_CAP_GB` at 48. Defer CUDA/RAM-limit research until later, per Daniel.

## Media catalog selection validation — 2026-12-08

- [x] Extracted the recipe/file/slot/LoRA selection validator into the shared media request module so the production backend and the offline test use the same validation path.
- [x] All 15 offline Broker smoke targets passed at `builds/Broker/tests/offline-smokes-20261208-004030-317-e8aab1`, including synthetic acceptance/rejection cases for safetensors, encoder, VAE, LoRA, required slots, wrong categories, unknown files, and unknown recipes. No model backend started.
- [x] Built an isolated x64 Broker candidate at `builds/Broker/candidate-20261208-004137-254-cb334d/MayaBroker.exe` (1,183,744 bytes; SHA-256 `A57AD9FF101BB2DDA0D9B9F0DB9954E9380FBB1499A764F256125A2022AA98D7`). PE checks passed; no browser runtime imports; production Broker was not replaced or started as a service.
- [x] Post-check shows Maya Manager PID 12812, Maya engine PID 27580, and listener `0.0.0.0:8082` owned by PID 380 remain present; no MayaBroker process exists. No Maya API request, stop/restart, media generation, model inference, or Hugging Face download was performed.
- [ ] Live Broker handoff, model restoration, actual image/video request, media generation/playback, and visual Manager acceptance remain gated until Daniel confirms Drakula's Malkah task is finished.
- [ ] Keep `MAYA_DS4_WARM_CAP_GB` at 48. CUDA/RAM-limit research remains deferred until later, per Daniel.

## Manager and Worker integration recheck — 2026-12-08

- [x] All five native Win-Manager regression fixtures passed at `builds/native-regressions/run-20261208-005424-197-54c5a1`. The chat HTTP fixture binds to an ephemeral loopback port; the profile's `8082` is test data and the live Maya listener was not contacted.
- [x] Built isolated x64 v0.0.5 Manager and Worker candidates at `builds/WinManager/.build-20261208-025538-229-33775a`: Manager 2,862,592 bytes, SHA-256 `D0EF7DA177D07A5674B0A658A5A8FC59921E76C39450FC2CF82F89610810B2AD`; Worker 935,936 bytes, SHA-256 `6C7836E18DE9AD70F380738FE6953BE1DEE2B8C8EB04610C8064BAF15E29170B`. Both report file/product version 0.0.5; PE checks passed and neither imports a browser runtime. CandidateOnly did not replace production files or open the app.
- [x] Post-build process inventory shows one existing Maya Win-Manager PID 12812, Maya engine PID 27580, and listener `0.0.0.0:8082` owned by PID 380; no MayaBroker process. No Maya API request, stop/restart, model inference, media workload, or Hugging Face operation was performed.
- [ ] Visual Manager acceptance and live Broker handoff/model restoration/media generation remain gated until Daniel confirms Drakula's Malkah task is finished.
- [ ] Keep `MAYA_DS4_WARM_CAP_GB` at 48. Daniel reports the 72 GB attempt hit a CUDA limitation; research remains deferred until later.

## Broker warm-cap preservation guard — 2026-12-08

- [x] Added an offline policy assertion that a Broker-only profile keeps the selected `MAYA_DS4_WARM_CAP_GB=48` while setting `MAYA_DS4_SLOT_KEEP=1`; the user's selected profile remains unchanged.
- [x] All 15 synthetic offline Broker smoke targets passed at `builds/Broker/tests/offline-smokes-20261208-011653-221-527fc5`. This exercised no Maya API, model inference, media runtime, or Hugging Face operation.
- [x] Read-only post-check found Maya Win-Manager PID 12812, Maya engine PID 27580, and the `0.0.0.0:8082` listener owned by PID 380 unchanged; no MayaBroker process was started.
- [ ] Keep the warm cap at 48 and defer CUDA/RAM-limit research. Live Broker handoff/restoration/media acceptance remains gated until Daniel confirms Drakula's Malkah API task is finished.

## Native regression checkpoint - 2026-12-08

- [x] Corrected the native test success label so it reports streaming and cancel-route coverage without claiming an in-flight cancel test. The experimental callback loopback fixture was removed after its fake server timed out; the existing cancel-route fixture remains.
- [x] All five native Win-Manager regression groups passed before this wording-only edit at builds/native-regressions/run-20261208-014118-780-39d585. The stream fixture used an ephemeral loopback port and did not connect to Maya.
- [x] The 15 Broker smoke targets passed in the preceding warm-cap checkpoint. git diff --check passes after the wording correction.
- [x] Read-only inventory still shows Maya Win-Manager PID 12812, Maya engine PID 27580, and listener PID 380 on port 8082; no MayaBroker process is running. The Manager screenshot showed Maya actively thinking, so no build or test was run during that request.
- [ ] Keep MAYA_DS4_WARM_CAP_GB at 48 and defer CUDA/RAM research. Live Broker restoration, image/video media, and visual acceptance remain open until Daniel confirms Drakula's active Malkah task is finished.
## Fresh offline regression verification - 2026-12-08

- [x] All five native Win-Manager regression groups passed at builds/native-regressions/run-20261208-020332-364-e0144b after the chat fixture success label was corrected to describe streaming and the cancel-route fixture accurately.
- [x] All 15 synthetic Broker smoke targets passed at builds/Broker/tests/offline-smokes-20261208-020434-871-facabc. These tests used local fixtures and did not connect to Maya or start a model/media backend.
- [x] git diff --check passed.
- [x] Read-only process check shows Maya Win-Manager PID 12812, maya-ds4 PID 27580, and listener PID 380 on port 8082. No MayaBroker process was started; no Maya API or lifecycle, model, media, or Hugging Face action occurred.
- [ ] Keep MAYA_DS4_WARM_CAP_GB at 48 and defer CUDA/RAM research. Live Broker handoff, restoration, model/media acceptance, and visual inspection remain gated until Daniel confirms the active Malkah task is finished.
## Fresh offline Broker candidate verification — 2026-12-08

- [x] All 15 current Broker offline smoke targets passed at `builds/Broker/tests/offline-smokes-20261208-023538-954-53f95c`; the synthetic fixtures did not call Maya or start a model/media backend.
- [x] Built isolated x64 candidate `builds/Broker/candidate-20261208-023631-111-464c76/MayaBroker.exe` (1,183,744 bytes; SHA-256 `7237BC8B2F51641E2807F2160DE24FC6F0B93E28C943A201D80039EF0A67A40B`). Version, architecture and no-browser-runtime checks passed; production Broker was not replaced or started.
- [x] Post-check found the existing Maya Win-Manager PID 12812, Maya engine PID 27580, and listener `0.0.0.0:8082` owned by PID 380 unchanged; no MayaBroker process was started.
- [ ] Keep `MAYA_DS4_WARM_CAP_GB` at 48 and defer CUDA/RAM-limit research. Live Broker handoff, model restoration, media generation/playback, and visual acceptance remain gated until Daniel confirms Drakula's active Malkah API task is finished.

## Pinned AVI output contract review — 2026-12-08

- [x] Verified the local stable-diffusion.cpp checkout is exactly the pinned `3d0df004429e5fe2f3bd0005873721ece7c0a3ea` revision used by `Broker/build-media.ps1`.
- [x] That revision accepts `output_format: "avi"` for `/sdcpp/v1/vid_gen` and returns `video/x-msvideo`. Its video path dispatches AVI to `create_mjpg_avi_from_sd_images_to_vector`, which writes a RIFF `LIST movi` containing `00dc` JPEG frame chunks (and optional `01wb` audio chunks); the Broker sampler selects those `00dc` frames and ignores audio chunks. This confirms the exact container/chunk format the sampler parses.
- [ ] This is source-level compatibility evidence only; no build or media job was run. Actual generation/playback and live Broker acceptance remain gated until Daniel confirms Drakula's active Malkah task is finished. Keep the warm cap at 48 GB and defer CUDA diagnosis/research.

## HF credential path and secret-lifetime review — 2026-12-08

- Reviewed the source path from the Manager's account-add request through the hidden Broker child's stdin into Windows Credential Manager. The HF token is not placed in process arguments or Broker result fields; authenticated Hub requests use `huggingface.co`, while redirects are restricted to HTTPS Hugging Face storage hosts and the bearer token is not forwarded to those storage hosts.
- Reviewed selected-file downloads: repository revision is pinned to a commit, paths and Windows directory components are validated, resume state binds to the same asset metadata, byte ranges are checked, and the final file is verified against the Hub digest when available.
- Hardened generation of the Broker access key so the random seed and plaintext temporary key are zeroed on exceptions, including Credential Manager write failure. This is a source change only; no build or test was run in this pass.
- No Hugging Face credential was read or used, and no Maya API, engine lifecycle, model, media, or CUDA operation occurred. Keep `MAYA_DS4_WARM_CAP_GB=48`; CUDA limit research remains deferred. Build/offline validation and live acceptance remain outstanding, with live Maya operations still gated on Daniel confirming Drakula's Malkah task is finished.
## Isolated build after credential cleanup — 2026-12-08

- Built the current Broker source in candidate-only mode. The x64 native executable passed the build script's PE and no-browser-runtime checks and reported version 0.0.1: `builds/Broker/candidate-20261208-033646-185-b8591c/MayaBroker.exe` (1,183,744 bytes; SHA-256 `5BDAFA680DF083D8754D24B8A1222DEA8C53F77DF12571D2C5141E33E41928CF`). Production Broker was not replaced or started.
- No offline suite, Maya API, Broker service, model, media, Hugging Face credential, or CUDA operation was run in this pass. The source change is compile-verified; its exception behavior still lacks a dedicated test.
- Keep `MAYA_DS4_WARM_CAP_GB` at 48 and defer CUDA/RAM-limit research. Live Broker handoff, model restoration, actual image/video generation and playback, and Manager visual acceptance remain gated until Daniel confirms Drakula's Malkah API task is finished.
## Broker HTTP credential buffer hardening — 2026-12-08

- Source review found the Broker bearer key was copied during authorization validation and remained in the HTTP socket buffer, parser line, and request header map after handling. Authorization validation now uses a `string_view`; temporary header values and line buffers are zeroed, the 16 KiB socket buffer is cleared on destruction, and the request Authorization value is erased when request handling ends. Duplicate Authorization headers are rejected.
- Built isolated x64 candidate `builds/Broker/candidate-20261208-034621-598-1489f2/MayaBroker.exe` (1,184,768 bytes; SHA-256 `9900B423E6222FF6436F0CB085452E4236FF6B8FB81F5A09632CE6834B1F8E0C`). Version, architecture, and no-browser-runtime build checks passed; production Broker was not replaced or started.
- No offline tests, Maya API, Broker service, model/media operation, Hugging Face credential, or CUDA operation occurred. This change is compile-verified only; runtime request behavior remains untested. MayaNative PID 12812 and maya-ds4 PID 27580 remained present in the post-build process snapshot; no MayaBroker process was found.
- Keep `MAYA_DS4_WARM_CAP_GB` at 48 and defer CUDA/RAM-limit research. Live Broker handoff, model restoration, actual image/video generation and playback, and Manager visual acceptance remain gated until Daniel confirms Drakula's Malkah API task is finished.

## Targeted Broker HTTP parser regression — 2026-12-08

- Built and ran the existing `http_server_smoke.cpp` against a fresh loopback listener bound to `127.0.0.1` on an ephemeral port. It passed GET/query parsing, fixed and chunked bodies, chunked responses, HEAD handling, and duplicate Content-Length rejection. Output is retained under `builds/Broker/tests/http-server-secret-wipe-20261208-034855-628-fa1923`.
- The smoke used no Maya endpoint, media backend, model, HF credential, or CUDA operation. It verifies baseline HTTP behavior, not the zeroization itself; the new zeroization path is compile-verified only. No full Broker/media test suite was run.
- MayaNative PID 12812 and maya-ds4 PID 27580 remained present; no MayaBroker process was started. Keep the warm cap at 48 GB and defer CUDA research; live Broker/media acceptance remains gated on Daniel's confirmation that Drakula's Malkah API task is finished.

## Authorization zeroization regression — 2026-12-08

- Extended `Broker/tests/http_server_smoke.cpp` to verify that single Authorization headers are parsed without reflecting their value, duplicate Authorization headers return HTTP 400 without reflecting the value, and the request/header wipe helpers zero their buffers. The targeted loopback test passed at `builds/Broker/tests/http-server-auth-regression-20261208-035248-577-afd082`.
- The test bound only `127.0.0.1` on an ephemeral port. Post-test inventory confirmed MayaNative PID 12812 and maya-ds4 PID 27580 remained present; no Broker or test process remained. `git diff --check` reported no whitespace errors (only the repository's LF-to-CRLF notices).
- No Maya API, full Broker suite, model/media, HF credential, or CUDA operation was run. Keep `MAYA_DS4_WARM_CAP_GB` at 48 and defer CUDA/RAM research. Live Broker handoff/restoration/media acceptance remains gated until Daniel confirms the Malkah API task is finished.

## Isolated candidate build and full offline suite — 2026-12-08

- Built the current Broker source in candidate-only mode: `builds/Broker/candidate-20261208-035942-254-5ea627/MayaBroker.exe`, x64, 1,184,768 bytes, SHA-256 `65C5D868EB76CEA9A0541E8E26039A0ABAAFE0092576D7B95AE4BBAED9751D67`. PE checks passed for x64 and no browser-runtime imports; production Broker was not replaced or started.
- All 15 offline Broker smoke targets passed at `builds/Broker/tests/offline-smokes-20261208-040024-393-813418`, including HTTP Authorization zeroization/duplicate-header assertions, HF response/integrity policy, proxy streaming, synthetic media selection/artifacts/video frame parsing, cancellation bridge, and UI policy fixtures. HTTP/proxy fixtures use loopback/ephemeral ports; media and HF inputs were synthetic.
- Built candidate-only Maya Win-Manager v0.0.5 Manager and Worker under `builds/WinManager/.build-20261208-060236-990-1f3dc9`. PE checks passed: x64 and no browser-runtime imports. SHA-256: Manager `16D55C871C6942D23AB78CDB624DB0BD0FA90A96758AAA6386527A85A75F9A2F`; Worker `E2152CA9363C1BA1D4F6D01D67FD6186FF3B1B2ADEFA4365336905A0604DA097`. Production binaries were not replaced or launched.
- Read-only post-check found MayaNative PID 12812, maya-ds4 PID 27580, and listener `0.0.0.0:8082` owned by PID 380; no MayaBroker or offline test process remained. Current profile files contain warm cap 48 in `maya-ds4-abliterated.json` and 24 in `maya-ds4.json`; neither was changed.
- No Maya API request, engine lifecycle action, model/media operation, Hugging Face credential use, or CUDA operation occurred. Keep warm cap at 48 and defer CUDA/RAM-limit research. Live Broker handoff/restoration, real image/video generation and playback, authenticated HF transfer, and Manager visual acceptance remain gated until Daniel confirms Drakula's Malkah API task is finished.
## Hugging Face account and small-file transfer verification — 2026-12-08

- The Broker read the saved `daniel-hf` Windows Credential Manager account without exposing its token. `--hf-accounts` returned the saved account metadata with `tokens_returned:false`; `--hf-repositories daniel-hf` returned 275 repository metadata entries and `token_exposed:false`. The API response did not include visibility, so no private-repository access is claimed.
- Using the same account, the Broker resolved a Hugging Face repository tree to commit `451f4fe16113bff5a5d2269ed5ad43b0592e9a14` and downloaded only the 806-byte public `tokenizer/tokenizer_config.json`, not model weights. The file is in `Broker/assets/tokenizers/stable-diffusion-v1-5/stable-diffusion-v1-5/rev-451f4fe16113bff5/tokenizer/tokenizer_config.json`.
- Transfer result was `status=downloaded`, `token_exposed=false`, integrity algorithm `git-sha1`. The locally computed Git blob SHA-1 (`5ba7bf706515bc60487ad0e1816b4929b82542d6`) exactly matched the Hugging Face tree OID. Its manifest has no token/authorization/credential fields; the partial file was promoted, and the artifact is not a reparse point.
- This exercises the stored-account listing, authenticated catalog code path, pinned-revision download, integrity verification, and credential-free response path. It does not prove access to a private/gated repository because the selected metadata asset is public. No Maya API/lifecycle, model/media, or CUDA operation occurred; keep the warm cap at 48 GB and defer CUDA research. Live handoff/restoration and media acceptance remain gated until Daniel confirms Drakula's Malkah API task is finished.
## Program Files Broker writable-root audit — 2026-12-08

- Source review confirms `BrokerWritableDataRoot` resolves an install below Program Files or Program Files (x86) to `MayaWinManager\UserData`; developer/custom writable installs keep the Manager root. `--hf-download`, Broker gallery/media-root commands, Broker build placement, and Worker Broker actions all use this resolver before writing assets, profiles, builds, or gallery data.
- The fresh-install bootstrap provisions that `UserData` directory and grants the current user's inheritable write access after validating the protected Manager path and rejecting reparse points. It uses a hidden one-time elevated helper; normal Manager/Broker work uses the provisioned writable directory.
- The existing offline `broker_paths_smoke` covers Program Files, x86 Program Files, and developer roots; the latest full 15-target offline suite passed in the previous checkpoint. This source/fixture audit found no HF asset path mismatch.
- No live Program Files installation was exercised. The Maya engine remains live and untouched; no Broker service, model/media, Hugging Face credential, or CUDA operation occurred in this audit. Preserve the 48 GB warm cap and keep CUDA research deferred. Live handoff/restoration/media acceptance remains gated until Daniel confirms the Malkah API task is finished.
## Offline Broker candidate verification — 2026-12-08

- All 15 offline Broker smoke targets passed at `builds/Broker/tests/offline-smokes-20261208-042840-201-86e181`. The fixtures use synthetic data and ephemeral loopback listeners; they did not contact Maya or start a media backend.
- Built isolated x64 candidate `builds/Broker/candidate-20261208-042939-116-e38b67/MayaBroker.exe` (1,184,768 bytes; SHA-256 `B41EFF6588BE2949B48632DC85F12DBFEF4C224DF26E08196577C691EFD52042`). PE checks passed; no browser runtime imports; production was not replaced or launched.
- Post-check: Maya Win-Manager PID 12812, Maya engine PID 27580, and listener `0.0.0.0:8082` PID 380 remain present; no MayaBroker process. No Maya API/lifecycle, model, media, Hugging Face, or CUDA operation occurred.
- Preserve `MAYA_DS4_WARM_CAP_GB=48`. Daniel's prior 72 GB failure is a CUDA-related observation, not an independently verified Maya or CUDA diagnosis; defer the research. Live Broker handoff/restoration, media acceptance, and visual Manager acceptance remain gated until Daniel confirms Drakula's Malkah API task is finished.
## CUDA host-pinning research and offline candidate — 2026-12-08

- All 15 offline Broker smokes passed at `builds/Broker/tests/offline-smokes-20261208-044514-783-80c050`; fixtures used synthetic data and loopback-only traffic.
- Candidate-only build passed x64 PE and no-browser-runtime checks: `builds/Broker/candidate-20261208-044815-342-d6ee40/MayaBroker.exe`, 1,184,768 bytes, SHA-256 `B6693921F0C18D30CC75967AA338645B4EB80D1F0F06A9F6155D364E51102F5E`. Production Broker was not replaced or launched.
- Source trace: `MAYA_DS4_WARM_CAP_GB` resolves to the CPU-lane expert-copy budget. With `--mmap-experts off`, copied experts are separately offered to `cudaHostRegister`; the failure branch unregisters successful partial pins and continues through staging. Thus a host-pin ceiling is plausible, but a registration failure alone is not proof of the reported crash's cause.
- Research references: [NVIDIA's Windows host-pinning discussion](https://forums.developer.nvidia.com/t/change-limit-of-50-for-cudahostalloc-pinned-memory-on-windows-10-11/228235), [Project Maya issue #147](https://github.com/mw00/project-maya/issues/147), and [Strata PR #4860](https://www.stratat.com/de/pulls/4860). The Strata change is a prototype; applicability to this exact Maya build is unverified.
- Keep `MAYA_DS4_WARM_CAP_GB=48`. Need the exact failure log plus Windows commit/pagefile evidence before attributing the 72 GB crash to a specific CUDA/OS limit. No engine/API, model, media, or CUDA operation occurred; live acceptance remains gated on confirmation that Drakula's Malkah task is finished.
## Current Manager and media runtime verification — 2026-12-08

- All five native Manager regression fixtures passed at `builds/native-regressions/run-20261208-045458-097-0bf86e`.
- Isolated v0.0.5 Manager/Worker candidates built at `builds/WinManager/.build-20261208-065559-236-6e20a7`; both are x64 and have no browser-runtime imports. Manager SHA-256 `1EB9E32FEE70A5DB2BC9BBFA8075A6439F8457ABDBF02ACE5A529E68C39B26AC`; Worker SHA-256 `7B523F13DDA5A795CA557A6369DBB7435BDFA66468B3AB449B247E98E2ADE1CA`. Production files were not replaced or launched.
- `build-media.ps1 -PreflightOnly` passed: CUDA Toolkit 12.8, nvcc, CMake, Visual Studio x64, SM 89, and 450 GiB free. The existing pinned stable-diffusion.cpp server is x64 and its SHA-256 matches the local build manifest; it was not started.
- Read-only runtime inventory: MayaNative PID 12812, maya-ds4 PID 27580, port 8082 owned by PID 380; no MayaBroker or sd-server process. No Maya API, model, media, or CUDA execution occurred. Live Broker handoff/restoration and media acceptance remain gated until Daniel confirms the active Malkah task is finished.

## Candidate-only native Broker rebuild — 2026-12-08

- Built the current native Broker source without replacing or launching production: `builds/Broker/candidate-20261208-093504-320-7dab76/MayaBroker.exe` (x64, 1,184,768 bytes; SHA-256 `36EC1B5DBDB4EC282F747ADB590608828EFDC2DA9FE5F4C50A3544F17A8F9A0C`). The build's PE checks passed for x64 and no browser-runtime imports.
- Maya's read-only status check during this turn showed an active request and an empty queue. No Maya API request, Broker service start, engine lifecycle, model/media operation, Hugging Face credential access, or CUDA action was performed. The open Win-Manager instance and Maya runtime were left untouched.
- This checkpoint verifies compilation only. Live handoff/restoration, model/media generation and playback, and Manager gallery acceptance remain gated until Daniel confirms Drakula's active Malkah API task is finished.

## Manual Maya v1.2.7 update and live chat cancellation — 2026-12-08

- [x] Verified the official v1.2.7 release: v1.2.6 fails to compile Qwen4-35B-A3B on Windows with NVIDIA; v1.2.7 fixes the MSVC/NVCC incompatibility. The maintainer's manual path is `git pull`, then `START-MAYA.bat`; the model is not downloaded again.
- [x] The local Maya checkout's `VERSION`, `v1.2.7` tag, and `HEAD` agree at commit `b416f306a0f9167db85a8420e43949cfa6317080`. The running model process is `maya-ds4.exe`; no engine lifecycle action was taken.
- [x] Added an isolated loopback regression that keeps SSE open, captures its resumable job ID, sends that ID to `/v1/strata/cancel`, and verifies the client closes its stream after a positive cancellation response.
- [x] Reproduced that the previous direct 8 KB `WinHttpReadData` read withheld the short SSE event while the response stayed open. `MayaHttp::Stream` now waits for available response bytes with WinHTTP before reading a bounded buffer, preserving short live chunks.
- [x] Targeted x64 `chat_stream_tests` build and loopback fixture passed at `builds/native-regressions/chat-cancel-fixed-20261208T095803505Z-5b8c33`; `git diff --check` passed.
- [ ] Live Manager Stop/Escape cancellation, Maya/Broker lifecycle, and model/media acceptance remain gated until Daniel confirms Drakula's Malkah API task is finished. No Maya API, model, media, or engine test was run.
## Current-tree offline Broker suite and candidate — 2026-12-08

- [x] All 15 current Broker offline smoke targets passed at `builds/Broker/tests/offline-smokes-20261208-100425-664-1bcadb`. Tests covered synthetic media catalog/selection, gallery safety, Hugging Face policy and integrity, MCP cancellation, HTTP and SSE proxy streaming, and lifecycle policy. No Maya API, account credential, model, or media runtime was accessed.
- [x] Built the current native Broker as an isolated x64 candidate at `builds/Broker/candidate-20261208-100520-267-f922f1/MayaBroker.exe` (1,184,768 bytes; SHA-256 `DF32AAA462C8AFA70F066CCDDEE40E213AA92C8C86AB7E9E70D641B07DF75816`). PE checks passed for x64 and no browser-runtime imports. Production Broker was not replaced or started.
- [x] `git diff --check` passed; Git emitted only existing line-ending normalization warnings.
- [ ] Live Manager cancellation, Maya/Broker selection and handoff, model restoration, actual media generation/playback, and gallery/vision acceptance remain gated until Daniel confirms Drakula's active Malkah API task is finished.
## Current-tree Win-Manager candidate after SSE fix — 2026-12-08

- [x] Built the current Manager and Worker as isolated x64 candidates at `builds/WinManager/.build-20261208-120657-979-bb0042`; PE checks confirmed both are x64 with no browser-runtime imports. Manager: 2,882,560 bytes, SHA-256 `B43EC92721C309A654839E6850098B5AB18B8BB825EEA70C7E0334C41713C810`; Worker: 972,288 bytes, SHA-256 `9192347E07AB5BA773A7A01A1A658267AEE708E0197E42D4C59F001C9F2CC580`.
- [x] This links the WinHttpQueryDataAvailable chat-stream change into the actual native Manager build. The dedicated loopback stream/cancel fixture passed in the prior checkpoint.
- [ ] The candidate was not installed or launched; production binaries and the open Manager were left unchanged. No Maya API, Broker service, model, or media runtime was invoked. Live acceptance remains gated until Daniel confirms Drakula's active Malkah API task is finished.
## Stop/Escape job-ID snapshot consistency — 2026-12-08

- [x] Stop/Escape now snapshots the resumable job ID, awaiting-ID state, and request profile together under `g_jobIdMutex`. Stream arming, initial state reset, ID publication, and stream completion/error reset use the same lock.
- [x] Extended the cancellation fixture to assert both the waiting state and the published-ID state. The focused x64 loopback `chat_stream_tests` passed at `builds/native-regressions/chat-stop-snapshot-20261208T102544157Z-43d4c8`.
- [x] Built an isolated v0.0.5 x64 Manager/Worker candidate at `builds/WinManager/candidate-chat-stop-snapshot-20261208T102620391Z-a05b05/.build-20261208-122620-747-2b25cd`. Manager: 2,882,560 bytes, SHA-256 `43062C88A507B4F45B20039B6EE0F3EBEFED284580B39A47556EB7BA3927AA99`; Worker: 972,288 bytes, SHA-256 `EDFD182863538B07C33189E9D0A280B5E96B7E809B6AFF50D2EC36ACCDF806B6`. PE checks passed for x64 and no browser-runtime imports. CandidateOnly did not replace or launch production binaries.
- [x] Diagnosed the first broad-suite failure: the runner nested `TEMP` beneath the deep run output path, and the archive-update fixture exceeded Win32 path length while creating its staging tree. The runner now uses a unique, shorter `builds/native-test-temp-*` root.
- [x] `git diff --check` passed with existing line-ending normalization warnings.
- [x] Maya v1.2.7 remains maintainer-directed manual update (`git pull`, then `START-MAYA.bat`); no Maya update/start was performed here. Live engine/Broker/model/media acceptance remains gated until Daniel confirms Drakula's Malkah API task is finished.
## Full offline acceptance rerun — 2026-12-08

- [x] Updated the remaining `NativeChatArmStream` settings-flow fixture caller to pass the shared job-ID mutex.
- [x] All five native Win-Manager regression fixtures passed at `builds/native-regressions/full-short-temp-20261208T104137549Z-0ff133/run-20261208-104137-837-10f305`.
- [x] All 15 Broker offline smoke targets passed at `builds/Broker/tests/offline-smokes-current-20261208T104309578Z-64cb7d/offline-smokes-20261208-104309-865-c17916`.
- [x] Built the current Broker candidate at `builds/Broker/current-candidate-20261208T104436036Z-bf080c/candidate-20261208-104436-316-bb37ab/MayaBroker.exe` (x64, 1,184,768 bytes; SHA-256 `E0189B8AB9A13AC1FEBCF57B2EF8BA2AA03444C55734118EC3289B5B6B7F9D40`). Candidate-only build and `--version` check passed; production Broker was not replaced or started.
- [ ] Maya/Broker lifecycle handoff, model restoration, actual image/video generation and playback, authenticated large/private HF transfer, and Manager gallery/vision acceptance remain gated until Daniel confirms Drakula's active Malkah API task is finished.

## MCP media-result payload verification — 2026-12-08

- [x] Extracted MCP media-result formatting into `Broker/src/media_tool_result.h` so the production response path can be exercised offline. Small still images are read through a handle opened with `FILE_FLAG_OPEN_REPARSE_POINT`; inline embedding is limited to 12 MiB and requires the opened file size to match gallery metadata. Video remains a typed gallery resource link. Invalid Host values fall back to loopback.
- [x] Added `media_tool_result_smoke.cpp` and wired it into the offline suite. It checks JSON-RPC identity, Base64 image bytes, vision-review text, structured metadata, video resource links, unsafe paths, size mismatch, oversized image fallback, and Host fallback.
- [x] The first focused run exposed a real Base64 padding loss caused by trimming one character based on an incorrect terminator assumption. Fixed the length handling; the focused smoke and all 16 offline Broker targets now pass at `builds/Broker/tests/media-result-full-20261208T111245Z-4cc9ac/offline-smokes-20261208-111246-018-f7df61`.
- [x] Built isolated x64 candidate `builds/Broker/media-result-candidate-20261208T111406Z-4df52e/candidate-20261208-111406-481-5dfaa8/MayaBroker.exe` (1,187,328 bytes; SHA-256 `ED4228176279E5C8119A11D5EB0DC62B76CA414AB64F8023971B883C09BFB188`). PE checks passed; no browser runtime imports. Production Broker was not replaced or launched.
- [x] Read-only Maya check: `VERSION`, `HEAD`, and tag `v1.2.7` agree at `b416f306a0f9167db85a8420e43949cfa6317080`; `/health` reports engine `1.2.7`, Abliterated profile, `images: true`, and `max_context: 272000`. No Maya update or lifecycle action was required or performed. Maya and Win-Manager remain running; no MayaBroker process is running.
- [ ] Maya currently converts MCP image blocks to text instead of passing pixels into the same agent turn. Broker supplies a separate local vision review and keeps the original in its gallery; true same-turn pixels are not proven. Live Broker handoff/restoration, real media generation/playback, authenticated HF transfer, and visual Manager gallery acceptance remain gated until Daniel confirms Drakula's Malkah task is finished.

## Shared Base64 correctness for vision review — 2026-12-08

- [x] Source review found the same off-by-one padding loss in Maya Broker's still-image and AVI-frame vision requests: both removed one character from the `CryptBinaryToStringA` result unconditionally. These paths now share `BrokerBase64Encode`, which trims only an actual trailing NUL. The existing MCP media-result fixture asserts the padded PNG Base64 exactly, covering the shared encoder.
- [x] All 16 offline Broker targets passed at `builds/Broker/tests/shared-base64-20261208T112357Z-bfd64c/offline-smokes-20261208-112357-305-cce079`.
- [x] Isolated x64 candidate `builds/Broker/shared-base64-candidate-20261208T112500Z-7aa519/candidate-20261208-112500-882-bd101f/MayaBroker.exe` passed PE and no-browser-runtime checks (1,186,304 bytes; SHA-256 `256E8D2EE994E544C74ABCEFD05E9AD83C67528070598F11973B98159A5C9A9B`). Production Broker was not replaced or launched.
- [ ] This validates encoding and compilation only. No generated image/video was submitted to Maya; live vision, Broker handoff/restoration, gallery playback, HF transfer, and visual acceptance remain gated until Daniel confirms the active Malkah task is finished.

## Synthetic Maya vision-handoff contract — 2026-12-08

- [x] Added a `MayaControl` configuration-injection constructor so the mock can use an in-memory synthetic profile and never read Windows Credential Manager.
- [x] Added `maya_vision_handoff_smoke.cpp`: it starts an ephemeral loopback mock API, sends synthetic still-image and AVI-frame review requests through the production `MayaControl` path, and verifies the exact padded Base64 payloads, local Authorization header, selected model, and response parsing. No external API or live Maya listener is used.
- [x] All 17 Broker offline smoke targets passed at `builds/Broker/tests/continuation-20261208T114615Z-6a765610/offline-smokes-20261208-114615-474-dd773b`.
- [x] Built isolated x64 candidate `builds/Broker/verification-20261208T114731Z-8547822e/candidate-20261208-114731-580-15ce67/MayaBroker.exe` (1,186,816 bytes; SHA-256 `E33C54A36755354721E2A018F9063108DAF830C252A6380EB90064F42D99E0CB`). PE checks passed; no browser-runtime imports. Production Broker was not replaced or started.
- [x] The targeted vision smoke passed in isolation at `builds/Broker/tests/maya-vision-handoff-20261208T113614Z-60cace37`; SHA-256 of the test executable is `F4C364D0E16B1AB467FAF42078C7D2F53461D4F2CFF4F2BA769177B6BFAA057E`. The first wrapper's optional `Get-FileHash` reporting step was unavailable in the installed PowerShell environment; the test's own exit status was successful and the hash was verified with .NET.
- [x] Maya PID `27152` and Win-Manager PID `22392` were unchanged before and after the checks; no Maya API, model inference, media backend, or Broker process was started.
- [ ] Live vision review, Broker lifecycle handoff/restoration, model or media inference, and gallery playback remain gated until Daniel confirms Drakula's active Malkah API task is finished.

## Current offline Broker acceptance — 2026-12-09

- [x] All 17 current offline Broker smoke targets passed at `builds/Broker/tests/offline-smokes-20261209-073447-278-688407`, including path/reparse protection, Hugging Face account/redirect/integrity policy, proxy streaming, MCP cancellation, media selection, gallery artifact handling, and synthetic vision handoff. No Maya model or media backend was started.
- [x] Built the current native x64 candidate at `builds/Broker/candidate-20261209-073546-349-7c7368/MayaBroker.exe` (1,187,840 bytes; SHA-256 `19C622BC45041879C204151C8DA236F87A0FDC5BEB429CEB0BD70F25DB670851`). PE checks and the candidate's `--version` check passed. The production Broker binary was not replaced or started.
- [ ] Live Maya/Broker lifecycle restoration, model-state preservation, authenticated HF transfer, actual media creation/playback, and gallery/vision acceptance remain open. Do not run these until Daniel confirms Drakula's active Malkah API task is finished.

## Current-tree candidate and selected offline checks — 2026-12-10

- [x] The current Broker source compiled as an isolated x64 candidate at `builds/Broker/candidate-20261210-165645-030-f138c1/MayaBroker.exe` (1,189,376 bytes; SHA-256 `167E90DC228FA3D754BB0E7CCCF87B5A47036DABECA18895B22BC59E6F4C7C7F`). PE checks passed for x64 and no browser-runtime imports; `--version` returned 0.0.1/x64. The production Broker was not replaced or launched.
- [x] Nine selected offline fixtures passed at `builds/Broker/tests/nonmedia-smokes-20261210-165918-237-967b6`: Hugging Face account/asset policy, download-response shape, integrity and LFS OID, loopback HTTP server, Broker policy, loopback proxy streaming, and Manager UI midcheck. The asset/policy fixtures include synthetic media classification and lease rules; no model, media backend, Maya API, credentials, external HF request, or CUDA operation was used.
- [ ] Current process inventory showed Maya engine PID 27152; no Manager, Worker, Broker, or media-server process was present. No Maya lifecycle action or inference was performed. Live handoff/restoration, real media generation/playback, authenticated large/private HF transfer, and Manager visual acceptance remained gated until Daniel confirms Drakula's active Malkah API task is finished.

## Offline Broker acceptance and canonical candidate — 2026-12-10

- [x] All 17 offline Broker smoke targets passed at `builds/Broker/tests/offline-smokes-20261210-184720-111-342a4f`.
- [x] Rebuilt the x64 Broker candidate and refreshed the canonical development binary at `builds/Broker/MayaBroker.exe`; SHA-256 `6CC4C2D286E3F50A4D657249205EAF76B2FA20E5DB8A8A432434F7937986F061`. Its `--version` check passed. The Broker service was not started.
- [x] Daniel confirmed Drakula's Malkah API task is finished. This clears the external-workload gate for live acceptance.
- [ ] Continue live Broker/Maya handoff, model-state restoration, media generation/playback, Hugging Face transfer, and gallery/vision acceptance through Win-Manager, recording each result before marking it complete.

## Live media and Hugging Face acceptance - 2026-12-11

- [x] All 17 offline Broker smoke targets passed at builds/Broker/tests/offline-smokes-20261211-112632-035-6b84bd. Coverage includes Hugging Face policies and integrity, download response, MCP cancellation, gallery artifacts, vision handoff, media selection, and result payloads.
- [x] The bounded live acceptance completed one native MCP Stable Diffusion image handoff. The request and MCP result returned without error; Maya unload and the media process were observed; no cancellation was sent. GPU use fell from 14,597 MiB to a 955 MiB minimum during media work, then returned to 14,633 MiB. The same Abliterated DeepSeek model returned idle, queue 0, Broker ready, and media lease false.
- [x] One new 512x512 image was added to the gallery and visually inspected: Broker/gallery/artifact-EFA2716932A14DCDA6A7004846C7624C.png, SHA256 104dc0b654286246a57eee675be659c6e3622552754644b85af023fd72d481c1. The gallery count increased from 15 to 16.
- [x] The user-authorized HF integration test enumerated 275 repositories, resolved a pinned repository revision, and downloaded taesd_decoder.safetensors (2,450,590 bytes). Its SHA256 matched the Hub metadata and local sidecar. The credential itself was not exposed.
- [x] Live read-only status after the test: Maya 1.2.11, model deepseek-v4.1-flash-abliterated, images true, busy false, queue 0; Broker state ready, media_lease false.
- [ ] Maya's measured working set rose from about 5.1 GiB before the handoff to about 54.3 GiB after restore; a later sample was about 53.9 GiB with about 52 GiB physical memory available. This may reflect cache warming, but the cause is unverified. Keep current runtime configuration and investigate from logs/config before changing the warm cap.
- [ ] Manager gallery visual review and video playback remain open. No Manager window was present during this check, and Computer Use could not access Explorer to reopen it. Do not stop or restart Maya/Broker for these checks.

## Current-tree offline Broker recheck - 2026-12-11

- [x] Re-ran all 17 offline smoke targets against the current Broker sources at `builds/Broker/tests/offline-smokes-20261211-132401-639-973c79`. Coverage passed for reparse-safe paths, HF account/redirect and asset policy, download response and integrity, loopback HTTP, MCP cancellation, gallery image/video metadata, media selection/results, vision payloads, and Broker policy. Credential-store mutation was not enabled.
- [x] Post-run read-only check confirmed Maya PID 16268 is healthy and idle on v1.2.11 with `deepseek-v4.1-flash-abliterated`; Broker PIDs 30244 and 37024 remained present. No Maya or Broker process was stopped, restarted, or sent a request by this offline suite.
- [ ] Live Broker handoff, artifact and Hugging Face checks remain passed as recorded above. Visual gallery review and video playback through Maya Win-Manager remain unverified while the Manager UI cannot be opened through Computer Use.

## Current-tree live media regression - 2026-12-11

- [x] Re-ran the bounded live MCP image handoff against the current Broker runtime using `live_media_memory_acceptance.ps1 -RunLiveMediaTest -Steps 8`. Maya was idle and loaded at preflight. The Broker request returned without error or cancellation, and the script observed both Maya unloading and the media backend running.
- [x] Maya was restored with the same `deepseek-v4.1-flash-abliterated` model, Maya 1.2.11, images enabled, 272K context, queue 0, Broker `ready`, and no media lease. Maya PID changed from 16268 to 27692 as expected during the authorized unload/reload; Broker PIDs 30244 and 37024 stayed unchanged.
- [x] System GPU memory fell from 14,574 MiB to 887 MiB during the handoff (13,687 MiB drop), then returned to 14,479 MiB. Maya working set measured 55,161 MiB before and 55,087 MiB after; WDDM did not expose per-process GPU memory. Physical RAM available measured 52,062 MiB before, 51,477 MiB minimum during, and 51,718 MiB after.
- [x] Gallery count increased from 16 to 17. New artifact `Broker/gallery/artifact-34A0BBE23D3C4B408451E38E5790EB1B.png` is 512x512, 332,557 bytes, SHA-256 `4eeb1175a4c7e17e19d271cf18930ced45f074482e76fc03010f5ed226568fd3`; its JSON metadata is present. The run log is under `builds/Broker/tests/live-current-20261211T173620674Z`.
- The parent wrapper printed a spurious error after the acceptance script had passed because it checked `$LASTEXITCODE` for a PowerShell script. The saved report and independent post-run API/process checks confirm the live test passed; this did not affect Maya/Broker restoration or the artifact.
- [ ] Visual inspection of the gallery and video playback through the Manager remain open. No Manager process is currently running.

## Current-tree offline Broker recheck — 2026-12-13

- [x] All 17 offline smoke targets passed against the current Broker sources at `builds/Broker/tests/offline-current-508de3f0/offline-smokes-20261213-063003-297-aef350`, including AVI frame parsing, reparse-safe paths, HF policy/integrity/response, HTTP/MCP cancellation, gallery artifacts, media selection/results, vision handoff, and policy checks. No credential-store mutation or media backend was used.
- [x] Read-only runtime checks after the suite show Maya 1.2.11 with `deepseek-v4.1-flash-abliterated`, 272K context, vision enabled, idle state, active 0, queued 0; Broker is ready with no media lease. Maya PID 10784, Broker PIDs 30244/37024, and listener `0.0.0.0:8082` remain present. The suite did not stop, restart, or send a request to Maya/Broker.
- [ ] Rebuild the current Broker source as an isolated x64 candidate and verify it without replacing the running service. Live handoff/generation and gallery playback through the updated Manager remain open; the running Broker must stay untouched until a candidate acceptance path is chosen.

## Current-tree candidate and offline recheck — 2026-12-13 late

- [x] Built the latest Broker source as an isolated x64 candidate at `builds/Broker/current-20261213/candidate-20261213-192456-996-4113e3/MayaBroker.exe`. The build passed PE checks for x64 and no browser-runtime imports; `--version` returned 0.0.1/x64. SHA-256: `67E90D7C807A8F5539BC7139D81F0663352005696C54F37EAAF45DA061BCAADF`. Authenticode status is `NotSigned`. Production Broker was not replaced.
- [x] All 17 offline smoke targets passed against the current sources at `builds/Broker/tests/current-20261213/offline-smokes-20261213-192557-053-a4ff29`. Tests used synthetic fixtures only; no Maya API, media backend, external HF request, or credential-store mutation was used.
- [x] After the build and suite, Maya PID 10784 and Broker PIDs 30244/37024 remained present; Maya's `0.0.0.0:8082` listener remains owned by Broker PID 37024.
- [ ] Live candidate activation, gallery visual inspection, and video playback remain open. No Manager window is running; do not disturb the current Maya/Broker runtime for this offline checkpoint.

## Current-tree offline Broker acceptance — 2026-12-14

- [x] All 17 offline smoke targets passed at `builds/Broker/tests/current-goal-20261214/offline-smokes-20261214-023128-084-da26ea`, covering AVI parsing, reparse-safe paths, HF policy/integrity/download responses, loopback HTTP, MCP cancellation, gallery artifacts, media selection/results, vision handoff, and policy.
- [x] Built the current x64 candidate at `builds/Broker/current-goal-candidate-20261214/candidate-20261214-023300-063-5c4587/MayaBroker.exe` (1,189,888 bytes; SHA-256 `CB47FA1A067AA18542F4E2502BE7DCA63B074FAD36C95474441515A33CA75328`). PE checks, no-browser-runtime imports, and `--version` passed; production Broker was not replaced or started.
- [x] Maya PID 2672 and the `0.0.0.0:8082` listener owner PID 37696 remained present after the offline suite/build. No Maya request or lifecycle action was issued.
- [ ] Live Broker start and media handoff/restoration through Win-Manager, gallery image/video playback, and visual inspection of the current Manager candidate remain open. Do not start Broker directly or disturb Maya while the Manager launch is pending.
## Current continuation offline acceptance — 2026-12-14

- [x] Re-ran all 17 offline Broker smoke targets at `builds/Broker/tests/current-goal-followup-20261214/offline-smokes-20261214-103110-692-45fa01`; all passed. Tests used synthetic fixtures and did not start Maya, Broker, ComfyUI, or a model backend.
- [ ] Live Broker activation, Maya unload/restore, model-context handoff, artifact generation, authenticated HF download, and gallery image/video review remain open. They must be triggered through Win-Manager; direct Broker startup is not accepted.
- [ ] Current UI control failed with `GetCursorPos: Access is denied` after selecting the single Manager window. Keep existing Maya/Manager processes unchanged until UI control is available.

## Current signed candidate and offline recheck — 2026-12-14

- [x] All 17 current offline Broker smoke targets passed against the working tree at `builds/Broker/tests/continuation-safe-20261214/offline-smokes-20261214-110038-801-e46e5a`. Fixtures were synthetic; they did not start Maya, Broker, ComfyUI, or a model backend.
- [x] Compiled the current Broker sources as an isolated x64 candidate at `builds/Broker/current-source-signed-candidate-20261214-110419-474-af970e/MayaBroker.exe` (1,193,264 bytes; SHA-256 `0CCDEC8AC0754269FA7062E568C18C8F223E56AA9FB2CB453FC9F396D247B248`). PE checks confirmed x64 and no browser-runtime imports. Authenticode verified as `CN=Maya Win-Manager Local Publisher`.
- [x] Did not execute the candidate, replace the production Broker, or send a request to Maya. The latest candidate mode in `Broker/build.ps1` runs `MayaBroker.exe --version`; this candidate was compiled and signature-checked without that invocation to keep Broker startup confined to Win-Manager.
- [ ] Current signed Manager and Maya 8082 listener were preserved. Live Broker activation/handoff, model restoration, real artifact creation, HF transfer, and gallery playback remain open; current desktop input still returns `GetCursorPos: Access is denied`.

## Resumed current-tree Broker verification — 2026-12-14

- [x] All 17 offline smoke targets passed against the current Broker sources at `builds/Broker/tests/goal-resume-20261214/offline-smokes-20261214-145859-644-4b8fc9`.
- [x] Built a signed x64 candidate at `builds/Broker/goal-resume-candidate-20261214/candidate-20261214-150137-240-eca7dc/MayaBroker.exe` (1,193,264 bytes; SHA-256 `D6F40C68918C4E176A46D610A790CF2F1E8D89A8869E02C87FEF2147CD249870`). Architecture, dependency, signature, and candidate version checks passed. Production Broker remains untouched.
- [x] Maya remains healthy on v1.2.16 with the Abliterated DeepSeek profile; PID 2672 and listener PID 37696 remain unchanged. No Maya API request was sent by this verification.
- [ ] No Win-Manager process is currently running, and Computer Use failed with `GetCursorPos: Access is denied`; live Broker handoff, artifact/HF transfer, model restoration, and gallery playback remain unverified. Keep live Broker startup confined to Win-Manager.

## Offline smoke refresh during Rev 4 continuation — 2026-12-14

- [x] All 17 offline Broker smoke targets passed against the current working tree at `builds/Broker/tests/offline-smokes-20261214-164627-195-23e7ad`. Coverage includes media selection and result payloads, artifact/gallery metadata and path safety, synthetic vision handoff, HF policy/integrity, MCP cancellation, and loopback HTTP/proxy behavior.
- [x] The fixtures used synthetic inputs and wrote only under the new smoke output directory. They did not start Maya, Maya Broker, ComfyUI, a model backend, or an external HF transfer.
- [ ] Live Broker activation through Win-Manager, Maya unload/restore, real media generation, authenticated HF transfer, and gallery playback remain unverified. Do not start Broker outside Win-Manager.

## Offline smoke and signed candidate check - 2026-12-15

- [x] All 17 offline smoke targets passed at builds/Broker/tests/offline-smokes-20261215-040547-436-62f36e; synthetic/local fixtures only, with no Maya or external HF request and no service startup.
- [x] Candidate builds/Broker/candidate-20261215-040730-638-d76c26/MayaBroker.exe is x64, 1,193,264 bytes, SHA-256 1FD598DE8F263C4C0C1F696341552DEDA2A0C1D51B070C09960068F5223F7D75, has no browser-runtime imports, and has a valid local publisher signature. Hidden --version self-test reported Broker 0.0.1 / x64 with exit code 0. The production Broker was not replaced.
- [x] Maya PID 2672, listener PID 37696, and the sole Rev 8 Manager PID 10804 were preserved; no Broker service or ComfyUI process remains.
- [ ] Live handoff/restoration, media generation, authenticated HF transfer, and gallery review still require the Manager workflow. No direct service start or Maya API request was made.

## Offline smoke refresh during current continuation — 2026-12-15

- [x] All 17 offline Broker smoke targets passed against the current working tree at `builds/Broker/tests/offline-smokes-20261215-052220-246-75bf23`.
- [x] Fixtures were synthetic/local. The suite did not contact Maya or Hugging Face, mutate Credential Manager, or start Maya, Broker, ComfyUI, or a model backend.
- [ ] Live handoff/restoration, media generation, authenticated HF transfer, and gallery playback remain open. Maya reported `is_processing: true` during this check, so no request-bearing test was sent.
