# Ivan-VHS Engineering Standard 2027

**Version:** 1.0  
**Baseline date:** 2026-12-28  
**Owner:** Ivan-VHS  
**Applies to:** Ivan-VHS software repositories and their supporting documentation, build, test, release and automation systems.  
**Status:** proposed portfolio baseline for review; repository-specific contracts remain authoritative where stricter.

This is a forward-looking engineering baseline for 2027, not an official industry ranking. It consolidates established practice from NIST SSDF, SLSA, OpenSSF Scorecard, OWASP ASVS/SAMM, GitHub security guidance and DORA research. It is risk-based: a rule may be marked not applicable only with a short reason. A policy file, workflow name or architecture diagram is not proof that a control is implemented.

## A. Product, architecture and contracts

1. **Define the user outcome.** Every non-trivial change starts with a concrete user or operator outcome and observable acceptance criteria.
2. **Assign one primary owner.** Name one primary repository, component, language track and maintainer for each change. Cross-repository work must have an explicit interface.
3. **Tell the truth about maturity.** Use distinct states: planned, implemented, verified, experimental, blocked and intentionally unsupported. Promote a state only with evidence.
4. **Record consequential decisions.** Use a short ADR for long-lived choices involving architecture, data formats, security boundaries, public APIs or migrations.
5. **Keep one source of truth.** Each public concept, policy, schema and configuration has one canonical owner. Generated copies are projections, not competing authorities.
6. **Enforce module boundaries.** Define dependency direction and ownership. Avoid cycles, hidden cross-layer access and duplicated policy engines.
7. **Version public contracts.** Version APIs, schemas, ABI, file formats, plugin interfaces and serialized data when compatibility matters.
8. **Make migrations reversible where practical.** Document compatibility windows, deprecation, data conversion and rollback before changing public behavior.
9. **Make critical behavior deterministic.** Control clocks, random seeds, locale, ordering, floating-point tolerances and external inputs where reproducibility matters.
10. **Bound every resource.** Set limits for input size, memory, CPU, concurrency, queues, recursion, retries, I/O and execution time; support cancellation where relevant.

## B. Implementation quality

11. **Use the language idiomatically.** Follow the repository's supported language and toolchain profile; do not impose a foreign style or introduce a new runtime without a measured reason.
12. **Prefer cohesive units.** Keep functions and modules focused, readable and testable. Make the main execution path easy to follow.
13. **Reject speculative abstraction.** Add an abstraction only when it removes demonstrated duplication, isolates a real changing boundary or improves safety.
14. **Validate at trust boundaries.** Validate types, ranges, sizes, encodings, paths, permissions and state transitions before data reaches core logic.
15. **Make errors explicit.** Use stable error categories and actionable context; preserve causes and never disguise failure as success.
16. **Make ownership and cleanup visible.** Define object lifetime, allocation, file handles, locks, GPU/audio resources and cleanup on all exit paths.
17. **Design concurrency deliberately.** Specify ownership, synchronization, ordering, cancellation and shutdown behavior; test races and contention where relevant.
18. **Treat filesystem and process boundaries as hostile.** Prevent traversal and symlink escapes; use atomic writes, safe subprocess argument arrays and explicit permissions.
19. **Validate configuration.** Give configuration a schema, documented defaults, clear precedence and startup validation. Avoid hidden mutable global state.
20. **Respect privacy and offline contracts.** Network access, telemetry, cloud inference and data collection must be explicit, optional where promised, documented and testable.

## C. Verification and measurable quality

21. **Test observable behavior.** Prefer tests that assert outcomes and contracts, not private implementation details.
22. **Cover invariants and boundaries.** Include empty, malformed, oversized, unauthorized, overflow, timeout and recovery cases as appropriate.
23. **Protect every fixed defect.** Add a regression test that fails on the old behavior and passes on the corrected behavior.
24. **Fuzz parsers and untrusted formats.** Use property-based or fuzz testing for parsers, serializers, archive readers, protocols and other high-risk input surfaces.
25. **Test real integration boundaries.** Use integration tests for actual adapters, databases, filesystems, devices or providers. Mocks supplement; they do not certify an integration.
26. **Run end-to-end smoke tests.** Exercise the executable, application or runtime path users actually run. Label host-, emulator- and hardware-specific evidence precisely.
27. **Keep deterministic fixtures.** Version golden vectors, seeds, sample assets and expected outputs; explain any acceptable numeric or perceptual tolerance.
28. **Measure performance honestly.** Maintain repeatable benchmarks for critical paths and define budgets before claiming faster, lower-memory or lower-latency behavior.
29. **Use native safety tooling.** Apply compiler warnings, static analysis, sanitizers, race detectors and platform-specific diagnostics to native/system code where supported.
30. **Test the supported matrix.** CI must cover declared platforms, compilers, runtimes and configurations. Unsupported combinations must be documented, not silently implied to work.

## D. Security and software supply chain

31. **Threat-model high-risk changes.** Review trust boundaries, abuse cases and failure impact for privileged code, parsers, network services, installers, updates, plugins and automation.
32. **Default to least privilege.** Deny by default; grant narrowly scoped capabilities and fail closed when authorization or state is missing or ambiguous.
33. **Protect secrets.** Never commit credentials. Prefer short-lived identity/OIDC over long-lived tokens; redact secrets from logs and rotate exposed credentials.
34. **Inventory and minimize dependencies.** Track direct and transitive dependencies, use lockfiles where supported, review new packages and remove abandoned or unnecessary components.
35. **Harden CI dependencies.** Give workflows minimal token permissions. Use GitHub workflow dependency lockfiles where supported; otherwise pin third-party actions to verified full commit SHAs.
36. **Run code security analysis.** Enable suitable SAST/code scanning and remediate high-severity findings before release or record a time-bounded exception.
37. **Track components and licenses.** Generate or maintain an SBOM for distributable products; review vulnerable components and license obligations.
38. **Scan for leaked secrets.** Run secret scanning on changes and history where available; treat a detected credential as compromised until rotated.
39. **Protect build provenance.** Build release artifacts in controlled CI, retain source/build identity, checksums and provenance, and adopt SLSA-aligned guarantees incrementally.
40. **Publish a vulnerability path.** Maintain a security policy or clearly named contact route; triage, patch and disclose vulnerabilities with a documented response process.

## E. Delivery, operations and engineering governance

41. **Protect the default branch.** Require pull requests and passing, uniquely named status checks. Disable force-push and branch deletion on protected branches.
42. **Use review proportionately.** Apply CODEOWNERS to critical paths and seek independent review where available. Never let automation approve its own change or bypass required checks.
43. **Keep changes reviewable.** Prefer small, focused PRs with purpose, risk, test evidence, migration notes and user-visible effects.
44. **Design CI for fast feedback.** Keep a fast required PR lane; move expensive matrices, fuzz campaigns and deep audits to scheduled or opt-in lanes without losing release coverage.
45. **Keep automation bounded.** Set timeouts, concurrency groups, cancellation and intentional caching. Avoid duplicate workflows that run the same checks without a distinct contract.
46. **Release deliberately.** Use consistent versioning, a meaningful changelog, release notes, supported-platform declarations and a clear deprecation policy.
47. **Make artifacts verifiable.** Record source revision, build configuration, toolchain identity and cryptographic checksums; make builds reproducible where practical.
48. **Observe runtime products.** Provide structured, actionable logs and relevant metrics/health signals without leaking secrets or personal data. Libraries and static content may mark this not applicable.
49. **Plan recovery.** Define rollback, backup, restore, update recovery and incident response for products that persist data or operate services/devices.
50. **Govern AI-assisted work.** Treat AI-generated code, tests, dependency suggestions and summaries as untrusted proposals; review, test and check licensing/provenance exactly as for human-authored changes. Never place secrets or restricted source in an unapproved AI service.

## Evidence and adoption

For each applicable rule, maintain one status:

- **verified** — executable check or review evidence exists for the current revision;
- **implemented-unverified** — code or configuration exists, but the relevant check has not passed;
- **planned** — work has not been implemented;
- **not-applicable** — the rule does not fit the repository, with a brief rationale;
- **exception** — an accepted, scoped deviation with owner, reason and review date.

A claim of portfolio compliance requires current evidence, not merely adoption of this document. A workflow that exists but is not required, not run, or does not cover the relevant path is not a passing control.

## Authoritative references

- [NIST Secure Software Development Framework (SSDF)](https://csrc.nist.gov/Projects/ssdf/publications) — SP 800-218 Rev. 1 Version 1.2 was listed as a draft on 2025-12-17; use the final SP 800-218 v1.1 as the current final baseline until a later revision is finalized.
- [SLSA Specification v1.2](https://slsa.dev/spec/v1.2/) — build/source supply-chain guarantees and provenance.
- [OpenSSF Scorecard](https://scorecard.dev/) — automated checks for project security practices.
- [OWASP ASVS 5.0.0](https://asvs.owasp.org/) — security verification requirements for applications and services.
- [OWASP SAMM](https://owaspsamm.org/model/) — measurable software assurance maturity across the lifecycle.
- [GitHub secure use of Actions](https://docs.github.com/en/actions/reference/security/secure-use) — workflow dependency lockfiles, SHA pinning and least privilege.
- [GitHub rulesets](https://docs.github.com/en/repositories/configuring-branches-and-merges-in-your-repository/managing-rulesets/about-rulesets) — required checks and protected-branch controls.
- [DORA 2025 research](https://dora.dev/research/2025/dora-report/) — AI amplifies the strengths and weaknesses of the underlying engineering system; tooling alone is not a substitute for capability.

## Portfolio application

The repository-specific adoption records are stored as `.github/ENGINEERING_STANDARD_2027_ADOPTION.md` in each portfolio repository. Repositories retain their existing domain and language contracts; this standard does not authorize cross-repository code moves, mass rewrites or changes to public behavior by itself.
