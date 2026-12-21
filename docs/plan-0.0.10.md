# Maya Win-Manager 0.0.10 development plan

## Revisions 15–20 and beta 0.1.0

1. Group native Web, GitHub and Hugging Face tools behind plugin switches with individual tool controls. Discover skills and optional HTTP MCP connectors from the independently maintained MayaPluginCatalog folder.
2. Provide installed-model cards with settings summaries and direct actions. Switch uses the existing confirmed Maya restart workflow. Scroll the cards beneath the fixed header and support keyboard actions.
3. Offer experimental Instant Companion with a pinned Qwen3 4B GGUF and CPU runtime. Keep the main model available, support a deliberate handoff and expose companion thinking settings.
4. Verify native regression fixtures, a live short conversation and a tool-call round trip. Check installation packaging and report real latency with its limitations.
5. Commit development to Gitea dev and promote the tested change to beta 0.1.0. Leave main unchanged. Keep Companion and Android labeled experimental.

## Scope and safeguards

Work on the dev branch and publish only to Gitea. Update Maya Engine through Win-Manager only with Daniel's explicit authorization. Preserve other workflows and credentials. Use isolated builds and local test fixtures.

## Delivery

1. Add Settings → Plugins and Skills with discovered built-ins, configured MCP connectors and local skills. Provide individual settings, enable controls and clear permission requirements.
2. Provide at least 30 useful capabilities through portable skills, public GitHub/Hugging Face tools and an approved EML archive connector. Exercise discovery, selection and execution boundaries.
3. Add a configurable chat companion with quick actions and explicit user control.
4. Add microphone capture, live level display and local Whisper transcription with configurable executable and model paths. Test using recorded fixtures and exercise errors without changing Maya.
5. Add an explicitly paired Android client and encrypted transport for history, messages, live interruption, reasoning, images, dictation and read-only model, monitor and usage information. Authenticate every request and protect stored pairing credentials. Verify the protocol with isolated clients and test Android builds.
6. Run native and Android tests, review security and packaging, update the changelog and commit to dev on Gitea only. Document any unverified physical-device behavior.
7. Add ten selectable transparent desktop personas, voice and chat controls, a tray wake action and opt-in idle scheduling. Add Mobile navigation, Android QR pairing, iOS information and release-channel links.
8. Apply the requested two-answer engine setting through Win-Manager, verify the running version and investigate Windows crash evidence. Tag dev and beta separately without advancing beta or main.

## Acceptance

## Revision 14 companion conversation

- [x] Add local neural speech, sentence streaming, a Windows speech fallback and a verified optional voice installer.
- [x] Add explicit voice mode with silence detection and Whisper transcription. Resume listening after speech completes.
- [x] Keep the character anchored, animate its joints and activity badge, and hide controls until hover.
- [x] Use a dedicated styled companion chat and guard hidden transcript redraws.
- [x] Verify native speech synthesis and run the native regression and private desktop fixtures.
- [ ] Confirm the microphone, voice quality and visual behavior with a person on the desktop.
- [x] Investigate GPU memory and Windows application events. Record the evidence and limits in [the investigation](companion-rev14-investigation.md).

All enabled tools must be discoverable and usable by Maya Agent under their existing permission rules. A build alone does not establish microphone, device or live-model acceptance. Record the actual checks and limitations for each revision.

## Revision 10 verification

The isolated Android instrumentation passed production pairing UI, failed replacement pairing, Keystore restoration, pinned TLS, chat, paging, sending, virtual AudioRecord and the synthetic WAV bridge. Native regression tests and the signed Windows candidate passed. Debug and test-key-signed release APKs built and passed signature verification. The physical A51 headless protocol test passed in Rev 9. Real microphone capture and production pairing on the phone remain unverified. Maya Engine and the running Manager were left unchanged.

## Revision 12 verification

The signed Windows candidate, 17 native regression groups and private desktop fixtures passed, including all ten portrait resources. A native-generated QR passed the Android decoder and endpoint rejection tests. The Android debug APK built and passed signature verification. A physical camera scan, distinct installed voices and a live spoken exchange remain device-dependent checks.

Maya v1.2.32 was started through Win-Manager with two answer lanes. Two concurrent bounded requests returned successfully and the engine reported no queued work afterward. Windows Error Reporting recorded a ChatGPT memory-leak warning on December 11. The inspected 14-day application events did not establish the cause of the later closures. Available physical memory was about 7 GiB during this check. Capture a crash timestamp and corresponding report to establish causation.

## Revision 13 verification

The live Agent test showed web search, thinking and the final answer in Chat. Opening the companion's mini chat after moving it exposed a placement issue. Clamp it to the avatar's monitor and show the microphone level in the mini chat. The private desktop fixture checks placement and meter state.

## Revision 0 verification

The signed x64 candidate and Android debug APK built successfully. All 16 native regression groups and all 31 public API calls passed. The TLS fixture verified fingerprint pinning, one-time pairing and authentication. Maya Engine and the running Manager were not restarted or used for these tests. Physical microphone, real Whisper, Android device pairing and live model tool selection remain unverified. The companion provides explicit quick actions and the Android app covers chat and read-only monitoring, with Windows installation and Broker controls still local to the PC.

## Revision 2 mobile review

A paired device can review and decide one pending tool call when the PC user explicitly enables mobile approvals. Requests are bound to the active chat and a single-use ticket. The desktop retains its own review dialog and cancellation path.

## Revision 1 verification

The private browser passed live navigation, snapshots, screenshots, clicking and typing on public pages. Windows UI Automation passed list, inspect, text entry and invoke on a private desktop. The optional -DesktopFixture regression switch uses a private desktop and bounds only its own test job. Neither test targets the working desktop or Maya Engine.

## Revision 2 verification

All 16 native regression groups passed with private desktop fixtures. The mobile review dialog passed allow, deny, stale and single-use checks. The signed x64 candidate and Android debug APK built successfully. Physical Android pairing, microphone capture with a real Whisper model and live model tool selection still need verification. The running Maya Engine and Manager were left unchanged.

## Revision 3 verification

Native regression tests and the Android debug build passed. The floating companion was tested on a private desktop. Mobile skill selection stays disabled while work is active. Physical Android pairing, microphone capture with a real Whisper model and live model selection remain unverified. Maya Engine and the running Manager were not restarted.

## Revision 4 verification

All 16 native regression groups passed, including mobile turn validation and TLS authorization. The standalone Android intervention state checks passed and the debug APK built. All three Windows candidate executables have valid local signatures. Physical phone pairing, live model tool selection and microphone capture still require device testing. The running Maya Engine and Manager were left unchanged.

## Revision 5 verification

The isolated streamed tool round trip passed against a loopback fixture. It exercised the production HTTP stream parser, tool selection and workspace execution, then verified the tool result in the next request. The fixture does not establish live model selection or physical-device acceptance.

The Java TLS client used by Android also passed against the isolated Windows bridge. Incorrect pins and missing authentication were rejected. A physical phone and its Android Keystore remain untested.

Maya Vision now appears in Plugins and skills. Its switch controls image and video input for Maya Agent while retaining the engine's reported capabilities for Maya-only chat. The switch leaves Maya Engine settings unchanged.

## Revision 6 verification

Add individual controls for the 31 public catalog tools, and exclude disabled tools from the model's available schemas. Keep the parent plugin switch as a separate requirement. Page long Android messages and thoughts with a content revision check.

Run the Windows regression suite, public API checks and the isolated Android device proof. The device proof uses a separate emulator, ADB server, test app and loopback bridge. It does not contact Maya Engine. Real microphone capture with Whisper and live model tool selection remain acceptance checks for a suitable idle session.

## Revision 7 repair

Fix the sidebar ID collision with lifecycle controls, make the companion usable and closable, and expose process exit diagnostics on Monitor. Update Maya through the Manager, preserve the local engine edits and verify the resulting health. Test the Windows controls on a private desktop and the Android pairing protocol in an isolated emulator. Neo on Malkah can inspect the A51 using the source on Gitea; physical pairing requires an unlocked device and a user-approved pairing code. Record the outcome after tests.

## Revision 7 verification

Maya v1.2.30 returned healthy after a Manager-controlled restart with the selected DeepSeek profile. The live Plugins and skills and Companion pages opened without changing the engine state. The signed x64 build and all 17 native regression groups passed. The private companion fixture checked expansion, draft retention, send and microphone commands, and closing.

The isolated Android instrumentation passed Keystore, pinned TLS, chat UI, text paging and the voice bridge. Neo confirmed the A51 is connected but locked. Physical pairing, a real microphone and live Whisper transcription remain unverified. The diagnostics recorded the controlled restart and process exit codes.

## Revision 8 companion switch

Live inspection found that switching the companion back on required Save. Apply both switch directions immediately and verify the signed candidate and live preference behavior. Maya Engine remains running during Manager deployment.

## Revision 8 acceptance checks

The signed Manager was launched from Explorer without elevation. A restart through its controls restored Maya v1.2.30, with the selected model healthy and the lifecycle log recording the previous processes' exit codes. A live Agent chat completed web search, page fetch and weather calls and returned a sourced forecast. The Plugins and skills page opened normally.

Neo verified the APK hash and installed `org.danielmarius.maya` version 0.0.10 on the connected A51. The native transcription pipe also passed with official Whisper.cpp b5907, the verified base model and a public speech recording. Physical pairing and live microphone capture remain unverified. Pairing is disabled until explicitly enabled on the PC and the phone is unlocked for setup.

## Revision 9 physical Android verification

The separate `deviceProof` package passed headless on the A51 against the Windows bridge and a fixture. The test verified Android Keystore storage and restore, rejection of a wrong certificate pin and missing authentication, chat list and text paging, sending, and the audio bridge. The phone stayed locked. The test package remains installed. Production app setup, visual interaction and live microphone capture still require a user-operated device check. Maya Engine and the running Manager were unchanged.

## Revision 9 local microphone verification

The native recorder opened the Windows default microphone for two seconds and emitted 39 level events. The configured Whisper process returned text successfully. The probe reports only counts and errors and retains no recording or transcript. A spoken accuracy check and the Android microphone UI still require a user-operated test. No Maya Engine or Manager lifecycle action was taken.

## Revisions 22–25: Qwen and weather verification

- Validate weather locations and prevent the geocoder from selecting unrelated places.
- Show simple verified forecasts directly with attribution. Keep weather available for other locations and prevent duplicate successful lookups.
- Verify native fixtures, live web search and fetch, and a live Manager forecast. Measure Qwen cold and reused prefill with the selected Q8 model. Preserve model precision and document drafting limits.
