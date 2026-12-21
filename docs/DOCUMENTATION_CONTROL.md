# Documentation control

**Reviewed against `main`: 2026-12-09** · **Scope:** root README locales, language reference, documentation library, schemas, toolchain, ABI and federation material.

The [shared documentation standard](UNIFIED_DOCUMENTATION_STANDARD.md) provides the cross-repository vocabulary and publication baseline. This page defines how that standard is applied to Reaper. The owning source files, tests, schemas and build manifests remain authoritative for implementation behavior.

## 1. Authority and evidence

Use the following order when resolving a documentation discrepancy:

1. **Implementation and configuration:** source modules, command entry points, CMake/Make files, package manifests and checked-in runtime configuration define what the repository actually does.
2. **Contracts:** the Semantic Core, grammar profile, versioned schemas, public headers and accepted ADRs define normative language and interface behavior.
3. **Tests and CI:** identify the cases, targets, platforms and revisions that were exercised. A passing test proves only its covered case; a CI workflow definition is not proof that its latest run passed.
4. **Documentation:** explains the sources above and provides task-oriented navigation. It must not silently override them.

Never promote an inventory count, parser acceptance, registry entry, generated catalog or successful build into a broader implementation claim.

## 2. Repository-specific publication gates

| Gate | Acceptance |
|---|---|
| Language identity | Name Reaper, `.rpr` files, `::` composition and supported syntax consistently. |
| Runtime truth | Separate the Python compatibility/reference path, selectable IR/VM path, partial C17 implementation and self-hosting subset. |
| Toolchain | State exact Python/CMake/compiler/Node prerequisites and tested command forms. |
| Platform | Distinguish cross-platform CLI/runtime from Windows-only Studio. |
| Effects | Document filesystem, process, network, clock, shell and native FFI boundaries. |
| Resource safety | State quotas and limits; never describe them as an isolation sandbox. |
| Native hardware | MMIO adapter contracts are not physical memory mapping or device control. |
| Interop | Version JSON/schema/ABI interfaces and require explicit trusted native-library paths. |
| Maturity | Distinguish specified, planned, partial, implemented and verified behavior. |
| Release | Keep Python package and CMake project versions separate; make no unified version claim without evidence. |
| Navigation | Keep the docs index, topic hubs and information architecture aligned; verify relative links and anchors. |
| Localization | Keep EN/RU/UK/ZH-CN technical facts, examples and section intent aligned when shared content changes. |

## 3. Task-oriented document structure

A document should help a reader complete a task or make a decision without reconstructing context from scattered files. For operational and implementation guidance, include the applicable items:

1. **Purpose and audience:** what the document helps the reader do and who should use it.
2. **Scope and prerequisites:** supported version, platform, role, permissions, dependencies and required inputs.
3. **Source of truth:** owning code, schema, config, test suite, ADR or external standard.
4. **Procedure:** ordered actions, exact commands and representative inputs.
5. **Expected result:** observable output or state that indicates success.
6. **Verification and troubleshooting:** checks, common failure modes, likely causes and recovery actions.
7. **Risk and rollback:** data-loss, availability, security or compatibility warnings before risky operations; a rollback path where one exists.
8. **Related material:** links to deeper contracts, examples and the next task.

For short reference pages, do not add empty sections just to satisfy a template. Keep the information proportional to the task.

## 4. Same-change synchronization and drift handling

Documentation is part of implementation, not a post-release cleanup task. Update it in the same pull request whenever a change affects:

- grammar, syntax, semantics, diagnostics, compiler stages or backend support;
- public APIs, schemas, ABI, serialized formats, compatibility or migration behavior;
- CLI commands, flags, defaults, environment variables, configuration or build requirements;
- examples, installation, packaging, platform support, release or operational procedures.

Change the owning source first. Then update the affected examples, contracts, reference pages, README locale(s), topic hub and CI consumer in that same change.

When a document disagrees with the repository:

- verify the disputed fact against the current source and relevant tests;
- correct the instruction and its dependent references, or mark the exact section as outdated and link to the authoritative replacement;
- do not leave a known false command, path, option or compatibility claim unmarked;
- record unresolved uncertainty and the evidence needed to close it.

Add review date and an accountable maintainer to high-risk operational documents when a stale instruction could cause data loss, downtime or unsafe access. Do not invent an owner or claim that every page has been recently reviewed.

## 5. Required README review

1. Exact repository identity, concise positioning and compact metadata table.
2. Diagram or actual UI capture with truthful context.
3. Purpose, architecture, data flow, trade-offs and supported workflow.
4. Table of contents for long or multi-subsystem content.
5. Version and release history based on Git tags, manifests or published artifacts; do not merge package versions into one product version.
6. Stable/nightly/experimental/deprecated/EOL labels only when backed by repository evidence.
7. Explicit API/ABI/schema compatibility and migration notes.
8. Implemented, partial, specified and planned functionality shown separately.
9. Known limitations, unsupported environments and host/toolchain requirements.
10. Security boundaries for untrusted source, native libraries, MMIO and explicit effects.
11. Performance measurements with reproducible workload and environment; otherwise state that no universal metric is claimed.
12. Separate navigation to API, architecture, examples, RFC/design docs and external standards.
13. Working internal links, dated external references and exact standard versions where applicable.
14. Contribution, issue, vulnerability disclosure and license references.
15. Third-party attribution and upstream license preservation.
16. Same-change documentation updates when syntax, flags, configuration, contracts or build commands change.
17. Clean-environment verification of onboarding commands.
18. Section-order and terminology parity across all supported README languages.

Update all four README editions when the shared product overview, setup path or public contract changes. For a language-specific or subsystem-specific change, update only the editions and pages that actually expose that information, while preserving cross-locale technical parity.

## 6. Evidence and terminology

- **Specified:** a contract exists; runtime behavior is not claimed.
- **Planned:** accepted future work that is not implemented.
- **Partial:** a tested subset exists and missing behavior is stated.
- **Implemented:** source behavior is connected to an executable workflow.
- **Verified:** stated acceptance criteria passed on a named platform and revision with recorded evidence.

A registry count is inventory, not completion. A passing reference-runtime test does not prove native C17 parity. A checked MMIO descriptor does not prove physical mapping. An execution quota does not isolate arbitrary code. A successful build proves only the targets and cases that build exercised.

## 7. Existing automated checks

Reuse the repository's current checks instead of adding overlapping Markdown validators:

| Check | What it establishes |
|---|---|
| `python tools/validate_markdown_inventory.py` | Tracked Markdown/MDX is readable and non-empty; local paths, directory indexes and Markdown anchors resolve. |
| `python .github/scripts/check_readme_links.py` | Required README editions exist and their local links stay within the repository and resolve. |
| `python .github/scripts/check_readme_parity.py` | The localized README editions retain required structural, example and table parity. |
| `python tools/check_prose_quality.py` | Conservative editorial diagnostics; this is a review aid, not a grammar or factual-accuracy proof. |

These checks are wired into repository CI. They do not verify external-link availability, prove that every prose statement is true, or execute every code block. Commands and examples must still be checked against their owning implementation and run where practical.

## 8. Maintainer checklist

- [ ] Identify the authoritative code, config, schema, tests and build files before editing prose.
- [ ] Verify all changed commands, paths, flags, defaults and code examples.
- [ ] State prerequisites, scope, limits, risks and observable success conditions.
- [ ] Separate facts, recommendations, warnings, workarounds and planned work.
- [ ] Update affected README locales, indexes and topic hubs without forcing unrelated translations.
- [ ] Run the relevant documentation checks and the feature-specific tests.
- [ ] Record breaking changes, compatibility effects, migration steps and rollback behavior.
- [ ] Preserve license, author and third-party notices.
- [ ] Do not claim CI, benchmarks, audits or stable releases without artifacts for the relevant revision.

## Compression without semantic loss

Follow [Documentation Compression and Integrity Standard](DOCUMENTATION_COMPRESSION_STANDARD.md). Remove repeated wording and navigation noise only after mapping the facts in the original page. Preserve exact identifiers, syntax, defaults, units, limits, prerequisites, ordering, side effects, error behavior, rollback, safety boundaries and evidence qualifiers. Keep one canonical definition per topic; summaries and indexes link to the owner page.

For every documentation change:
- [ ] Check claims against the owning source, build configuration, schema, test or CI evidence.
- [ ] Retain all unique inputs, outputs, edge cases, warnings, failure paths and recovery instructions.
- [ ] Keep implemented, partial, specified, planned, simulated and verified states distinct.
- [ ] Check commands, relative paths, anchors, examples, locale parity and the complete diff.
- [ ] Update the topic hub and documentation index when a page is added, renamed or removed.


### Repository-specific details that must not be compressed away

Preserve accepted grammar and semantic-core rules, stable diagnostic codes, AST/IR/ABI contracts, runtime/backend maturity, effects, ownership, quotas and platform/toolchain boundaries.
