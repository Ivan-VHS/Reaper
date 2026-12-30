# VHS-IR v2 conformance seed

> **Compatibility suite:** Universum IR v1 (`universum.ir.v1`) is now the canonical interchange format. This directory and its fixtures remain the frozen VHS-IR v2 compatibility corpus; they are not the new canonical producer or backend suite. See [`Universum IR v1`](../../docs/UNIVERSUM_IR_V1.md).

This directory contains the first v2 format and execution fixtures. The module is
[`add_i64.vhsir.json`](../../language-fabric/v2/examples/add_i64.vhsir.json)
with its Reaper source in
[`add_i64.rpr`](../../language-fabric/v2/examples/add_i64.rpr).

Run the initial Reaper reference verifier/VM tests from the repository root:

```sh
python -m unittest -v tests.test_vhs_ir_v2
```

The implemented profile verifies module/source identity, UTF-8 byte spans,
integer/boolean types, declared effects, unique SSA identities, definition order,
cross-block dominance, typed block arguments, CFG reachability and a closed
opcode subset. The bounded VM executes checked-add and branch/block-argument
fixtures and enforces step/wall-time budgets and supervisor-granted capabilities.

**Evidence boundary:** the checked-add fixture is executable by the initial
Reaper reference-VM subset. This is not evidence of a source-to-v2 compiler
producer, Pytyliki C11 v2 verifier, native backend, or cross-language parity.

Required next fixtures and implementation gates: source-compiler producer,
branch/loop lowering, function calls, Result/throw/unwind cleanup, ownership
move/borrow, memory-token ordering, async cancellation, actor mailbox ordering,
SQL transaction rollback, audio offline graph, native verifier parity, denied
host capabilities, malformed source-map bounds and budget exhaustion.
