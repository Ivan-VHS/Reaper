# Reaper Unified Golden Runner v1

The repository has several golden-test implementations because they exercise different language surfaces. They are now invoked through one top-level command and produce one aggregate result.

## One command

After configuring and building the C17 runner:

```sh
cmake -S . -B build -DREAPER_BUILD_TESTS=ON
cmake --build build --target reaper-frontend-golden-tests --parallel
python scripts/golden_runner.py
```

To let the command build the C17 target when it is missing:

```sh
python scripts/golden_runner.py --build
```

Machine-readable report:

```sh
python scripts/golden_runner.py --json --output build/golden-report.json
```

## Included suites

| Unified suite | Existing implementation | Coverage |
|---|---|---|
| `native-c17-frontend` | `tests/golden_runner.c` | Native lexer/Pratt-expression parser, AST invariants, positive/negative cases, parser reuse after failures, stable diagnostic codes |
| `reaper-selfhost` | `selfhost/reaper_test_runner.rpr` | Reaper-authored bootstrap tests, including `frontend_golden_runner.rpr`, the full-program golden corpus, line-boundary recovery and parser recovery |
| `semantic-conformance` | `tests/test_conformance.py` | Tree-walk/VM parity, AST and IR golden projections, and explicitly supported native fixtures |

The backend-specific runners are intentionally retained as adapters. Combining their parser implementations into one source file would erase real boundaries: the C17 expression parser and Reaper-authored full-program parser do not expose identical APIs or semantics. The unified runner consolidates execution, exit status, diagnostics/log capture and reporting without pretending those implementations are interchangeable.

## Options

- `--c17-runner PATH`: use a C17 runner at an explicit path.
- `--build`: build the C17 target when it is missing from the build directory.
- `--build-dir PATH`: select the CMake build directory (default: `build`).
- `--timeout SECONDS`: per-suite timeout (default: 300).
- `--skip-c17`, `--skip-selfhost`, `--skip-conformance`: skip a specific adapter.
- `--json`: print the aggregate JSON report.
- `--output PATH`: write the JSON report atomically.
- `--verbose`: include captured output from successful suites.

The aggregate schema is `reaper.golden-runner/v1`. A suite is successful only when its process exits successfully and its adapter-specific report/success marker is valid. Missing executables, malformed reports and timeouts fail closed.
