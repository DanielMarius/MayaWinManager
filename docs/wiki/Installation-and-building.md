# Installation and building

## Choose a distribution

The [GitHub releases](https://github.com/DanielMarius/MayaWinManager/releases) contain the published x64 ZIP and installer. GitHub Actions produces **unsigned** packages. The Manager requires locally trusted Authenticode signatures on the Manager, Worker and Broker executables. An unsigned package cannot be launched successfully as shipped. Read [Code signing and Windows issues](Code-signing-and-Windows-issues) before building.

The published 0.0.9 and 1.0.9 portable ZIPs omit the starter skills. Their installers include the skills. For a portable installation, copy the skills directory from the matching source tag beside MayaNative.exe. Future ZIP builds include and verify the skills directory.

## Build on Windows

1. Install Visual Studio 2022 C++ x64 build tools and the Windows SDK. Install the WebView2 Evergreen Runtime if you want the private Agent browser. The build obtains a pinned WebView2 SDK from NuGet and verifies its hash.
2. Place the Manager source directly under the Maya checkout, alongside Maya's maya.py. Install Maya and its own dependencies using [Project Maya's instructions](https://github.com/mw00/project-maya/blob/main/docs/WINDOWS.md).
3. Make the local code-signing certificate available in your own Windows certificate stores as described in the signing guide. Protect its private key.
4. From the Manager source directory run **.\build.ps1 -CandidateOnly -KeepBuildScratch** to build and verify without replacing the running application. The output path is printed. The usual build.ps1 replaces the local Manager and Worker after making backups. Close the Manager before replacing its binaries.
5. Build the optional Broker with **.\Broker\build.ps1 -CandidateOnly** and follow the Broker preflight. The normal Broker build uses the same local signing identity.

The Manager runs as the signed-in user. Maya is a separate process. Select a Maya root in the installer or use the default Program Files location. Protected installation locations can require Windows administrator approval. See [Pages and controls](Pages-and-controls) for the UI.
