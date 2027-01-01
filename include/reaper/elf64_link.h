#ifndef REAPER_ELF64_LINK_H
#define REAPER_ELF64_LINK_H

#include "reaper/elf64.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    const ReaperElf64Buffer *objects;
    uint32_t object_count;
    const char *entry_symbol;
    uint64_t image_base;
    uint64_t page_size;
} ReaperElf64LinkInput;

/*
 * Limine x86-64 profile. The virtual base is a canonical high-half address;
 * the physical base is the boot-time load address. The three request ranges
 * are retained as named sections and consolidated into one contiguous
 * read-only PT_LOAD range in start/requests/end order.
 */
typedef struct {
    const ReaperElf64Buffer *objects;
    uint32_t object_count;
    const char *entry_symbol;
    uint64_t virtual_base;
    uint64_t physical_base;
    uint64_t page_size;
} ReaperElf64LimineLinkInput;

/* Generic static multi-object x86-64 linker with retained section headers. */
ReaperElf64Status reaper_elf64_link(
    const ReaperElf64LinkInput *input,
    ReaperElf64Buffer *output,
    ReaperElf64Error *error
);

/* Static Limine kernel linker: high-half VMAs, low physical load addresses. */
ReaperElf64Status reaper_elf64_link_limine(
    const ReaperElf64LimineLinkInput *input,
    ReaperElf64Buffer *output,
    ReaperElf64Error *error
);

#ifdef __cplusplus
}
#endif

#endif
