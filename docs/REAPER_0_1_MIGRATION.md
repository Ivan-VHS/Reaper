# Reaper 0.1.0 → 0.2 compatibility and migration

**Status:** implemented compatibility slice  
**Canonical grammar:** Reaper 0.2  
**Source format:** `.rpr`

The uploaded 0.1.0 package was a compact Python-hosted reference interpreter. The current Reaper repository already has the canonical 0.2 frontend, tree-walk runtime, verified bytecode VM, source-aware diagnostics and bounded host-resource APIs. This migration therefore ports the old program surface into the existing language; it does not introduce a second lexer, parser or runtime.

## Preserved language concepts

| 0.1 surface | Canonical 0.2 spelling |
|---|---|
| `make`, `vary`, `change` | preserved |
| `craft`, `yield` | preserved |
| `emit` | preserved |
| `if / else`, `while` | supported |
| `each` | supported iteration form |
| `stop / skip` | `break / continue` |
| `fail` | `throw` |
| `try / rescue` | `attempt / recover / finally` |
| `::` first-argument composition | preserved |
| module import | `import "module.rpr" as name`; exports are explicit |

## Built-in compatibility additions

The canonical runtime now supplies bounded aliases for the commonly used 0.1 names:

- `min(values)`, `max(values)`: non-empty comparable sequences; comparisons are step-budgeted.
- `sort(values, ...options)`: the same stable ordering contract as `sorted`.
- `abs(number)`, `floor(number)`, `sqrt(number)`: finite numeric inputs; booleans are rejected.
- `json_parse(text)`, `json_text(value)`: aliases of deterministic, size-limited `json_decode` / `json_encode`.
- `args()`: alias of `program_args()`.

The aliases are registered in both the runtime and static-call signature catalog. They are available to the tree-walk and bytecode execution paths through the shared built-in environment.

## Deliberate API changes

The old `read_file` / `write_file` helpers are not reintroduced as ambient path-based I/O. Reaper 0.2 uses explicit managed-resource operations (`file_open`, `file_read`, `file_write`, `file_close`, or `with_file`) and bounded JSON helpers. Native FFI remains opt-in and capability-gated.

The old 0.1 copy-on-write indexed assignment form (`change values[0] := ...`) is not parsed as assignment syntax in 0.2. Use `list_set(values, index, value)` for one list level or `set_path(value, [segments...], replacement)` for nested list/map updates. These helpers clone each container along the edited path and leave the original value unchanged. Map edits can also use `put`, `merge`, `pick`, and `omit`; collection transformations include `push`, `take`, `drop`, and `concat`.

## Verification

The executable fixture `tests/legacy_0_1_compatibility.rpr` is loaded by the Python differential test harness and run through both `treewalk` and `vm`. The fixture covers closures, flow composition, collection callbacks, legacy built-in aliases, JSON round-trips, argument aliases, loops and structured recovery.

Run:

```sh
python -m unittest tests.test_legacy_0_1_compatibility -v
python -m reaper --engine treewalk tests/legacy_0_1_compatibility.rpr
python -m reaper --engine vm tests/legacy_0_1_compatibility.rpr
python -m reaper examples/migration_0_1/main.rpr
```

The Python reference runtime remains the current authoritative executable implementation outside the Reaper-authored compiler slices. A complete Python-free Stage 0/1/2 self-hosting proof is still a separate migration gate.
