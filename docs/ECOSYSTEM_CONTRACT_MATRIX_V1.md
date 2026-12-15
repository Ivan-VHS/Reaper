# Ecosystem contract matrix v1

## Purpose

This registry is the reviewed coordination view for the Ivan-VHS project mesh. It does not replace the project-owned contracts. It records who owns each boundary, which immutable repository revision was inspected, where the contract evidence lives, and which gaps remain open.

Reaper coordinates language and cross-project compatibility. It does not take ownership of Pytyliki's native mechanisms, DAK's kernel/OS contracts, VentuSample's DSP, OPlague's read-only device evidence, Kaskad's proof records, SAM's governance, or the domain contracts of the other projects.

## Explicit peer interfaces\n\nThe matrix records producer, consumer, contract identity, version, transport, maturity state and artifact locations for the native C ABI, DAK host adapter, read-only device snapshot, Ventu audio contract and Kaskad evidence exchange. A specified-only interface remains a specification, not an implemented runtime edge.\n\n## Non-interchangeable ABI identities

The term DABI64 is not a global ABI identity.

- Reaper's module C ABI v1 uses a 24-byte `ReaperDabi64Value` and a platform C calling convention.
- DAK's entry DABI64 v1 uses a 16-byte tagged value, a 48-byte call frame and the custom R10/R11/RAX entry convention.

These are separate contracts. A reviewed adapter must translate the call frame, values, ownership, errors and version checks. Direct structure casts or name-based compatibility are forbidden.

## Type and hardware capacity

The matrix separates target facts from frontend workspace limits. For the pinned Pytyliki revision, the generic layout descriptor accepts up to 256 fields while the KREMNIY source frontend has a lower per-type bound and bounded parser tables. The current frontend limits are implementation capacities, not ISA limits.

The x86_64 target facts are recorded separately: LP64 pointer width, uint64 layout arithmetic, 16-bit I/O port addresses, 32-bit port accesses, and the usable interrupt-vector interval 32..255. The proposed Pytyliki capacity pull request widens the region and IRQ declaration tables to 256 and 224 respectively. Those changes are deliberately marked proposed until merged and re-pinned. Type-count and per-aggregate expansion remain gated on a caller-owned workspace design and measured stack budget; no memory-bound is silently removed.

## Immutable source and dependency integrity

Peer repositories are checked out at exact Git commit SHAs. The validator checks the pinned commit and whether the clone uses SHA-1 or SHA-256 Git object format. Updating a peer pin is a deliberate lock refresh, not an implicit pull of `main`.

The matrix's path checks establish that contract sources and gate definitions exist at the inspected revision. They do not prove that a workflow is enabled in GitHub settings, that remote branch protection is configured, or that every check passed. Those are separate observations.

## Reaper compatibility

The federation workflow runs the same Reaper conformance source twice on the reference runtime and twice on the VM, compares stdout byte-for-byte, and requires the canonical pass marker. Native compiler and platform backend claims remain separate evidence gates.

## Reproducibility

The workflow repeats the Reaper fixture and runs Pytyliki's ABI layout tests and deterministic ELF64 object/hash conformance on pinned source. This establishes bounded repeatability evidence for those profiles; it does not claim that every product build in every repository is already bit-for-bit reproducible.

## Independent security gates

CodeQL, secret-history scanning, repository-specific security analysis and scientific review remain independent project gates. The registry reports security coverage gaps instead of treating missing workflows as success. Five projects currently have separate, open security-baseline pull requests; those proposals are not counted as active gates until merged into their default branches.

## Validation

Run locally:

~~~sh
python tools/validate_ecosystem_contract_matrix.py --self-root .
python tests/test_ecosystem_contract_matrix.py
~~~

The GitHub workflow also checks out all peers at the locked revisions, verifies Git object formats, and validates all contract artifacts and gate definitions.
