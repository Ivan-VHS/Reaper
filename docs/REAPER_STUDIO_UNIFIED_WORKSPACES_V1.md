# Reaper Studio — Unified Workspaces v1

**Implementation:** `reaper/desktop.py` and `reaper/studio_workspaces.py`  
**Host:** existing Tkinter Reaper Studio desktop application  
**Navigation:** persistent native notebook pages; `Ctrl+Alt+1` through `Ctrl+Alt+7`  
**Tests:** `tests/test_studio_workspaces.py`

## Workspaces

| ID | Page | Existing entry points |
|---|---|---|
| `ide` | IDE | Editor, project tree, parser/typechecker, run output |
| `engine` | Game Engine | Reaper game logic, 2D physics solver, GPU/audio/input/network contracts, conformance fixtures and HYR architecture |
| `visual` | GUI / UX | Existing RGUI and UI/UX builders |
| `runtime` | Runtime | Reaper interpreter, source checks, AST inspection and cooperative debugger |
| `embedded` | Embedded C | MCU target discovery, source inspection and build-plan generation |
| `products` | Products | Internal product catalogue and plugin host API |
| `research` | Research | Existing local Kaskad Workbench entry point |

## Lifecycle and state

All pages are created once and remain mounted in the same application window. Switching the selected page does not recreate the IDE editor, clear the output, close the open document, or discard the project tree. Engine and tooling source buttons route back to the canonical IDE editor; unsaved edits are protected by the existing save/discard/cancel prompt.

The notebook provides native mouse and keyboard navigation. The command palette lists every registered workspace. The registry uses stable IDs and is independent from page rendering so it can be tested without creating a Tk window.

## Capability truth

The Game Engine page exposes the existing Reaper-side source modules and conformance fixtures. The 2D fixed-point solver is Reaper source logic. GPU submission and physical audio/input/network operations remain capability-gated host boundaries; the Studio page does not claim a particular GPU device, audio endpoint or operating-system provider is installed.

HYR remains a separate embeddable runtime. The workspace opens its repository documentation; it does not duplicate HYR's simulation core inside the Reaper language runtime.

GUI builders, runtime/debugger, embedded C and research tools use their existing entry points. A catalogue card is only added when an actual source path or callable host action exists; missing native capabilities are not represented as successful operations.

## Verification

Run:

```sh
python -m unittest tests.test_studio_workspaces -v
python -m compileall -q reaper
```

The test file checks stable module IDs, canonical lookup and repository-relative source paths. Full desktop smoke testing still requires a graphical Tk session.
