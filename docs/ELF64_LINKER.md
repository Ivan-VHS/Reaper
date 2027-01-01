# Native ELF64 writer and static linker

Reaper's ELF64 track contains a deterministic ET_REL writer and a bounded static x86-64 linker.

The linker merges .text, .rodata, .data and .bss, resolves local/global/weak symbols, applies R_X86_64_64, PC32, PLT32, 32 and 32S relocations, and emits a loadable ET_EXEC image with four PT_LOAD headers. Its entry point must resolve to a symbol inside .text.

This first target is static Linux x86-64. It does not implement PT_INTERP, dynamic libraries, archive extraction, GOT synthesis, TLS, unwind metadata, C runtime startup or PIE/ASLR. It expects a self-contained entry routine such as _start.

The static linker consumes the in-memory ET_REL object model. Reaper's scalar AOT compiler still emits C17 and calls the host compiler, so direct source-to-ELF lowering is not yet connected.

The linked ET_EXEC now retains an ELF section-header table and section-name
string table for each allocated input section plus SHT_NOTE metadata. Note
payloads are preserved in their own read-only PT_NOTE segments; they are not
folded into PT_LOAD. This lets downstream inspection see Limine request section
names rather than receiving a deliberately section-header-free image.

The generic profile still uses the same address for p_vaddr and p_paddr and
retains a header PT_LOAD. This is not yet the dedicated high-half Limine kernel
profile; that profile must additionally support a distinct physical load base,
a request-section layout beginning at the kernel virtual base, and the linker
symbols required by the DAK linker script.


## Limine high-half x86-64 profile

`reaper_elf64_link_limine` is a separate entry point for kernel images that
use Limine's 64-bit ELF handoff. It accepts an aligned canonical high-half
virtual base and an independent physical load base. It first uses the generic
static linker, then remaps the resulting PT_LOAD physical addresses while
retaining high-half VMAs.

The Limine profile requires exactly one `.limine_requests_start` and
`.limine_requests_end` section, plus at least one `.limine_requests`
section. These sections must be non-empty, allocated, read-only PROGBITS.
The profile preserves their section headers and payloads, consolidates them
in start/request/end order into one contiguous read-only PT_LOAD, and turns
the former per-section request load entries into PT_NULL entries. All other
PT_LOAD segments receive physical addresses derived from the configured
physical base; virtual addresses and the ELF entry remain in the high half.

`native-elf64-limine-linker` verifies the high-half ELF entry, distinct
physical addresses, one grouped request load segment, section ordering and
payload integrity, and rejection of missing marker sections.

This profile does not yet synthesize the full symbol set of the DAK kernel
linker script (`__kernel_start/end`, text/rodata/data boundaries and request
range symbols). The current DAK boot workflow still uses its pinned LLD
linker script; replacing it requires those symbols and exact PT_LOAD parity
to be qualified against the DAK kernel's existing Limine ABI.

The profile also validates all non-request PT_LOAD file/memory ranges,
requires canonical high-half virtual extents, enforces the x86-64 52-bit
physical-address bound and preserves p_vaddr while deriving p_paddr from the
requested physical base. Its dedicated test exercises a distinct
virtual/physical mapping and rejects a kernel object set without the required
markers.


## DAK kernel artifact admission

`reaper_dak_kernel_image_build` is the DAK-specific layer above this linker.
It admits only DAK-marked ET_REL inputs with a compatible `.note.dak.abi`, emits
a DAK-marked ET_EXEC with a `PT_NOTE`, and verifies the image through
`reaper_elf64_plan_load`. The result is a statically linked, loader-plan
validated artifact; it is not proof of a Limine boot or a running desktop.
Input SHT_NOTE sections are ignored as loadable data, including assembler-emitted allocatable notes; target-specific image builders validate and re-emit required notes as PT_NOTE metadata.
