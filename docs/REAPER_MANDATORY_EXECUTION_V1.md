# Reaper-mandated execution authority v1

**Status:** policy adopted; foreign runtime dispatch remains blocked until independently qualified.  
**Canonical control language:** Reaper (.rpr)  
**Executable policy:** reaper/mandatory_execution_policy_v1.rpr  
**Executable tests:** reaper/tests/mandatory_execution_policy_v1_tests.rpr

## Decision

Reaper is the sole admission, policy and dispatch authority for executable language layers in every repository. A language-specific compiler or runtime is not an independent authority to run application logic, scripts, plugins or child programs. Foreign code may execute only through a Reaper-dispatched, versioned adapter after every gate passes. A direct interpreter, shell, foreign CLI or child-process launch that bypasses Reaper is denied.

This is a default-deny policy, not a claim that the universal Reaper dispatcher or all language adapters are already implemented. The current foreign dispatch status is NOT_QUALIFIED; keep foreign execution blocked until a real Reaper dispatch path and its tests pass. Do not fall back to a raw interpreter or shell to make a workflow green.

## Responsibilities

- **Reaper:** source of truth for language semantics, compiler policy, typed IR, application/domain rules, validation, execution admission, orchestration and cross-language dispatch.
- **Language adapter:** a versioned, qualified bridge for one declared language and target. It must preserve semantics and source mapping; catalog presence alone is not support.
- **Native boundary:** C17 bounded runtime/ABI; DABI64 and ELF target adapters. Native mechanisms remain allowed only through a declared versioned ABI, Reaper admission, a reviewed adapter, conformance evidence, explicit capabilities and resource limits. They do not own parallel product policy.
- **Data and interchange formats:** JSON, YAML, Markdown, HTML, CSS, SQL, Dockerfile and similar formats remain formats/data. Reaper owns applicable parsing, query contracts, validation, generation and transformation.

## Admission requirements

A foreign source request is executable only when a Reaper dispatcher, bounded frontend, semantic mapping, typed IR verification, qualified backend, preserved source maps, positive/negative/malformed/boundary/differential conformance, a Reaper capability grant, enforced CPU/memory/time/output/process limits and explicit operator approval are all present.

Native boundary calls require Reaper admission, a versioned ABI, a reviewed adapter, conformance evidence, a capability grant and bounded resources.

Unsupported syntax, unknown languages, absent evidence, missing adapters, capability denial or runtime mismatch must fail closed. Legacy code may remain as a differential oracle until behavior parity is demonstrated; do not delete or rename it mechanically.

## Actual runtime qualification

The foreign-language catalog is inventory, not execution support: its 29 entries remain disabled until adapter conformance. NEKO v2 is a lossless data container and does not execute payloads. Although an earlier NEKO v1 document described a command named reaper neko run, the current Reaper CLI implementation does not expose that command: the current source exposes package/inspect/unpack/open/catalog operations, not a qualified general-purpose foreign launcher. Treat universal process dispatch as NOT_QUALIFIED.

The GitHub workflow runs the current Reaper reference host to validate this policy source and tests. That is not evidence of a native self-hosted Reaper bootstrap or support for any foreign runtime.

## Completion rule

Migration remains IN_PROGRESS until each used language/adapter has a source inventory, semantic bridge, backend, differential fixtures, bounded execution evidence and a working Reaper dispatch route. Only then may that adapter be individually enabled. Global defaults remain deny.
