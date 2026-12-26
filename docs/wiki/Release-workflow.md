# Release workflow

## Branches and versions

There are two maintained branches.

| Branch | Version | Publication |
| --- | --- | --- |
| dev | v{main}.{dev}.{rev}, currently v0.0.11 | Development and prerelease builds. REVISION tracks iterations within a version. |
| main | v{main}.{dev}.{rev}, currently v1.0.9 | Reviewed stable releases. Promote only after acceptance. |

The three numbers are the main generation, development milestone and revision. Numeric tags have no channel suffix. GitHub prerelease status distinguishes Dev from Main. Keep released tags immutable. If a Dev tag fails before any release is published, archive its signed tag and record the repair before replacing that unpublished release candidate. A version must match VERSION in the tagged commit and CHANNEL must match the release lane. Main releases do not show a separate revision in the window title.

The former beta branch is retired. Its historical tags remain available for provenance. A beta milestone can be tested on Dev without maintaining a third branch. Existing installations may retain the old Beta preference. The current Manager falls back to its own channel.

## Build and publish

1. Work on Dev. Update VERSION, CHANNEL, REVISION, the changelog and branch README. Run release-lane-tests.ps1 and the native regression suite.
2. Build locally with the Windows x64 Visual Studio toolchain. Verify Authenticode on the production binaries before launching them. Local signing establishes trust on this machine only.
3. Tag the reviewed commit with a signed numeric Git tag. Push the branch and tag to both hosts. Git signatures authenticate commits and tags. Authenticode signs Windows executables.
4. GitHub Actions builds x64 candidates and packages unsigned ZIP and installer assets for tags. Verify the run and attach the same assets to Gitea. Dev releases are prereleases. Documentation-only commits do not trigger builds.
5. Promote reviewed code to Main when approved, set its version and channel, test and publish a new stable tag. Do not move an existing release tag.

The Manager checks GitHub releases for its selected channel. It verifies the download digest and requires a trusted local Authenticode signature before running an installer. Unsigned CI packages cannot pass that check. Use a locally built signed installation until trusted distribution signing is available. Never publish credentials or private keys.
