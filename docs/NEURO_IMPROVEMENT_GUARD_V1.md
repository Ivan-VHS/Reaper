# Reaper Four-Lens Improvement Guard v1

**Status:** implemented proposal-policy validator. It does not generate, apply, execute or merge patches.

## Purpose

The supplied allegory describes four failure patterns: runaway meaning expansion, polarized reaction, destructive economy and loss of identity/context. Reaper translates these motifs into four engineering review lenses. The mapping is metaphorical; it makes no neuroscience or clinical claim.

| Motif | Engineering lens | Required control |
|---|---|---|
| White rider | Semantic precision | Concrete problem, expected behavior, source evidence and bounded file scope |
| Red rider | Conflict and uncertainty | Explicit hypothesis, alternatives, counter-evidence and calibrated confidence |
| Black rider | Cost and complexity | File/time/retry budgets, maintainability trade-off and reproducible benchmarks for performance claims |
| Pale rider | Provenance and continuity | Base commit, SHA-256 source digests, compatibility, stable tests, backend scope and rollback |
| Fifth seal | Meta-review | The guard discloses its limits; approval is only for independent human review |

## CLI

```sh
python -m reaper review-proposal examples/improvement-proposal.v1.json
python -m reaper review-proposal proposal.json --root .
```

Exit status is 0 when the structural gates pass and the proposal is ready for independent review, 1 when blocked or requiring reviewer attention, and 2 when the input cannot be read or parsed. With `--root`, the tool also checks the proposal's base Git HEAD and source file hashes against the local checkout.

The JSON report uses `reaper.improvement-review.v1`, reports each lens separately and sorts findings deterministically. `automatic_apply` and `automatic_merge` are always false.

## Proposal contract

The canonical schema is `schemas/improvement-proposal.v1.schema.json`; the validator is `reaper/improvement_review.py`; the illustrative fixture is `examples/improvement-proposal.v1.json`.

- Evidence records contain a repository-relative path, the SHA-256 digest of the reviewed base file and an observation.
- Scope is limited to 20 files, 120 seconds and two retries. Effects are explicit; an empty list denotes a pure change.
- Reasoning includes alternatives, disconfirming evidence and confidence. High confidence requires at least two evidence records.
- Performance claims require a workload, environment, baseline, candidate measurement and at least three samples.
- Changed and evidence files need base digests. Compatibility, negative tests, boundary tests and rollback are mandatory.
- The optional repository check is read-only, invokes only `git rev-parse HEAD`, and does not execute project code. Individual files are capped at 8 MiB and the total hash-verification budget is 32 MiB.

A structurally valid proposal is not proof that observations are true, hashes match a trusted commit, a patch is correct or a benchmark is honest. Independent review and CI remain required.

## Explicit limits

This is not a neural network, learning engine, static proof system, code generator, OS sandbox, authorization service, patch applier or merge bot. It complements rather than replaces `reaper --evolve`, compiler conformance, runtime limits, security review or human code review.
