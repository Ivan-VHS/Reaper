# Reaper Portfolio Fabric v1

Reaper is the canonical language and integration coordinator for the 13 repositories currently accessible through the connected GitHub account. The machine-readable registry is `ecosystem/portfolio_fabric.v1.json`; `ecosystem/portfolio_fabric.v1.schema.json` defines its interchange shape; `ecosystem/portfolio_fabric.v1.rpr` is the Reaper-native topology check.

## Integration model

The fabric is a typed, local-first hub-and-mesh. Every peer exchanges project context and evidence with Reaper. Domain-specific peer-to-peer handoffs are mediated by Reaper and represented as versioned local artifacts. Examples include Pytyliki target facts for DAK, HopeYouRise engine capabilities for Potreby, VentuSample offline packs for creative consumers, DIND delivery manifests for Noi, and Builder-UPT receipts for SAM.

The fabric is not a hidden network bus, does not poll GitHub, and does not execute remote project code. A route marked `contract-only` means that ownership, data contract and intended handoff are declared and checked. It does not certify a live provider, a native runtime integration or a completed external action.

## Ownership boundaries

| Project | Owns | Reaper integration surface |
|---|---|---|
| Pytyliki | C11 hardware discovery, bounded measurements and native mechanisms | Target profiles, diagnostics and build evidence |
| DAK | Kernel, boot, drivers, services, ABI and Mora desktop | Target contracts and user-space policy |
| OPlague | Device/package inspection and explicitly authorized management | Read-only evidence and inspection policy |
| VentuSample | Audio authoring, DSP, mixing, mastering and playback | Offline pack manifests and render receipts |
| HopeYouRise | Reusable C17 game-engine runtime | Engine capability and simulation receipts |
| Potreby | Consuming game, roster, arenas, content and balance | Game manifests and data validation |
| Kaskad | Research definitions, claims, proof obligations and provenance | Bounded validation requests and evidence indexes |
| DIND | Video/animation production plans and delivery intent | Typed production plans and media manifests |
| Noi | Local media review and native playback/frame-analysis boundary | Review context and review receipts |
| Builder-UPT | Reviewed build execution, receipts and packaging | Build intent and verified artifact evidence |
| SAM | Merge policy, queues, GitHub actuation and reconciliation | Delivery evidence and decision records |
| Kungen | Canonical handbook, curriculum and governance | Read-only navigation and handbook index |

Reaper owns `.rpr` language semantics, compiler and IR policy, diagnostics, standard-library contracts, project context and integration policy. Each peer remains authoritative for its domain implementation.

## Cross-project flows

- Pytyliki and DAK exchange hardware and target profiles through validated contracts; no implicit hardware writes are allowed.
- OPlague and DAK exchange device evidence and service-contract metadata; this does not load drivers or mutate devices.
- HopeYouRise exposes engine capabilities to Potreby, while Potreby supplies game-owned content manifests. The engine and game remain separate projects.
- VentuSample exchanges offline asset packs and bounded generation requests with Potreby and DIND. Audio DSP and playback remain exclusively in VentuSample.
- DIND sends local media-delivery manifests to Noi; Noi returns review evidence. A plan or receipt is not a completed render or release approval.
- Builder-UPT sends verified build receipts to SAM; SAM returns reconciled delivery decisions. Branch protections and required checks remain authoritative.
- Kaskad research records and Kungen handbook content remain canonical in their owning repositories.

## Safety and maturity

- No implicit network polling, GitHub writes, process launch, device control, kernel privilege or media upload is introduced by this registry.
- Native ABI boundaries require explicit version, layout, ownership and calling-convention checks. DAK entry DABI64 is not interchangeable with the Reaper module C ABI.
- Resource-consuming requests must have explicit bounds, provenance and a fail-closed unsupported result.
- A passing graph check proves only registry consistency. Peer builds, native ABI behavior, game execution, media rendering and provider integrations need their own executable evidence.

## Verification

Run from the Reaper repository root:

~~~sh
python3 scripts/validate_portfolio_fabric.py --manifest ecosystem/portfolio_fabric.v1.json
python3 -m unittest tests.test_portfolio_fabric -v
reaper ecosystem/portfolio_fabric.v1.rpr
~~~

The central validator also supports peer descriptors. A peer repository can validate its descriptor against a pinned Reaper revision with `--peer-file`, `--expected-repository` and `--repo-root`.
