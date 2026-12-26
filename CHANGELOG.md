# Maya Win-Manager changelog

## 0.0.11 Rev 3 — Dev

- Keep Android steering controls above the composer and account for system bars and the keyboard.
- Expand isolated Android acceptance coverage for streaming, editable follow-ups, stop, inline questions and interruption.
- Verify archive backups and recheck source changes after waiting for idle, before stopping Maya. Add a regression for changes during the wait.

## 0.0.11 Rev 2 — Dev

- Stage and verify Maya update backups before stopping an owned, idle engine. Restore the previous source on a failed startup and offer Revert last update in About and Updates for a verified checkpoint.
- Keep chat tool activity and thoughts within the assistant message. Reveal icon actions below each message and add editable steer, queue and direct follow-ups.
- Show paired Android devices, revoke individual credentials and pair again. Add a collapsible mobile menu, compact composer, voice, stop and bounded file attachments.
- Add matching-version Android update discovery and a signed APK release workflow. The workflow requires Android signing secrets.

## 0.0.11 Rev 1 — Dev

- Recover clean three-way Maya updates when Git cannot apply the indexed patch, preserving and verifying both the working files and staged changes.
- Check the saved index before updating and retain backups and the original stash if recovery cannot be verified.

## 0.0.11 — Dev

- Separate user and agent conversation cards, improve color selection and expose message copy, branching and recorded metrics.
- Move capability import to the top of Plugins/Skills and clarify card actions.
- Add persistent per-chat goals with bounded continuation, status and evidence, plus transcript-preserving compaction and its count.
- Simplify release channels to Main and Dev and document numeric versioning.

## 0.0.10 Rev 45 - Agent personalization and build storage

- Store generated builds in a configurable external location. Publish verified signed binaries into the Manager working directory and preserve build migration manifests.
- Align chat messages by participant and add separate persistent card colors under Chat Defaults.
- Move Broker under Settings. Add editable, deletable agent memories and an editable SOUL.md identity.
- Show four rows per Plugins/Skills page and expose native lifecycle hooks, tool mappings and recent activity.

## 0.0.10 Rev 44 - Legacy build retention

- Retire old named Manager executables in mixed legacy build folders while preserving other files.

## 0.0.10 Rev 43 - Build storage maintenance

- Retain the ten newest complete Manager builds after successful builds. Protect active processes and unrecognized output.
- Remove old verified compiler objects from generated build output. Preview with tools/build-retention.ps1 before applying.

## 0.0.10 Rev 42 - Agent continuity and storage

- Continue productive tool rounds without a fixed turn or web-search budget. Stop repeated identical failures and respect explicit single-search requests.
- Preserve model-required reasoning across tool rounds. Migrate encrypted agent data to the writable LocalLow folder without replacing the original.


## Rev 41 production publication

- Publish the locally signed Manager, Worker and Mobile Bridge beside the source in the main WinManager directory. Verify the SHA-256 hashes and Authenticode signatures before launch.
- Keep Maya Engine running independently. The launchable file is WinManager/MayaNative.exe.

## 0.0.10 Rev 41 - Explicit remote locale check

- Complete a directly requested SSH locale check without an extra prompt when the target and read-only command match the user request. Other commands retain their existing approval policy.

## 0.0.10 Rev 40 - Explicit SSH setup

- A direct request to use ssh_connect for the exact named host authorizes setup when the credential is already stored. Missing passwords are collected locally. Other calls retain the configured access policy.

## 0.0.10 Rev 39 - SSH full access

- Honor the selected Full access mode for SSH setup when a local credential is already saved. Normal mode and missing credentials still prompt locally.

## 0.0.10 Rev 38 - SSH agent routing

- Route SSH setup independently of web search settings and preserve Rev 37 SSH improvements.

## 0.0.10 Rev 37 - OS-aware SSH and LAN diagnostics

- Make SSH setup and execution available to Maya Agent without a preconfigured host. Collect passwords locally through a masked Windows prompt, create a dedicated key and verify passwordless login.
- Detect the remote operating system before running commands and preserve existing authorized keys. Support hostnames and non-default SSH ports.
- Add a remote operating system skill and independent ChatGPT exit diagnostics.

## 0.0.10 Rev 36 - Remote SSH authentication

- Add password authentication through Windows Credential Manager and a signed hidden OpenSSH askpass worker.
- Support optional Linux sudo and Windows PowerShell SSH commands with host-key verification.

## 0.0.10 Rev 35 - Video vision and agent tools

- Add timestamped FFmpeg frame sampling for videos attached to chat or selected from a workspace. Frame analysis requires a vision-capable model and does not analyze audio.
- Detect FFmpeg and ffprobe or install the pinned, SHA-256 verified CPU package in the video plugin directory. Configure an alternate binary folder in Maya Vision settings.
- Bound decoder RAM and CPU, disable hardware decoding and leave the Maya engine running.
- Add system metrics, process listing, approved Maya lifecycle actions, key-authenticated SSH, configured private HTTP and local encrypted semantic indexing.
- Add durable read-only scheduled workspace jobs with results, cancellation and recurring intervals. Jobs run while Manager is open and resume after restart. Agents can append bounded notes without changing runner state.
- Add approved, event-driven local workspace log watches with bounded event history and notifications. Watches end when Manager closes.
- Cover tool validation, local HTTP, encrypted indexing, scheduled jobs, log watches and video sampling with native regression fixtures.

## 0.0.10 Rev 33 - Maya update file collisions

- Recognize tracked case-only renames on Windows during Maya update preflight.
- Preserve and verify conflicting local files before applying a release, and retain backups for recovery.
- Report planned local-file backups in update details and block unsafe paths or directory conflicts.
- Recover ordinary source-content conflicts by retaining the original files and Git stash, installing the release versions for those files, and listing them in preflight.


## 0.0.10 Rev 32 - Android diagnostics and voice

- Record HTTP status, frame counts, and time to first content in redacted Android diagnostics.
- Keep Send disabled while voice is recording or transcribing so the draft can be reviewed and cleared after sending.
- Verify rejected credentials and diagnostic redaction in Android acceptance tests.
- Record redacted uncaught exceptions and, on Android 11 or later, relevant prior process exits. Test crash reporting in a separate app process.
- Accept a reused empty conversation when creating a chat from Android.

## 0.0.10 Rev 31 - Workspace and web tools

- Install the Android Rev 31 debug build with the existing pairing retained. Verify authenticated streaming and diagnostic export on the A51.
- Add approved, read-only SQLite queries for checkpointed workspace databases.
- Fetch up to three public HTTPS pages concurrently, retaining individual failures.
- Read text from local PNG, JPEG and BMP images through Windows OCR.
- Transcribe approved local PCM WAV files using the configured Whisper installation.
- Add opt-in semantic indexing and search using Hugging Face embeddings. Store each index encrypted with Windows DPAPI.
- Verify the live agent's SQLite, parallel web fetch, image OCR, local speech transcription and opt-in semantic search tools against synthetic fixtures. Verify the framed scanner on the A51.
- Resolve spreadsheet shared strings and report cell addresses and numeric values. Parse UTF-8 CSV fields, including quoted values.

## 0.0.10 Rev 30 - Android live chat and agent tools

- Open the live stream from the send acknowledgement, follow the newest message, and preserve unsent drafts on failure.
- Keep Android diagnostics locally and export a redacted report. Improve the QR scanner frame and retain the Maya-branded Windows QR.
- Expand workspace document reading to PDF with Windows OCR fallback and Office XML text; add recurring reminders and configured messaging tools.
- Add an optional isolated signed-in browser profile for authenticated browsing. Provider credentials and browser sign-in are configured separately.
## 0.0.10 Rev 29 - Android chat and agent tools

- Format assistant messages on Android, preserve the reading position, and add a jump-to-latest control.
- Add workspace document tools, recurring local reminders, and configurable Slack, Discord and Telegram sending.
- Add an opt-in, separate signed-in browser profile. Configure it under Web research settings and close the sign-in browser before agent use.
- Retain Rev 28 encrypted streaming, pairing QR branding, and redacted Android diagnostic export.

## 0.0.10 Rev 28 - Android live chat and diagnostics

- Stream incremental chat text and reasoning over the authenticated, pinned TLS LAN bridge.
- Keep the latest messages in view, distinguish chat participants, and export redacted Android diagnostics.
- Add a Maya icon to the Windows pairing QR and a framed Android scanner.

## 0.0.10 Rev 27 - Android pairing

- Keep the mobile bridge pipe open until its reply is read, and handle startup notifications from older Managers.
- Reset failed pairing state and show the bridge error. Enable the QR button after pairing is ready.
- Check reply acknowledgements in the mobile protocol and desktop fixtures.
- Normalize integrity labels on verified locally signed executables during builds to keep Android pairing available in Low-integrity workspaces.

## 0.0.10 Rev 26 - Daniel Talk capability audit

- Report registered tools and setup limits directly in Chat, including empty workspaces, optional Outlook, local memory and screenshots.
- Verify the actual capability response and streamed tool handoff with isolated Qwen4 and native desktop fixtures.
- Record LAN pairing, settings and expandable activity validation in the repair plan.

## 0.0.10 Rev 25 - Weather placeholder validation

- Reject generic weather locations such as "each city" before requesting geocoding.

## 0.0.10 Rev 24 - Multiple weather lookups

- Keep weather available for additional cities and durations in the same turn. Reject repeated identical successful lookups and use their existing results.

## 0.0.10 Rev 23 - Fast forecast answers

- Render straightforward, verified Open-Meteo forecasts directly to avoid an extra model pass. Preserve the tool record and source attribution. More complex requests still use model synthesis.

## 0.0.10 Rev 22 - Weather location validation

- Parse the requested city independently of the forecast duration. Reject incomplete locations and require an exact Open-Meteo place match, including the country when supplied.

## 0.0.10 Rev 21 - Individual plugin tools

- Add individual Web, GitHub and Hugging Face tool switches inside their plugin cards.
- Use green and yellow plugin switch outlines and exclude disabled tools from agent schemas.

## 0.0.10 Rev 20 - Model detail readability

- Wrap model details within the window, use the interface font and keep list measurement consistent.

## 0.0.10 Rev 19 - Model detail text

- Preserve line breaks in Overview, Engine and Storage reports in the Windows model panel.

## 0.0.10 Rev 18 - Model card spacing

- Separate model settings summaries from card actions at the native display scale.

## 0.0.10 Rev 17 - Model card actions

- Add model settings summaries and direct Switch, Details, Engine settings, Storage, Delete, Monitor and Load/Unload actions where applicable.
- Scroll installed model cards beneath the fixed header and support keyboard selection of card actions.

## 0.0.10 Rev 16 - Model action visibility

- Keep the Switch action visible on eligible model cards during background refreshes. The action still respects the existing busy and restart guards.

## 0.0.10 Rev 15 - Grouped catalog and Instant companion

- Group web, GitHub and Hugging Face tools into independently controlled cards. Show green enabled and yellow disabled borders with native icons.
- Discover descriptions, skills and optional approved HTTP MCP connectors from the separate MayaPluginCatalog repository.
- Add Switch to installed model cards using the existing confirmation and restart workflow.
- Add optional CPU-only Instant companion setup using Qwen3 4B, companion thinking settings and a handoff to the main model. The setup verifies pinned downloads.
- Mark Companion and Android as experimental. Preserve the existing Maya runtime while validating the Manager.

## 0.0.10 Rev 14 - Companion conversation and rendering

- Add optional local Kokoro neural speech with distinct voices, sentence-streamed playback, a Windows voice fallback and a hash-verified installer.
- Add opt-in, turn-based voice conversation with silence detection, local Whisper transcription and automatic listening after playback. New companion chats use low reasoning effort and conversational prompts.
- Keep the desktop character anchored while its joints move. Show controls on hover and animate the activity badge.
- Give the companion a dedicated chat with styled speaker headings and preserve its scroll position while reading. Fix hidden transcript redraws that could paint over other pages.
- Document Windows GPU memory accounting and the available ChatGPT crash evidence. Live microphone, perceived voice quality and full visual acceptance still require a human listening check.

## 0.0.10 Rev 13 - Companion chat and voice feedback

- Keep the mini chat inside the companion's monitor when opening or reopening it.
- Show a live microphone level meter in mini chat and report the observed Agent stage in the companion window.

## 0.0.10 Rev 12 - Desktop companions and secure mobile pairing

- Add a visual picker for ten desktop companions, with transparent portraits, gentle movement, a working indicator and a tray wake menu. Speech uses installed Windows voices.
- Add opt-in idle companion tasks and show observed Agent stages and elapsed time in Chat. Keep Whisper configuration in Chat defaults.
- Add Android QR pairing with strict endpoint validation and pinned TLS, Mobile navigation and release links. The iOS page is a placeholder.
- Verify the native regressions, the native-to-Android QR round trip, the Android debug build and the signed Windows candidate. Maya v1.2.32 was checked with two answer lanes.

## 0.0.10 Rev 11 - Companion personas and mobile navigation

- Add ten selectable desktop personas with transparent portraits, movement, activity indicators, speech and a tray menu. The mini chat retains its draft when hidden.
- Add opt-in scheduled companion prompts while the Manager is open and the PC is idle. Tasks use normal Agent permissions.
- Add a Mobile page with Android pairing by short-lived QR code, channel links and an iOS placeholder. Android still authenticates the pinned TLS connection.
- Move local Whisper configuration to Chat defaults. Show live Agent activity while requests run.

## 0.0.10 Rev 10 - Android pairing and packaging

- Keep the previous pairing until a replacement is authenticated and saved. Keep errors visible through status refreshes and resume dictation after permission is granted.
- Show GPU and system memory readings from the actual Maya telemetry fields on Android. Avoid attributing aggregate readings to individual GPUs when several are present.
- Add the Maya launcher icon and a signature-verifying Android build script. Release builds require an explicit signing keystore.
- Exercise the production pairing UI, failed re-pairing, Keystore, chat, paging, virtual AudioRecord and a synthetic audio bridge in an isolated emulator. Physical phone microphone testing remains pending.

## 0.0.10 Rev 9 - Local microphone check

- Add a bounded native recorder probe. Windows microphone capture produced live level events and reached the configured Whisper process. The probe retains no audio or transcript.

## 0.0.10 Rev 9 - Physical pairing verification

- Add a headless, test-only Android instrumentation check for Keystore persistence, pinned TLS, authentication, chat paging, sending and the audio bridge.
- Verify it on the A51 against the Windows bridge and a test chat fixture. The production app's visual setup and live microphone remain unverified.

## 0.0.10 Rev 8 - Immediate companion switches

- Apply and save both directions of the companion switches immediately. Re-enabling the companion now restores its floating window without requiring Save.
- Verify a live Agent chat with web search, page fetch and weather tools. The Android 0.0.10 APK was installed on the A51; physical pairing and microphone testing remain pending.
- Verify the native transcription pipe with official Whisper.cpp b5907 and its base model using a public speech recording. The local runtime stays outside Git.

## 0.0.10 Rev 7 - Navigation and companion reliability

- Separate sidebar control IDs from Start and Stop. Verify the originating control before navigating.
- Expand the floating companion into a chat with a draft, send, microphone, full-chat and close controls. Closing it saves the draft and turns off floating mode.
- Record Maya API and engine process exits and reachability changes in a local diagnostics log accessible from Monitor.
- Update Maya through Win-Manager while preserving the three local engine UI changes. Maya v1.2.30 is running after the update.

## 0.0.10 Rev 6 - Android chat and tool controls

- Add individual switches for all 31 public GitHub and Hugging Face tools. Disabled tools are not offered to Maya Agent.
- Page long messages and thoughts over the paired connection without truncating them. Detect changes while loading additional pages.
- Add an isolated Android device test for Keystore persistence, pinned TLS, chat input, message paging and the voice bridge. Verify the test bridge's process ownership and TLS package hash.
- Verify public catalog tools, web search, page fetch, weather and image search against live services. Keep the Maya Engine and active workflows untouched during these tests.

## 0.0.10 Rev 5 - Streamed tool round trip

- Add an isolated HTTP/SSE regression that reconstructs a streamed workspace tool call, executes it against a fixture, and verifies the result reaches the next model request.
- Check forced tool selection, matching call IDs, final streaming and path traversal rejection without contacting Maya Engine.
- Share Android TLS pinning with a Java integration test against the actual isolated bridge, including incorrect pins and unauthenticated requests.
- Add a Maya Vision catalog switch for Agent attachments without changing engine capabilities or Maya-only chat.

## 0.0.10 Rev 4 - Mobile interruption and follow-up

- Add Interrupt & send on Android. Stop the observed reply, wait for that turn to finish and send the follow-up with its attachment.
- Reject stale turn IDs and protect desktop drafts. Keep the mobile draft if the operation cannot complete.

## 0.0.10 Rev 3 - Companion and mobile skills

- Add an optional floating companion with live status, drag positioning, click to open Chat and right-click to hide.
- Preserve companion, voice and mobile preferences when saving Chat defaults.
- Show the plugin and skill catalog on paired Android devices. Allow existing skills to be toggled while the Manager is idle.

## 0.0.10 Rev 2 — Paired tool reviews

- Add an optional mobile review of pending tool requests. The paired device shows the complete arguments and can allow once or deny. Enable this separately in Companion settings.

## 0.0.10 Rev 1 — Isolated agent validation

- Add a repeatable Windows UI Automation test on a private desktop, keeping the user's desktop untouched. The test owns and bounds its child processes.
- Verify private browser navigation, screenshots, clicks and typing against public pages.

## 0.0.10 Rev 0 — Dev

- Add a Settings catalog for built-in plugins, configured MCP connectors and 36 new portable skills. Enable capabilities individually and inspect their permissions and instructions.
- Add 31 read-only GitHub and Hugging Face catalog tools, with fixed HTTPS hosts, validated arguments and bounded results.
- Add opt-in, individually approved search and reading of exported EML mail in the selected workspace.
- Add an optional named chat companion with response styles and explicit quick actions.
- Add local Whisper dictation with a live microphone level display. Configure a separate whisper-cli executable and model in Companion settings.
- Add an opt-in encrypted Android pairing bridge and native Android client. Pair with the displayed certificate fingerprint and one-time code to browse history and thoughts, change chat reasoning, inspect models, monitor and usage, send messages, interrupt a reply, share images and dictate using the PC's Whisper installation.
- Bundle the pinned Bouncy Castle TLS library in the signed mobile bridge and include its license.
- Add isolated native, voice pipe and TLS pairing tests. Physical microphone, Android device and live-model validation remain separate checks.

## 0.0.9 Rev 1 — Dev

- Include starter Agent skills in future portable ZIPs and verify their presence in CI. The published 0.0.9 and 1.0.9 ZIPs omit them. The installers include them.

## 0.0.9 Rev 0 — Dev

- Adopt numeric-only release tags and separate channel metadata. Dev builds show the revision in the window title, while Main hides it.
- Select updates by numeric version range and prerelease status. Preserve Authenticode verification before opening installers.
- Document independent status, local signing, unsigned CI packages, Windows warnings and the branch promotion workflow. Publish the shared project wiki on GitHub and Gitea.

Use About and updates to inspect the selected channel. An unsigned CI installer cannot pass the local signature check. Build and sign locally as described in the README.
### v0.0.8-dev Rev 80 — Graceful Maya stop

- Ask the verified Maya server to unload its model before stopping it, allowing non-ablated context slots to finish writing. Refuse to stop a busy or unverified server.
- Verify a Manager-controlled restart on Windows. The engine wrote two slots and reused 5,336 tokens from disk on the next non-ablated turn. Restore the original ablation default after the test. All 14 native regression groups passed.
- DeepSeek deliberately does not save ablated conversation slots. The chat transcript remains available for replay.

- Verify live GPU Broker image handoff and restoration through Win-Manager. A non-ablated turn reused 11,553 saved tokens. Ablated requests still skip saved slots.
- Repeated counting tests measured 31.28 and 19.68 tok/s at 16 threads and 32.94 and 17.80 tok/s at 20. Both preserved the requested sequence. Keep 20 threads while recording the variability.

### v0.0.8-dev Rev 79 — Image chat and Windows tools

- Display image search results and Broker artifacts in chat, preserve attribution and support images in subsequent vision requests. Enable Broker MCP tools in Chat defaults to use them.
- Fix Windows test fixture creation and remove obsolete Win-Control references from the worker path. All 14 native regression groups passed.
- Verify a live GPU-generated image and its visual description through Win-Manager. One comparable prompt measured 18.04 tok/s on automatic threads, 31.28 at 16, 32.94 at 20, and 16.40 at 12. All four outputs contained 1-200 in order. Results vary by workload.

### v0.0.8-dev Rev 77 — Parallel search result limits

- Reserve space for every query in a batch so a long response cannot hide later sources or failures. Preserve UTF-8 and the 24 KiB response limit.
- Add a regression for long Unicode results and partial failures. Verify live search, fetch, weather and concurrent news queries.
- Verify 19 offline Broker targets and an isolated real CPU SD 1.5 handoff. Build a locally signed x64 candidate. Deployment and visual confirmation remain pending.


### v0.0.8-dev Rev 76 — Broker continuity

- Explain that DeepSeek skips saved-slot reuse for ablated requests. Show disk retention as conditional and clarify the transcript replay fallback.
- Extend the isolated Broker handoff fixture to preserve an initially unloaded Maya model.
- Verify the signed build and isolated real CPU media handoff. Live GPU handoff remains unverified.

### v0.0.8-dev Rev 75 — Broker profile compatibility

- Accept null optional environment and MCP settings in Maya profiles when preparing the Broker copy.
- Restore Medium integrity on the three verified local executables after Windows classified their inherited Low labels as Internet Zone. The Documents tree and Windows security policies were left unchanged. Future newly created files may inherit the Low label again.

### v0.0.8-dev Rev 74 — Local Maya profile follow-up

- Preserve DSpark and `MAYA_DS4_SLOT_KEEP=1` in the local 1214 profile for its next launch. The current running engine was left unchanged, so DSpark startup remains unverified.

### v0.0.8-dev Rev 74 — Installed model details

- Count Qwen files and DeepSeek weight shards from their configured locations. Show catalog-matched sources and separate source and setup lines on installed model cards.
- Install the Qwen4 35B A3B UD-Q8_K_XL profile and signed CUDA engine locally without changing the running DeepSeek model.

### v0.0.8-dev Rev 73 — Gallery preview

- Fix gallery image sizing and clipping on narrow windows and while scrolling.

### v0.0.8-dev Rev 72 — Saved chat tool order

- Render saved tool summaries at their recorded positions before the final answer, matching the live transcript.
- Handle incomplete UTF-8 offsets in saved tool records without breaking the chat view.

### v0.0.8-dev Rev 71 — Broker startup trust

- Reject an untrusted media runtime before Broker takes over Maya. Report the runtime as ready only when its local signature verifies.
- Add an offline regression for rejected media runtimes and verify live multi-source Agent research.


### v0.0.8-dev Rev 70 — Trusted media runtime

- Check the native media server's local Authenticode signature before the Broker can unload Maya. Sign and verify newly built media runtimes.
- Verify Maya v1.2.21, the signed Manager and Broker, native regressions, offline Broker tests and isolated real CPU image generation. Live GPU handoff remains unverified.
- A locally trusted self-signed certificate can still show Windows' Open File warning.

### v0.0.8-dev Rev 69 — Completed transcript rendering

- Repaint the transcript once after final Markdown formatting to clear stale pixels from the streamed answer.
- Verify the signed build with a fresh image response and confirm that the image preview and answer render once.
- Verify Broker prerequisites in the Manager and run a real CPU SD 1.5 generation against an isolated mock Maya service. Gallery, fixture vision, streamed continuation and restoration passed; the live GPU handoff was not exercised.

### v0.0.8-dev Rev 68 — Managed update recovery

- Restore Maya after a partial shutdown failure when no verified Maya processes or occupied port remain. Avoid starting a second instance when ownership or port status is uncertain.
- Update Maya to v1.2.21 through Win-Manager and verify the loaded 1214 model and idle API.
- Verify offline Broker smoke tests and native service integration with a mock Maya runtime. Live GPU handoff remains pending.

### v0.0.8-dev Rev 67 — Official release lookup

- Resolve a specific Project Maya release through the upstream GitHub Releases API and verify the returned tag and URL.
- Verify live web search and fetch, parallel research and a two-day weather forecast.

### v0.0.8-dev Rev 66 — Shutdown race

- Wait for verified Windows Maya processes to finish exiting in ownership order. Keep genuine access failures visible.

### v0.0.8-dev Rev 65 — Post-update chat recovery

- Keep read-only health checks out of the foreground job slot so Chat remains usable after a managed update.
- Rev 64 fixes a race when a verified Maya child exits during shutdown. The managed update to Maya v1.2.20 then completed with the 1214 model loaded and vision enabled.

### v0.0.8-dev Rev 63 — Startup and tool routing

- Wait for a loaded model before reporting Start or Restart complete, with an elapsed-time indicator during startup.
- Keep transient health responses from marking a starting or updating model ready.
- Honor explicit requests to avoid tools, including omitting tool schemas for that turn.
- Route explicit web searches ahead of weather forecasts and avoid treating technical temperature or weather-balloon questions as forecasts.
- Distinguish concrete search instructions from questions about available tools.
- Verify the signed build, isolated update and lifecycle fixtures, and live search and no-tool chat. Maya v1.2.19 remains loaded with the 1214 model.
- Verify the configured Hugging Face account can list repositories and download a small public safetensors file with a matching Git blob digest and size. A gated Llama file returned HTTP 403; private repository access remains unverified.

### v0.0.8-dev Rev 62 — Windows automation verification

- Add an optional interactive regression fixture for Windows accessibility actions.
- Widen the Windows controls toggle and include HRESULT details in automation errors.
- Run the optional Windows UI Automation regression fixture in an interactive session, with bounded retries for window initialization.

### v0.0.8-dev Rev 61 — Windows application controls

- Add optional Windows accessibility tools for listing windows, inspecting controls, invoking supported controls and setting text with approval.
- Verify target process and control identity before actions. Password controls are excluded.

### v0.0.8-dev Rev 60 — Interactive public pages

- Support scripts and public page assets in the private Agent browser.
- Restrict cross-origin data requests, frame navigation and unapproved form submissions.
- Repair isolated Worker lifecycle tests for Maya's private Python launcher and Windows Python redirector.

### v0.0.8-dev Rev 59 — Fast command output

- Capture the remaining workspace command output after process exit, including fast version checks.
- Add a regression test that runs a bounded Git version command and checks its output.

### v0.0.8-dev Rev 58 — Agent job recovery

- Process additional registered tool calls in order when Maya emits more than one, with individual approvals.
- Avoid resuming an individual engine job as a complete native Agent turn after a tool failure.

### v0.0.8-dev Rev 57 — Ordered coding tools

- Accept a required first tool call followed by additional registered calls, while validating and approving each action in order.
- Add regression coverage for models that emit multiple tool calls despite parallel calls being disabled.

### v0.0.8-dev Rev 56 — Search and fetch ordering

- Start explicit search-then-fetch requests with web_search.
- Preserve explicit web_fetch selection for page-reading requests that mention current facts.

### v0.0.8-dev Rev 55 — MCP test stability

- Read accepted local HTTP fixture connections in blocking mode and report failures for diagnosis.
- Verify explicit page fetching, batched search and approved workspace code creation in the signed Manager.

### v0.0.8-dev Rev 54 — Explicit page fetching

- Honor explicit web_fetch requests ahead of the generic public-page browser reader.
- Add regression coverage for the requested URL and the no-fetch directive.

### v0.0.8-dev Rev 53 — Explicit search batches

- Recognize requests for two or three named searches in a batch and run the queries concurrently.
- Show the individual query subjects in compact tool cards.

### v0.0.8-dev Rev 52 — Readable browser results

- Display browser snapshots as readable page text and numbered interactive elements in expanded tool details.
- Preserve the original result for the Agent and fall back to it when a snapshot cannot be decoded.

### v0.0.8-dev Rev 51 — Chat transcript visibility

- Keep saved conversations visible when opening them from an empty chat.
- Restore transcript visibility after re-enabling redraw so tool disclosures remain available.

### v0.0.8-dev Rev 50 — Reliable Chat tool disclosure

- Open and close tool details from the transcript hit area, including after streamed text has shifted Rich Edit link ranges.
- Prevent a single click from toggling the same tool twice.

### v0.0.8-dev Rev 49 — Chat tool summaries and engine verification

- Keep browser and search results in expandable tool details instead of showing raw JSON in collapsed Chat cards.
- Label browser actions clearly and show the destination for navigation.
- Verify Maya v1.2.19 against the upstream release and confirm the selected model is loaded.

### v0.0.8-dev Rev 48 — Maya update and native Agent tools

- Start and verify the loaded model after Manager-led Maya updates, including when Maya was initially stopped. Preserve local changes and report startup failures.
- Improve current web search, source fetching and bounded tool follow-up. Add a private Agent browser with navigation, snapshots, approved clicks and typing, and vision screenshots.
- Show the interactive browser tools in the Agent plugin catalog.
- Keep the Manager UI native. The optional browser needs WebView2 Runtime and blocks page scripts, downloads and pop-ups.
- Verify 14 native regression groups, the isolated Worker update fixture, live search, browser interactions and real Manager chat. Maya v1.2.19 is running with the selected model loaded.


### v0.0.8-dev Rev 42 — Maya startup and native Agent reliability

- Fixed Manager updates started with Maya offline so they start Maya and verify the loaded model after updating. The Manager still preserves source changes and backups.
- Keep read-only health checks active during other jobs and connect to loopback without a proxy.
- Native Agent web searches accept multiple queries and fall back across providers. Tool errors return to the Agent for recovery. Added scoped workspace editing and approved, contained development commands.
- Verified 14 native regression groups and live search, weather and official release lookups. Maya v1.2.19 was rebuilt and loaded with the existing model.

### v0.0.8-dev Rev 41 — Broker integration tests

- Added an isolated, signed native Broker integration fixture with a scripted Maya HTTP engine. It verifies MCP generation, gallery integrity, fixture image handoff, streamed agent continuation, failure recovery and mock service restoration.
- The production Manager and Maya Engine were unchanged. Live GPU generation and a real Maya handoff still require separate acceptance.

Each section describes the user-facing changes in a tagged release and how to use them. The v0.0.1–v0.0.3 notes are reconstructed from signed tags and repository history.

### v0.0.8-dev Rev 40 — Composer control sizing

- Keep the reasoning label visible when changing effort levels and reserve a stable width for the selected model.

### v0.0.8-dev Rev 36–39 — Native Agent, Broker checks and model browsing

- Fixed page extraction for the native Agent's browser tool and verified a live web search and release-page read.
- Fixed Chat thought repainting after expand and hide. Checked the signed Manager's composer and attached a gallery image for Maya vision.
- Fixed direct Hugging Face repository browsing after viewing account models. File sizes now use readable units.
- Passed 14 native regression groups and 18 offline Broker targets, including a synthetic handoff and recovery fixture. Verified a bounded authenticated public-file download by SHA-256.
- Live GPU generation and a Maya service handoff remain pending. Maya Engine stayed running throughout this verification.

### v0.0.8-dev Rev 35 — Composer alignment and migration follow-up

- Aligned the native Chat header and composer layout; checked one-line and multiline drafts in the signed Manager. All 14 native regression groups passed.
- Restored and verified the pinned 1017 vision tower and corrected its pack reference. The static pack check passed; 1017 inference was not run.
- Reconfigured the relocated CMake build cache without changing the engine binary. The 1214 runtime remained active; the 17 offline Broker smoke targets passed.

### v0.0.8-dev Rev 34 — Maya root migration

- Rebased Maya profiles, private Python, launch scripts and WinManager update backups to `Documents\Maya`. Preserved the nested dev repository and legacy build artifacts.
- Migrated the per-user sign-in entry to the locally signed WinManager; automatic Maya startup remains off.
- Passed 14 native regression groups and 17 offline Broker smoke targets from the new root.

- Started Maya 1.2.18 with DeepSeek 1214 through the signed Manager and verified the new-root listener and idle health.
- Rebased private environment launchers. The older 1017 pack was not started; see Rev 35 for the restored vision reference and static check.

### v0.0.8-dev Rev 30 — Maya Web composer sizing

- Matched the native Chat composer more closely to Maya Web: 36px add/send controls and toolbar, 32px Thinking control, and a 36px one-line input with font-based row height.
- Kept a single Rich Edit composer and bottom dock. The compact one-row layout now remains available down to a 520px composer width; multiline text or attachments still expand the input above the anchored toolbar.
- Added width-boundary and input-fit assertions to the existing native Chat/composer regressions.
- All 14 native regression groups pass, and the live integrated C++ `web_search` returns the official Maya v1.2.19 release metadata.
- All 17 native Broker offline smoke targets pass using synthetic/local fixtures; no Maya/Broker service, ComfyUI, media backend, or HF transfer was started.
- Built a signed x64 candidate-only revision; both app executables validate under the local publisher certificate and contain the `asInvoker` manifest. Production files were left untouched; live visual acceptance remains pending.
- Inspected the Rev 8 recording: it shows window resizing, not typing. The composer stayed bottom-docked in sampled frames, but multiline growth and the current build still need live visual verification.
- Fresh read-only Maya/Windows snapshot: Maya experts use 103.21 GB RAM, 3.9 GB disk and 2.46 GB VRAM; its server is idle. Windows has 5.83 GiB physical available and 19.09 GiB commit headroom, so another 25 GB allocation is not currently available. Metrics report `dspark=false` / `Lookup` speculation despite the prior request to keep DSpark on; no change was made.

### v0.0.8-dev Rev 29 — Maya Web, native search and 1214 check

- Kept configured providers and keyless You.com MCP ahead of the Bing RSS and DuckDuckGo fallback providers. Live integrated search passed through You.com. Bing returned citations on some queries but irrelevant results for several realistic Maya/CUDA searches; DuckDuckGo returned HTTP 202 CAPTCHA.
- Confirmed the 1214 model was already installed and active at 262K context, vision on, refusal ablation on. A stateless request with ablate=true returned the requested exact text at 24.6 tok/s prefill and 12.4 tok/s decode. This checks request routing and generation, not a controlled refusal-quality comparison.
- Checked the local Maya Web page and model API, and verified the upstream v1.2.19 note is an unrelated GLM multi-NVIDIA Windows fix. Maya was not updated, stopped, or restarted.
- Measured about 6.36 GiB free physical RAM and 19.75 GiB commit headroom with Maya at approximately 106.97 GB working set / 123.85 GB private bytes. No memory, CUDA, page-file, model, or engine setting changed.
- Reviewed the Rev 8 composer recording: bottom docking survives the sampled resize changes, but multiline typing and row growth are not demonstrated. Visual acceptance remains open because desktop input access failed; no Manager candidate was launched.

### v0.0.8-dev Rev 28 — Built-in public page reader

- Added native browser_open for reading public HTTPS pages alongside the Maya Agent's native search and fetch tools. It cannot run page JavaScript, authenticate, click controls, or take screenshots.
- Recorded Maya Web model/settings behavior and the RAM/CUDA research checkpoint. Chat/composer and full interactive browser validation remained open.

### v0.0.8-dev Rev 27 — Maya Web/Chat follow-up

- Verified Maya v1.2.18 is both the installed engine and the latest official release. Its AMD Ryzen AI Max/Gorgon Halo Linux fix does not apply to this Windows RTX 4080. No Maya or model runtime action was performed; DeepSeek-V4.1-Flash-1214 was already installed and tested in Rev 26.
- Corrected the Rev 24 release summary: v1.2.18 is the Linux AMD DeepSeek expert-placement hotfix; v1.2.17 contains the 1214/refusal-ablation additions and NVIDIA DeepSeek prompt-read improvement. The v1.2.18 notes do not list a GLM-5.3-Flash Windows/NVIDIA speed fix.
- Checked the live Maya catalog API: it returns model-card fields including model name, provider, note/capabilities, size and install state. Win-Manager already reads `/api/catalog`; keep that as the source for model cards and download actions.
- Reaffirmed native C++ Maya Agent scope: no standalone DeepSeek Harness, Hermes or Drakula runtime. Interactive browser control and reliable end-to-end tool/search acceptance remain open.
- Read-only RAM evidence remains about 127.77 GiB total / 6.86 GiB available, with roughly 103.21 GB of model experts in RAM. No warm-cap, CUDA pinning, pagefile, Maya config or engine state was changed.
- Visual validation could not proceed: the screensaver remained visible and CUA returned `GetCursorPos: Access is denied` on Escape. No cursor movement, alternate input, Manager launch, production binary replacement or publish occurred.
- Composer/Chat, browser plugin and visual acceptance remain open. The signed Rev 26 candidate and 14 regression groups were verified before this checkpoint.
### v0.0.8-dev Rev 26 — Maya v1.2.18 status and Monitor parity

- Confirmed the installed engine and latest public release are both Maya 1.2.18. The release hotfix concerns DeepSeek expert placement on AMD Ryzen AI Max/Gorgon Halo under Linux and does not apply to this Windows RTX 4080. No Maya update or restart was performed.
- Updated native Monitor expert details to distinguish RAM experts computed on CPU from RAM experts fetched by GPU. Inkling 2 reports both lanes, and Hy4 uses its CPU counter. Null `engine` JSON is normalized before report formatting.
- Read-only live snapshot: DeepSeek-V4.1-Flash-1214 Maya-XS is loaded at 262,144 context with image input and refusal ablation on. Maya reports 103.21 GB of expert data in RAM, 3.9 GB disk-backed and 2.46 GB in VRAM; Windows reports 127.77 GiB total and 6.86 GiB free. No RAM, CUDA, pagefile, model, or Maya settings were changed.
- Resumed the native Chat/composer and in-process Maya Agent work. DeepSeek Harness and Hermes/Drakula remain architecture references; Win-Manager must not require or run their standalone applications. Composer behavior, live tool use, browser navigation and visual acceptance remain open.
- The earlier Chat `type_error.306` has not been reproduced or attributed; the Monitor null guard is not claimed as that Chat fix. No new Manager build was launched.

### v0.0.8-dev Rev 25 — 1214 validation and Maya Web/RAM review

- Confirmed the DeepSeek-V4.1-Flash-1214 Maya-XS IQ1_S shards are present and active at 262,144 context with image input and refusal ablation enabled. A stateless request with `ablate=true` returned the requested exact text at 24.5 tok/s prefill and 11.4 tok/s decode; the API returned to idle. No model or Maya setting was changed.
- Compared current Maya Web's Models cards, bottom-docked expanding composer, Monitor telemetry and Settings pages with the native Manager. Existing native catalog and telemetry features are present; the main agent capability gap is an integrated interactive browser plugin. The Maya Agent itself runs in native C++ against the selected local Maya model; separate Harness/Hermes/Drakula runtime installs are not required.
- Confirmed Maya 1.2.18 is both installed and the latest public release. The v1.2.18 hotfix targets AMD Ryzen AI Max/Gorgon Halo under Linux, not this Windows RTX 4080.
- Read live memory metrics: about 103.21 GB of DeepSeek experts in RAM, 3.9 GB disk-backed, 2.46 GB in VRAM, 14,467/15,013 CPU-lane experts resident, and about 6.9 GiB physical RAM available. No RAM/CUDA/pinning/pagefile settings were changed; forcing another 25 GB is unsafe with current headroom.
- Updated PLAN.md with the next work order: native browser plugin, Maya Web composer/chat parity, model catalog/provider details, and RAM work limited to safe research. Visual acceptance remains open.

### v0.0.8-dev Rev 24 — Chat follow behavior and DeepSeek 1214 check

- Checked DeepSeek-V4.1-Flash-1214 already installed and active in Maya 1.2.18 at 262,144 context. The profile has `ablate=true`; a request with `ablate=true` was accepted and metrics report `ablate=1` (`ablate_default=0` remains the engine fallback). Two repeated one-line arithmetic prompts returned `49343`, which is incorrect. A Max-reasoning request with explicit decomposition returned 49,403; 66 prompt tokens, 166 output tokens, 29.2 tok/s prefill, 12.0 tok/s decode, 16.1 seconds. A 96-token attempt was truncated before the final result. This is a limited smoke check, not a sustained benchmark or a controlled refusal-ablation test.
- Reviewed Maya Web Models, Monitor and Settings. The Web sidebar still shows a stale Abliterated/272K label, while `/health` and `/api/models` report 1214/262K; native UI should follow the API. Public v1.2.18 fixes DeepSeek expert placement on AMD Ryzen AI Max/Gorgon Halo Linux; it was not installed because this system already runs 1.2.18 and Maya must remain undisturbed.
- Fixed Chat auto-follow so a user's manual scroll-up pauses forced following, and thought expand/hide does not unexpectedly pull the transcript to the bottom. All 14 native regression groups pass at `builds/native-regressions/run-20261215-203252-997-eeab28`.
- Built candidate-only signed x64 Rev24 at `builds/WinManager/v0.0.8-dev-Rev24-chat-follow-final/.build-20261215-224012-896-c0f4ff`. MayaNative SHA-256: `F6F626117DDBBA681D49CF9D8554F6915EE584AC13E419D78E3696042E0B3AAE`; Worker SHA-256: `D4D61F7E637732558F45AE160FF74093FC9DBF1537A784C5965C0A9A64CE8B61`. Both signatures validate for the local Maya Win-Manager publisher and both manifests use `asInvoker`. Production binaries were not replaced.
- Visual launch was not completed: the screensaver was active and Computer Use returned `GetCursorPos: Access is denied` while sending Escape. No candidate was launched and no Run Anyway action was taken. Local signing alone does not guarantee SmartScreen reputation.
- Maya telemetry reports 103.21 GB of expert data in RAM, 3.9 GB disk-backed and 2.46 GB in VRAM; 14,467/15,013 CPU-lane experts are resident. A fresh Windows sample showed 7.33 GiB physically free, 148.07/167.77 GiB committed, and a fixed 40 GiB `C:\pagefile.sys` (3.84 GiB used). Maya logged pinned expert-cache failure and staged-transfer fallback. Current commit headroom is about 19.7 GiB, so another 25 GB allocation needs more commit capacity; a larger page file would not add physical RAM or remove the CUDA/Windows pin limit. No warm-cap, mmap, page-file or CUDA setting was changed.
- Maya Agent remains a native C++ implementation. DeepSeek Harness/Hermes/Drakula are architecture references; native interactive browser/plugin catalog work remains open and no separate harness runtime was installed or launched.
- The Rev 8 clip shows docking at several sizes but does not verify multiline growth/font scaling. Composer redesign and visual acceptance remain open.

### v0.0.8-dev Rev 23

- Centered the native Chat composer and capped it at Maya Web's 768 px desktop width; it still shrinks for narrow windows and keeps the existing single font-scaled editor, Thinking control and multiline growth.
- Replaced leftover user-visible “Harness” labels on tool cards and approval prompts with Maya Agent/Maya tool wording. Existing chat metadata remains readable.
- Reviewed the live Maya 1.2.18 Chat, Models and Settings pages and confirmed the selected local model/profile through read-only APIs. Maya was not changed.
- Source review confirms the native Maya Agent talks directly to Maya's local API; separate DeepSeek Harness/Hermes runtimes are not required or launched. Native interactive browser control remains planned and is not claimed complete.
- All 14 native regression groups pass at `builds/native-regressions/run-20261215-190802-487-737389`.
- Built a signed x64 candidate at `builds/WinManager/v0.0.8-dev-Rev23-composer-chat-parity/.build-20261215-210952-557-d90735`. MayaNative SHA-256: `EBBB65660AB2213EDB408ABAF52C571A03A2FAC235D2452DE2A5655DE42C9943`; Worker SHA-256: `B287782505310AA583F00840F686D09E3FE3680842914FE935369C6F9286DE94`. Both signatures validate for the trusted local publisher; both manifests request standard-user execution (`asInvoker`). Production binaries were not replaced.
- Current RAM sample: 127.8 GB visible, 8.6 GB available, 20.5 GB commit headroom, Maya process working set about 98.5 GB. Another 25 GB reservation is not available from current commit/physical headroom. No Maya/CUDA setting changed.
- Microsoft documents that self-signed certificates do not establish SmartScreen reputation. The local signatures are valid, but a first-run SmartScreen warning may still appear for a new binary. Visual launch/acceptance remains pending; no candidate has been launched.

### v0.0.8-dev Rev 22

- Successful tool answers now keep the streamed Chat transcript at completion instead of rebuilding the whole chat. Errors, stopped answers, and file attachments continue through the existing full recovery render.
- Tool-detail links keep the right assistant-message index after the answer is stored, so completed tool cards remain tied to the correct chat turn.
- Maya Web parity, integrated native Maya Agent tools, model cards, composer sizing, and RAM/CUDA analysis remain in the active acceptance plan. Maya Engine was not stopped, restarted, or reconfigured.
- All 14 native regression groups passed at `builds/native-regressions/v0.0.8-dev-Rev22-chat-tools/run-20261215-182609-211-14ba24`.
- Built a signed x64 candidate at `builds/WinManager/v0.0.8-dev-Rev22-chat-tools/.build-20261215-202752-618-d98860`. MayaNative SHA-256: `828218F4900D141D0FF9ACB117B3828FE0F0E1067DC3869C71166B517BB0589A`; Worker SHA-256: `79401AD95F068F7292862F6BCF33FA1A200822E482B2B90A3809F87FD87D5B80`. Both signatures are valid for `CN=Maya Win-Manager Local Publisher`; the embedded manifest requests standard-user execution (`asInvoker`).
- Current read-only RAM snapshot: 127.8 GB visible, 8.1 GB free, 20.1 GB commit headroom; Maya process working set about 99.7 GB. An extra 25 GB allocation is not safe with this snapshot. No RAM/CUDA/Maya setting was changed.
- The candidate has not yet been launched for visual acceptance. Maya Engine and API were not stopped, restarted, or reconfigured.
- Rechecked Maya's live v1.2.18 catalog and native data path: Maya exposes the current model offers at `/api/catalog`, and Win-Manager already draws those entries as dynamic cards. `/api/models` confirms 1214 is running and the other local profiles are inactive; the Maya Web sidebar's Abliterated/272K label is stale.
- Reviewed the public DeepSeek Harness and Hermes browser/tool architecture. The planned browser capability is a native C++ Maya Agent plugin with task-isolated sessions and explicit opt-in/approval, not a dependency on either standalone Harness application. Direct inspection of the private Malkah Drakula checkout remains pending; the Windows W: share has no matching local checkout and no remote session was started.

### v0.0.8-dev Rev 19

- GitHub repository searches now use the official public GitHub Search API first, with two bounded query variants and canonical `github.com` URL/relevance filtering. If that path is rate-limited or returns no relevant repository, the existing general-search providers run and report the GitHub lookup failure.
- Updated native search-client user-agent labels to `0.0.8-dev` and corrected the window revision from the stale Rev 16 label to Rev 19.
- Reviewed Daniel's Rev 8 resize recording: the old composer stayed docked but capped at about 920 px as the transcript widened. The current source removes that cap and has width-geometry regression coverage. The recording contains no typed draft, so multiline growth still needs live visual acceptance.
- All 14 native regression groups pass at `builds/native-regressions/run-20261215-050931-101-3f872e`. The live integrated lookup returned `https://github.com/DanielMarius/MayaWinManager` directly from GitHub's repository API.
- Built a signed x64 candidate at `builds/WinManager/.build-20261215-071133-701-50624b`. MayaNative SHA-256: `8A8696BEFD1E5143AD741FAE2C332918F92CCDA75AC2CCB5B9BE92084F46E6FA`; Worker SHA-256: `548E21B1C3FE81D22F9C33EAE61EC15E8A462E495662F59847ED6960448245E4`. Both signatures are valid for `CN=Maya Win-Manager Local Publisher`; x64/no-browser-runtime checks passed. Production files were not replaced and the candidate was not launched.
- The open Rev 8 Manager (PID 10804) and Maya listener on `0.0.0.0:8082` (PID 37696) were preserved. Model-driven tool selection, current UI visual acceptance, and live Broker/media acceptance remain open.

### v0.0.8-dev Rev 18

- Configured Tavily, Brave Search, and SearXNG providers are now tried before keyless You.com, DuckDuckGo, and Bing RSS fallbacks. Chat tool guidance and status text match the provider order.
- All 14 native regression groups pass, including configured-provider priority and fallback cases.
- Live integrated search for “weather Oradea” succeeded through Bing RSS with five Oradea-specific HTTPS sources. Repository searches for “Maya Win-Manager DanielMarius GitHub” and “MayaWinManager GitHub” failed because You.com was rate-limited or returned no relevant result, DuckDuckGo returned HTTP 202, and Bing RSS had no sufficiently matching result. No Tavily/Brave key or SearXNG endpoint was configured, so generic search acceptance remains open.
- Built a signed x64 candidate at `builds/WinManager/.build-20261215-063213-128-b87b23`; both Manager and Worker passed x64/no-browser-runtime checks and Authenticode verification. Production binaries and the running Rev 8 Manager were left unchanged.

### v0.0.8-dev Rev 15

- Web search now drops Bing RSS results that do not match at least two distinct terms from the query. If the fallback finds only unrelated pages, Maya Agent receives an explicit failure instead of misleading sources.
- The direct Project Maya Releases API lookup is reserved for explicit newest/latest questions; queries about a named version no longer get silently replaced with the latest release.
- Added opt-in live integrated-search diagnostics and relevance fixtures. All 14 native regression groups pass.
- A signed x64 Rev 15 candidate was built at `builds/WinManager/v0.0.8-dev-Rev15-search-quality/.build-20261215-034556-215-9df3ab`; the open Rev 8 Manager and Maya engine were left untouched.
- General search still needs a configured Tavily/Brave API key or SearXNG endpoint for reliable results. No-key DuckDuckGo was intermittent in live checks; visual and model-driven Manager acceptance remain open.

### v0.0.8-dev Rev 14

- Reviewed a Monitor 1 resize recording and found the composer stopped growing at 920 logical pixels even while its chat surface continued to widen. It now expands with the chat pane, retaining a 16 px gutter on each side and the bottom dock.
- Added wide-window geometry coverage and updated the window title revision. All 14 native regression groups pass.
- Built a signed x64 candidate at `builds/WinManager/v0.0.8-dev-Rev14-composer-width/.build-20261215-025100-498-0165f4`. The current Manager and Maya processes were left running; live visual acceptance is still pending.

### v0.0.8-dev Rev 13

- Browser and screenshot requests no longer get misrouted as web searches. Maya Agent selects an unambiguous enabled connector automatically; when several connected tools could fit, it searches the registered tool catalog first and exposes the results for the model to choose.
- Current-information requests can discover an enabled external search connector if the built-in search tool is unavailable. Tool discovery now handles case variations and common browser action wording.
- Chat follows the current answer while it streams and returns to the latest transcript position after live thought edits. Expanded reasoning uses a larger, non-italic text style with clear live and elapsed labels.
- Catalog cards have a larger Download action, a non-overlapping model title, and display the Maya catalog ID when repository metadata is missing. Size and provider details continue to come from the Maya catalog.
- All 14 native regression groups pass. The isolated x64 candidate at `builds/WinManager/v0.0.8-dev-Rev13-chat-agent/.build-20261215-023316-775-16e147` is locally signed and verified; production executables were not replaced.
- Composer appearance and live chat/tool acceptance remain pending visual validation; Maya was not stopped, restarted, or sent a test request.

### v0.0.8-dev Rev 9

- Fixed a tool-loop issue that hid web search after the first successful result even when a request needed cross-checking. General research can now make up to three searches; a user request for exactly one search still remains one.
- Raised the bounded tool loop to six rounds and clarified that additional searches should answer separate evidence gaps rather than repeat a query.
- Added regression checks for the exact-one and three-search policies. All 14 native regression groups pass.
- Built a signed, isolated x64 candidate at `builds/WinManager/v0.0.8-dev-Rev9/.build-20261214-233342-001-bd13f7`; both executables have valid local Authenticode signatures. The candidate manifest requests standard-user execution, and production binaries were not replaced.

### v0.0.8-dev Rev 8

- Clearer tool routing tells Maya Agent to run the matching built-in search, weather, page-fetch, workspace, or enabled connector tool itself. Tool discovery can add an optional connector schema for the next response round.
- If a response reaches the tool-round limit, Win-Manager stops further tool execution and gives the model one synthesis-only turn using completed results, with instructions to cite returned pages and state any gaps.
- Search requests phrased as a summary or resume now produce a cleaner search subject.
- Streaming and saved thoughts use the same readable card styling, while Show/Hide remains an in-place transcript action.
- Short composer drafts keep the editor and controls together in a compact bottom row. Multiline drafts and attachments expand the same dock; sizing follows the selected font.
- All 14 native regression groups pass. The isolated x64 candidate is locally signed and verified; Windows SmartScreen still shows an unrecognized-app warning, so visual acceptance is pending. No live Maya chat request was sent.

### v0.0.8-dev Rev 7

- Maya Agent now sends the built-in tools and only relevant optional Broker/MCP tools to the model. `tool_search` can discover an enabled connector and add its function schema in the next model round, instead of exposing every optional connector at once.
- The Agent instructions now make tool use part of completing the request: it should call an available tool itself and continue from the result. Built-in web/weather execution and the Broker/external-MCP approval gates remain unchanged.
- Chat rebuilds follow the newest message while follow-latest is on, including after a response completes; scrolling up still pauses automatic following. Thought Show/Hide edits the selected thought in place and uses a distinct card-toned background.
- The composer now gives the single font-scaled text field a full-width row above a separate toolbar row. The rounded bottom dock expands with typed lines and has wider, easier-to-target controls.
- Model catalog cards read Maya's `size_gb`, provider, family/name and notes, and expose Download/status on each card. Maya's local catalog source was checked; no live catalog pull was made while preserving the active engine.
- All 14 native regression groups pass. The signed candidate and visual review are still pending.

### v0.0.8-dev Rev 4

- Maya Agent now pre-dispatches clear web-search, weather, and direct-page requests through its native registered tools before asking Maya to formulate a function call. Tool results return to Maya for synthesis; failures remain visible instead of being passed off as a verified answer.
- Selecting a chat starts at its latest message. Streaming follows new content while the reader stays at the bottom, and pauses following when the reader scrolls up. The Latest control resumes it.
- Thought expand/hide updates the existing transcript in place. Tool cards show readable names, useful input, and running/completed/failed status.
- The composer remains one native, font-sized editor in the bottom dock, grows with typed lines, and keeps its attachment, reasoning, and send controls together.
- The window title identifies this build as `v0.0.8-dev Rev 4`.
- Regression fixtures pass for forced tool argument extraction, dispatch policy, chat streaming, and MCP transport. Live Maya tool selection and visual UI acceptance are still pending.

### v0.0.8-dev Rev 3

- Maya Agent now selects built-in web and weather tools for matching requests, runs those tools without asking the user, and stops with a clear error if a required search fails. A successful search is not repeated in the same turn. Null or missing provider fields no longer crash JSON formatting.
- Tool-call cards use readable names and show the useful query, location, or URL in collapsed view; full arguments remain available when expanded.
- Chat follows the newest stream output while the reader is at the bottom, and the Latest control jumps to the end. Expanding or hiding thoughts updates in place without rebuilding the conversation.
- The single composer editor stays in the bottom dock, uses its selected font for line sizing, grows as new lines are typed, and keeps its attachment, reasoning, and send controls together.
- Model catalog cards show precise size/provider metadata when supplied, say when Maya's catalog omitted a size, and expose Download or the current download state.
- The window title identifies this build as `v0.0.8-dev Rev 3`.

### v0.0.8-dev Rev 2

- Maya Agent now treats current-news requests as web searches and runs the enabled provider fallback chain automatically. A SearXNG base URL supplied with an explicit request to use it is routed into that chain.
- Failed web tools now stop the answer with a visible failure instead of letting the model guess or retry changed queries as if they were verified.
- Fixed the final streaming flush so the newest buffered answer and reasoning remain visible at the bottom of Chat.
- Restyled collapsed thought links in the Maya accent and widened the Thinking selector so its selected level is readable.
- Chat Defaults now labels the Agent tool catalog without a misleading zero count. It explains automatic fallbacks and when page extraction needs Tavily.
- Kept the Models catalog cards connected to provider, size, family/quant, source/description metadata and Download.

Validation for Rev 2 is recorded in PLAN.md after the signed candidate and UI checks finish.

## [0.0.8-dev] - In development

- Win-Manager now refuses to launch or apply an update unless the Manager and Worker are Authenticode-valid and signed by a certificate with a private key installed in the current user's Personal store. Local builds sign both executables; unsigned CI artifacts remain non-launchable by this build. Local signing does not grant SmartScreen reputation elsewhere or bypass UAC for protected Program Files operations.
- Added a masked Brave Search API key field to Connect your tools. The key is kept in Windows Credential Manager and is used after Tavily and DuckDuckGo fail; Brave response formatting and provider fallback are covered by native regression fixtures. Live Brave search still requires the user's own API key.
- Documented Maya Agent search provider order, local-only signing behavior, and the difference between publisher warnings and UAC prompts.
- Maya upgrade progress now clearly says when the engine is rebuilding while Win-Manager remains active, with a moving ellipsis, amber status card, and elapsed time. Header reflow repaints its own surface and controls so old labels do not remain over the buttons.
- The composer now follows Maya Web's tall-draft layout: the single editor grows from the bottom dock, with attachments above and plus/reasoning/send controls below. The reasoning selector and send/stop behavior remain available.

- Header reflow now repaints the owner-drawn surface below old and new button bounds, preventing stale action labels from appearing between controls. Maya update status now uses a short phase, target, API state, and elapsed timer in the amber pulse.
- The bottom Chat composer keeps a blue border while idle and a focus accent while active, so its single multiline editor and controls read as one floating dock after a reply clears the draft.
- Maya update progress now appears as an amber pulsing status card with the target version, elapsed time, and explicit API-offline monitoring state. Status and metrics polls cannot replace the update message while Win-Manager is tracking the build.
- Chat composer row sizing runs after Rich Edit commits the changed text, so typing and clearing a draft update the single editor's height from current line metrics. Attachments, Thinking, and Send remain in the same bottom dock.
- The main layout now delegates header placement to one shared header layout pass, preventing the regular and compact layout paths from placing the same controls with separate calculations.
- Maya update progress remains visible through API downtime. If Maya drops the update response while shutting down to rebuild, Win-Manager keeps tracking and verifies the returned version or updater state instead of declaring an unconfirmed failure.
- The Chat composer stays as one rounded bottom dock on wide windows: the single multiline editor grows upward while attachment, Thinking, and Send controls stay anchored together. Header controls reflow and clear their previous paint bounds when labels change.
- The Chat input now stays borderless and rectangular inside its single rounded composer card, like Maya Web; the selected font still controls 1.5-line-height row growth. Live visual acceptance and the reported app-wide flicker fix remain open before v0.0.9-dev voice work.
- In expanded Chat mode, the Thinking control now stays beside Send as a right-aligned tools group, following Maya Web's composer layout. The single editor continues to grow using its assigned font metrics; whole-window flicker still requires live visual verification before the voice work planned for v0.0.9-dev.
- The floating Chat composer now uses a theme-neutral outline and focus accent closer to Maya Web, while keeping its single font-scaled editor, bottom dock, and reasoning toggle.
- Active Monitor metrics now refresh every 2 seconds, including while Maya is working, to reduce redraw pulses; only changed cards are invalidated.
- The empty multiline composer now paints “Ask anything” inside its single existing edit control, because Windows does not reliably show cue banners on multiline edits. The hint uses the same font and text margins as the editable prompt; voice input remains deferred to v0.0.9-dev.
- Composer card corner radius now matches Maya Web at 28 px. Focus changes repaint only the composer card outline, and the single multiline editor continues to grow using its selected font's 1.5 line-height. The reported app-wide flicker still needs live reproduction before v0.0.9-dev; Whisper remains deferred.
- Chat refresh follow-up: keep the composer anchored to the actual bottom of the Chat window on shorter screens, match Maya web's 768 px reading width, and retain the rounded dock and six-line input growth. Visible Monitor telemetry now polls every 2 seconds while idle and during an active request; redraws remain limited to changed cards. All 13 native regression groups passed; the x64 production rebuild passed PE/browser-runtime and local-publisher signature checks after a verified backup. Live visual acceptance is pending because desktop capture returned wallpaper instead of the Manager window.
- Earlier in the v0.0.8-dev work, the floating composer maximum was widened to 1040 px; the latest layout restores Maya web's 768 px maximum. The dock stays bottom-anchored, short drafts remain compact, multiline input grows, and the Send button retains enough width for its label.
- Follow-up for the reported whole-window refresh: Monitor telemetry-triggered layout now redraws only the page viewport below the fixed header. Chat's composer stays compact for short prompts, expands into a full-width prompt row for long or multiline text and attachments, and no longer relayouts on each soft-wrapped character. All 13 native regression groups pass; live visual acceptance is pending.
- Chat composer growth now repaints only the lower dock band instead of invalidating the entire conversation column. The floating composer width and corner radius match Maya web chat (768 px / 28 px); it remains pinned at the bottom and grows up to six lines.
- The current x64 production-path build passed PE/browser-runtime checks; both executables have a valid Authenticode signature from the local Maya Win-Manager publisher and were installed after a verified backup. Visual review remains pending because Computer Use denied Explorer input and app launch (`GetCursorPos: Access is denied`). Maya and Broker were left running.
- Chat reasoning now updates the live thought area in place. Collapsed thoughts no longer rebuild the whole transcript for every stream batch.
- Reworked the Chat composer into a compact, rounded bottom dock with a plus attachment button, a combined Thinking/effort selector, more room for typing, and a six-line growth cap.
- Maya Agent automatically runs enabled built-in web and skill tools. Broker and external MCP calls still require the in-app approval prompt; Deny all tools remains available.
- Added a native `weather_forecast` tool that uses Open-Meteo geocoding and daily forecast data, reports local dates and units, and includes source attribution and the free API's non-commercial-use notice.
- Improved the Chat composer with a larger padded prompt dock, a clearer Thinking control, and Enter-to-send / Shift+Enter-for-newline behavior.
- Maya v1.2.11 was verified as already current; Maya and Broker stayed running. Health polling no longer toggles Chat busy/send state or repaints unchanged update badges. The composer remains bottom-docked and the full Thinking selector is visible.
- Live answer and expanded-thought streaming now batch Rich Edit changes and redraw only from the changed text to the viewport bottom, instead of invalidating the entire transcript for each stream batch.
- Tightened the bottom composer to a 40 px input, 36 px toolbar, matching 44 px attachment/send buttons, and an 18 px card corner. It remains bottom-docked, grows to six lines, and uses Maya web chat's compact card treatment.
- Fixed the multiline composer resize path: the Maya-inspired bottom dock grows to six lines without detaching its controls, and height changes redraw only the chat area. The x64 0.0.8-dev binaries were rebuilt, signed, and verified; all 13 native regression groups pass.
- Follow-up for reported whole-window flashing while using Chat: foreground job completion no longer invalidates the entire Chat parent; the transcript and child controls repaint themselves. The dock now aligns its expanded input with the toolbar and is wider, with 42 px input/actions and a six-line growth cap. The 13 native regression groups pass and v0.0.8 x64 binaries were installed after a verified backup. This build is unsigned. Visual acceptance remains pending because CUA could not interact with Explorer (`GetCursorPos: Access is denied`); Maya and Broker were left running.

All 13 native regression groups passed. The signed x64 production build passed PE checks without browser-runtime imports and was installed after a verified backup. Visual review confirms the rounded bottom composer and full Thinking control. A six-second draft-retention check passed with Send enabled; the temporary draft was cleared. Exactly one Manager remains open. Maya v1.2.11 and both Broker processes remained running.

## [0.0.7-dev] - Previous development snapshot

- Maya Win-Manager now reads its displayed version and channel from the executable's embedded Windows version resource. The build stamps and verifies the channel in both candidate and production builds, so an older executable cannot report a newer checkout's VERSION file.
- Maya health data is normalized before it reaches Chat controls, including nested defaults, API-key state, and update flags; regression coverage includes null, scalar, array, and malformed fields. Native chat streaming now rejects null or non-object `strata_mcp` payloads before they enter the UI queue, and tool renderers ignore non-object records. Regression fixtures cover null, missing, and valid MCP events; live UI reproduction remains open.
- Maya Agent Chat now uses a native C++ request/tool loop against Maya's selected model; the packaged runtime no longer needs the DeepSeek Harness or Node sidecar. Legacy chat metadata remains readable. Native web search and page extraction are available behind the configured approval policy. When a saved Tavily service returns an error or no results, web search now tries DuckDuckGo and records both provider failures if neither works; cancellation never triggers fallback. Offline fallback, dual-failure, and cancellation regressions pass. Live in-app verification of the fallback is still pending.
- The search tool now describes DuckDuckGo accurately as a best-effort fallback, since automated-traffic challenges can block it. A Tavily key remains optional for ordinary use but is recommended for dependable search and is required for page extraction. Latest-version questions now tell Maya Agent to verify official sources instead of treating an undated search snippet as proof. Live no-key checks on this host returned a DuckDuckGo HTTP 202 challenge; in-app search acceptance remains open until a supported provider is configured and tested.
- Maya Agent can use Maya Broker's existing MCP `media_catalog` and `media_generation` tools through a native WinHTTP JSON-RPC adapter. The tools appear only when Broker is ready and the user enables them; each call uses the one-time approval gate. If Maya Vision is on, a returned image is attached to the next model turn. Offline contract tests cover schemas, validation, MCP errors, and image handoff; live media handoff, artifact creation, memory release/restore, and authenticated Hugging Face download checks remain pending.
- Maya Agent's native validator now accepts the Broker tool names it advertises, Agent mode no longer enables Maya Engine's server-side `strata_mcp` execution, and stopping an Agent tool call aborts the local request and sends Broker's MCP cancellation notification. Direct Maya chat retains its existing Engine MCP path. Offline fixtures cover Broker tool-call validation and cancellation-message shape.
- Maya Agent now builds one bounded native tool catalog for web, skills, Broker, and optional MCP tools. The native C++ app imports standard `mcpServers` JSON, keeps new connectors disabled, requires the user to enable each connector, stores imported secrets in Windows Credential Manager, and calls discovered server-qualified tools through the same Ask/Deny approval path. Stdio protocol discovery supports current and selected legacy versions, pagination, and cancellation. Maya does not bundle DeepSeek Harness, Hermes, Node.js, or Python.
- Opening a Drakula, Hermes, or generic MCP connector in the Agent catalog now shows its source, publisher, revision, integrity note, license, platform, capabilities, dependencies, and permissions before the configuration import prompt.
- Maya Agent's native connector catalog now also accepts remote MCP Streamable HTTP servers from the standard `mcpServers` form. It supports modern and legacy protocol discovery, JSON and request-scoped SSE, pagination, local-only plain HTTP, HTTPS remotes, Credential Manager auth headers, and safe `x-mcp-header` mapping. Local stdio config can use absolute `.exe` paths or a simple executable name resolved from PATH; imported connectors stay disabled and require explicit enablement. Scripts, shell commands, redirects, embedded/query credentials, and reserved protocol headers are blocked. Synthetic local fixtures passed; no live Drakula/Hermes endpoint has been contacted. OAuth interaction, modern elicitation/MRTR callbacks, per-tool selection, and the deprecated HTTP+SSE transport remain unsupported.
- Maya Agent skill import now copies `SKILL.md` plus bounded Markdown, text, JSON, and YAML files from `references/`. The `skill_reference` tool reads only those files under the enabled skill's `references/` directory, with path traversal and link checks, a 48 KiB per-file limit, and 256 KiB total import limit. Scripts and other assets are not copied or run. Offline fixtures cover safe reads, traversal rejection, file-size limits, and script exclusion.
- Added portable starter Skills for browser MCP, Maya Vision, and Broker media alongside web research. They describe how to use capabilities already exposed by Maya or an explicitly enabled MCP server; they do not add dependencies or permissions. Package validation now requires these Skill files.
- Broker media tool descriptions now explain Win-Manager's actual handoff: the transcript is resubmitted after Broker returns, active KV is not snapshotted, still-image MCP results can be attached when Maya Vision is on, and generated videos remain gallery artifacts with optional frame-review text.
- Maya Agent `web_search` uses native WinHTTP with DuckDuckGo fallback; optional Tavily search/extraction uses a key stored in Windows Credential Manager. Search results and fetched page text are treated as untrusted data; no shell, arbitrary code, or host-control tools are included in this built-in tool set. Maya Vision continues through the selected model's normal multimodal API. Search fixtures and a direct Maya API tool round trip passed; the in-app approval turn remains open.
- The native Usage page combines Maya's Token Usage and Usage/Savings information under one Usage navigation item. Chat Defaults keeps Maya's context, engine, sampling and reasoning controls and exposes Maya Agent, workspace, approval, MCP and web-search choices. The native composer remains compact and bottom-docked; Manager visual acceptance is still pending.
- Chat now uses the available width beside the chat list. Send has a compact round arrow control and Stop has a separate position; Chat Defaults switches use a visible ON/OFF track while retaining native checkbox behavior. The signed x64 v0.0.7-dev build includes these changes; visual review is still pending.
- All 11 native regression groups pass, including MCP stdio protocol/import/cancellation fixtures. The Broker offline suite's 17 targets also pass. The isolated x64 candidate and production builds passed PE and no-browser-runtime checks; production executables were rebuilt from current sources, signed by the local publisher certificate, and backed up before replacement.
- Maya 1.2.11 is running with the DeepSeek V4.1 Flash Abliterated profile, Vision ON, and 272K context. Broker media handoff, 512x512 artifact creation, memory release/restore, and authenticated Hugging Face safetensors download with checksum validation passed. A direct Maya API web-search tool round trip returned live sources. Full visual review and the in-app tool-approval turn remain open.

## [0.0.6-dev] - In development

- About and Updates links the Main branch directly, and the selected-channel status text has enough wrapped space to explain what is installed and what an update would install.
- Maya Engine and the selected Win-Manager channel are checked hourly. Checks defer while Manager work or an update is active; they only report availability and never install, stop, or restart Maya automatically.
- The Broker Engine card now contains its full action row at both responsive widths.
- Savings model cards use Maya's model-family icons, left-aligned model details, a running pill, and rounded price-card styling.
- New chats can use the native DeepSeek Harness agent runtime, with Direct Maya still available. Harness sends requests to the currently selected Maya model through Maya's local OpenAI-compatible API; it does not load duplicate model weights.
- Chat Defaults exposes the Harness runtime, selected-model binding, reasoning level, workspace, tool approval policy, optional Broker MCP tools, and optional web search. Ask mode requires one-time approval before every Harness tool, including workspace, MCP, and web tools; Deny removes tool plugins. Web search uses a separate `DEEPSEEK_API_KEY`; Maya's local API credential is not reused. Whisper remains a later feature.
- Harness Chat cancellation now remains responsive during a blocked stream receive. Win-Manager sends `session/cancel` over a separate authenticated loopback MUX connection, leaving the active receive connection untouched; a delayed synthetic turn confirms prompt cancellation without Maya.
- The native Chat composer stays docked at the bottom, starts compact, grows as typed lines are added, and preserves live reasoning/answer streaming behavior.
- Maya Broker remains opt-in and its media catalog/gallery and authenticated Hugging Face asset workflows are integrated through the native Manager. Live generation and handoff remain pending acceptance.
- Development checks passed: 8 native regression groups, 17 offline Broker smokes, and the synthetic Harness-to-Broker MCP round-trip. No live Maya API, model, or media backend was used.
- The one-time Harness approval prompt now describes the information actually shown and no longer claims tool arguments are visible in Chat.
- Harness tool names, call IDs, and argument deltas now appear in expandable native Chat cards. Approval is matched to the streamed call and shows its complete parsed JSON; missing, malformed, truncated, or oversized arguments are denied automatically.
- Offline Broker MCP acceptance now also returns a valid image result through Harness to the selected vision-capable provider as an image input; the test uses only a synthetic PNG and local fixtures, without contacting Maya or a media backend.

## [0.0.5] - Development baseline

- The window title and About card show the Maya Win-Manager version and release channel. About and Updates can check Main, Beta, or Dev at startup, mark available Manager releases with a magenta badge, and stage the selected x64 installer only after validating its GitHub asset size and SHA-256 digest. The installer updates and relaunches Win-Manager without restarting Maya or Broker; Program Files installs use Windows' normal UAC flow.
- Packaged releases carry a `CHANNEL` file so installed builds retain their correct Main, Beta, or Dev identity. The project checkout and candidate builds remain protected from in-place self-update.

### Added

- Chat follows live reasoning and answer output when the reader is already at the bottom, while preserving manual scroll when they read above. The composer starts compact and grows only for typed new lines.
- Model cards use family-specific avatars, the loaded-model sidebar follows Maya's active model, and Monitor shows read-only Broker and media-runtime telemetry.
- Monitor change detection now reads metrics by reference instead of copying the request-history array on the UI thread, reducing stutter when “Show all” is active.
- The header reports the active runtime and the destination of the switch button; the startup-mode selector is moved into the Broker page.
- A Broker-to-Maya-only switch now resumes from an already-running periodic Broker status check instead of remaining stuck in a pending state.
- About and Updates fetches the latest Maya release notes dynamically instead of pinning a release snapshot.
- Broker now forwards a saved Hugging Face token only across redirects that remain on the exact huggingface.co origin. CDN/storage redirects and lookalike hosts receive no account token; offline regression cases cover both.
- The isolated Broker smoke suite now covers still-image and AVI frame-review contracts and passes 13 synthetic checks without contacting Maya or starting a media backend.
- For generated still images and AVI/MJPEG videos, Broker optionally performs a separate, tool-free local Maya vision request when the active model reports vision enabled, then returns its description with the MCP result and gallery link. Video review samples the first, middle, and final frames in one request. Maya's MCP adapter still turns raw image blocks into placeholder text before the original agent turn, so the Broker's textual review is what gives that agent visual findings; this is an extra local inference and live video review is still unverified.
- Fresh-install hardware preflight now reports DXGI-enumerated hardware GPU adapters with dedicated VRAM and shared-memory capacity. It clearly distinguishes capacity from free VRAM and leaves CUDA compatibility to Maya's dependency check.
- The preflight also identifies the Windows release/build and CPU model from local registry data.
- The Windows installer now asks for the Maya root (default `C:\Program Files\Maya`) and installs the Manager under `MayaWinManager`, preserving the existing root when upgrading from the previous installer layout.
- Broker runtime output, media assets, gallery files and generated tools now use `MayaWinManager\UserData` for Program Files installs; custom writable and developer installs keep their current layout.
- Maya source archives and verified update backups now stay under the Manager's `builds` data directory instead of `%LOCALAPPDATA%`; existing staged files are left untouched.

### Changed

- GitHub Actions runs native builds and offline checks for relevant source pushes to `dev`, `beta`, and `main`; release ZIP/installer packaging runs only for `v*` tags or an explicit manual workflow request. Version tags publish the unsigned ZIP and installer as GitHub releases; documentation-only commits remain excluded.
- The optional CUDA media backend detects the installed NVIDIA GPUs' compute capabilities, verifies each target against the selected Toolkit, and separates build caches by Toolkit version and SM set.
- Broker mode now accepts any valid Maya model profile discovered by Win-Manager (`maya-*.json`), with canonical path checks that keep the selected profile inside the Maya root.
- Broker video generation now requests AVI/MJPEG by default for Win-Manager's native Windows player; the gallery still accepts WebM, WebP, and AVI artifacts.
- Updated the README for v0.0.5 with the opt-in Broker flow, Hugging Face and local-model handling, artifact gallery, and the limits of Maya KV/context restoration.

### Fixed

- Successful authenticated Hugging Face downloads now explicitly return token_exposed=false, matching the repository-list contract; offline checks cover downloaded and already-present responses.
- Broker status, MCP tool help, and documentation now distinguish Maya's in-memory MCP transcript from its KV cache: the server re-prepares a prompt after a tool call, KV is rebuilt, and restarting Maya mid-call loses the pending turn.
- Corrected the Broker MCP description and README to explain that AVI/MJPEG frame review is supported as a separate vision request that returns text; it does not send frame pixels into the original MCP turn.
- Broker Hugging Face token entry now uses the move-only secret type and securely clears its temporary input buffer on success and failure before the Credential Manager save path continues.
- Expanding or hiding reasoning now preserves the transcript's visible text anchor when content above it changes, preventing the chat from jumping during thought disclosure.
- Chat's “Hide thoughts” disclosure is restored below the reasoning text. Expanding or hiding a thought still edits that section in place, the disclosure uses one consistent spacer, and its link range follows streamed reasoning as it grows.
- Page layout skips `MoveWindow` calls when a control's position and size are unchanged, avoiding needless child-window layout and redraw work for pinned controls.
- Broker stale recovery now resolves its private Maya profile from the same writable data root used during Broker startup. Program Files installs therefore recover from `MayaWinManager\UserData\Broker\runtime`, and unsafe profile names are rejected.
- The active native Manager embeds the same recognizable publisher marks used by Maya's web catalog for DeepSeek, Qwen, GLM/Z.ai, MiniMax and Hy4, plus official InclusionAI and Thinking Machines marks. Catalog, installed-model and current-model cards resolve the mark from provider metadata instead of showing initials; unknown families use a neutral generic mark.
- The native Monitor uses a single-flight, completion-rearmed `/metrics` poll: it waits one second while visible and idle or 500 ms during an active request, and backs off while hidden or minimized. A slow response no longer leaves the repeating timer poised to fire another request immediately on completion. GPU-panel invalidation includes `hardware.gpus` sensor readings; failed reads keep the last good telemetry visible, and Recent Requests updates only its changed rows and scroll range. `/health` has a 3 s timeout.
- The Chat greeting now distinguishes an online Maya API from a loaded model. Maya's `unloaded` health flag controls the loaded-model sidebar and the card reports “Model not loaded” while the engine is reachable without an active model.
- The current-model sidebar card centers the model name and its supporting details without changing the card layout.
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
- Thought disclosure clicks now update only the selected reasoning range; the inline **Hide thoughts** link is kept outside the reasoning text, and duplicate Rich Edit click notifications are ignored.
- Sending, regenerating or resuming a turn now scrolls the active chat to that new turn; live output continues to follow only while the user stays at the bottom.
- Restoring the Manager from minimized or maximized state now fits it to the work area of its current monitor; interactive resize still waits until the drag ends before fitting.
- Scrolling now redraws only the page viewport and its visible controls, leaving the pinned header and sidebar out of the full-child redraw. Multi-monitor resize limits fall back to the current Windows message position if the cursor query is unavailable.
- Page scrolling now invalidates only the exposed background; it does not request a full child redraw and erase pass. The scroll path refreshes visible controls separately.
- Hugging Face account-add now wipes the token copy held by the parsed Worker request before erasing that field, including short-string storage, as well as clearing later transfer buffers.
- The Manager clears the password field as soon as account submission begins and securely erases its temporary token copy on validation failures as well as successful submission. Rejected Broker submissions also wipe their temporary JSON token before returning.
- The password control reader now also wipes its temporary UTF-16 buffer after converting it to the token string, including if conversion throws.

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
