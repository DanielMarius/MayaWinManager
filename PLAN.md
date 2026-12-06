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
- [ ] Header reports the live runtime and the switch target; the startup-mode selector is available on the Broker page, not duplicated in the header.
- [ ] Monitor shows read-only Broker state, media runtime readiness, media lease, active model and KV-slot retention without claiming a live KV snapshot.
- [ ] Latest Maya release/news remains sourced dynamically from Project Maya.
- [ ] Build and inspect the v0.0.5-dev native Manager without touching Maya; preserve all unrelated working-tree edits.
- [ ] Push accepted work only to `dev` and `beta` on GitHub and Gitea; leave `main` unchanged until Daniel approves release after signing is resolved.
