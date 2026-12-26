# Control-flow-aware ownership verification v1

**Status:** implemented verifier API and unit-test fixtures on the feature branch. Automatic lowering from every Reaper AST/VM/native backend into this contract remains a separate integration gate.

## Purpose

The earlier semantic-obligations verifier checked one ordered ownership-event trace. A trace can verify resource transitions in that sequence, but it cannot establish that every branch, merge, loop and function exit is safe.

This addition accepts a bounded control-flow graph (CFG). Each basic block carries an ordered tuple of ownership events and a tuple of possible successor blocks. The checker propagates resource state over every reachable edge.

## API

The implementation is in `reaper/ownership_cfg.py`:

- `OwnershipBlock(block_id, events, successors)`
- `OwnershipCFG(entry_block, exit_blocks, blocks)`
- `verify_ownership_cfg(regions, resources, cfg)`
- `verify_ownership_cfg_document(document)`

The language-neutral JSON wire contract is `language-fabric/v2/ownership-cfg.v1.schema.json` (`vhs.ownership-cfg.v1`). Reaper, OPL/OPLAG, Kremniy/PTL, K3, Ventu and other frontends can exchange the same ownership graph without changing their surface grammars. The schema constrains the interchange shape; the verifier performs graph-wide semantic checks and applies aggregate resource bounds.

The common semantic admission API accepts the graph as a keyword-only argument:

```python
analysis = analyze_semantic_obligations(
    contract_with_empty_ownership_events,
    ownership_cfg=cfg,
)
```

The contract's resource and region tables are shared by both ownership modes. When `ownership_cfg` is supplied, `ownership_events` must be empty. This prevents contradictory dual representations. The JSON adapter accepts decoded mappings only; it does not parse source files or execute a language frontend. Existing callers that omit `ownership_cfg` continue to use the original linear event-trace verifier.

## Verified properties

1. **Use-after-move / use-after-drop:** a consumed resource cannot be read, borrowed, moved or dropped again on any reachable path.
2. **Linear ownership:** every owned resource marked `must_consume` is moved or dropped before every declared exit.
3. **Affine ownership:** owned resources with `must_consume=false` may remain live at an exit, but cannot be consumed more than once.
4. **Borrow discipline:** shared borrows permit reads but block writes; mutable borrows are exclusive; borrowed values cannot be moved or dropped; every borrow must end before a function exit.
5. **Control-flow joins:** all incoming paths must have identical resource and active-borrow states. A path-dependent state is rejected instead of being guessed or silently merged.
6. **Loops:** ownership state is checked on back-edges. A loop cannot consume a resource and then re-enter with that resource live.
7. **Graph integrity:** unknown successors, duplicate IDs/edges, unreachable blocks, undeclared exits and blocks that cannot reach an exit are rejected.
8. **Bounded work:** CFG block, edge, resource, region and event counts are capped before analysis.

The new stable diagnostic is `RPR-SEM-0010`; existing effect, target, budget and linear-trace diagnostic codes are unchanged.

## Deliberately conservative boundary

The join rule requires exact state equality. It does not yet implement ownership phi nodes, path-sensitive option types, destructor insertion, exception-unwind edges, async cancellation edges or automatic CFG extraction from Reaper's existing SemanticIR/VHS-IR.

The new checker is therefore a real control-flow ownership verifier for its explicit CFG contract, not a claim that all current Reaper programs are already borrow-checked. The next compiler integration gate is to emit this graph from resolved typed IR and include all normal, exceptional and cancellation exits before advertising full source-language ownership guarantees.

## Test coverage

`tests/test_ownership_cfg.py` covers equivalent branch consumption, mismatched join states, every-exit linearity, cross-block use-after-drop, escaping borrows, stable loop state, loop re-consumption, affine exits, cross-block borrow lifetimes, unreachable blocks, duplicate static borrow IDs and integration through semantic admission.

Run in the Reaper repository:

```sh
python -m unittest tests.test_ownership_cfg tests.test_semantic_obligations
```

The test definitions are committed in this change; their pass/fail result must be taken from CI for the exact branch commit, not inferred from the presence of test files.
