# NEXT-10 — Reaper Format Fabric v1

**Task:** native-format-fabric-v1  
**Current state:** implementation committed on feature branch; host tests authored; not yet compiled or run in this environment.  
**Purpose:** grow HTML, SQL, JSON and Malbolge support as owned language subsystems without overstating conformance or flattening semantics.

## Known / Inferred / Unknown

- **Known:** Reaper owns compiler/front-end/IR policy. Its repository builds C17 native static libraries with CTest. Universum IR v1 (`universum.ir.v1`) is the canonical interchange boundary; VHS-IR v2 remains a frozen compatibility format. The format ABI, initial tests, policy source and registry are on this feature branch.
- **Inferred:** JSON should lower into typed data only after validation and consumer schema checks; HTML should lower into a safe markup representation; SQL should emit relational plans; Malbolge should remain an opaque stateful VM operation until IR can faithfully express self-modifying semantics.
- **Unknown:** full compiler/runtime compatibility of the new `.rpr` policy file; target availability on all CI platforms; future DAK kernel capability enforcement; demand for HTML5 and vendor-specific SQL parity.

## Ten-stage rolling forecast

| # | Stage / outcome | Reason and dependency | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Establish a versioned format contract and ownership boundary | Required before grammar and ABI expansion | `language-fabric/v2/format-fabric.v1.json` and task plan reviewed | Existing ecosystem registry may overlap; reconcile before broadening | High | In progress |
| 2 | Stabilize C17 public ABI and bounded resource policy | All clients depend on ABI stability | Header compile smoke, size/version checks, no hidden allocations | ABI drift; freeze v1 and add v2 side-by-side | High | In progress |
| 3 | Compile and run native JSON validator tests | Verify malformed input, UTF-8, Unicode and budgets | CMake target builds; CTest JSON cases pass | Compiler diagnostics / edge bugs; fix before adapters | Medium | Ready |
| 4 | Compile and run HTML sanitizer tests | Security-sensitive markup must fail closed | Positive and negative tests for element, attribute, URL and buffer policy | This is not HTML5; keep subset explicit and add tokenizer separately | Medium | Ready |
| 5 | Harden SQL planning grammar | Prevent accidental query execution or interpolation | Operator, statement, placeholder, LIMIT and identifier negative tests pass | Dialect complexity; delegate execution and dialect handling to a storage adapter | Medium | In progress |
| 6 | Verify Malbolge conformance against independent reference vectors | Self-modifying semantics are easy to implement incorrectly | Instruction, I/O, halt, step and published sample vectors match | VM edge semantics; keep opaque and differential-test | Medium | Ready |
| 7 | Define typed VHS-IR v2 bridges per format | Frontend acceptance alone is not compiler integration | IR schema/verification tests preserve typed JSON, safe markup, SQL plan and opaque VM effects | Existing IR may not express VM effects; add explicit opaque foreign operation before lowering | Low | Predicted |
| 8 | Add native AOT target qualification where semantics are preservable | User requested native and compiler integration | DABI64/object tests prove JSON/markup/SQL-plan operations; no false VM lowering | Do not lower Malbolge approximately; interpreted VM is valid first target | Low | Predicted |
| 9 | Build reusable host adapters and package tools | Makes subsystems useful beyond isolated libraries | CLI/API examples, static package and ABI compatibility tests | Avoid new mandatory runtime dependencies | Medium | Predicted |
| 10 | Publish conformance, security and compatibility matrix | Required for a safe release and DAK consumption | Reproducible CI, documented omissions, versioned compatibility matrix, review approval | No claim of HTML5/full SQL; maintain partial status until proven | High | Predicted |

## Current milestone and verification

Delivered on this branch: C17 API and implementation, CTest source, Reaper policy source, format-fabric registry, task manifest and documentation. SQL comparison operators are restricted to the explicit allowlist; malformed `==` is covered by a negative test.

**Not verified:** native compilation, CTest execution, Reaper language runtime execution of the policy source, IR bridge, DABI64/AOT code generation, HTML5 conformance and full SQL dialect compatibility. No local checkout or compiler execution was available in this session; GitHub Actions must provide build evidence before merge.

## Changed assumptions

Initial design assumed DAK could simply consume the new C library. Repository inspection showed DAK consumes Reaper through a pinned Git submodule. DAK therefore needs an explicit gitlink to this reviewed Reaper feature revision until the Reaper change is merged and a stable mainline commit exists.
