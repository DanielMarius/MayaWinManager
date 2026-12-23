# Android streaming and diagnostics - 2026-12-23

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
