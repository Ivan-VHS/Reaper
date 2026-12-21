# Reaper Facets v1

**Status:** implemented reference facade  
**Module:** `reaper.facets`  
**CLI:** `reaper-facets`  
**Registry schema:** `reaper.facet-registry.v1`

## 1. What "many faces" means

Reaper can present a program through different source surfaces and programming paradigms without pretending that every surface has identical implementation maturity.

The system has three explicit kinds of face:

1. **Native surfaces** change exact spellings or select a Reaper grammar profile. They all feed the canonical Reaper parser and semantic core.
2. **Foreign frontends** provide bounded, documented adapters for other programming paradigms. They retain their own parser/runtime boundary and are not silently described as Reaper-native syntax.
3. **Composition** allows explicitly tagged frontend blocks to coexist in one source-ordered polyglot file.

The invariant is simple: native Reaper faces share meaning; foreign faces share an orchestration API, not an invented common runtime.

## 2. Registered faces

| Face | Kind | Source selection | Semantic contract |
|---|---|---|---|
| `reaper` | Native surface | `.rpr` | Canonical Reaper core |
| `reaper-flow` | Native surface | `.rflow` | Canonical Reaper core |
| `classic` | Native surface | `.rclass` | Canonical Reaper core |
| `most-ru` | Native surface | `.most` | Canonical Reaper core |
| `most-uk` | Native surface | `.most-uk` | Canonical Reaper core |
| `ka` | Native surface | `.ka` | Canonical Reaper core |
| `python` | Foreign frontend | `.py` | Isolated, bounded Python-like subset |
| `pipeline` | Foreign frontend | `.pipe`, `.ppl` | Isolated dataflow adapter |
| `lisp` | Foreign frontend | `.lisp`, `.lsp`, `.scm` | Isolated Lisp subset |
| `forth` | Foreign frontend | `.forth`, `.fs` | Isolated concatenative subset |
| `brainfuck` | Foreign frontend | `.bf`, `.b` | Bounded tape-machine frontend |
| `befunge93` | Foreign frontend | `.bf93`, `.befunge` | Bounded 2D stack-machine frontend |
| `polyglot` | Composition | `.polyglot` | Ordered, isolated frontend blocks |

The catalogue is built from the live syntax-profile and multi-syntax registries. It does not maintain a second hand-written list of active profiles.

## 3. Selection rules

Resolution is deterministic:

1. An explicit `--facet` or API argument wins.
2. Otherwise, a registered file extension selects its face.
3. An unknown extension or in-memory source defaults to canonical Reaper.

The resolver does not guess a language from arbitrary source contents. Aliases are exact and documented: `standard` selects `reaper`, `flow` selects `reaper-flow`, `imperative` selects `classic`, `russian` selects `most-ru`, and `ukrainian` selects `ka`.

An explicit native face overrides a conflicting filename extension. The runtime receives a matching synthetic extension so that its existing profile-aware parser selects the requested surface; the directory is preserved for relative module resolution.

## 4. Command-line usage

List all faces:

```sh
reaper-facets --list
reaper-facets --list --kind native-surface --json
reaper-facets --list --kind foreign-frontend
```

Validate without executing:

```sh
reaper-facets --check examples/program.rpr
reaper-facets --facet classic --check examples/program.rclass
reaper-facets --facet ka --check examples/program.ka
```

Execute with extension-based selection or an explicit override:

```sh
reaper-facets examples/program.rpr
reaper-facets --facet classic examples/program.rpr
reaper-facets --facet pipeline examples/data.pipe
reaper-facets --facet python examples/utility.py
reaper-facets --facet polyglot examples/all.polyglot
```

Use `--json` for structured execution or validation reports. `--steps` applies the selected frontend's bounded execution-step budget.

## 5. Python API

```python
from reaper.facets import check_facet, execute_facet, list_facets, resolve_facet

# Inspect every registered face.
catalogue = list_facets()

# Resolve without reading or guessing source contents.
selected = resolve_facet(filename="program.ka")
assert selected.facet_id == "ka"

# Validate a native surface without executing it.
report = check_facet(
    "нехай answer := 42\nвивести answer",
    "ka",
    filename="program.ka",
)
assert report["valid"] and not report["execution_performed"]

# Run that surface through the existing Reaper reference runtime.
result = execute_facet(
    "нехай answer := 42\nвивести answer",
    "ka",
    filename="program.ka",
)
assert result["output"] == ["42"]
```

The public functions are:

- `list_facets(kind=None)` — returns a serializable catalogue.
- `resolve_facet(facet=None, filename=None)` — resolves one exact face.
- `check_facet(source, facet=None, filename="<memory>")` — validates without execution.
- `execute_facet(source, facet=None, filename="<memory>", input_text="", max_steps=1_000_000, output=None)` — executes through the selected existing frontend.

## 6. Same meaning across native surfaces

These programs use different exact spellings but reach the same Reaper runtime contract.

Canonical:

```rpr
make answer := 42
emit answer
```

Classic:

```
let answer := 42
print answer
```

Russian MOST:

```
пусть answer := 42
вывести answer
```

Ukrainian KA:

```
нехай answer := 42
вивести answer
```

The aliases are exact mappings to canonical tokens. There is no stemming, fuzzy synonym matching, automatic morphology, or hidden keyword guessing.

## 7. Polyglot composition

A polyglot file uses explicit block headers:

```text
%% python
values = [2, 3, 5]
print(sum(values))

%% forth
4 5 + .

%% lisp
(display (+ 10 20))
```

Blocks run in source order and share one global step budget. Each block has its own language state and interpreter heap. Output is collected in order. Cross-language variables, pointers, object identity, imports, and side effects are not implicitly shared.

## 8. Safety and compatibility invariants

- Native surface profiles feed the existing Reaper parser and canonical AST. A profile cannot change type rules, evaluation order, permissions, effects, resource limits, or ABI behavior.
- Foreign adapters retain their documented subsets and isolation rules. The Python face is not CPython and does not use Python `exec` or `eval`.
- Polyglot composition uses explicit delimiters and bounded, source-ordered blocks.
- Validation never executes source.
- Unsupported constructs fail through the selected frontend; no silent backend fallback is introduced.
- A face's registration does not prove support in every native compiler backend. Backend parity remains governed by the existing conformance gates.
- Existing `.rpr`, `.ka`, `.most`, parser, runtime, and CLI behavior remains authoritative and backward compatible.

## 9. Evolution policy

A new native face must declare a stable ID, version, extensions and exact aliases, then pass the common parser and semantic conformance suite. A face that changes grammar must supply an explicit adapter that lowers to canonical Reaper AST nodes.

A foreign face must declare its own documented subset, deterministic failure behavior, source and execution limits, validation tests, and clear isolation boundary.

Do not add a new face solely to decorate a keyword list. Prefer one coherent core with multiple useful, testable ways to express it.
