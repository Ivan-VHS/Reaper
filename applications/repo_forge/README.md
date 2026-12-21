# REPO//FORGE 24X

Five local-first developer tools with a shared Reaper policy layer.

| Application | Purpose | Policy module |
|---|---|---|
| ATLAS | Knowledge graph, navigation, snapshots and exports | `rpr/atlas.rpr` |
| DOCS DOCTOR | Markdown, link, anchor and orphan-page verification | `rpr/docs_doctor.rpr` |
| PROOFBENCH | Bounded snippet policy and execution admission | `rpr/proofbench.rpr` |
| PATHWAY | Learning routes, progress, quizzes and review cards | `rpr/pathway.rpr` |
| RELEASE BENCH | SemVer, pre-flight evidence and release-readiness policy | `rpr/release_bench.rpr` |

Each application has 24 operations and 24 configuration fields. The five Reaper modules export 120 policy functions in total. `rpr/checks.rpr` carries 24 representative conformance scenarios.

## Boundaries

- Reaper owns application policy and orchestration contracts.
- The browser UI remains HTML/CSS/JavaScript and is delivered in the REPO//FORGE 24X runnable bundle.
- A separate bounded C17 registry/validation implementation and native test are included in that bundle; the Reaper modules do not claim to replace or compile the browser runtime.
- No GitHub release, tag, merge, network request, project build or external command is triggered by these policy modules.
- PROOFBENCH policies require an explicit finite time budget and deny ambient network/DOM access.

## Verification

Run the existing Reaper test environment with:

```sh
python -m unittest tests.test_repo_forge_manifest tests.test_repo_forge_policy
```

The policy module test uses the repository's `reaper.Interpreter`; the manifest test checks the five application modules and their 24-function contract. The C17 registry is compiled and tested separately with the strict command in the runnable REPO//FORGE package README.
