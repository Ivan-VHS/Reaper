# Native frontend golden cases

The repository's `tests/golden_runner.c` exercises expression parsing. The companion `tests/program_golden_runner.c` exercises complete `.rpr` programs through `reaper_parse_program`.

- **positive**: nested function, declaration, call, conditional block and three top-level statements;
- **negative**: trailing expression tokens are rejected with the parser's actual diagnostic message and source position;
- **recovery**: a malformed program leaves the output AST cleared, and a separate follow-up program parses into two top-level statements.

## Current implementation boundary

The program parser is strict: it rejects a malformed program as a whole. It does not yet recover later statements from the same source or construct `NODE_ERR`. The recovery case therefore verifies AST rollback and parser reuse across independent calls, not in-source recovery.

The golden harness uses fixed-size result and input buffers, but `reaper_lex` and `reaper_parse_program` allocate their token and AST storage internally. This is not an end-to-end zero-allocation frontend.

Diagnostic IDs in the C17 parser are not yet part of its public ABI. The test records the current parser message, stage and source coordinates rather than inventing stable diagnostic IDs.
