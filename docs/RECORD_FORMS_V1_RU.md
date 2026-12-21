# Reaper Shape Records v1

stdlib/record_forms.rpr adds eighteen native Reaper record topologies. This is a pure standard-library module: it constructs and validates values, but performs no file, network, process or device effects. It uses the existing Reaper grammar, module loader, runtime and collection limits.

## The eighteen forms

| Form | Physical/logical shape | What it makes explicit |
|---|---|---|
| ribbon | Monotonic beats: [tick, lane, operation, payload] | Append order and watermark |
| braid | Independent lanes with a join policy | Barrier, zip or race synchronization |
| constellation | Vertices plus typed arcs | Graph identity and referential integrity |
| lattice | Sparse [x, y, symbol, weight] cells | Coordinates without storing empty cells |
| ledger | Account set plus debit/credit postings | Both sides of every transfer |
| delta | Revision plus path-level patch operations | Minimal changes and duplicate-path rejection |
| chronicle | Bitemporal facts | Valid time versus observation time |
| statewheel | Start, terminals and guarded moves | Legal transitions and terminal-state rules |
| decision-grid | Priority, predicates, route and explanation | Deterministic rule ordering and input coverage |
| proof-net | Claims, evidence and typed links | Support, refutation and qualification |
| spectrum | Independent channels of timestamped samples | Per-channel clocks and watermarks |
| reservoir | Quotas plus signed resource movements | Held, consumed and total capacity |
| capsule | Principal, grants, denials, budgets, expiry and payload | Capability boundary and finite execution budget |
| mesh | Replicas, versions and vector clocks | Explicit deterministic merge strategy |
| lens | Source, projection, predicates and ordering | Read model independent of storage layout |
| route | Ordered hops with delivery policy and fallbacks | At-most-once, at-least-once or exactly-once intent |
| checkpoint | Content-addressed pages and parent lineage | Snapshot generation and consistency boundary |
| mosaic | Typed columns and non-overlapping chunks | Columnar, row-major or sparse packing |

The forms are not aliases for one generic header/body/result map. Their primary members differ because the data they model differs: graphs have vertices/arcs, financial records have postings, time series have channels/samples, and concurrent records have lanes and join semantics.

## Use

    import "../stdlib/record_forms.rpr" as records

    make events := records["ribbon_make"](
        "logical",
        42,
        [
            [10, "compiler", "lex", {"file": "main.rpr"}],
            [20, "compiler", "parse", {"nodes": 12}],
            [30, "compiler", "lower", {"blocks": 4}]
        ]
    )

    when records["ribbon_valid"](events) {
        emit "event ribbon accepted"
    }

    make graph := records["constellation_make"](
        [
            {"id": "lexer", "role": "producer"},
            {"id": "parser", "role": "consumer"}
        ],
        [["lexer", "parser", "produces-tokens"]],
        true
    )

    assert(records["record_form_valid"](graph), "graph contract failed")

Every constructor has a corresponding specific validator: ribbon_make / ribbon_valid, braid_make / braid_valid, constellation_make / constellation_valid, and so on. record_form_valid(value) dispatches through the kind discriminator and rejects unknown shapes.

The descriptor catalogue is available from record_form_catalog(). It returns the form name, its structural form and its main design advantage; RECORD_FORMS_COUNT is currently 18.

## Validation and safety properties

- Inputs are bounded; validators apply per-form limits to vertices, links, events, samples, rows, chunks, lanes and patch operations.
- Identifiers that must be unique are checked for duplicates.
- References in graph, ledger, proof and replica structures are checked against declared identities.
- Time-bearing records reject non-monotonic sample/event order and invalid intervals.
- Resource and snapshot records reject out-of-range quotas, overlapping chunk ranges and invalid page metadata.
- A capsule records allowed and forbidden capabilities separately and requires explicit positive step/byte budgets. It does not grant host capabilities by itself.
- A route records delivery semantics but does not silently retry or deliver messages. An owning transport must enforce that policy.
- A proof-net validates structure and references; it does not prove the truth of a claim.
- A mesh records a merge policy; it does not itself replicate or reconcile remote state.

## Runnable fixture and tests

Run examples/record_forms_showcase.rpr with the Reaper CLI. The example constructs all eighteen structures and validates them through the common dispatcher. tests/test_record_forms.py exercises all valid examples and one targeted invalid invariant for every form.

This implementation is a standard-library capability over the current Reaper runtime. It does not claim that every native AOT backend lowers every dynamic map operation into a specialized machine representation; native optimization should follow with measured workloads and backend conformance tests.
