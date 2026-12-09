# Documentation Compression and Integrity Standard

**Purpose:** increase useful information per line without removing behavior, constraints, evidence or recovery paths. This is an editorial standard; it does not change runtime behavior or override source code, schemas, ABI contracts or tests.

## 1. Source of truth

Resolve conflicts in this order, according to the subject:

1. Executable behavior: implementation, build configuration and tests.
2. Public data/interface contracts: versioned schemas, headers, ABI and protocol specifications.
3. Maintained technical documentation: explains supported use and verified limits.
4. Roadmaps and proposals: describe future intent, never proof of delivery.

When evidence disagrees, correct the documentation or the owning implementation contract in the same change. Do not make a planned feature appear implemented by polishing its description.

## 2. Information that must survive editing

Preserve every applicable item:

| Area | Required information |
|---|---|
| Identity | Exact command, flag, symbol, field, schema, path, error code and version |
| Inputs/outputs | Types, formats, encoding, units, defaults, ranges and null/empty behavior |
| Preconditions | Platform, toolchain, dependency version, permissions, feature flags and required state |
| Behavior | Ordering, side effects, persistence, concurrency, ownership and lifetime |
| Limits | Capacity, size, timeout, retry, precision, resource and rate bounds |
| Failure handling | Error behavior, diagnostics, recovery, rollback and data-loss risks |
| Trust | Security, privacy, licensing, provenance and hardware/device-access boundaries |
| Evidence | Test/build/CI command, environment, revision, artifact and scope of the claim |
| Navigation | Canonical owner document, relevant examples, schemas, tests and migration links |

A detail may move to a focused reference, but it must remain discoverable through a working contextual link.

## 3. Safe compression

- Remove repeated explanations, duplicate headings, stale link lists, filler and claims that add no operational meaning.
- Replace comparable prose with tables or compact lists; state shared preconditions once.
- Keep one complete base example; describe only the meaningful variations separately.
- Put the quick path in the README and rare/advanced cases in the owning reference.
- Keep one normative definition per topic. Summaries link to it instead of copying it.
- Preserve why a non-obvious restriction exists when it affects safe use.
- Prefer direct wording, descriptive headings and precise link labels.

Do not compress by deleting edge cases, warnings, exceptions, units, recovery steps, evidence qualifiers or distinctions between implemented and proposed behavior. Do not combine distinct APIs or states merely because their descriptions look similar.

## 4. Document roles

| Document | Responsibility |
|---|---|
| Root README / locale README | Purpose, maturity, requirements, safe quick start and links to authoritative detail |
| `docs/README.md` | Navigable catalog grouped by topic; no duplicated specification text |
| Focused `docs/*.md` | One primary topic, its contracts, constraints, examples and evidence |
| `AGENTS.md` | Repository-wide contributor instructions; concise rules with links to detailed policy |
| `CONTRIBUTING.md` | Contribution workflow, local verification and review expectations |
| `CHANGELOG.md` | Released or explicitly versioned changes, not a second roadmap |
| `SECURITY.md` | Supported disclosure path, trust boundaries and security policy |
| Schemas, manifests and machine-readable contracts | Exact machine-facing structure; do not rewrite them as prose summaries |

## 5. Evidence and maturity language

Use the repository's established vocabulary consistently. Unless a project defines a stricter vocabulary, distinguish:

- **Specified:** a contract or design exists; runtime behavior is not implied.
- **Planned:** accepted future work is not implemented.
- **Partial:** an explicitly bounded subset works; omissions are named.
- **Implemented:** source provides the described behavior in an available workflow.
- **Simulated / advisory:** a model, fixture or recommendation, not a physical action or certification.
- **Verified:** a named acceptance check passed for a stated revision and environment.

A file, catalog entry, schema, screenshot, passing test or roadmap item alone does not prove broader system completeness. Qualify platform-specific and optional behavior.

## 6. Safe editing workflow

1. Inventory the page's facts, commands, constraints, examples, warnings, failure paths and outgoing links.
2. Identify the owning source, schema, test or contract for each factual claim.
3. Remove exact and semantic duplicates; retain one canonical definition.
4. Reformat dense comparisons into tables/lists and move deep detail only to a linked owner page.
5. Check every preserved name, value, unit, default, code block, path and compatibility statement against its owner.
6. Verify relative links, headings, examples and commands; check every supported locale for semantic parity.
7. Review the complete diff for accidental deletions, changed meaning, broken anchors and stale claims.

## 7. Acceptance checklist

- [ ] No unique behavior, scenario, parameter, boundary or exception was lost.
- [ ] Commands, identifiers, paths, versions, units, defaults and error codes match their owners.
- [ ] Preconditions, ordering, side effects, risks, permissions and rollback remain explicit.
- [ ] Implemented, partial, specified, planned and simulated work remain distinguishable.
- [ ] Examples are executable or clearly labeled as illustrative; expected results and prerequisites are stated.
- [ ] All changed internal links and anchors resolve; no important page is orphaned.
- [ ] Locale versions preserve the same technical facts and safety limits.
- [ ] Build, test, CI and benchmark claims point to actual evidence.
- [ ] The diff is smaller or easier to scan without losing any item from the initial information inventory.

**No word-count target overrides correctness.** When uncertain whether a detail is redundant, retain it or move it to a clearly linked canonical reference.
