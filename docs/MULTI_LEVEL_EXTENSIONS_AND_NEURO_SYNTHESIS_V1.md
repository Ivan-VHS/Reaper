# Reaper multi-level extensions and neurofunction synthesis v1

**Status:** executable Python reference builder and bounded C17 extension/graph primitives; Studio actions are exposed through the existing desktop menu.

## 1. File-name algebra

A Reaper source remains a .rpr file. The optional role segment immediately before .rpr is one registered two-character token or the concatenation of two registered tokens:

    <base>.rpr
    <base>.ne.rpr
    <base>.ka.rpr
    <base>.cp.rpr
    <base>.<partA><partB>.rpr

The v1 registry is ne (neurofunction), ka (cascade orchestration), and cp (parallel composition). Composite order is significant: .neka and .kane are distinct. Unknown suffix-like segments are retained as part of the basename; they are not silently treated as extensions. The final .rpr marker remains mandatory.

## 2. Source contract and real Reaper grammar

Extension metadata does not introduce a second grammar. Every executable stage is an exported single-argument Reaper craft function and must parse and lower through the existing Reaper frontend and canonical IR verifier. A comment directive associates a neuro role with that function:

    # @neuro function=input_gate stage=1 input=Number output=Number
    export craft input_gate(value) {
        yield value * 2
    }

Cascade modules declare edges:

    # @link input_gate -> stabilizer

Parallel composition modules can declare a reduction:

    # @merge policy=mean

Supported merge policies are sum, mean, and last. The builder never accepts a guessed neurofunc, flow, or state construct that the selected Reaper frontend does not implement.

## 3. Classification

The reference classifier measures the proportion of AST nodes associated with an explicitly annotated neural function, recognized activation call, or neural parameter/signal identifier. Its default threshold is 0.60 and can be overridden with --threshold. A .ne suffix alone does not raise the score; low-density tagged files receive W_NE_LOW_DENSITY. A tagged single-export module can still be included by explicit role, but the warning remains visible. Ordinary .rpr files with a sufficient AST score are eligible for automatic classification.

## 4. Synthesis semantics

The command reaper extensions build code.neka.rpr discovers the target directory, validates candidate source with parse() and lower()/verify(), extracts exported stages, checks single-argument signatures and declared input/output contracts, and builds a deterministic dependency order. .neka and .kane v1 support a single linear chain: cycles, fan-out, fan-in, disconnected graphs, missing references, and incompatible adjacent declared types are rejected. Implicit chains without @link use ascending stage, then stable name/path ordering.

.necp runs every selected stage against the same input and reduces branch outputs with the chosen merge policy. It does not reinterpret cascade edges as a parallel graph.

The output is ordinary executable Reaper source: isolated module imports plus one exported entry function. It is generated atomically through a temporary file and os.replace; it is not a textual concatenation of source files. The original stage modules remain the sources of truth.

## 5. Commands and Studio

    python -m reaper extensions analyze input_gate.ne.rpr stabilizer.ne.rpr
    python -m reaper extensions build code.neka.rpr
    python -m reaper extensions run code.neka.rpr --input 3

Reaper Studio exposes current-file analysis and .neka / .necp synthesis from its Нейрофункции и расширения menu. Generated .rpr files can be opened, checked, run, and debugged through the normal Studio/CLI paths.

## 6. Native C17 boundary and diagnostics

include/reaper/module_extensions.h and src/module_extensions.c provide bounded filename parsing, registered suffix composition, a feature-score primitive, fixed-capacity graph storage, duplicate/self-edge checks, and stable Kahn topological sorting. This is a native contract/graph primitive; it does not claim that the limited native compiler can execute arbitrary neural functions or that the Python synthesis builder has been ported into C.

Stable v1 diagnostics include W_NE_LOW_DENSITY; invalid contracts and graphs fail the build with a path- or symbol-specific error. Cyclic feedback is not inferred: delayed state requires a future explicit runtime/state contract. Ordinary .rpr compilation and module loading are unchanged.
