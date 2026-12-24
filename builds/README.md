# Local build outputs

Keep generated Manager, Worker, Broker, media-build, installer, and verification outputs under this directory. The outputs are ignored by Git; commit only this guidance on `dev`, and do not add generated artifacts to `main` or a release source package.

The build scripts use `WinManager/` and `Broker/` subdirectories by default. GitHub Actions uses `ci/` and uploads only the portable ZIP and installer artifacts from its run.

Windows builds retain the ten newest complete Manager builds. The build script runs tools/build-retention.ps1 after a successful build. Run it without -Apply to preview. Active and unrecognized outputs are protected. Old compiler objects in build output are removed after their COFF headers are verified. In mixed legacy build folders, only the named old Manager executables are retired; other files are preserved.
