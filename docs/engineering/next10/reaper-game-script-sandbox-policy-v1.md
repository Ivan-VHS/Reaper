# NEXT-10: Reaper Game Script Sandbox Admission Policy v1

**State:** pure Reaper policy library and treewalk/VM differential test submitted.

| Stage | Outcome | Acceptance gate | Status |
|---|---|---|---|
| 1 | Exact capability allowlist | Known set accepted; filesystem/device/syscall/native capabilities rejected | Implemented |
| 2 | Duplicate capability rejection | Duplicate identifiers fail closed | Implemented |
| 3 | Resource budget validation | Integer bounds and stack<=memory | Implemented |
| 4 | Invocation admission | Capability and memory/instruction/command/host-call ceilings enforced | Implemented |
| 5 | Treewalk/VM parity | Same source fixture and output on both engines | Submitted; CI pending |
| 6 | Static type and manifest schema | Versioned JSON schema and semantic validation | Predicted |
| 7 | Bytecode sandbox executor | Capability checks at host-call boundary | Blocked on runtime architecture |
| 8 | Deterministic instruction metering | Exhaustion traps and exact counter fixtures | Predicted |
| 9 | Memory isolation and host-call ABI | Guarded arena, no ambient OS imports, negative escape tests | Predicted |
| 10 | DAK end-to-end capability bridge | Reaper manifest -> DAK verifier -> bounded host services | Predicted |

## Known / Inferred / Unknown

- **Known:** Reaper has pure policy validators and a treewalk/VM interpreter test harness.
- **Known:** the new module does not execute or isolate scripts and does not meter actual VM instructions or memory.
- **Inferred:** the allowlist and quota manifest can be carried into a future verified bytecode host-call ABI.
- **Unknown:** the final native sandbox mechanism, memory isolation and target-specific execution guarantees are not yet established.
