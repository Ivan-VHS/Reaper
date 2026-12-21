# Reaper language and runtime migration contract v1

**Workstream:** RPR-PYT-MIGRATION-2026 · **Slice:** MIG-02  
**Status:** target contract; native self-hosting migration is not complete.  
**Owner:** Ivan-VHS/Reaper  
**Canonical source:** .rpr Reaper modules.

## 1. Purpose

Reaper is the only language for application and domain behavior across the VHS ecosystem. This contract fixes Reaper's responsibility, its boundary with Pytyliki, and the evidence required before compatibility implementations can be retired.

This is a migration target, not a claim that the current repository already runs without its bootstrap runtime.

## 2. Language boundary

Reaper owns:

- application and domain logic, workflows and orchestration;
- typed contracts, policy decisions, validation rules and deterministic replay;
- module/package semantics, configuration, user-space services and command workflows;
- desktop/application behavior, localization, accessibility and user-facing diagnostics;
- musical and sample-generation decisions, role/profile definitions and mastering-graph policy;
- driver evidence interpretation, approval policy and transaction intent;
- OS service policy, capability admission, session and shell behavior;
- Kaskad's optional research-record orchestration, without changing scientific source material.

Pytyliki remains the owner of its existing native repository and ABI history during the migration, but it is not a second target source language. All repository-owned behavior—including bounded memory, numeric/DSP kernels, processor/device discovery, storage, transport and system services—must be re-expressed as Reaper modules. Native hardware access is supplied through Reaper compiler intrinsics and explicit host/ABI adapters with bounded capabilities. Hand-authored C/ASM and other native-language sources are temporary bootstrap/compatibility inputs only.

Reaper code must not bypass its declared host/ABI capability boundary to access physical devices, privileged memory, firmware, kernel state or native libraries.

## 3. Canonical compiler and runtime architecture

The target frontend and execution path is:

1. UTF-8 source ingestion with byte-accurate offsets, line/column mapping and bounded input.
2. Lexer and parser with recoverable diagnostics, stable error identifiers and preserved source spans.
3. AST, name resolution, type/effect analysis and explicit capability checking.
4. Canonical typed IR with Span, SourceMap, deterministic serialization and an independent verifier.
5. HIR/MIR/LIR lowering where target-specific lowering is required; source-level meaning remains defined by the Reaper specification.
6. A versioned bytecode format and verified VM for portable execution.
7. Native code generation through the qualified Pytyliki backend and the versioned DABI64 boundary.
8. Reaper standard library, CLI, REPL, formatter, language service, debugger and package workflows implemented in Reaper.

Tree execution, bytecode execution and native execution must implement one documented semantic contract. An optimization or backend may not silently change evaluation order, integer overflow, error propagation, resource ownership or observable effects.

## 4. Runtime and effect rules

- File, process, clock, network, device, native-library and privileged operations are explicit effects.
- No ambient shell execution, implicit network access, implicit native loading or silent privilege escalation.
- Every execution mode has bounded input size, collection size, recursion/call depth, execution budget and resource accounting.
- Errors carry a stable code, source span, structured context and a corrective explanation where one is known.
- Public module interfaces are explicit and versioned; dependency cycles are rejected or handled only by a documented rule.
- Native calls use fixed-width fields, version/size checks, caller-owned buffers, explicit ownership and stable error mapping.
- Diagnostics and source maps survive AST/IR lowering and are available to editor and debugger services.

## 5. Bootstrap policy

The repository currently contains a Python reference runtime, Python-based tooling/tests and a partial C17 native track. They are bootstrap/compatibility sources, not permission to add another permanent runtime.

Until parity is demonstrated:

- do not delete a bootstrap implementation that is still required to build or validate the replacement;
- do not add new domain features exclusively to a legacy implementation;
- do not describe a partial native backend or a Reaper syntax fixture as a complete compiler/runtime;
- every remaining legacy component must have an owner, replacement slice, parity gate and retirement condition;
- new executable product logic, system behavior and canonical language tests are written in Reaper only.

Declarative build/workflow configuration, JSON schemas/data, Markdown, examples embedded as documentation and other non-executable artifacts are not competing application-language implementations. Workflow helpers and executable validators must not grow into a third runtime.

## 6. Required verification

Every migrated frontend/runtime feature needs:

- positive, negative, malformed-input and resource-boundary fixtures;
- golden token, AST, diagnostic, IR and bytecode vectors as applicable;
- exact source-span and SourceMap assertions, including UTF-8 multibyte input;
- differential tests between bootstrap and replacement behavior while the bootstrap remains;
- deterministic replay and stable serialized output checks;
- interpreter/VM/native equivalence for the supported semantic subset;
- fuzzing of lexer/parser and bounded deserializers;
- clean-checkout build and test execution without the retired runtime after its final removal gate.

A test passing in the legacy runner does not prove Reaper-native behavior.

## 7. Completion gates

### P0 — language foundation

- [ ] Normative lexical, grammar, precedence, evaluation and error semantics.
- [ ] Reaper-authored lexer/parser with bounded recovery and byte-accurate spans.
- [ ] Canonical typed IR, SourceMap and independent IR verifier.
- [ ] Versioned bytecode and VM with deterministic behavior.
- [ ] Explicit effects, capability checks and bounded resource model.
- [ ] Versioned Reaper↔Pytyliki ABI contract and native backend qualification.
- [ ] Golden, negative, bounds, fuzz and differential test corpus.

### P1 — developer and product surface

- [ ] Reaper-authored CLI, REPL, formatter and package workflows.
- [ ] Language server and debugger expose the same diagnostics and source maps as the compiler.
- [ ] Standard-library modules are Reaper-owned except for explicitly delegated native kernels.
- [ ] Reaper can compile and test its own source tree from a clean checkout.
- [ ] Bootstrap runtime and non-target test runners can be removed without losing behavior.

## 8. Dependency order

This contract is MIG-02 and depends on the ecosystem charter MIG-01.

The implementation sequence remains:

- MIG-08 lexer and spans;
- MIG-09 parser, AST and recovery;
- MIG-10 typed IR and SourceMap;
- MIG-11 bytecode verifier and VM;
- MIG-12 runtime, effects, resources, modules and standard library;
- MIG-13 CLI, REPL, formatter, LSP/DAP and debugger;
- MIG-14 Pytyliki native backend and DABI64;
- MIG-15 parity, self-hosting and retirement gates.

Cross-repository changes must update the owning contract, consumer adapters, tests, documentation and CI in dependency order.

## 9. Non-goals

This contract does not claim complete self-hosting, full native feature parity, a complete standard library, a production package registry, a production debugger, or privileged OS execution. Each requires its own implemented capability and verification evidence.
