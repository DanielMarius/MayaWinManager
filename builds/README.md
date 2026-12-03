# Local build outputs

Keep generated Manager, Worker, Broker, media-build, installer, and verification outputs under this directory. The outputs are ignored by Git; commit only this guidance on `dev`, and do not add generated artifacts to `main` or a release source package.

The build scripts use `WinManager/` and `Broker/` subdirectories by default. GitHub Actions uses `ci/` and uploads only the portable ZIP and installer artifacts from its run.
