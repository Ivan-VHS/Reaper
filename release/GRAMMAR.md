# Release controller source grammar

The release controller is a normal Reaper .rpr module. It uses the canonical language grammar and semantic rules; this document does not fork or redefine them.

All callable lifecycle operations are exported with `export craft`. Import the module with the canonical unquoted path form, for example `import release/release_lifecycle.rpr as release`, then call an exported operation through `release["release_admission"](...)`.

The controller's supported surface is intentionally small:
- craft functions with explicit arguments and yield results;
- make immutable and vary mutable local bindings;
- change for explicit mutation;
- list values and positional indexing for version and gate records;
- when branches and each iteration;
- assert-based conformance tests and emit for the fixture result.

## Canonical policy records

Version:

~~~rpr
[major, minor, patch]
~~~

Gate evidence:

~~~rpr
[gate_id, "PASS", evidence_reference]
~~~

LTS backport:

~~~rpr
[incident_id, source_version, target_lts_version,
 regression_case_reference, ci_passed, backport_commit_sha]
~~~

Deprecation:

~~~rpr
[introduced_version, warning_version, removal_version]
~~~

Crash intake:

~~~rpr
[user_consented, "local", secrets_redacted, reproducer_reference]
~~~

## Grammar authority

The canonical sources remain the Reaper grammar profile, Semantic Core, parser and conformance corpus. The production C17 frontend is currently exposed through src/program_parser.c and tests/golden_runner.c. Do not treat an older, external grammar_pratt.c or a presumed shared diagnostics.h as part of this repository unless those paths are actually added and qualified.
