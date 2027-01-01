#include "reaper/dak_kernel_artifact.h"

#include "reaper/dak_abi.h"
#include "reaper/elf64_link.h"
#include "reaper/elf64_loader.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ELF_HEADER_SIZE 64u
#define ELF_PROGRAM_HEADER_SIZE 56u
#define ELF_SECTION_HEADER_SIZE 64u
#define ELF_ET_REL 1u
#define ELF_ET_EXEC 2u
#define ELF_EM_X86_64 62u
#define ELF_EV_CURRENT 1u
#define ELF_SHT_STRTAB 3u
#define ELF_SHT_NOTE 7u
#define ELF_PT_LOAD 1u
#define ELF_PT_NOTE 4u
#define ELF_PF_R 4u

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

static int add_u64(uint64_t left, uint64_t right, uint64_t *result) {
    if (left > UINT64_MAX - right) {
        return 0;
    }
    *result = left + right;
    return 1;
}

static ReaperElf64Status fail(
    ReaperElf64Error *error,
    uint32_t item_index,
    ReaperElf64Status status,
    const char *message
) {
    if (error != NULL) {
        error->item_index = item_index;
        (void)snprintf(error->message, sizeof error->message, "%s", message);
    }
    return status;
}

static void make_note(uint8_t note[REAPER_DAK_KERNEL_IMAGE_NOTE_SIZE]) {
    memset(note, 0, REAPER_DAK_KERNEL_IMAGE_NOTE_SIZE);
    write32(note, 4u);
    write32(note + 4u, 16u);
    write32(note + 8u, REAPER_DABI64_NOTE_TYPE);
    memcpy(note + 12u, "DAK", 4u);
    write32(note + 16u, REAPER_DABI64_MAJOR);
    write32(note + 20u, REAPER_DABI64_MINOR);
    write32(note + 24u, REAPER_DAK_ABI_ARCH_X86_64);
    write32(note + 28u, REAPER_DAK_ABI_NOTE_FLAGS);
}

static int note_is_valid(
    const uint8_t *note,
    uint64_t note_size,
    uint32_t *major_out,
    uint32_t *minor_out
) {
    if (note == NULL || note_size != REAPER_DAK_KERNEL_IMAGE_NOTE_SIZE) {
        return 0;
    }
    if (read32(note) != 4u || read32(note + 4u) != 16u ||
        read32(note + 8u) != REAPER_DABI64_NOTE_TYPE ||
        memcmp(note + 12u, "DAK\0", 4u) != 0) {
        return 0;
    }
    if (read32(note + 16u) != REAPER_DABI64_MAJOR ||
        read32(note + 20u) != REAPER_DABI64_MINOR ||
        read32(note + 24u) != REAPER_DAK_ABI_ARCH_X86_64 ||
        read32(note + 28u) != REAPER_DAK_ABI_NOTE_FLAGS) {
        return 0;
    }
    if (major_out != NULL) {
        *major_out = read32(note + 16u);
    }
    if (minor_out != NULL) {
        *minor_out = read32(note + 20u);
    }
    return 1;
}

static int section_name_at(
    const char *strings,
    uint64_t strings_size,
    uint32_t name_offset,
    const char **name_out
) {
    if ((uint64_t)name_offset >= strings_size) {
        return 0;
    }
    const char *name = strings + name_offset;
    if (memchr(name, '\0', (size_t)(strings_size - name_offset)) == NULL) {
        return 0;
    }
    *name_out = name;
    return 1;
}

static ReaperElf64Status validate_dak_object(
    const ReaperElf64Buffer *object,
    uint32_t object_index,
    ReaperElf64Error *error
) {
    if (object == NULL || object->data == NULL ||
        object->size < ELF_HEADER_SIZE) {
        return fail(error, object_index, REAPER_ELF64_INVALID_ARGUMENT,
                    "DAK input object is missing or shorter than ELF64 header");
    }

    const uint8_t *file = object->data;
    if (file[0] != 0x7fu || file[1] != 'E' || file[2] != 'L' || file[3] != 'F' ||
        file[4] != 2u || file[5] != 1u || file[6] != ELF_EV_CURRENT ||
        file[7] != REAPER_DABI64_ELF_OSABI ||
        read16(file + 16u) != ELF_ET_REL ||
        read16(file + 18u) != ELF_EM_X86_64 ||
        read32(file + 20u) != ELF_EV_CURRENT ||
        read16(file + 52u) != ELF_HEADER_SIZE ||
        read16(file + 58u) != ELF_SECTION_HEADER_SIZE) {
        return fail(error, object_index, REAPER_ELF64_UNSUPPORTED,
                    "DAK object must be DAK-marked little-endian x86-64 ELF64 ET_REL");
    }

    const uint64_t section_offset = read64(file + 40u);
    const uint16_t section_count = read16(file + 60u);
    const uint16_t string_index = read16(file + 62u);
    if (section_count == 0u || string_index >= section_count ||
        !range_ok(section_offset,
                  (uint64_t)section_count * ELF_SECTION_HEADER_SIZE,
                  object->size)) {
        return fail(error, object_index, REAPER_ELF64_INVALID_ARGUMENT,
                    "DAK object has an invalid or truncated section-header table");
    }

    const uint8_t *strings_header = file + (size_t)section_offset +
        (size_t)string_index * ELF_SECTION_HEADER_SIZE;
    const uint64_t strings_offset = read64(strings_header + 24u);
    const uint64_t strings_size = read64(strings_header + 32u);
    if (read32(strings_header + 4u) != ELF_SHT_STRTAB ||
        strings_size == 0u ||
        !range_ok(strings_offset, strings_size, object->size)) {
        return fail(error, object_index, REAPER_ELF64_INVALID_ARGUMENT,
                    "DAK object section-name string table is invalid");
    }

    const char *strings = (const char *)(file + (size_t)strings_offset);
    uint32_t note_count = 0u;
    for (uint32_t i = 0u; i < section_count; ++i) {
        const uint8_t *section = file + (size_t)section_offset +
            (size_t)i * ELF_SECTION_HEADER_SIZE;
        const uint32_t name_offset = read32(section);
        const uint32_t type = read32(section + 4u);
        const uint64_t data_offset = read64(section + 24u);
        const uint64_t data_size = read64(section + 32u);
        const char *name = NULL;

        if (!section_name_at(strings, strings_size, name_offset, &name)) {
            return fail(error, object_index, REAPER_ELF64_INVALID_ARGUMENT,
                        "DAK object contains an invalid section name");
        }
        if (type != ELF_SHT_NOTE && strcmp(name, ".note.dak.abi") == 0) {
            return fail(error, object_index, REAPER_ELF64_INVALID_ARGUMENT,
                        "DAK ABI section must use SHT_NOTE");
        }
        if (strcmp(name, ".note.dak.abi") != 0) {
            continue;
        }
        ++note_count;
        if (type != ELF_SHT_NOTE ||
            !range_ok(data_offset, data_size, object->size) ||
            !note_is_valid(file + (size_t)data_offset, data_size, NULL, NULL)) {
            return fail(error, object_index, REAPER_ELF64_UNSUPPORTED,
                        "DAK object has a missing, malformed or incompatible DABI64 note");
        }
    }

    if (note_count != 1u) {
        return fail(error, object_index, REAPER_ELF64_INVALID_ARGUMENT,
                    "DAK object must contain exactly one .note.dak.abi section");
    }
    return REAPER_ELF64_OK;
}

static ReaperElf64Status append_dak_note(
    ReaperElf64Buffer *image,
    ReaperElf64Error *error
) {
    if (image == NULL || image->data == NULL ||
        image->size < ELF_HEADER_SIZE) {
        return fail(error, 0u, REAPER_ELF64_INVALID_ARGUMENT,
                    "linked ELF image is missing");
    }

    uint8_t *file = image->data;
    if (file[0] != 0x7fu || file[1] != 'E' || file[2] != 'L' || file[3] != 'F' ||
        file[4] != 2u || file[5] != 1u ||
        read16(file + 16u) != ELF_ET_EXEC ||
        read16(file + 18u) != ELF_EM_X86_64 ||
        read32(file + 20u) != ELF_EV_CURRENT ||
        read16(file + 54u) != ELF_PROGRAM_HEADER_SIZE) {
        return fail(error, 0u, REAPER_ELF64_UNSUPPORTED,
                    "static linker did not return a supported x86-64 ELF64 ET_EXEC image");
    }

    const uint64_t phoff = read64(file + 32u);
    const uint16_t phentsize = read16(file + 54u);
    const uint16_t phnum = read16(file + 56u);
    uint64_t old_table_end = 0u;
    uint64_t new_table_end = 0u;
    if (phentsize != ELF_PROGRAM_HEADER_SIZE || phnum == 0u ||
        phnum == UINT16_MAX ||
        !add_u64(phoff, (uint64_t)phnum * phentsize, &old_table_end) ||
        !add_u64(phoff, (uint64_t)(phnum + 1u) * phentsize, &new_table_end) ||
        !range_ok(phoff, (uint64_t)phnum * phentsize, image->size)) {
        return fail(error, 0u, REAPER_ELF64_RANGE_ERROR,
                    "linked ELF program-header table cannot accept a DAK PT_NOTE entry");
    }

    uint8_t *header_segment = NULL;
    uint64_t header_segment_offset = 0u;
    uint64_t first_payload_offset = UINT64_MAX;
    for (uint16_t i = 0u; i < phnum; ++i) {
        uint8_t *program = file + (size_t)phoff +
            (size_t)i * ELF_PROGRAM_HEADER_SIZE;
        if (read32(program) != ELF_PT_LOAD) {
            continue;
        }
        const uint64_t offset = read64(program + 8u);
        if (offset == 0u) {
            if (header_segment != NULL) {
                return fail(error, i, REAPER_ELF64_INVALID_ARGUMENT,
                            "linked ELF contains multiple header load segments");
            }
            header_segment = program;
            header_segment_offset = (uint64_t)(program - file);
        } else if (offset < first_payload_offset) {
            first_payload_offset = offset;
        }
    }

    if (header_segment == NULL ||
        first_payload_offset == UINT64_MAX ||
        new_table_end > first_payload_offset ||
        old_table_end > read64(header_segment + 32u) ||
        old_table_end > read64(header_segment + 40u)) {
        return fail(error, 0u, REAPER_ELF64_RANGE_ERROR,
                    "DAK PT_NOTE header does not fit in the reserved ELF header page");
    }

    uint64_t note_offset = image->size;
    const uint64_t note_padding = (4u - (note_offset & 3u)) & 3u;
    uint64_t new_size = 0u;
    if (image->size > (uint64_t)SIZE_MAX ||
        !add_u64(note_offset, note_padding, &note_offset) ||
        !add_u64(note_offset, REAPER_DAK_KERNEL_IMAGE_NOTE_SIZE, &new_size) ||
        new_size > (uint64_t)SIZE_MAX) {
        return fail(error, 0u, REAPER_ELF64_RANGE_ERROR,
                    "DAK ABI note would exceed the image addressable size");
    }

    uint8_t *grown = (uint8_t *)realloc(image->data, (size_t)new_size);
    if (grown == NULL) {
        return fail(error, 0u, REAPER_ELF64_OUT_OF_MEMORY,
                    "cannot extend linked image with DAK ABI note");
    }
    image->data = grown;
    file = grown;
    header_segment = file + (size_t)header_segment_offset;

    uint8_t note[REAPER_DAK_KERNEL_IMAGE_NOTE_SIZE];
    make_note(note);
    if (note_offset > image->size) {
        memset(file + (size_t)image->size, 0,
               (size_t)(note_offset - image->size));
    }
    memcpy(file + (size_t)note_offset, note, sizeof note);

    uint8_t *note_program = file + (size_t)phoff +
        (size_t)phnum * ELF_PROGRAM_HEADER_SIZE;
    memset(note_program, 0, ELF_PROGRAM_HEADER_SIZE);
    write32(note_program, ELF_PT_NOTE);
    write32(note_program + 4u, ELF_PF_R);
    write64(note_program + 8u, note_offset);
    write64(note_program + 32u, sizeof note);
    write64(note_program + 40u, sizeof note);
    write64(note_program + 48u, 4u);

    write64(header_segment + 32u, new_table_end);
    write64(header_segment + 40u, new_table_end);
    write16(file + 56u, (uint16_t)(phnum + 1u));
    file[7] = REAPER_DABI64_ELF_OSABI;
    image->size = new_size;
    return REAPER_ELF64_OK;
}

ReaperElf64Status reaper_dak_kernel_image_verify(
    const ReaperElf64Buffer *image,
    uint64_t *entry_address,
    uint32_t *load_segment_count,
    ReaperElf64Error *error
) {
    if (entry_address != NULL) {
        *entry_address = 0u;
    }
    if (load_segment_count != NULL) {
        *load_segment_count = 0u;
    }
    if (error != NULL) {
        error->item_index = 0u;
        error->message[0] = '\0';
    }
    if (image == NULL || image->data == NULL ||
        image->size < ELF_HEADER_SIZE) {
        return fail(error, 0u, REAPER_ELF64_INVALID_ARGUMENT,
                    "DAK kernel image and ELF64 header are required");
    }

    const uint8_t *file = image->data;
    if (file[7] != REAPER_DABI64_ELF_OSABI ||
        read16(file + 16u) != ELF_ET_EXEC ||
        read16(file + 18u) != ELF_EM_X86_64) {
        return fail(error, 0u, REAPER_ELF64_UNSUPPORTED,
                    "image is not marked as a DAK x86-64 ET_EXEC artifact");
    }

    const uint64_t phoff = read64(file + 32u);
    const uint16_t phentsize = read16(file + 54u);
    const uint16_t phnum = read16(file + 56u);
    if (phentsize != ELF_PROGRAM_HEADER_SIZE ||
        !range_ok(phoff, (uint64_t)phnum * phentsize, image->size)) {
        return fail(error, 0u, REAPER_ELF64_INVALID_ARGUMENT,
                    "DAK image program-header table is invalid");
    }

    uint32_t note_count = 0u;
    for (uint16_t i = 0u; i < phnum; ++i) {
        const uint8_t *program = file + (size_t)phoff +
            (size_t)i * ELF_PROGRAM_HEADER_SIZE;
        if (read32(program) != ELF_PT_NOTE) {
            continue;
        }
        ++note_count;
        const uint64_t offset = read64(program + 8u);
        const uint64_t file_size = read64(program + 32u);
        const uint64_t memory_size = read64(program + 40u);
        if (read32(program + 4u) != ELF_PF_R ||
            read64(program + 16u) != 0u ||
            read64(program + 24u) != 0u ||
            read64(program + 48u) != 4u ||
            file_size != REAPER_DAK_KERNEL_IMAGE_NOTE_SIZE ||
            memory_size != REAPER_DAK_KERNEL_IMAGE_NOTE_SIZE ||
            (offset & 3u) != 0u ||
            !range_ok(offset, file_size, image->size) ||
            !note_is_valid(file + (size_t)offset, file_size, NULL, NULL)) {
            return fail(error, i, REAPER_ELF64_UNSUPPORTED,
                        "DAK PT_NOTE segment is malformed or has an incompatible ABI");
        }
    }
    if (note_count != 1u) {
        return fail(error, 0u, REAPER_ELF64_INVALID_ARGUMENT,
                    "DAK image must contain exactly one DABI64 PT_NOTE segment");
    }

    ReaperElf64LoadPlan plan = {0};
    ReaperElf64Status status = reaper_elf64_plan_load(image, &plan, error);
    if (status != REAPER_ELF64_OK) {
        return status;
    }
    if (entry_address != NULL) {
        *entry_address = plan.entry;
    }
    if (load_segment_count != NULL) {
        *load_segment_count = plan.segment_count;
    }
    reaper_elf64_load_plan_destroy(&plan);
    return REAPER_ELF64_OK;
}

ReaperElf64Status reaper_dak_kernel_image_build(
    const ReaperDakKernelImageInput *input,
    ReaperDakKernelImage *output,
    ReaperElf64Error *error
) {
    if (output != NULL) {
        memset(output, 0, sizeof *output);
    }
    if (error != NULL) {
        error->item_index = 0u;
        error->message[0] = '\0';
    }
    if (input == NULL || output == NULL || input->objects == NULL ||
        input->object_count == 0u ||
        input->object_count > REAPER_DAK_KERNEL_IMAGE_MAX_OBJECTS ||
        input->entry_symbol == NULL || input->entry_symbol[0] == '\0') {
        return fail(error, 0u, REAPER_ELF64_INVALID_ARGUMENT,
                    "bounded DAK object list, entry symbol and output are required");
    }

    for (uint32_t i = 0u; i < input->object_count; ++i) {
        ReaperElf64Status status = validate_dak_object(
            &input->objects[i], i, error
        );
        if (status != REAPER_ELF64_OK) {
            return status;
        }
    }

    ReaperElf64LinkInput link = {
        input->objects,
        input->object_count,
        input->entry_symbol,
        input->image_base,
        input->page_size
    };
    ReaperElf64Status status = reaper_elf64_link(
        &link, &output->image, error
    );
    if (status != REAPER_ELF64_OK) {
        return status;
    }

    status = append_dak_note(&output->image, error);
    if (status != REAPER_ELF64_OK) {
        reaper_elf64_buffer_destroy(&output->image);
        return status;
    }

    status = reaper_dak_kernel_image_verify(
        &output->image,
        &output->entry_address,
        &output->load_segment_count,
        error
    );
    if (status != REAPER_ELF64_OK) {
        reaper_elf64_buffer_destroy(&output->image);
        memset(output, 0, sizeof *output);
        return status;
    }

    output->abi_major = REAPER_DABI64_MAJOR;
    output->abi_minor = REAPER_DABI64_MINOR;
    return REAPER_ELF64_OK;
}

void reaper_dak_kernel_image_destroy(ReaperDakKernelImage *image) {
    if (image == NULL) {
        return;
    }
    reaper_elf64_buffer_destroy(&image->image);
    memset(image, 0, sizeof *image);
}
