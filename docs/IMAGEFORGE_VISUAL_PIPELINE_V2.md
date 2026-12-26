# Reaper ImageForge Visual Pipeline 2.0

## Purpose

ImageForge Visual Pipeline 2.0 adds a versioned Russian visual vocabulary and capability-declared production plan over the existing local ImageForge v1 runtime. The .rpr module is the application-facing source of truth; the operator-installed local model and qualified host remain responsible for inference.

## Functional layers

- Model stack: text embeddings, visual tokens, multimodal conditioning, diffusion sampler, denoising schedule, latent decoder and neural render.
- Sampling controls: DPM++, Euler, DDIM, UniPC, CFG modes, cosine/Karras schedules, noise inversion, cascade and distilled-model descriptors.
- Model efficiency: FP16/BF16, INT8/INT4 quantization descriptors, adaptive checkpoints, LoRA and weight-merge metadata.
- Conditioning: pose/skeleton, depth, normal, edge/Canny, segmentation, face identity, expression and reference images.
- Finishing: restoration, tiled decode, seamless textures, PBR maps, lighting, color space, ACES/OCIO, anti-aliasing and artifact removal.
- Creative language: a 16-category catalog spanning visual styles, art media, materials, environments, architecture, camera/optics, VFX, design outputs, motion and data provenance.
- Quality: anatomy, hands, eyes, identity, composition, camera-axis, material, color and provenance gates.

## Canonical catalog

The source function `visual_catalog_v2()` returns `reaper.visual_catalog.v2`. Its 16 categories are stable IDs with Russian labels and selectable tokens. DIND references that catalog by ID instead of maintaining a divergent copy. Unknown creative phrases remain available as freeform prompt metadata; category IDs remain validated.

## Pipeline profile

The default profile uses DPM++ with Karras schedule, classifier-free guidance, FP16, VAE decoding and bounded tile parameters. Profiles may describe INT8/INT4 quantization, distilled checkpoints, tiled VAE decode, noise inversion and cascade generation, but the plan marks them as host-dependent until runtime support is confirmed.

## Compatibility and honesty

The existing ImageForge v1 service accepts only its documented request fields. This increment creates a separate v2 pipeline manifest and keeps the base request v1-compatible. Advanced controls are never smuggled into the v1 request as unknown fields. A qualified host adapter must advertise each required capability and return evidence before the application can report execution complete.

Model weights, private training data and identity references are not committed to Git. Model installation remains operator-controlled and offline-only. Outputs remain candidates until human review. Face replacement requires a permission reference.

## Entry points and checks

- `reaper/generative/imageforge_pipeline_v2.rpr` — canonical catalog, profile validation and stage graph.
- `reaper/generative/imageforge.rpr` — public ImageForge exports.
- `tests/imageforge_visual_pipeline_v2.rpr` — contract smoke fixture.
- `reaper/generative/manifest.v1.json` — product registry entry.

Run:

~~~sh
python -m reaper tests/imageforge_visual_pipeline_v2.rpr
~~~

A passing contract test verifies Reaper plan structure and validation only. It does not claim that foundation-model weights are installed or that GPU inference has occurred.
