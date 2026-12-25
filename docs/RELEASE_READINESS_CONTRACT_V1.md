# Release readiness contract v1 — Reaper

**Status:** normative engineering policy. A green seed suite is not a release certificate.  
**Authority:** `docs/REAPER_SEMANTIC_CORE_V1.md`, `docs/REAPER_LANGUAGE_GRAMMAR_V1.md`, their machine-readable contracts and the versioned conformance corpus.

## 1. Release scope and authority

A release candidate freezes an explicit language/profile scope. Every normative requirement in that scope receives a stable ID in the requirement registry. The registry links the spec section, implementation paths, positive and negative conformance cases, test entry points, status and known limitations.

A source line is not automatically a testable requirement. Normative behavior is expressed as an atomic statement with a stable ID. Explanatory notes, roadmap items, experiments and reserved token catalog entries are not silently treated as implemented syntax.

The Semantic Core is normative. The Python tree-walk runtime remains a temporary compatibility implementation/differential oracle; it is not the language authority or a permanent bootstrap dependency. Each backend must declare the exact feature subset it implements. Passing the tree-walk tests does not prove VM/native parity.

The current `conformance/requirements.v1.json` maps the seed corpus only. Its coverage scope is intentionally narrow; it makes no whole-language coverage percentage claim.

## 2. Traceability contract

For every requirement in the frozen release profile, record:

`requirement ID → spec section → implementation → positive case → negative case (when a rejection is specified) → test entry point → immutable CI evidence → release snapshot`.

Every conformance case must be referenced by at least one requirement. Every in-scope requirement must reference tests. Every test in the declared conformance harness must be attributable to a requirement or explicitly marked as validator/infrastructure testing. IDs are never recycled.

The machine validator checks the requirements manifest against the suite manifest, spec files, implementation files and declared test functions. It rejects unknown/orphan cases, missing test references, duplicate IDs, invalid native support metadata and a `verified` state without run URL and full commit SHA.

## 3. Positive and negative conformance

A positive fixture must compile/execute successfully on every backend that advertises support and match expected observable output/exit status. A backend may mark a feature unsupported only with a precise reason and must reject unsupported constructs deliberately; it may not silently miscompile or fall through to an internal compiler error.

A negative fixture must fail for the specified semantic reason. The test must distinguish:
- lexer/parser rejection;
- name/type/ownership/contract rejection;
- runtime error;
- backend capability rejection;
- internal compiler failure.

A crash, segmentation fault, timeout or unrelated diagnostic is never a valid expected error. For language diagnostics, the target conformance tuple is stable code, severity, source identity, half-open primary span, semantic message identifier and related locations. Human-readable wording may be localized without changing the code or semantic message identity.

Current boundary: the seed harness checks exception class and stable message fragments for negative fixtures. It does not yet assert the complete structured diagnostic tuple for every fixture. That gap is registered as partial, not concealed.

## 4. Semantic determinism

For fixed source, compiler version, target profile, options, dependencies and toolchain, the compiler must produce stable canonical tokens/AST, Typed AST, HIR, MIR, IR, machine IR and object/executable artifacts wherever those stages exist.

A determinism check compares two or more independent clean builds of the *same commit and inputs*. It must not compare a changed commit against the previous release hash as a correctness oracle. Record toolchain/container digests, dependency locks, locale, timezone, `SOURCE_DATE_EPOCH`, random seeds and any declared nondeterministic fields. Use `diffoscope` to explain differences.

Suggested gates: two clean builds on PR; 100 repetitions in scheduled CI; 1,000 repetitions for the release-candidate artifact when resource cost permits. A stage that does not yet exist is recorded as not applicable with its migration status, never fabricated as evidence.

## 5. Independent binary validation

Validate emitted ELF with tools independent of the compiler: `readelf`, `llvm-readobj`, `objdump` and `nm`. Check class, machine, endianness, entry point, segments/sections, alignment, permissions, symbols, visibility, relocations and size budgets against the exact target ABI profile.

PIE, NX, stack canaries, dynamic relocations and executable-stack rules are profile-dependent. Do not apply userspace `checksec` assumptions blindly to freestanding kernels, relocatable objects or EFI PE/COFF images. Unknown target profiles fail closed. For non-ELF outputs, use independent format-appropriate inspection and mark ELF-only checks not applicable with a reason.

## 6. Golden Path and clean bootstrap

The Golden Path is a fresh checkout with declared toolchain versions and no hidden developer packages, local artifacts or caches. Record the exact supported host matrix. A Ubuntu container proves only that declared Linux container path; Windows, Fedora and Arch support require their own executed matrix entries.

The current Python runtime and test harness are transitional tools documented by the Semantic Core. Do not claim a Python-free bootstrap until the Reaper-authored compiler, conformance runner and dependency closure pass from a clean environment without Python.

The clean procedure is clone → verify dependencies/toolchain → build → compile conformance corpus → execute → inspect artifacts. External dependencies are pinned and checksummed; no undocumented network fetch or ambient host library may enter a release build.

## 7. Ambiguity, diagnostics and documentation

All known unresolved language/ABI ambiguities belong in `docs/AMBIGUITIES.md`. The file must contain zero unresolved entries inside a release profile before RC. A documented limitation can be excluded from a narrow profile only by an explicit compatibility statement, not by leaving its behavior unspecified.

The diagnostic registry is a public contract: codes are stable and never reassigned. Changes update `docs/errors/DIAGNOSTICS.md`, machine definitions, tests and migration notes together. Human wording is not the ABI. The spec, grammar, token catalog, examples, conformance cases and implementation must move atomically when syntax changes.

Release docs include architecture, language version, compiler/runtime versions, target ABI, build instructions, supported/unsupported features, diagnostics, changelog, license and contribution policy. A release snapshot preserves the exact spec and conformance files.

## 8. Required CI and governance

PR CI must include formatting/static checks, schema/registry validation, full declared positive and negative corpus, reference/VM differential execution, native subset compilation, independent binary audit, clean Golden Path, repeatability, documentation and license checks. QEMU and hardware test jobs are mandatory for claims about boot paths, privileged CPU state or device behavior. Applicability is decided by target profile and recorded; a gate may not be silently skipped.

Workflow files do not configure GitHub protection by themselves. Remote branch rules must require the actual check contexts observed from completed runs, pull-request review and resolution of conversations, with no routine bypass. Approvals, CODEOWNERS, signed commits, auto-approval and auto-merge are verified in GitHub settings. Automation must never bypass mandatory policy gates.

## 9. Release decision

A release candidate is allowed only when:
- every normative requirement in the frozen scope is linked and verified;
- all positive fixtures pass on every backend that claims support;
- all negative fixtures produce their specified diagnostic/result, not crashes or unrelated errors;
- backend differential tests pass for the shared advertised subset;
- determinism and independent binary audits pass;
- Golden Path succeeds on every claimed host/target;
- required QEMU/hardware claims have corresponding evidence;
- unresolved in-scope ambiguity count is zero;
- versioned spec, compiler, runtime and conformance suite are pinned compatibly;
- documentation, diagnostics, license and changelog are complete;
- the signed release artifact and its evidence bundle are archived.

The release bundle records commit SHA, spec and suite versions, compiler/runtime versions, target profile, dependencies/toolchain digests, conformance reports, binary inspection, reproducibility report and artifact hashes.

## 10. Current blockers — no RC claim

The current Semantic Core explicitly records unresolved parity and migration work: integer overflow differs between arbitrary-precision reference execution and checked native i64; the Typed AST semantic producer is not complete; cross-backend IR is not yet one shared producer/consumer pipeline; canonical UTF-8 byte spans and editor projections remain migration work; and negative conformance does not yet assert a complete diagnostic tuple for every fixture.

These are release gates for any profile that includes those behaviors. The current seed registry therefore marks affected requirements `partial`. A passing CI run can verify the seed suite and its traceability, but cannot promote Reaper to a whole-language Release Candidate.
