# Code signing and Windows issues

## Current signing policy

Local builds use the self-signed certificate Maya Win-Manager Local Publisher. The Manager, Worker and Broker build scripts sign their executables and verify Authenticode. Win-Manager requires a valid signature and a matching certificate with a private key in the current user's Personal store. The build also checks that the certificate is trusted in the current user's Root and TrustedPublisher stores.

GitHub Actions has no private signing key. Its ZIP and installer filenames include unsigned. They are build outputs for inspection and local rebuilding. Git-signed commits and tags do not sign Windows executables. A self-signed certificate is trusted only where explicitly installed and does not provide public SmartScreen reputation.

## Build and verify locally

First review the source and verify the release tag. The GitHub ZIP and installer contain unsigned executables. Signing only the installer leaves its contents unsigned.

Install the Visual Studio 2022 C++ x64 tools and Windows SDK, including SignTool. The build downloads and verifies the pinned WebView2 SDK. The private WebView2 browser also needs the Evergreen Runtime.

### Prepare a local signing identity

Check your current user's Personal certificate store for a valid code-signing certificate named `Maya Win-Manager Local Publisher` with a private key. The build also requires that same certificate in your current user's Root and TrustedPublisher stores. Use your existing identity if it meets those checks.

```powershell
Get-ChildItem Cert:\CurrentUser\My |
    Where-Object Subject -eq 'CN=Maya Win-Manager Local Publisher' |
    Select-Object Subject, Thumbprint, HasPrivateKey, NotAfter, EnhancedKeyUsageList
```

If you have no suitable identity and choose to trust a new local self-signed certificate, the following commands create one for the current user. Adding a certificate to Root establishes trust for that user. Check the displayed thumbprint and only import the certificate you created and trust. This does not grant administrator rights or create public reputation.

```powershell
$cert = New-SelfSignedCertificate -Type CodeSigningCert `
    -Subject 'CN=Maya Win-Manager Local Publisher' `
    -CertStoreLocation 'Cert:\CurrentUser\My' `
    -KeyAlgorithm RSA -KeyLength 3072 -HashAlgorithm SHA256 `
    -KeyExportPolicy NonExportable -NotAfter (Get-Date).AddYears(2)
$cert | Select-Object Subject, Thumbprint, HasPrivateKey, NotAfter
$publicCert = Join-Path $env:TEMP ("maya-local-" + [guid]::NewGuid().ToString('N') + '.cer')
Export-Certificate -Cert $cert -FilePath $publicCert -NoClobber | Out-Null
Import-Certificate -FilePath $publicCert -CertStoreLocation 'Cert:\CurrentUser\Root' | Out-Null
Import-Certificate -FilePath $publicCert -CertStoreLocation 'Cert:\CurrentUser\TrustedPublisher' | Out-Null
```

The exported `.cer` contains only the public certificate. The private key remains in the Personal store. Do not copy private keys into the repository or release packages. A non-exportable key may need to be replaced if the Windows profile is lost.

### Build a release from source

Use a separate Maya checkout for testing. Set `$MayaRoot` to its absolute path, containing `maya.py`, and choose a new `WinManager` directory. This example builds the `0.0.9` Dev tag in a fresh clone. For `1.0.9`, use `v1.0.9` and `git switch -c main` in the fresh clone.

```powershell
$MayaRoot = 'C:\path\to\separate\Maya'
git clone --branch v0.0.9 --single-branch https://github.com/DanielMarius/MayaWinManager.git (Join-Path $MayaRoot 'WinManager')
Set-Location (Join-Path $MayaRoot 'WinManager')
git switch -c dev
.\build.ps1 -CandidateOnly -KeepBuildScratch
.\Broker\build.ps1 -CandidateOnly
```

The scripts print the candidate directories and verify the signatures. Candidate builds leave the installed Manager and running Maya unchanged. Verify the three executables with `Get-AuthenticodeSignature -LiteralPath <file>` and confirm `Status` is `Valid` and the signer matches your thumbprint. Use the signed candidate files together. Close the Manager before replacing installed files.

For an installer, use Inno Setup with the signed Manager and Broker candidate directories, then sign and verify the installer with SignTool. Signing only the outer installer leaves the payload unsigned. The current GitHub installer cannot pass the in-app local signature check as shipped.

See [New-SelfSignedCertificate](https://learn.microsoft.com/en-us/powershell/module/pki/new-selfsignedcertificate), [certificate store guidance](https://learn.microsoft.com/en-us/windows-server/identity/ad-cs/inspect-certificates-manage-certificate-stores) and [SignTool](https://learn.microsoft.com/en-us/windows/win32/seccrypto/using-signtool-to-sign-a-file).

## Windows Defender, Run anyway and Run as

- **Defender detection** can be a real detection or a false positive. Check Protection history and the file hash, verify the publisher and source, and submit suspected false positives to [Microsoft Security Intelligence](https://www.microsoft.com/en-us/wdsi/filesubmission). Do not disable Defender or allow an unverified file.
- **SmartScreen / Open File warning** reflects reputation, origin and policy. A locally self-signed build may still show an unknown-publisher or Run anyway prompt on another PC. A trusted public signing certificate can improve distribution trust but does not guarantee no warning.
- **Run as administrator / UAC** is a separate Windows privilege prompt. The Manager uses an asInvoker manifest. Installing to Program Files or changing protected locations may still require approval even for a signed file.

Building locally from reviewed source and signing with your own trusted certificate gives the Manager a verifiable local signer. It does not guarantee a clean malware verdict, grant administrator rights or establish public reputation. See [Microsoft SmartScreen guidance](https://learn.microsoft.com/en-us/windows/apps/package-and-deploy/smartscreen-reputation).

## Report an issue

Open [GitHub Issues](https://github.com/DanielMarius/MayaWinManager/issues) with the version, channel, Windows version, exact warning, file SHA-256, source URL and signature status. Remove API keys, tokens and personal data from logs. A screenshot alone cannot establish whether a file is safe.
