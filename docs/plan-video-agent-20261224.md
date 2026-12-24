# Video vision and agent tools

## Rev 35 plan

- [x] Detect FFmpeg and ffprobe or install the pinned, hash-verified Windows package in the video plugin directory.
- [x] Add an editable binary folder and CPU-only, memory-bounded frame extraction for video attachments and workspace files. Support explicit timestamps.
- [x] Review the Plugin and Skills and Daniel Talk conversations. Add system metrics, process tools, approved SSH and private HTTP, and local semantic indexing. Retain the existing messaging, document, browser, calendar and notification tools.
- [x] Run native regression fixtures, a live model vision/tool round trip, and an authorized SSH authentication check.
- [x] Ask the live model for further gaps. Add bounded, persistent read-only workspace jobs and Windows directory-change log watches.
- [ ] Activate the signed candidate in the production Manager after the running instance can be closed and the executable files can be replaced. No Maya engine restart is required.

## Evidence and limits

The installed FFmpeg package is 8.1.4-43-gfc652537fd. The installer verifies the archive and required binaries. A three-second red/green/blue video was sampled at 1.25 seconds; the live Qwen model returned green. A tool-call round trip also returned green. These tests used the live model API and candidate-equivalent tool routing, while native tests cover the actual C++ implementation.

The SSH authentication check succeeded on the authorized host. The requested `/home/daniel/tmp` directory was absent, so the remote command could not run. No remote directory was created or accessed as a fallback.

Frame sampling covers visible frames only. It does not analyze audio or guarantee detection of events between samples. Jobs run while Manager is open and resume after restart. Log watches are local fixed-drive only, require approval, and last until stopped or Manager exits. Matching events notify the user and are supplied to the agent on its next chat request. A watch does not autonomously invoke the model. Queue state is controlled by the runner.

The final signed candidate is `builds/WinManager/.build-20261224-135442-806-b2b9db`. All 21 native regression groups passed in `builds/vt35final/run-20261224-115239-267-750bc3`, including Windows log notifications, queue annotations, Android TLS and QR pairing. The real FFmpeg fixture also passed frame sampling, point seeking, bounds and cancellation.

The live model review and its response were saved as a new chat titled “Video tools - Maya Agent review (Rev 34)”. The current Manager loads chat history at startup, so the new conversation appears after the next Manager launch. The review identified structured job state and log monitoring. Notes can be appended to jobs, while only the runner changes execution state. The follow-up work is tracked in the separate log-watch goal.

Production executables were left untouched. The current session has read access but Windows denied write and delete access to all three production executables. Activate the candidate through the normal authorized build/install path when those permissions are available, then verify the UI. No Maya engine restart is required.
