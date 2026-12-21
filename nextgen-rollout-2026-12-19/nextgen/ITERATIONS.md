# Reaper — three improvement iterations

## Iteration 1 — Contract normalization and correctness
- Added immutable project identity, versioned exchange contracts and a typed example receipt.
- Tightened manifest identity, capability IDs, release-train and required-field checks.
- Rejected malformed IDs, duplicate capabilities, undeclared contracts and timestamps without timezone.

## Iteration 2 — Inter-repository compatibility
- Declared provided and consumed contract IDs in ecosystem/manifest.v1.json.
- Added the 10-project provider/consumer registry and global graph audit.
- Added negative tests for foreign producers and undeclared contracts.
- Kept peer exchange data-only; no shared runtime or implicit remote write path.

## Iteration 3 — Security, reproducibility and release readiness
- Bound every sample payload to a canonical SHA-256 digest and required provenance.
- Added tamper-detection and missing-integrity regression tests.
- Added CI with minimal contents: read permission and no install-time dependencies.
- Added explicit project guardrails to prevent overstating runtime capability.

## Evidence and status
**Local overlay:** prepared and validated.  
**Runtime adapter:** planned, not implemented in this contract-only overlay.  
**Native project build/tests:** not part of this overlay; run each project's native CI before merge.
