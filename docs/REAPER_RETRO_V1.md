# Reaper Retro v1 — native classic-game workbench

**Contract:** `reaper.retro/v1`  
**Owner:** Reaper  
**Status:** first native CHIP-8 core and Studio workbench implemented; console adapters remain planned  
**Runtime ABI:** `reaper-retro-c/v1`  
**Native language:** C17  
**Desktop surface:** Reaper Studio / Tkinter

## 1. Purpose

Reaper Retro is a native classic-game emulation workbench embedded in Reaper Studio. It separates platform identity and compatibility policy from machine execution, graphics presentation, audio output and trusted operating-system services.

The first executable target is CHIP-8. It is a compact historical game virtual machine, not a physical console. The workbench establishes a repeatable native ABI and frontend that future console cores can implement without teaching the language compiler about each console's CPU or peripherals.

## 2. Ownership boundaries

| Layer | Owner | Responsibility |
|---|---|---|
| Platform catalog, profile admission, input mapping, compatibility metadata and deterministic test policy | Reaper | Stable machine IDs, versioned contracts, supported-format admission and diagnostics |
| CPU, memory bus, timers, video/audio hardware models and cartridge mapping | Native C17 core per platform | Cycle/state execution, bounded memory, deterministic replay behavior and core-specific tests |
| Desktop rendering, keyboard/controller routing and user-selected file access | Reaper Studio host | Native Tk surfaces, viewport scaling, focus, menus and lifecycle |
| Physical audio devices, controller discovery, durable save storage and privileged services | Trusted platform host / DAK | Device authority, permissions, durable writes and system integration |
| Optional cross-target optimization and low-level device mechanisms | Pytyliki | Explicit native adapters after target-specific evidence exists |

The emulator core has no ambient filesystem, network, process, GPU or audio-device authority. ROM bytes are passed into a bounded memory-loading API. The UI owns the selected path and presentation loop.

## 3. First machine profile: CHIP-8

The `reaper_retro` C17 shared library exposes ABI version 1 through `include/reaper/retro.h`.

| Property | v1 contract |
|---|---:|
| Address space | 4 KiB |
| Program start | `0x200` |
| Maximum image | 3,584 bytes |
| Registers | 16 × 8-bit |
| Index register / program counter | 16-bit API fields, checked against the 4 KiB memory model |
| Call stack | 16 entries |
| Display | 64 × 32 monochrome pixels |
| Input | 16-key hexadecimal keypad |
| Delay / sound timers | 60 Hz countdown state |
| Instruction admission | Explicit bounded cycle budget, maximum 1,000,000 per call |

The core implements the original CHIP-8 instruction families used by classic programs, checked memory accesses, stack faults, deterministic seeded random values, sprite XOR/collision behavior, key wait and timer state. Unsupported or malformed opcodes stop the machine with a stable status code instead of continuing through corrupted state.

CHIP-8 interpreter profiles historically differ in certain quirks. This v1 core documents its selected behavior: Vx-based shifts, 12-bit jump targets, wrapping sprite coordinates and I increment after bulk register transfers is not applied. Future compatibility profiles must be explicit rather than silently changing the default.

The sound timer is modeled. A host audio beeper adapter is not connected in this increment, so the workbench does not claim audible output.

## 4. Native ABI and resource safety

- Opaque machine handles are created and destroyed by the native library.
- The ABI version is checked before a Python host session is opened.
- ROMs are raw data, not native executable modules; the loader accepts only bounded CHIP-8 images through the declared API.
- The Studio adapter accepts `.ch8` and `.c8`. Other ROM extensions are shown in the platform picker but are rejected until their owning core is implemented.
- Framebuffer, debug information and memory inspection use caller-owned buffers with explicit capacities and byte counts.
- CPU execution is synchronous and bounded. The Tk event loop advances short instruction batches; it never starts an unbounded guest loop.
- No bundled game ROMs, commercial BIOS images or copyrighted game assets are included.

## 5. Studio experience

The **Игры / Retro** menu opens a dedicated Retro Workbench window. The layout contains:

- a platform catalog with explicit `ready`, `planned` and `external` maturity labels;
- a pixel-scaled game viewport;
- Open ROM, Run/Pause, Step and Reset actions;
- the standard hexadecimal keypad mapping (`1234/QWER/ASDF/ZXCV`);
- CPU counters, PC, I, stack depth, timers and V0–VF inspection;
- a status line for unavailable cores, rejected images and native execution faults.

The workbench is a separate native Tk window. It does not replace the source editor, debugger or language runtime. Game rendering is presentation-only and does not change Reaper language semantics.

## 6. Platform roadmap and honest maturity

The catalog reserves stable identities for the next adapters:

| Platform family | Core responsibilities required before `ready` | Current state |
|---|---|---|
| CHIP-8 | Interpreter, timers, input and 64×32 framebuffer | **Ready in v1** |
| Game Boy / DMG | LR35902 CPU, cartridge/mapper bus, timer/interrupts, PPU, joypad, DMA and APU | Planned |
| Game Boy Color | DMG compatibility plus CGB banks, color palettes and double-speed behavior | Planned |
| NES / Famicom | 2A03 CPU, PPU, APU, controller port and versioned mapper implementations | Planned |
| SNES / Super Famicom | 65C816, PPU, SPC700/APU, DMA and cartridge coprocessor profiles | Planned |
| Sega Master System | Z80, VDP, PSG and mapper/input contracts | Planned |
| Sega Mega Drive / Genesis | 68000, Z80, VDP, YM2612 and PSG | Planned |
| Atari 2600 | 6507, TIA, RIOT and cycle-sensitive video/input timing | Planned |
| Game Boy Advance | ARM7TDMI, memory bus, video, DMA, timers, input and sound | Planned |
| Arcade boards | Per-board CPU, video, sound, input and ROM-set manifests | Planned |
| MS-DOS / early PC | Explicit host runtime profile and process isolation | External host, not an in-process console core |

A platform changes to `ready` only after its core, ROM/header validation, input, video, audio contract, state persistence plan, deterministic fixtures and host integration tests pass. A catalog row is not an emulator.

## 7. Build and verification

Build the native core and tests with the normal project build:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The native target is `reaper_retro`; its focused CTest executable is `reaper-retro-tests`. Python host/catalog tests are in `tests/test_retro_host.py`.

The first acceptance suite covers arithmetic and BCD, sprite drawing and collision, key wait, 60 Hz timers, ROM format/size boundaries, invalid opcodes, bounded cycle requests and call-stack overflow. Native library discovery is explicit through `REAPER_RETRO_LIBRARY` or the standard build/install paths.

## 8. Deferred gates

1. Add versioned save-state serialization with schema identity and integrity checks.
2. Add host audio output with real-time callback, sample-rate, ownership and no-blocking contracts.
3. Add gamepad discovery through an explicit platform adapter.
4. Implement Game Boy DMG as the first physical console adapter, with CPU/PPU/timer/interrupt/mapper conformance before widening the supported list.
5. Add NES and other console adapters independently; do not route several architectures through one misleading generic CPU core.
6. Add frame pacing and cycle-accurate timing evidence per system.

No game ROM or BIOS image is distributed. Users must provide images they are entitled to use.