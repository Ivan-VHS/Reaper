# ImageForge Visual Language v1

## Purpose

This module turns a visual brief into a deterministic ImageForge request. It is the creative-language layer above Reaper's existing local diffusion runtime: a prompt composer, controlled vocabulary, and validated request builder. It is not a foundation model, a remote image service, or a claim that an image has already been rendered.

Source module: `reaper/generative/imageforge_visual_language.rpr`.

## Pipeline

1. **Creative brief** — subject, action, environment, art direction, composition and delivery intent.
2. **Prompt composition** — ordered positive prompt, negative prompt and explicit identity lock.
3. **Request validation** — supported task, installed model identifier, image bounds, batch budget and conditioning inputs.
4. **ImageForge inference** — local Diffusers pipeline selected from the installed model manifest.
5. **Artifact review** — inspect output PNG, provenance sidecar, identity, anatomy, composition and artifacts before approval.

The Reaper module exports `visual_taxonomy_v1`, `validate_visual_profile`, `compose_visual_prompt` and `compile_visual_request`. A sample request is available from `imageforge_visual_example`.

## Creative vocabulary

The taxonomy groups the supplied art-direction vocabulary into composition, camera and optics, lighting, color, traditional media, digital media, art movements, genre aesthetics, character design, materials, atmosphere, environments, subjects, deliverables, quality controls and diffusion concepts.

Use concise, descriptive tags rather than pasting every synonym into one prompt. The compiler preserves section order and appends tags without silently inventing model capabilities.

## Supported operations

ImageForge v1 accepts `text2img`, `img2img`, `inpaint`, `outpaint`, `controlnet` and `upscale`. A sketch-to-image task is represented as ControlNet conditioning when a compatible local ControlNet is installed; it is not a separate runtime task. Masked editing requires an inpainting-capable local checkpoint. Outpainting and upscaling likewise require compatible installed pipelines.

CLIP/text encoders, embeddings, schedulers, samplers, latent decoders and denoising are model-pipeline internals. The creative profile can describe desired style and prompt weighting, but it does not claim the runtime supports arbitrary custom encoders, token-level weighting, quantization, distillation or every named architecture unless the selected local pipeline explicitly provides them.

## Execution and safety boundary

- Models and LoRAs must be installed locally by the operator; model weights are not committed to Git.
- The service remains loopback-only at `127.0.0.1:8765`.
- The module only creates a validated request. A separately configured runtime performs inference.
- Generated assets remain candidates until reviewed; no automatic publication or in-place replacement of an approved reference.
- Record model id, seed, task, dimensions, prompts, source image and conditioning mode for reproducibility.
- Use `python -m reaper --check reaper/generative/imageforge_visual_language.rpr` to perform a syntax check when the Reaper runtime is installed.

## Example

~~~rpr
import "reaper/generative/imageforge_visual_language.rpr" as visual

make brief := visual["imageforge_visual_example"]()
make result := visual["compile_visual_request"](brief)
assert(result[0] == "REQUEST_READY", "visual brief must compile")
assert(result[1]["execution_status"] == "VALIDATED_NOT_SUBMITTED", "compilation is not inference")
~~~

Real image quality depends on the selected local checkpoint, adapters, hardware and settings. Real inference and artifact decoding must be verified separately.
