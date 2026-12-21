# Reaper Studio Native Windowing v1

**Schema:** `reaper.studio-native-windowing.v1`  
**Executable source:** `frameworks/studio_native_windowing.rpr`  
**Conformance:** `tests/studio_native_windowing_conformance.rpr`  
**Maturity:** Reaper-native policy and geometry planning; native rendering and operating-system integration require a host adapter.

## Why this layer exists

Studio already has responsive layout, visual component, dimension and adaptive-experience contracts. This module closes the missing policy gap between a logical workspace and the display topology that a native desktop host reports.

Reaper owns stable descriptors, validation, per-monitor scale policy, saved-window recovery and evidence gates. A native host must still create real windows, receive platform display/DPI events, apply geometry, publish the accessibility tree, route input and capture pixels. A valid Reaper restore plan is not proof that the OS moved a window.

## Coordinate and display contract

Coordinates and window dimensions are logical desktop pixels. The virtual desktop may begin at a negative X or Y coordinate. Do not normalize every monitor origin to zero and do not multiply persisted window geometry by a monitor scale when saving it.

A screen descriptor is:

`[schema, id, x, y, width, height, scale_milli, refresh_hz, connected, primary, orientation, work_x, work_y, work_width, work_height]`

The active topology is limited to 16 connected screens, requires unique stable IDs and exactly one primary screen, and validates each screen's usable work area against its full geometry. Supported scale factors cover 100%, 125%, 150%, 175%, 200%, 250% and 300%; intermediate per-monitor values within the 100–300% range are also accepted by the integer-per-mille contract. Refresh rates are supplied by the host and are not assumed to be fixed at 60 Hz.

A window descriptor is:

`[schema, id, saved_screen_id, x, y, width, height, minimum_width, minimum_height, state, visible]`

The saved geometry is clamped only when restoring. If the saved display is no longer connected, the plan selects the current primary display. If that display's work area cannot satisfy the declared minimum size, restoration fails closed rather than creating an unusable window.

## DPI behavior

- Keep persisted geometry in logical pixels.
- Recompute the projected device-pixel extent from the selected screen's scale.
- Let the Qt/OS host apply its documented scale rounding policy; do not round in Reaper twice.
- Re-evaluate on a screen-change notification and when the window moves between screens.
- Keep icon assets vector-first; use raster density variants only as a host resource fallback.
- Treat mixed-DPI movement, fractional scaling, orientation changes and hot-plug as first-class test cases.

The Reaper projection function reports a possibly fractional device-pixel extent and explicitly marks the host-rounding responsibility. The host owns Per-Monitor-V2 awareness, platform DPI events and non-client-area scaling.

## Native acceptance evidence

The evidence record has independent gates for a real native window, screenshot capture, accessibility tree inspection, keyboard/input delivery, the full DPI matrix, mixed DPI, multiple monitors, hot-plug restore, a virtual-machine run, physical-hardware run and visual regression. Any missing result leaves acceptance incomplete.

The conformance fixture tests Reaper policy only. It intentionally cannot mark a native UI verified. Tests for Spy++/Inspect.exe or UI Automation on Windows, xdotool/wmctrl/xprop on X11/XWayland, ydotool/wlr-randr/kscreen-doctor on Wayland, Xvfb/Xephyr, virtual machines and physical devices must be executed by the native host CI or release qualification workflow.

## Verification

Run the repository's Reaper test suite:

`python -m unittest tests.test_studio_native_windowing -v`

A passing test proves the descriptor, topology, DPI projection and restore-plan rules in this Reaper reference-runtime slice. It does not prove Qt Widgets/Quick integration, real OS windows, screen capture, hardware behavior or accessibility conformance.
