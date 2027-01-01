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


## DAK kernel artifact admission

`reaper_dak_kernel_image_build` is the DAK-specific layer above this linker.
It admits only DAK-marked ET_REL inputs with a compatible `.note.dak.abi`, emits
a DAK-marked ET_EXEC with a `PT_NOTE`, and verifies the image through
`reaper_elf64_plan_load`. The result is a statically linked, loader-plan
validated artifact; it is not proof of a Limine boot or a running desktop.
Input SHT_NOTE sections are ignored as loadable data, including assembler-emitted allocatable notes; target-specific image builders validate and re-emit required notes as PT_NOTE metadata.
