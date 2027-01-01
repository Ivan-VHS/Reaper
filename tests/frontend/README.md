# Native frontend golden cases

These fixtures exercise the C17 frontend that is actually shipped by this repository:

- positive: expression precedence and a complete nested program;
- negative: lexer rejection and expression-parser rejection, including diagnostic text and source coordinates;
- recovery: the strict program parser must clear a failed AST, after which a new, independent parse must succeed.

## Current boundary

This is a bounded test harness, not an end-to-end zero-allocation frontend. The runner uses fixed-size storage and does not allocate its own buffers, but the Reaper lexer and parser APIs currently allocate token/AST storage internally.

The current C17 parser is strict: a malformed program is rejected as a whole. It does not preserve later statements from the same source, emit NODE_ERR, or expose the proposed RPR-L001 / RPR-Pxxx diagnostic registry. The recovery case therefore verifies failure rollback and parser reuse across independent calls; it deliberately does not claim in-source statement recovery.

The golden runner checks the public API's actual diagnostic message and line/column. Stable diagnostic IDs and in-source recovery require public frontend API work before they can be asserted without inventing a test-only contract.
