# Reaper Next-Generation Semantic Fabric v1

**Schema:** reaper.nextgen-fabric.v1  
**Primary language:** Reaper (.rpr)  
**Native validation anchor:** C17  
**Status:** bounded contract catalogue and profile admission validator

## 1. Purpose

NGF-14 gives Reaper one typed, evidence-gated vocabulary for the next-generation directions in the request: semantic graphs and streaming, stronger type/effect contracts, neural and tensor runtimes, post-quantum and privacy-preserving cryptography, target-specific ISA/memory features, machine-code lowering, formal verification, secure execution and reproducible delivery.

It is intentionally a contract layer, not a claim that all those engines or hardware devices already exist. The versioned registry is in language/nextgen_fabric.v1.json; the Reaper reference module is stdlib/nextgen_fabric.rpr; the runnable fixture is examples/nextgen_fabric.rpr.

## 2. Ownership

| Capability | Canonical owner | Reaper boundary |
|---|---|---|
| Grammar, semantic graph, AST/IR, type/effect rules | Reaper | Canonical language contract and compiler policy |
| Neural model selection and inference workflow | Reaper | Model identity, pinned version/weights, explicit inference effect, adapter contract and receipts |
| Tensor kernels, SIMD, matrix engines and hardware probing | Pytyliki | Typed target requirements and validated capability profiles |
| Post-quantum, ZK, FHE and MPC primitives | Audited crypto provider | Stable algorithm/profile identifiers, key/operation contracts and provider evidence |
| Kernel, DMA, driver, privileged memory and device lifecycle | DAK | Explicit target/OS contract; no kernel behavior is implemented by this library |
| Proof evidence, source provenance and deterministic build policy | Reaper | Evidence references and reproducible admission gates |

The registry names RISC-V custom extensions, AMX, SVE2, NPU/TPU, FPGA/CGRA, CXL and CHERI only as target-feature vocabulary. The corresponding silicon, firmware, drivers, instruction selection and physical execution remain outside this change.

The cryptography catalogue names ML-KEM, ML-DSA, SLH-DSA, ZK-SNARK, ZK-STARK, FHE and MPC as provider-facing families. This release contains no cryptographic primitive, key management, TLS stack, proof system or constant-time implementation.

## 3. Maturity stages

A profile advances through one ordered pipeline:

| Stage | Meaning | Admission condition |
|---|---|---|
| specified | Contract exists | Stable profile ID and domain |
| parsed | Source was parsed | Parser evidence is recorded by its owning frontend |
| typed | Types/effects/target requirements passed | Required effects and target features are available |
| verified | A verifier accepted the profile | Named verifier plus 64-character SHA-256 evidence reference |
| lowered | Verified profile was lowered for a target | A versioned target profile is present |
| executed | A qualified target ran the artifact | Execution receipt is present |

The C17 validator checks the shape of these references; it does not compute the digest, authenticate a signature, run the verifier or trust the issuer automatically. Evidence consumers must independently validate provenance and trust.

## 4. Effect and target admission

The effect bitset is a request, not an authority grant. The profile is rejected unless every required effect is included in the caller-supplied grant set. Unknown effect bits fail closed.

Target features are facts from a validated target profile, never a live hardware probe. Required features must be a subset of available features. Unknown target bits fail closed. Reaper does not probe CPU features itself; Pytyliki owns host characterization and bounded native mechanisms.

The Reaper .rpr reference API uses explicit lists for effects and target features. The C17 API uses bitsets to keep the native validator allocation-free and deterministic.

## 5. Evidence-backed claims

A profile at verified or later stages requires a verifier ID and a 64-character hexadecimal SHA-256 digest. Lowered profiles require a target profile ID. Executed profiles require an execution receipt.

A hardware-execution claim is rejected before executed stage and without a target profile plus execution receipt. A speedup claim additionally requires a benchmark ID and a named baseline ID. This prevents source declarations or aspirational targets from being reported as measured superiority over C, Rust, C++, Go, Python or Zig.

A digest field is an evidence reference. Passing validation proves only that the reference is well-formed and present; it is not proof that the file matches the digest or that a benchmark is valid.

## 6. Reaper source surface

The release adds no new reserved words and does not reinterpret implemented-v1 syntax. Existing source continues to use craft, make, vary, change, yield, when, each, loop while and ::. The .rpr library adds a stable catalogue and explicit profile validator. Grammar-v2 syntax, linear/affine/dependent types and first-class algebraic effects remain separate parser/typechecker work and may not be used as if already executable.

Example:

~~~reaper
import "../stdlib/nextgen_fabric.rpr" as ngf
make catalogue := ngf["ngf_catalog"]()
assert(ngf["ngf_catalog_valid"]())
~~~

## 7. API

The profile tuple has sixteen fields, in this exact order:

1. profile ID;
2. display name;
3. domain;
4. stage (0–5);
5. required effects;
6. granted effects;
7. required target features;
8. available target features;
9. target profile ID;
10. verifier ID;
11. SHA-256 evidence digest;
12. execution receipt ID;
13. benchmark ID;
14. baseline ID;
15. hardware-execution claim;
16. speedup claim.

The C API is declared in include/reaper/nextgen_fabric.h:

- reaper_frontier_profile_validate(profile)
- reaper_frontier_domain_name(domain)
- reaper_frontier_stage_name(stage)

It returns the existing Reaper semantic status family, with additional evidence-required, target-unsupported and invalid-contract outcomes. It performs no allocation, I/O, host calls or cryptographic computation.

## 8. Verification

The package adds:
- a Reaper reference module and runnable .rpr example;
- a C17 profile validator and boundary-focused native tests;
- a Python reference-runtime suite;
- a machine-readable registry and JSON Schema;
- a task manifest and this maturity/ownership document.

A capability moves beyond contract-only only when its owning implementation, tests, backend/target evidence and required review are present. Do not convert a catalogue entry, parser acceptance or mock adapter into an execution claim.
