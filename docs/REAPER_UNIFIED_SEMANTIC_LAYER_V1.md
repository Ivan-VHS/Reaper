# Reaper Unified Semantic Layer v1

**Contract:** reaper.unified-semantic/v1  
**Primary workstream:** Language Engineering  
**Status:** additive orchestration facade; Platform v2 is the default compiler profile; full typed-IR and proof-IR unification remain gated migrations  
**Compatibility:** preserves existing .rpr syntax and all existing serialized/backend contracts

## 1. Authority and entry point

The public orchestration entry point is:

    from reaper import analyze_source_semantics

    result = analyze_source_semantics(
        source_text,
        "app.rpr",
        allowed_effects={"io", "alloc", "panic"},
    )
    report = result.as_dict()

    if not result.ok:
        raise ValueError("Reaper source contract failed")

By default, the facade delegates to reaper.platform_v2.core.compile_source. It therefore reuses the existing parser, profile-aware type checker, Platform v2 effect analysis, typed-AST v2 binding resolver and structural validator. The older coarse source-v1 checker remains available only when explicitly selected with profile="source-v1".

A target-specific contract is supplied explicitly through target_contract. The target contract is never inferred from a coarse source effect row.

## 2. Pipeline stages

The default Platform v2 path runs these existing stages over one parsed source unit:

1. **Source parse** — the shared Reaper lexer and parser, preserving source identity and parser diagnostics.
2. **Type solve** — reaper.typecheck.TypeChecker under the selected effect profile. It checks the implemented primitive, generic, declaration, call and return contracts. Unknown host/import values may remain Any; this is conservative analysis, not a whole-language soundness theorem.
3. **Effect row** — reaper.platform_v2.effects computes builtin, allocation, panic and known-call requirements over the call graph. Module policy is checked when allowed_effects is supplied.
4. **Typed AST v2** — reaper.platform_v2.typed_ast resolves bindings and emits stable node IDs, recursive type records, per-node effects, generic signature metadata and UTF-8 byte spans, then performs structural validation.
5. **Source ownership** — the shared type checker composes reaper.ownership for the implemented File, Library, Bridge and Region operations. This catches known duplicate ownership, use-after-move/release, branch-state and leak errors. It is not a general affine capability system or a complete path-sensitive CFG borrow proof.
6. **Target obligations** — when an explicit SemanticObligationContract is supplied, reaper.semantic_obligations checks target ABI shape, fine-grained target effects, call-graph closure, resource budgets, region ancestry and the supplied linearized ownership trace.
7. **Runtime authorization** — deliberately not executed by static compilation. The host authenticates and checks a real capability at the actual operation boundary.

The source-v1 compatibility route uses the existing coarse registry for legacy programs and tests. It is not silently converted to the Platform v2 effect vocabulary.

## 3. Effect profiles are versioned domains

Reaper currently contains several deliberately distinct effect domains:

| Domain | Vocabulary examples | Owner and purpose |
|---|---|---|
| source-v1 | console, filesystem, native, allocate, synchronize | reaper.effects; coarse language-level requirements retained for compatibility |
| Platform v2 | io, mmio, irq, dma, clock, process, network, unsafe, alloc, panic | reaper.platform_v2.effects; compiler/runtime profile used by the default facade |
| self-host host-effect contract | io.read, io.write, fs.read, fs.write, process.spawn, net.connect, ffi.call, mmio.read, dma.transfer | selfhost/effects.rpr; declarative function and host-capability manifest validation |
| target obligations v1 | file.read, file.write, process, clock, network, device.read, device.write, randomness | reaper.semantic_obligations; target ABI, resource, effect and budget admission |

These domains have different granularity and authority. For example, source-v1 filesystem does not distinguish a read from a write; Platform v2 io is broader than a file-specific target effect; and the self-host host-effect contract carries a separate capability list. They are not interchangeable aliases.

The facade therefore does not invent conversions between these domains. A compiler/backend adapter must provide an explicit, versioned, operation-aware mapping before target obligations can be synthesized automatically. The self-hosted effect contract is reported as a separate pending integration stage; it is not silently treated as already executed by the Python facade.

A source effect declaration is a requirement contract. It is not a token, OS permission, capability grant or evidence that the host authorized an operation.

## 4. Security boundary

The static pipeline never issues or activates capabilities. reaper.capabilities.CapabilityAuthority remains the runtime authority for authenticated, scoped, expiring and revocable capability tokens. A declaration such as effects(filesystem) or effects(io) cannot authorize file access.

A successful target-obligation check validates only the supplied static contract. It does not measure actual runtime cost, communicate with an operating system, grant device access or prove safety across CFG paths that are absent from the supplied ownership trace.

The report intentionally exposes runtime-capability-authority = not_evaluated. Consumers must not translate this state into "authorized".

## 5. Typed IR and backend boundary

This integration does not silently rewrite reaper.ir.v1, the Python VM stack IR, the expression-oriented reaper.semantic_ir, the C17 Typed IR ABI, or existing typed-IR v2 records. Those are separate implementation paths with different coverage.

The next canonical typed-IR successor must carry, under one versioned schema:

- source identity and canonical UTF-8 byte spans, with explicit editor-coordinate projections;
- stable binding and function identities;
- canonical type identities and generic substitutions;
- inferred and declared effect rows with their profile/version identity;
- resource identities, regions, ownership transitions and borrow scopes;
- target ABI requirements and provenance for each lowered operation;
- verifier-produced obligation status bound to the exact IR, rather than caller-authored "proof passed" flags.

Every producer, optimizer, lowering pass, VM consumer and native backend must run the same verifier at its trust boundary. Existing resource-IR and typed-IR contracts remain migration anchors; v1 serialized formats are not mutated in place.

## 6. Report states

The unified report records the status of each stage:

| Stage | Status meaning |
|---|---|
| source-parse | selected source parser passed or rejected the unit |
| type-solve | implemented source type-checker subset passed or failed |
| effect-row | selected versioned effect profile passed or failed |
| source-ownership | implemented resource ownership subset passed or failed |
| cap-affine | partial until general affine capabilities and CFG borrow proofs exist |
| typed-ast-v2 | passed, failed or not_evaluated according to the selected profile and whether the producer ran |
| selfhost-effect-contract | not_implemented until the self-hosted descriptor checker is invoked by the unified compiler orchestration |
| source-to-target-effect-map | not_implemented until an operation-aware versioned mapping exists |
| target-obligations | not_requested, passed or failed according to the explicit target contract |
| proof-ir | not_implemented until the verifier-backed proof-carrying IR artifact exists |
| runtime-capability-authority | always not_evaluated in this static facade |

These are validator results, not theorem-prover certificates. The word proof in future proof-ir work must mean machine-checkable evidence tied to the exact typed IR, source map, verifier version and target profile. A status string alone is not a proof.

## 7. Verification

The focused regression set is:

- python -m unittest discover -s tests -p test_typecheck.py
- python -m unittest discover -s tests -p test_semantic_pipeline.py
- python -m unittest discover -s tests -p test_language_platform_v2.py
- CMake target reaper-source-effect-registry-tests
- CTest native-source-effect-registry-v1
- Existing native-semantic-obligations-v1 and Python semantic-obligation tests.

A successful focused workflow is not a claim of complete native AOT, complete self-hosting or universal typed-IR/backend parity.
