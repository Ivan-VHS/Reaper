# Application Access Policy v1

**Status:** canonical product-level policy for Reaper-governed applications  
**Default application mode:** read/write for application-owned data and outputs

## Decision

No user-facing application is classified globally as `read-only`. An application may create, update, organize, export and remove data inside its declared application-owned scope when the host grants the corresponding capability. Its exact available actions still depend on implementation maturity and verified adapters.

The phrase **read-only** describes an individual operation or data source, not the application as a whole. Examples include hardware inventory snapshots, sensor telemetry, package parsing, static source inspection and security scans.

## Capability domains

Applications declare the resources they need. The host issues scoped capabilities rather than granting ambient access:

- `app-state.read` / `app-state.write` — the application's own preferences, records and managed data.
- `workspace.read` / `workspace.create` / `workspace.update` / `workspace.delete` — a user-selected workspace and explicitly bounded paths.
- `process.execute` — an exact allow-listed tool or preset, with visible arguments and resource limits.
- `device.control` / `driver.lifecycle` — typed platform operations through a qualified system broker.
- `network.connect` — declared destinations and protocols only.
- `privilege.elevate` — a narrowly scoped operating-system authorization, never ambient administrator access.

No app receives host, device, process, network or privilege capabilities merely because it is installed.

## Write transaction requirements

Every operation that changes persistent or external state must declare its target, expected prior state, requested effect and failure behavior. The host must validate the scope, show the proposed change, obtain approval when the operation is consequential, record an audit receipt and verify the postcondition. Operations that can be rolled back must provide a recovery path. Existing data must not be silently overwritten.

## Hardware and system lifecycle

Inventory, telemetry collection, package parsing and evidence validation remain non-mutating. They do not make the entire application read-only.

Install, remove, enable, disable, update, firmware or other system-changing operations require a separate typed broker and platform adapter. The adapter must verify package provenance and integrity, exact hardware identity, authorization, recovery availability and post-change state. Arbitrary shell commands, untrusted package execution and implicit privileged writes are not valid application capabilities.

## Implementation status

A policy declaration is not implementation evidence. Where an adapter is missing or unqualified, the application remains write-capable for its implemented app-owned resources, while the specific host action is reported as unavailable or awaiting adapter qualification. Do not describe the whole app as read-only and do not claim a host operation is implemented before its tests pass.

## Conformance

A conforming application must:

1. expose its supported read and write actions in its manifest;
2. keep app-owned data separate from host/system resources;
3. validate every write request and enforce declared scope;
4. require explicit authorization for consequential external changes;
5. produce an auditable result and verify the postcondition;
6. report unsupported or unqualified actions honestly.
