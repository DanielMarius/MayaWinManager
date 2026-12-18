# Code signing and Windows issues

## Current signing policy

Local builds use the self-signed certificate Maya Win-Manager Local Publisher. The Manager, Worker and Broker build scripts sign their executables and verify Authenticode. Win-Manager requires a valid signature and a matching certificate with a private key in the current user's Personal store. The build also checks that the certificate is trusted in the current user's Root and TrustedPublisher stores.

GitHub Actions has no private signing key. Its ZIP and installer filenames include unsigned. They are build outputs for inspection and local rebuilding. Git-signed commits and tags do not sign Windows executables. A self-signed certificate is trusted only where explicitly installed and does not provide public SmartScreen reputation.

## Build and verify locally

Use a code-signing certificate you control with the code-signing EKU and private key in Cert:\CurrentUser\My. Trust its public certificate in the current user's Root and TrustedPublisher stores only after verifying its identity and understanding the trust implications. The local build scripts locate the named certificate. Keep the private key out of Git and never share it.

Run .\build.ps1 -CandidateOnly -KeepBuildScratch and .\Broker\build.ps1 -CandidateOnly from the source directory. Verify the resulting executables with Get-AuthenticodeSignature. For an installer, build it with Inno Setup from the signed candidate files, then sign and verify the installer with SignTool. Signing only the outer installer does not sign the files it contains. Distribute only after verifying every payload.

## Windows Defender, Run anyway and Run as

- **Defender detection** can be a real detection or a false positive. Check Protection history and the file hash, verify the publisher and source, and submit suspected false positives to [Microsoft Security Intelligence](https://www.microsoft.com/en-us/wdsi/filesubmission). Do not disable Defender or allow an unverified file.
- **SmartScreen / Open File warning** reflects reputation, origin and policy. A locally self-signed build may still show an unknown-publisher or Run anyway prompt on another PC. A trusted public signing certificate can improve distribution trust but does not guarantee no warning.
- **Run as administrator / UAC** is a separate Windows privilege prompt. The Manager uses an asInvoker manifest. Installing to Program Files or changing protected locations may still require approval even for a signed file.

Building locally from reviewed source and signing with your own trusted certificate gives the Manager a verifiable local signer. It does not guarantee a clean malware verdict, grant administrator rights or establish public reputation. See [Microsoft SmartScreen guidance](https://learn.microsoft.com/en-us/windows/apps/package-and-deploy/smartscreen-reputation).

## Report an issue

Open [GitHub Issues](https://github.com/DanielMarius/MayaWinManager/issues) with the version, channel, Windows version, exact warning, file SHA-256, source URL and signature status. Remove API keys, tokens and personal data from logs. A screenshot alone cannot establish whether a file is safe.
