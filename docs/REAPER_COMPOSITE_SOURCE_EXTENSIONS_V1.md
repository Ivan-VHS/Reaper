# Reaper composite source extensions v1

**Status:** C17 extension registry, classifier and deterministic source composer implemented.
**Language suffix:** .rpr remains the terminal language suffix. Composite markers are inserted before it.

## 1. Filename model

Generic letter-pair validation, ordered code-chain concatenation and extension parsing are owned by [NEKO](NEKO_V1.md). This document describes only Reaper-specific semantic roles and module composition; the closed NE/KA/CP role set is not a restriction on NEKO or arbitrary file composition.

A Reaper source filename has this shape:

    <base>[.<two-letter-atom>...].rpr

Each atom is exactly two letters and describes one source role. The v1 registry is:

| Atom | Meaning | Use |
|---|---|---|
| .ne | Neural source | Neural-function definitions, model descriptions and neural processing source |
| .ka | Knowledge adapter | Vocabulary, ontology, knowledge mapping and model-facing adapters |
| .cp | Composition profile | Module membership, composition metadata and ordering profile |

Atoms are combined without a separator. Two atoms yield the four-letter suffix requested by the format:

    neural.ne.rpr + knowledge.ka.rpr -> code.neka.rpr

A third atom extends the same rule: .ne + .ka + .cp becomes .nekacp.rpr. The canonical v1 order is ne, ka, cp, independent of the order in which files are passed to the composer. An atom may occur only once. Unknown atoms and duplicate atoms are rejected.

Plain program.rpr remains valid. Ordinary dotted basenames such as model.v2.rpr are not treated as composite tags unless the component before .rpr consists entirely of registered atoms.

## 2. Classification

reaper_source_classify first checks an explicit marker among the leading comment lines:

    # reaper-extension: ne
    # reaper-extension: ka
    # reaper-extension: cp

The equivalent // comment spelling is accepted. Explicit metadata is authoritative and returns confidence 100. When no marker exists, a bounded deterministic classifier scores neural terminology and Reaper syntax across meaningful lines. It also recognizes common knowledge-adapter and composition-profile vocabulary. Weak or ambiguous material remains ordinary .rpr; the classifier does not force a specialized suffix.

Automatic classification is advisory rather than a proof of semantic validity. For reproducible builds, committed modules should carry an explicit marker and be validated by the language compiler after composition.

## 3. Module identity and dependencies

The command-line composer reads optional metadata from leading comments:

    # reaper-module: neural_core
    # reaper-depends: base_types,math_primitives

Module identifiers are limited to ASCII letters, digits, underscore, hyphen and dot. A dependency list is comma-separated. If the module identifier is omitted, the source filename stem is used.

Composition is deterministic:

1. Validate every input source and declared role.
2. Reject conflicting definitions that reuse one module id with different contents or roles. Identical repeats are idempotently deduplicated.
3. Reject missing dependencies and dependency cycles.
4. Topologically order dependencies first. Independent ready modules use stable lexical module-id ordering.
5. Concatenate source fragments into one UTF-8 .rpr source unit with module boundary comments.

The output suffix is computed from the roles actually present. For example, the set {ne, ka} must be written as .neka.rpr; an output path with a mismatched suffix is rejected.

## 4. Commands

Classify a source file without changing it:

    reaper-compose classify model.rpr

Automatically assign the detected atom by renaming an untagged source file:

    reaper-compose tag model.rpr

For example, a neural source becomes model.ne.rpr. The command refuses to overwrite an existing destination.

Compose neural and knowledge fragments:

    reaper-compose compose code.neka.rpr neural_core.ne.rpr knowledge_adapter.ka.rpr

Compose all three roles:

    reaper-compose compose code.nekacp.rpr neural_core.ne.rpr knowledge_adapter.ka.rpr composition.cp.rpr

The input set is made of atomic fragments (.ne.rpr, .ka.rpr, .cp.rpr) or untagged .rpr files that the classifier can classify. A previously composed multi-atom file is not accepted as a single atomic fragment; feed its original fragments so its role set and dependency graph remain explicit.

## 5. Implementation boundary

The C17 library handles filename parsing, atom composition, content classification, bounded input validation, dependency ordering and deterministic source fusion. It does not execute source, invent missing neural operations, or emit native machine code. The resulting code.neka.rpr is one ordinary Reaper source unit and must still pass through the Reaper parser, semantic checks and selected backend. A file extension is metadata about source composition, not a grant of runtime capabilities.

The v1 CLI bounds each input file to 4 MiB, the number of modules to 128, and the composed output to 32 MiB. Native CTest coverage exercises suffix parsing, classification, deterministic order, duplicate handling, missing dependencies, cycles and output bounds.
