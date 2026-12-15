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

Build a standalone, self-contained zip application with Python 3.10+:

```sh
python tools/build_ivhs_installer_zipapp.py --output dist/ivhs-installer.pyz
python dist/ivhs-installer.pyz host --json
python dist/ivhs-installer.pyz catalog --json
```

Or install the Reaper package into an isolated Python environment:

```sh
python -m pip install .
ivhs-installer host --json
ivhs-installer catalog --json
ivhs-installer plan --all --json
ivhs-installer plan --app reaper-studio --target windows-x86_64 --json
ivhs-installer install --app reaper-studio
ivhs-installer list --json
ivhs-installer rollback reaper-studio
```

The installer defaults to a per-user data directory. It does not request administrator privileges. Native system package formats remain unavailable until a trusted DAK adapter is registered.

## Package discovery and trust

Catalog entries bind one package ID to one exact GitHub repository and its GitHub Releases API endpoint. The installer:

1. Prefers stable, non-draft releases. Preview releases require an explicit flag.
2. Accepts only a named artifact matched by the target selector.
3. Requires a SHA-256 digest from the release asset metadata before installation.
4. Requires HTTPS and a download URL under the declared repository's GitHub Releases path.
5. Applies download, entry-count, per-file, total-unpacked and compression-ratio limits.
6. Rejects absolute paths, traversal, duplicate entries, symlinks, hardlinks and special files.
7. Extracts into a fresh staging directory and promotes the completed package atomically.
8. Keeps previous versions for rollback and records the active version in local state.

Downloaded package contents are never executed by IVHS-Installer. Installation is a bounded file operation; application launch, privileged changes, device access and native package-manager effects are separate capabilities.

## Initial catalog and platform status

The initial catalog contains the published desktop products whose READMEs document Windows x64 package names: Reaper Studio, Pytyliki Workbench, OPlague Workbench, VentuSample, Kaskad Workbench, Ynifed Workbench and MEMENTO RIFT Workbench.

The initial target selector is windows-x86_64 for those products. This is an honest release-target inventory, not a statement that all applications run on all operating systems. Additional targets can be registered only when the project publishes and tests a matching package.

At the time of this implementation, the inspected latest Reaper, Pytyliki, OPlague, VentuSample and Kaskad releases were preview releases without assets. Ynifed and MEMENTO had no releases in the inspected release list. Therefore a release plan can correctly report unavailable packages until publishers attach matching assets and SHA-256 metadata.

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

## Next integration steps

1. Add a versioned DAK adapter for platform-specific package formats, trust policy, explicit approval and recovery.
2. Add Linux, macOS and further architecture selectors only alongside published, tested application artifacts.
3. Add signed provenance and catalog signing/verification before distributing a central catalog mirror.
4. Add reproducible package-build evidence and cross-platform release CI per application.
5. Add application launch integration separately from installation, behind explicit per-app capabilities.
