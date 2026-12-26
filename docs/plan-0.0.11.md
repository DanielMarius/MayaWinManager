# Maya Win-Manager 0.0.11 plan and acceptance

## Goal

Make chat readable and inspectable, provide transcript-preserving compaction and persistent bounded goals, and maintain only Main and Dev release branches.

## Work

- [x] Separate user and agent cards, support color selection and keep plugin import at the top.
- [x] Add hover copy, branch and message/hook statistics. Preserve attachment copies when branching.
- [x] Add /compact and /goal set, status, pause, resume and clear. Store checkpoints and goal evidence per chat. Pause after 12 turns or a failed turn.
- [x] Use Main and Dev channels with numeric v{main}.{dev}.{rev} tags. Preserve historical beta tags.
- [x] Run 21 native regression groups and private-desktop fixtures. Exercise three five-turn goal simulations, failure cases and checkpoint persistence.
- [x] Verify signed x64 binaries and inspect the live Manager without restarting Maya. Run a live goal and compaction, and verify persisted state.
- [ ] Verify both Git remotes, archive unique beta history if needed, retire the beta branch and publish reviewed Dev changes.
- [x] Update Main documentation and release policy without promoting Dev application features.

## Limits

Compaction uses the running model to summarize older turns and keeps the original transcript and attachments. A checkpoint is fallible. Four recent messages remain verbatim. Oversized messages or failed summaries leave the previous checkpoint intact. Goals require Maya Agent and a running model. The user can pause or clear a goal. A goal can finish only when the model supplies evidence, which the user should independently verify.
