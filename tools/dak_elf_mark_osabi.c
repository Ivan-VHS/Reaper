#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DAK_ELF_OSABI 0xd5u
#define DAK_DABI64_NOTE_TYPE UINT32_C(0x44414249)
#define ELF_HEADER_SIZE 64u
#define ELF_PROGRAM_HEADER_SIZE 56u
#define ELF_SECTION_HEADER_SIZE 64u
#define ELF_CLASS_64 2u
#define ELF_DATA_LSB 1u
#define ELF_ET_REL 1u
#define ELF_ET_EXEC 2u
#define ELF_MACHINE_X86_64 62u
#define ELF_SHT_NOTE 7u
#define ELF_SHT_STRTAB 3u
#define ELF_PT_NOTE 4u
#define DAK_NOTE_SIZE 32u

static uint16_t read16(const uint8_t *bytes) {
    return (uint16_t)((uint16_t)bytes[0] | ((uint16_t)bytes[1] << 8u));
}

static uint32_t read32(const uint8_t *bytes) {
    return (uint32_t)bytes[0] |
        ((uint32_t)bytes[1] << 8u) |
        ((uint32_t)bytes[2] << 16u) |
        ((uint32_t)bytes[3] << 24u);
}

static uint64_t read64(const uint8_t *bytes) {
    uint64_t value = 0u;
    for (unsigned index = 0u; index < 8u; ++index) {
        value |= (uint64_t)bytes[index] << (index * 8u);
    }
    return value;
}

static int range_ok(uint64_t offset, uint64_t length, uint64_t total) {
    return offset <= total && length <= total - offset;
}

static int note_valid(const uint8_t *note, uint64_t size) {
    if (note == NULL || size != DAK_NOTE_SIZE) {
        return 0;
    }
    return read32(note) == 4u &&
        read32(note + 4u) == 16u &&
        read32(note + 8u) == DAK_DABI64_NOTE_TYPE &&
        memcmp(note + 12u, "DAK\0", 4u) == 0 &&
        read32(note + 16u) == 1u &&
        read32(note + 20u) == 0u &&
        read32(note + 24u) == 1u &&
        read32(note + 28u) == 0u;
}

static int validate_elf(
    const uint8_t *file,
    uint64_t size,
    uint16_t *type_out,
    uint32_t *note_count_out
) {
    if (file == NULL || size < ELF_HEADER_SIZE ||
        file[0] != 0x7fu || file[1] != 'E' ||
        file[2] != 'L' || file[3] != 'F' ||
        file[4] != ELF_CLASS_64 || file[5] != ELF_DATA_LSB ||
        file[6] != 1u ||
        read16(file + 18u) != ELF_MACHINE_X86_64 ||
        read32(file + 20u) != 1u ||
        read16(file + 52u) != ELF_HEADER_SIZE) {
        return 0;
    }

    const uint16_t type = read16(file + 16u);
    if (type != ELF_ET_REL && type != ELF_ET_EXEC) {
        return 0;
    }
    if (file[7] != 0u && file[7] != DAK_ELF_OSABI) {
        return 0;
    }

    const uint64_t shoff = read64(file + 40u);
    const uint16_t shentsize = read16(file + 58u);
    const uint16_t shnum = read16(file + 60u);
    const uint16_t shstrndx = read16(file + 62u);
    if (shoff == 0u || shentsize != ELF_SECTION_HEADER_SIZE ||
        shnum < 2u || shstrndx >= shnum ||
        !range_ok(shoff, (uint64_t)shnum * shentsize, size)) {
        return 0;
    }

    const uint8_t *shstr_header = file + (size_t)shoff +
        (size_t)shstrndx * shentsize;
    const uint64_t shstr_offset = read64(shstr_header + 24u);
    const uint64_t shstr_size = read64(shstr_header + 32u);
    if (read32(shstr_header + 4u) != ELF_SHT_STRTAB ||
        shstr_size == 0u || shstr_size > (uint64_t)SIZE_MAX ||
        !range_ok(shstr_offset, shstr_size, size)) {
        return 0;
    }

    const char *strings = (const char *)(file + (size_t)shstr_offset);
    uint32_t note_count = 0u;
    for (uint16_t index = 1u; index < shnum; ++index) {
        const uint8_t *section = file + (size_t)shoff +
            (size_t)index * shentsize;
        const uint32_t name_offset = read32(section);
        if ((uint64_t)name_offset >= shstr_size) {
            return 0;
        }
        const char *name = strings + name_offset;
        if (memchr(name, '\0', (size_t)(shstr_size - name_offset)) == NULL) {
            return 0;
        }
        if (strcmp(name, ".note.dak.abi") != 0) {
            continue;
        }

        const uint64_t note_offset = read64(section + 24u);
        const uint64_t note_size = read64(section + 32u);
        if (read32(section + 4u) != ELF_SHT_NOTE ||
            !range_ok(note_offset, note_size, size) ||
            !note_valid(file + (size_t)note_offset, note_size)) {
            return 0;
        }
        ++note_count;
    }
    if (note_count != 1u) {
        return 0;
    }

    if (type == ELF_ET_EXEC) {
        const uint64_t phoff = read64(file + 32u);
        const uint16_t phentsize = read16(file + 54u);
        const uint16_t phnum = read16(file + 56u);
        if (phentsize != ELF_PROGRAM_HEADER_SIZE || phnum == 0u ||
            !range_ok(phoff, (uint64_t)phnum * phentsize, size)) {
            return 0;
        }
        uint32_t pt_note_count = 0u;
        for (uint16_t index = 0u; index < phnum; ++index) {
            const uint8_t *program = file + (size_t)phoff +
                (size_t)index * phentsize;
            if (read32(program) != ELF_PT_NOTE) continue;
            const uint64_t offset = read64(program + 8u);
            const uint64_t file_size = read64(program + 32u);
            if (!range_ok(offset, file_size, size)) return 0;
            if (note_valid(file + (size_t)offset, file_size)) ++pt_note_count;
        }
        if (pt_note_count != 1u) return 0;
    }

    if (type_out != NULL) *type_out = type;
    if (note_count_out != NULL) *note_count_out = note_count;
    return 1;
}

int main(int argc, char **argv) {
    FILE *stream;
    uint8_t *bytes;
    long length;
    uint16_t type = 0u;
    uint32_t note_count = 0u;

    if (argc != 2) {
        (void)fprintf(stderr, "usage: %s ELF64-FILE\n", argv[0]);
        return 2;
    }

    stream = fopen(argv[1], "rb+");
    if (stream == NULL) {
        (void)fprintf(stderr, "cannot open %s: %s\n", argv[1], strerror(errno));
        return 1;
    }
    if (fseek(stream, 0L, SEEK_END) != 0 ||
        (length = ftell(stream)) < 0L ||
        fseek(stream, 0L, SEEK_SET) != 0 ||
        (uint64_t)length > (uint64_t)SIZE_MAX) {
        (void)fprintf(stderr, "cannot determine ELF file size: %s\n", argv[1]);
        (void)fclose(stream);
        return 1;
    }

    bytes = (uint8_t *)malloc((size_t)length);
    if (bytes == NULL) {
        (void)fprintf(stderr, "cannot allocate ELF validation buffer\n");
        (void)fclose(stream);
        return 1;
    }
    const size_t received = fread(bytes, 1u, (size_t)length, stream);
    if (received != (size_t)length || ferror(stream) != 0 ||
        !validate_elf(bytes, (uint64_t)length, &type, &note_count)) {
        (void)fprintf(stderr,
            "reaper-dak-elf-mark-osabi: invalid ELF64 DAK ABI note or load metadata: %s\n",
            argv[1]);
        free(bytes);
        (void)fclose(stream);
        return 1;
    }

    free(bytes);
    if (fseek(stream, 7L, SEEK_SET) != 0 ||
        fputc((int)DAK_ELF_OSABI, stream) == EOF ||
        fflush(stream) != 0) {
        (void)fprintf(stderr, "cannot write EI_OSABI to %s\n", argv[1]);
        (void)fclose(stream);
        return 1;
    }
    if (fclose(stream) != 0) {
        (void)fprintf(stderr, "cannot close %s cleanly\n", argv[1]);
        return 1;
    }

    (void)printf("DAK ELF64 %s verified: EI_OSABI=0x%02x, DABI64 notes=%u\n",
        type == ELF_ET_REL ? "ET_REL" : "ET_EXEC",
        DAK_ELF_OSABI, note_count);
    return 0;
}
