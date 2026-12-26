# Maya update recovery and mobile controls

## Recover Maya

About and Updates → Revert last update restores the previous verified source checkpoint. The button requires a matching installation and a saved checkpoint. Broker must be off for manual revert. The Manager checks the listener identity and waits for two idle status samples before stopping an owned engine. If a new build fails its health check, the updater attempts to restore the previous source and model. Changed checkout files, an unknown listener or an active request cause it to stop safely and report the backup location. An unrelated UI or preflight failure does not authorize an engine stop. Source recovery cannot guarantee recovery of in-memory KV state.

## Chat

Hover over a message to reveal Copy, Branch and Stats below it. Thought and tool activity stay with the assistant message. During a response, enter text and choose /steer for the next safe model boundary or /queue for the next turn. Select Follow-ups to edit or cancel pending items. Send now interrupts the current reply and queues the draft. A queued draft remains visible if sending fails. Questions appear in the chat composer area. Mobile questions require the existing mobile approval setting.

## Android

Pair on the same LAN using Settings → Mobile on the Manager and the QR scanner in the app. Each phone gets its own credential. The Manager lists paired devices and can revoke one; pairing again creates a fresh credential. The app uses pinned TLS and does not support public internet forwarding. Open the left menu for chats, settings, diagnostics and update checks. Use + for an image or one file up to 450 KB. The mic records for local Whisper; tap again to transcribe. The red square stops the active response. During a reply, /steer and /queue create editable follow-ups, and Interrupt & send requests an immediate follow-up after the stop is acknowledged.

## Android distribution

The app checks GitHub Releases for an APK named MayaMobile-{manager-version}-rev{revision}.apk and its .sha256 sidecar. Main builds use revision 0. The installed package must have the same signer, a higher Android version code and the version reported by the paired Manager. A different signing certificate cannot update an existing installation. Development APKs built locally use the local Android debug key unless a release keystore is explicitly configured.

The Android release workflow runs on version tags or manually. Publishing requires repository secrets MAYA_ANDROID_KEYSTORE_BASE64, MAYA_ANDROID_STORE_PASSWORD, MAYA_ANDROID_KEY_ALIAS and MAYA_ANDROID_KEY_PASSWORD. Keep the keystore and passwords private and reuse the same signing identity for subsequent releases. The workflow never publishes a debug-signed APK. Version tags must match VERSION. Manual runs produce an artifact without publishing a release.
