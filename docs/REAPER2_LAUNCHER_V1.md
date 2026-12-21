# Reaper2 — ecosystem launcher

**Status:** implemented source-preview baseline  
**Product:** Reaper2  
**Host UI:** Python standard-library Tkinter  
**Native planning primitive:** C17 package dependency closure and deterministic ordering

## Product role

Reaper2 is the catalog, per-user installer and launch surface for the Reaper software ecosystem. Its interaction model is a desktop library: browse components, search and filter, select several packages, install or activate them, inspect installed items, update pinned sources and remove components.

The Reaper language and runtime remain the foundation of the ecosystem. Reaper2 is a separate product surface; it does not rename, replace or fork the language.

## Current catalog

| Component | Distribution type | Installation behavior |
|---|---|---|
| Reaper Studio | Bundled component | Activates the installed Studio entry point |
| 19 Reaper application tools | Bundled components | Activates selected tool IDs in the per-user registry; the shared Reaper package files are not copied |
| Pytyliki | Pinned Git source | Checks out the catalog's exact commit under the Reaper2 data directory |
| OPlague | Pinned Git source | Checks out the catalog's exact commit under the Reaper2 data directory |
| VentuSample | Pinned Git source | Checks out the catalog's exact commit under the Reaper2 data directory |

The external source catalog is reaper/reaper2_catalog.v1.json. Each repository entry pins a 40-character commit ID. The current preview releases for these three repositories have no attached binary assets. Therefore Reaper2 labels and installs them as source checkouts; it does not pretend that their executables or desktop builds have been installed.

## Install and use

Install the Reaper package with Python 3.10 or newer, then open the desktop client:

~~~sh
python -m pip install -e .
reaper2
~~~

Useful command-line operations:

~~~sh
reaper2 list
reaper2 list --installed-only --json
reaper2 install reaper-studio tool-game-tuner
reaper2 install pytyliki oplage ventusample
reaper2 verify
reaper2 update
reaper2 remove tool-game-tuner
~~~

Git is required only for external source packages. Reaper2 does not request administrator rights. The GUI keeps network installation work off the Tk event thread.

## Installation behavior and trust boundary

- Bundled components are already present in the Reaper distribution. Installing one creates or updates its per-user activation record; it does not duplicate source files.
- External projects use a fixed GitHub HTTPS origin and the full catalog commit ID. Reaper2 checks the final origin and HEAD before activating the source directory.
- External checkouts are staged under the Reaper2 data root and moved into place only after the checkout matches the pin. The installation registry is written through a same-directory temporary file and atomic replacement. A failed state update restores the previous source directory.
- Each package operation is atomic. A multi-package selection is dependency ordered, but it is not a single all-or-nothing transaction: packages completed before a later failure remain installed and are reported by the command. Before an update or reinstall, Reaper2 checks tracked and untracked working-tree changes and refuses to replace a modified checkout.
- Installation never runs checked-out code, shell scripts, package hooks or build commands. It does not build Pytyliki, OPlague or VentuSample.
- The Git adapter pins source identity but does not verify a signed release or a commit signature. HTTPS transport and a fixed commit are not represented as publisher-signature verification.
- A Git LFS pointer, if present in a source repository, is not materialized by the source installer. The source checkout must be inspected before treating it as a complete build workspace.
- Removing a bundled component disables its Reaper2 registry entry; it does not uninstall the shared Reaper runtime. Removing a source package deletes only its managed sources/<package-id> directory after the state transition succeeds.

## Data locations

The default installation registry is stored in the platform's user data directory:

- Windows: %LOCALAPPDATA%/Reaper2
- macOS: ~/Library/Application Support/Reaper2
- Linux and other Unix hosts: $XDG_DATA_HOME/Reaper2, or ~/.local/share/Reaper2

The root can be overridden with --root. Symbolic-link metadata files and managed source paths that escape the Reaper2 directory are rejected.

## Implementation surfaces

- reaper/reaper2_catalog.v1.json — pinned external source catalog.
- reaper/reaper2.py — catalog validation, activation registry, Git checkout, update, removal and verification CLI.
- reaper/reaper2_ui.py — desktop catalog and batch-selection UI.
- include/reaper/reaper2_catalog.h and src/reaper2_catalog.c — native dependency closure and stable install ordering.
- tests/test_reaper2.py and tests/test_reaper2_catalog.c — host and native regression coverage.

The native C selector is a planning primitive only. It does not download, verify signatures, write files, launch processes or grant privileged package-install effects. The hosted Reaper2 adapter is also not a DAK system package manager.
