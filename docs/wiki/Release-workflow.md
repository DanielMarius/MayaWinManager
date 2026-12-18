# Release workflow

## Branches and versions

| Branch | Version form | Release behavior |
| --- | --- | --- |
| dev | 0.0.x | Development revisions use REVISION, starting at Rev 0 for each version. |
| beta | 0.x.y, x at least 1 | Publish an explicitly approved prerelease when ready. |
| main | 1.x.y or later | Publish an approved stable release. No revision appears in the main UI. |

Tags use the numeric version with a leading v, such as v0.0.9, v0.1.10 and v1.0.9. The release's prerelease flag and version range identify the channel. The version and channel in the tagged commit must match. Dev revisions advance in REVISION and the window title. Keep a published tag immutable. Use a new version for a new release package.

The initial baseline was Dev 0.0.9 Rev 0 and Main 1.0.9. Dev is now 0.0.9 Rev 1. Beta has no published release yet. Continue Dev revisions until an approved 0.1.10 Beta and begin 0.0.10 Rev 0 on Dev. Decide separately whether to promote another Main release.

## Build and publish

1. Work and test on Dev. Update VERSION, CHANNEL, REVISION, changelog and branch README as appropriate. Run release-lane-tests.ps1 and native regression fixtures.
2. Promote reviewed source to Beta or Main, setting that branch's version and channel. Keep generated build directories and private data out of Git.
3. Create a signed Git tag vVERSION on the intended commit. Push the branch and tag to both hosts. Git signatures authenticate commits and tags, while Authenticode signs Windows files.
4. GitHub Actions builds x64 candidates, runs offline checks, and packages unsigned ZIP and installer assets for tags. The release is marked prerelease for Dev and Beta. Verify the run and attach the same assets to Gitea. Documentation-only commits do not trigger the build workflow.
5. Verify asset names, hashes, release flags and links on both hosts. Local signed builds are prepared separately. Never upload private keys or credentials.

The Manager checks GitHub releases for its selected channel. It verifies the download digest and requires a trusted local Authenticode signature before running an installer. A GitHub unsigned installer cannot pass that check. Use a locally built signed installation until a suitable trusted signing distribution exists.
