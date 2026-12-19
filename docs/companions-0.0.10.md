# Desktop companions and mobile pairing

Open Settings → Companion to select a portrait and response style. Enable the companion and turn on the floating window. Drag the character to move it. The controls below it open mini chat, start or stop local dictation, and open settings. The close control and right-click menu move it to the Windows tray. Right-click its tray icon and choose Wake companion to show it again.

The portraits are selected from the [Dranime PG Lab Idea Library](http://192.168.1.3:7969/idea-library). The local source IDs are recorded in src/companions/make_cutouts.py. The named characters and their likenesses belong to their respective rights holders. Redistribution rights have not been independently verified. Replace the included artwork with appropriately licensed assets before public redistribution.

The desktop movement uses the transparent portrait's upper body, legs and feet. It includes a working indicator and idle mood badges. It does not include separately drawn poses or facial expressions. Speech uses installed Windows SAPI voices with a gender preference and a small rate variation. A machine without matching voices uses an available default. These are not licensed character voice recordings.

Scheduled tasks are off by default. Choose an interval and prompt to run a separate Agent conversation while Win-Manager is open and the PC has been idle for at least five minutes. Normal tool approvals still apply. The schedule does not run when the Manager is closed.

## Android

Enable pairing on the Mobile page only on a trusted network. Show the QR and scan it from Maya Mobile. The QR contains a short-lived, single-use secret and the server certificate fingerprint. Keep it private. Manual entry remains available. The app pins the certificate, uses encrypted HTTPS in both directions and stores the pairing token with Android Keystore protection. Restarting the bridge revokes the existing token.

The Android release links open their Gitea release pages. A channel can have a source-only release until a signed APK is published. The current development APK uses the Android debug signing identity. Use the same identity for subsequent installations or follow Android's normal migration process. iOS is planned.

The QR round trip is covered by src/mobile/test-pairing-qr.ps1. The private Android device proof covers authenticated TLS and chat. Camera scanning, live microphone accuracy and installed speech voices depend on the user's device and remain separate checks.
