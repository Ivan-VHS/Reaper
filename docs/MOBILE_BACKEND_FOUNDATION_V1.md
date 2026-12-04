# Mobile Backend Foundation — Reaper

## Decision
Reaper is a systems language/toolchain. Mobile backend work must extend the existing language services and runtime contracts; it must not invent full compiler/runtime parity or turn reference policy into privileged execution.

## Target architecture
- Versioned service layer for project metadata, diagnostics, language-server requests and bounded remote build/job orchestration where existing toolchain stages support it.
- Native compiler/runtime remains authoritative; API payloads map to canonical Semantic Core and diagnostics.
- Mobile companion is an editor/inspection/control surface, not a claim of full desktop IDE or native compilation on every phone.
- Authentication, authorization, quotas, workspace isolation and audit records are mandatory for remote execution; local-only mode remains supported.

## Implementation stages and gates
1. Audit LSP/DAP, CLI, semantic contracts, native targets and build/conformance pipeline.
2. Define stable API schemas and capability negotiation by backend/stage.
3. Implement adapters only over verified CLI/LSP/runtime functions.
4. Add mobile client API contract and project/diagnostic views; remote builds are opt-in and sandboxed.
5. Validate conformance, quotas, malicious project inputs, cancellation and transport errors.
6. Report feature parity by tested corpus, never by endpoint presence.

## Release acceptance
No endpoint may imply a compiler stage or backend exists unless it is executable and conformance-tested. No arbitrary code execution without isolated workers and explicit policy.
