# HopeYouRise nine-framework Reaper contract v1

## Ownership

Reaper owns the language-level framework catalog, game-policy validation and effect declarations. HYR owns the bounded C17 implementations. DAK or another trusted platform host owns monotonic time, physical input, windows, surfaces, device presentation and explicit resource measurements. Potreby is a consuming game and owns its own authoritative round/fighter state. The adapter never merges Potreby state into a second HYR authoritative world.

## Versioned framework catalog

The canonical policy adapter at `hyr/backend/hope_you_rise.rpr` publishes `hope-you-rise.framework-suite/v1` and nine stable identifiers:

- `ope-n.pipeline.v1`
- `j-callback.events.v1`
- `j-novell.branching.v1`
- `klini.interaction.v1`
- `next-gen-actual.evidence.v1`
- `new-modern-beast.budgets.v1`
- `codehh.diagnostics.v1`
- `uuux.accessibility.v1`
- `passife-open.extensions.v1`

The catalog validator rejects unknown IDs and checks that all nine IDs are present. This verifies Reaper policy/catalog compatibility only; it does not claim that Reaper itself implements the native C17 callbacks, UI renderer, resource sampler or extension loader.

## Host capability contract

The policy publishes four required host capabilities:

- `clock.monotonic.v1`: a monotonic nanosecond source; host assigns logical fixed ticks.
- `input.normalized.v1`: physical controls explicitly mapped to generation-qualified HYR input slots and logical ticks.
- `surface.present.v1`: a host-owned surface for presentation. A software renderer or actual GPU backend must be qualified separately.
- `resource.measurement.v1`: host-fed CPU/memory measurements and optional GPU timing. An absent GPU sample is unavailable, never a fabricated zero-cost measurement.

Unknown host capabilities are rejected by the policy catalog. It does not grant a process, device, filesystem, network, or GPU permission.

## Deterministic boundary

- One consuming game owns its authoritative gameplay state.
- Reaper validates intent and game rules; it does not poll devices or create platform handles.
- HYR fixed ticks are advanced only through the host-supplied monotonic clock mapping.
- Render/UI/profiling and diagnostic activity never advance combat ticks.
- Event delivery is ordered and bounded; a failed callback is not silently replayed.
- Extension registration is metadata admission and never implies loading untrusted native code.
- Audio/DSP/playback remain exclusively outside HYR; VentuSample owns that domain.

## Verification

`tests/hope_you_rise_runtime_v2.rpr` now validates the nine-ID catalog, known/unknown framework IDs, the declared host capability set and rejection of an undeclared network capability. The repository workflow runs both the Reaper reference runtime and the Reaper VM on the same fixture.

Passing this policy fixture is not proof that a window, renderer, GPU device, OS input provider or resource meter has been qualified. Those are native host tests and target-specific release gates.
