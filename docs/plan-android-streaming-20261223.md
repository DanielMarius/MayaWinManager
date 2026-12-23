# Android streaming and diagnostics - 2026-12-23

## Rev 32 follow-up

- Record numeric HTTP status, frame counts, and time to first content in the redacted Android diagnostic export.
- Keep Send disabled while voice is recording or transcribing. Preserve the draft for review and clear it after a successful send.
- Build and install the APK with pairing preserved, run authenticated device acceptance, and verify voice and visual follow behavior where the A51 can be safely operated.
- Record redacted uncaught exceptions and Android 11+ process exit reasons. Exercise a deliberate crash in the isolated test package.

## Rev 32 verification

- The signed Manager, Worker and mobile bridge were deployed through the Manager. The existing Maya engine process remained on port 8082.
- The paired physical A51 received 22 content frames out of 23 total frames. The send acknowledgement took 268 ms and first content arrived in 1,963 ms. A rejected request produced a redacted diagnostic report. These are individual samples, and latency varies.
- Physical testing exposed a new-chat failure when the Manager reused an empty conversation. The mobile bridge now accepts that successful reuse. The authenticated A51 test passed after the fix.
- Isolated Android instrumentation passed camera QR pairing, Keystore and pinned TLS, chat positioning, text pages, AudioRecord, synthetic voice transcription and sending, and redacted crash reporting. The screenshot confirms the sent user message and Maya response are visible at the bottom with an empty composer.
- Physical spoken input and an optical scan of the actual Windows-branded QR remain unverified. The isolated camera test used a fixture QR. Export diagnostics from Android connection details to share a redacted report.
- The final Rev 32 APK passed a second authenticated A51 run with 8 content frames out of 9, a 143 ms send acknowledgement and 1,226 ms to first content. The exact revision is included in diagnostic exports. The debug APK is available under `builds/android-app/20261223-175332195-84608776/apk-output/app/outputs/apk/debug/`.
- The native QR fixture with the production Maya icon drawn using the same Windows icon API and dimensions decoded with the Android ZXing parser. This verifies the generated image, while physical camera scanning of the live Windows QR remains unverified.
- All 20 native regression groups and the private desktop UI fixtures passed on Rev 32. The final authenticated A51 check ran while a chat was active and completed without interrupting it.

## Goal

Repair live Android chat and pairing presentation, preserve useful diagnostics locally, and verify on the physical A51. Keep the paired LAN transport encrypted and authenticated.

## Plan

1. Stream incremental text and reasoning over pinned TLS. Follow the newest chat while preserving the position when the user scrolls up.
2. Keep redacted, bounded, exportable Android diagnostics and test failure handling.
3. Brand the Windows QR without compromising decoding; give the Android scanner a clear frame.
4. Clear a successfully sent voice draft, retain failed drafts and distinguish user and assistant messages.
5. Audit the latest Daniel Talk requests and test registered document, reminder, messaging and browser capabilities.
6. Verify on the physical A51 and Windows. Record actual results.
7. Inspect Windows application deployment, crash and resource-exhaustion events.

## Rev 30 evidence

- The Windows send acknowledgement now carries the current history, allowing Android to open the live stream immediately. Older servers use the previous history refresh path.
- A physical A51 authenticated instrumentation run received 21 frames, including 20 content frames. First content arrived in 738 ms and the send acknowledgement took 440 ms. A previous run measured 4,452 ms to first content. These separate runs are not a controlled benchmark.
- Android keeps bounded, redacted diagnostic events. Use the app's connection details and Export diagnostics to share the report. An A51 test verified export and redaction.
- A native QR fixture decoded the branded QR using ZXing. The A51 scanner opened and the camera was active. A physical optical scan of the Windows screen remains unverified.
- Chat differentiates participants and clears an unchanged draft after a successful send acknowledgement. Live spoken transcription still needs a configured Whisper service and microphone input.
- The latest Daniel Talk capability requests led to PDF and Office text reading, recurring reminders, configured messaging and an opt-in signed-in browser profile. A live desktop agent selected workspace_read and reminder_create through tool_search. Local document fixtures and schema tests cover the underlying tools. Real external message delivery and authenticated browser sign-in require configured accounts and were not tested.

- Windows event inspection found no recent application crash or resource-exhaustion event explaining the reported ChatGPT closures. AppX deployment recorded 0x800700E9 and 0x80073D02 before a Codex package deployment at 11:22 on December 23. This supports an update-related closure for that interval. It does not establish the cause of every ChatGPT Desktop closure or prove an out-of-memory condition.

## Design references

- [DeepSeek mobile app](https://www.deepseek.com/en/download/)
- [ChatGPT voice guidance](https://help.openai.com/en/articles/20001274-chatgpt-voice)

Use the existing Manager runtime for Maya lifecycle operations. Preserve unrelated processes and paired device data. Publish development work to Gitea only.

## Rev 31 verification

- The locally signed x64 Manager, Worker and mobile bridge were installed. One Manager and its bridge are running. Maya remained on port 8082 under its original process throughout the Manager replacement.
- The paired physical A51 received the Rev 31 debug APK with its existing data retained. An authenticated run received 9 incremental content frames out of 10 frames. The send acknowledgement took 204 ms and first content arrived in 1,308 ms. Diagnostic export succeeded with redaction. Earlier runs varied, so these timings are not a benchmark.
- A separate physical UI check sent `MayaTest` once. The post-send screenshot visibly shows the user message, a distinct Maya response, and an empty composer. Evidence is at `/mnt/w/dratify/.dratify-work/maya-bounded-82dc384eae04/post-send.png` on Malkah. This used typed text as a proxy for a voice draft.
- Neo verified the actual A51 conversation at the latest message with distinct user and assistant cards. Screenshot: `/mnt/w/dratify/.dratify-work/maya-rev31-ui.pCsncK/main-activity.png` on Malkah. The framed scanner was also visually verified at `/mnt/w/dratify/.dratify-work/maya-pair-scan.9W7Uue/scanner.png`.
- The live desktop agent ran a read-only SQLite query against the regression fixture and returned `alpha | 7`. It fetched two public IANA pages in one call, read a PNG via Windows OCR, and transcribed synthetic speech with local Whisper. The original Daniel Talk workspace was restored after testing.
- Twenty native regression groups passed, including Windows OCR, document and spreadsheet parsing, SQLite restrictions, WAV validation, encrypted semantic index storage and web batch validation. The native build and Authenticode signatures were verified.
- Semantic indexing and search succeeded against `Qwen/Qwen3-Embedding-8B` through the configured Hugging Face account. Only synthetic fixture content was sent, with an explicit destination and possible-charge approval. Whisper transcribed synthetic speech locally. Live speech recognition and a physical scan of the Windows QR remain unverified.
- The historical December 11 ChatGPT.exe RADAR_PRE_LEAK_64 report indicates a possible memory leak, without proving a termination. No recent resource-exhaustion event was found. AppX recorded an OpenAI.Codex update blocked by its running app at 11:21 on December 23, followed by a successful deployment stage at 11:22. The evidence supports an update interruption for that interval. Other closures remain unexplained.
- Live Manager checks confirmed the Plugins/Skills cards and Qwen4 reasoning choices. Creative and Balanced presets changed the saved sampling values. The original Balanced settings were restored.
- A separate live desktop agent request used web search and opened the official Project Maya GitHub API release page. The agent reported v1.2.36 with its release link. The original Daniel Talk and its workspace were restored afterward.
- The isolated private-browser live test passed navigation, screenshot, snapshot, link click and text entry. It used a signed-out profile. Outlook automation passed against a fixture, and messaging credential validation passed. External delivery and signed-in WebView2 access remain unverified without a configured account.
