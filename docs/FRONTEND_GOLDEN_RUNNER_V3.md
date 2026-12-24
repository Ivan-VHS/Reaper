# Reaper Frontend Golden Runner v3

The canonical implementation is selfhost/frontend_golden_runner.rpr. The corpus is selfhost/frontend_golden_cases.rpr and executable tests are selfhost/frontend_golden_runner_tests.rpr. This extends the existing v2 runner; it does not add a second parser or a host-language runner.

## API and report

The original frontend_golden_run_suite(test_cases) API remains available for compatibility and returns reaper.frontend-golden/v2.

The new entry point is:

    frontend_golden_run_suite_with_options(test_cases, only_substring, fail_fast)

It returns reaper.frontend-golden/v3 with summary fields:

    [passed, failed, executed, filtered, skipped_after_fail_fast, total]

Cases are sorted by name before execution. only_substring filters case names; an empty string selects all. fail_fast stops executing selected cases after the first failed case. Filtered and fail-fast-skipped cases remain in the report with executed=false and an explicit state. The report metadata explicitly marks parser error nodes as UNAVAILABLE.

The case shape remains the established v2 shape:

    [name, kind, source, expected_codes, expected_spans,
     expect_error, minimum_recovered_roots, recovery_mode]

A diagnostic is [code, stage, severity, line, column, message]. Mismatches retain the structured kind/index/expected/actual shape for count, code, span, parse-error and recovery-root differences. The frontend emits JSON through the managed Reaper write_json(path, report) operation; the runtime host applies its normal filesystem capability and atomic-write policy.

## Recovery semantics

line-boundary recovery now recompiles each candidate line together with the accumulated successful source prefix. The candidate line is compiled without an artificial trailing newline so EOF diagnostics preserve the original column. A newline is appended only after the candidate succeeds. This preserves prior declarations and statement context. When a line fails, it is excluded from the accepted prefix; later lines continue against the last known-good prefix. Diagnostic coordinates are translated back to the original file line.

recovered_roots counts only new AST roots accepted after the first failed line. Valid roots before the first error contribute to the total AST root count but not to recovered_roots.

Recovery is bounded to 256 physical source lines per case and the existing 65,536-character source budget. Prefix recompilation deliberately trades throughput for correctness on small deterministic golden fixtures; the line limit prevents unbounded quadratic work.

This remains bounded **line-boundary recovery**. It does not claim nested-block panic-mode recovery, multiple parser diagnostics within a single malformed line, or partial AST/error-node production. has_error / parse_error represents frontend failure; it is not a claim that an AST NODE_ERR was emitted. Current lexer/parser coordinates remain bootstrap coordinates and are not claimed to have UTF-8 byte or LSP UTF-16 parity.

## Limits and grammar policy

The runner enforces the existing 128-case and 65,536-character source budgets, plus bounded diagnostic and mismatch collections. The runner consumes the canonical Reaper lexer and program parser. The package manifest includes the runner, corpus, lexer and parser modules together so installed selfhost sources retain their direct imports. It does not scan arbitrary directories; fixtures are registered through the explicit Reaper corpus module.

Experimental spellings such as -+ and |>> are not promoted into the canonical grammar. Such operators still require a versioned syntax profile and focused lexer-collision, positive, negative and recovery fixtures.
