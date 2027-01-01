# IVHS-Installer v1

**Owner:** Reaper coordination and package policy  
**Native host profile:** C17  
**Current host-I/O adapter:** Python 3.10+ compatibility surface  
**OS installation ownership:** DAK native adapters

IVHS-Installer is the unified first-party application installer for the Ivan-VHS ecosystem. It separates cross-project package policy from operating-system-specific installation. The current increment supplies catalog validation, dependency ordering, release discovery, SHA-256 verification, bounded archive extraction, per-user install state, version history and rollback.

## Architecture

- Reaper owns the package catalog, version policy, dependency closure, release selection and orchestration.
- Pytyliki is the owner for bounded native host mechanisms where a native service is needed.
- DAK owns native package trust, approval, system integration and recovery adapters. The current DAK adapter status is pending; the portable installer does not bypass it.
- C17 host probe emits the versioned ivhs.host.v1 OS/architecture profile. The Python fallback is an explicit compatibility adapter, not a claim that Reaper is already self-hosting this subsystem.
- Application publishers own their own build and release assets. IVHS-Installer never fabricates a binary or treats a source checkout as an installable app.

## Commands

Build the standalone IVHS coordinator (Python 3.10+):

```sh
python tools/build_ivhs_installer_zipapp.py --output dist/ivhs-installer.pyz
python dist/ivhs-installer.pyz host --json
python dist/ivhs-installer.pyz catalog --json
python dist/ivhs-installer.pyz plan --all --json
```

Install the Reaper package instead:

```sh
python -m pip install .
ivhs-installer plan --app reaper-studio --json
ivhs-installer install --app reaper-studio
ivhs-installer install --all
```

**Installation now routes through the DAK host broker by default.** The target machine must have the DAK `dak-app` command and its C11 `dak_app_install_policy` library available. The broker also requires GitHub CLI (`gh`) for build-attestation verification and an interactive approval bound to the exact app/version/target. Non-interactive install is denied unless the host embeds its own explicit approval callback.

DAK installs to a per-user application-data root without elevation. MORA reads the DAK installed-app registry and asks separately before launch. The optional `--backend portable` mode is a development-only Reaper file-store fallback; it is not the default and does not authenticate publishers.

## Package discovery and trust

Catalog entries bind one package ID to an exact GitHub repository, release API, per-project security epoch and target-specific artifact filename, archive format and launch entrypoint. A release is selectable only when GitHub supplies a matching asset with a valid SHA-256 digest and a positive immutable release ID (used as a monotonic release sequence).

IVHS-Installer prefers stable non-draft releases; preview releases require explicit opt-in. It accepts HTTPS assets from the declared repository's GitHub Releases endpoint only, with bounded download size and timeouts.

DAK then enforces the host transaction:

1. Recompute the downloaded archive SHA-256 and compare it with the release metadata.
2. Verify GitHub build attestation for the exact archive and the exact publishing repository.
3. Require a matching host target and C11 admission-policy approval of the package ID, version, repository, sequence, security epoch and payload bounds.
4. Obtain explicit user consent for the exact app/version/target/digest.
5. Extract to same-volume staging, reject traversal/absolute paths/hardlinks/devices/special files/duplicates/oversized entries, and allow only relative symlinks whose resolved targets remain within that package.
6. Verify the declared entrypoint, atomically publish the immutable version and update the install registry.
7. Keep previous versions for rollback; MORA validates the marker and every installed file hash before listing or launching.

SHA-256 detects corruption but is not publisher authentication. GitHub artifact attestation is the publisher-build provenance gate. Neither catalog presence nor a generated source archive makes a project installable.

## Application and platform matrix

The initial catalog contains Reaper Studio, Pytyliki Workbench, OPlague Workbench, VentuSample, Kaskad Workbench, Ynifed Workbench and MEMENTO RIFT Workbench.

| Host target | Package format | Maturity |
|---|---|---|
| Windows x86_64 | Project-specific ZIP | Release workflows being qualified |
| Linux x86_64 | TAR.GZ with portable host files/AppDir where Qt is required | Release workflows being qualified |
| macOS arm64 | ZIP containing a deployable `.app` bundle or app payload | Release workflows being qualified; Apple notarization not configured |

Windows, Linux and macOS selectors are declared, but a target becomes supported only after its project's release build, native GUI smoke test, archive publication and GitHub attestation all succeed. Additional CPU architectures and OS families remain unavailable until independently built and tested. macOS GitHub build attestation is not Developer ID signing/notarization.
## Verification

Run the installer tests:

```sh
python -m unittest tests.test_ivhs_installer -v
```

Run the native host profile test:

```sh
cmake -S . -B build -DREAPER_BUILD_TESTS=ON
cmake --build build --target ivhs-installer-host reaper-ivhs-installer-host-tests
ctest --test-dir build -R ivhs-installer-host --output-on-failure
```

These checks cover the host profile ABI and the installer trust/install state behavior. They do not certify every OS/architecture combination or any application package that has not been published and tested.

## Remaining integration steps

1. Complete DAK adapter CI and merge its C11/host-broker/MORA changes after review.
2. Run every application release matrix and fix platform-specific build or runtime failures before publishing a tag.
3. Configure Apple Developer ID signing/notarization for public macOS distribution.
4. Add further architectures only with matching builds, smoke tests and attested release assets.
5. Add an authenticated catalog mirror and publisher key/attestation policy without weakening exact-repository verification.
