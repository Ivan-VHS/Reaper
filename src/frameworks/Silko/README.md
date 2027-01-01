# Silko

**Silko is Reaper's explicit inherited-context framework.**

It adapts the literary idea of Hōrai's "atmosphere" into a deterministic semantic layer: a bounded collection of traceable memory fragments can influence how a consumer interprets a subject without silently changing the subject, executing actions, or claiming that an ideal is a fact.

## Hōrai → Silko

The supplied chapter does not ultimately place its wonder in literal immortality or a paradise without winter. It relocates the wonder into an atmosphere shaped by generations: an inherited way of seeing, feeling, and experiencing time and space. Silko turns that idea into five engineering rules:

1. **Atmosphere is explicit data.** Context exists only in a declared Silko atmosphere; there is no ambient global state.
2. **Inheritance is traceable.** Every fragment carries an identity, source reference, lineage, revision, tags, and evidence label.
3. **A vision is not a fact.** Ideal, interpretive, attested, verified, and unknown claims remain distinct.
4. **Perception is a projection.** Contextualization returns a read-only view and never mutates the source subject.
5. **The boundary is real.** Limits, validation, deterministic ordering, and explicit host responsibilities are part of the contract.

This is a contemporary software abstraction inspired by one literary portrayal. It is not a claim about Japanese history, religion, or a universal cultural doctrine.

## Reaper integration

- Source module: **src/atmosphere.rpr**
- Framework family entry: **../family.rpr**
- Standard-library discovery: **../../stdlib/frameworks.rpr**
- Conformance: **../../tests/silko_conformance.rpr**
- Specification: **../../docs/SILKO_FRAMEWORK_V1.md**

~~~rpr
import "../frameworks/Silko/src/atmosphere.rpr" as silko

make source_fragments := silko["silko_horai_seed"]()
make lens := silko["silko_lens_create"](80, 70, 100)
make atmosphere := silko["silko_atmosphere_create"](
    "project:heritage",
    source_fragments,
    lens
)

when atmosphere[0] == "OK" {
    make projection := silko["silko_contextualize"](
        atmosphere[1],
        "subject:design",
        ["atmosphere", "perception", "generation", "ideal"],
        16
    )
    emit projection
}
~~~

## Public API

| Function | Responsibility |
|---|---|
| silko_fragment_create / silko_fragment_valid | Create and validate a traceable memory fragment |
| silko_lens_create / silko_lens_valid | Define temporal, spatial, and inheritance-sensitivity dimensions |
| silko_atmosphere_create / silko_atmosphere_valid | Build and validate a bounded context aggregate |
| silko_affinity / silko_resonance_score | Compute deterministic tag overlap and weighted Jaccard resonance |
| silko_contextualize | Produce a bounded, read-only context projection |
| silko_evidence_summary / silko_fact_policy | Preserve evidence classes and enforce fact/interpretation boundaries |
| silko_horai_seed / silko_horai_atmosphere | Provide the traceable Hōrai-derived example profile |

## Evidence states

- **verified**: caller declares that an external verification process has accepted the claim; Silko does not perform that verification.
- **attested**: a source or witness supports the statement, but independent verification is not asserted.
- **interpretive**: an interpretation or synthesis that must remain labelled as such.
- **ideal**: a desired, legendary, hypothetical, or aspirational state; never treated as an operational fact.
- **unknown**: evidence is absent or unresolved.

## Limits and maturity

Silko v1 is a Reaper-source reference-runtime module. It allows at most 128 fragments per atmosphere, 64 tags per fragment or query, and 32 entries per projection. Results preserve source order; score values are hints, not probabilistic truth.

Silko does not provide persistence, cryptographic provenance, source authentication, embeddings, a global memory service, machine learning, a clock, filesystem/network access, or host/device authority. Those require explicit adapters owned by the host application. Native C17 parity is not claimed until the Reaper native backend supports the module's list and loop surface.
