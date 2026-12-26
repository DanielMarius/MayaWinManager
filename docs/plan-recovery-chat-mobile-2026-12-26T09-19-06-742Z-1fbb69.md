# Maya Manager recovery, chat and mobile plan

## Goal
Preserve a working Maya installation through failed updates, make agent activity and controls usable in chat, and provide a paired Android client with matching versions.

## Work
1. Inspect update ownership, source backups and startup failure paths. Add guarded rollback and regression tests that never operate on a live Maya process.
2. Place message actions below messages and keep tool activity and thinking in the assistant message. Add editable steering and queued follow-ups with exact-turn checks.
3. Manage paired devices individually, with revocation and re-pairing. Add Android navigation, compact composer, voice, stop and update discovery.
4. Build and verify signed Windows and Android candidates, run isolated regressions and report evidence. Preserve active workflows and publish only verified artifacts.

## Evidence
Record commands, results, limitations and the Android download location after verification.

## Verification — revision 3

- Revision 2 passed all 21 native regression groups and the isolated Android QR, pinned TLS, chat, voice and crash-diagnostic acceptance test. Maya Engine and the production Manager were preserved.
- Revision 3 adds system-bar insets, places Android steering above the composer and extends the isolated device test to streaming, queue editing, stop, inline questions and interrupt-and-send. Final results and artifact locations are recorded below after the run.

## Revision 3 results

- All 21 native regression groups passed, including update rollback, preservation of staged and working changes, and refusal to stop unverified or busy runtimes. Native evidence is retained under the external builds/verification and builds/native-regressions directories.
- The isolated Android emulator acceptance run passed QR pairing, Android Keystore and pinned TLS, streaming, editable steering and queue, stop, inline questions, interrupt-and-send, text pages, AudioRecord, Whisper bridge and crash diagnostics. Evidence is in builds/android-acceptance/mobile-emulator-ZKe2J5/instrumentation.log and live-steering.png.
- The final debug APK is builds/mobile-downloads/0.0.11-rev3-c5VzsP/MayaMobile-0.0.11-rev3.apk. Its SHA-256 is c852e5c3e199b14a3593a49d348974b822c9b62d5e3bc23afa10228efe2509e1. Android APK signature verification passed with the local debug certificate.
- The Windows candidate is locally signed in builds/WinManager/.build-20261226-142236-517-48d445. The production Manager and Maya Engine were left running. The Android test used an isolated fixture and emulator; physical-phone and live production-pairing acceptance remain to be performed with the matching Manager.
- The GitHub Android release workflow requires the configured release keystore secrets. Debug APKs are for local testing and cannot replace an app signed with a different certificate. The in-app updater requires a matching signed APK on the corresponding GitHub release.

- The final archive-path fix verifies backups, waits for an idle engine, rechecks source changes, and only then stops the verified runtime. The targeted archive regression passed, including an external edit during the wait. The original engine diagnostic recorded an update request followed by the API exiting 26 seconds later. It did not record the exact updater error, so the precise original failure remains unconfirmed.
