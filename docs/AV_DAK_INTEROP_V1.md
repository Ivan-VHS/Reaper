# DAK endpoint AV interoperability v1

**Status:** integration boundary and ownership contract. This document does not claim that Reaper is an endpoint antivirus.

## Canonical ownership

- DAK owns endpoint malware signatures, detection-bundle trust, malware verdicts, OS security events and enforcement capabilities.
- Reaper owns repository/source security scanning, deterministic report orchestration and the language-level policy contracts it implements.
- Pytyliki owns bounded native host mechanisms and sensor primitives.
- OPlague owns read-only device/driver/package evidence.
- VentuSample owns offline audio-product and repository-local integrity workflows.

## Three different things called BAV / Beelzebul

These outputs must remain separate:

1. **Reaper Beelzebul / Java Guard — \`bav.security.report.v1\`:** a read-only repository/source scanner for source files, credentials, static patterns and CI/workflow risks. It is not a host file verdict, real-time scanner, process monitor or execution blocker.
2. **Reaper Red Sparrow — \`reaper.bav-red-sparrow-policy.v1\`:** a bounded text-context review classifier with clear/review/error outcomes. It is not a malware signature catalogue and is not evidence that a file is malicious.
3. **DAK endpoint AV — \`dakos.bav.security-bundle.v1\` and \`duckos.security-events.v1\`:** the OS-owned endpoint malware policy and normalized security-event boundary. DAK validates detection provenance and decides whether an event may be trusted.

Do not add source-scanner findings, Red Sparrow topic/context matches, confidence values or report verdicts to DAK malware confidence. They must never set \`DUCKOS_SECURITY_FLAG_MALICIOUS_CONTENT_MATCH\`, request quarantine or trigger a process/file enforcement action.

## Safe hand-off

Reaper may retain its source findings in \`bav.security.report.v1\` and expose their identifiers, bounded paths and reasons for review. That report can be attached to a DAK repository/build audit as source-integrity evidence, but it does not become a host scan.

Only a DAK-owned, authenticated endpoint adapter may convert a verified content match into a DAK \`file.modify\` event with a non-empty indicator ID and the dedicated malicious-content flag. A JSON field or a caller-supplied trust label is not authentication. The DAK C11 engine returns an advisory recommendation; it does not enforce the recommended action until a separate, verified DAK policy broker and native sensor exist.

The existing Reaper report merge remains read-only and deterministic. A missing Java Guard or Beelzebul component remains an error, not a clean partial scan. This does not make the Reaper BAV pipeline a security boundary for DAK.

## Shared repository scanner core

The shared Beelzebul repository scanner used by Pytyliki, Reaper, OPlague and VentuSample is version **1.1.0**. The shared source, tests, policy, schema and federation checker are byte-identical. Repository workflows, Reaper's Java Guard, the BAV report schema and product-specific documentation intentionally remain local.

The federation check compares only shared artifacts. It must not require the four repositories to have byte-identical CI workflows or documentation, because those files encode different build targets and safety boundaries.
