# Reaper audit implementation set

This folder turns the executable parts of the 24 December 2026 language audit into a runnable .rpr conformance example.

## Run

From the repository root:

    python -m reaper --check examples/audit/language_surface.rpr
    python -m reaper examples/audit/language_surface.rpr

Expected final marker: REAPER_AUDIT_SURFACE:PASS.

language_surface.rpr covers the currently executable surface:

| Audit area | Executable demonstration |
|---|---|
| make, vary, change | immutable/mutable bindings and reassignment |
| craft, yield | functions and nested lexical closure |
| when, otherwise | branching |
| match, case, guards | literal/binding/list/map/variant pattern matching in the reference runtime and VM path |
| each, loop while, range | bounded iteration |
| lists and maps | collection literals, indexing and lookup |
| ::, map, filter, fold | flow composition and reduction |
| text helpers | UTF-8, trim, split, upper, join, contains |
| i8-u64 family | checked u32/u8 declarations and reassignment |
| Option / Result | none, some, option_or_else, option_map, ok, err, result_value |
| error handling | throw, attempt, recover, finally |
| modules | import, export, module-qualified lookup and call |
| resource effects | with_file, file_read, resource_stats |
| memory accounting | heap_stats |
| assertions and output | assert, emit, text |

The adjacent modules/math.rpr is an imported module fixture.

## Compatibility boundary

This is a reference-runtime example, not a claim that the bytecode VM and C17 AOT backend support every operation in the same file. The implemented grammar remains authoritative. Pattern matching is implemented in the reference parser/typechecker and executes through the tree-walk and interpreter-backed VM paths; native C17 AOT lowering for match is not claimed. Full generics/traits, macros, a general language-level async/await executor, complete FFI portability, and whole-language native backend parity remain outside this example until their parser, semantics, tests and backend support are complete.

CLI, REPL, formatter, LSP and DAP are developer tools, not .rpr statements. Use the existing CLI and editor integrations to exercise them. For the narrower native scalar subset, see examples/native_scalar.rpr; for resource lifecycle behavior, see examples/04-resources/read_fixture.rpr.
