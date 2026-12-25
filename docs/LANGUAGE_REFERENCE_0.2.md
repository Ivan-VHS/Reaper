# Reaper Language Reference 0.2

**Edition:** 0.2 reference-language slice  
**Executable reference:** Python 3.10+  
**Execution engines:** tree-walk interpreter and verified stack VM  
**Source extension:** `.rpr`

This document describes syntax that is parsed and executed by both reference engines. It deliberately separates executable behavior from lexical reservations, roadmap proposals and the partial C17 native track.

## 1. A complete runnable program

```reaper
import "math.rpr" as math

const limit = 10
let settings = {
    "name": "Reaper",
    "enabled": true,
    "limits": {"items": limit}
}

fn sum_until(values, stop) {
    mut total = 0
    for value in values {
        if value == stop {
            break
        }
        total = total + value
    }
    return total
}

fn label(config) {
    return config.name ?? "unnamed"
}

emit label(settings)
emit sum_until([1, 2, 3, 4, 5], 4)
emit "enabled" in settings
```

`::` remains the native flow operator: it passes a value to the next function or builtin. Existing `make`, `vary`, `change`, `craft`, `yield`, `emit`, `when`, `otherwise` and `each` syntax remains supported.

## 2. Declarations and assignment

| Form | Meaning |
|---|---|
| `let name = value` | Immutable binding |
| `const name = value` | Immutable binding; spelling alias for the same runtime contract |
| `mut name = value` | Mutable binding |
| `make name := value` | Existing immutable syntax |
| `vary name := value` | Existing mutable syntax |
| `name = value` | Assignment to an existing mutable binding |
| `change name := value` | Existing explicit assignment syntax |

A declaration cannot silently replace a name already defined in the same lexical scope. Assignment to an immutable binding is a runtime error. Unannotated declarations retain the dynamic reference-language behavior. The additive typed-local form `make name: u8 := value` / `vary name: i32 := value` is supported for `i8/u8/i16/u16/i32/u32/i64/u64`: the checker validates ranges and compatible assignments, and both reference engines enforce the declared width at runtime. This remains a bounded type-system slice, not a complete static type system.

## 3. Functions and return

```reaper
fn multiply(left, right) {
    return left * right
}

craft legacy(value) {
    yield value * 2
}

emit multiply(6, 7)
emit legacy(21)
```

`fn` and `craft` declare the same function type. `return` and `yield` have identical return semantics. Functions capture their lexical environment, require an exact argument count and are protected by the configured call-depth and execution-step limits. A return outside a function is rejected.

## 4. Conditions and loops

```reaper
mut total = 0
for item in [1, 2, 3, 4, 5] {
    if item == 2 {
        continue
    } else {
        total = total + item
    }
}

mut cursor = 0
while cursor < 10 {
    cursor = cursor + 1
    if cursor == 6 {
        break
    }
}
emit [total, cursor]
```

- `if / else` is equivalent to `when / otherwise`.
- `for value in collection` is equivalent to `each value in collection`.
- `while condition` is the direct loop form; legacy `loop while condition` remains accepted.
- `break` leaves the nearest enclosing loop.
- `continue` advances the nearest enclosing loop.
- Loop-control statements cannot cross a function boundary. Using them outside a loop is an error.

Lists, tuples, ranges, text and maps are valid iteration inputs. Map iteration visits keys in insertion order. Collection and step quotas remain enforced.

## 5. Maps, field access and membership

```reaper
let user = {
    "name": "Ada",
    "profile": {"active": true, "score": 42}
}

emit user.name
emit user.profile.score
emit user["name"]
emit "profile" in user
emit "missing" in user
```

Map keys must be hashable. Duplicate keys use the last value. Field access is shorthand for a string-key map lookup and reports a language error for a missing field or a non-map receiver. Index access continues to support lists and maps.

## 6. Null coalescing

```reaper
let optional_name = nothing
let display_name = optional_name ?? "anonymous"
emit display_name
```

`left ?? right` evaluates `right` only when `left` is `nothing` (the runtime null value). This is a short-circuit operator in both engines, not a truthiness fallback: `false`, `0` and empty text are preserved.

## 7. Execution engines and parity

The canonical pipeline is:

```text
.rpr source
  -> position-aware lexer
  -> recursive-descent / Pratt parser
  -> AST
      -> tree-walk reference interpreter
      -> canonical stack IR -> verifier -> bytecode VM
```

Both engines share runtime values, builtins, resource quotas, module loading, error formatting and memory accounting. The 0.2 conformance tests run new declarations, control flow, maps, membership and null coalescing through both engines.

The C17 track remains a separate partial native frontend/IR implementation. This release does not claim that C17 compiles or runs the full Python reference language.

## 8. Project automation and federation builtins

The reference runtime exposes bounded host helpers for project scripts:

| Builtin | Contract |
|---|---|
| `absolute_path(path)` | Resolve a path against the current `.rpr` file's directory |
| `path_join(a, ...parts)` | Join path components without performing I/O |
| `path_name(path)`, `path_stem(path)`, `path_suffix(path)` | Inspect path components |
| `path_exists(path)`, `path_is_file(path)`, `path_is_dir(path)` | Read-only filesystem predicates |
| `read_json(path)`, `write_json(path, value)` | Bounded JSON import and atomic output |
| `oplage_metrics(snapshot)`, `oplage_compare(left, right)` | Validate read-only OPlague snapshot v1 and create a signed-by-hash comparison report |
| `ventusample_metrics(pack)`, `ventusample_compare(left, right)` | Validate VentuSample pack v1/v2 metadata and compare musical/audio settings |\n| `pytyliki_plugin_catalog(library)`, `pytyliki_plugin_info(query, library)` | Enumerate bounded Pytyliki ABI v1 plugin metadata; does not load plugin implementations |

The path helpers reject empty/NUL-containing paths and bound path text length. They do not create directories or perform writes. JSON reading rejects duplicate keys, non-finite numbers and oversized files; JSON writing uses an atomic replacement. OPlague and VentuSample adapters are metadata-only: they do not inspect drivers, open WAV data, render audio or change hardware.

Native FFI remains a separate explicit capability. A script can use `absolute_path` to resolve a trusted library path, but loading it still requires the CLI opt-in `--allow-native-ffi` and an explicit C ABI v1 handle. Ordinary Reaper programs do not implicitly load project DLLs or discover binaries through PATH.

## 9. Diagnostics and safety boundaries

- Source-aware lexer and parser errors retain filename, line and column.
- Execution-step, recursive call-depth, collection-size, text-size, heap and open-resource limits remain active.
- Module imports remain explicit `.rpr` imports with cycle and depth detection.
- Native FFI remains opt-in and consent-gated through the existing host boundary.
- Map field access and membership are deterministic and local; map literals do not perform implicit I/O.
- The VM rejects unsupported AST forms during lowering instead of silently executing a different program.

## 10. Explicitly not part of 0.2

The following vocabulary remains reserved or planned and must not be treated as implemented merely because the lexer recognizes it: user-defined `struct` / `enum` / `trait` / `impl`, static types and generics, pattern matching, async/await, compile-time evaluation, effect annotations, lexical memory regions, native C17 full-language parity, package manager and cross-project build toolchain.

The next language milestones should add these as vertical slices: grammar + semantic rules + tree-walk behavior + IR/VM parity + diagnostics + conformance tests + documentation. Feature count alone is not an acceptance criterion.

## 11. Conformance tests

```sh
python -m unittest discover -s tests -p "test_language_v2.py" -v
python -m unittest discover -s tests -p "test_language.py" -v
python -m unittest discover -s tests -p "test_extended_runtime.py" -v
python -m reaper --check examples/flow.rpr
python -m reaper --engine vm examples/flow.rpr
```
