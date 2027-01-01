# Runtime Error-to-Code Amplification v1

**Status:** implemented in the Reaper Python reference runtime; CI verification is required before release qualification.  
**Contract:** `reaper.runtime-error-to-code.v1`  
**Schema:** [`schemas/runtime-error-to-code.v1.schema.json`](../schemas/runtime-error-to-code.v1.schema.json)

## Purpose

A runtime failure should produce more than a message. Reaper preserves its typed failure identity and can turn the failure into a bounded, reviewable set of engineering artifacts:

1. A stable diagnostic code and failure classification.
2. A sanitized root-cause hint drawn from the diagnostic catalog.
3. A minimal handler proposal when a safe handler can be generated.
4. A regression-test scaffold that pins the diagnostic contract.
5. Explicit retry, human-review and verification requirements.

This joins existing error, diagnostics, LSP, result and quality-remediation contracts. It does not create a second diagnostic registry or change the owning subsystem's error semantics.

## Runtime API

```python
from reaper.error_to_code import execute_with_amplification
from reaper.errors import ReaperRuntimeError


def refresh_cache():
    # Raise a typed ReaperRuntimeError when the transient operation fails.
    return refresh_remote_index()


try:
    value = execute_with_amplification(
        refresh_cache,
        operation_id="cache.refresh",
        idempotent=True,
        attempts=3,
    )
except ReaperRuntimeError as error:
    report = error.amplification
    # Review report["root_cause"], report["handler"], and report["regression_test"].
    raise
```

For a failure already caught by the caller, build the report without re-running the operation:

```python
report = error.amplification_plan(
    "cache.refresh",
    idempotent=True,
)
```

The report includes the diagnostic code, failure kind, severity, stage and recommended action. It intentionally excludes the original exception message, arbitrary details, source text, locals and stack values. An optional input fingerprint must be a lowercase SHA-256 digest; the raw input is never accepted by this interface.

## Retry and side-effect safety

- A retry requires an explicit `idempotent=True` declaration from the caller.
- The only automatic retry class is a typed `glitch` whose `retryable` flag is true.
- Attempts are capped at five; the default is three. Backoff is bounded to two seconds.
- `fault`, input mistakes, program bugs, design flaws, component defects, operational errors, unknown exceptions and non-idempotent actions are not automatically repeated.
- A caller-supplied retry predicate may narrow the default policy; it cannot broaden it to another failure kind.
- The retry helper does not make an operation idempotent. The caller must establish that invariant, including remote-side idempotency keys and partial-completion behavior where relevant.

Never wrap payment capture, file mutation, package installation, firmware operations, destructive commands or other non-idempotent side effects as retryable without an independently enforced idempotency contract.

## Generated artifacts are proposals

A generated handler is emitted only for an explicitly idempotent, retryable transient glitch. It is a small adapter example, not an automatic patch. No source file is edited, no command is executed from a diagnostic, and no generated code is applied automatically.

Every report includes a test scaffold. The scaffold checks that a failure kind maps to its stable diagnostic code. It is not proof that the original defect has been reproduced or fixed. Before closing a defect, extend the test with:

- The smallest reproducible input or operation.
- The observed incorrect behavior before the fix.
- The corrected expected behavior.
- Negative, boundary and replay cases.
- A regression test at the owning subsystem boundary.

## Portfolio integration

Reaper owns the shared report envelope and the mapping/orchestration contract. Peer repositories retain their own implementation owners, diagnostic namespaces, resource limits and recovery semantics. An adapter may translate a local typed failure into this envelope, but it must preserve the originating repository, subsystem and stable local code; it must not mint a parallel peer taxonomy or silently retry a side effect.

Use the same lifecycle across each project:

`failure → stable local diagnostic → root-cause evidence → minimal repair artifact → regression test → exact-head CI → reviewed integration`.

The owning subsystem implements the fix. Reaper coordinates cross-project contracts and evidence; it does not absorb domain-owned implementation code.

## Verification

Run the focused checks from the repository root:

```sh
python -m unittest discover -s tests -p "test_diagnostics.py" -v
python -m unittest discover -s tests -p "test_error_to_code.py" -v
python -m compileall -q reaper
```

GitHub Actions runs the focused tests on pull requests and pushes that touch this contract. The repository's full CI suite remains the release gate. Report the exact commit and CI run; never infer runtime correctness from schema validity, a generated scaffold or the presence of a source file.

## Compatibility

Existing exception messages and explicit metadata overrides remain supported. Runtime failure kinds now receive their canonical code, retryability, severity and recommended action from `FAILURE_KINDS` unless the caller explicitly overrides a field. Unknown kinds remain non-retryable and fall back to the generic diagnostic path.
