# RVoid Neural Fabric v1

## Purpose

Reaper exposes one versioned model-routing surface for several specialist neural backends. Application logic and admission policy remain Reaper (.rpr). Tensor math and media-specific inference execute in separately qualified user-space runtimes.

## Backend families

| Backend | Tasks | Maturity boundary |
|---|---|---|
| `rvoid_native` | Chat, reasoning, coding, summarization | Decoder-only Transformer runtime exists; locally installed, verified weights are required. |
| `imageforge_local` | Text/image-to-image, inpainting, outpainting, ControlNet, upscaling | Reaper ImageForge runtime exists; operator-installed Diffusers models are required. |
| `comfyui_local` | Image/video/animation workflows | Versioned local host adapter and a valid API workflow are required. |
| `whisper_local` | Audio transcription | Adapter and locally installed model weights are required. |
| `sam_local` | Segmentation and tracking | Adapter and locally installed model weights are required. |
| `onnxruntime_local` | Qualified classification, embeddings and reranking models | A separately qualified runtime/backend is required. |

The catalog is a capability vocabulary, not a claim that every listed backend is already executable.

## RVoid text service

Run an already-installed checkpoint locally:

```sh
python -m reaper.rvoid.server --model /absolute/path/to/checkpoint --model-id rvoid-code-local --device cpu
```

The service exposes `GET /v1/health`, `GET /v1/models` and `POST /v1/generate` on `127.0.0.1:8766`. It refuses non-loopback binding, accepts no model path or tool request from clients, enforces request/context/output bounds, serializes inference, and reports the checkpoint SHA-256. It never downloads weights or contacts a hosted model API.

Request schema: `rvoid.local-inference-request.v1`. Result schema: `rvoid.local-inference-result.v1`. The result reports `safety_state=not_evaluated`; downstream applications must apply their own safety, factuality and review gates.

## Duck OS boundary

`rvoid_fabric.rpr` can compile the `dak.neural-inference-request.v2` envelope and a DABI64 IPC action for `svc.neural.inference`. DAK resolves the model ID to a verified model-store binding and enforces process and resource policy. This is a host-action contract, not a kernel inference call or proof of an active Duck service.

## Model artifact policy

- RVoid checkpoint format is JSON metadata + NPZ tensors; pickle loading is disabled.
- The model loader verifies the weights and tokenizer SHA-256 and exact tensor inventory.
- No pretrained general-purpose RVoid weights are bundled or implied.
- Model downloads, training-data ingestion, fine-tuning, weight promotion and remote inference require separate operator approval and provenance records.
