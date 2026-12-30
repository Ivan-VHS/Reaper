# DAK Device Deployment v1

## Purpose

DAK Deploy is the cross-platform discovery and download client for the official DAK and DAK ANTHEM release artifacts. Reaper owns the readable deployment policy and Python host adapter. The existing C17 ivhs-installer-host probe supplies native host facts to the wider Reaper toolchain; the download command itself uses explicit target IDs rather than guessing that a host CPU is also the intended installation target.

DAK remains the owner of OS boot, trust, approval, recovery and any future device-specific installation broker. DAK Deploy does not replace that broker.

## Delivery matrix

| Target ID | Artifact | Intended device | Current boundary |
|---|---|---|---|
| dak-stage1-iso | DAK-Stage1-x86_64.iso | x86_64 PC | Experimental Stage 1 boot image, not a complete desktop installer |
| dak-anthem-pwa | DAK-ANTHEM-pwa.zip | Phones, tablets and desktop browsers with PWA support | Requires hosting over HTTPS and browser install / Add to Home Screen |
| dak-anthem-android | DAK-ANTHEM-android-debug-universal.apk | Android arm64-v8a or x86_64, API 26+ | Debug-signed preview APK; not a production-signed store release |

The Android target is intentionally limited to the ABIs declared by the current Gradle project. The PWA path is the broad mobile path for iOS/iPadOS and additional devices with a compatible browser. It does not replace iOS or install a DAK kernel on a phone.

## Commands

Install the Reaper source package (Python 3.10+):

    python -m pip install -e .
    dak-deploy catalog
    dak-deploy plan --all --prerelease
    dak-deploy plan --target dak-stage1-iso --prerelease
    dak-deploy download --target dak-stage1-iso --prerelease --output-dir ./downloads/DAK
    dak-deploy download --target dak-anthem-pwa --prerelease --output-dir ./downloads/DAK
    dak-deploy download --target dak-anthem-android --prerelease --output-dir ./downloads/DAK

The prerelease flag is explicit because the current DAK boot image and Android companion are experimental/preview delivery channels. A target is catalogued before its first release; plan reports unavailable until the matching official release asset is actually published.

## Trust and safety

- The catalog is pinned to the single repository Ivan-VHS/DAK; arbitrary repository URLs are rejected.
- Only exact, catalogued artifact filenames from that repository's HTTPS GitHub Releases endpoint are accepted.
- SHA-256 from GitHub release asset metadata is mandatory. Missing digests fail closed.
- Release and artifact sizes are bounded. Downloads are streamed to a .part file, verified, then atomically renamed.
- A JSON sidecar records the release, target, byte count, digest and next-step instructions.
- Existing files are never overwritten; downloaded files are never executed.
- The tool does not format or write USB media, change bootloader state, request administrator privileges, flash firmware, or install a mobile ROM.
- A successful checksum proves that the downloaded bytes match the publisher's release digest; it is not a hardware compatibility certification or a cryptographic publisher signature.

## Publisher contract

The DAK release workflow publishes these exact names:

- DAK-Stage1-x86_64.iso
- DAK-ANTHEM-pwa.zip
- DAK-ANTHEM-android-debug-universal.apk
- SHA256SUMS.txt

Each release asset must expose a GitHub SHA-256 digest. Experimental builds are published as prereleases. The ISO and APK remain preview artifacts until their separate device, recovery, signing and physical-hardware qualification gates pass.
