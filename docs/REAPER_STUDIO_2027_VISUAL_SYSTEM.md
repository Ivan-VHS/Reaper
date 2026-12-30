# Reaper Studio 2027 — graphite workbench

**Executable visual contract:** `frameworks/studio_2027_visual_system.rpr`  
**Manifest entry point:** `applications/studio_experience/visual_2027.rpr` (returns a structured Reaper value to the host)  
**Desktop adapter:** `reaper/studio_2027_ui.py`  
**Verification:** `tests/test_studio_2027_ui.py`

## Visual direction

Reaper Studio 2027 uses an opaque graphite workbench, white and cool-neutral typography, layered charcoal surfaces, and a restrained signal-yellow action color. There are no neon gradients, glass effects over source text, animated idle indicators, or decorative metrics.

The primary workspace is a three-zone developer layout: project navigation, the source editor, and a source-derived architecture inspector. The bottom drawer retains the real output, variables, stack and diagnostics views from the existing Studio host.

## Reaper owns the design contract

The `.rpr` module owns the theme tokens, panel catalogue, keyboard contract, responsive breakpoints and window bounds. The manifest entry returns the structured Reaper map through `Interpreter.run`; it does not serialize a display-formatted `emit` string. The Python adapter translates this contract to Tk's existing palette interface; it does not create a second product state or language implementation.

The shell targets 16:9 with a supported frame range of 640×360 through 2560×1440. The desktop host reads breakpoint thresholds from the Reaper manifest: narrow viewports collapse both side panes (available from the persistent activity rail/toolbar), medium viewports keep the project explorer and collapse the inspector, and wide viewports show all zones.

## Evidence and capability rules

- The architecture inspector is derived from the canonical Reaper parser and current source buffer.
- Runtime state is read from the existing Studio worker/debugger state.
- Memory and profiler values remain **Not measured** until a verified service supplies evidence.
- No AI assistant, build graph, benchmark, GPU or memory statistic is implied by a visual card.
- All Run, Check, Save, Debug and file actions continue through existing Reaper callbacks.

## Verification

```sh
python -m unittest tests.test_studio_2027_ui -v
python -m unittest tests.test_studio_experience -v
```

The visual contract is separate from host-native rendering: Tk owns actual window painting, pointer/keyboard delivery and accessibility exposure.
