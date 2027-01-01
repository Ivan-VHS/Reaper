#include "reaper/elf64_link.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LIMINE_ELF_HEADER_SIZE 64u
#define LIMINE_ELF_PHDR_SIZE 56u
#define LIMINE_ELF_SHDR_SIZE 64u
#define LIMINE_ELF_ET_EXEC 2u
#define LIMINE_ELF_EM_X86_64 62u
#define LIMINE_ELF_PT_NULL 0u
#define LIMINE_ELF_PT_LOAD 1u
#define LIMINE_ELF_PT_NOTE 4u
#define LIMINE_ELF_PF_R 4u
#define LIMINE_ELF_SHT_PROGBITS 1u
#define LIMINE_ELF_SHF_WRITE 1u
#define LIMINE_ELF_SHF_ALLOC 2u
#define LIMINE_ELF_SHF_EXECINSTR 4u
#define LIMINE_MAX_REQUEST_SECTIONS 4096u
#define LIMINE_MAX_PAGE_SIZE (2u * 1024u * 1024u)

static uint16_t read16(const uint8_t *bytes) {
    return (uint16_t)((uint16_t)bytes[0] | ((uint16_t)bytes[1] << 8u));
}

static uint32_t read32(const uint8_t *bytes) {
    uint32_t value = 0u;
    for (unsigned i = 0u; i < 4u; ++i) {
        value |= (uint32_t)bytes[i] << (i * 8u);
    }
    return value;
}

static uint64_t read64(const uint8_t *bytes) {
    uint64_t value = 0u;
    for (unsigned i = 0u; i < 8u; ++i) {
        value |= (uint64_t)bytes[i] << (i * 8u);
    }
    return value;
}

static void write16(uint8_t *bytes, uint16_t value) {
    for (unsigned i = 0u; i < 2u; ++i) {
        bytes[i] = (uint8_t)(value >> (i * 8u));
    }
}

static void write32(uint8_t *bytes, uint32_t value) {
    for (unsigned i = 0u; i < 4u; ++i) {
        bytes[i] = (uint8_t)(value >> (i * 8u));
    }
}

static void write64(uint8_t *bytes, uint64_t value) {
    for (unsigned i = 0u; i < 8u; ++i) {
        bytes[i] = (uint8_t)(value >> (i * 8u));
    }
}

static int range_ok(uint64_t offset, uint64_t length, uint64_t total) {
    return offset <= total && length <= total - offset;
}

static int checked_add(uint64_t left, uint64_t right, uint64_t *result) {
    if (left > UINT64_MAX - right) {
        return 0;
    }
    *result = left + right;
    return 1;
}

static int power_of_two(uint64_t value) {
    return value != 0u && (value & (value - 1u)) == 0u;
}

static int checked_align(uint64_t value, uint64_t alignment, uint64_t *result) {
    uint64_t mask;
    if (!power_of_two(alignment)) {
        return 0;
    }
    mask = alignment - 1u;
    if (value > UINT64_MAX - mask) {
        return 0;
    }
    *result = (value + mask) & ~mask;
    return 1;
}

static int canonical_x86_64(uint64_t address) {
    const uint64_t upper = address >> 48u;
    const int sign = (int)((address >> 47u) & 1u);
    return sign != 0 ? upper == UINT64_C(0xffff) : upper == 0u;
}

static ReaperElf64Status fail(
    ReaperElf64Error *error,
    uint32_t index,
    ReaperElf64Status status,
    const char *message
) {
    if (error != NULL) {
        error->item_index = index;
        (void)snprintf(error->message, sizeof error->message, "%s", message);
    }
    return status;
}

static int section_name(
    const uint8_t *strings,
    uint64_t strings_size,
    uint32_t name_offset,
    const char **name_out
) {
    const char *name;
    if ((uint64_t)name_offset >= strings_size) {
        return 0;
    }
    name = (const char *)(strings + name_offset);
    if (memchr(name, '\0', (size_t)(strings_size - name_offset)) == NULL) {
        return 0;
    }
    *name_out = name;
    return 1;
}


static ReaperElf64Status apply_limine_profile(
    ReaperElf64Buffer *image,
    uint64_t virtual_base,
    uint64_t physical_base,
    uint64_t page_size,
    ReaperElf64Error *error
) {
    uint8_t *old_file;
    uint8_t *new_file = NULL;
    uint16_t *request_sections = NULL;
    uint64_t *request_relative = NULL;
    uint8_t *request_phdr_mask = NULL;
    uint64_t old_size;
    uint64_t phoff;
    uint64_t shoff;
    uint64_t shstr_offset;
    uint64_t shstr_size;
    uint64_t shstr_header_offset;
    uint64_t group_alignment;
    uint64_t group_size = 0u;
    uint64_t maximum_memory_end = 0u;
    uint64_t request_memory_offset;
    uint64_t request_memory_end;
    uint64_t request_virtual_end;
    uint64_t request_physical_end;
    uint64_t request_file_offset;
    uint64_t new_shstr_offset;
    uint64_t new_shoff;
    uint64_t new_size;
    uint16_t phnum;
    uint16_t shnum;
    uint16_t shstrndx;
    uint16_t start_section = UINT16_MAX;
    uint16_t end_section = UINT16_MAX;
    uint32_t ordinary_request_count = 0u;
    uint32_t request_count = 0u;
    uint16_t first_request_phdr = UINT16_MAX;
    ReaperElf64Status status = REAPER_ELF64_OK;

    if (image == NULL || image->data == NULL || image->size < LIMINE_ELF_HEADER_SIZE) {
        return fail(error, 0u, REAPER_ELF64_INVALID_ARGUMENT,
                    "Limine profile requires a complete linked ELF64 image");
    }
    if (!canonical_x86_64(virtual_base) ||
        (virtual_base >> 47u) == 0u ||
        physical_base >= (UINT64_C(1) << 52u) ||
        (virtual_base & (page_size - 1u)) != 0u ||
        (physical_base & (page_size - 1u)) != 0u) {
        return fail(error, 0u, REAPER_ELF64_INVALID_ARGUMENT,
                    "Limine virtual base must be canonical high-half and both bases must be page-aligned");
    }

    old_file = image->data;
    old_size = image->size;
    if (old_file[0] != 0x7fu || old_file[1] != 'E' ||
        old_file[2] != 'L' || old_file[3] != 'F' ||
        old_file[4] != 2u || old_file[5] != 1u ||
        read16(old_file + 16u) != LIMINE_ELF_ET_EXEC ||
        read16(old_file + 18u) != LIMINE_ELF_EM_X86_64) {
        return fail(error, 0u, REAPER_ELF64_UNSUPPORTED,
                    "generic linker output is not little-endian x86-64 ELF64 ET_EXEC");
    }

    phoff = read64(old_file + 32u);
    shoff = read64(old_file + 40u);
    phnum = read16(old_file + 56u);
    shnum = read16(old_file + 60u);
    shstrndx = read16(old_file + 62u);
    if (read16(old_file + 54u) != LIMINE_ELF_PHDR_SIZE ||
        read16(old_file + 58u) != LIMINE_ELF_SHDR_SIZE ||
        phnum == 0u || shnum < 2u || shstrndx >= shnum ||
        !range_ok(phoff, (uint64_t)phnum * LIMINE_ELF_PHDR_SIZE, old_size) ||
        !range_ok(shoff, (uint64_t)shnum * LIMINE_ELF_SHDR_SIZE, old_size)) {
        return fail(error, 0u, REAPER_ELF64_INVALID_ARGUMENT,
                    "generic linker emitted malformed ELF program or section headers");
    }

    shstr_header_offset = shoff + (uint64_t)shstrndx * LIMINE_ELF_SHDR_SIZE;
    const uint8_t *old_shstr_header = old_file + (size_t)shstr_header_offset;
    if (read32(old_shstr_header + 4u) != 3u) {
        return fail(error, shstrndx, REAPER_ELF64_INVALID_ARGUMENT,
                    "ELF section-name index does not reference SHT_STRTAB");
    }
    shstr_offset = read64(old_shstr_header + 24u);
    shstr_size = read64(old_shstr_header + 32u);
    if (shstr_size == 0u || shstr_size > UINT32_MAX ||
        !range_ok(shstr_offset, shstr_size, old_size) ||
        shstr_offset > shoff || shstr_offset + shstr_size > shoff) {
        return fail(error, shstrndx, REAPER_ELF64_RANGE_ERROR,
                    "ELF section-name string table is outside the linked image");
    }

    request_sections = (uint16_t *)calloc(shnum, sizeof *request_sections);
    request_relative = (uint64_t *)calloc(shnum, sizeof *request_relative);
    request_phdr_mask = (uint8_t *)calloc(phnum, sizeof *request_phdr_mask);
    if (request_sections == NULL || request_relative == NULL ||
        request_phdr_mask == NULL) {
        status = fail(error, 0u, REAPER_ELF64_OUT_OF_MEMORY,
                      "cannot allocate bounded Limine section map");
        goto done;
    }

    const uint8_t *strings = old_file + (size_t)shstr_offset;
    for (uint16_t i = 1u; i < shnum; ++i) {
        const uint8_t *header = old_file + (size_t)shoff +
            (size_t)i * LIMINE_ELF_SHDR_SIZE;
        const char *name = NULL;
        const uint32_t name_offset = read32(header);
        if (!section_name(strings, shstr_size, name_offset, &name)) {
            status = fail(error, i, REAPER_ELF64_INVALID_ARGUMENT,
                          "ELF contains an invalid section name");
            goto done;
        }
        if (strcmp(name, ".limine_requests_start") != 0 &&
            strcmp(name, ".limine_requests") != 0 &&
            strcmp(name, ".limine_requests_end") != 0) {
            continue;
        }
        if (read32(header + 4u) != LIMINE_ELF_SHT_PROGBITS ||
            (read64(header + 8u) & LIMINE_ELF_SHF_ALLOC) == 0u ||
            (read64(header + 8u) &
             (LIMINE_ELF_SHF_WRITE | LIMINE_ELF_SHF_EXECINSTR)) != 0u ||
            read64(header + 32u) == 0u) {
            status = fail(error, i, REAPER_ELF64_UNSUPPORTED,
                          "Limine request sections must be non-empty read-only allocated PROGBITS");
            goto done;
        }
        const uint64_t alignment = read64(header + 48u);
        if (alignment > page_size ||
            (alignment > 1u && !power_of_two(alignment))) {
            status = fail(error, i, REAPER_ELF64_UNSUPPORTED,
                          "Limine request section alignment must be a power of two no larger than the page size");
            goto done;
        }
        if (strcmp(name, ".limine_requests_start") == 0) {
            if (start_section != UINT16_MAX) {
                status = fail(error, i, REAPER_ELF64_DUPLICATE_SYMBOL,
                              "duplicate .limine_requests_start marker section");
                goto done;
            }
            start_section = i;
        } else if (strcmp(name, ".limine_requests_end") == 0) {
            if (end_section != UINT16_MAX) {
                status = fail(error, i, REAPER_ELF64_DUPLICATE_SYMBOL,
                              "duplicate .limine_requests_end marker section");
                goto done;
            }
            end_section = i;
        } else {
            if (++ordinary_request_count > LIMINE_MAX_REQUEST_SECTIONS) {
                status = fail(error, i, REAPER_ELF64_RANGE_ERROR,
                              "too many Limine request sections");
                goto done;
            }
        }
    }
    if (start_section == UINT16_MAX || end_section == UINT16_MAX ||
        ordinary_request_count == 0u) {
        status = fail(error, 0u, REAPER_ELF64_INVALID_ARGUMENT,
                      "Limine profile requires start, request and end marker sections");
        goto done;
    }

    request_sections[request_count++] = start_section;
    for (uint16_t i = 1u; i < shnum; ++i) {
        const uint8_t *header = old_file + (size_t)shoff +
            (size_t)i * LIMINE_ELF_SHDR_SIZE;
        const char *name = NULL;
        if (!section_name(strings, shstr_size, read32(header), &name)) {
            status = fail(error, i, REAPER_ELF64_INVALID_ARGUMENT,
                          "ELF contains an invalid section name");
            goto done;
        }
        if (strcmp(name, ".limine_requests") == 0) {
            request_sections[request_count++] = i;
        }
    }
    request_sections[request_count++] = end_section;

    group_alignment = page_size;
    for (uint32_t i = 0u; i < request_count; ++i) {
        const uint8_t *header = old_file + (size_t)shoff +
            (size_t)request_sections[i] * LIMINE_ELF_SHDR_SIZE;
        uint64_t alignment = read64(header + 48u);
        if (alignment < 8u) alignment = 8u;
        if (alignment > group_alignment) group_alignment = alignment;
    }

    for (uint32_t i = 0u; i < request_count; ++i) {
        const uint16_t section_index = request_sections[i];
        const uint8_t *header = old_file + (size_t)shoff +
            (size_t)section_index * LIMINE_ELF_SHDR_SIZE;
        const uint64_t offset = read64(header + 24u);
        const uint64_t size = read64(header + 32u);
        if (!range_ok(offset, size, old_size)) {
            status = fail(error, section_index, REAPER_ELF64_RANGE_ERROR,
                          "Limine request section payload exceeds the linked image");
            goto done;
        }
        uint64_t alignment = read64(header + 48u);
        if (alignment < 8u) alignment = 8u;
        if (!checked_align(group_size, alignment, &group_size)) {
            status = fail(error, section_index, REAPER_ELF64_RANGE_ERROR,
                          "Limine request section layout overflows");
            goto done;
        }
        request_relative[i] = group_size;
        if (!checked_add(group_size, size, &group_size)) {
            status = fail(error, section_index, REAPER_ELF64_RANGE_ERROR,
                          "Limine request section layout overflows");
            goto done;
        }

        uint16_t matched_phdr = UINT16_MAX;
        for (uint16_t pi = 0u; pi < phnum; ++pi) {
            const uint8_t *program = old_file + (size_t)phoff +
                (size_t)pi * LIMINE_ELF_PHDR_SIZE;
            if (read32(program) != LIMINE_ELF_PT_LOAD ||
                read64(program + 8u) != offset ||
                read64(program + 32u) != size ||
                read64(program + 40u) != size) {
                continue;
            }
            if (matched_phdr != UINT16_MAX) {
                status = fail(error, section_index, REAPER_ELF64_INVALID_ARGUMENT,
                              "Limine request section is mapped by multiple PT_LOAD segments");
                goto done;
            }
            matched_phdr = pi;
        }
        if (matched_phdr == UINT16_MAX ||
            request_phdr_mask[matched_phdr] != 0u) {
            status = fail(error, section_index, REAPER_ELF64_INVALID_ARGUMENT,
                          "Limine request section has no unique allocated PT_LOAD segment");
            goto done;
        }
        const uint8_t *program = old_file + (size_t)phoff +
            (size_t)matched_phdr * LIMINE_ELF_PHDR_SIZE;
        if (read32(program + 4u) != LIMINE_ELF_PF_R) {
            status = fail(error, section_index, REAPER_ELF64_UNSUPPORTED,
                          "Limine request segment must be read-only");
            goto done;
        }
        request_phdr_mask[matched_phdr] = 1u;
        if (first_request_phdr == UINT16_MAX) {
            first_request_phdr = matched_phdr;
        }
    }

    for (uint16_t pi = 0u; pi < phnum; ++pi) {
        const uint8_t *program = old_file + (size_t)phoff +
            (size_t)pi * LIMINE_ELF_PHDR_SIZE;
        if (read32(program) != LIMINE_ELF_PT_LOAD ||
            request_phdr_mask[pi] != 0u) {
            continue;
        }
        const uint64_t virtual_address = read64(program + 16u);
        const uint64_t memory_size = read64(program + 40u);
        uint64_t end = 0u;
        if (virtual_address < virtual_base ||
            !checked_add(virtual_address - virtual_base, memory_size, &end)) {
            status = fail(error, pi, REAPER_ELF64_RANGE_ERROR,
                          "existing Limine PT_LOAD address range is invalid");
            goto done;
        }
        if (end > maximum_memory_end) {
            maximum_memory_end = end;
        }
    }

    if (!checked_align(maximum_memory_end, group_alignment,
                       &request_memory_offset) ||
        !checked_add(request_memory_offset, group_size, &request_memory_end) ||
        !checked_add(virtual_base, request_memory_end, &request_virtual_end) ||
        !checked_add(physical_base, request_memory_end, &request_physical_end) ||
        !checked_align(shstr_offset, group_alignment, &request_file_offset) ||
        !checked_add(request_file_offset, group_size, &new_shstr_offset) ||
        new_shstr_offset < shstr_offset ||
        request_memory_end == 0u ||
        !canonical_x86_64(request_virtual_end - 1u) ||
        request_physical_end > (UINT64_C(1) << 52u)) {
        status = fail(error, 0u, REAPER_ELF64_RANGE_ERROR,
                      "Limine request segment placement overflows");
        goto done;
    }
    const uint64_t insertion_size = new_shstr_offset - shstr_offset;
    if (!checked_add(old_size, insertion_size, &new_size) ||
        !checked_add(shoff, insertion_size, &new_shoff) ||
        new_size > (uint64_t)SIZE_MAX ||
        new_shstr_offset > new_shoff ||
        !range_ok(shstr_offset, shstr_size, shoff)) {
        status = fail(error, 0u, REAPER_ELF64_RANGE_ERROR,
                      "final Limine image exceeds addressable ranges");
        goto done;
    }

    new_file = (uint8_t *)calloc((size_t)new_size, 1u);
    if (new_file == NULL) {
        status = fail(error, 0u, REAPER_ELF64_OUT_OF_MEMORY,
                      "cannot allocate final Limine ELF image");
        goto done;
    }
    memcpy(new_file, old_file, (size_t)shstr_offset);
    for (uint32_t i = 0u; i < request_count; ++i) {
        const uint16_t section_index = request_sections[i];
        const uint8_t *header = old_file + (size_t)shoff +
            (size_t)section_index * LIMINE_ELF_SHDR_SIZE;
        const uint64_t source_offset = read64(header + 24u);
        const uint64_t size = read64(header + 32u);
        memcpy(new_file + (size_t)request_file_offset +
                   (size_t)request_relative[i],
               old_file + (size_t)source_offset, (size_t)size);
    }
    memcpy(new_file + (size_t)new_shstr_offset,
           old_file + (size_t)shstr_offset,
           (size_t)(old_size - shstr_offset));

    uint8_t *new_phdrs = new_file + (size_t)phoff;
    for (uint16_t pi = 0u; pi < phnum; ++pi) {
        uint8_t *program = new_phdrs + (size_t)pi * LIMINE_ELF_PHDR_SIZE;
        if (request_phdr_mask[pi] != 0u) {
            if (pi == first_request_phdr) {
                memset(program, 0, LIMINE_ELF_PHDR_SIZE);
                write32(program, LIMINE_ELF_PT_LOAD);
                write32(program + 4u, LIMINE_ELF_PF_R);
                write64(program + 8u, request_file_offset);
                write64(program + 16u, virtual_base + request_memory_offset);
                write64(program + 24u, physical_base + request_memory_offset);
                write64(program + 32u, group_size);
                write64(program + 40u, group_size);
                write64(program + 48u, group_alignment);
            } else {
                memset(program, 0, LIMINE_ELF_PHDR_SIZE);
                write32(program, LIMINE_ELF_PT_NULL);
            }
            continue;
        }
        if (read32(program) == LIMINE_ELF_PT_LOAD) {
            const uint64_t file_offset = read64(program + 8u);
            const uint64_t virtual_address = read64(program + 16u);
            const uint64_t file_size = read64(program + 32u);
            const uint64_t memory_size = read64(program + 40u);
            uint64_t virtual_end = 0u;
            if (virtual_address < virtual_base || memory_size == 0u ||
                file_size > memory_size ||
                !range_ok(file_offset, file_size, old_size) ||
                !checked_add(virtual_address, memory_size, &virtual_end) ||
                !canonical_x86_64(virtual_end - 1u)) {
                status = fail(error, pi, REAPER_ELF64_RANGE_ERROR,
                              "PT_LOAD virtual or file range is invalid for the Limine high-half profile");
                goto done;
            }
            const uint64_t relative = virtual_address - virtual_base;
            uint64_t physical_address = 0u;
            uint64_t physical_end = 0u;
            if (!checked_add(physical_base, relative, &physical_address) ||
                !checked_add(physical_address, memory_size, &physical_end) ||
                physical_end > (UINT64_C(1) << 52u)) {
                status = fail(error, pi, REAPER_ELF64_RANGE_ERROR,
                              "PT_LOAD physical address range exceeds x86-64 physical address limits");
                goto done;
            }
            write64(program + 24u, physical_address);
        }
    }

    uint8_t *new_shstr_header = new_file + (size_t)new_shoff +
        (size_t)shstrndx * LIMINE_ELF_SHDR_SIZE;
    write64(new_shstr_header + 24u, new_shstr_offset);

    for (uint32_t i = 0u; i < request_count; ++i) {
        const uint16_t section_index = request_sections[i];
        const uint64_t virtual_address =
            virtual_base + request_memory_offset + request_relative[i];
        const uint64_t file_offset =
            request_file_offset + request_relative[i];
        uint8_t *new_header = new_file + (size_t)new_shoff +
            (size_t)section_index * LIMINE_ELF_SHDR_SIZE;
        write64(new_header + 16u, virtual_address);
        write64(new_header + 24u, file_offset);
    }

    write64(new_file + 40u, new_shoff);
    free(old_file);
    image->data = new_file;
    image->size = new_size;
    new_file = NULL;

done:
    free(new_file);
    free(request_sections);
    free(request_relative);
    free(request_phdr_mask);
    return status;
}

ReaperElf64Status reaper_elf64_link_limine(
    const ReaperElf64LimineLinkInput *input,
    ReaperElf64Buffer *output,
    ReaperElf64Error *error
) {
    ReaperElf64LinkInput generic;
    ReaperElf64Status status;
    uint64_t page_size;

    if (output != NULL) {
        output->data = NULL;
        output->size = 0u;
    }
    if (error != NULL) {
        error->item_index = 0u;
        error->message[0] = '\0';
    }
    if (input == NULL || output == NULL || input->objects == NULL ||
        input->object_count == 0u || input->entry_symbol == NULL ||
        input->entry_symbol[0] == '\0') {
        return fail(error, 0u, REAPER_ELF64_INVALID_ARGUMENT,
                    "Limine link input, objects, entry symbol and output are required");
    }
    page_size = input->page_size == 0u ? 4096u : input->page_size;
    if (!power_of_two(page_size) || page_size > LIMINE_MAX_PAGE_SIZE ||
        !canonical_x86_64(input->virtual_base) ||
        (input->virtual_base >> 47u) == 0u ||
        input->physical_base >= (UINT64_C(1) << 52u) ||
        (input->virtual_base & (page_size - 1u)) != 0u ||
        (input->physical_base & (page_size - 1u)) != 0u) {
        return fail(error, 0u, REAPER_ELF64_INVALID_ARGUMENT,
                    "Limine profile requires aligned high-half virtual and 52-bit physical bases");
    }

    generic.objects = input->objects;
    generic.object_count = input->object_count;
    generic.entry_symbol = input->entry_symbol;
    generic.image_base = input->virtual_base;
    generic.page_size = page_size;
    status = reaper_elf64_link(&generic, output, error);
    if (status != REAPER_ELF64_OK) {
        return status;
    }

    status = apply_limine_profile(
        output, input->virtual_base, input->physical_base, page_size, error
    );
    if (status != REAPER_ELF64_OK) {
        reaper_elf64_buffer_destroy(output);
        return status;
    }
    return REAPER_ELF64_OK;
}
