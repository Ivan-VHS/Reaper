# Ivan-VHS Project Portfolio

> **Current authoritative inventory (2027-01-01):** the live GitHub-connected portfolio contains 13 repositories. Every user-assigned task requires a substantive contribution from every repository. The canonical roles, 13-row work order and CI gate are maintained in [ALL_REPOSITORIES_EXECUTION_STANDARD.md](../ALL_REPOSITORIES_EXECUTION_STANDARD.md) and [portfolio-work-order.json](../portfolio-work-order.json). The historical tables below are retained as reference material and do not define current portfolio membership.

**Maintainer namespace:** [Ivan-VHS on GitHub](https://github.com/Ivan-VHS)  
**Programming language:** [Reaper](https://github.com/Ivan-VHS/Reaper)  
**Operating-system project:** [DAK](https://github.com/Ivan-VHS/DAK) (repository slug: `DAK`)

| Repository | Current role |
|---|---|
| [Pytyliki](https://github.com/Ivan-VHS/Pytyliki) | C11 processor diagnostics, read-only discovery and bounded hardware measurements. |
| [Reaper](https://github.com/Ivan-VHS/Reaper) | Flow-first language/toolchain, Studio and canonical portfolio orchestration. |
| [OPlague](https://github.com/Ivan-VHS/OPlague) | Windows device/driver/package inspection and safety evidence. |
| [VentuSample](https://github.com/Ivan-VHS/VentuSample) | Sole audio-production owner: sample creation, DSP, rendering and workstation. |
| [DAK](https://github.com/Ivan-VHS/DAK) | DAK operating-system project, native platform and Mora desktop. |
| [Kaskad](https://github.com/Ivan-VHS/Kaskad) | K3 mathematical research corpus and exact reference implementation. |
| [SAM](https://github.com/Ivan-VHS/SAM) | Guarded GitHub PR, merge-queue and delivery control plane. |
| [Kungen](https://github.com/Ivan-VHS/Kungen) | Karate school methodology, curriculum and governance handbook. |
| [Potreby](https://github.com/Ivan-VHS/Potreby) | Native C++20 fighting-game project. |
| [DIND](https://github.com/Ivan-VHS/DIND) | Reaper-native video/animation planning and production orchestration. |
| [Noi](https://github.com/Ivan-VHS/Noi) | Offline-first video player and look-development workstation. |
| [Builder-UPT](https://github.com/Ivan-VHS/Builder-UPT) | Local build planning, guarded execution, receipts and release packaging. |
| [HopeYouRise](https://github.com/Ivan-VHS/HopeYouRise) | Reusable bounded C17 game-engine runtime (HYR), deterministic simulation and staged rendering foundations. |

## Historical project map (superseded by the current inventory above)

| Project | Scope | Canonical entry point |
|---|---|---|
| [DAK](https://github.com/Ivan-VHS/DAK) | Experimental x86_64 operating-system foundation, native platform contracts, host desktop and mobile shell. Kernel, host desktop and browser/PWA surfaces are distinct layers. | [README](https://github.com/Ivan-VHS/DAK#readme) · [Architecture](https://github.com/Ivan-VHS/DAK/blob/main/ARCHITECTURE.md) |
| [Reaper](https://github.com/Ivan-VHS/Reaper) | Flow-first programming language, semantic front end, Python reference runtime, Studio and a partial native C17 toolchain. | [README](https://github.com/Ivan-VHS/Reaper#readme) · [Language guide](https://github.com/Ivan-VHS/Reaper/blob/main/LANGUAGE.md) |
| [Pytyliki](https://github.com/Ivan-VHS/Pytyliki) | C11 processor and hardware diagnostics, bounded measurements, evidence reports and Workbench. The Pytyliki Core frontend is a bootstrap parser/type checker, not a completed native compiler/runtime. | [README](https://github.com/Ivan-VHS/Pytyliki#readme) · [Features](https://github.com/Ivan-VHS/Pytyliki/blob/main/docs/FEATURES.md) |
| [OPlague](https://github.com/Ivan-VHS/OPlague) | Read-only Windows device inventory, driver-package inspection, signature and compatibility evidence, and non-mutating review plans. It does not change devices or drivers. | [README](https://github.com/Ivan-VHS/OPlague#readme) · [Makefile](https://github.com/Ivan-VHS/OPlague/blob/main/Makefile) |
| [VentuSample](https://github.com/Ivan-VHS/VentuSample) | C11/C++20 audio generation, sample processing, offline rendering and an optional Qt workstation. DAW, playback and plug-in capabilities have explicit version and UI boundaries. | [README](https://github.com/Ivan-VHS/VentuSample#readme) · [Features](https://github.com/Ivan-VHS/VentuSample/blob/main/docs/FEATURES.md) |
| [Kaskad](https://github.com/Ivan-VHS/Kaskad) | Mathematical research corpus and exact Python reference implementation of the finite K3 positional system (radix 1000), with separate native research utilities. | [README](https://github.com/Ivan-VHS/Kaskad#readme) · [Research docs](https://github.com/Ivan-VHS/Kaskad/tree/main/docs) |
| [Ynifed](https://github.com/Ivan-VHS/Ynifed) | Engineering decision archive, bounded YNI federation language, Ynifed Data Language alpha and contract/proof compiler prototype. These components have separate execution boundaries. | [README](https://github.com/Ivan-VHS/Ynifed#readme) · [Architecture](https://github.com/Ivan-VHS/Ynifed/blob/main/ARCHITECTURE.md) |
| [MEMENTO](https://github.com/Ivan-VHS/MEMENTO) | Local-first task and context contracts built around typed RIFT records, validated workspace state and native persistence components. | [README](https://github.com/Ivan-VHS/MEMENTO#readme) · [Architecture](https://github.com/Ivan-VHS/MEMENTO/blob/main/ARCHITECTURE.md) |
| [SAM](https://github.com/Ivan-VHS/SAM) | Safe Auto-Merge policy and merge-queue control plane. Adapters evaluate eligibility; the GitHub adapter requests auto-merge and leaves final enforcement to repository rules. | [README](https://github.com/Ivan-VHS/SAM#readme) · [Makefile](https://github.com/Ivan-VHS/SAM/blob/main/Makefile) |
| [Kungen](https://github.com/Ivan-VHS/Kungen) | Structured martial-arts school handbook, method, terminology, visual identity and learning material. The repository's MkDocs site is the published reading surface. | [README](https://github.com/Ivan-VHS/Kungen#readme) · [MkDocs configuration](https://github.com/Ivan-VHS/Kungen/blob/main/mkdocs.yml) |

## Build and verification entry points

Run commands from the root of the named repository. These are repository-defined entry points; this index does not claim that a build or test was executed on the reader's machine.

| Repository | Baseline command | Notes |
|---|---|---|
| Pytyliki | `cmake -S . -B build -DBUILD_TESTING=ON && cmake --build build --config Release --parallel && ctest --test-dir build -C Release --output-on-failure` | CMake 3.16+, C11 compiler. Add platform-specific desktop packaging separately. |
| Reaper | `python -m pip install -e .` then `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DREAPER_BUILD_TESTS=ON && cmake --build build --parallel && ctest --test-dir build --output-on-failure` | Python reference package plus separate C17 native tests. Backend parity is not implied. |
| OPlague | `make check` | Runs the repository's Python and Rust checks, including Cargo tests, Clippy and desktop build. Requires the toolchains listed by the Makefile. |
| VentuSample | `cmake -S . -B build-core -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON && cmake --build build-core --parallel && ctest --test-dir build-core --output-on-failure` | Portable C11/C++20 engine tests; no Qt required for this configuration. |
| DAK | `cmake -S . -B build -DBUILD_TESTING=ON -DDAK_BUILD_NATIVE_MORA=OFF && cmake --build build --parallel && ctest --test-dir build --output-on-failure` | Host-side contract build; does not mean a complete bootable desktop OS is delivered. |
| Kaskad | `python -m pip install -e .` and `cmake -S . -B build && cmake --build build --parallel && ctest --test-dir build --output-on-failure` | Python K3 reference and native utilities are separate surfaces. |
| Ynifed | `python -m pip install -e .` and `cmake -S . -B build -DBUILD_TESTING=ON && cmake --build build --parallel && ctest --test-dir build --output-on-failure` | Install the optional `proof` extra only when using the Z3-backed proof adapter. |
| MEMENTO | `cmake -S . -B build -DBUILD_TESTING=ON && cmake --build build --parallel && ctest --test-dir build --output-on-failure` | Native contract libraries. The optional Qt desktop is configured separately from `apps/desktop`. |
| SAM | `make sam-verify` | Focused policy verification. `make test-all` is the broad multi-language and database test matrix and needs the corresponding runtimes/services. |
| Kungen | `python -m pip install -r requirements.txt && mkdocs build --strict` | Builds the documentation site with strict MkDocs validation. |

For the exact supported targets and optional dependencies, follow the repository's own README, build files and workflow definitions. Do not treat a configured target as proof of a successful build on every operating system.

## Cross-repository architecture

- **Reaper is the language/toolchain project.** Other repositories may carry Reaper integration contracts or examples, but their own native components retain their declared implementation language and ownership.
- **DAK is the operating-system project (repository slug: `DAK`).** Kernel foundation, native contracts, host desktop, browser shell and mobile PWA are separate execution surfaces. A host application or static preview is not evidence of kernel functionality.
- **Pytyliki and OPlague cover different hardware concerns.** Pytyliki focuses on processor/system diagnostics and bounded measurement; OPlague focuses on device and driver inventory with a separately controlled Windows lifecycle path.
- **VentuSample owns audio production functionality.** Audio generation, rendering, device playback and optional plug-in hosting must be documented according to their own verified targets.
- **Kaskad, Ynifed and MEMENTO own distinct data models.** Mathematical claims, engineering decisions and task/context state must not be conflated or presented as one storage/runtime layer.
- **SAM owns merge policy and orchestration.** It may request GitHub auto-merge, but repository protection and GitHub remain the final enforcement layer.
- **Kungen is a documentation-led learning project.** Its handbook and method material are separate from the software toolchain projects.

## Documentation contract

1. Each repository root README is the product landing page. It describes scope, quick start, supported builds, tests, release/install path, limitations and links to deeper documentation.
2. Localized root READMEs must describe the same capabilities and limitations as the primary README. Translation may adapt phrasing, not implementation status.
3. A nested README documents only its directory/component. It should link back to the root README and avoid copying portfolio-wide explanations.
4. Commands must be copied from current manifests, scripts or workflows. Label optional dependencies and host-specific requirements.
5. Distinguish implemented and tested behavior from partial implementations, prototypes, examples, research, proposals and roadmap items.
6. Never claim that a release, CI job, platform or hardware path is verified unless the corresponding artifact or successful run is available.
7. Use the canonical names **DAK** for the operating system and **Reaper** for the programming language; `DAK` remains the repository slug.

## Open implementation threads

A dated [portfolio inventory of open, potentially unimplemented GitHub threads](PORTFOLIO_UNIMPLEMENTED_THREADS_2026-12-24.md) records 52 open Issues across eight repositories, excludes the Potreby fighting game, and notes known PR overlaps and stale findings. Treat it as a snapshot; issue acceptance criteria and current checks remain authoritative.

## Component README catalog

The portfolio also maintains a [catalog of nested component README files](IVAN_VHS_README_CATALOG.md). Use it to navigate component, integration, example and subproject documentation without copying those documents into a single oversized README.

## Localized README navigation

The project landing pages remain independently maintained. Use the corresponding root README for translated product instructions; not every repository publishes every language.

| Project | English | Русский | Українська | 简体中文 |
|---|---|---|---|---|
| DAK | [README](https://github.com/Ivan-VHS/DAK/blob/main/README.md) | [README.ru](https://github.com/Ivan-VHS/DAK/blob/main/README.ru.md) | [README.uk](https://github.com/Ivan-VHS/DAK/blob/main/README.uk.md) | [README.zh-CN](https://github.com/Ivan-VHS/DAK/blob/main/README.zh-CN.md) |
| Reaper | [README](https://github.com/Ivan-VHS/Reaper/blob/main/README.md) | [README.ru](https://github.com/Ivan-VHS/Reaper/blob/main/README.ru.md) | [README.uk](https://github.com/Ivan-VHS/Reaper/blob/main/README.uk.md) | [README.zh-CN](https://github.com/Ivan-VHS/Reaper/blob/main/README.zh-CN.md) |
| Pytyliki | [README](https://github.com/Ivan-VHS/Pytyliki/blob/main/README.md) | [README.ru](https://github.com/Ivan-VHS/Pytyliki/blob/main/README.ru.md) | [README.uk](https://github.com/Ivan-VHS/Pytyliki/blob/main/README.uk.md) | [README.zh-CN](https://github.com/Ivan-VHS/Pytyliki/blob/main/README.zh-CN.md) |
| OPlague | [README](https://github.com/Ivan-VHS/OPlague/blob/main/README.md) | [README.ru](https://github.com/Ivan-VHS/OPlague/blob/main/README.ru.md) | [README.uk](https://github.com/Ivan-VHS/OPlague/blob/main/README.uk.md) | [README.zh-CN](https://github.com/Ivan-VHS/OPlague/blob/main/README.zh-CN.md) |
| VentuSample | [README](https://github.com/Ivan-VHS/VentuSample/blob/main/README.md) | [README.ru](https://github.com/Ivan-VHS/VentuSample/blob/main/README.ru.md) | [README.uk](https://github.com/Ivan-VHS/VentuSample/blob/main/README.uk.md) | [README.zh-CN](https://github.com/Ivan-VHS/VentuSample/blob/main/README.zh-CN.md) |
| Kaskad | [README.en](https://github.com/Ivan-VHS/Kaskad/blob/main/README.en.md) | [README.ru](https://github.com/Ivan-VHS/Kaskad/blob/main/README.ru.md) | [README.uk](https://github.com/Ivan-VHS/Kaskad/blob/main/README.uk.md) | [README.zh-CN](https://github.com/Ivan-VHS/Kaskad/blob/main/README.zh-CN.md) |
| Ynifed | [README](https://github.com/Ivan-VHS/Ynifed/blob/main/README.md) | [README.ru](https://github.com/Ivan-VHS/Ynifed/blob/main/README.ru.md) | [README.uk](https://github.com/Ivan-VHS/Ynifed/blob/main/README.uk.md) | [README.zh-CN](https://github.com/Ivan-VHS/Ynifed/blob/main/README.zh-CN.md) |
| MEMENTO | [README](https://github.com/Ivan-VHS/MEMENTO/blob/main/README.md) | [README.ru](https://github.com/Ivan-VHS/MEMENTO/blob/main/README.ru.md) | [README.uk](https://github.com/Ivan-VHS/MEMENTO/blob/main/README.uk.md) | [README.zh-CN](https://github.com/Ivan-VHS/MEMENTO/blob/main/README.zh-CN.md) |
| SAM | [README](https://github.com/Ivan-VHS/SAM/blob/main/README.md) | [README.ru](https://github.com/Ivan-VHS/SAM/blob/main/README.ru.md) | [README.uk](https://github.com/Ivan-VHS/SAM/blob/main/README.uk.md) | [README.zh-CN](https://github.com/Ivan-VHS/SAM/blob/main/README.zh-CN.md) |
| Kungen | — | [README](https://github.com/Ivan-VHS/Kungen/blob/main/README.md) | — | — |

This index is maintained centrally; product-specific setup, API references and detailed limitations remain in each project's own documentation.
