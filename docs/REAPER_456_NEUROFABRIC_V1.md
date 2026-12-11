# REAPER 456 NeuroFabric v1

**Protocol:** \`reaper.456.neurofabric.v1\`  
**Runtime:** Reaper Python reference runtime  
**Source API:** \`stdlib/neuro456.rpr\`  
**Status:** implemented reference-runtime subsystem; native C17 parity is not claimed.

## Identity

**REAPER 456 // NEUROFABRIC** is the orchestration and execution layer for Reaper neurofunctions and small automations. 456 identifies one execution standard, not a count of built-in AI models and not a claim that the runtime performs neural-network inference itself.

The mnemonic has three parts:

- **4 phases:** observe, normalize, plan, commit.
- **5 roles:** classify, recall, select, compose, verify.
- **6 guarantees:** deterministic order, explicit effects, bounded execution, transactional state patches, trace journal, and fail-closed dependency handling.

## What it owns

NeuroFabric provides a per-interpreter registry, event routing, dependency ordering, callback invocation, payload contracts, state patches, signal collection, capability checks, and a bounded execution journal.

Each handler is a normal Reaper \`craft\` function with exactly one argument: its context map.

## Source API

Import the library explicitly:

\`\`\`rpr
import "stdlib/neuro456.rpr" as neuro
\`\`\`

Register a handler:

\`\`\`rpr
craft normalize(context) {
    yield {
        "value": context["payload"]["text"] ++ " | normalized",
        "state_patch": {"normalized": true},
        "signals": ["text.normalized"]
    }
}

make registration := neuro.register(
    "n456.normalize",
    "text.received",
    normalize,
    20,
    ["pure"],
    [],
    {"required": ["text"], "properties": {"text": "text"}}
)
\`\`\`

The seven registration arguments are:

1. Stable ID matching \`n456.<lowercase-name>\`.
2. Exact event name or \`*\` for a wildcard handler.
3. Reaper \`craft\` function (one context parameter).
4. Priority from -1000 through 1000.
5. Declared effect labels.
6. Dependency IDs, which must already be registered.
7. Optional input schema, or \`nothing\`.

Dispatch:

\`\`\`rpr
make report := neuro.dispatch("text.received", {"text": "hello"})
emit report["status"]
emit report["value"]
\`\`\`

Other operations are \`neuro.catalog()\`, \`neuro.inspect()\`, \`neuro.enable(id, enabled)\`, and \`neuro.reset_state()\`.

## Handler context

A handler receives a detached map containing. The `state` field is populated only when the handler declares `state.read`; otherwise it is an empty map. A non-empty `state_patch` is accepted only when the handler declares `state.write`.

| Field | Meaning |
|---|---|
| \`protocol\` | Protocol identifier |
| \`run_id\` | Monotonic per-interpreter dispatch number |
| \`phase\` | Ordered 456 phase names |
| \`function_id\` | Current registered handler |
| \`event\` | Dispatched event name |
| \`payload\` | Validated event map |
| \`state\` | Snapshot of committed and earlier-in-this-run state |
| \`previous\` | Previous successful handler value |
| \`signals\` | Signals emitted by earlier successful handlers |

A regular return value becomes the next handler's \`previous\` value. To update state or emit signals, return a control map:

\`\`\`rpr
yield {
    "value": "next value",
    "state_patch": {"key": "value"},
    "signals": ["operation.completed"],
    "halt": false
}
\`\`\`

The keys \`value\`, \`state_patch\`, \`signals\`, and \`halt\` activate the control-map form. A returned map without any of those keys is treated as an ordinary value.

## Determinism and failure model

The selected dependency closure is topologically sorted. Among currently ready handlers, higher priority executes first; equal priorities are ordered by ID. Dependencies always execute before dependents.

State access is explicit at the handler boundary: `state.read` exposes the detached current state snapshot; `state.write` authorizes a returned non-empty `state_patch`. Declaring an effect is not a substitute for a host capability: every declared effect must also be present in the interpreter's capability set.

A handler is denied when its declared effects are not present in the host-injected capability set. By default only \`pure\`, \`state.read\`, and \`state.write\` are granted. Reaper source cannot expand this set. A trusted embedder can pass \`neuro456_capabilities\` when constructing \`Interpreter\`.

Payloads, handler results, state, signals, and reports must be finite JSON-compatible data and fit the configured payload-byte limit. Registry size and handlers per dispatch are bounded by the interpreter's collection limit and the 456 limits.

State patches are committed atomically for the whole dispatch: any handler failure or capability denial rolls back all state changes from that dispatch. Successful earlier handler values and signals remain visible in the report for diagnosis. This state transaction cannot reverse external side effects performed by a host capability; such effects must be explicitly granted and made idempotent by the embedder.

Failed dependencies are skipped. A handler may return \`{"halt": true}\` to stop the remainder of the plan intentionally. Nested dispatch and registry mutation during dispatch are rejected. The recent-run journal is bounded.

## Running the example

From the repository root:

\`\`\`sh
python -m reaper examples/neuro456_pipeline.rpr
\`\`\`

The example composes message normalization with the REAPER 456 signature. It does not contact an external model or network.

## Maturity boundary

This release is an implemented orchestration subsystem in the Python reference runtime and its Reaper \`.rpr\` standard-library surface. It is not yet a native C17, VM-independent host ABI, neural inference engine, or process-isolated scheduler. Those require separate backend implementations and differential conformance gates.
