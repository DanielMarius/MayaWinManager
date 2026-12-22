# Pairing, settings and activity repair

## Scope

Android pairing is LAN-only. Bind to private IPv4 interfaces and accept peers on the same subnet as the receiving interface. Loopback is reserved for isolated tests. The app rejects public and loopback addresses. Do not configure router forwarding. Pairing uses TLS with a pinned certificate fingerprint and an automatically generated API key. The QR contains a single-use code valid for ten minutes. Disable and re-enable pairing to issue another code.

## Goal and checks

- [x] Repair LAN IPv4 QR pairing and encrypted authenticated access.
- [x] Align model reasoning and sampling presets with Maya Web and the running engine's advertised levels.
- [x] Organize agent options in Plugins/Skills and improve Engine settings presentation.
- [x] Make tool activity and command details expandable in Chat.
- [x] Run native, TLS, QR decoding and isolated desktop checks.
- [x] Test live web search and fetch through the native tools.
- [x] Verify an isolated real Qwen4 tool-result handoff without disrupting the active engine cache.
- [x] Verify private-LAN TLS, QR payload validation, pin rejection, one-use codes and authenticated requests on the physical A51 over Wi-Fi.
- [ ] Confirm the camera scan and pairing UI on the physical Android app.

The local candidate is signed with the installed local publisher certificate. The running Manager and Maya engine were left in place during validation. TLS and QR tests used an isolated bridge and Android client code. The bridge tests use an ephemeral private IPv4 port when available. The A51 passed a headless, isolated private-LAN test using the Android client code. Its installed app and camera UI were not changed or exercised. The test staged one read-only DEX at /data/local/tmp/maya-lan-proof-4582122d5c064bdf8cbfaea739415e18.jar; it was retained under the no-delete rule.

An isolated Android emulator also passed camera QR pairing, Keystore, pinned TLS, chat and text screens, and synthetic audio through virtual AudioRecord. Evidence is in `builds/camera-pair-proof-02ec1355bbdd4b9183fb51232c67aca0`.

## Daniel Talk capability audit

The saved conversation requested persistent memory, calendar and reminders, full desktop screenshots, email and PowerShell or app launching. The running Manager predates the native tools in the candidate. The candidate reports actual registered capabilities and setup prerequisites without sending the model through unrelated tool searches.

Local memory and reminders are available through Plugins/Skills. Reminders require Manager to remain open. Desktop screenshots need a vision-capable model for interpretation. Select an existing workspace to enable workspace PowerShell. Outlook mail and calendar are opt-in and require a running, configured classic Outlook; account connectivity remains unverified. No mail was sent and no user settings were changed.

Native catalog tests passed. Live web search, page fetch and read-only Windows app enumeration passed. The private desktop fixture verified settings controls and captured the expanded tool view. The Windows app catalog test found one Notepad match and rejected an unlisted launch token without launching an app. Outlook actions were tested against a simulated automation interface only.

Explicit desktop screenshot, preference, reminder, calendar and notification requests now route to the corresponding enabled tool. Successful local actions are protected against identical repeat calls within the same turn. The native regression suite passed all 19 groups. The private desktop fixture passed a full streamed chat round trip using a controlled model server and a real workspace read. It also checked the Daniel Talk capability report and clicked the thought and tool expand/collapse links. Screenshots are in `builds/settings-visual/20261222-065100-97c7fa`.

The installed Manager still runs the previous build. Activation requires replacing and reopening the Manager. The single live Maya slot was left untouched because other conversation caches can be evicted. The production GPU session was not exercised.

An additional isolated test passed a real Qwen3-4B CPU streamed tool call, a workspace file read, and a final answer using the returned file content. The test used the pinned local companion runtime and a loopback-only listener, then closed its own server. Run `src/native/test-live-companion.ps1` to repeat it. Evidence is in `builds/live-companion-test/20261222-073228-356-a1380ab8c3264491b3ba063160465cdc`.

The real Qwen4-35B FITQ model also passed a streamed tool call, workspace read and final response using the result. The isolated Maya server ran CPU-only on loopback with two threads and a 12 GiB process limit. It did not use the production GPU or its conversation cache. This test is intentionally slow and requires at least 24 GiB of available RAM. Run `src/native/test-live-qwen4.ps1` to repeat it. Evidence is in `builds/live-qwen4-test/20261222-075924-992-7e87c6c4786e4f81976274f246158710`. The test passed before the PowerShell wrapper's exit-code reporting was corrected and independently checked with exit codes 0 and 7.

Run the same script with `-Audit` to ask the exact Daniel Talk question using representative registered tools. The real Qwen4 response completed naturally and covered memory, screenshots, workspace and Outlook setup. Evidence is in `builds/live-qwen4-test/20261222-082946-171-36fa5230529d455995dfdd648092b509`. The model described the empty selected workspace as unselected and called Outlook operational despite its unverified connection. Treat the registered capability facts and setup status as authoritative. This test does not verify an Outlook account.

The latest candidate answers capability-audit questions directly from the registered tool catalog and a bounded workspace listing. This avoids claiming an empty workspace is unselected or an Outlook account is connected without verification. The native regression suite passed all 19 groups, and the private desktop fixture replayed the Daniel Talk question through the real request builder. Its screenshot is `builds/settings-visual/20261222-084908-a8db5c/agent-capability-audit.png`.

The locally signed Rev 26 candidate is `builds/WinManager/.build-20261222-085812-711-495cb9`. The existing Manager, Broker and Maya engine were preserved. The candidate has not replaced the running Manager. Physical A51 camera scanning and a configured Outlook account still need on-device verification.
