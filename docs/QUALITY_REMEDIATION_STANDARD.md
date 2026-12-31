# Quality remediation

The quality-remediation matrix remains the portfolio-wide correction/coverage/defect checklist. Its presence/evidence validator checks paths and structure; it does not prove that a referenced behavior works.

## Required defect lifecycle

| Step | Required evidence |
|---:|---|
| 1 | Reproduce the failure with the smallest useful input and stable operation identity. |
| 2 | Preserve the typed diagnostic; identify the owning subsystem and root cause. |
| 3 | Make the smallest contract-safe repair, with rollback where state changes are involved. |
| 4 | Add a regression test for the original failure, corrected behavior, negative/boundary cases and deterministic replay. |
| 5 | Run the focused test, project suite, build/CTest and exact-head CI that apply to the change. |
| 6 | Review the exact PR head and retain the commit, test and CI evidence. |

## Runtime failure amplification

For Reaper runtime failures, use [Runtime Error-to-Code Amplification v1](RUNTIME_ERROR_TO_CODE_AMPLIFICATION_V1.md) and its machine-readable contract at [`schemas/runtime-error-to-code.v1.schema.json`](../schemas/runtime-error-to-code.v1.schema.json).

The flow is: stable failure kind/code → sanitized root-cause hint → optional bounded handler proposal → regression-test scaffold → owning-project verification → reviewed integration. Generated code is a proposal only; it is never applied automatically. Retrying is permitted only for explicitly idempotent transient glitches.

Run the existing profile check:

```sh
python tools/quality_remediation.py --format json
```

A green profile check confirms that the 20-row vocabulary and referenced evidence paths are present. It does not establish behavioral correctness, test coverage, runtime safety or release readiness.
