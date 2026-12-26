# Reaper ImageForge v1

ImageForge is the shared offline-first image-generation runtime for Reaper and its integrated projects. Reaper owns model discovery, task contracts, inference orchestration, execution policy and the local API. Client projects own their domain-specific prompts, user experience and output organization.

## Capabilities

- Text-to-image, image-to-image, inpainting, outpainting, ControlNet conditioning and diffusion upscaling.
- Local Diffusers model registry, deterministic seeds, negative prompts, scheduler selection, LoRA loading and batches of 1–8 images.
- Automatic CUDA / Apple MPS / CPU selection, optional CUDA CPU offload, PNG output and reproducibility metadata.
- Reaper ImageForge Studio (Tk/ttk), CLI and an asynchronous loopback HTTP API.
- A single inference worker, bounded pending queue (4 jobs by default), bounded job history (256 records), HTTP 429 back-pressure and explicit shutdown handling.
- Signature-aware pipeline adapters that preserve required image/mask inputs, map known Diffusers aliases and reject incompatible task pipelines instead of silently dropping inputs.
- EXIF-correct photo loading and aspect-preserving image conditioning; masks use nearest-neighbor resampling to retain hard edges.
- Offline-only model loading: local_files_only=True; no remote model downloads and no trust_remote_code.

ImageForge is a software runtime and orchestration layer, not a pretrained foundation model. Photorealism, anime, illustration, product art, concept art and other quality levels depend on the compatible model weights installed by the operator. Model weights are not stored in Git.

## Install and run

Install a PyTorch wheel compatible with the target accelerator, then:

~~~sh
python -m pip install -e '.[imageforge]'
reaper-imageforge models
reaper-imageforge-studio
reaper-imageforge serve --host 127.0.0.1 --port 8765 --max-pending-jobs 4
~~~

The default model directory is models/image/; output goes to output/image/. Each model lives in a subdirectory and must contain a Diffusers model_index.json or an imageforge.json manifest. Example manifest:

~~~json
{
  "id": "cinematic-xl",
  "name": "Cinematic XL",
  "description": "Local SDXL model for cinematic and photorealistic work",
  "tasks": ["text2img", "img2img", "inpaint"],
  "pipelines": {
    "text2img": "StableDiffusionXLPipeline",
    "img2img": "StableDiffusionXLImg2ImgPipeline",
    "inpaint": "StableDiffusionXLInpaintPipeline"
  }
}
~~~

For ControlNet, set controlnet to controlnet and include a local controlnet/ folder. Keep base and ControlNet architectures compatible. The registry allows only explicit known Diffusers pipeline classes.

## Request contract

~~~json
{
  "model": "cinematic-xl",
  "task": "text2img",
  "prompt": "Photorealistic editorial portrait, natural skin texture, cinematic key light",
  "negative_prompt": "low resolution, deformed anatomy, watermark, text",
  "width": 1024,
  "height": 1024,
  "steps": 35,
  "guidance_scale": 6.5,
  "seed": 42,
  "scheduler": "dpmpp",
  "num_images": 2
}
~~~

For img2img, inpaint and outpaint, supply image; inpaint also needs a mask (white = regenerate, black = preserve). ControlNet needs control_image. A local safetensors LoRA path can be supplied in lora. Upscale requires a compatible local Diffusers upscaler.

## HTTP API

- GET /v1/health
- GET /v1/models
- POST /v1/generations — returns a queued job and HTTP 202. An optional `Idempotency-Key` header (1–128 ASCII characters from letters, digits, dot, underscore, colon and hyphen) makes retries safe: the same key and same normalized request return the original job; reusing a key with a different request returns HTTP 409.
- GET /v1/generations/{id} — returns queued/running/completed/failed state. For a completed job the job status remains top-level and the `ImageResult` fields are nested under `result`.

The service binds only to loopback (127.0.0.1) and runs one inference job at a time to avoid competing GPU allocations. The pending queue is bounded; a full queue returns HTTP 429 and clients should retry after an existing job completes. Job history is limited to 256 records by default and only old terminal jobs are pruned. Idempotency records live as long as their job remains in history and are not durable across service restarts. Job state is in memory in v1; generated images and JSON sidecars persist on disk. Request bodies are limited to 1 MiB and must use `application/json`. A remote host must add its own authenticated capability-checked boundary rather than exposing this service directly.

## Tests and maturity

Run python -m unittest tests.test_imageforge -v. Contract and model-registry tests do not require model weights or GPU dependencies. Real inference requires compatible local weights, installed optional dependencies and suitable hardware/memory. Runtime capability, model quality and accelerator availability are tracked separately.


## Hardware preflight and curated model installation

Run the hardware check before downloading weights. It reports CPU, RAM, accelerator, VRAM and free space on the model volume:

~~~sh
python -m pip install -e '.[imageforge]'
reaper-imageforge doctor
reaper-imageforge doctor --json
~~~

Practical SDXL workstation guidance (heuristics, not guarantees):

- NVIDIA CUDA or AMD ROCm: at least 8 GiB dedicated VRAM and 24 GiB system RAM; 12–16 GiB VRAM is more comfortable.
- Apple MPS: at least 32 GiB unified memory is recommended.
- Keep at least 18 GiB free on the model volume for the two-model preset.
- CPU-only execution is deliberately not treated as a suitable SDXL production target.

Install the curated local bundle:

~~~sh
reaper-imageforge --models-dir "$HOME/.local/share/duck/models/image" install --preset full
reaper-imageforge --models-dir "$HOME/.local/share/duck/models/image" models
~~~

The full preset installs:

- Stable Diffusion XL Base 1.0 (FP16 Safetensors) for general cinematic/photographic scenes and image-to-image. The base checkpoint is not declared as an inpainting model; masked inpainting requires a separate compatible inpainting checkpoint.
- Animagine XL 4.0 (FP16 Safetensors) for anime-oriented keyframes and character artwork.

The installer resolves each Hugging Face repository to an immutable commit, stages the download, checks the Diffusers layout and Safetensors files, writes an ImageForge manifest, then atomically moves it into the local model store. It refuses insufficient GPU/RAM/disk resources before downloading and never stores model weights in Git. Both model cards use the CreativeML Open RAIL++-M license; review the complete terms and intended use before installation.

For a lower-memory CUDA GPU, start the runtime with the global --low-vram option to enable Diffusers CPU offload. Only one pipeline remains resident at a time; switching between the anime and general model releases the previous pipeline before loading the next. Apple MPS does not automatically enable CPU offload.

Official model cards and hardware setup:

- SDXL Base: https://huggingface.co/stabilityai/stable-diffusion-xl-base-1.0
- Animagine XL 4.0: https://huggingface.co/cagliostrolab/animagine-xl-4.0
- PyTorch OS/driver-specific installer: https://pytorch.org/get-started/locally/
