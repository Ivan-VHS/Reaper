# Reaper Studio command dispatch v1

**Status:** native dispatch core implemented; end-to-end Studio integration remains unverified.
**Owner:** Reaper.
**Implementation:** C17 in `include/reaper/command_palette.h` and `src/command_palette.c`.

## Separate search from execution

`reaper_palette_rank` ranks display candidates; it never executes a match. `reaper_palette_dispatch` accepts only the exact stable identifier from the selected row. A fuzzy query, label, or untrusted display string is never treated as an executable target.

## Registry

Each `ReaperPaletteAction` contains the existing search metadata, a required capability mask, an effect class, and a host-owned callback plus opaque context. IDs are bounded to 96 ASCII bytes, start with a lower-case letter, and continue with lower-case letters, digits, `.`, `_`, or `-`. Labels and keywords keep the 192-byte bounds. Registries contain 1–512 actions and must have unique IDs.

Hosts should validate an immutable registry before exposing it to Studio. Dispatch revalidates it as a fail-closed boundary. Unknown effects, unknown permission bits, duplicate IDs, malformed identifiers, missing handlers, and overlong fields invalidate the registry.

## Effects and grants

| Effect | Required grant |
|---|---|
| `PURE` | none |
| `WORKSPACE` | `REAPER_PALETTE_CAP_WORKSPACE` |
| `FILE_READ` | `REAPER_PALETTE_CAP_FILE_READ` |
| `FILE_WRITE` | `REAPER_PALETTE_CAP_FILE_WRITE` |
| `PROCESS` | `REAPER_PALETTE_CAP_PROCESS` |
| `NETWORK` | `REAPER_PALETTE_CAP_NETWORK` |

An effectful action must include the matching capability; extra required capabilities may narrow access further. Pure actions must declare no capabilities. The host passes explicit grants on each dispatch. The core does not prompt for elevation, open files, spawn processes, access the network, or perform workspace operations; those remain responsibilities of the callback's approved host service.

## Results and behavior

`reaper_palette_dispatch` returns `OK`, `INVALID_ARGUMENT`, `INVALID_REGISTRY`, `NOT_FOUND`, `CAPABILITY_DENIED`, or `HANDLER_FAILED`. When supplied, `selected_index` is first set to `REAPER_PALETTE_NO_SELECTION`, then populated only after an exact match. Denied commands remain inspectable but their callbacks are never called. Invalid inputs, invalid registries, missing IDs, and missing grants never invoke a handler.

The existing `ReaperPaletteCommand` layout and `reaper_palette_rank` signature remain source-compatible. Consumers may continue to rank without registering callbacks.

## Maturity boundary

This is a native authorization-aware dispatch primitive, not proof of complete command-palette UI integration. Keyboard navigation, screen-reader/accessibility-tree exposure, third-party command contribution, recent-command persistence, and end-to-end Studio wiring still require dedicated integration tests.

## Verification

`tests/test_command_palette.c` covers existing ranking behavior and positive, negative, malformed, and boundary dispatch cases, including callback failure propagation, denied grants, duplicate IDs, unsupported effects, invalid identifiers, oversized registries, and overlong IDs.

Focused local check:

```sh
cc -std=c17 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror -UNDEBUG \
  -Iinclude src/command_palette.c tests/test_command_palette.c \
  -o command-palette-tests
./command-palette-tests
```

A focused pass does not imply that the full repository suite or GUI accessibility integration has been verified.
