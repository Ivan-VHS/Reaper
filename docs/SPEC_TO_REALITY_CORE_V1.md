# Spec-to-Reality Core v1

**Status:** implemented Reaper-source contract validator; host inventory integration remains a separate step.  
**Source:** reaper/stdlib/spec_to_reality_core.rpr  
**Conformance:** tests/spec_to_reality_v1.rpr  
**Schema:** reaper.spec-to-reality.v1

## Purpose

Spec-to-Reality is a small validation layer for traceable documentation contracts. It reuses Reaper Repository Fabric for component identity, safe relative paths, dependency validation and cycle detection. It does not add a parser, filesystem crawler, build system, code generator or second project registry.

The v1 API accepts explicit specification records and a host-supplied Repository Fabric component registry. It returns a deterministic analysis report. The host is responsible for collecting current paths, sizes, component kinds and CI evidence.

## Documentation classes

| Class | Expected treatment |
|---|---|
| readme, guide, reference, tutorial, decision | Informational documentation. These documents do not need artificial code or test twins. |
| behavior, invariant, interface, configuration, workflow | Normative or behavioral contracts. Their implementation and test references become mandatory as the status advances. |

A long document that mixes usage guidance and normative requirements should split the normative contract into a focused specification and link to it. Do not relabel an ordinary README as executable just to satisfy an inventory rule.

## Realization statuses

| Status | Required evidence in v1 |
|---|---|
| informational | Informational class, with no implementation/test references or CI evidence. |
| specified | Normative class, with no implementation reference yet. Test references may describe pending conformance work. |
| partial | At least one active implementation component and one active test component. |
| implemented | Active implementation and test references. This is a mapping claim, not proof that the full specification is satisfied. |
| verified | The implemented references plus an explicit successful GitHub Actions evidence record. |

Verified evidence is host-supplied metadata. The core checks its shape and consistency, but does not contact GitHub or authenticate the run ID, commit or workflow. A CI adapter must fetch the run and bind its actual conclusion and tested commit before presenting the status as verified.

## Record contract

A specification record is an exact seven-field Reaper map:

~~~reaper
{
    "id": "contract.runtime-resource-limits",
    "doc_component_id": "docs.runtime-resource-limits",
    "class": "invariant",
    "status": "implemented",
    "implementation_ids": ["runtime.resource-ledger"],
    "test_ids": ["tests.resource-ledger"],
    "evidence": {}
}
~~~

The referenced doc_component_id must identify one active Repository Fabric component of kind docs, whose normalized path ends in .md or .mdx. A document may have only one canonical record in v1. Split multiple independent normative contracts into separate focused documents rather than creating competing records for the same page.

Implementation IDs must resolve to active source, runtime, config or driver-contract components. Test IDs must resolve to active test components. Repository Fabric validates component uniqueness, path safety, declared dependencies and dependency cycles before Spec-to-Reality validates these references.

A verified record uses an evidence map with exactly these fields:

~~~reaper
{
    "source": "github-actions",
    "workflow_path": ".github/workflows/ci.yml",
    "run_id": 123456,
    "commit_sha": "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
    "conclusion": "success"
}
~~~

The SHA accepts a 40- or 64-character hexadecimal Git commit ID. A positive integer run ID and a successful conclusion are required. These checks validate metadata shape only; they are not an online attestation.

## API and limits

Import stdlib/spec_to_reality_core.rpr and call validate_specs(specifications, components). The success return shape is ["ok", report]. Errors use the canonical Reaper error envelope: ["err", error_envelope], with schema reaper.error.v1 and stable RPR-REALITY codes.

The report uses schema reaper.spec-to-reality-report.v1 and exposes separate counts for informational, specified, partial, implemented and verified records, along with implementation/test reference totals. It explicitly reports execution as analysis_only and CI evidence authentication as not_performed.

Hard limits are 4,096 specification records and 128 references per implementation/test list. The underlying Repository Fabric limits remain in force.

## Verification

From a Reaper checkout:

~~~sh
python -m reaper --check reaper/stdlib/spec_to_reality_core.rpr
python -m reaper --check tests/spec_to_reality_v1.rpr
python -m reaper tests/spec_to_reality_v1.rpr
python -m reaper --engine vm tests/spec_to_reality_v1.rpr
~~~

Expected output:

~~~text
REAPER_SPEC_TO_REALITY_V1:PASS
~~~

The focused GitHub Actions workflow builds a wheel, verifies that the new standard-library module is packaged, and runs the fixture through the reference runtime and VM.

## Deliberate boundaries

- Markdown remains valid for human-readable documentation and non-executable interchange.
- Existing Markdown inventory/link/anchor validation remains the source of truth for repository navigation integrity.
- Repository Fabric remains the source of truth for component records and dependency integrity.
- Loom remains the read-only workspace inventory and module-graph tool.
- No document is deleted, rewritten or auto-generated by this module.
- No CI result is inferred from a green workflow definition or from fixture data.
- Native C17 parity is not claimed by a reference-runtime/VM conformance fixture.
- Cross-repository adapters must preserve each repository's ownership and interface boundaries. Kaskad research content is not converted into Reaper runtime logic; Pytyliki remains the native ABI provider; documentation-only repositories remain documentation-first.
