# Reaper Unified Semantic Layer v1

**Contract:** \`reaper.unified-semantic/v1\`  
**Primary workstream:** Language Engineering  
**Status:** additive integration facade; Platform v2 is the default profile; full typed-IR/proof-IR unification remains a gated migration  
**Compatibility:** preserves the current \`.rpr\` grammar and existing backend contracts

## 1. Authority and design

Reaper has one source-language effect vocabulary and one public entry point for the implemented source checks. The entry point composes existing validators; it does not pretend that every compiler stage already shares one fully typed IR.

The authoritative source-level v1 effect registry is \`reaper.effects\`, aligned with \`selfhost/type_system.rpr\` and [Reaper Effect Contracts v1](REAPER_EFFECT_CONTRACTS_V1.md). The C17 mirror is \`reaper/effect_registry.h\` plus \`src/effect_registry.c\`. Type checking must import this registry rather than maintain a private copy.

The public orchestration API is:

\`\`\`python
from reaper import analyze_source_semantics

result = analyze_source_semantics(source_text, "app.rpr")
report = result.as_dict()

if not result.ok:
    raise ValueError("Reaper source contract failed")
\`\`\`

A target-specific contract is supplied explicitly:

\`\`\`python
result = analyze_source_semantics(
    source_text,
    "app.rpr",
    target_contract=target_contract,
)

if result.ok and result.target_obligations_verified:
    # Requested source checks and the target contract validator passed.
    ...
\`\`\`

The function is also available as \`reaper.semantic_pipeline.analyze_source_semantics\`.

## 2. Unified source pipeline

The v1 facade runs these stages over one parsed source program:

1. **Type solve** — the existing conservative \`reaper.typecheck.TypeChecker\` checks supported primitive, generic, declaration, call and return contracts. Unknown host values may remain \`Any\`; this stage does not claim whole-language type soundness.
2. **Effect row** — the same checker infers builtin and known-call requirements to a deterministic call-graph fixed point, including the callback positions already registered by the language.
3. **Source ownership** — the checker composes \`reaper.ownership\` for its implemented \`File\`, \`Library\`, \`Bridge\` and \`Region\` resource operations. This catches known copy, use-after-move/release, branch-state and leak errors. It is not a general capability-affine type system or a complete branch-sensitive borrow proof.
4. **Target obligations** — when an explicit \`SemanticObligationContract\` is supplied, \`reaper.semantic_obligations\` checks target ABI shape, fine-grained target effects, call-graph closure, resource budget ceilings, region ancestry and the supplied linearized ownership trace.
5. **Runtime authorization** — deliberately not executed by static analysis. The host must check a real capability at the point of the actual operation.

The returned \`UnifiedSemanticResult\` exposes stage status, diagnostic codes, source diagnostics, inferred function effects and target-obligation evidence. \`ok\` means all requested static checks passed. \`target_qualified\` is stricter: it is true only when a target contract was explicitly supplied and passed.

## 3. Two effect domains, one explicit boundary

The explicit source-v1 compatibility vocabulary is intentionally coarse:

| Source effect | Meaning |
|---|---|
| \`console\` | interactive input/output |
| \`filesystem\` | file and local source access |
| \`network\` | network operations |
| \`clock\` | clock reads |
| \`native\` | FFI and native bridge operations |
| \`process\` | process launch |
| \`device\` | device-facing operations |
| \`unsafe\` | explicitly unsafe boundaries |
| \`allocate\` | managed memory, regions and resource acquisition |
| \`synchronize\` | consent/module synchronization changes |

The target admission verifier has a different, finer-grained vocabulary, including \`file.read\`, \`file.write\`, \`device.read\` and \`device.write\`. These contracts are not interchangeable. In particular, the coarse source effect \`filesystem\` does not reveal whether a specific operation needs read or write authority.

Therefore the unified facade **does not invent a conversion** from source effects to target effects. A compiler/backend adapter must provide a versioned, operation-aware mapping before target obligations can be synthesized automatically. The C17 source registry mirrors only the ten coarse source effects; the existing C17 target verifier remains the owner of target-level obligations.

A declared source effect is a requirement contract. It is not a token, permission, capability grant or evidence that the host actually authorized the operation.

## 4. Security boundary

The static pipeline never issues or activates capabilities. \`reaper.capabilities.CapabilityAuthority\` remains the runtime authority for authenticated, scoped, expiring and revocable capability tokens. A declaration such as \`effects(filesystem)\` cannot authorize file access.

Likewise, a successful target-obligation check validates the supplied static contract only. It does not measure actual runtime cost, communicate with an operating system, grant device access, or prove safety across control-flow paths that were not represented in the supplied ownership trace.

The facade reports \`runtime-capability-authority: not_evaluated\` intentionally. Consumers must not translate that state into "authorized".

## 5. IR and backend boundary

This integration does not silently rewrite \`reaper.ir.v1\`, the Python VM stack IR, the expression-oriented \`reaper.semantic_ir\`, or the C17 typed IR ABI. The repository documents these as separate implementation paths with different coverage.

The next canonical typed-IR successor must carry, under a versioned schema:

- source identity and canonical UTF-8 byte spans, with explicit editor-coordinate projections;
- stable binding and function identities;
- canonical type identities and generic substitutions;
- inferred/declared effect rows;
- resource identities, regions, ownership transitions and borrow scopes;
- target ABI requirements and provenance for each lowered operation;
- verifier-produced obligation status, rather than caller-authored "proof passed" flags.

Every producer, optimizer, lowering pass, VM consumer and native backend must run the same verifier at its trust boundary. Existing \`reaper.resource-ir.v2\` and typed-IR contracts are the migration anchors; v1 serialized formats are not mutated in place.

## 6. Report states

| Stage | Status meaning |
|---|---|
| \`type-solve\` | current source type-checker subset passed or failed |
| \`effect-row\` | current coarse source effect checks passed or failed |
| \`source-ownership\` | current known-resource ownership subset passed or failed |
| \`target-obligations\` | \`not_requested\`, \`passed\` or \`failed\` according to the explicit target contract |
| \`runtime-capability-authority\` | always \`not_evaluated\` in this static facade |

These are validator results, not theorem-prover certificates. The word "proof" in future \`proof-ir\` work must mean machine-checkable evidence tied to the exact typed IR, source map, verifier version and target profile. A status string alone is not a proof.

## 7. Verification

The focused regression set is:

- \`python -m unittest discover -s tests -p test_typecheck.py\`
- \`python -m unittest discover -s tests -p test_semantic_pipeline.py\`
- CMake target \`reaper-source-effect-registry-tests\`
- CTest \`native-source-effect-registry-v1\`
- Existing \`native-semantic-obligations-v1\` and Python semantic-obligation tests.

The integration must preserve the existing type, effect, resource, IR and C ABI fixtures. A successful focused workflow is not a claim of complete native AOT, complete self-hosting or universal typed-IR/backend parity.
