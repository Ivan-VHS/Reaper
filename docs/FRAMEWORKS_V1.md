# Reaper framework set v1.1

The framework set contains eighteen executable reference-runtime modules in Reaper source. Each module
exports ordinary Reaper crafts and can be imported from another .rpr file. It
uses the existing module loader and reference runtime; it does not add another
parser, execution engine or hidden host capability.

## Modules and contracts

| Framework | Executable responsibility | Stable data contract |
|---|---|---|
| GalHero | validates dependency graphs, produces stable topological order, reports cycles, expands transitive dependencies | nodes are a list; each edge is [node, prerequisite] |
| Call-and-Back | registers callbacks, dispatches matching events by ascending priority, removes one-shot handlers, composes callback results | handler is [event, priority, once, callback] |
| Stacked Options | merges configuration layers, upserts keys, supplies defaults and checks required values and runtime kinds | option is [key, value]; rule is [key, kind, required, default] |
| PerenosiMOST | maps exact Russian МОСТ spellings to canonical Reaper names and reports runtime/reserved/unknown status | alias row is [source, canonical, support] |
| MOST | exposes a stable public facade over PerenosiMOST and checks executable aliases | one Reaper grammar and runtime remain authoritative |
| Blau | returns immutable key/value snapshots, increments versions, performs compare-and-set and calculates diffs | snapshot is [version, entries] |
| Shashio | validates finite-state transitions, applies event sequences and provides all-or-nothing batch behavior | transition is [from_state, event, to_state] |
| Showel Fleppery CODE | builds validated transform pipelines, renders exact placeholders and returns an audit trail | step is [name, transform, validator] |

| Vorke | validates application manifests and produces declarative startup/shutdown phases | manifest is [app_id, version, profile, entrypoint, module_ids, resource_budget] |
| Jellymeat | validates schema-first records, required fields, projections and adjacent-version migration steps | field is [name, expected_kind, required]; record is [[field, value], ...] |
| LejjyFish | validates ordered event streams, bounded append, batches, watermarks and topic fanout | event is [sequence, topic, payload] |
| Lejjy | resolves explicit service providers and checks lifetime-scope dependencies | binding is [service_id, provider_id, scope] |
| Oplos | validates transport-neutral routes and request/response correlation | route is [id, method, path, request_schema, response_schema] |
| Holmosaptimu | validates local metric catalogues and computes supplied-sample summaries | metric is [id, kind, unit]; sample is [id, timestamp, value] |
| Sentan | evaluates explicit policies with deny-by-default and deny precedence | rule is [id, effect, action, resource, required_capabilities] |
| Cellene | validates component manifests, ABI levels, imports, exports and dependencies | manifest is [id, version, abi_major, abi_minor, exports, imports, dependencies] |
| Kolir | validates connected declarative UI trees, focus order and accessibility labels | node is [id, role, parent, label, width, height, focusable] |
| SOMO | evaluates supplied scenario results, replay traces, coverage and release gates | scenario is [id, steps, expected_outcomes, step_budget] |

## Usage

The unified portfolio is also available from the CLI: --frameworks lists the 60 owned modules and adjacent integration surfaces, --framework-info NAME_OR_ID opens one record, and --framework-search QUERY filters the catalogue.

The original eight-module integration exercise is in examples/frameworks_smoke.rpr. The ten new modules have a separate conformance program at examples/frameworks_portfolio_smoke.rpr. Run them from the repository root:

    python -m reaper --frameworks
    python -m reaper --framework-info Vorke
    python -m reaper --framework-search federation
    python -m reaper examples/frameworks_smoke.rpr
    python -m reaper examples/frameworks_portfolio_smoke.rpr

The automated test suite executes the same Reaper source through the reference
interpreter:

    python -m unittest tests.test_frameworks -v

## Per-framework behavior

### GalHero

A graph edge points from a node to a prerequisite. The order operation uses a
stable Kahn-style pass: a node is emitted only when all its prerequisites have
already been emitted. Invalid endpoints, self-dependencies and duplicate node
names are rejected. If no node can progress, the remaining nodes are returned
as a cycle report. Transitive dependency expansion is breadth-first and keeps
first-seen order.

### Call-and-Back

Registration is immutable: subscribe returns a new registry and an explicit
success/error tuple. Dispatch sorts matching handlers by ascending numeric
priority. The callback receives the same payload; its return value is collected.
A one-shot handler is omitted from the returned registry after dispatch.
call_chain passes each callback's return value into the next callback.
Execution is synchronous; no promise, thread or event-loop semantics are implied.

### Stacked Options

resolve merges defaults, profile, workspace and request layers in that order.
The right-most value wins. validate applies defaults from rules, checks required
keys and compares values using the runtime kind names: nothing, boolean, number,
text, list, map and craft. The no-default sentinel is nothing; an explicit null
value therefore cannot be distinguished from an omitted default in this v1
contract.

### PerenosiMOST and MOST

The alias table mirrors the stable МОСТ v1.0 registry: 102 exact aliases, of
which 39 are accepted by the current reference grammar and 63 are lexically
reserved. KA is a separate `.ka` source profile with 108 exact Ukrainian (45 runtime, 63 reserved)
aliases. Both normalize to the same canonical Reaper semantics. Unknown words are returned
unchanged. There is no stemming, inflection guessing, transliteration,
synonym lookup or identifier translation. Reserved aliases are reported as
reserved and are not presented as executable syntax.

MOST is a facade over the same table. It does not define a second language,
grammar, AST, runtime or backend.

### Blau

A snapshot contains a monotonically increasing version and a list of unique
key/value entries. write and apply return new snapshots. compare_and_set
commits only when the supplied version matches; otherwise it returns the
original snapshot and version-conflict. diff reports additions, changes and
removals. This module is a value-level local state primitive, not a durable
database or a thread-safe shared-memory service.

### Shashio

The state machine accepts explicit state and transition tables. Duplicate
source/event pairs are ambiguous and rejected during validation. run reports
the last successful state and event history when a transition fails.
apply_atomic returns the original initial state and an empty committed history
on failure, so callers never mistake a partial sequence for a committed batch.

### Showel Fleppery CODE

add_step accepts only Reaper crafts for both transform and validator. run
executes stages in their declared order and records [step, before, after]
entries. A rejected stage restores its input; the overall result reports the
original source as the rollback value. render replaces exact {{KEY}}
placeholders in the supplied order. The module does not write files, invoke a
shell, download dependencies or execute generated source.

## Scope and maturity

These are implemented source modules with an integration smoke example and an
automated reference-runtime test. They are not yet native C17 modules and do
not establish native compiler parity. Asynchronous callbacks, persistent
storage, concurrent state mutation, source-map-aware rewriting, filesystem
patch application and privileged capabilities remain outside this v1 scope.


## Integration with ДОМ

The standalone modules are domain components, not replacement runtimes. ДОМ is the canonical runtime for application and system lifecycle, resource admission, service communication, reactive state and startup/recovery.

| Standalone module | ДОМ integration boundary |
|---|---|
| GalHero | Establish dependency-graph adapter |
| Call-and-Back | System Carriere synchronous callback adapter |
| Stacked Options | Establish configuration adapter |
| PerenosiMOST | Reaper language tooling; exact alias table only |
| MOST | Reaper language tooling; facade over the same alias table |
| Blau | JennyFlash snapshot/value adapter |
| Shashio | JLOM state-machine adapter |
| Showel Fleppery CODE | Jenny Flashing Boy in-memory development pipeline |
| Vorke | Establish manifest adapter; ДОМ owns runtime lifecycle |
| Jellymeat | Uu / Nonconcrete record and schema adapter |
| LejjyFish | System Carriere / JLOM stream-policy adapter |
| Lejjy | Establish / Nonconcrete service-binding adapter |
| Oplos | Nonconcrete / System Carriere transport-contract adapter |
| Holmosaptimu | ДОМ observability boundary over caller-supplied samples |
| Sentan | Nonconcrete policy contracts; trusted host enforces decisions |
| Cellene | Nonconcrete manifest checks; Native Framework Core owns activation |
| Kolir | Studio / platform UI adapter; host owns rendering |
| SOMO | Sretuo / Vprossee scenario-evidence adapter |

No standalone module may create a competing scheduler, message bus, resource ledger, module registry or application lifecycle. See [Framework Portfolio](FRAMEWORK_PORTFOLIO_EXPANSION.md) for all framework groups and their ownership map.

## Expanded contracts of the original eight modules

The current expansion branch adds the following Reaper operations without changing the original module identity or grammar:

| Framework | Additional public operations |
|---|---|
| GalHero | dependency layers, reverse topological order, dependents, unique-edge validation and dependency closure |
| Call-and-Back | registry validation, event filtering, unsubscribe, event removal, atomic multi-subscribe and bounded dispatch |
| Stacked Options | option-shape validation, removal, selection, unknown-key detection and value provenance by configuration layer |
| PerenosiMOST | alias lookup/classification, alias-table validation, unsupported-word partitioning and unique canonicalization |
| MOST | multi-word classification, runtime/reserved counts and full exact-alias profile validation |
| Blau | snapshot validation, delete, keys, read-all and all-or-nothing operation batches |
| Shashio | reachable-state analysis, terminal-state discovery and bounded event execution |
| Showel Fleppery CODE | pipeline validation/inspection/composition, bounded execution and validated template replacement |

The ДОМ adapter module at dom/adapters/framework_modules.rpr exposes these operations through one controlled integration surface. The implementation remains in each owning framework module; the adapter does not duplicate algorithms or introduce a second runtime.

The integration smoke program covers positive and negative calls for these expanded contracts. The repository CI result on the exact PR head remains the acceptance authority.
