# VHS-IR v2 conformance seed

This directory starts the v2 conformance corpus. The first fixture is
[`add_i64.vhsir.json`](../../language-fabric/v2/examples/add_i64.vhsir.json)
with its source in
[`add_i64.rpr`](../../language-fabric/v2/examples/add_i64.rpr).

The fixture demonstrates:
- source and adapter identity with a SHA-256 source digest;
- UTF-8 byte source spans;
- typed fixed-width integer values;
- an explicit checked-add opcode and `panic` effect;
- a function/block/terminator structure and declared execution budget.

**Evidence boundary:** this is a format and mapping fixture, not proof that the v2 verifier, interpreter, native backend or this exact program has executed. Add execution status only after both the Reaper verifier/runtime and Pytyliki native verifier accept the module and differential tests pass.

Required next fixtures: branch with block arguments, loop/back-edge dominance, Result/throw/unwind cleanup, ownership move/borrow, memory-token ordering, async cancellation, actor mailbox ordering, SQL transaction rollback, audio offline graph, denied host capability, malformed source-map bounds and budget exhaustion.
