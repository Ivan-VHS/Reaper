# Jora — final framework architecture

**Registry:** `reaper.jora.framework-catalog.v1`  
**Canonical public families:** exactly six  
**Application factory:** Jora  
**Runtime authority:** Reaper / ДОМ contracts and evidence

## Final six

| Framework | Canonical responsibility | Public boundary |
|---|---|---|
| **Kapsul** | Application composition and packaging | Capability catalogues, dependency closure, manifests, lockfiles and deterministic project composition |
| **ESTROMO** | Workflow and job orchestration | Workflow graphs, bounded queues, task lifecycle, event routing and back-pressure |
| **PZERO** | Security and trust | Default-deny policy, capability grants, provenance, validation, fault containment and release evidence |
| **Odin-Odin** | Neural and model systems | Model/provider contracts, prompt policy, text/image/audio/video/code/multimodal routing and inference jobs |
| **HWGX** | Hardware and media backends | Native/media/accelerator adapters, device lifecycle, explicit permissions and target qualification |
| **Zozo** | Application experience | Application shells, navigation, interaction contracts, diagnostics presentation and accessibility policy |

The canonical IDs are `jora.framework.kapsul.v1`, `jora.framework.estromo.v1`, `jora.framework.pzero.v1`, `jora.framework.odin-odin.v1`, `jora.framework.hwgx.v1` and `jora.framework.zozo.v1`. The machine-readable authority is `frameworks/jora-final-six.v1.json`; the Reaper-native discovery surface is `frameworks/jora_final_six.rpr`.

## Layering and migration rule

Jora remains the application catalogue, naming, composition and generation platform. A generated application is still an independently named product and must not contain the platform name in its product name.

The six families are the only public top-level framework choices. The previous foundation, governance, Banka, RForge and framework-federation modules are not deleted or falsely represented as six implementations already completed. Their useful operations are grouped beneath the six families as internal implementation modules. The legacy 39-entry catalogue and its component subcatalogues remain available through explicitly named compatibility functions. Public discovery returns only the six final families; legacy lookups remain available to prevent data loss during migration.

The C17 framework-suite registry is aligned with the same six public families under ABI v2. Its 120 operation descriptors remain internal implementation contracts grouped beneath Kapsul, ESTROMO, PZERO, HWGX and Zozo; Odin-Odin has no native C17 domain handlers yet. The public C registry therefore also enumerates exactly six families, not a competing 20-entry catalogue. It must not be reported as six fully implemented C17 domain backends.

## Neural generation is one Jora capability family

The following first-party capability IDs are registered in Jora:

- `neural.text.generation`
- `neural.image.generation`
- `neural.audio.generation`
- `neural.video.generation`
- `neural.code.generation`
- `neural.multimodal.generation`

All six bind to Odin-Odin. Media generation also selects HWGX. ESTROMO owns their asynchronous job and event lifecycle; PZERO gates providers, local model paths, data transfer and output publication; Kapsul resolves and locks component dependencies; Zozo exposes the user-facing generation workflow.

A Jora manifest records the framework closure and generation capabilities selected by the application formula. This is a declarative integration contract, not proof that a model or provider is installed. Content Foundry performs read-only local tool discovery and produces an invocation plan only. It does not launch tools, download weights, call hosted APIs, execute generated code or grant device/network permissions. A provider is considered executable only after its adapter, model identity/digest, input/output contract, authorization and conformance tests exist.

## Existing neural backend and integrated applications

Jora brings the two existing model-capable application surfaces into one application catalogue without flattening their different execution models:

- **Content Foundry** (`reaper.apps.content_foundry`) is a Reaper application-suite module. It generates deterministic assets and supports PATH-only discovery plus non-executable local provider plans for text, image, audio/speech, video, code and multimodal tasks.
- **Kontexa** (`kontexa`) remains independently packaged. It uses a user-configured OpenAI-compatible provider for context-aware translation, with HTTPS or explicitly configured loopback transport. Jora does not copy provider secrets or automatically submit source documents.
- **Application Forge** (`reaper.apps.application_forge`) performs offline requirement decomposition, gap analysis and bounded scaffold planning. Its `foundry.local-neural-plan` entry delegates to the Content Foundry local discovery/plan adapter; it does not execute models or call hosted providers.

The Odin-Odin backend group also includes the existing `stdlib/neural_systems.rpr` and `stdlib/neural_contract.rpr` modules. The Reaper Neural Systems contract currently has a bounded reference-runtime slice for dense feed-forward inference and online/batch training. Native AOT, GPU and distributed-training parity are not implied. The neural contract module validates model admission/policy; it does not load weights or launch an accelerator. The separate DAK-owned neural profile catalogue remains under its existing ownership.

The app-level registry is maintained in `reaper/jora_neural_apps.py`; generated projects record selected integrations in `jora.neural-apps.json`. Integration metadata is not a model-execution permission and does not alter the maturity of either application.

## Application binding

Every generated Jora application includes the core families Kapsul, ESTROMO, PZERO and Zozo. Odin-Odin is added when the formula includes a neural generation component or the knowledge graph component. HWGX is added when the formula contains media, speech, image, video or media-generation components. Framework dependencies are resolved deterministically and written to `jora.app.json`, `jora.frameworks.json` and `jora.lock.json`.

This does not alter Jora's existing application maturity gate: specification-only components keep `installable=false` and `executable_capabilities=[]`. No scaffold, framework descriptor, provider discovery result or manifest declaration is implementation evidence.

## Legacy inventories are internal modules, not extra families

All retained implementation inventories now resolve to one of the six stable owner IDs:

- The 60-item language/runtime/module portfolio uses `owner_framework_id` on every record in `frameworks/portfolio.v1.json`.
- The former 39 foundation, governance and Banka records use `framework_registry_legacy_ownership()` in `frameworks/catalog.rpr`; the registry validator requires every owner to be one of the six canonical IDs.
- The 20 RForge experimental profiles use the `legacy_profile_ownership()` mapping in `frameworks/rforge/all.rpr`; their original import facade remains in `frameworks/rforge/legacy_all.v1.rpr`.
- The former 20 C17 namespace IDs/names are accepted as compatibility aliases to five final families; enumeration and statistics expose only six.
- The 10-module family facade and its original source trees are retained as internal implementation references under `frameworks/legacy_family.v1.rpr`.

The proposal catalogue `frameworks/catalog.v1.json` is now explicitly marked as a historical evidence/proposal archive. Its open PR records are not accepted product capabilities and cannot be selected as additional public frameworks.

## Verification gates

- Exactly six unique public framework IDs and slugs.
- No dangling framework dependencies or cycles.
- Every legacy implementation namespace maps to one final family.
- Every neural modality is mapped to Odin-Odin; media modalities also bind HWGX.
- Request and application schemas enumerate the six new capability IDs.
- Content Foundry validates modality and prompt bounds, performs PATH-only provider discovery, and never invokes external commands.
- Reaper parsing/type checking, Python unit tests, native C tests and repository CI remain separate required evidence.
