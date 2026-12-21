# Biomimetic Polyglot Language Fabric v1

**Status:** implemented bounded intake metadata, a 26-feature OmniCore export, a local Reaper-MLP advisor, offline supervised training hooks, and independent evidence corroboration. Production model weights and foreign-language execution adapters are not shipped by this change.

## 1. Purpose and limits

This layer connects the existing VHS Language Fabric registry, OmniCore's read-only source analysis, and Reaper's deterministic dense-neural runtime. It is an evidence-ranking aid for repositories that contain multiple source languages and domain DSLs.

It does not create a universal parser, translate arbitrary programs, claim that every catalogue entry has a compiler, or authorize foreign code execution. Existing language grammars and repository ownership remain authoritative.

The language catalogue currently contains 29 profiles. The C17 task gate and OmniCore now recognize those profiles plus repository-owned DSL identities and the additional source families already observed by OmniCore. Recognition is not equivalent to parser, semantic, backend, adapter, or runtime support.

## 2. Two biological operating loops

The supplied fly morphology and flight description is used as an engineering analogy, not as a literal biological implementation.

### Larval intake — slow, bounded evidence accumulation

| Biological reference | Software responsibility |
|---|---|
| Segmented, tapered larval body | Process a repository as bounded file segments; preserve each file's source identity and spans. |
| Mouth hooks and cephalopharyngeal skeleton | Lexical and parser frontends extract declarations, calls, control-flow and type-shaped evidence without rewriting source. |
| Creeping pads and peristaltic movement | Incremental, ordered progress through files and source regions under explicit work budgets. |
| Anterior and posterior spiracles | Independent context probes: file-level signals (extension, BOM/shebang, syntax header) and project-level signals (repository profile, build manifest, grammar and dependency metadata). |
| Hydrostatic skeleton | Shared byte, file, node and step budgets bound analysis work; no foreign program is executed to discover its behavior. |
| Tracheal trunks | Source maps, import relations and the evidence graph distribute context to parser, semantic and adapter checks. |
| Digestive system and fat body | Normalize observations into feature vectors and a content-hash evidence journal; retain provenance and avoid storing raw source as model memory. |

OmniCore keeps its current bounded scanner limits and read-only policy. Python source uses the standard AST; an installed compatible Tree-sitter grammar may be used for selected languages; otherwise the structural fallback preserves uncertainty and opaque regions rather than inventing a complete parse.

### Adult flight — fast advice with stabilizing feedback

| Biological reference | Software responsibility |
|---|---|
| Indirect asynchronous flight muscles and elastic thorax | A small, local inference pass ranks the already bounded candidate profile set without rescanning the entire repository. |
| Direct flight muscles at each wing base | Repository-specific adapters keep their own grammar, diagnostics, source maps, ABI and capability boundaries. |
| Leading-edge vortex and changing wing angle | Multiple weak structural features are combined into one model input vector; no single token or file extension is treated as semantic proof. |
| Counter-phase halteres and Coriolis sensing | Three independent evidence channels — extension/profile, project manifest, and parser/syntax result — corroborate or veto the model's suggestion. |
| Rapid corrective wing control | On disagreement, low score, small top-two margin, malformed input or missing evidence the advisor abstains. It never auto-corrects source or grants execution. |

## 3. Neural feature contract

OmniCore exports the same ordered, normalized 26-element vector for every analyzed source file:

1. known source profile;
2. Python AST parser;
3. Tree-sitter parser;
4. structural parser;
5. other parser;
6. opaque recovery;
7. test fixture;
8. function declaration density;
9. type declaration density;
10. binding declaration density;
11. import declaration density;
12. branch density;
13. loop density;
14. call density;
15. async/await evidence;
16. ownership/borrowing evidence;
17. algebraic-type evidence;
18. error-value evidence;
19. pipeline-composition evidence;
20. resource-scope evidence;
21. I/O-effect evidence;
22. memory-management evidence;
23. metaprogramming evidence;
24. contract evidence;
25. symbol density;
26. source-size ratio.

The machine-readable contract is `language-fabric/v1/neural-language-features.v1.schema.json`. The exported report entry is tagged `vhs.neural-language-features.v1` and `advisory_model_input_only`. Values are normalized to [0, 1]; they are observations, not probabilities or labels.

## 4. Reaper neural advisor

`stdlib/language_profile_advisor.rpr` wraps the existing `stdlib/neural_systems.rpr` dense MLP. The advisor accepts:
- a validated Reaper neural contract;
- a local dense model whose input width is exactly 26;
- an explicit ordered list of 2–64 candidate profile IDs;
- a caller-calibrated score floor and top-two margin.

The advisor returns one of:
- `SUGGEST` — a candidate with a sufficient score and margin, explicitly marked `human_review_required`;
- `ABSTAIN` — low score, ambiguous margin, or insufficient independent evidence;
- `ERR` — invalid model, contract, candidate list, feature vector or budget.

`corroborate_profile` accepts the file extension/profile signal, project-manifest signal and parser/syntax signal. At least two non-empty signals must agree with the candidate; any contradiction vetoes it. A corroborated outcome is `REVIEW`, with `execution_not_authorized` explicitly attached.

The module also exposes `train_profile_model` for deterministic, local, offline batch training using labelled feature vectors. It requires an `offline_batch` Reaper neural contract, one-hot labels aligned to the caller's candidate order, the exact feature width, and sample/epoch limits. The returned model still requires a held-out corpus, calibration, differential parser tests, and language-specific conformance before use.

**No production-trained language classifier weights are included.** The example uses deterministic fixture weights only to test the MLP boundary, ranking, training contract, abstention and evidence veto. It does not demonstrate accuracy on real-world code. A production model needs a licensed, provenance-tracked and balanced corpus for every intended language and version, including malformed and adversarial fixtures. Confidence thresholds must be calibrated on held-out projects, not selected to make the example pass.

## 5. Repository and language boundaries

| Repository surface | Identity / routing | Boundary |
|---|---|---|
| Reaper | `.rpr`; `.ka`, `.most`, `.most-uk`, `.rclass`, `.rflow` use Reaper semantics | Reaper owns language semantics, analysis, IR and the MLP advisor. |
| Pytyliki | `.ptl` | Pytyliki retains native-mechanism and host-supervision ownership. |
| OPlague | `.opl`, `.oplag` | Inspection and evidence workflows remain read-only. |
| VentuSample | `.vnt`, `.vas` | Offline audio and DSP semantics stay with VentuSample; no Reaper-side DSP replacement is implied. |
| DAK | Reaper policy plus Pytyliki native/OS boundaries | No language import grants boot, kernel, device or host capabilities. |
| Ynifed | `.yni` declarative records | Recognized as a domain identity, not promoted to a fifth compiler-federation language. |
| Kaskad | Mathematical and symbolic research material | Preserve notation, proof provenance and independent mathematical ownership; no runtime or ABI dependency is introduced. |
| MEMENTO | Archive/record data and Reaper contracts | Data provenance is retained; archive records are not treated as executable language modules. |

The C17 task gate rejects a changed recognized source file when its language ID is absent from `selected_languages`. Header `.h` remains ambiguous and is accepted only when C or C++20 is selected. The task gate is a language-inventory guard, not a compiler or runtime verifier.

## 6. Readiness ladder

| Level | Evidence required | Meaning |
|---|---|---|
| Catalogued | Stable ID, aliases and extension metadata | Identity can be recorded. |
| Profiled | Version, grammar/runtime provenance and repository owner | Adapter work can be planned. |
| Parsed | Versioned parser, source spans and negative/malformed fixtures | Syntax structure is known for the declared subset. |
| Semantically checked | Types, effects, ownership and error rules | Supported semantics are explicit. |
| Lowered | Verified VHS-IR/source maps | Cross-language interchange is admissible for that subset. |
| Compiled | Compatible backend and ABI evidence | Artifact generation is implemented. |
| Sandboxed | Capability, budget and isolation tests | Execution is constrained. |
| Conformance verified | Positive, negative, boundary, differential and reproducibility evidence | The precise adapter/version/subset may be promoted. |

Unknown or unsupported constructs stay opaque or fail closed. Foreign execution remains denied unless the existing Language Fabric execution predicates are satisfied: verified adapter, compatible runtime, explicit consent, granted capabilities and valid resource budgets.

## 7. Verification

The Reaper verification suite runs `examples/language_profile_advisor.rpr`. C17 tests exercise each recognized VHS/domain extension in both accepted and undeclared-language cases. Python tests verify OmniCore extension intake, feature-vector width, normalization and stable feature order.

These tests validate the contracts and boundaries. They do not certify every language parser, production model accuracy, sandbox isolation, foreign compilation or cross-language semantic equivalence.
