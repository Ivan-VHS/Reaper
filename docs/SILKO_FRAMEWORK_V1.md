# Silko Framework v1

**Project:** Reaper  
**Contract:** reaper.silko.framework.v1  
**Status:** Reaper-source reference-runtime implementation  
**Maturity:** Genesis  
**Runtime owner:** ДОМ (shared Reaper runtime)

## 1. Purpose

Silko models inherited semantic context as an explicit, bounded data structure. A program can retain selected knowledge fragments and project their relevance onto a subject while preserving the source subject unchanged.

The design is inspired by the chapter "Хёрай" in the user-supplied literary collection. The chapter first recounts idealized descriptions of a paradise, then rejects their literal interpretation and identifies the deeper wonder as an atmosphere formed by the accumulated presence of generations. Silko translates that literary move into a software distinction:

- a legendary or desired state is an **ideal**, not an operational guarantee;
- inherited context can shape interpretation without rewriting the underlying facts;
- meaning is carried through source-linked fragments rather than a hidden global state;
- an interpretation remains labelled as interpretation.

This is a contemporary software abstraction from a particular literary text. It does not describe all Japanese beliefs or historical practice.

## 2. Non-goals

Silko is not a metaphysical or psychological engine. It does not claim to reproduce human perception, consciousness, cultural identity, or the literal influence of ancestral spirits. It is not a vector database, embedding system, AI model, persistence layer, source-authentication service, or alternate Reaper runtime.

## 3. Core model

### 3.1 Memory fragment

A fragment is a positional record:

~~~text
[schema, id, source_ref, lineage, revision, weight, tags, claim, evidence_state]
~~~

| Field | Contract |
|---|---|
| schema | reaper.silko.memory-fragment.v1 |
| id | Stable non-empty identity, at most 128 characters |
| source_ref | Non-empty traceability reference, at most 512 characters |
| lineage | Named semantic inheritance chain, at most 128 characters |
| revision | Integer from 0 through 1,000,000 |
| weight | Numeric value from 0 through 100 |
| tags | 1–64 unique, non-empty text labels; at most 64 characters each |
| claim | Non-empty text, at most 2,048 characters |
| evidence_state | One of the five declared evidence states |

The fragment is immutable by convention: constructors return values and transformations create new values rather than changing the input.

### 3.2 Perception lens

~~~text
[schema, temporal_depth, spatial_scale, inheritance_sensitivity]
~~~

Each dimension is an integer from 0 through 100. The first two are explicit consumer-facing projection dimensions. In v1, inheritance_sensitivity scales the context score. Temporal and spatial dimensions are retained in the projection so a consumer can apply a domain-specific interpretation without Silko inventing unavailable physical measurements.

### 3.3 Atmosphere

~~~text
[schema, id, fragments, lens]
~~~

An atmosphere contains no more than 128 unique fragments. Each fragment must validate, and fragment IDs must be unique within the atmosphere.

An atmosphere is passed explicitly to every operation. Silko does not maintain process-global context, implicit thread-local state, or a hidden cache.

### 3.4 Context projection

~~~text
[schema, subject_id, atmosphere_id, entries, lens, "read_only", "source_order"]
~~~

Each entry contains:

~~~text
[fragment_id, score, source_ref, lineage, revision, evidence_state, claim, matched_tags]
~~~

The projection is a derived view. It does not change the subject, execute actions, or upgrade evidence status. Entries preserve the order of source fragments; Silko v1 does not claim that a numerical score is a probability or objective truth.

## 4. Resonance calculation

Silko computes set overlap using Jaccard similarity:

`J(A,B)=|A∩B|/|A∪B|`

The returned score is:

`S=J(A,B) × W × I/100`

where:

- A is the subject tag set;
- B is the fragment tag set;
- W is the fragment weight in the range 0–100;
- I is the atmosphere's inheritance sensitivity in the range 0–100.

This is deterministic tag matching, not embedding similarity, semantic understanding, or probabilistic inference. A zero score means there is no positive tag overlap or inherited influence.

## 5. Evidence boundary

Evidence states have intentionally different meanings:

| State | Meaning | Fact policy |
|---|---|---|
| verified | Caller declares that an external verification process accepted the claim | Candidate for fact use; Silko does not verify it |
| attested | A source or witness supports the statement | Review; not independently verified |
| interpretive | A synthesis, reading, or explanation | Preserve as interpretation |
| ideal | A legend, hypothetical, target, or aspirational condition | Deny as operational fact |
| unknown | Evidence is absent or unresolved | Unresolved |

The state is a caller-provided label. It is not a cryptographic signature, trust score, or source validation result. A hostile or careless caller can mislabel a fragment; the host application remains responsible for evidence collection and verification.

## 6. Hōrai seed profile

The built-in example contains four paraphrased fragments:

1. Idealized paradise descriptions are classified as ideal.
2. The chapter's rejection of literal deathlessness and seasonlessness is classified as attested to the text.
3. The inherited atmosphere that changes perception is classified as interpretive.
4. Selfless conduct, beauty, affection, and continuity across generations are classified as interpretive.

The classification is about the literary chapter's claims and the framework's interpretive model. It does not make claims about the empirical world or Japanese cultural consensus.

## 7. Public API

| API | Contract |
|---|---|
| silko_fragment_create | Constructs a memory-fragment record |
| silko_fragment_valid | Validates a fragment's shape, bounds, tags, and evidence label |
| silko_lens_create / silko_lens_valid | Constructs and validates a projection lens |
| silko_atmosphere_create / silko_atmosphere_valid | Builds and validates a bounded atmosphere |
| silko_fragment_find | Finds a fragment by stable ID |
| silko_affinity | Returns common tags between two unique tag sets |
| silko_resonance_score | Computes weighted Jaccard resonance |
| silko_contextualize | Produces a bounded, read-only projection |
| silko_evidence_summary | Counts fragments by evidence state |
| silko_fact_policy | Applies the declared fact/interpretation policy |
| silko_horai_seed / silko_horai_atmosphere | Returns the Hōrai-derived example data |

Errors return an explicit ["ERR", code] result. Successful constructors and projections return ["OK", value].

## 8. Safety and resource limits

- At most 128 fragments per atmosphere.
- At most 64 tags in a fragment or query.
- At most 32 output entries per projection.
- Unique fragment IDs and unique tags are mandatory.
- Every projection is read-only and source-order deterministic.
- No filesystem, network, process, clock, device, or privileged effects.
- No automatic execution of claims, plans, or suggested actions.
- No implicit context injection; consumers must call silko_contextualize.

## 9. Reaper architecture

Silko is an ordinary Reaper-source module. It uses the existing parser, runtime, values, lists, function calls, and module import/export facilities. It does not create a second scheduler, resource manager, language frontend, or lifecycle owner. The shared ДОМ runtime remains the runtime owner.

The current native C17 compiler does not advertise complete support for the list-and-loop module surface used by Silko. Native parity is therefore not claimed. A future native backend may adopt Silko only after it consumes the same verified representation and passes equivalent conformance fixtures.

## 10. Definition of done for v1

- [x] Hōrai-derived principles expressed as explicit software contracts.
- [x] Bounded fragment, lens, atmosphere, and projection models.
- [x] Deterministic tag-resonance calculation.
- [x] Clear ideal/attested/interpretive/verified/unknown boundary.
- [x] Reaper module and framework-family discovery integration.
- [x] Positive and negative source-level conformance cases.
- [ ] Native C17 parity.
- [ ] Persistence, source authentication, or embedding search (explicitly outside v1).
