# Clo Reaper Studio Portfolio Workspace v1

**Schema:** `reaper.studio-portfolio.v1`  
**Semantic registry:** `frameworks/studio_portfolio.rpr`  
**Native host adapter:** `reaper/studio_portfolio.py`  
**Studio entry point:** `reaper/desktop.py`  
**Contract check:** `applications/studio_experience/portfolio_checks.rpr`  
**Maturity:** native portfolio shell implemented on the existing Tk/ttk desktop host; product-specific integrations remain independently gated.

## Purpose

The Portfolio Workspace is a single native control surface inside Clo Reaper Studio for the linked Ivan-VHS repositories. It presents project identity, capability inventory, source maturity, local repository location, and the commands that can be resolved against the current host.

It is an orchestration surface, not a second runtime for the products. Reaper owns the catalogue, navigation, maturity labels, action allow-list, and host interaction. Each repository remains authoritative for its own data model, processing engine, device access, and domain behavior.

## Workspace layout

The window uses a native three-column workbench:

- **Repository rail:** the nine current project checkouts.
- **Primary surface:** feature inventory, maturity state, action bar and command output.
- **Inspector:** repository location, product boundary, selected feature detail and trust notes.
- **Activity output:** bounded command result text and exit status.

The window is reachable from **Tools → Portfolio Workspace**, the Studio command palette, or `Ctrl+Shift+P`. It is a separate Toplevel window so the existing editor, debugger, output tabs, and F5 / Shift+F5 / F9 contracts remain unchanged.

## Registered repositories

| Project | Workspace role | Source-backed capability boundary |
|---|---|---|
| Reaper | Language IDE and Studio | Editor, reference runtime, diagnostics and debugger; C17 parity remains partial |
| DAK | OS and Mora desktop ecosystem | Kernel/native desktop integration is in progress; app maturity varies by app |
| Pytyliki | CPU diagnostics and benchmarks | Read-only host profile and bounded measurement/report workflows |
| OPlague | Device and driver inspection | Read-only inventory, bounded package metadata and evidence review |
| VentuSample | Sample/beat production | Deterministic offline generation, DSP and PCM16 export; not a live DAW |
| Kaskad | Mathematical research | Exact finite K3 arithmetic and research records; computation is not proof |
| Ynifed | Decision archive and graph tooling | Local archive, read-only YNI graph tracer and alpha proof prototype |
| MEMENTO | Local-first tasks and memos | RIFT records, deterministic projections and local Capsules; no cloud push |
| SAM | Safe Auto-Merge | Explicit allow-list, fail-closed eligibility and dry-run/host adapter boundaries |

The full feature inventory and its maturity labels are stored in the Reaper-native registry. A feature marked `specified`, `partial`, `alpha`, `evidence-dependent`, or `not supported` is not presented as a completed service.

## Local workspace configuration

By default the host expects sibling checkouts beneath the workspace root inferred from the Reaper source tree:

```text
workspace/
  Reaper/
  DAK/
  Pytyliki/
  OPlague/
  VentuSample/
  Kaskad/
  Ynifed/
  MEMENTO/
  SAM/
```

Set `REAPER_WORKSPACE_ROOT` to override the common parent. A single checkout can be redirected with `REAPER_REPO_DAK`, `REAPER_REPO_PYTYLIKI`, `REAPER_REPO_OPLAGUE`, `REAPER_REPO_VENTUSAMPLE`, `REAPER_REPO_KASKAD`, `REAPER_REPO_YNIFED`, `REAPER_REPO_MEMENTO`, `REAPER_REPO_SAM`, or `REAPER_REPO_REAPER`.

The resolver never changes the process working directory. An absent checkout or unverified executable is reported as unavailable.

## Enabled host actions

The first adapter set is intentionally narrow and source-backed:

| Project | Action | Resolver behavior |
|---|---|---|
| Any registered project | Open repository | Opens the selected local checkout folder |
| Pytyliki | CPU profile | Runs `pytyliki-workbench-cli --profile --json` when the documented build target exists |
| Pytyliki | Benchmark | Runs the bounded suite with three repeats and JSON output |
| OPlague | Inspect package | Runs `tools/udrv_inspector.py <selected-file> --json` for an existing local input |
| Pytyliki, OPlague, Kaskad, Ynifed | Launch workbench | Starts the verified Python desktop entrypoint, if present |
| VentuSample, MEMENTO | Launch native desktop | Starts the named CMake desktop target only when the built executable exists |
| SAM | Fleet dry-run | Runs the repository script with `DRY_RUN=1` and its explicit federation configuration |

All subprocess calls use argv arrays, `shell=False`, a fixed repository working directory, timeouts, captured output, and bounded display buffers. Package inspection requires an existing file within the configured workspace root. The SAM action is explicitly a dry-run; it does not request a merge.

Other repositories appear in the same workspace with their feature inventory and maturity. A desktop launch command is not guessed when the exact entrypoint or packaged binary is not verified in the checkout. These controls become available only when a versioned product adapter is added and tested.

## Trust and product boundaries

- OPlague remains read-only: no driver install, load, enable/disable, firmware write, or package execution.
- Pytyliki measures and reports; it does not tune clocks, voltage, firmware, scheduling, affinity, or devices.
- VentuSample remains an offline render engine; the Portfolio Workspace does not turn it into a live audio engine or plug-in host.
- Kaskad distinguishes finite computation, claims, assumptions, counterexamples, and proof records.
- Ynifed's graph tracer does not fetch or mutate remote repositories.
- MEMENTO remains local-first; the shell does not invent cloud synchronization or push delivery.
- SAM's control plane remains fail-closed. GitHub retains the final merge decision; the workspace exposes no force-push or protection bypass.
- DAK concepts are labelled by their actual implementation stage. The presence of a catalogue entry does not prove kernel, compositor, IPC, driver, or app-service integration.

## Verification

The Python adapter tests cover the nine-project registry, maturity completeness, repository path overrides, documented CLI argv, SAM dry-run environment, package input confinement, unknown-action rejection, and immutable catalogue snapshots.

The Reaper-native contract check validates all nine records, non-empty feature lists, unique product/feature IDs, and unknown-product behavior:

```sh
pytest -q tests/test_studio_portfolio.py tests/test_studio_portfolio_entrypoint.py
pytest -q tests/test_studio_portfolio_contract.py
```

The full Studio Experience check also asserts that the legacy six-profile Studio view-model remains intact while the separate portfolio registry contains nine repositories.
