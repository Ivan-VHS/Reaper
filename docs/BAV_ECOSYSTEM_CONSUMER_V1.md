# BAV Ecosystem Consumer — Reaper

**Role:** ecosystem contract and repository/source-security provider  
**Endpoint authority:** https://github.com/Ivan-VHS/DAK  
**Canonical repository policy:** security/beelzebul.v1.json in this repository  
**Consumer manifest:** security/bav-ecosystem-consumer.v1.json

## Responsibilities

Reaper owns the cross-project consumer contract and the repository-security side of BAV:

- the 66-rule Beelzebul repository policy and read-only scanner;
- the Java 17 AST-aware Java Guard;
- the Reaper bav.security.report.v1 repository/source report;
- policy-contract validation and compatibility fixtures;
- the versioned ecosystem consumer schema and adapters.

Reaper does **not** own endpoint signatures, endpoint malware verdicts, DAK quarantine or kernel enforcement. Those remain DAK-owned.

## Contract separation

| Contract | Meaning | Owner |
|---|---|---|
| DAK.bav.security-bundle.v1 | Signed endpoint detection-policy bundle (.bav) | DAK |
| beelzebul.security.v1 | Canonical 66-rule repository policy | Reaper |
| beelzebul.report.v1 | Beelzebul repository scan report | Reaper |
| bav.security.report.v1 | Combined Beelzebul + Java Guard repository report | Reaper |
| bav.red-sparrow-defender.v1 | Sensitive-context review taxonomy | DAK policy; Reaper adapter |

These reports are not interchangeable. A repository scan cannot make an endpoint file-malware verdict. Context tags cannot change malware confidence, block a build, or authorize quarantine.

## Current maturity

- Beelzebul 66-rule scanner: existing read-only repository scanning implementation.
- Java Guard: existing JDK 17 AST-aware SAST component; heuristic findings require review.
- AppGuard 666: a control catalog; each control still needs implementation evidence before it can be called active.
- Native Reaper BAV evaluator: specified only unless native implementation and parity tests are present.
- Cross-repository consumer manifest: declarative contract metadata, not a runtime adapter.

## Required behavior

1. Preserve the exact canonical policy bytes and validate every mirror against Reaper's canonical source.
2. Keep scanning deterministic, bounded and read-only; never execute inspected project code.
3. Fail to error/review/unknown when a component is missing or malformed; never synthesize a green result.
4. Redact credentials and source payloads from output and audit events.
5. Keep Java/SAST, repository, endpoint-malware, context, privacy and provenance evidence independently addressable.
6. Do not create new FFI, elevated, network, process-monitoring or destructive operations through this contract.

## Implementation gate

The consumer schema is canonical in DAK at schemas/bav-ecosystem-consumer.v1.schema.json. Reaper CI must validate its local manifest against the pinned schema and run existing repository BAV tests. Native adapters are separate work and require tests on their declared targets; adding this document does not make them active.
