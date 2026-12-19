# Hollow System v1 — complete domain subsystem for Reaper

**Status:** executable reference implementation and catalogued vocabulary  
**Source:** `examples/concepts/hollow/`  
**System contract:** `reaper.hollow.system.v1`

## 1. Design decision

Hollow is implemented as a Reaper domain system, not as a second language. It uses the current executable Reaper grammar, ordinary `craft` procedures, positional list records and explicit `yield` results. The notation from the seed fragment is interpreted as follows:

| Original form | Hollow meaning | Executable mapping |
|---|---|---|
| `Failure (error;)` | Produce a stable failure envelope | `hollow_failure(code, message, subsystem)` |
| `Concept > Hollow(0, dust, zero)` | Construct a concept with seed/material/initial state | `hollow_concept_create("origin", "dust", "zero", 0)` |
| `Go to#scene_01` | Resolve and enter a registered scene | `hollow_scene_create("scene_01", concept)` |
| `Calling(Calculate) +++ g(5)` | Invoke calculation over the growth transform | `hollow_calculate(0, hollow_g(5)[4], "add")` |

The visible `+++` is a notation marker in the concept sketch, **not a new Reaper operator**. The actual program uses normal function calls. This preserves the language canon and keeps the example executable by the reference parser/runtime.

## 2. Subsystem map

The system contains 16 named subsystems with reference APIs. LexiconAtlas resolves exact catalogued terms at runtime; the vocabulary and subsystem registries remain data, not parser keywords.

| Subsystem | Responsibility | Core API |
|---|---|---|
| `HollowKernel` | Owns system identity, envelopes, startup and version contract. | `hollow_success, hollow_failure, hollow_runtime_start` |
| `LexiconAtlas` | Stores 128 exact terminology aliases without changing Reaper lexical rules. | `language/hollow_vocabulary.v1.json` |
| `ConceptForge` | Creates and validates concept records and seed values. | `hollow_concept_create, hollow_concept_valid` |
| `MatterRegistry` | Resolves material profiles, density and stability properties. | `hollow_known_materials, hollow_material_profile` |
| `ZeroState` | Defines legal initial states and state-transition invariants. | `hollow_known_states, hollow_state_advance` |
| `SceneGraph` | Registers scene identities and creates scene records. | `hollow_scene_catalog, hollow_scene_create` |
| `GateRouter` | Validates scene-phase transitions and routing gates. | `hollow_scene_transition_rules, hollow_scene_transition` |
| `CalcCore` | Performs deterministic numeric operations with explicit failures. | `hollow_calculate` |
| `GrowthEngine` | Defines the g(value) transform and bounded incremental growth. | `hollow_g, hollow_growth_step` |
| `StateLedger` | Maintains positional snapshots and monotonic revision updates. | `hollow_state_advance` |
| `EventSpool` | Creates typed event envelopes and appends them to bounded queues. | `hollow_event_create, hollow_event_append` |
| `ErrorMesh` | Normalizes failures into stable error envelopes and codes. | `hollow_failure, hollow_verify_envelope` |
| `RecoveryDirector` | Maps known failures to deterministic recovery plans. | `hollow_recovery_plan` |
| `ObserverLens` | Creates bounded traces and status observations. | `hollow_trace_create, hollow_trace_append` |
| `ResourceGovernor` | Publishes scene, event, trace and execution budgets. | `hollow_resource_budget, hollow_budget_allows` |
| `VerifierBench` | Checks envelope shape, payload contracts and subsystem invariants. | `hollow_verify_envelope, hollow_concept_valid` |

The core lifecycle is:

`concept → material validation → zero-state validation → scene creation → gate transition → calculation/growth → event append → trace append → report verification`

Failure paths use the same envelope shape and can be handed to `hollow_recovery_plan`. No failure path silently substitutes a valid result.

## 3. Stable record contracts

| Record | Positional shape |
|---|---|
| Success | `[true, "ok", code, message, payload]` |
| Failure | `[false, "error", code, message, subsystem]` |
| Concept payload | `[concept_id, material_id, initial_state, seed]` |
| Scene payload | `[scene_id, phase, concept_id, revision]` |
| State snapshot | `[state, revision, payload]` |
| Event payload | `[event_id, scene_id, event_kind, payload]` |
| Trace payload | `[sequence, subsystem, status, detail]` |

All records are fixed-position lists. The current Reaper grammar does not support object/map literals or property access in ordinary source, so the implementation does not pretend otherwise.

## 4. The 128 exact synonyms

The vocabulary file `language/hollow_vocabulary.v1.json` defines 16 semantic terms with eight synonyms each (128 total). English and Russian forms are stored with explicit term IDs and subsystem ownership. `hollow_resolve_term(text)` performs exact, case-sensitive lookup for both the primary term labels and the 128 synonyms.

These are **domain vocabulary aliases**, not parser aliases. They can be resolved explicitly through `hollow_resolve_term`, but they do not become keywords, alter tokenization or silently rewrite source. Reaper continues to use its exact registered syntax aliases only.

### Failure — `hollow.error_mesh`
`failure`, `error`, `fault`, `exception`, `ошибка`, `сбой`, `отказ`, `неисправность`

### Concept — `hollow.concept_forge`
`concept`, `idea`, `model`, `construct`, `концепция`, `идея`, `модель`, `построение`

### Hollow — `hollow.kernel`
`hollow`, `void`, `cavity`, `husk`, `пустота`, `полость`, `впадина`, `оболочка`

### dust — `hollow.matter_registry`
`dust`, `ash`, `powder`, `residue`, `пыль`, `пепел`, `порошок`, `осадок`

### zero — `hollow.zero_state`
`zero`, `null`, `origin`, `baseline`, `ноль`, `исток`, `исходное`, `начало`

### scene — `hollow.scene_graph`
`scene`, `stage`, `chamber`, `environment`, `сцена`, `этап`, `пространство`, `окружение`

### Go to — `hollow.gate_router`
`enter`, `navigate`, `route`, `dispatch`, `войти`, `перейти`, `направить`, `маршрут`

### Calling — `hollow.event_spool`
`call`, `invoke`, `request`, `execute`, `вызов`, `запуск`, `обращение`, `исполнение`

### Calculate — `hollow.calc_core`
`calculate`, `compute`, `evaluate`, `derive`, `вычислить`, `рассчитать`, `оценить`, `получить`

### g — `hollow.growth_engine`
`growth`, `gain`, `scale`, `amplify`, `рост`, `прирост`, `масштаб`, `усиление`

### event — `hollow.event_spool`
`event`, `occurrence`, `notification`, `message`, `событие`, `случай`, `уведомление`, `сообщение`

### state — `hollow.state_ledger`
`state`, `phase`, `status`, `mode`, `состояние`, `фаза`, `статус`, `режим`

### transition — `hollow.gate_router`
`transition`, `shift`, `handoff`, `passage`, `переход`, `смена`, `передача`, `перевод`

### observe — `hollow.observer_lens`
`observe`, `inspect`, `trace`, `monitor`, `наблюдать`, `проверить`, `отследить`, `контролировать`

### recover — `hollow.recovery_director`
`recover`, `restore`, `retry`, `resume`, `восстановить`, `вернуть`, `повторить`, `продолжить`

### emit — `hollow.event_spool`
`emit`, `output`, `send`, `publish`, `вывести`, `отправить`, `показать`, `опубликовать`

## 5. The 96 executable pseudocode patterns

`examples/concepts/hollow/variants.rpr` contains 96 distinct `craft` procedures. They are split into twelve families, with eight concrete patterns in each family.

| Family | Count | Covered patterns |
|---|---:|---|
| ErrorMesh | 8 | Failure envelopes, guards, stable diagnostics, retry and abort classification. |
| ConceptForge | 8 | Concept constructors, seeds, lineage, descriptors and validation. |
| MatterRegistry | 8 | Dust/ash/glass/stone/void profiles, stability and decay. |
| ZeroState | 8 | Zero initialization, latent/active/sealed snapshots and baseline restoration. |
| SceneGraph | 8 | Scene identities, branches, stacks, checkpoints, ancestry and closure. |
| GateRouter | 8 | Direct, conditional, fallback, permit, denial, rollback and completion routes. |
| CalcCore | 8 | Addition, subtraction, multiplication, division, floor, remainder and compound evaluation. |
| GrowthEngine | 8 | g transform, incremental, doubling, capped, staged and checkpointed growth. |
| StateLedger | 8 | Revision, snapshot, compare, history, rollback and digest patterns. |
| EventSpool | 8 | Scene, state, calculation, failure and recovery event envelopes and sequencing. |
| RecoveryDirector | 8 | Retry, fallback, rollback, resume, review, repair, reconcile and receipt patterns. |
| ObserverLens | 8 | Trace severities, metrics, counters, durations, health and audit records. |

The patterns use the established Reaper style: explicit `craft`, guarded `when`, deterministic positional records and `yield`. They are runnable source examples, not decorative pseudo-grammar. The suite calls all 96 procedures with a bounded probe value and reports its count.

### Canonical idiom

```reaper
make concept := hollow_concept_create("origin", "dust", "zero", 0)
make scene := hollow_scene_create("scene_01", concept)
make ready := hollow_scene_transition(scene[4], "ready")
make active := hollow_scene_transition(ready[4], "running")
make growth := hollow_g(5)
make result := hollow_calculate(0, growth[4], "add")
emit result[4]
```

Result: `25`.

## 6. Resource and safety rules

- Scenes: maximum 64 in the published budget.
- Events: maximum 128 in the event spool.
- Traces: maximum 256 in the observer log.
- Execution: 100,000 steps as the Hollow-level planning ceiling; the Reaper interpreter's own configured limit remains authoritative.
- Arithmetic is deterministic for the same numeric inputs and selected operation.
- Division by zero, unknown operations, invalid material/state, denied transitions and queue exhaustion return explicit failures.
- Event and trace queues are caller-owned values; no hidden global mutable queue is created.
- No filesystem, network, clock, process, FFI or hardware capability is acquired by Hollow.

## 7. Run and test

From the repository root:

```sh
python -m reaper examples/concepts/hollow/system.rpr
python -m reaper examples/concepts/hollow/variants.rpr
python -m unittest tests.test_hollow_system -v
```

Expected system output:

```text
Hollow = active
Scene = scene_01 / running
Calculate +++ g(5) = 25
Events = 1
Traces = 1
```

Expected pattern-suite output:

```text
Hollow variant patterns = 96
```

## 8. Maturity boundary

The Reaper source runtime, scene transitions, numeric transform, event append, recovery plan and trace append are reference implementations. The JSON subsystem/vocabulary files are registries. Native C17 lowering, persistent event storage, parallel scene execution, distributed events, async scheduling and IDE-specific Hollow completion are not claimed by this change. Each requires a backend/host contract and independent conformance evidence.
