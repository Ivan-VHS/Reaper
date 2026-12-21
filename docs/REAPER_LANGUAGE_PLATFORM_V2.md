# Reaper Language Platform v2

**Contract:** reaper.language-platform/v2  
**Syntax profile:** reaper.syntax/core-v2  
**Typed AST:** reaper.typed-ast.v2  
**Workspace:** reaper.project.v2  
**Status:** executable bootstrap platform, additive to the v1 language surface.

## Purpose

Language Platform v2 connects the existing Reaper lexer, parser, conservative checker,
compatibility runtime, formatter and editor services through one versioned compilation
contract. It is an additive migration layer. It does not declare the existing Python
runtime, VM and native AOT compiler to be equivalent, and it does not silently promote
catalog-only keywords into executable syntax.

The existing .rpr source format and :: flow operator remain canonical. The established
make, vary, change, craft, yield, emit, when, otherwise, each and loop while constructs
retain their v1 meanings.

## Syntax additions and repaired annotation path

Typed bindings accept recursive type expressions:

    make count: i32 := 41
    vary ratio: Float := 1.5
    make names: List<Text> := ["north", "west"]
    make cache: Map<Text, List<Int>> := {}

Functions accept typed parameters, return types, generic parameters and explicit effect
clauses:

    craft identity<T>(value: T) -> T effects() {
        yield value
    }

    craft scale<T: Numeric>(value: T) -> T effects() {
        yield value * 2
    }

Type annotations are preserved as AST metadata instead of being discarded by parsing.
The parser accepts nested angle-bracket type arguments and reference forms &T and
&mut T in signatures. This does not claim complete borrow checking: references are
represented in the type model, while lifetime inference and affine ownership remain
future work. The lexer now recognizes the : and & tokens required by these forms.

The canonical assignment token remains :=; = does not become assignment syntax.
The catalog is not a parser feature list. A syntax form is executable only when the
versioned grammar, parser, semantics and conformance tests all accept it.

## 1. Syntax and AST

The pipeline starts with the existing profile-aware UTF-8 lexer and recursive-descent /
Pratt parser. It preserves the source file identity and UTF-8 byte spans.

The supported declaration forms include:

- make name[: Type] := expression — immutable binding;
- vary name[: Type] := expression — mutable binding;
- craft name<T: Trait>(parameter: Type) -> Type effects(effect, ...) { ... };
- name :: operation(arguments) — left-to-right flow injection.

The compiler does not accept proposed struct, enum, trait, impl, async, await, macro or
pattern-match statements merely because those names appear in a keyword catalog.

## 2. Semantics and effect analysis

The effect pass builds a direct call graph for top-level functions and computes the
transitive effect closure to a fixed point. It checks declared effect sets against
effects inferred from function bodies and checks module effects against the workspace
grant list.

The initial host-effect map is deliberately explicit:

| Operation family | Effect |
|---|---|
| emit, say, ask, file and JSON resource operations | io |
| app_run | process |
| ffi_open, ffi_bind, ffi_close, pytyliki_open | unsafe |
| maza_* bridge operations | network |
| region and heap lifecycle operations | alloc |

List creation and text concatenation are annotated as allocation effects. throw
contributes panic. Effects not yet mapped to a stable host operation remain outside
this initial profile and must be added with tests before use.

A function may omit an effect clause to infer its effects. If a clause is present, it is
an upper bound: the function and all transitively invoked functions must fit inside it.
A project policy is a separate host grant and may be narrower than a function's declared
effects. The checker does not grant a capability just because source code requests it.

## 3. Type system

The type-expression model is represented by immutable TypeRef records. It accepts
primitive types, recursive generic types and shared/mutable references. Angle-bracket
syntax is canonical; legacy square-bracket type strings from existing inferred types
are accepted at API boundaries.

Initial primitive types include Any, Nothing, Unit, Bool, Int, Float, Number, Text,
Bytes and fixed-width integer types. Generic constructors include List<T>, Map<K, V>,
Option<T>, Result<T, E>, Stream<T>, Range<T> and Union<A, B>.

The type service provides:

- recursive parse and arity validation;
- exact and generic assignability;
- Int to Float and numeric-to-Number widening;
- union construction and common-type inference;
- initial Numeric, Copy, Clone, Eq, Ord and Display trait checks.

This is a stricter shared type model for the platform, not a claim that every existing
runtime value is statically known. Unknown host and import boundaries remain Any
with an explicit typed-AST warning. Full user-defined trait implementation,
specialization, lifetime/borrow checking and exhaustive generic constraints are not
part of this release.

## 4. Typed AST v2

The new serializer emits a deterministic reaper.typed-ast.v2 document with:

- stable preorder node identifiers;
- binding identifiers for declarations, parameters and resolved references;
- recursive type records;
- UTF-8 byte-offset half-open source spans;
- per-node effect sets;
- generic signature metadata;
- a module binding table.

The structural validator checks unique node IDs, byte-span bounds, known binding
references, effect names and child-array shape. This contract is separate from the
older bootstrap Typed AST v1 tuple schema.

## 5. Compiler core and pass order

    UTF-8 source
      -> lexer / source map
      -> parser / canonical AST
      -> conservative type checker
      -> call-graph effect inference
      -> binding resolution / Typed AST v2
      -> structural validation
      -> backend or runtime adapter

reaper.platform_v2.core.compile_source is the common entry point. It emits a stable
compilation envelope with source SHA-256, syntax contract ID, effects and diagnostics.
The pass order is deterministic and can be called without executing user code.

This first integration reuses the existing parser and type checker. It does not yet
replace the Reaper-authored self-host compiler pipeline with a complete Typed AST v2
producer, and it does not make every IR/backend consume this new document. The
migration remains staged.

## 6. Runtime contract

RuntimePolicy supplies an explicit engine, execution limits and effect grants. The
default grant set is io, alloc and panic; process, network, device and unsafe
operations are not granted by default. Native FFI remains disabled unless the caller
explicitly grants unsafe and opts in.

RuntimeSession runs the shared compile/effect checks before delegating to the
existing tree-walk or bytecode VM compatibility runtime. It does not claim to be a
new independent native runtime, OS scheduler or cross-backend parity layer. Runtime
resources continue to be closed by the existing interpreter lifecycle.

## 7. Workspace and developer environment

A project root may contain reaper.project.json:

    {
      "schema": "reaper.project.v2",
      "name": "sample",
      "entry": "main.rpr",
      "engine": "treewalk",
      "allowed_effects": ["io", "alloc", "panic"],
      "limits": { "max_steps": 100000 }
    }

The workspace loader rejects unknown settings, unsupported schema versions, invalid
resource limits and entry paths escaping the project root (including resolved symlinks).
It exposes project check, format and run APIs.

CLI entry:

    python -m reaper.platform_v2 --version
    python -m reaper.platform_v2 check examples/platform_v2/main.rpr
    python -m reaper.platform_v2 run examples/platform_v2/main.rpr
    python -m reaper.platform_v2 format examples/platform_v2/main.rpr
    python -m reaper.platform_v2 project-check examples/platform_v2
    python -m reaper.platform_v2 project-run examples/platform_v2

Formatting only writes a file when --write is supplied. For regular development,
the existing reaper CLI, Studio, LSP and DAP remain available; this module is the
versioned integration surface for the new platform.

## 8. Compatibility and release gates

- Existing .rpr syntax and runtime behavior are retained.
- Type annotation metadata is now available to static analysis and Typed AST generation.
- :: remains the canonical flow operator; |> , ~> and -> are not silently declared
  aliases by this profile.
- v1 semantic rules remain authoritative where v2 has not explicitly extended them.
- A native backend must consume verified typed IR and pass the common conformance suite
  before it can be advertised as v2-compatible.

The current implementation is a working bootstrap layer. The repository CI must still
verify integration on a clean checkout; a successful parser/typecheck fixture does not
certify native code generation or whole-language backend parity.
