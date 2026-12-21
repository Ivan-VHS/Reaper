# Reaper — IVHS Package Installer

This repository contains a selective installer for its independently installable applications and optional component bundles.

## Open the installer

```sh
python .ivhs-package-manager/installer.py
```

The desktop selector is built with Python's standard-library Tkinter. It shows packages that have a verified source path or a declared build target. Embedded views without independent artifacts remain visible but are not offered as standalone installs.

## Command line

```sh
python .ivhs-package-manager/installer.py list
python .ivhs-package-manager/installer.py install workbench-cli --target ~/Applications/Reaper
python .ivhs-package-manager/installer.py verify --target ~/Applications/Reaper
python .ivhs-package-manager/installer.py remove workbench-cli --target ~/Applications/Reaper
```

Use package IDs from `list`. Replace `workbench-cli` with the selected ID for this repository.

## What installation does

- Copies only the selected package source paths, or builds the declared CMake/Cargo/Python target into its own package directory.
- Resolves declared package dependencies and records installed versions in `.ivhs-installed-packages.json`.
- Supports verification and removal of package-owned directories.
- Does **not** launch the program after installation.

Build packages require their native toolchain and optional SDKs. For example, Qt applications need the documented Qt version; missing build dependencies cause the install to fail rather than silently creating a fake package.

## Package catalogue

See [catalog.json](catalog.json) for the repository-specific child application and component registry. Each entry distinguishes a standalone application from a component embedded in its parent.
