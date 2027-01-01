# BAV Repository Guard — Reaper component

**Product suite:** BAV (Ivan-VHS unified protection suite)  
**Report contract:** `bav.security.report.v1`  
**Java baseline:** JDK 17 (compiler Tree API; no external dependencies)  
**Canonical policy:** `security/beelzebul.v1.json`

BAV combines the repository's existing 66-rule Beelzebul policy engine with a new Java Guard and a first-party Reaper command. It produces one deterministic report and one final verdict while retaining the origin of each finding.

This repository owns BAV's **repository/source-security component**, not the endpoint file scanner. The canonical DAK endpoint engine lives in [DAK/apps/beelzebub-av](https://github.com/Ivan-VHS/DAK/tree/main/apps/beelzebub-av); it handles selected filesystem scans, malware indicators and quarantine. These engines keep separate report contracts and verdict domains. Reaper findings must never be reinterpreted as file-malware signatures.

## Architecture

```text
reaper security scan
        |
        v
Reaper BAV adapter (reaper/bav.py)
        |
        +-------------------------------+
        |                               |
        v                               v
Beelzebul policy engine             BAV Java Guard
tools/beelzebul.py                  JDK-only static scanner
66 canonical rules                  Java + text integrity checks
        |                               |
        +---------------+---------------+
                        |
                        v
             deterministic report merge
             schemas/bav.security.report.v1
                        |
                        v
               blocked / review / clear
```

### 1. Canonical Beelzebul policy

The repository-level `security/beelzebul.v1.json` remains the canonical source of truth for 66 rules (15 + 15 + 15 + 15 + 6). The distributable mirror `reaper/security/beelzebul.v1.json` is byte-for-byte checked against it in CI, so installed Reaper wheels carry the same policy. Its policy schema, severity, enforcement, exceptions and limits are not copied into a second mutable Java catalogue.

The existing scanner remains responsible for repository-wide checks such as secrets, path metadata, unsafe dynamic execution, dependency changes, workflow isolation, CI policy, change correlation, rule coherence and governance signals.

### 2. Java Guard

The Java component is implemented using the JDK 17 standard library and the public `com.sun.source` compiler Tree API only. It has no third-party runtime dependency, does not resolve or load classes from the inspected project, does not run annotation processors, does not compile inspected sources and does not execute application code. Java files are parsed into syntax trees so checks can distinguish method calls and object construction from comments and string literals; this is syntax-aware static analysis, not full symbol resolution, data-flow analysis or proof of exploitability. Its source is shipped inside the `reaper` Python package at `reaper/java/src/main/java/org/ivanvhs/bav/Bav.java`, so the guard remains available from an installed wheel rather than only from a source checkout. The Beelzebul engine and its policy mirror are packaged alongside it under `reaper/security/`. The scanner uses deterministic ordering, rejects file-count, directory-count and total-workspace-byte overflow during traversal, reads text through bounded no-follow streams, rejects oversized text files, decodes UTF-8 strictly, redacts credential values and emits JSON.

Supplementary Java checks:

| Rule | Coverage | Default action |
|---|---|---|
| `BAV-J-001` | Credential prefixes, private-key markers and secret-like assignments | Critical block |
| `BAV-J-002` | AST-detected `Runtime.exec` and `ProcessBuilder` use | High review |
| `BAV-J-003` | AST-detected `ObjectInputStream.readObject` use | High review |
| `BAV-J-004` | XML parser factory use without visible external-entity hardening | High review |
| `BAV-J-005` | Trust-all or empty TLS peer verification | High review |
| `BAV-J-006` | Weak digest and unauthenticated/weak cipher selection | High review |
| `BAV-J-007` | SQL statement construction with string concatenation | High review |
| `BAV-J-008` | Path integrity, unsafe archive-entry resolution and source-format anomalies | High review |
| `BAV-J-009` | Oversized text inputs or files that change during inspection; explicitly marks incomplete coverage | Medium review |

The Java Guard now uses a bounded compound-eye scan loop. The directory walk builds a capped panoramic path inventory, then independent file inspectors run through a fixed worker pool with a bounded queue and caller-runs backpressure. CI, security-policy and dependency-control files enter the fast lane first; all findings are still sorted by path, line and rule before reporting. Reads reject symbolic-link substitution at the final path component, compare file identity/size/mtime around inspection and mark unstable or oversized text as incomplete instead of quietly treating it as clean.

The broader BAV pipeline retains the temporal/diff sensor in Beelzebul's `--base-ref` change-correlation checks. The Reaper adapter then performs deterministic evidence superposition: duplicate observations are collapsed without losing their component origin, blocked verdicts take precedence, and component risk scores are not added together. The resulting loop is intentionally read-only; no project code is executed and no file is modified.

These are conservative static heuristics, not proofs of exploitability. A finding requires human review where the rule says `review`; it is not silently promoted to a critical verdict.

### 3. Reaper integration

The Reaper CLI exposes the complete system as one command. The `Kali` built-in plugin delegates to this same BAV pipeline; it no longer maintains a separate reduced secret-pattern scanner:

```sh
python -m reaper security scan --root . --policy security/beelzebul.v1.json
```

Machine-readable report, written atomically:

```sh
python -m reaper security scan --root . --policy security/beelzebul.v1.json \
  --json --output bav-report.json
```

Review of changes relative to a base commit:

```sh
python -m reaper security scan --root . --base-ref origin/main --json
```

Exit status:

- `0`: `clear`, or `review` in normal mode.
- `1`: `review` when `--strict-review` is enabled.
- `2`: `blocked`, invalid policy, unavailable engine or execution failure.

The adapter compiles the Java scanner into a temporary directory and removes it after execution. It uses argument vectors (never a shell), a minimalized child-process environment, bounded timeouts and no stdin. It then runs the canonical Beelzebul scanner and merges both reports. A failed/missing engine is an error, not a partial green scan.

### 4. Reaper Capability Forge

The Reaper extension host now uses `reaper/capabilities.py` for application-level object capabilities:

- Raw request mappings are parsed into immutable `CapabilityRequest` objects; principal, resource and action values pass explicit taint/refinement parsing before they reach the authority.
- Grants are HMAC-SHA-256 authenticated, bound to one authority, one principal, one canonical resource subtree and a finite action set. Tokens are opaque, signatures are redacted from representations, and tokens deliberately cannot be serialized.
- Every grant has a bounded lifetime (15 minutes by default for an individual request, one hour for built-in plugin grants by host policy), and the authority enforces a configurable active-token ceiling.
- The authority supports token revocation, principal-wide revocation and global revocation. Expiry is purged during verification and active-count inspection.
- Authorization checks use constant-time signature comparison and segment-bounded resource matching. A plugin cannot access a sibling resource by exploiting a textual prefix such as `plugins/app` versus `plugins/application`.
- `PluginManager` issues each built-in plugin a separate principal/resource grant, requires both `invoke` and the plugin's registered primary operation, and revokes the grant when the plugin is disabled. Expired or externally revoked grants fail closed.
- A protected plugin operation and revocation are serialized by the authority lock: once a revocation call returns, that grant cannot authorize a later operation. Plugin host state is also protected by a reentrant lock.

This is a real Reaper host authorization boundary for the built-in plugin dispatch path. It is **not** an OS process sandbox: it does not confine arbitrary Python code, other direct in-process calls, filesystem access outside the plugin host, native FFI, network sockets or child processes. The signing key is ephemeral and process-local by default; durable cross-process tokens and managed key rotation are not part of this increment.

### 5. Unified report semantics

The report schema is versioned at `schemas/bav.security.report.v1.schema.json`. Each finding preserves `rule_id`, `severity`, `enforcement`, `path`, `line`, `message` and `remediation`, plus a `component` field identifying its scanner.

Verdict precedence is monotonic:

1. Any component reporting `blocked` makes BAV `blocked`.
2. Otherwise any finding or component reporting `review` makes BAV `review`.
3. Only two clear components with no findings produce `clear`.

The unified risk score is the maximum of the component scores, not a sum; this avoids double-counting the same underlying exposure when both scanners observe it. All distinct findings remain in the report.

### 6. DAK endpoint federation

DAK owns endpoint/file scanning in Ivan-VHS/DAK under apps/beelzebub-av. Reaper does not copy that engine or treat its output as source-code SAST. It accepts one explicitly selected DAK report as separate endpoint evidence.

Build and verify the DAK user-space scanner, then scan a selected directory:

```sh
dak beelzebub status
dak beelzebub build
dak beelzebub self-test
dak beelzebub scan /path/to/selected-directory --report /path/to/dak-endpoint.json
```

Merge that report with the repository BAV run:

```sh
reaper-bav --root . --policy security/beelzebul.v1.json \
  --endpoint-report /path/to/dak-endpoint.json \
  --json --output bav-federated-report.json
```

The legacy bav.security.report.v1 remains unchanged when no endpoint report is supplied. With DAK evidence, the adapter emits bav.federated.security.report.v2 and retains each endpoint finding's stable BAV-E-xxx rule ID, SHA-256, path and source report digest.

Federation verdict semantics are fail-closed:

1. A repository blocked verdict remains blocked.
2. Any repository review or endpoint detection produces review.
3. clear requires both repository engines to be clear and a complete DAK scan with no skipped files, failures or cancellation.
4. Missing or incomplete DAK evidence produces unknown, never a federated clear.

Endpoint detections are review evidence only. This integration never automatically quarantines files, terminates processes or blocks network traffic. Quarantine remains an explicit DAK operation requiring operator intent. The endpoint report digest records provenance but is not a signature: authenticity still depends on the trusted local handoff and protected report storage.

The C17 contract in include/reaper/bav_federation.h mirrors the decision precedence for native Reaper hosts; its regression tests are run by the BAV workflow. DAK's C11 evidence ingress contract independently validates the producer-side record shape. These contracts do not claim kernel enforcement.

### 7. Safety and maturity boundaries

BAV is a repository/source security scanner and CI gate. It is **not yet** a general-purpose endpoint antivirus, kernel anti-malware driver, firewall, runtime EDR, process monitor, malware-signature cloud, disk quarantine service or operating-system sandbox. It does not claim to deliver those capabilities.

The existing Reaper C capability registry and its `Kali` module are not re-labelled as an OS sandbox. OS-level process isolation, kernel enforcement, native FFI confinement, secure secret storage, durable managed key rotation, filesystem encryption and native process containment still require separate runtime/OS implementations and dedicated integration tests. The application-level plugin grants do not replace those controls.

The scanner itself is read-only with respect to inspected source. The optional `--output` path is the only intentional report write. CI runs with read-only repository permissions and does not grant scanned pull-request code access to secrets.

## Verification

The BAV workflow validates the existing policy contract, runs the original Beelzebul regression suite, compiles and executes the Java self-test under JDK 17, runs the capability-authority, plugin-host and Reaper adapter tests, and finally executes the unified scan. The self-test verifies AST-aware Java detections, false-positive boundaries for comments and string literals, malformed-source reporting, file- and directory-limit enforcement, secret redaction and non-mutation of inspected files.
