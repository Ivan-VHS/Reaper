# Ivan-VHS — Portfolio Brand Standard v1

**Canonical display name:** Ivan-VHS  
**GitHub owner / URL handle:** Ivan-VHS (retain the hyphen in URLs, clone paths, package coordinates and API identifiers)  
**Scope:** first-party repositories, documentation, developer tools, desktop/web interfaces, screenshots and release surfaces  
**Status:** portfolio identity standard; product-specific visual systems remain authoritative for their own interfaces

## 1. Brand architecture

Ivan-VHS is the parent engineering identity. Each repository keeps its own exact product name, purpose, technical vocabulary and domain-specific visual character. The parent brand identifies authorship and portfolio membership; it does not replace a product wordmark or imply that all projects share one application.

Use the exact display spelling **Ivan-VHS** in visible brand copy. Use **Ivan-VHS** only where the literal GitHub owner, URL, repository path, clone URL, package namespace or other technical identifier requires it.

## 2. Master visual signature

The parent lockup uses a restrained analog-engineering vocabulary: a precise geometric mark, strong typographic hierarchy, measured grid lines and one signal accent. It should feel authored, technical and editorial—not like a generic SaaS template.

| Token | Value | Use |
|---|---|---|
| Signal black | `#090A0C` | Parent-brand ground and deep surfaces |
| VHS yellow | `#FFD400` | Primary parent-brand signal and key actions |
| Chalk white | `#F5F2E9` | Primary text on dark surfaces |
| Signal grey | `#A6A6A6` | Secondary labels and quiet metadata |
| Grid white | `#FFFFFF` at 4–8% opacity | Structural guides only |

**Typography:** Segoe UI / Arial for resilient UI and wordmarks; JetBrains Mono / Cascadia Code / Consolas for source, identifiers, telemetry and technical metadata. Do not rely on an unbundled commercial font.

**Composition:** align to a 4 px rhythm; use clear hierarchy, restrained borders and generous whitespace around primary content. Use grid/scanline/CRT references as a quiet texture, never as a substitute for legibility. Do not add glow, grain or distortion behind code, diagrams, evidence or small text.

## 3. Product identity remains distinct

Keep each product's established wordmark, icon, palette and interaction grammar when those are already defined and documented. The parent signature may appear as a small portfolio lockup, footer mark or README header image. Do not recolour a domain identity merely to force every screen into yellow and black:

- Reaper keeps its language-specific mineral/lime/violet semantic palette.
- Kaskad keeps its Jade / Ruin / Obsidian scholarly palette.
- DAK keeps its DAK product identity and its own approved desktop/mobile theme.
- Pytyliki, VentuSample, OPlague, MEMENTO and Ynifed keep their product-specific task cues and visual hierarchy.

The common parent signature is the exact **Ivan-VHS** wordmark and the black / yellow / chalk / grey frame, not identical product screens.

## 4. README and repository surfaces

Every first-party repository README should:
1. retain the exact product name as its H1;
2. show its local `assets/ivan-vhs-brand.svg` portfolio lockup near the top;
3. keep a product-specific hero, screenshot or diagram separate from the parent lockup;
4. provide a link to this standard;
5. describe implementation status from source, tests and CI—not from promotional graphics.

Use descriptive alt text. Do not present illustrative mock-ups as live screenshots or unbuilt capabilities as shipped functionality.

## 5. Interface and workbench rules

- Give each screen one clear primary task and a visible product identity.
- Keep the product's real navigation, content and task controls dominant; parent branding must not consume working area.
- Significant functional folders use the shared three-zone Folder Command Deck: Folder Tree & Capability Index, Context Workbench, and Live State / Schema / Execution Log. Bind actions to real capabilities; do not render decorative controls.
- Keep status, permissions, errors and evidence textual as well as colour-coded.
- Respect keyboard navigation, focus visibility, reduced-motion preferences and readable contrast.
- Screenshots must be captured from the actual application/version and labelled when illustrative or partial.

## 6. AI and provider branding

First-party product identity must be Ivan-VHS. Remove third-party company logos, promotional lockups, default attribution banners and assistant-specific identity strings from first-party interfaces and documentation when they are not required.

Do not falsify interoperability or provenance. Provider-neutral code may describe the exact request/response shape and endpoint path it implements. If a third-party protocol, model identifier, SDK, service or compatibility target is genuinely required for operation, retain the minimum precise technical reference in the integration documentation and configuration; do not present it as the product's parent brand or imply endorsement. Preserve legal notices, copyright statements, licences, notices for copied/upstream code, dependency attribution and SBOM provenance exactly as required.

Do not silently rename wire-format fields, endpoint paths, model IDs, environment variables or persisted configuration keys as a visual-only change. Any such migration requires explicit compatibility handling and tests.

## 7. Asset and copy rules

- Use vector source for simple logos and diagrams; keep it editable and accessible.
- Never stretch, recolour or crop a product mark in a way that changes its meaning.
- Do not invent sponsor, customer, certification, partnership or endorsement badges.
- Do not insert generic “Powered by …” copy unless it is factually necessary and explicitly tied to the selected integration.
- Keep the visible parent label exactly **Ivan-VHS**; the GitHub account slug stays **Ivan-VHS**.

## 8. Verification gate

For every brand change:
- search the repository for old parent-brand spellings and third-party promotional marks;
- inspect SVG titles, descriptions, visible text and alt attributes;
- verify README links and image paths;
- ensure code identifiers, API routes, serialized contracts and tests remain coherent;
- run the repository's existing documentation, asset, UI and test checks;
- preserve the product's own identity and all legal/upstream attribution.

A brand pass is complete only when its visual assets, visible copy and machine-readable references agree, and when functionality, licences and provenance remain intact.
