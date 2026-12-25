# Local build outputs

Keep generated Manager, Worker, Broker, media-build, installer, and verification outputs under this directory. The outputs are ignored by Git; commit only this guidance on `dev`, and do not add generated artifacts to `main` or a release source package.

The build scripts use `WinManager/` and `Broker/` subdirectories by default. GitHub Actions uses `ci/` and uploads only the portable ZIP and installer artifacts from its run.

Windows builds are retained in the configured storage root. Set `MAYA_WINMANAGER_BUILD_ROOT` or use the ignored `local-data/build-storage.json` with an absolute `root` property. Without an override, builds are stored here. The production build copies the latest signed Manager, Worker and Mobile Bridge beside the source. Broker runtime binaries remain in the installed runtime location. `tools/build-retention.ps1` reports retained revision directories without deleting them.
