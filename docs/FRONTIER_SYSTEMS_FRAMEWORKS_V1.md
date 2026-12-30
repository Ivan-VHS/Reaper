# Reaper Frontier Systems Frameworks v1

**Status:** implemented source and C17 reference primitive slice; runtime/build evidence is gated by repository CI.  
**Primary workstream:** Domain & Integration Engineering.  
**Language:** Reaper `.rpr` for canonical policy and application logic; C17 for bounded native primitives.  
**Package facade:** `stdlib/frontier.rpr`.  
**Native API:** `include/reaper/frontier.h`.

## Purpose

Frontier Systems is a modular framework family for deterministic simulation, resource accounting, event modelling and systems-oriented application logic. It gives a programming interpretation to the user's wilderness, role, equipment, dice, folklore, pursuit, encounter and hazard vocabulary.

It is not a real-world survival guide, weapon library, combat instruction set, lock-bypass toolkit, surveillance/evasion tool, explosive system or coercive-control system. Potentially harmful vocabulary is retained only as inert fictional metadata, abstract hazard labels or narrative event tags. The library does not expose instructions or APIs for real-world harm, weapon operation, explosives, restraints, torture, criminal activity or evading law enforcement.

## Module map

| Framework | Main types and API responsibility | Vocabulary interpreted as software |
|---|---|---|
| `core` | Versioned schemas, bounded integers, resource IDs, archetypes, item classes and event kinds | разбойник, охотник, следопыт, егерь, плут, вор, бандит, налётчик, пират, корсар, наёмник, вожак, повелитель, шаман — fictional actor/archetype/faction metadata; неоперационные доменные роли |
| `survival` | Fixed-step meter snapshots, rate profiles, saturating updates and tick bounds | выживание, голод, жажда, истощение, мороз, жара, усталость, рацион, фляга, костёр, топливо, вода, укрытие, привал — bounded resource and environment state |
| `dice` | Seeded deterministic RNG in C17; unbiased bounded draws; dice-pool and target validation in Reaper | кости, куб, бросок, шесть граней, дубль, удача, фарт, ставка, куш, блеф — reproducible random stream and probability/check result |
| `inventory` | Item records, category validation, stack compatibility and weight accounting | инструмент, кинжал/лук/арбалет и иное снаряжение — inert fictional gear metadata; шкура, клык, рог, трофей, хабар, клад, материалы, травы, ягоды — inventory/material/catalog records |
| `awareness` | Bounded scene-perception score and finite-state agent lifecycle | скрытность, тень, маскировка, свет, туман, дым, шорох, патруль, часовой, тревога, наблюдение — fictional scene visibility, AI perception and event-state transitions only |
| `folklore` | Ordered narrative events, symbolic tags and deterministic sequence validation | шаманизм, тотем, амулет, дух, предок, бубен, ритуал, камлание, сон, omen/предчувствие — cultural/folklore story data, not supernatural execution |

## Programmer interpretation of the wider vocabulary

### Roles, classes and factions

Hunter, ranger, scout, tracker, survivalist, guardian, bouncer, trickster, thief, outlaw, raider, pirate, mercenary, duelist, marksman, shaman, leader and lord become class IDs, permission labels, AI archetypes, reputation tags, job records and narrative faction membership. These labels do not grant operating-system privileges. Authority in Reaper remains an explicit capability, never a personality trait or role name.

### Tools, equipment and trophies

Knife, bow, crossbow, spear, baton, lockpick, rope, hook, optics, clothing, mask, container, pack, lantern, compass, map, trophy, hide, fang, horn, bone and relic become typed inventory records, item categories, stable IDs, stack constraints, durability metadata and serialization fields. Weapon and restraint terms are not mapped to real operating or construction procedures.

### World, navigation and environment

Trail, footprint, track, nest, water source, camp, shelter, bridge, raft, knot, rock, ravine, cliff, swamp, forest, wind, rain, storm, frost, fog, day/night, moon phase, dawn and dusk become world-cell metadata, navigation references, environment snapshots, event streams, sensor inputs and deterministic simulation modifiers. Reaper's existing Compass domain remains the owner of compass/navigation algorithms; Frontier consumes its outputs through a versioned adapter rather than reimplementing it.

### Resources, status and hazards

Food, water, fuel, material, medicine, fatigue, hunger, thirst, cold, heat, fever, poison, injury, bleeding, burn, exhaustion, panic and disorientation become abstract status tags, bounded resource pools and simulation-only meter transitions. These records are not medical advice, triage instructions, treatment recipes or toxicology guidance.

### Encounters, conflict and danger

Punches, grapples, ambushes, takedowns, elimination, assassination, execution, torture, hostage-taking, criminal contracts, raids, assaults, firearms, ammunition, ballistic terms, explosives, mines and detonators are not implemented as real-world mechanics. Where needed by a game or story, they may be represented as inert labels in a scenario file or as generic non-operational encounter/hazard events. Existing Reaper game and martial frameworks remain the owners of their supported abstract game mechanics.

### Security, hiding places and investigation

Locks, pins, tension tools, hidden rooms, caches, false walls, cells, chains, pursuit, evasion, coded signals and disguises are treated as fictional puzzle identifiers, abstract state labels, access-control test cases, event provenance or narrative metadata. No lock bypass, intrusion, concealment, surveillance or law-enforcement evasion procedure is provided.

### Folklore and symbolic systems

Totems, ancestors, animal symbols, drums, bells, rituals, dreams, omens, oaths, visions and spirit narratives become a deterministic story-event timeline with stable sequence numbers and tags. The framework stores symbols as cultural/fictional data; it does not claim paranormal effects.

## Native C17 contracts

- The resource ledger has explicit available, reserved and consumed buckets. Reserve/commit/release operations validate before mutation and preserve state on failure.
- The RNG uses a deterministic SplitMix64 stream and rejection sampling for unbiased bounded values. A seed identifies a reproducible sequence; it does not change validation semantics.
- Simulation meters are integer permille values in `0..1000`. A step is bounded to `1..10000` ticks, uses saturating arithmetic and writes the output only after full validation.
- Scene-perception scoring is a weighted, bounded integer calculation for fictional AI/rendering tests.
- The API has no file, network, device, process, syscall, weapon, medical or privileged host effects.

## Build and test

The C17 library is added as `reaper_frontier_runtime`; its native conformance executable is `reaper-frontier-runtime-tests`. The Reaper-level fixture is `tests/frontier_systems_conformance.rpr`; the runnable example is `examples/frontier_systems.rpr`.

A successful source upload is not a claim that the complete Reaper runtime or every target is already supported. Merge and release status must be based on the actual CI result, parser/runtime execution of the Reaper fixture, and target-specific evidence.
