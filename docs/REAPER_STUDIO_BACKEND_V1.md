# Clo Reaper Studio Backend v1

**Schema:** reaper.studio-backend.v1  
**Project manifest:** reaper.studio-project.v1  
**Document snapshot:** reaper.studio-document.v1  
**Operation request:** reaper.studio-operation.v1  
**Result envelope:** reaper.studio-result.v1  
**Implementation:** applications/studio_experience/backend.rpr and reaper/studio_backend.py  
**Maturity:** local project/document service foundation; not the complete native Windows Studio host

## Purpose and ownership

Clo Reaper Studio needs a service layer between the desktop presentation and language/runtime/host effects. This increment establishes that seam without turning the existing local HTTP runtime into a second product API.

- **Reaper source** owns Studio domain schemas, project-relative path checks, operation policy, page/action validation, capability admission, asynchronous job transitions, stale-result rejection, session shape and evidence requirements. The Python adapter includes each document-relative path in a versioned operation request and evaluates `studio_operation_decision()` through the Reaper reference runtime before each document/check/run host operation; a policy load/runtime failure denies the operation.
- **Python reference host adapter** temporarily supplies bounded local project/document filesystem operations and delegates check/restricted-run work to the existing Reaper BackendService. It does not create an independent permission model: operation admission is dispatched into `applications/studio_experience/backend.rpr` and the existing shell policy. The adapter remains compatibility infrastructure, not new product-language authority.
- **Native host** remains responsible for windowing, display, input, durable desktop sessions, compiler process integration and target-specific services. The relevant DABI64 contract/catalogue is not equivalent to a live host service.

The existing reaper.backend / reaper-backend HTTP service is deliberately unchanged. It remains opt-in, loopback-only, and focused on parser/type-check/restricted execution requests. Clo Reaper Studio does not start it automatically.

## Reaper-native domain contract

The backend.rpr module exports:

| Contract / function | Responsibility |
|---|---|
| studio_project_manifest_valid | Validate versioned project manifest shape and bounded fields |
| studio_document_snapshot_valid | Validate session document snapshot, revision, digest and read-only state |
| studio_operation_valid | Validate operation ID, Studio page/action, local session scope, confirmation, revision and the supplied normalized project-relative document path |
| studio_operation_decision | Reject unsafe document paths before host dispatch, then resolve the required capability through the existing shell policy and admit/deny the operation |
| studio_job_transition_valid | Permit only queued → running/cancelled and running → completed/failed/cancelled |
| studio_worker_result_decision | Reject invalid, failed or stale asynchronous worker output |
| studio_result_envelope_valid | Require stable operation identity, source/result revisions and source/test references for valid evidence |
| studio_session_valid | Validate a bounded local session with a known page and at most 512 document IDs |
| studio_capability_report | Distinguish implemented local services from opt-in or unbound native capabilities |

No domain function in backend.rpr performs I/O, accesses environment variables or launches processes. Its shell decisions delegate to studio/experience_shell.rpr rather than defining a second UI permission model.

## Local host adapter

Create an adapter explicitly for a selected local workspace:

```python
from pathlib import Path
from reaper.studio_backend import StudioBackend

backend = StudioBackend(Path.home() / ".reaper" / "studio" / "workspaces")
project = backend.create_project("demo", "Studio Demo")
document = backend.read_document(project.project_id, "src/main.rpr")
status, checked = backend.check_document(project.project_id, "src/main.rpr")

saved = backend.save_document(
    project.project_id,
    "src/main.rpr",
    "make answer := 84\nsay(answer)\n",
    expected_sha256=document.sha256,
    revision=document.revision,
)
```

Implemented operations:

- list projects in the explicitly selected workspace root;
- create and open projects with a strict reaper.project.json manifest;
- read project-relative UTF-8 documents within a configurable byte limit;
- atomically save documents with a same-directory temporary file and SHA-256 optimistic conflict check;
- delegate Reaper source checking for .rpr, .most, .most-uk, .rclass and .rflow to the existing parser and conservative type checker, including the current unsaved editor buffer;
- optionally delegate restricted reference-runtime execution only after the session opts into `allow_execution=True` **and** the individual call passes `confirmed=True` through Reaper's dedicated `reaper.runtime.execute` capability.

Project IDs are constrained lowercase identifiers. Document paths must be normalized relative POSIX paths; absolute paths, drive paths and parent traversal are rejected by the Reaper domain validator before dispatch, then checked again by the host adapter. NUL bytes, symlink components and non-regular files are additionally rejected at the filesystem boundary. Manifest JSON rejects duplicate keys, non-finite numbers, unknown fields and unsupported schemas. The default document limit is 2 MiB. Project creation is explicit and does not overwrite an existing project.

Document revision numbers describe the caller's open-buffer session and are bounded to positive 32-bit integers; saves reject counter exhaustion.  The persisted SHA-256 digest is the optimistic write token. The adapter serializes mutations inside one process; it does not claim cross-process locking. External editors are detected when their content changes before a save.

## Security boundary

The adapter is local-first and contains no listener, CORS, remote authentication, shell invocation, process launch or hardware access. It does not provide a security sandbox. Restricted execution is disabled by default. The managed-project Run command requires a per-run confirmation, uses the dedicated `reaper.runtime.execute` capability admitted by `backend.rpr`, saves the current buffer first, and retains the existing BackendService restrictions and interpreter resource quotas. The interpreter still runs inside the host process; module imports, MAZA source-link directives, filesystem, process, native, consent, capsule/persistence and host APIs are excluded from the runtime by a Reaper-owned positive builtin allowlist; only reviewed pure collection, text, numeric and bounded output builtins remain available. This is not an OS process sandbox. The managed-project Debug command remains disabled until a real Studio debug-session service is bound. Do not execute untrusted code and do not treat these quotas as OS process isolation.

The adapter does not follow project/document symlinks and does not accept caller-supplied absolute paths. A selected workspace root is trusted host configuration. The boundary is designed for a single local Studio process, not hostile same-user concurrent filesystem mutation or multi-process coordination.

## Capability truth

| Capability | State in this increment |
|---|---|
| Project list/create/open | Implemented in the local Python reference host adapter |
| Document read/save | Implemented; bounded UTF-8, symlink checks, atomic replacement and optimistic digest conflicts |
| Reaper syntax/type check | Implemented through existing BackendService |
| Restricted source run | Opt-in and per-call confirmed; not an OS sandbox |
| Compiler build service | Not bound |
| Native test discovery/explorer | Not bound |
| New Studio debug-session service | Not bound; the existing DAP subset remains separate |
| Native Windows window/input/display/session services | Not bound |
| DABI64 authenticated IPC / native host provider | Not bound |
| Cloud, LAN, remote collaboration or web API | Not in scope |

The managed-project editor runs source checks off the UI thread and rejects results whose source digest no longer matches the active buffer. The canonical backend and shell `.rpr` files are also bundled in the Python wheel, and CI smoke-tests project creation plus source checking from an installed wheel. The UI must not turn an unbound capability into an enabled action or display synthetic success. Build, test, debugger, target, hardware and desktop session features require their own executable service contracts, adapters and acceptance evidence before their maturity changes.

## Verification

From repository root:

```sh
python -m unittest tests.test_studio_backend tests.test_studio_experience -v
reaper applications/studio_experience/checks.rpr
```

The Python tests cover project creation/opening, strict manifests and entrypoints, duplicate JSON keys, path traversal, absolute paths, symlink denial, non-regular files, UTF-8 and size limits, atomic saves, optimistic conflicts, read-only documents, revision exhaustion, Reaper policy admission/denial, live-buffer language checking and restricted execution gates. The Reaper contract check covers operation admission, capability denial, confirmation, job transitions, stale worker results, evidence envelopes and session validation.

## Remaining production gates

1. Replace the Python compatibility filesystem adapter with a qualified Reaper/Pytyliki host service behind a versioned DABI64 capability contract; preserve the Reaper policy gate already used by this adapter.
2. Add crash-safe project/session persistence and tested migrations; qualify cross-process locking if multiple Studio instances may edit the same workspace.
3. Implement compiler/build graph, test discovery/runner, cancellation and artifact provenance.
4. Unify DAP and the native runtime debugger behind the Studio debug-session service contract.
5. Verify the installed wheel's packaged `.rpr` policy resources and execute the packaged-backend smoke test on all supported Python versions; source-tree and wheel resource parity is now covered by tests.
6. Integrate the services into a production native Windows Studio, then run keyboard, accessibility, high-DPI, reduced-motion and real-target acceptance.
7. Run the full repository verification workflow and independent review before promotion.

This is a real backend foundation with bounded local operations and explicit maturity. It is not represented as the finished full-production Studio until those gates have executable implementations and evidence.
