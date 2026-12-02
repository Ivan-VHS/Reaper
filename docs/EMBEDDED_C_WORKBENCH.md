# Embedded C workbench

Memory-budget reports reject malformed section sizes instead of clamping negative or coercing text values. They expose signed FLASH/SRAM headroom, so an over-budget link is visible as a negative byte margin while the build remains a diagnostic operation.

Reference MCU profiles, FLASH/SRAM budgets and starter templates are advisory. MMIO is simulated only. No firmware, bootloader, physical register or device is flashed or written. Verify vendor documentation before hardware use.


## Processor/kernel control model

The repository also contains an executable Reaper reference-runtime contract for core lifecycle, wrap-safe timing, pressure response, cooperative quotas, bounded tracing, memory-range checks and verified update staging. It is a deterministic policy model, not a privileged scheduler or hardware backend. See [PROCESSOR_KERNEL_MODEL_V1.md](PROCESSOR_KERNEL_MODEL_V1.md).

## Reaper hardware contract

Project files:

- \`embedded.json\`: target metadata, compiler, flags, source list, memory map and
  reserved stack budget.
- \`linker.ld\`: generated GNU linker script.
- \`src/main.c\`: small freestanding C11 starter.
- \`build/firmware.elf\` and \`build/firmware.map\`: linker outputs. When matching
  GNU \`objcopy\` is installed, the builder also emits \`.bin\` and \`.hex\`.

The builder discovers compilers with \`PATH\` lookup, passes an argv array rather
than a shell command, and applies a timeout. It does not install dependencies.
Source and linker-script paths must remain inside the project directory.
Treat source files, compiler binaries, compiler plugins and toolchain configuration
as trusted: a compiler is native executable code, not a sandbox.

## Memory accounting

FLASH usage = \`.text + .isr_vector + .rodata + .data\`.

SRAM usage = \`.data + .bss + .noinit + configured stack reserve\`.

The section parser uses GNU \`size -A\` when available and falls back to a GNU
linker map parser. The estimate is not a stack high-water measurement; runtime
stack, heap, DMA and vendor-reserved regions need additional project-specific
budgeting. A result over either configured region is returned as an explicit
warning and a non-zero CLI exit code.

## Register and telemetry model

\`RegisterBank\` is an in-memory simulator only. It never dereferences physical
addresses. It can enforce read-only registers and writable masks. \`load_svd\`
imports a common CMSIS-SVD peripheral/register subset (base address, offset,
reset value and access).

The incremental telemetry frame format is:

~~~text
A5 | command:u8 | payload_length:u16_le | payload | crc8:u8
~~~

CRC-8 uses polynomial \`0x07\`, initial value zero. The decoder accepts partial
chunks, discards malformed frames and resynchronizes at the next \`0xA5\` marker.
This is a project-local framing primitive, not a standard MCU boot protocol.

## Studio

The **Embedded C** menu creates a starter project, inspects its profile and runs
the bounded cross-build in a worker thread so the editor remains responsive.
Compiler diagnostics are appended to the Studio output pane. The register and
telemetry classes are available to Python integrations and tests; this first
iteration does not claim an on-chip debugger, live pin sampling, UART upload or
JTAG/SWD support.

## Verification

~~~sh
python -m unittest discover -s tests -p 'test_embedded.py' -v
~~~

The tests cover profile validation, linker generation, project creation,
memory accounting, GCC diagnostic parsing, GNU map/size parsing, SVD metadata,
simulated register permissions and incremental telemetry framing.


## Shared Pytyliki native profile and budget API

The workbench can consume the same MCU profiles and FLASH/SRAM budget
calculation exposed by Pytyliki's public C ABI v1. Reaper's language provides
two opt-in functions:

```reaper
make profiles := pytyliki_embedded_profiles("/absolute/path/libpytyliki_ffi.so")
make budget := pytyliki_embedded_budget("cortex-m4-reference", 8192, 1024, 128, 512, 64, 2048, "/absolute/path/libpytyliki_ffi.so")
emit profiles[0]["id"]
emit budget["flash_fits"]
```

Run the Reaper program with `--allow-native-ffi`. The library path must be
absolute and explicit. Loading a native library executes trusted native code
inside the Reaper process; this is not a sandbox. The bridge validates ABI v1,
copies fixed-size profile fields into Reaper-owned values, validates each
uint64 section size and returns the native overflow-checked budget result.
It does not expose raw MMIO access or flash transport.

The functions are `pytyliki_embedded_profiles(path)` and
`pytyliki_embedded_budget(profile_id, text, rodata, data, bss, noinit, stack, path)`.
The six section sizes are positional non-negative integer byte counts in this
order: text, rodata, data, bss, noinit and reserved stack.
