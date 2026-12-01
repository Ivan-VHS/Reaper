# Reaper Plan IR v1 quick start

This quick start uses the read-only bootstrap validator for `reaper.plan-ir/v1`. It does not invoke a Reaper source compiler or execute a plan.

## Validate the conformance corpus

From the repository root, using Python 3.10 or newer:

```sh
python -m unittest tests.test_plan_ir_conformance -v
```

The test runner reads `conformance/plan-ir/manifest.v1.json`, validates every positive fixture and checks the exact stable diagnostic code for every negative fixture.

## Validate one plan

```sh
python - <<'PY'
import json
from pathlib import Path
from reaper.plan_ir import validate_plan

path = Path('conformance/plan-ir/valid-release-plan.json')
plan = json.loads(path.read_text(encoding='utf-8'))
print('canonical execution order:', ' -> '.join(validate_plan(plan)))
PY
```

The returned order is deterministic. Validation does not perform file, network, process, clock, randomness or device operations. It does not mutate Repository OS or DAK state.

## Extend the corpus

1. Add a fixture under `conformance/plan-ir/`.
2. Register it in `manifest.v1.json` with `expected: valid` and `topological_order`, or `expected: invalid` and the exact `RPR-PLAN-*` code.
3. Add a focused assertion to `tests/test_plan_ir_conformance.py` when the case tests a boundary not already expressed by the manifest.
4. Run the command above and include the updated spec/schema/fixture/CI evidence in the same PR.

A green bootstrap corpus is not full Reaper compiler conformance. The `.rpr` producer, native validator parity and Span/SourceMap propagation remain separate acceptance gates.
