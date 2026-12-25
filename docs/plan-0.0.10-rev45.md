# Maya Win-Manager 0.0.10 · Rev 45

## Goal

Keep build outputs separate from the Maya working tree and make native agent conversation, memory, identity and tool lifecycle understandable and editable.

## Work and acceptance

1. Configure the local build store at D:\maya\WinManager\builds. Keep portable builds usable on other machines through the environment variable or local configuration. Move recognized historical build outputs with a SHA-256 manifest and retain the audit. Preserve active binaries, source caches, and unsafe or sparse test fixtures in place.
2. Publish only the latest signed Manager, Worker and Mobile Bridge beside the source after validating versions and signatures. Keep verified backups outside the working directory. Do not interrupt the running Maya Engine or Manager.
3. Align user and assistant messages to opposite sides and persist independently selectable colors in Chat Defaults. Check native rendering and settings persistence.
4. Place Broker under Settings. Display saved agent memories with per-entry edit and delete controls, stale-write protection and confirmation.
5. Show four rows of plugin and skill cards per page. Expose lifecycle hooks, plugin-to-tool mappings and recent observed events without recording tool arguments.
6. Provide an editable SOUL.md for the agent name and response style. Preserve existing identity files before changes and apply the identity to new agent requests.
7. Run native regression tests and an isolated visual fixture, validate signatures and migration manifests, and publish the verified latest binaries. Keep existing live workflows intact.

## Verification and migration notes

- Native regression suite passed all 21 groups, including the private desktop fixtures. A separate private settings fixture checked color rendering, persistence, memory edits and deletion, SOUL editing and the observed tool lifecycle. Screenshots and logs are retained in the external build store.
- The current Manager, Worker and Mobile Bridge were published with valid local signatures and standard integrity. The already-running Manager remains on its original image until reopened. The live Maya engine was left running.
- Historical native, Android and test build outputs are moved with hash manifests. Mixed source and model archives, linked or sparse data and installed Broker runtime dependencies are retained in place. The build cache and loose compiler objects are stored on D:.
