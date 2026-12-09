## What changes?

Describe the user problem and the behavior changed.

## Implementation

- [ ] The change is focused and follows existing project boundaries.
- [ ] Public interfaces and output formats remain compatible, or the breaking change is documented.
- [ ] Unsupported platform behavior is explicit.

## Documentation impact

- [ ] Updated the owning reference, examples, schemas and operational instructions affected by this change.
- [ ] Updated README locale(s) when onboarding, product scope or shared user-facing facts changed; unrelated locales were left untouched.
- [ ] Added or updated the docs index/topic hub when a document was added, renamed or retired.
- [ ] Verified documented commands, paths, flags, defaults and examples against the current source and tests.
- [ ] No documentation change is needed; the reason is recorded below.

**Affected documentation / source of truth:**

**Reason when no documentation changed:**

## Verification

- [ ] Relevant unit or regression tests were added or updated.
- [ ] CMake build and CTest pass, where applicable.
- [ ] `python tools/validate_markdown_inventory.py` passes.
- [ ] `python .github/scripts/check_readme_links.py` passes.
- [ ] `python .github/scripts/check_readme_parity.py` passes when README content changed.
- [ ] CI-relevant architecture and contract checks pass.

## Evidence and limitations

List the exact commands run, results and any remaining limitations. Identify the tested revision/platform where relevant. Do not present host-specific benchmark results as universal claims or describe an unrun check as passing.
