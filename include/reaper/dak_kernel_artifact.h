#ifndef REAPER_DAK_KERNEL_ARTIFACT_H
#define REAPER_DAK_KERNEL_ARTIFACT_H

#include "reaper/elf64.h"

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_DAK_KERNEL_IMAGE_MAX_OBJECTS 256U
#define REAPER_DAK_KERNEL_IMAGE_NOTE_SIZE 32U

typedef struct ReaperDakKernelImageInput {
    const ReaperElf64Buffer *objects;
    uint32_t object_count;
    const char *entry_symbol;
    uint64_t image_base;
    uint64_t page_size;
} ReaperDakKernelImageInput;

typedef struct ReaperDakKernelImage {
    ReaperElf64Buffer image;
    uint64_t entry_address;
    uint32_t load_segment_count;
    uint32_t abi_major;
    uint32_t abi_minor;
} ReaperDakKernelImage;

/*
 * Validate DAK-marked x86-64 ET_REL inputs, link them into a static ET_EXEC
 * image, attach the DAK ABI note as PT_NOTE, and pass the result through the
 * ELF loader's W^X/range/entry validation. No code is executed by this API.
 */
ReaperElf64Status reaper_dak_kernel_image_build(
    const ReaperDakKernelImageInput *input,
    ReaperDakKernelImage *output,
    ReaperElf64Error *error
);

/* Validate an already-linked DAK ET_EXEC image and return its load plan facts. */
ReaperElf64Status reaper_dak_kernel_image_verify(
    const ReaperElf64Buffer *image,
    uint64_t *entry_address,
    uint32_t *load_segment_count,
    ReaperElf64Error *error
);

void reaper_dak_kernel_image_destroy(ReaperDakKernelImage *image);

#ifdef __cplusplus
}
#endif

#endif
