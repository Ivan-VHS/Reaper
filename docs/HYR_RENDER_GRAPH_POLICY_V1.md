# HopeYouRise render graph policy v1

Reaper owns declarative admission for game-facing render profiles and stable stage identifiers. The native C17 graph compiler remains authoritative for validating actual resources, pass dependencies, barriers and lifetimes. DAK owns device/surface providers. This policy module performs no host I/O, GPU submission or shader execution.

The policy profile bounds graph declarations to 64 resources and 64 passes, requires a fixed authoritative simulation clock, and permits the renderer to choose a bounded scale from 250 to 2000 per mille. A render quality profile never changes simulation cadence or authoritative game state.

Pass descriptors use a controlled stage vocabulary (depth, shadow, G-buffer, AO, lighting, fog, reflections, transparency, bloom, TAA, tone mapping, UI and present) and queue labels. Async compute is restricted to compute-suitable stages. Actual availability is still checked by the HYR capability mask and by the selected host provider; this file does not certify that hardware can execute a given feature.

The conformance test rejects unknown stages, invalid queue/stage pairings, excess capacities, low-quality profiles that claim ray tracing or volumetrics, and any profile that allows render cadence to control simulation.

Run with the Reaper test runner:
`reaper tests/hope_you_rise_render_graph_policy.rpr`

A pass in this policy test is not a GPU driver or shader compiler qualification.
