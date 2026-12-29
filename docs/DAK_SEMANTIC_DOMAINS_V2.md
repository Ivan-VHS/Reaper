# Reaper Semantic Domains v2

Every unique term from the supplied vocabulary is reinterpreted as a programmer-facing semantic operation. This is not a glossary and does not model supernatural behavior.

- 487 stable IDs and individually exported `craft` functions.
- 35 explicit operation contracts across runtime, compiler, memory, scheduler, resources, streaming, events, IPC, security, storage, testing and observability.
- Every symbol declares a domain, operation ID, result type and Russian programmer interpretation.
- Reaper lexer and grammar remain unchanged. These are runtime symbols resolved from UTF-8 text.
- Operations produce deterministic typed plans and bounded calculations. Host-side actions require a separate DAK adapter and authority grant.

## Example

```reaper
import "stdlib/system.rpr" as system
make root := system["semantic_dispatch"]("люцифер", [])
make stream := system["semantic_dispatch"]("левиафан", [9, 10])
make budget := system["semantic_dispatch"]("маммона", [40, 100])
make transaction := system["semantic_dispatch"]("фауст", [12, 13])
emit root
emit stream
emit budget
emit transaction
```

See `language/dak_semantics.v2.json` for the full per-term interpretation.
