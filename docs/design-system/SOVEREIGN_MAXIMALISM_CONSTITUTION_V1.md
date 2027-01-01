# Sovereign Maximalism — Visual Completeness Constitution

**Contract ID:** IVHS-VIS-SM-001  
**Version:** 1.0.0  
**Status:** ACTIVE / NORMATIVE FOR VISUAL FIDELITY  
**Scope:** Ivan-VHS product repositories, interfaces, visual assets, documentation and product presentation  
**Canonical implementation owner:** Reaper design-system + ImageForge v2

## 1. Authority and boundaries

This constitution defines the art-direction and visual-fidelity layer of the Ivan-VHS ecosystem. It replaces engineering-minimalism assumptions where they unnecessarily suppress meaningful visual information, physical credibility, artistic finish or product identity.

It does **not** replace or weaken semantic color tokens and product identity contracts; native UI, interaction, accessibility, localization and responsive-layout requirements; truthful status, telemetry, capability and implementation boundaries; performance budgets, reduced-motion behavior, privacy, licensing or asset provenance; or project-specific safety, API, ABI, build and test contracts.

When visual documents disagree, this constitution is authoritative for **art direction and asset fidelity**. Existing design-system and design-review contracts remain authoritative for interaction, accessibility, application behavior and platform constraints. A product keeps its own visual identity; this standard does not make all products look alike.

## 2. Manifesto: functional visual density

1. **Missing intended content is a defect; whitespace is a compositional tool.** Empty placeholders, unfinished silhouettes and unconsidered surfaces are not an aesthetic. Deliberate negative space is valid when it gives the subject scale, hierarchy and breathing room.
2. **Detail is information when it explains the object.** Fabric structure, material wear, edge treatment, light falloff, surface variation and mechanical joints should reveal what something is, how it is made and how it is used. Detail without meaning is noise.
3. **Beauty serves comprehension.** Strong art direction helps people recognize a product, understand a complex idea and trust that the presentation is finished. Ornament must never obscure the task or fabricate capability.
4. **Physical credibility is a contract.** Human figures require coherent anatomy, joint articulation, balance, weight and believable clothing fit. Machines, architecture and objects require plausible structure, scale, material and contact with their environment.
5. **Depth is constructed, not faked.** Use composition, overlap, perspective, lighting, contact shadows, atmosphere and material response to establish space. Blur, glow and gradients are not substitutes for form.
6. **Product identity is not a template.** A shared quality standard must preserve each product's own subject, palette, visual motifs, information architecture and appropriate medium.

The target is **functional density**, not maximal pixel count. Every prominent detail must explain material, structure, action, context, hierarchy or provenance.

## 3. Fidelity is role-dependent

Sovereign Maximalism does not mean photorealism everywhere. Realistic PBR, painterly editorial art, stylized high-detail illustration, pixel art, technical vector graphics and native UI controls are all valid when they suit the role and are executed deliberately.

| Asset role | Required direction | Reject |
|---|---|---|
| UI icons and controls | Consistent optical weight, clear silhouette, semantic shape, crisp vector or high-resolution rendered asset, reliable small-size legibility | Random icon families, blurry raster scaling, decorative glyphs that look interactive |
| Characters and people | Anatomically coherent pose, readable action, believable weight, articulation, face, clothing and equipment | Stick figures, proxy bodies shipped as final art, broken joints, weightless clothing |
| Environments | Layered spatial composition, scale cues, coherent light, atmosphere and material variation | Flat empty backdrops, unrelated stock textures, perspective conflicts |
| Product hero art | Product-specific visual metaphor, authored focal point, deliberate framing, premium finish and safe text area when required | Generic abstract glow, unrelated cyberpunk motifs, fake product UI |
| Data visualization | Accurate values, units, axes, source and time window; expressive hierarchy and context without distorting data | Decorative charts, invented telemetry, misleading depth or perspective |
| Technical diagrams | Correct topology and flow, clear reading order, layered depth where useful, legible labels and explicit status | Unexplained ornaments, ambiguous arrows, a rendered server room that misstates architecture |
| Documentation visuals | Editorial composition, annotated screenshots, captions, legends, source and status labels | Uncaptioned decoration, screenshots of unimplemented features presented as live |
| Typography | Deliberate editorial/display pairing with readable text face, optical sizing and correct glyph coverage | Display faces for long technical reading, clipped Cyrillic/Latin mixes, fake technical ligatures |

### 3.1 Human and motion integrity

Stylization is permitted; anatomical incoherence is not. For instructional movement, pose and technique must be reviewed by a domain-competent person. An artistic improvement must not alter the underlying movement, safety instruction, deterministic game frame or educational claim.

Clothing and equipment must respond to body position, gravity and movement. Faces, hands, feet and joints need deliberate review at full size and at the intended display scale.

### 3.2 Material and lighting language

Choose materials by subject rather than applying one global shader:

- **Metal:** directional highlights, micro-scratches, fingerprints, wear, oxidation and edge response where appropriate.
- **Fabric:** weave, nap, fold tension, weight, seam construction and light transmission where appropriate.
- **Skin:** natural tonal variation, pores and subsurface response when resolution and style call for them.
- **Glass:** environment reflection, refraction, edge thickness and controlled surface wear.
- **Stone and concrete:** grain, fracture, dust, weathering and roughness variation.
- **Digital or technical surfaces:** precise typography, controlled emission, physically plausible light and legible data planes.

Use Rembrandt lighting, chiaroscuro, global illumination, volumetric light and colored contact shadows when they support the scene. A consistent light source and readable form matter more than the number of effects.

### 3.3 Palette and product identity

Existing versioned semantic tokens remain the source of truth for interactive application chrome. Product-specific palettes and user-authored media are not recolored to satisfy a generic mood board.

For editorial and key art, the shared material vocabulary may use rich black, warm white, gold, copper, cinnabar, lapis and other pigment-like tones. Reaper's Flow Foundry identity, DAK's Mora identity, Kungen's martial-arts identity, Potreby's game identity and each other product identity remain distinct.

Never use color alone for status. Never sacrifice text contrast, code readability, chart truth or accessibility to achieve a cinematic look.

## 4. Composition and typography

- Compose around a primary subject, an intentional reading path and a clear foreground/midground/background relationship.
- Use asymmetry, scale contrast, editorial cropping and layered annotation when they improve meaning.
- Negative space is intentional when it creates hierarchy; unused placeholder space is not.
- Editorial headings may use expressive serif or display faces. Interface text remains optimized for sustained reading. Monospaced type is reserved for code, identifiers, logs, measurements and technical labels.
- Captions, legends, units, source notes, alt text and localization must remain separate from artwork so they can be updated without repainting the asset.
- Keep every informative image's alt text and provenance with the source asset.
- Do not rasterize a functional vector control merely to make it appear volumetric. Preserve scalable SVG for marks, diagrams and symbols; use raster or 3D formats for subjects that benefit from painterly or material detail.

## 5. Surface finish and performance

Interactive interfaces may use layered surfaces, tactility, material cues, precise shadows and restrained atmospheric depth. These treatments must not create false affordances or compromise native behavior.

- Real controls remain real controls with accessible names, keyboard behavior, focus states and working actions.
- Do not replace an interactive button, menu, chart or data table with a static image.
- Preserve existing 4K/8K and high-DPI profiles, aspect ratios and product-specific density.
- Export sensible formats: SVG for scalable marks/diagrams; WebP or AVIF for raster delivery; PNG where transparency or pixel fidelity requires it; GLB/glTF for supported 3D runtime assets.
- Keep source artwork separate from optimized exports. Keep model, texture, source, license and export metadata.
- Use LODs, texture atlases, compressed delivery formats and progressive loading to retain visual fidelity within real memory, startup and frame-time budgets.
- Respect reduced-motion settings. Do not require blur, video, network access or an animation loop for content to remain understandable.

## 6. Existing production pipeline

The ecosystem must compose existing tools rather than create parallel generators.

**Reaper ImageForge v2** is the visual-generation work-order contract. Its existing catalog already covers materials/surfaces, PBR/color, camera/composition, traditional craft, environment, architecture, design deliverables, technical optics and provenance.

Required production flow:

1. **Brief:** declare product, asset role, intended use, audience, product identity, aspect ratio, target size and reference provenance.
2. **Concept:** create more than one composition only when the options are meaningfully different; select a direction against the product's actual purpose.
3. **Blockout:** validate silhouette, scale, perspective, pose and reading order before microdetail.
4. **Detail and look development:** develop material response, anatomy, lighting and context to the quality demanded by the asset role.
5. **Optimization:** prepare appropriate source/export formats, dimensions, compression, LODs and fallbacks.
6. **Integration:** connect the asset to its actual product surface, runtime mapping, alt text and metadata.
7. **Human review:** inspect the asset at intended size and close scale; verify domain accuracy, identity, accessibility, licensing and contextual fit.
8. **Release:** publish only an approved candidate with source, revision, model/prompt/seed where applicable, license and reviewer evidence.

ImageForge's current local-host boundary remains in force: installed local model assets only, explicit plan-bound user approval, real host execution required, candidate review required and automatic publication forbidden. Generated art is a candidate, not proof of quality. AI-only output without required curation, overpaint or integration is not accepted as a finished asset.

## 7. Audit model

A repository audit has two distinct outputs:

- **Machine inventory:** file path, extension, byte size, dimensions when readable, declared asset role, source/export relationship, archival location and name-based risk flags.
- **Human visual review:** composition, anatomy, materials, light, context, meaning, product identity, accessibility, runtime use and provenance.

A filename, file extension, image dimension, successful render or aesthetic score does not prove that an asset is visually compliant. A metadata scanner must never claim to have assessed anatomy, lighting, material quality or semantic accuracy.

Use these review states:

- **inventory_observed** — file was found and its metadata was recorded;
- **human_review_pending** — visual content has not been inspected;
- **concept_only** — reference or exploration asset, not runtime-ready;
- **integration_pending** — quality may be acceptable but no production mapping was proven;
- **approved_candidate** — visual/domain review passed, integration not yet released;
- **verified_in_product** — asset was inspected in the real product surface and evidence is attached;
- **archived_preserved** — retained for provenance, not active use.

Do not publish a compliance percentage until every in-scope asset has an explicit human-review state. Do not delete historical source assets to improve a score; reframe, archive or replace them while preserving provenance.

## 8. Acceptance gate

An asset may enter an active product surface only when every applicable item is satisfied:

1. Its purpose, product, intended surface and visual role are explicit.
2. Its silhouette and focal point remain recognizable at normal viewing size.
3. Close inspection reveals intentional detail rather than blur, accidental noise or unresolved artifacts.
4. Perspective, depth, overlap, shadow and light direction are coherent.
5. Materials read correctly for the subject; texture is not applied indiscriminately.
6. People and characters have coherent anatomy, weight, joints, pose, clothing and equipment.
7. The composition communicates a specific idea; "looks impressive" alone is not acceptance evidence.
8. Product identity and semantic color meaning are preserved.
9. Typography, annotation, alt text and localized labels remain legible and independently editable.
10. Aspect ratio, resolution, compression, fallback, memory and runtime performance are acceptable for the actual surface.
11. Source file, export, license, creator and generation provenance are retained.
12. The asset is shown in the product context, or the review clearly labels it as a concept awaiting integration.

For instructional, scientific, medical, engineering, game-combat or system-architecture material, add a domain review. Artistic finish must never change factual or operational meaning.

## 9. Migration policy

1. Inventory active and historical assets without destructive edits.
2. Separate current product assets, concepts, screenshots, placeholders, third-party material and archived work.
3. Prioritize the product face: brand mark, hero, primary screen and the most visible instructional/editorial asset.
4. Produce one accepted reference asset per distinct product identity before mass production.
5. Reuse existing product-specific design systems, renderers, ImageForge and source-control workflows.
6. Migrate in reviewable slices. Preserve old versions and attach before/after evidence.
7. Mark runtime mapping and verification separately from visual approval.
8. Keep the audit and asset manifests current in the owning repository.

**Definition of done:** a product is not "maximalist-ready" because it has a new wallpaper or a polished home screen. Its priority assets have been reviewed, its applicable surfaces are complete, its domain claims are correct, and its visual evidence is linked to the implementation.
