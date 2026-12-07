# Maya Win-Manager v0.0.5-dev plan

Keep this development release on `dev` and `beta`; do not publish to `main` while code signing is paused pending SignPath's response. Keep `VERSION` numeric as `0.0.5`; use prerelease tags such as `v0.0.5-dev` and `v0.0.5-beta.N`.

## Scope

- Keep Maya's upstream engine startup and browser UI intact. Do not update, stop, or restart the live Maya engine while Drakula has active API work.
- Finish the opt-in native C++ Broker inside Maya Win-Manager: guarded Maya handoff, media runtime and artifact handling, local/Hugging Face model access, and truthful reporting when live KV state cannot be restored.
- Keep the Manager native and lightweight, with installation paths and generated files contained under the Maya install root.
- Improve Chat live rendering, scrolling, compact composer, model family identity, catalog clipping, runtime switching, Broker Monitor telemetry, and dynamic upstream release notes.
- Preserve the existing one-instance Manager workflow and keep generated builds inside the ignored `builds/` directory.

## Acceptance checklist

- [ ] Chat follows streaming reasoning and answers only when the view is already at the bottom; manual scroll remains stable across thought/answer transitions and transcript refreshes.
- [ ] Composer is compact by default and grows with typed new lines, not merely because files are attached.
- [ ] Model catalog controls stay clipped below the fixed header, and catalog/installed/sidebar avatars reflect the detected model family.
- [x] Recognized model families use embedded company marks for all current Maya catalog families: DeepSeek, Qwen, GLM/Z.ai, MiniMax, Hy4, InclusionAI/Ling and Thinking Machines/Inkling. The first five use Maya's matching web artwork; Ling and Inkling use their publishers' marks because Maya's web catalog has no logo entries for them. The two local DeepSeek profiles and their pack directories are present. The standard native regression suite now checks Maya's active-model response shape and verifies that Manager merges both DeepSeek profiles, marks both available, maps both to the DeepSeek icon, routes all seven provider families, and has all seven icon assets. Maya's direct `/api/models` currently returns only the active abliterated profile. The final Manager UI could not be launched through the separate SmartScreen prompt, so actual catalog-row rendering remains unverified.
- [x] Monitor polls through a single-flight, completion-rearmed `/metrics` timer: it waits 1 s while visible and idle or 500 ms during an active request, and backs off while hidden/minimized. A slow metrics response can no longer be followed immediately by another request just because a repeating timer elapsed. GPU-panel invalidation observes `hardware.gpus`; failed metrics reads keep the last good telemetry visible. Health checks use a 3 s timeout. Idle-window verification on 2026-12-07 measured six read-only `/metrics` calls at 2–79 ms; Monitor/Models navigation did not freeze. Freeze behavior during an active model request remains unverified.
- [x] Incomplete rows in expanded “Show all” history now trigger that same single-flight background metrics read instead of setting the foreground busy state and launching another Worker job. Active-request row catch-up was not exercised because Maya was kept idle.
- [x] Monitor change detection compares JSON through const references. It no longer clones the full request-history array on the UI thread every second while “Show all” is active. Six idle `/metrics` checks returned HTTP 200 in 2–79 ms; no freeze was reproduced during Monitor/Models navigation. Active-generation latency remains unverified.
- [x] Broker proxy, media/catalog lease, and stop paths use a shared/exclusive request-admission gate. The exact-profile ownership fix and longer Maya reload timeout passed live image-generation handoff; Maya returned loaded, Broker returned ready, and the media lease cleared. See the latest 2026-12-07 snapshot in `Broker/PLAN.md`.
- [ ] Header reports the live runtime and the switch target; the startup-mode selector is available on the Broker page, not duplicated in the header.
- [x] Monitor shows read-only Broker state, media runtime readiness, media lease, active model and KV-slot retention without claiming a live KV snapshot. Broker status refreshes every two seconds while Monitor is visible, including during chat, using a separate single-flight worker and card-only invalidation; failed reads are identified as stale. The status timer now has its own ID (16), distinct from restart (14) and runtime-switch animation (15); a compile-time assertion prevents collisions. This fixes the observed stale “Starting / Missing / Unknown” card, whose poll had been swallowed by the restart-timer branch. Current API status is ready, but visual confirmation of the fixed card is pending the Manager launch.
- [ ] Latest Maya release/news remains sourced dynamically from Project Maya.
- [x] Built an isolated v0.0.5 x64 Manager/Worker candidate at `builds/WinManager/.build-20261206-205630-965-ce91e2`; PE checks passed with no browser-runtime imports. The three native regression fixtures pass after the Monitor geometry expectations and nonzero-exit handling were corrected.
- [x] Built the final x64 v0.0.5-dev candidate at `builds/WinManager/.build-20261207-032115-331-2b1889`; PE checks passed with no browser-runtime imports. Installed it after a verified backup; production `MayaNative.exe` matches the candidate SHA-256 `DF4F3475E392AD6005C467AF3B0209278B9C3B58BCFEC6CD4099FD9752F6E5DF`. The latest native regression run passes all five fixtures, including local profile discovery and provider marks.
- [x] Earlier Manager build was visually inspected on monitor 3, and monitor 2 was left untouched. The final build could not be launched because Windows displayed a separate SmartScreen dialog that the available UI control could not target; there is no Manager process open now. Maya and Broker were not stopped or restarted for this.
- [ ] Push accepted work only to `dev` and `beta` on GitHub and Gitea; leave `main` unchanged until Daniel approves release after signing is resolved.

## 2026-12-07 authorized idle-window verification

- Confirmed Project Maya v1.2.4 is latest and already running; no engine upgrade or restart was needed.
- With Maya idle, the Broker streamed-text probe returned HTTP 200; live still-image acceptance then produced one inspected gallery PNG and restored the same model with Maya idle and Broker ready. Detailed measurements and the KV-cache limitation are recorded in `Broker/PLAN.md`.
- All 5 native Manager fixtures and 12 offline Broker smokes passed. Final Manager window visual inspection remains pending; monitor 2 stayed untouched.