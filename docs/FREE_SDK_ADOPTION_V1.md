# Free SDK adoption and Qt-shaped capability map

**Policy owner:** Reaper  
**Registry source:** `applications/toolforge/free_sdk_registry.rpr`  
**Conformance:** `tests/free_sdk_registry_contracts.rpr`  
**State:** reviewed seed catalog; candidate registration only

## Scope

The supplied 500-item list is a discovery catalog, not a dependency lockfile. It mixes libraries, platform SDKs, commercial products, packages that are not named consistently across distributions, and candidates whose license terms may differ by version, file or optional component.

This first adoption slice registers 13 upstream projects with a documented permissive/public-domain licensing route. It does **not** download, vendor, build, link or execute those libraries. Every entry remains `candidate_not_installed`; a later integration must pin an upstream release/commit, inspect the exact files and notices, add a platform-specific package declaration, and pass the owning repository's build and behavior tests.

## Reviewed seed catalog

| SDK | Recorded license | Primary owner | Intended boundary |
|---|---|---|---|
| SDL 3 | zlib | Pytyliki | Optional desktop input/window/audio host |
| GLFW | zlib | Pytyliki | Optional native window/input host |
| LVGL core | MIT | Pytyliki | Embedded/device UI only; excludes separately licensed LVGL Pro tools |
| Vulkan-Headers | Apache-2.0 selection | Pytyliki | Header/API contract; upstream contains file-specific exceptions |
| raylib | zlib | Potreby | Optional game/rendering host candidate |
| HarfBuzz | MIT selection | Reaper | Text shaping; per-directory notices/exceptions must be checked |
| ICU | Unicode-3.0 | Reaper | Unicode/localization services; preserve third-party notices |
| qpdf | Apache-2.0 | OPlague | PDF processing/report pipeline |
| CLAP | MIT | VentuSample | Audio plug-in ABI |
| miniaudio | MIT-0 selection | VentuSample | Audio device/backend layer |
| DuckDB | MIT | Kaskad | Optional analytical query engine |
| PostgreSQL | PostgreSQL License | OPlague | Separate service/client boundary |
| SQLite core | Public domain (upstream statement) | Kaskad | Embedded metadata/evidence store |

The SQLite label `Public-Domain-SQLite` is a local descriptive marker, not an SPDX license identifier. The selected license identifier for miniaudio is MIT-0; upstream also describes a public-domain option. Vulkan-Headers, HarfBuzz and ICU each require a file-level notice/exception audit; a repository-wide label must not override an individual file's license.

The registry deliberately refuses unknown/custom/commercial terms. Copyleft licenses are recognized as free-software licenses but remain in `REVIEW_REQUIRED` or `BLOCKED` states depending on the linkage boundary. A process boundary alone is not a legal safe harbor.

## Qt-shaped surfaces and current replacement limits

This is a capability map, not a Qt source/API/ABI compatibility implementation:

| Qt-shaped area | Existing Reaper surface | Status |
|---|---|---|
| Core/package services | Toolforge package and WorkGraph contracts | Policy implemented; not Qt Core API parity |
| GUI/widgets | Studio dimension constructors and native UI scene contract | Host adapter partial |
| Graphics/shaders | Graphics minimums semantic scene model | Native GPU/raster host required |
| Network | Toolforge host-bound operation policy | Host contract only; no transport parity |
| Text/localization | HarfBuzz and ICU candidates | Not installed or linked |
| Multimedia/audio | VentuSample and Pytyliki ownership | External domain implementation; no Qt Multimedia API parity |
| SQL/storage | SQLite, DuckDB and PostgreSQL candidates | No Qt SQL driver parity |
| Test/tooling | Reaper-native conformance fixtures | Partial; no Qt Test compatibility claim |

A complete Qt 6 analogue would require separate implementations and parity suites for each module, ABI/FFI boundaries, native platform backends, rendering/input/accessibility, threading, network transports, database drivers, multimedia devices/codecs, tooling and deployment. This commit does not claim that work is complete.

## Adoption gates

1. Select one library release and record immutable version/tag/commit and source archive digest.
2. Audit the exact license files and all bundled/optional third-party components; preserve LICENSE/NOTICE and attribution materials.
3. Choose a target-specific package manager declaration (vcpkg, Conan, OS package, or CMake FetchContent) without making optional SDKs mandatory.
4. Keep native OS, GPU, device and audio calls behind the versioned Pytyliki host ABI and explicit capabilities.
5. Add positive, negative, platform and behavior-parity tests in the owning repository.
6. Build and test the real application on each claimed platform before publishing installers/releases.

Do not copy original DAK repository content: its current LICENSE explicitly grants no reuse rights. Independently licensed third-party dependencies may be assessed from their own upstream license files, but this does not license DAK's own content.

## Verification commands

```sh
python -m pip install --no-deps -e .
python -m reaper tests/free_sdk_registry_contracts.rpr
python -m reaper applications/toolforge/main.rpr
```
