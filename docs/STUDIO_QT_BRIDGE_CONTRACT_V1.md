# Reaper Studio Qt Bridge Contract v1

**Schema:** `reaper.studio.qt-bridge.v1`  
**Executable policy:** `frameworks/studio_qt_bridge_contract.rpr`  
**Conformance:** `tests/studio_qt_bridge_contract_conformance.rpr`  
**Maturity:** typed request/event protocol and policy validation; no native bridge binary is included.

## Ownership boundary

Reaper is the sole source of application behavior: state, navigation, data models, action eligibility, confirmation policy, capability decisions and lifecycle transitions. The Qt host is a narrow platform adapter. It creates and displays widgets, maps approved geometry to native windows, delivers native input, publishes the accessibility tree and returns OS events.

The Qt host must not introduce a second product state machine or decide what an application command means. It may reject an unsupported host operation and return an explicit unavailable/failed status.

## Request, response and event protocol

Requests are bounded scalar records. They carry no native pointers, arbitrary code, script fragments or executable QML. A request includes a stable request ID, monotonically increasing per-session sequence, operation, optional window ID, bounded payload and exact required capability.

Supported operations are window.create/show/hide/close, geometry update, restore, focus, accessibility publication, display query and consent-bound screenshot capture.

Host events report window lifecycle, geometry, focus, screen association, DPI, display hot-plug/orientation/refresh rate, keyboard/pointer input, accessibility actions and renderer outcomes. Stale or replayed event sequences are rejected. Responses use an explicit status vocabulary and are correlated by request ID.

The native host authenticates the endpoint and verifies that the requested capability was granted for the current session. A Reaper decision is a preflight result; the Qt host still owns operating-system calls and error reporting.

## Accessibility and lifecycle

Every interactive accessibility node has a stable ID, known role, non-empty accessible name and explicit focusable/enabled flags. A visible widget without an accessibility node is not accepted as complete UI. Window state transitions are explicit: uncreated → created → visible/hidden → closing → closed. Closed windows cannot be revived by a stale message.

## Integration with the Qt host policy

The primary implementation path is Qt Widgets. Qt Quick is renderer-only; Reaper remains the source of state and commands. Python bindings and QML-owned application logic are prohibited by the Reaper-only policy. The host protocol complements Native Windowing v1: display topology and saved logical geometry are validated in Reaper, while the Qt host applies them and returns truthful observations.

## Verification

Run `python -m unittest tests.test_studio_qt_bridge_contract -v`.

This fixture verifies message schemas and policy only. It does not create Qt objects, show a window, deliver keyboard events or publish a platform accessibility tree.
