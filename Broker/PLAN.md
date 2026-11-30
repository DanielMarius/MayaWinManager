# Maya Broker plan

## Current status — 2026-11-30

- Native x64 Broker, MCP, media-tool, Hugging Face, gallery, and Win-Manager UI source is under this repository. Maya's upstream/browser code has not been changed.
- `Broker/build/MayaBroker.exe` was compiled from the current Broker sources (SHA-256 `49FF6312DFA9FAD1A92D80E419926D21B65C7652420CF0B5C1AF180602871EC4`, 1,057,280 bytes, x64; no browser-runtime imports); `--version`, `--mcp-tools`, and local Maya profile `--preflight` all passed. These checks did not contact the Maya API.
- The v0.0.3 Win-Manager and Worker compile as x64. The Manager's embedded manifest was extracted and verified as `asInvoker`; About & Updates is last in the navigation, and its update badge follows that button. The Manager is running as a standard-user process (PID 107940), with the Windows cursor reported visible while the Manager was foreground and the pointer inside its window.
- The local Maya source accepts `--mcp-config` and `--parent-pipe` in `serve/server.py`; the `maya.py` wrapper does not expose `--mcp-config`. Broker-only startup therefore launches the documented server entry point directly with the selected profile, while normal Maya startup remains unchanged. No Maya server or API was contacted.
- HF downloads require a user-selected media role and are stored below `Broker/assets/<role>/...`; the role is bound into resumable-download metadata. This category wiring is included in the successful native build. No Hub account or credential was read.
- `Broker/build-media.ps1 -PreflightOnly` passed: Git, CMake, CUDA `nvcc`, Visual Studio x64 tools and 454 GiB free on C: were found. Its path check now locates Maya-XS one directory above WinManager. The build script reuses an existing media server only when a manifest matches the pinned source revision and binary SHA-256. No source was cloned or compiled, `sd-server.exe` remains unbuilt, and no model/media file was downloaded or loaded.
- MCP calls now run on a bounded native stdio worker set so the bridge continues reading notifications during a tool call. `notifications/cancelled` is matched to the in-flight MCP ID, sent to the Broker, forwarded to the native media job-cancel endpoint, and held until the job reaches a terminal state; the Broker then stops only its owned media process and attempts to restore Maya. Compile and local CLI checks passed, but cancellation and restoration have not been runtime-tested.
- Maya's local MCP code reads its tool timeout from the run profile, not from the separate server-list config. Broker now creates a private copy of the selected profile under `Broker/runtime`, sets its `mcp.timeout_s` to at least three hours, and leaves the normal profile untouched. The bridge's WinHTTP receive timeout is also three hours; MCP response bodies are capped at 32 MiB so image blocks up to the existing 12 MiB artifact threshold fit. This config path has passed compile checks only; Maya was not started.
- No Broker service, media server, Maya API handoff, or image/video job was started. No model was downloaded or tested.
- Daniel confirmed Drakula's Malkah work had stopped and authorized testing on 2026-11-30. The test gate is lifted. Maya remains listening on port 8082 as elevated PID 67136; the standard-user Manager cannot terminate or replace that process. The Broker local profile preflight passed for `maya-ds4-abliterated.json` without contacting Maya. Broker lifecycle, media-runtime build, and media-generation tests remain unrun. No `MayaBroker.exe` or `sd-server.exe` process is running.

## Goal

Add an opt-in, native x64 C/C++ Broker to Maya Win-Manager. Normal Maya startup, the Maya browser application, and ordinary API use keep their current behavior when Broker is off. Broker manages Maya only; the media runtime is a separate native C++ component.

## Design decisions

1. **Keep the boundary at Win-Manager.** Put Broker code, project documentation, generated builds, and gallery metadata under this repository. Do not patch Maya's browser UI or engine source.
2. **Make the switch opt-in.** Win-Manager remains the ordinary Maya launcher by default. Enabling Broker runs dependency/profile checks, builds or locates its native components, then starts one Broker-owned Maya session using the selected profile.
3. **Keep a stable API address.** Broker owns the configured Maya API port and forwards normal Maya traffic to a private loopback Maya port. During a media lease, Broker gates model-loading and generation traffic so a second client cannot auto-load Maya into VRAM while the media backend is running. The gateway must cover streaming responses and preserve Maya's API/auth behavior before it is enabled for normal use.
4. **Use a native media engine.** Build pinned upstream `stable-diffusion.cpp` as `sd-server.exe` for recipes that the backend actually supports, including compatible diffusion safetensors, checkpoints, VAE, and LoRA components. The Broker starts a loopback-only process for a single media lease and stores successful output in the gallery. MCP calls remain synchronous, but the stdio bridge now forwards cancellation and the Broker calls the pinned server's native job-cancel endpoint; this path still needs runtime acceptance. Compatibility is recipe-specific: arbitrary safetensors do not become image/video models just because they are downloadable. Keep the build x64/CUDA with bounded compiler parallelism and no model loaded during compilation.
5. **Expose tools through Maya's own MCP support.** Maya supports `--mcp-config`; Broker starts the documented `serve/server.py` entry point only for its private session, with a generated config that starts the native `MayaBroker.exe --mcp-stdio` bridge. It passes a private copy of the selected run profile with `mcp.timeout_s` set to at least three hours; the user's normal profile and normal `maya.py` startup remain unchanged. The bridge calls Broker over loopback with a Credential Manager key and allows three hours for the bounded media job and Maya restoration. Bind Broker's public listener before starting Maya, because Maya initializes MCP and requests `tools/list` during startup. Maya releases its generation FIFO before running the MCP tool, so Broker can unload the model while Maya's API request remains open. Keep an idle check to refuse unrelated requests.
6. **Preserve chat text, rebuild KV.** Maya's built-in `run_with_mcp` loop keeps the message transcript in memory, appends the tool result, and runs the model again after Broker reloads it. The engine's in-memory KV cache is not exported, so prefill/context must be rebuilt. External MCP/API clients must preserve and replay their own history. Do not claim exact KV restoration.
7. **Protect assets and credentials.** Inventory existing local model directories without moving or deleting files. Add multiple Hugging Face account entries backed by Windows Credential Manager, with per-account tokens used only for Hub REST requests and never logged or written to repository JSON. Browse repository metadata first; download only user-selected, compatible files. Pin revisions, support resumable downloads, validate size/hash when Hub metadata provides them, and write to a temporary file before promoting it into the selected asset folder.
8. **Keep artifacts user-owned.** Store generated media and metadata under `WinManager\Broker\gallery`; show it in the native Win-Manager gallery. A vision-capable agent can inspect a result when its MCP/API client sends the artifact back as image input; the gallery itself does not make Maya's browser read local files.
9. **Treat Unsloth as a source, not a media format.** Broker may browse and download user-selected Hugging Face files, but a repository label or `.safetensors` extension does not establish media-backend compatibility. Use only model files listed by a compatible media recipe. Unsloth fine-tunes and exports must be classified by architecture and intended runtime before download or use; they are not automatically media checkpoints.
10. **Treat an Unsloth media recipe as a candidate until measured.** Unsloth's [Qwen-Image tutorial](https://unsloth.ai/docs/models/tutorials/qwen-image-2512/stable-diffusion.cpp) uses a Q4_K_M diffusion GGUF, a Qwen2.5-VL text-encoder GGUF, and a matching VAE safetensors file. However, upstream [issue #1385](https://github.com/leejet/stable-diffusion.cpp/issues/1385) reports Qwen-Image-2512 Q4_K_M degrading to black output on a ROCm build and remains open. Do not label that preset or quant as working by default. After Daniel releases the test gate, validate the pinned CUDA build with Q4_K_M plus the issue's Q5_0/Q8_0 comparison controls, the matching component files, and measured memory use before exposing a recommended preset.

## Work phases

### Phase 1 — source and contracts (implemented; static review continues)

- Map existing Win-Manager worker, Maya lifecycle, API client, local-data and native UI paths.
- Confirm Maya's local model-management, MCP and Responses behavior from source/docs without making calls to the running server.
- Record file ownership, process identity checks, HTTP streaming constraints, model compatibility and no-Python/no-Maya-source boundaries.

### Phase 2 — native Broker core (source present; native build and compile-only checks passed; runtime acceptance deferred)

- Add a small x64 Broker executable with an explicit state machine, single-instance ownership, status/diagnostic output and authenticated Manager IPC.
- Reuse the existing Maya process identity checks and model unload/load endpoints. Broker mode starts Maya's documented `serve/server.py` entry point with the unchanged selected profile plus `--mcp-config`; it does not patch Maya's profile or upstream source. Default Start remains on `maya.py`.
- The Broker-owned server receives `--parent-pipe`; stopping Broker closes that pipe and lets Maya finish server shutdown before process-identity-checked fallback termination. The public listener starts first to serve MCP initialization, then gates ordinary API calls until Maya is ready.
- Implement and compile the API gateway before wiring any live engine to it. Add bounded request bodies/queues, streaming passthrough, auth-header forwarding and fail-closed behavior.

### Phase 3 — media tool and assets (source present; native media build and runtime checks deferred)

- Provide `media_catalog` and `media_generation` MCP contracts, input validation, safe paths, gallery metadata, and artifact links. Maya's current MCP adapter converts image blocks into a text note rather than vision input. The native gallery can display the output; an external vision-capable agent can fetch and attach it in a later request. Direct visual handoff into Maya's own chat needs an upstream change and stays out of scope.
- The MCP call is synchronous and has no progress UI. Cancellation is now wired from Maya's stdio notification through the Broker to the media job, with cleanup/reload fallback; this has only passed compile and local CLI checks and remains unverified at runtime.
- Add a native `stable-diffusion.cpp` dependency preflight/build or verified binary acquisition path. Keep media-model weights outside Git and preserve existing local files.
- Add multi-account Hugging Face credentials, repo/file catalog, gated-access errors, resumable selected downloads, compatibility recipes and per-file verification.

### Phase 4 — Win-Manager UX (source present; Manager and worker compile-only checks passed)

- Add a Broker page with Enable/Disable, dependency/build preflight, lifecycle status, selected profile/model, GPU lease status, account/model asset controls, active job and a native image/video gallery.
- Lock ordinary Start/Stop/Restart, Update, and profile selection while the Broker's local ownership mutex exists; refuse conflicting worker actions with a direct explanation.
- Add image attachment/vision handoff affordances for agents without changing Maya's browser app.

### Phase 5 — checks and acceptance (split by safety boundary)

- While Drakula is active: source review, compile-only Broker/Manager checks, media build-script syntax parsing, and static/API contract checks. Do not contact Maya for a lifecycle operation, start the Broker, or launch the media backend.
- After Daniel confirms Drakula is finished: opt-in runtime preflight, Maya unload/reload and API proxy checks, one media smoke job, artifact/gallery check, vision round-trip and measured VRAM/RAM release. Do not spend the authorized test disk space until this phase.
- Leave Broker disabled and Maya running in the user's chosen normal state at the end unless Daniel explicitly asks to activate Broker.

## Acceptance criteria

- Broker is a native Windows x64 executable; no Python process is used for Broker or image/video inference.
- Broker-off startup and Maya's browser source remain unchanged. Broker mode uses upstream `--mcp-config` support and the normal public API address.
- Maya's own web chat can discover Broker MCP tools after startup; tool invocation, transcript continuation and model reload remain subject to the deferred runtime test.
- Broker cannot stop or control a Maya process it cannot positively identify as its own session.
- All normal API calls continue through the same public address while Broker is enabled; generation/model-load requests cannot bypass a media lease through the old Maya port. This needs streaming, auth, CORS, and route-by-route runtime validation before enabling Broker for normal work.
- Media catalog and generation are exposed over MCP; jobs return an artifact path and metadata, and the native gallery displays produced images/videos.
- MCP tool calls use a Broker-only profile timeout of at least three hours; cancellation is correlated by request ID and reaches the media job-cancel endpoint. The Broker waits for terminal cancellation and restores Maya's previous loaded state or fails closed. These runtime behaviors still require live tests before release.
- Local assets are discovered in place; HF secrets stay in Windows Credential Manager; selected downloads are validated and resumable.
- HF model files are placed in an explicit `stable-diffusion.cpp` search directory (for example `diffusion_models`, `text_encoders`, or `vae`) instead of only an HF repository-named folder. A correct folder does not imply that a recipe supports the file.
- Build/static checks pass before any live test. Live acceptance is deferred until Daniel confirms Drakula's Malkah API task has completed.

## Known risks to resolve before runtime tests

- Maya unload/reload drops in-memory KV state. Maya's own MCP loop retains text and re-prefills; external clients must replay their transcript. Exact KV restore is not available through Maya's public API.
- Maya's MCP tool-result adapter does not pass returned image pixels into the vision encoder. Generated artifacts are visible in Win-Manager's gallery and can be fetched by an external vision-capable agent, but Maya's own web chat cannot inspect the pixels without an upstream change.
- Broker mode bypasses the `maya.py` wrapper only to pass Maya's documented `--mcp-config` option to `serve/server.py`. Keep it aligned with upstream launcher flags; model-specific launch migrations/calibrations need explicit preflight and runtime verification before using this path generally.
- The public Broker MCP/API endpoint currently uses HTTP. A bearer credential on an unencrypted LAN connection can be observed by a network peer; restrict use to a trusted LAN or add TLS before exposing it to untrusted networks.
- The API gateway must correctly stream SSE and preserve auth/CORS/headers without exposing Maya's private upstream port. This has not been verified end-to-end; do not enable Broker for normal work until that runtime check passes.
- The native media runtime has not been compiled or launched. CUDA/toolchain compatibility, per-recipe file compatibility, process shutdown, and actual VRAM/RAM release remain unknown.
- Media generation remains synchronous. The private profile and WinHTTP bridge each allow three hours, above the backend's two-hour job cap, and the bridge forwards cancellation to the native job endpoint. Cancellation timing, server shutdown, model reload, profile-copy behavior, and client timeout behavior are not runtime-verified.
- `stable-diffusion.cpp` supports model families and components through recipes, but support changes upstream; record a pinned upstream revision and validate each recipe before showing it as compatible.
- Upstream has published parser vulnerabilities in both its safetensors loader and legacy PyTorch checkpoint parsing. The media backend must use a revision at or beyond the published fixes (`master-764-e22272e` for safetensors offsets and `master-584-0a7ae07` for checkpoint parsing); never pin an older tag. Default downloads to safetensors and do not auto-load legacy `.ckpt`/`.pt` files or `.imatrix` data from an untrusted repo.
- Hugging Face may redirect large objects through Xet/CDN hosts. The downloader must follow HTTPS redirects safely and use the Hub-provided metadata rather than assuming one storage backend.
- Maya's built-in MCP loop invokes tools between engine-generation rounds. The engine FIFO/status is released at that boundary, then the tool result is appended to the in-memory transcript and Maya runs the next generation round. The HTTP chat request remains open while the tool runs. The stdio bridge currently handles calls synchronously and does not process cancellation while waiting; cancellation must be implemented and verified before long jobs are considered production-ready.
