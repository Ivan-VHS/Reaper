# Reaper Game Script Sandbox Admission Policy v1

**Owner:** Reaper  
**Language:** Reaper standard library  
**State:** pure capability/quota policy; no sandbox executor

## Capability model

The policy uses an exact allowlist:
- `world.read`
- `world.command`
- `assets.request`
- `audio.emit`
- `input.read`
- `net.send`

Any other capability is rejected. There is no wildcard, inherited filesystem permission, native module load, raw syscall, process spawn, kernel memory or device control.

## Resource budgets

The v1 manifest carries memory, instruction, stack, command and host-call budgets. Values are integer-bounded; stack size cannot exceed the memory ceiling. An invocation is admitted only when the operation is declared and all requested/current budget counters remain within the manifest.

## Manifest

The policy tuple is:

`[schema, script_id, capabilities, memory_bytes, instruction_budget, stack_bytes, command_budget, host_call_budget]`

## Explicit limitations

This module is an admission policy only. It does not compile scripts into bytecode, provide a process/VM sandbox, meter actual executed instructions, enforce memory mappings, isolate syscalls or implement deterministic garbage collection. The eventual sandbox executor must enforce these budgets independently at runtime; a policy pass is not proof of isolation.

## Verification

```sh
python -m unittest tests.test_game_sandbox_policy -v
```

The test runs the same policy fixture against Reaper's tree-walk interpreter and bytecode VM.
