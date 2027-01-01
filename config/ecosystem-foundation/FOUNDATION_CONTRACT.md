# Foundation contract v1

1. The profile defines this repository's subsystem ownership and declared primary functions.
2. One canonical owner per domain; consumers use versioned adapters rather than copied engines.
3. PCM WAV is the built-in codec path. Other codecs/containers remain unavailable until a real adapter passes conformance tests.
4. Project scans are bounded, read-only and do not follow symlinks.
5. Consolidation creates reviewable proposals only; it never deletes or rewrites source modules.
6. Safe improvement is preview-first; applying changes requires an explicit flag and creates backups.
7. Source-code rewriting requires a repository-specific parser/formatter and tests; the shared improver does not guess source semantics.
8. Event ledger is local-only and disabled by default. No source-content collection or network export.
9. Device access, host mutation, provider requests and cloud spend require explicit adapters and permissions.
10. `declared-contract` and `host-required` are not claims that a capability already ships in the product.
