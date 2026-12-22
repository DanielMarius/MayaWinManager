# Agent, voice and Android design

## Research and choices

- [DeepSeek Harness capability seams](https://github.com/deepseek-ai/deepseek-harness/blob/master/docs/capability-seams.md) separates tool definitions, providers and consumers. Its [skills subsystem](https://github.com/deepseek-ai/deepseek-harness/blob/master/docs/subsystems/skills.md) loads relevant instructions on demand.
- [Hermes skills](https://hermesagent.com/docs/user-guide/features/skills) use a discoverable catalog and progressive loading. [Hermes plugins](https://hermesagent.com/docs/user-guide/features/plugins) register tools and hooks. Win-Manager uses its existing native registry, permissions and MCP support. It does not install either harness or execute imported skill scripts.
- [ChatGPT Pets](https://learn.chatgpt.com/docs/pets) separates optional companion appearance from task execution. The initial Win-Manager companion provides a configurable name, response style and explicit quick actions. Revision 3 adds an optional lightweight floating status window. Clicking it opens Chat, and its right-click menu hides it. Animated characters and autonomous background tasks remain future work.
- [whisper.cpp](https://github.com/ggml-org/whisper.cpp) provides a local CPU CLI. The Manager passes a bounded 16 kHz mono WAV through pipes without writing recordings to disk. A configured executable and model are required. The Android app sends its recording to that same PC over the paired connection.
- [Android Keystore](https://developer.android.com/privacy-and-security/keystore) protects a device-local AES key used to encrypt pairing details. [Android network security](https://developer.android.com/privacy-and-security/security-ssl) informed the TLS design. The user verifies the PC's certificate fingerprint before pairing. The bridge uses a short-lived, single-use code and a random bearer token. The certificate and token persist encrypted with Windows DPAPI for the current user, so paired devices can reconnect after re-enabling the bridge. Only private IPv4 addresses are accepted. Do not forward the port.
- [GitHub REST API](https://docs.github.com/en/rest) and [Hugging Face Hub APIs](https://huggingface.co/docs/hub/api-getting-started) provide public read-only catalog data. Requests go to fixed HTTPS hosts without credentials or redirects. Responses are bounded and presented as untrusted reference data.
- The opt-in mail archive reads exported EML messages within the selected workspace. It extracts bounded plain text and headers, skips attachments and requires individual approval. Live mail needs a separately configured MCP connector.
- [Bouncy Castle](https://www.bouncycastle.org/) supplies the TLS server on Windows. The build pins the NuGet package by SHA-256 and embeds its MIT-style license with the library. Windows Schannel rejected the ephemeral certificate key in the isolated test environment, so the bridge uses the managed TLS implementation.

## Permissions and limits

Skills are instructions loaded by the agent. Mail and calendar skills need separately configured MCP connectors. Desktop actions, workspace writes and commands, external MCP calls and Broker actions retain their individual approval gates. A skill cannot grant permissions.

Android pairing is opt-in. The bridge listens on the LAN only while enabled, uses TLS 1.2 with a certificate stored using Windows DPAPI and forwards requests over a current-user-only named pipe restricted to the child process. The pairing code expires after ten minutes. Re-enabling the bridge keeps existing pairings authorized and creates a new single-use code. The app does not discover hosts automatically. Use the same trusted IPv4 subnet and compare the complete fingerprint on the PC. Do not forward the bridge port. No public certificate authority or remote relay is involved.

The initial mobile interface supports paginated chat history, new chats, sending, stopping the current Manager response, image attachments and viewing, dictation, reasoning selection and a read-only overview of models, GPU telemetry and usage. The paired phone can inspect plugin status and toggle existing skills while the Manager is idle. It omits Windows installation, system settings and Broker controls. Overview fields are explicitly allowlisted. Mobile images are limited to 450 KB. A local draft or a busy Manager prevents remote sends from overwriting work. A separate install of whisper.cpp is needed for transcription.

Mobile tool approvals are disabled by default. When enabled in Companion, a paired device can inspect the complete arguments and approve one specific pending call or deny it. A changed, cancelled or completed request invalidates the ticket. The Windows review remains available.

## Validation

Native tests cover catalog discovery and toggles, all bundled skill instructions, tool schemas, argument rejection, bounded responses, WAV formatting and a test-only transcription subprocess. The isolated TLS fixture checks certificate pinning, one-time pairing, unauthorized requests and forwarding without connecting to Maya. Android builds use the Android SDK and Gradle. Physical microphone capture, real Whisper transcription, Android hardware pairing and live model tool selection require separate user-authorized acceptance tests.

The 16 native regression groups passed, including the isolated TLS bridge. All 31 public catalog tools also passed requests against the actual GitHub and Hugging Face APIs using public example repositories. The Android debug APK built successfully. The optional live catalog test is in src/native/agent_public_live_tests.cpp and is kept out of the default offline regression suite. Catalog schemas are exposed on demand to keep ordinary chat requests small.

The private WebView2 browser also passed its live public-page navigation, screenshot, snapshot, click and typing checks. The Windows UI Automation fixture passed on an isolated desktop. Run -DesktopFixture on Windows to repeat the latter without switching the user's desktop. Browser and desktop actions retain their individual approval gates.

## Mobile interruption

Interrupt & send stops the specific reply observed on the phone and waits for the Manager to become idle before sending the new message. A per-turn ID rejects stale requests. Desktop drafts and concurrent work are preserved. The phone retains its draft on failure. This does not inject instructions into a model stream. The next reply starts after the stop completes.

## Streamed tool round trip

A bounded loopback fixture sends fragmented OpenAI-style tool-call deltas through the production HTTP stream parser. The test validates the selected tool, reads a fixture file with the production workspace tool, and checks the next request includes the matching call ID and actual result. It also checks final streamed text and rejects traversal. This exercises the protocol without invoking Maya Engine; model selection still needs a live model test.

The Android client shares its pinned HTTPS implementation with a JDK integration test against the actual Windows bridge. The test checks an incorrect fingerprint, missing authentication and a successful authenticated request. The later headless A51 test verified private-LAN TLS and authentication using the Android client. Camera scanning and the production pairing UI still need a physical-device check.

The Maya Vision card controls attachment access for Maya Agent. The engine must independently report support for the requested image or video type. Maya-only chat continues to use the engine's reported capabilities.

## Revision 6 verification

The Android emulator passed Keystore save and restore, pinned TLS pairing, chat input, long-message paging and the audio bridge using a transcription fixture. A later headless A51 test verified private-LAN communication. The physical camera UI and live microphone remain to be checked. Long-message pages preserve UTF-8 boundaries and reject changes to the previously observed text.

The separate `PhysicalPairProof` instrumentation also passed on the A51 against the Windows bridge over the LAN. It checked the device Keystore, incorrect-pin and unauthenticated rejection, chat paging and sending, and the audio bridge with a fixture. Pairing details travelled through the existing SSH/USB connection and were withheld from logs. This headless check did not test the production app's visual setup or microphone. The Windows test fixture supports an ephemeral private-LAN listener with --lan-test and an isolated loopback listener for emulator testing. Production pairing accepts private IPv4 only.

The bounded `maya_voice_capture_probe.cpp` check used the production Windows recorder with the configured Whisper executable and model. A two-second capture produced 39 level events and a successful transcription result. Only counts and errors were logged. Speech accuracy was not assessed without a known spoken sample.

## Android packaging

Run `pwsh -File src/android/build-app.ps1 -Variant Debug` from the repository root. Each run uses a new directory under `builds/` and verifies the APK with Android SDK `apksigner`. `-Offline` requires all Gradle dependencies to be cached.

For `-Variant Release`, provide `MAYA_ANDROID_KEYSTORE` (absolute keystore path), `MAYA_ANDROID_STORE_PASSWORD`, `MAYA_ANDROID_KEY_ALIAS` and `MAYA_ANDROID_KEY_PASSWORD` in the build process environment. The build refuses release packaging without them. Keep the keystore and passwords outside the repository and avoid placing passwords in shell history. Use the same release identity for subsequent Android updates. The validation build used a temporary test identity and is unsuitable for distributing updates.

## Revision 10 verification

The isolated emulator exercised the production pairing UI, rejection of an invalid replacement while retaining the prior connection, Keystore restore, pinned TLS, chat, pagination, sending, virtual AudioRecord and a synthetic WAV through the transcription bridge. The emulator used silent virtual input with host audio disabled. This proves the capture path and bridge separately. Real speech accuracy and production pairing on the physical phone still require a device check. The Windows native regression suite and signed candidate passed. The Android debug and test-key-signed release APKs passed signature verification. Maya Engine and the running Manager were left unchanged.

The Windows regression suite passed 17 groups. All 31 public GitHub and Hugging Face tools passed live requests. Integrated web search, page fetch, Open-Meteo weather and image search also passed. Search fell back to DuckDuckGo after a provider rate limit. Live model selection remains unverified because these tests did not contact Maya Engine.

To repeat the isolated Android proof, run `src/android/test-device-proof.ps1 -BuildRoot <unused-directory-under-builds>` in PowerShell 7. It needs the Android SDK, the Android 36.1 Google Play x64 system image, Android Studio JDK, Gradle 8.14.2, Visual Studio x64 tools, at least 3 GB free RAM and the pinned Bouncy Castle package at `MAYA_BC_NUPKG`. The test uses private ADB and emulator ports and closes only its own job trees.
