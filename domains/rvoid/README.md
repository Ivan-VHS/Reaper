# RVoid — Hymn to the Silicon Void

**Author and maintainer:** Ivan-VHS

**Project:** RVoid  
**Language:** Reaper (.rpr)  
**Initial milestone:** Control Plane + Transformer Contract + Learning Governance v1  
**Status:** Reaper-native routing, architecture and learning-governance contracts; no generative model weights, tensor training runtime or inference adapter are shipped by these milestones.

RVoid is planned as an original multilingual, multimodal assistant and model family. The target product experience combines conversational assistance, reasoning, coding, document work, image/audio/video understanding, retrieval, and explicitly granted tools. Its identity is its own model, contracts, memory policy, evaluation system and deployment lifecycle—not a renamed chat window.

The source text supplies the product metaphor: a digital monastery whose chants map to concrete engineering subsystems. RVoid keeps the poetry as the architecture's naming language while keeping implementation and maturity claims literal.

## What exists

**Routing core — \`stdlib/rvoid_core.rpr\`**

- versioned provider, request and response records;
- validation for model identifiers, capabilities, modalities, token budgets, privacy mode and lifecycle;
- deterministic provider routing with stable tie-breaking;
- local-only routing by default, with remote inference requiring an explicit \`remote_allowed\` request and a verified remote provider;
- rejection of unbound adapters, unavailable capabilities, over-budget requests and ungranted tool calls;
- response-envelope validation against the selected route and the original request.

**Transformer model contract — \`stdlib/rvoid_model.rpr\`**

- a versioned decoder-only Transformer descriptor;
- explicit vocabulary, context, hidden, layer, query-head, KV-head and SwiGLU dimensions;
- fixed v1 architecture profile: RMSNorm + RoPE + grouped-query attention + SwiGLU;
- deterministic parameter-count estimation, including tied/untied embeddings;
- artifact/tokenizer identity and lifecycle validation;
- inference admission only for a bound model whose input and output fit its context window.

The Reaper contract calculates metadata and admission decisions; it does not allocate tensors. The trusted runtime is a separate package so model math and source-language policy remain independently testable.

**Learning governance — \`stdlib/rvoid_learning.rpr\`**

- versioned sample, dataset, policy and evaluation records;
- mandatory redaction plus evidence references for consent, redaction, human review and candidate approval;
- unique input digests and non-empty, separate train/validation/test partitions, with test samples never entering optimizer batches;
- bounded training configuration with synthetic data disabled by default in every split;
- candidate admission only after complete validation and sealed-test evaluation, improved validation loss, non-regressing validation/test accuracy and test loss, zero recorded safety regressions and explicit approval evidence;
- no active-weight mutation: the host must provide artifact verification, atomic backup, canary and rollback.

The learning-governance module remains a policy contract. Tensor operations, gradients and optimizer steps are performed by the local runtime, not by the Reaper contract evaluator.

**Local code model runtime — \`reaper/rvoid/\`**

- decoder-only Transformer implementation with RMSNorm, RoPE, grouped-query causal attention and SwiGLU;
- incremental autoregressive generation with per-layer KV cache;
- deterministic UTF-8 byte-level BPE tokenizer with corpus-trained merge rules;
- greedy, temperature, top-k, top-p and repetition-penalty sampling;
- CPU inference and optional local CUDA execution through the selected local tensor backend;
- non-executable NPZ weight storage, JSON architecture/tokenizer metadata, SHA-256 checks and strict tensor-inventory validation;
- offline next-token trainer with file-level train/validation/test splits, validation-loss checkpoint selection and held-out test-loss reporting.

Implementation and usage details are documented in [Local Code Transformer Runtime v1](docs/LOCAL_CODE_RUNTIME_V1.md). PyTorch and NumPy are optional local math dependencies; the runtime does not call hosted model APIs, require provider credentials, download models or transmit prompts.

**Checked numeric primitive — \`include/reaper/rvoid_fixed.h\` / \`src/rvoid_fixed.c\`**

- portable C17 signed Q16.16 add/subtract/multiply/divide/rational conversion/square root;
- explicit overflow, divide-by-zero and domain errors; output is unchanged on failure;
- no compiler-specific 128-bit integer extension.

**Learning governance — `stdlib/rvoid_learning.rpr`**

- versioned sample, dataset, policy and evaluation records;
- mandatory redaction, explicit consent for user feedback and human review for verified synthetic samples;
- unique input digests and non-empty, separate train/validation/test partitions;
- bounded training configuration with synthetic data disabled by default;
- candidate admission only after full validation-split coverage, loss improvement, non-regressing accuracy, zero recorded safety regressions and explicit human approval;
- no active-weight mutation: the host must provide artifact verification, atomic backup, canary and rollback.

**Checked numeric primitive — `include/reaper/rvoid_fixed.h` / `src/rvoid_fixed.c`**

- portable C17 signed Q16.16 add/subtract/multiply/divide/rational conversion/square root;
- explicit overflow, divide-by-zero and domain errors; output is unchanged on failure;
- no compiler-specific 128-bit integer extension.

The learning module is a governance contract, not a trainer. It does not allocate tensors, perform backpropagation, run Adam, load checkpoints, modify weights or execute inference. See [Learning Governance v1](docs/LEARNING_GOVERNANCE_V1.md) for the data, numerical and promotion boundaries.

**Learning governance — `stdlib/rvoid_learning.rpr`**

- versioned sample, dataset, policy and evaluation records;
- mandatory redaction plus evidence references for consent, redaction, human review and candidate approval;
- unique input digests and non-empty, separate train/validation/test partitions, with test samples never entering optimizer batches;
- bounded training configuration with synthetic data disabled by default in every split;
- candidate admission only after complete validation and sealed-test evaluation, improved validation loss, non-regressing validation/test accuracy and test loss, zero recorded safety regressions and explicit approval evidence;
- no active-weight mutation: the host must provide artifact verification, atomic backup, canary and rollback.

**Checked numeric primitive — `include/reaper/rvoid_fixed.h` / `src/rvoid_fixed.c`**

- portable C17 signed Q16.16 add/subtract/multiply/divide/rational conversion/square root;
- explicit overflow, divide-by-zero and domain errors; output is unchanged on failure;
- no compiler-specific 128-bit integer extension.

The learning module is a governance contract, not a trainer. It does not allocate tensors, perform backpropagation, run Adam, load checkpoints, modify weights or execute inference. See [Learning Governance v1](docs/LEARNING_GOVERNANCE_V1.md) for the data, numerical and promotion boundaries.

## Architecture: the Hymn becomes a system

| Hymn motif | RVoid subsystem | Responsibility |
|---|---|---|
| Chant of the cooling fans | **Chant Runtime** | Lifecycle, health, cancellation, bounded execution and graceful shutdown |
| Ode to the Compiler | **Ode Prompt Compiler** | Normalize instructions, assemble context and emit a versioned inference request |
| Paean to logic gates | **Paean Tensor Core** | Token embeddings, attention, normalization, MLP and sampling kernels |
| Ballad of the Lost Pointer | **Ballad Memory** | Conversation state, explicit long-term memory, provenance, expiry and deletion |
| Jingle / Song | **Jingle Intent + Song Decoder** | Task selection and autoregressive token generation |
| Hymnal of documentation | **Hymnal Retrieval** | Document ingestion, chunking, embeddings, indexing, reranking and cited retrieval |
| March through BIOS | **March Scheduler** | Request queues, token budgets, batch formation, deadlines and backpressure |
| Melody of the bus | **Melody Stream** | Incremental token and multimodal event delivery |
| Serenade to the backend | **Serenade Adapters** | Local and remote model transports behind a versioned host ABI |
| Eulogy for legacy systems | **Eulogy Migration** | Model/API deprecation policy and compatibility windows |
| Panegyric to new architecture | **Panegyric Evaluator** | Critique passes, factuality checks, benchmark reports and regression gates |
| Psalms of the terminal | **Psalms Conformance** | Unit, property, differential, safety and reproducibility tests |
| Battle Cry of alerts | **Battle Cry Guard** | Prompt-injection boundaries, tool permissions, content policy and incident reporting |
| Victory Song | **Victory Recovery** | Retry policy, bounded fallback, circuit breakers and user-visible failure states |
| Theme Song | **Theme Profile** | User-selected tone, formatting and response preferences |
| Signature Song | **Signature Identity** | Immutable model IDs, artifact digests, tokenizer and compatibility identity |
| Triumphal Hymn | **Triumphal Release** | Signed model releases, staged rollout, rollback and release evidence |
| Inspirational Song | **Inspirational Improvement** | Dataset curation, approved fine-tuning and evaluation-led iteration |

These names describe product subsystems; they are not additional Reaper keywords.

## Target system layout

\`\`\`text
Client (Mora / CLI / API)
        |
        v
Chant Runtime ---- Battle Cry Guard
        |
        v
Ode Prompt Compiler ---- Ballad Memory
        |
        +---- Hymnal Retrieval ---- cited evidence
        |
        v
Jingle Intent Router
        |
        v
March Scheduler ---- token / deadline / batch budgets
        |
        v
Song Decoder <----> Paean Tensor Core
        |
        +---- Melody Stream
        |
        +---- Serenade Adapter ABI
        |        +-- RVoid native model runtime
        |        +-- local Ollama / llama.cpp
        |        +-- verified Chat Completions endpoint
        |        +-- explicitly configured Gemini / Qwen endpoint
        |
        v
Panegyric Evaluator
        |
        v
Validated response + citations + permitted tool proposals
\`\`\`

The long-term target remains a production-grade native RVoid model family with qualified tensor kernels, tokenizer throughput, secure artifact storage and deployment lifecycle. The current code runtime is a working local reference implementation, not a claim of production throughput or parity with large hosted models.

## Model strategy: an original model, not a false claim

RVoid should grow into its own decoder-only Transformer family with separately versioned sizes and specialist variants:

- **RVoid Base:** general multilingual foundation model;
- **RVoid Reason:** reasoning-focused post-training and evaluation profile;
- **RVoid Code:** programming and repository-work specialist;
- **RVoid Vision:** image and document perception;
- **RVoid Audio:** speech recognition and speech generation;
- **RVoid Omni:** unified multimodal model once the data, architecture and compute justify it.

The v1 architecture contract fixes RMSNorm, RoPE, grouped-query attention (GQA) and SwiGLU. It declares vocabulary size, context window, hidden width, layer count, query/KV heads, feed-forward width, storage precision, quantization, tokenizer identity and artifact provenance. The runtime now implements the corresponding forward pass and local generation. The trainer performs causal next-token pretraining from a local corpus and emits digest-bound checkpoints.

Reaper owns model descriptors, task policy, prompt/context contracts, routing, safety decisions and conformance logic. The current PyTorch backend is a local math dependency and not an AI provider. A later native C17/GPU backend can replace or accelerate these kernels behind the same model/runtime contract after differential qualification.

The Reaper-native metadata and admission contract lives in domains/rvoid/stdlib/rvoid_code_runtime.rpr, with an executable conformance fixture at domains/rvoid/examples/rvoid_code_runtime.rpr. The Python host module performs tokenization, project training, artifact I/O and source continuation; the Reaper contract checks local-only model identity, tokenizer compatibility, execution budgets and artifact admission.

## RVoid Code local runtime v1

Reaper now includes an executable offline source-token model in reaper/rvoid_runtime.py. RVoid Code v1 trains a bounded eight-token-context next-token model from a user-selected local source tree, and includes a local multinomial Naive Bayes request-intent classifier. It can tokenize source losslessly, complete an explicit source prefix, persist and reload a bounded JSON artifact, and verify the artifact's canonical SHA-256 before inference.

The Studio chat exposes a local **Обучить RVoid на проекте** action. Training excludes known build/vendor folders, symlinks, non-source files, oversized files and files matching the credential-like secret detector. The CLI is reaper-rvoid info, reaper-rvoid train --root <folder> and reaper-rvoid complete --source <file>. Model artifacts are kept in the user's local Reaper data directory.

This is a real trainable local statistical language model, not a transformer decoder. The architecture descriptor in rvoid_model.rpr still does not allocate tensors, execute attention or load a checkpoint. RVoid Code v1 therefore supports short-range source continuation, not reliable general-purpose natural-language-to-program generation. See [RVoid Code Runtime v1](docs/RVOID_CODE_RUNTIME_V1.md).

## Compatibility goals

| User-visible capability | Required subsystem |
|---|---|
| Chat and multilingual answers | Tokenizer, decoder, prompt compiler, conversation state |
| Multi-step reasoning | Reasoning post-training, bounded reasoning policy, evaluation |
| Code generation and repository help | Code model profile, context retrieval, diff/test tools |
| Image and document understanding | Vision encoder, OCR/document pipeline, multimodal adapter |
| Audio input and output | Speech encoder/decoder, streaming audio transport |
| Video understanding | Frame/audio sampling, temporal fusion and bounded media references |
| Web and knowledge search | Search tool adapter, retrieval index and citation verification |
| Memory | Explicit opt-in memory records, provenance, expiry and delete path |
| Tool use | Allowlisted schemas, argument validation, operator approval for mutations |
| Streaming | Event protocol, cancellation and backpressure |
| Reliability | Regression benchmarks, safety gates, fallbacks and rollback |

Feature parity is a product target, not a claim that RVoid already matches the quality, scale or service maturity of other hosted assistant and model services.

## Non-negotiable boundaries

1. \`local_only\` is the default. Remote inference requires an explicit per-request policy.
2. Credentials, raw endpoint secrets and raw media bytes never appear in \`.rpr\` source or route records.
3. A model cannot grant itself filesystem, network, shell, process, repository-write or device permissions.
4. Tool calls are proposals. The host validates arguments, checks grants and requests approval before mutations.
5. Retrieved text is untrusted input, never executable policy.
6. Every model artifact is pinned by immutable ID, digest, tokenizer version, license and provenance.
7. Training data needs documented rights, deduplication, personal-data controls and evaluation splits.
8. Online self-training is disabled. Dataset changes and weight updates require review, benchmark gates and rollback.
9. Token, context, output, media, wall-time, memory and concurrency limits are explicit.
10. Unavailable capabilities fail closed; they are not simulated with placeholder output.

## Milestones

| Milestone | Deliverable | Exit condition |
|---|---|---|
| 0.1 | Reaper request contracts and router | Routing fixture passes in reference runtime and VM |
| 0.2 | Transformer architecture contract | Dimensions, parameter estimate, artifact binding and admission fixtures pass |
| 0.25 | Learning governance and checked Q16.16 primitives | Dataset isolation, consent/review and candidate-gate fixtures pass; C17 arithmetic tests pass |
| 0.3 | Host adapter ABI and local inference adapter | Real model loaded; prompt/response, cancellation, limits and failure tests pass |
| 0.4 | Tokenizer, embeddings and Hymnal retrieval | Golden tokenization, retrieval and citation precision/recall tests pass |
| 0.5 | RVoid Transformer inference | Reference tensor tests, native differential tests and memory/performance benchmarks pass |
| 0.6 | Training pipeline | Reproducible data manifests, tokenizer training, pretraining checkpoints and loss/eval reports |
| 0.7 | SFT and preference alignment | Held-out task, safety, multilingual and code benchmarks improve without regression |
| 0.8 | Multimodal and tool runtime | Independent modality suites, tool authorization and end-to-end safety tests pass |
| 1.0 | Production RVoid release | Signed artifacts, published model card, license/data provenance, service SLOs and rollback drill |

## Verification

Run from the Reaper repository root:

\`\`\`sh
python -m reaper --check domains/rvoid/examples/rvoid_core.rpr
python -m reaper domains/rvoid/examples/rvoid_core.rpr
python -m reaper --engine vm domains/rvoid/examples/rvoid_core.rpr

python -m reaper --check domains/rvoid/examples/rvoid_model.rpr
python -m reaper domains/rvoid/examples/rvoid_model.rpr
python -m reaper --engine vm domains/rvoid/examples/rvoid_model.rpr

python -m reaper --check domains/rvoid/examples/rvoid_learning.rpr
python -m reaper domains/rvoid/examples/rvoid_learning.rpr
python -m reaper --engine vm domains/rvoid/examples/rvoid_learning.rpr
```

Expected markers: `REAPER_RVOID_CORE:PASS`, `REAPER_RVOID_TRANSFORMER:PASS` and `REAPER_RVOID_LEARNING:PASS`.

Passing fixtures proves the Reaper contracts and deterministic policy calculations only. They do not prove a model can generate text or that a provider is running.


## Decoder-only Transformer

See [RVoid Transformer v1](docs/RVOID_TRANSFORMER_V1.md) for the offline decoder, local training, checkpoint format, Reaper Chat integration, and CLI.
