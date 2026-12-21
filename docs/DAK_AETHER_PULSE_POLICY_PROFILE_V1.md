# Duck AETHER-PULSE policy profile — Reaper boundary v1

**Status:** integration note; no Reaper language feature or runtime API is added  
**Owning product:** Duck  
**Policy source:** Duck `policy/specs/system/aether_pulse.rpr`  
**Canonical product contract:** [Duck AETHER-PULSE architecture v1](https://github.com/Ivan-VHS/DAK/blob/main/docs/AETHER_PULSE_ARCHITECTURE_V1.md)

## Purpose

AETHER-PULSE uses Reaper only for deterministic policy over already-normalized, non-identifying operating-system performance aggregates. Duck owns the OS product, privileged capabilities, service lifecycle and all Duck-specific policy files. Reaper owns the language, compiler and runtime implementation.

This profile does not move Duck-owned source into the Reaper repository and does not make AETHER-PULSE a generic Reaper subsystem.

## Supported policy surface

The Duck module uses the existing, documented `craft`, `when`, `yield`, list and arithmetic subset. Its input is a bounded tuple containing a local monotonic sequence, a device-local monotonic timestamp and four aggregate pressure values in the range 0–1000.

The module:
- rejects malformed, missing or out-of-range data;
- computes a deterministic resource-pressure score;
- returns advisory power-save, balanced, responsive-user-requested or indeterminate labels;
- requires bilateral user consent, an authenticated peer, an established RMSP session and a specific capability before it can approve aggregate sync;
- permits only an explicitly confirmed action scoped to an AETHER-PULSE-owned worker.

The policy has no I/O, hardware, timer, network, process-inspection, scheduler, power-management, filesystem or kernel effects. It cannot identify a person or infer presence, proximity, attention or cognitive state.

## Explicit non-goals

No new `stream`, `flow`, sensor, system-service, kernel-hook or driver syntax is proposed. No new ambient capability is added to the Semantic Core. The profile does not use raw TSC/CNTVCT readings, Wi-Fi CSI, microphone/audio, magnetometer, clipboard, screen contents or process command lines.

A Reaper policy result is a deterministic decision value, not an authorization token. Duck's native host boundary must independently validate caller identity, current capability generation, process ownership, user settings and bounds before any action.

## Compiler and maturity boundary

The Duck-owned test corpus runs against its pinned Reaper reference runtime in tree-walk and VM modes. This is not evidence that native C17 AOT emits a system daemon, that Typed IR has acquired ambient platform effects, or that a Windows/Android provider exists.

Any future compiler change must update the Semantic Core, grammar, typed/effect model, conformance corpus and each supported backend together. Until then the policy remains within the currently implemented pure language subset.

