# Four-project repository federation matrix

| Project | Owns | Reusable interface |
|---|---|---|
| Reaper | language, CLI, orchestration | bounded JSON workflows |
| Pytyliki | C11 processor, memory and metric core | C ABI v1 |
| OPlague | read-only device/driver diagnostics | versioned snapshots |
| VentuSample | offline audio/DSP product, graph/render behavior, presets and audio state | versioned `RPR-FED-005 / ventusample.audio` backend contract; Reaper owns orchestration only |

| Pair | Contract | Status |
|---|---|---|
| Reaper ↔ OPlague | device snapshots, reviewed operation plans, policy decisions and transaction results | implemented contract; Windows effects delegated to OPlague |
| Reaper ↔ Pytyliki | explicit-path C ABI metrics | optional implemented |
| OPlague ↔ Pytyliki | explicit-path metric cross-check | optional implemented |
| VentuSample ↔ Reaper | offline audio backend contract; VentuSample produces the domain service, Reaper consumes it under typed capability admission | specified; narrow existing-tested path; not full runtime parity |

| VentuSample ↔ Pytyliki | direct adapter | planned |
| VentuSample ↔ OPlague | no useful coupling | not applicable |

Four independent apps; no shared monolithic runtime.
