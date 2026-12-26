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

## Verification — revision 2

- Windows x64 candidate built and all three executables passed local Authenticode verification. Production binaries and the running Maya Engine were left unchanged.
- All 21 native regression groups passed, including rollback with staged and unstaged edits, ownership checks, device revocation, TLS pairing, QR decoding, chat cancellation and private desktop fixtures.
- Android Gradle debug build succeeded as 0.0.11-rev2 (version code 11002). APK signature and SHA-256 were verified. This is a local debug-signed test build; matching release signing and physical-device acceptance remain separate steps.
- The APK was staged under D:\maya\WinManager\builds\mobile-downloads\0.0.11-rev2-S3o4nP. No GitHub release was published.
