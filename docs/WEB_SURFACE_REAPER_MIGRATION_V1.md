# Reaper Native UI Migration v1

**Canonical source:** Reaper \`.rpr\`  
**Scene schema:** \`reaper.native-ui.scene.v1\`  
**Migration registry:** \`reaper.web-surface-migration.v1\`

## Scope

The repository inventory found 21 HTML paths across Pytyliki, Reaper, OPlague, VentuSample, DAK and Kaskad. They contain 14 unique page implementations: the 500 UAH budget simulator is copied into eight paths, while the remaining 13 surfaces are distinct.

The Reaper migration turns each unique page into a semantic scene with stable component IDs, accessible names, regions, state, focus order, data bindings and explicit action descriptors. Identical budget pages point to one scene rather than becoming eight forks.

## Scene inventory

| Reaper scene | Original surface |
|---|---|
| \`dak.desktop.home\` | DAK desktop shell and home dashboard |
| \`dak.newsroom\` | DAK newsroom, filters, article reader |
| \`dak.demo.home\` | Desktop demo, app shelf and workspaces |
| \`dak.demo.mora_home\` | Mora home demo and application windows |
| \`mora.desktop\` | Mora app registry and application detail blade |
| \`ecosystem.portal\` | Ivan-VHS systems ecosystem site |
| \`mora.workspace_portal\` | Mora workspace and connected-project portal |
| \`dak.mobile.blackline\` | Blackline mobile shell and control center |
| \`dak.mobile.home\` | DAK mobile home and app library |
| \`dak.hardware.catalog\` | Hardware Performance Suite catalog |
| \`ecosystem.portal_landing\` | Unified Flow portal and release evidence |
| \`kontexa.workspace\` | Kontexa translation and semantic workspace |
| \`kaskad.research_site\` | Kaskad research corpus |
| \`budget.500uah\` | Shared budget allocation simulator |

## Source-path accounting

The executable source map in \`frameworks/web_surface_migration_v1.rpr\` records all 21 original paths and their Git blob IDs. Seven copies of the common budget page are routed to the same \`budget.500uah\` scene alongside the Reaper copy; no duplicate implementation is maintained.

## Runtime contract

Each scene is a versioned ten-field descriptor. Component rows carry a stable ID, parent, component kind, layout region, accessible name, action ID, initial state, focus order and data binding. Action rows carry a stable ID, action kind, capability, confirmation requirement, shortcut and target.

The validator rejects:
- unknown component, region or action kinds;
- duplicate node/action IDs, orphaned parents and duplicate focus positions;
- unnamed interactive controls or missing action bindings;
- malformed capability declarations and write-like actions without confirmation;
- scenes whose platform, viewport constraints or theme are unsupported.

The layout resolver supports narrow, medium and wide viewports, mobile one/two-column behavior, display scaling and reduced-motion preferences. The action gate requires the host to grant each capability explicitly. A scene declaration never grants filesystem, network, device, process, media or AI access by itself.

## Native integration boundary

This migration defines semantic UI and event contracts; it does not pretend that a scene descriptor itself paints pixels. The existing Reaper UI geometry layer, DAK native Qt/Wayland hosts and DABI64 desktop boundary remain responsible for layout, rendering, input dispatch and OS operations.

The current Reaper Studio view-model explicitly documents that it creates and validates a component tree rather than drawing pixels. The first migration stage preserves that boundary. A renderer adapter must consume the scene model, resolve native widgets and report unsupported components rather than silently dropping them.

## Compatibility policy

The original HTML files are not deleted in this stage. They remain compatibility/deployment artifacts until a scene exporter and the corresponding native hosts pass parity checks. This avoids breaking existing web routes while Reaper becomes the authoritative semantic source. Removal or regeneration of those files is a later, separately verified cutover.

## Verification

Run:

\`\`\`sh
python -m reaper --check applications/web_surface_migration/main.rpr
python -m reaper applications/web_surface_migration/checks.rpr
python -m reaper applications/web_surface_migration/main.rpr
\`\`\`

The expected checks cover all 14 scenes, all 21 source paths, deduplication of the shared budget simulator, responsive layout, keyboard/focus metadata, confirmation gates and fail-closed capability checks.
