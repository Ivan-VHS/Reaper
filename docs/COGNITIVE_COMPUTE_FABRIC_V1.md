# Ivan-VHS Cognitive Compute Fabric v1

**Canonical owner:** Reaper  
**GitHub action boundary:** SAM  
**Hardware boundary:** DAK / Pytyliki  
**Status:** portfolio architecture; one optional Triton client implementation is in this PR. Provider maturity remains repository-specific.

## 1. Purpose

This document adapts the supplied ChatGPT + NVIDIA architecture to the actual Ivan-VHS repositories. It defines one cognitive orchestration layer and several bounded compute providers. It does not copy every NVIDIA SDK into every application or claim that a model server, GPU driver or model is installed merely because a client or contract exists.

The architecture keeps four concerns distinct:

1. Cognitive control: parse intent, plan bounded work, validate tool contracts, synthesize evidence and retain source-linked decisions.
2. Deterministic execution: state machines, authorization, budgets, retries, checkpoints, idempotency and external side effects belong to ordinary code, not model-generated prose.
3. Compute providers: CPU reference implementations remain available; NVIDIA acceleration is optional and explicitly configured.
4. Domain authority: each repository remains authoritative for its own product data, simulation, proofs, audio, media and OS state.

## 2. Canonical topology

~~~text
User / Native Application / GitHub Event
                |
                v
       Reaper Orchestration Core
  intent -> typed plan -> policy/effects
       |       budgets/checkpoints
       |       guardrails/evidence
       |
       +-------------------------------+
       |                               |
       v                               v
 Reaper local/CPU paths         Explicit model providers
 (reference + native)           Triton Generate / NIM / APIs
       |                               |
       +---------------+---------------+
                       |
                       v
            Domain-owned adapters
      DAK / Pytyliki / OPlague / DIND
      Noi / Potreby / VentuSample / etc.
                       |
                       v
              Evidence + receipts
                       |
             +---------+---------+
             |                   |
             v                   v
      Reaper synthesis       SAM GitHub actuator
                             (PR merge gate only)
~~~

Reaper owns request semantics, typed planning, capability admission and shared orchestration. The executor owns control flow and validates every result. A provider response is untrusted data, not an instruction to run code or change permissions.

SAM remains the only production GitHub auto-merge actuator in the portfolio. It checks human review, required status checks, branch protection and idempotency; it does not become a general deployment or agent-execution service.

## 3. NVIDIA technology selection

| NVIDIA component | Portfolio role | Adoption rule |
|---|---|---|
| CUDA Toolkit | Optional native compute implementation for a measured NVIDIA workload | Discover/install/configure explicitly; never a required dependency of a CPU-only build. |
| cuDNN | Deep-learning operator library used by a selected model runtime | Add only when a real model path consumes it. |
| TensorRT | Optimize a supported model for a target GPU | Pin the model, engine build options and target compatibility evidence. |
| TensorRT-LLM | LLM inference runtime/backend | Keep behind a provider boundary; qualify supported model architecture, GPU, precision and runtime combination. |
| Triton Inference Server | Versioned model-serving process | Reaper is an HTTP client; deployment, model repository and server lifecycle remain operator-owned. |
| NeMo Framework | Model training/fine-tuning and evaluation | Optional offline training workstream; no training occurs inside application real-time loops. |
| NeMo Guardrails | Programmable input/output/tool guardrails | Additional layer, not a replacement for Reaper capability checks or domain validation. |
| RAPIDS / cuDF | GPU ETL and large tabular preprocessing | Use only when profiling establishes a CPU preprocessing bottleneck and data fits the declared memory budget. |
| cuVS | GPU vector search / clustering | Use only for a measured retrieval workload; preserve a CPU-compatible retrieval contract. |
| Nsight Systems / Compute | Developer profiling and kernel analysis | Optional developer tools; benchmark results must record hardware, driver, tool and workload. |
| NGC / model cards | Container and model distribution | Pin versions and audit the exact container/model license and distribution terms. |

“Free”, “open source” and “open weight” are not interchangeable. The license, supported GPU, distribution conditions and production-use terms must be reviewed for each exact component and model. This portfolio does not assume every NVIDIA-hosted service or model is free for production.

## 4. Repository ownership map

| Repository | Owns in this fabric | NVIDIA / AI boundary |
|---|---|---|
| **Reaper** | Canonical Reaper language semantics, typed plans, policy, capability admission and cross-domain orchestration | Hosts the optional Triton Generate client; keeps CPU reference behavior independent. |
| **SAM** | GitHub PR eligibility, queue planning, audit receipts, reconciliation and the one auto-merge actuator | No model-driven merge authority, branch-protection bypass or general GPU runtime. |
| **DAK** | Duck OS, system lifecycle and trusted native device/provider execution | Existing Vulkan and Windows D3D12 hardware path; CUDA is not yet claimed by that backend. |
| **Pytyliki** | Bounded native C11 mechanisms, ABI services and resource evidence | Native capacity/VRAM mechanisms; software VRAM is not a physical CUDA device. |
| **OPlague** | Read-only device/package evidence and its GPU target catalog | Telemetry/catalog validation is not driver control or hardware authorization. |
| **Builder-UPT** | Local build graph, toolchain inventory, approved build execution and artifact receipts | CUDA compiler integration must use an explicitly selected, locally installed toolchain; no silent downloads or privileged setup. |
| **DIND** | Reaper-native creative production plans, asset manifests and host-provider dispatch | Model/renderer calls require explicit providers; a valid plan is not a completed render. |
| **Noi** | Offline-first video playback and visual look-development workbench | Optional image/video acceleration or local inference must remain separately detectable; absent models never block playback. |
| **Potreby** | Native fighting-game simulation, deterministic eight-cell round plans and presentation | Existing opt-in OpenAI/NIM-compatible client and Nsight profile are advisory only; they never affect combat state or replay truth. |
| **VentuSample** | Offline audio/DSP, sample generation, rendering and workstation behavior | Neural/model-assisted work stays outside real-time audio callbacks; CPU/offline rendering remains available. |
| **Kaskad** | Mathematical definitions, proofs, claims, citations and epistemic status | Models may assist navigation/report preparation; generated text or GPU experiments are not mathematical proof. |
| **Kungen** | Karate handbook, curriculum, editorial provenance and safety governance | Documentation tooling only; no artificial Reaper/NVIDIA runtime dependency. |

This table is an ownership map, not evidence that every provider is implemented. Local repository contracts, build files and passing tests remain authoritative.

## 5. Runtime contracts and safety

- A model call occurs only through an explicitly constructed provider and an explicit method call. Importing Reaper does not open a socket.
- Remote non-loopback Triton endpoints require HTTPS. Embedded URL credentials, query strings and fragments are rejected. Redirects are disabled.
- Model names, model versions, generation parameters, prompt size, response size and request time are bounded and validated.
- Provider outputs must match the request identifier and configured model identity before entering synthesis.
- The current adapter does not support SSE streaming, automatic retries, model downloads, server provisioning or engine building.
- No model output is executed as Reaper source, shell code, a GitHub action, a driver command or a privileged OS request.
- Sensitive external data requires a separate data-classification and export approval. Local-first remains the default.
- Checkpoints, idempotency keys, compensating actions and audit receipts belong to deterministic executors. A model may propose a plan; code enforces it.
- Every provider needs timeouts, bounded queues, cancellation behavior, error classes and a tested fallback route. A fallback is not claimed until the receiving repository has tested it.
- Hardware telemetry is evidence only. A model cannot request MMIO, DMA, IRQ, reset, firmware, driver, device or host-configuration effects directly.

## 6. Observability and evaluation

Record only non-secret operational evidence: provider ID, model ID/version, policy version, request correlation ID, elapsed time, token/response sizes where available, status/error class, target profile and check revision. Never log bearer tokens, full prompts, private payloads or raw secrets.

Evaluate orchestration quality separately from throughput:

- task completion against an executable domain check;
- plan/tool contract validity and denied-action behavior;
- p50/p95/p99 latency by planning, provider and executor stage;
- CPU/GPU memory pressure, queue wait and timeout rates;
- CPU fallback correctness and deterministic replay where relevant;
- quality regressions across model, precision, prompt or provider revisions.

A faster model is not an improvement if it weakens domain correctness, reproducibility or safety.

## 7. Implementation sequence

1. Reaper Triton HTTP Generate client and isolated unit tests — added on branch feat/nvidia-triton-inference-adapter-v1; GitHub CI evidence is pending.
2. Reconcile provider routing with existing CPU/native GPU routes; do not duplicate the existing Reaper native GPU router.
3. Qualify DAK optional CUDA as a separate backend only after a real build, device enumeration and CPU-validated compute tests exist.
4. Keep Pytyliki and OPlague as distinct native-capacity and read-only evidence providers.
5. Reuse Potreby's existing NIM client contract rather than replacing it with Reaper's Triton protocol.
6. Connect DIND, Noi and VentuSample only at their explicit provider boundaries and preserve offline/real-time constraints.
7. Let Builder-UPT inventory pinned local SDKs and reproducible build steps; never auto-install a driver or toolkit.
8. Keep Kaskad and Kungen out of mandatory runtime dependencies.

Every increment requires focused implementation, negative/boundary tests, repository-native CI and an honest maturity update. This version does not declare all eight steps complete.

## 8. Current evidence and non-claims

- Reaper already has a CPU reference neural engine, a bounded compute-fabric foundation, GPU device routing policy and read-only OPlague telemetry ingestion.
- DAK already has Vulkan and Windows D3D12 hardware compute targets with CI coverage.
- Pytyliki and OPlague already have software-GPU/VRAM and device-catalog evidence paths.
- Potreby already documents an opt-in native OpenAI/NIM-compatible integration with a strict non-authoritative AI boundary.
- The new Reaper Triton client is a client implementation only. It does not prove a live Triton server, a loaded TensorRT-LLM engine, a compatible model, an NVIDIA GPU or production serving readiness.

## 9. References

- Triton HTTP Generate extension: https://github.com/triton-inference-server/server/blob/main/docs/protocol/extension_generate.md
- Triton health and server quickstart: https://github.com/triton-inference-server/server/blob/main/docs/getting_started/quickstart.md
- TensorRT-LLM: https://github.com/NVIDIA/TensorRT-LLM
- NVIDIA NeMo Guardrails: https://github.com/NVIDIA-NeMo/Guardrails
- Reaper compute contract: REAPER_COMPUTE_FABRIC_V1.md
- Reaper neural contract: NEURAL_SYSTEMS_CONTRACT_V1.md
- Potreby NVIDIA/OpenAI integration: https://github.com/Ivan-VHS/Potreby/blob/main/docs/NVIDIA_OPENAI_INTEGRATION.md
