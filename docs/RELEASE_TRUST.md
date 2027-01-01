# Windows release trust

Reaper Studio's Windows workflow creates a standalone `Reaper-Studio.exe`, a portable ZIP, and an Inno Setup installer. Tagged builds can apply Authenticode signatures to the executable before it is packaged and to the installer after it is compiled. The existing release workflow creates GitHub provenance attestations for published assets.

## Configure signing

Create repository Actions secrets:

- `WINDOWS_SIGNING_CERT_BASE64`: Base64-encoded PFX with a trusted code-signing certificate and private key.
- `WINDOWS_SIGNING_CERT_PASSWORD`: PFX password.

Optional Actions variable: `WINDOWS_SIGNING_TIMESTAMP_URL` (defaults to `http://timestamp.digicert.com`).

Generate Base64 locally:

```powershell
[Convert]::ToBase64String([IO.File]::ReadAllBytes(".\publisher.pfx"))
```

Add them under **Settings → Secrets and variables → Actions**. Never commit the PFX, password, or private key. Signing is limited to tag-based releases.

The helper validates the certificate lifetime and Code Signing EKU, imports the identity temporarily into the current-user certificate store, signs with SHA-256 and an RFC 3161 timestamp, verifies the signature with SignTool and Windows Authenticode, then removes temporary certificate material. If secrets are absent, files remain unsigned.

## Verify release downloads

```powershell
Get-AuthenticodeSignature .\Reaper-Studio.exe | Format-List Status, StatusMessage, SignerCertificate
Get-AuthenticodeSignature .\Reaper-Studio-Setup.exe | Format-List Status, StatusMessage, SignerCertificate
```

Verify the published GitHub provenance from the downloaded asset:

```powershell
gh attestation verify .\Reaper-Studio-windows-x64.zip -R Ivan-VHS/Reaper
```

Publisher signatures and provenance attestations establish identity and origin; they do not disable SmartScreen or antivirus scanning or guarantee that a new download has established reputation.
