#ifdef NDEBUG
#undef NDEBUG
#endif

#include "reaper/dak_abi.h"
#include "reaper/dak_kernel_artifact.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void put32(uint8_t *bytes, uint32_t value) {
    for (unsigned i = 0u; i < 4u; ++i) {
        bytes[i] = (uint8_t)(value >> (i * 8u));
    }
}

static void make_abi_note(uint8_t note[REAPER_DAK_KERNEL_IMAGE_NOTE_SIZE]) {
    memset(note, 0, REAPER_DAK_KERNEL_IMAGE_NOTE_SIZE);
    put32(note, 4u);
    put32(note + 4u, 16u);
    put32(note + 8u, REAPER_DABI64_NOTE_TYPE);
    memcpy(note + 12u, "DAK", 4u);
    put32(note + 16u, REAPER_DABI64_MAJOR);
    put32(note + 20u, REAPER_DABI64_MINOR);
    put32(note + 24u, REAPER_DAK_ABI_ARCH_X86_64);
    put32(note + 28u, REAPER_DAK_ABI_NOTE_FLAGS);
}

static ReaperElf64Status build_fixture(
    uint64_t text_flags,
    int include_note,
    uint32_t note_major,
    ReaperElf64Buffer *object,
    ReaperElf64Error *error
) {
    static const uint8_t entry_code[] = {
        0x31u, 0xc0u, /* xor eax, eax */
        0xc3u         /* ret */
    };
    uint8_t note[REAPER_DAK_KERNEL_IMAGE_NOTE_SIZE];
    make_abi_note(note);
    put32(note + 16u, note_major);

    ReaperElf64Section sections[2] = {
        {
            ".text",
            REAPER_ELF64_SHT_PROGBITS,
            text_flags,
            16u,
            0u,
            entry_code,
            sizeof entry_code
        },
        {
            ".note.dak.abi",
            REAPER_ELF64_SHT_NOTE,
            REAPER_ELF64_SHF_ALLOC,
            4u,
            0u,
            note,
            sizeof note
        }
    };
    const ReaperElf64Symbol entry = {
        "_start",
        0u,
        0u,
        sizeof entry_code,
        REAPER_ELF64_STB_GLOBAL,
        REAPER_ELF64_STT_FUNC,
        0u
    };
    const ReaperElf64Object model = {
        sections,
        include_note ? 2u : 1u,
        &entry,
        1u,
        NULL,
        0u
    };

    ReaperElf64Status status = reaper_elf64_write_object(
        &model, object, error
    );
    if (status == REAPER_ELF64_OK) {
        /* The assembler bridge applies the DAK OSABI marker after assembly. */
        object->data[7] = REAPER_DABI64_ELF_OSABI;
    }
    return status;
}

static int write_fixture_object(const char *path) {
    ReaperElf64Buffer object = {0};
    ReaperElf64Error error = {0};
    FILE *stream;
    int write_ok;
    int close_ok;

    if (path == NULL ||
        build_fixture(0x6u, 1, REAPER_DABI64_MAJOR, &object, &error) !=
            REAPER_ELF64_OK) {
        (void)fprintf(stderr, "cannot create DAK CLI fixture: %s\n", error.message);
        return 0;
    }
    /* Simulate a raw host-assembler ET_REL before the native OSABI marker. */
    object.data[7] = 0u;
    stream = fopen(path, "wb");
    if (stream == NULL) {
        (void)fprintf(stderr, "cannot open DAK CLI fixture '%s'\n", path);
        reaper_elf64_buffer_destroy(&object);
        return 0;
    }
    write_ok = fwrite(object.data, 1u, (size_t)object.size, stream) ==
               (size_t)object.size;
    close_ok = fclose(stream) == 0;
    reaper_elf64_buffer_destroy(&object);
    if (!write_ok || !close_ok) {
        (void)fprintf(stderr, "cannot write DAK CLI fixture '%s'\n", path);
        return 0;
    }
    return 1;
}

static void builds_and_verifies_dak_et_exec_image(void) {
    ReaperElf64Buffer object = {0};
    ReaperElf64Error error = {0};
    assert(build_fixture(0x6u, 1, REAPER_DABI64_MAJOR,
                         &object, &error) == REAPER_ELF64_OK);

    const ReaperDakKernelImageInput input = {
        &object, 1u, "_start", 0x400000u, 4096u
    };
    ReaperDakKernelImage image = {0};
    assert(reaper_dak_kernel_image_build(&input, &image, &error) ==
           REAPER_ELF64_OK);
    assert(image.image.data != NULL && image.image.size > 4096u);
    assert(image.entry_address == 0x401000u);
    assert(image.load_segment_count == 2u);
    assert(image.abi_major == REAPER_DABI64_MAJOR);
    assert(image.abi_minor == REAPER_DABI64_MINOR);
    assert(image.image.data[7] == REAPER_DABI64_ELF_OSABI);

    uint64_t entry = 0u;
    uint32_t segment_count = 0u;
    assert(reaper_dak_kernel_image_verify(
        &image.image, &entry, &segment_count, &error
    ) == REAPER_ELF64_OK);
    assert(entry == image.entry_address);
    assert(segment_count == image.load_segment_count);
    assert(image.image.data[7] == REAPER_DABI64_ELF_OSABI);

    reaper_dak_kernel_image_destroy(&image);
    reaper_elf64_buffer_destroy(&object);
}

static void rejects_object_without_dak_note(void) {
    ReaperElf64Buffer object = {0};
    ReaperElf64Error error = {0};
    assert(build_fixture(0x6u, 0, REAPER_DABI64_MAJOR,
                         &object, &error) == REAPER_ELF64_OK);
    const ReaperDakKernelImageInput input = {
        &object, 1u, "_start", 0x400000u, 4096u
    };
    ReaperDakKernelImage image = {0};
    assert(reaper_dak_kernel_image_build(&input, &image, &error) ==
           REAPER_ELF64_INVALID_ARGUMENT);
    assert(image.image.data == NULL);
    assert(strstr(error.message, "exactly one") != NULL);
    reaper_elf64_buffer_destroy(&object);
}

static void rejects_incompatible_abi_version(void) {
    ReaperElf64Buffer object = {0};
    ReaperElf64Error error = {0};
    assert(build_fixture(0x6u, 1, REAPER_DABI64_MAJOR + 1u,
                         &object, &error) == REAPER_ELF64_OK);
    const ReaperDakKernelImageInput input = {
        &object, 1u, "_start", 0x400000u, 4096u
    };
    ReaperDakKernelImage image = {0};
    assert(reaper_dak_kernel_image_build(&input, &image, &error) ==
           REAPER_ELF64_UNSUPPORTED);
    assert(image.image.data == NULL);
    reaper_elf64_buffer_destroy(&object);
}

static void rejects_writable_executable_segments(void) {
    ReaperElf64Buffer object = {0};
    ReaperElf64Error error = {0};
    assert(build_fixture(0x7u, 1, REAPER_DABI64_MAJOR,
                         &object, &error) == REAPER_ELF64_OK);
    const ReaperDakKernelImageInput input = {
        &object, 1u, "_start", 0x400000u, 4096u
    };
    ReaperDakKernelImage image = {0};
    assert(reaper_dak_kernel_image_build(&input, &image, &error) ==
           REAPER_ELF64_UNSUPPORTED);
    assert(image.image.data == NULL);
    assert(strstr(error.message, "W^X") != NULL);
    reaper_elf64_buffer_destroy(&object);
}

static void rejects_unmarked_linked_images(void) {
    ReaperElf64Buffer object = {0};
    ReaperElf64Error error = {0};
    assert(build_fixture(0x6u, 1, REAPER_DABI64_MAJOR,
                         &object, &error) == REAPER_ELF64_OK);
    const ReaperDakKernelImageInput input = {
        &object, 1u, "_start", 0x400000u, 4096u
    };
    ReaperDakKernelImage image = {0};
    assert(reaper_dak_kernel_image_build(&input, &image, &error) ==
           REAPER_ELF64_OK);
    image.image.data[7] = 0u;
    assert(reaper_dak_kernel_image_verify(
        &image.image, NULL, NULL, &error
    ) == REAPER_ELF64_UNSUPPORTED);
    reaper_dak_kernel_image_destroy(&image);
    reaper_elf64_buffer_destroy(&object);
}

int main(int argc, char **argv) {
    if (argc == 3 && strcmp(argv[1], "--write-cli-fixture") == 0) {
        return write_fixture_object(argv[2]) ? 0 : 1;
    }
    if (argc != 1) {
        (void)fprintf(stderr, "usage: %s [--write-cli-fixture PATH]\n", argv[0]);
        return 2;
    }
    builds_and_verifies_dak_et_exec_image();
    rejects_object_without_dak_note();
    rejects_incompatible_abi_version();
    rejects_writable_executable_segments();
    rejects_unmarked_linked_images();
    puts("DAK kernel artifact pipeline tests passed");
    return 0;
}
