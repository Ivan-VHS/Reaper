# Ivan-VHS ecosystem architecture v1

**Status:** normative repository-boundary and coordination guidance; it does not certify runtime integrations.  
**Scope:** DAK, Reaper, Pytyliki, OPlague, VentuSample, Kaskad, Ynifed and MEMENTO.  
**Primary rule:** each repository owns its implementation. Shared behavior crosses repository boundaries only through an explicit, versioned contract.

## 1. Topology: independent repositories, shared contracts

The portfolio is a federated polyrepo system. It is not a monorepo and must not be flattened by copying source files between projects.

A shared architecture is provided by contracts, schemas, versioned artifacts, release metadata and review policy—not by one mandatory runtime or a universal dependency on every repository.

- **Reaper** owns the Reaper language, compiler/toolchain semantics and the declarative coordination rules it actually implements.
- **DAK** owns Duck OS, including the kernel, boot path, user-space host and OS integration boundaries.
- **Pytyliki** owns bounded processor/memory inspection, native C11 primitives and its evidence ABI.
- **OPlague** owns read-only device, driver-package and telemetry inspection evidence.
- **VentuSample** owns audio generation, sample processing and DSP. Its default processing model is deterministic and offline.
- **Kaskad** owns mathematical definitions, axioms, claims, proofs and computational-evidence classifications.
- **Ynifed** owns decision snapshots, temporal relationships, archive records and audit verification. Its YNI/Ynifed-Core surfaces remain domain-specific.
- **MEMENTO** owns RIFT task/memo state, deterministic reminder projections, local history and recovery.

No repository gains authority over a peer's private implementation, data, release or runtime merely because a dependency or link is listed.

## 2. Component boundaries

Every substantial module should keep four concerns distinguishable:

1. **Public contract:** exported types, stable identifiers, schema/API/ABI versions, error codes, bounds and compatibility guarantees.
2. **Domain logic:** rules and invariants owned by the module, independent of transport and user-interface frameworks where practical.
3. **Adapters:** filesystem, process, database, device, network, audio or host integration. Adapters enforce the permissions and resource limits of their owning product.
4. **Composition root:** application startup, configuration, dependency wiring and lifecycle management.

Dependencies point toward stable contracts and domain rules. Avoid cycles, private-file imports and accidental coupling to another repository's internal directory. A public export is not permission to depend on every implementation detail behind it.

## 3. Cross-repository exchange

Use the narrowest exchange mechanism that satisfies the requirement.

| Need | Preferred mechanism | Required evidence |
|---|---|---|
| Reusable source or binary | Versioned package or immutable release artifact | Exact version, checksum, license and provenance |
| Structured data | Versioned JSON/schema or other documented data contract | Producer and consumer validation, size limits and unknown-field behavior |
| Synchronous local call | Existing narrow C ABI or bounded subprocess protocol | ABI/version check, caller-owned buffers, timeouts and typed errors |
| Asynchronous workflow | Explicit versioned event only when a real consumer exists | Schema version, correlation identity, idempotency and replay policy |
| OS or device capability | Owner-controlled adapter/service | Capability check, least privilege, audit and rollback boundary |

Do not add a network service, event bus, plugin host, shared-memory transport or runtime dependency merely because the architecture could support one. HTTP, RPC and IPC are not implemented by documentation alone. No peer payload is executed implicitly; no hidden polling or remote synchronization is introduced.

A contract should identify its owner, producer and consumer, version, data units, bounds, ownership/lifetime rules, side effects, error behavior, compatibility policy, evidence references and maturity. Where a field is unavailable, represent it as unavailable rather than inventing a value.

## 4. Safety and domain invariants

- Duck OS kernel code does not load peer application code. User-space and kernel boundaries remain separate.
- Pytyliki and OPlague inspection is read-only by default. A report or device match does not authorize firmware, driver, clock, voltage or device writes.
- VentuSample remains offline-first. Live audio, device access and real-time callback work need their own reviewed service and timing contracts.
- Kaskad proof, axiom and claim status remain Kaskad-owned. A finite computation or generated report is not a mathematical proof.
- Ynifed decisions remain records and evidence; an archive does not silently perform the decision.
- MEMENTO state changes require an explicit local action and a recoverable transaction. A reminder projection is not permission for background delivery.
- Reaper policy evaluation is not a kernel privilege, sandbox or host capability.

These rules are product boundaries, not optional documentation wording.

## 5. Compatibility and lifecycle

Prefer additive evolution. Use **expand → migrate → contract**:

1. Add the new field, method or schema version without removing the old contract.
2. Update consumers and run producer/consumer contract tests against exact revisions.
3. Mark the old surface deprecated with a migration path and removal condition.
4. Remove it only after supported consumers have migrated and the evidence is recorded.

Breaking changes require an explicit major version or a new contract identifier. Pin exact commits for reproducible integration builds; a branch name or source pin is not proof that a peer builds, is trusted, is installed or is shipped.

## 6. Registries, plugins and extension points

Use a typed registry or plugin lifecycle only where a domain has a real extension requirement. A registration record must declare identity, version, capabilities, configuration schema, dependencies, trust level and resource limits. Initialization must validate before activation; shutdown must release owned resources. Unknown, incompatible or unauthorized extensions fail closed.

Do not create parallel registries for the same capability. Do not let a plugin bypass the owning adapter's permissions, quotas or audit trail.

## 7. CI, tests and release evidence

CI should be selective without weakening safety:

- Documentation-only changes run link, formatting, terminology and documentation-integrity checks; they should not trigger unrelated native rebuild matrices.
- Source changes run the owning module's unit tests, static analysis and supported-platform builds.
- Contract/schema changes run local validation and the affected producer/consumer contract tests.
- Expensive full-workspace builds run for release candidates or genuinely cross-cutting changes, not for every unrelated file edit.
- Concurrency groups and path filters should prevent duplicate sweeps. Do not suppress failed checks, required reviews, branch protection or security gates to make a queue appear green.
- Auto-merge is allowed only after required checks and approvals succeed on the exact head revision.

A test result is evidence only for the code and configuration it actually exercised. Record platform, compiler/toolchain, revision and unsupported cases.

## 8. Documentation as an engineering interface

Each repository maintains its own root README, documentation index, build/test instructions, public contract references and ADRs. Keep one canonical explanation for each topic and link to it rather than copying near-identical sections into multiple files.

For every feature, label its state accurately: **implemented**, **partial**, **experimental**, **planned**, **blocked** or **not applicable**. A roadmap, mockup, schema or design document is not implementation evidence. Examples should be reproducible and tested where possible.

When compressing documentation, preserve commands, public interfaces, limits, warnings, diagnostic codes, migration steps, ownership and verification evidence. Remove duplication only after checking the implementation and tests.

## 9. Adoption sequence

1. **Inventory:** record each repository's owner, stack, public interfaces, build commands, tests and release artifacts.
2. **Normalize:** align the documentation index, naming, error conventions, version metadata and module boundaries without changing public behavior.
3. **Contract:** validate existing schemas and publish only the interfaces with a real producer and consumer.
4. **Verify:** add targeted contract, compatibility, security and platform tests for each changed boundary.
5. **Release:** pin exact source/artifact versions, record provenance and roll out independently. Coordinate a multi-repository release only when a shared contract requires it.

## 10. Change acceptance checklist

- [ ] The owning repository and public interface are identified.
- [ ] No private implementation or unrelated domain logic was copied across repositories.
- [ ] Input size, resource use, ownership, permissions and side effects are bounded.
- [ ] Errors and unsupported capabilities are explicit and fail safely.
- [ ] Schema/API/ABI compatibility and migration behavior are documented.
- [ ] Tests cover normal, invalid, boundary and unavailable-provider cases.
- [ ] Documentation points to the implementation and states its actual maturity.
- [ ] CI checks are relevant to the changed paths and preserve mandatory safety gates.
- [ ] Release provenance, license obligations and rollback/recovery behavior are recorded when applicable.

**Integration principle:** exchange capabilities through evidence-backed contracts; never exchange ownership or implicit authority.
