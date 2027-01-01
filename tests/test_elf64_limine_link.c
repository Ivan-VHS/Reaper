#ifdef NDEBUG
#undef NDEBUG
#endif

#include "reaper/elf64_link.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

#define ELF_PT_LOAD 1u
#define ELF_PF_R 4u
#define ELF_EHDR_SIZE 64u
#define ELF_PHDR_SIZE 56u
#define ELF_SHDR_SIZE 64u

static uint16_t read16(const uint8_t *p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8u));
}

static uint32_t read32(const uint8_t *p) {
    uint32_t value = 0u;
    for (unsigned i = 0u; i < 4u; ++i) {
        value |= (uint32_t)p[i] << (i * 8u);
    }
    return value;
}

static uint64_t read64(const uint8_t *p) {
    uint64_t value = 0u;
    for (unsigned i = 0u; i < 8u; ++i) {
        value |= (uint64_t)p[i] << (i * 8u);
    }
    return value;
}

static const uint8_t *find_section(
    const ReaperElf64Buffer *image,
    const char *wanted_name,
    uint32_t occurrence
) {
    const uint64_t shoff = read64(image->data + 40u);
    const uint16_t shentsize = read16(image->data + 58u);
    const uint16_t shnum = read16(image->data + 60u);
    const uint16_t shstrndx = read16(image->data + 62u);
    assert(shoff != 0u && shentsize == ELF_SHDR_SIZE && shnum >= 2u);
    assert(shstrndx < shnum);

    const uint8_t *shstr = image->data + (size_t)shoff +
        (size_t)shstrndx * shentsize;
    const uint64_t strings_offset = read64(shstr + 24u);
    const uint64_t strings_size = read64(shstr + 32u);
    assert(strings_offset <= image->size &&
           strings_size <= image->size - strings_offset);
    const char *strings = (const char *)(image->data + (size_t)strings_offset);
    uint32_t matches = 0u;

    for (uint16_t i = 1u; i < shnum; ++i) {
        const uint8_t *header = image->data + (size_t)shoff +
            (size_t)i * shentsize;
        const uint32_t name_offset = read32(header);
        if ((uint64_t)name_offset >= strings_size) continue;
        const char *name = strings + name_offset;
        if (memchr(name, '\0', (size_t)(strings_size - name_offset)) == NULL)
            continue;
        if (strcmp(name, wanted_name) == 0) {
            if (matches == occurrence) return header;
            ++matches;
        }
    }
    return NULL;
}

static ReaperElf64Status create_limine_object(
    int include_markers,
    ReaperElf64Buffer *object,
    ReaperElf64Error *error
) {
    static const uint8_t text[] = {0x31u, 0xc0u, 0xc3u};
    static const uint8_t start_marker[16] = {
        0xf6u, 0x69u, 0x94u, 0x96u, 0x85u, 0x62u, 0xf2u, 0x74u,
        0x86u, 0x19u, 0x6eu, 0xdcu, 0x88u, 0x6eu, 0x0bu, 0x29u
    };
    static const uint8_t request_a[24] = {
        0x11u, 0x12u, 0x13u, 0x14u, 0x15u, 0x16u, 0x17u, 0x18u,
        0x21u, 0x22u, 0x23u, 0x24u, 0x25u, 0x26u, 0x27u, 0x28u,
        0x31u, 0x32u, 0x33u, 0x34u, 0x35u, 0x36u, 0x37u, 0x38u
    };
    static const uint8_t request_b[16] = {
        0x41u, 0x42u, 0x43u, 0x44u, 0x45u, 0x46u, 0x47u, 0x48u,
        0x51u, 0x52u, 0x53u, 0x54u, 0x55u, 0x56u, 0x57u, 0x58u
    };
    static const uint8_t end_marker[16] = {
        0x8au, 0x7bu, 0x6cu, 0x5du, 0x4eu, 0x3fu, 0x20u, 0x11u,
        0x10u, 0x2fu, 0x3eu, 0x4du, 0x5cu, 0x6bu, 0x7au, 0x89u
    };
    ReaperElf64Section sections[5] = {
        {".text", REAPER_ELF64_SHT_PROGBITS,
         REAPER_ELF64_SHF_ALLOC | REAPER_ELF64_SHF_EXECINSTR,
         16u, 0u, text, sizeof text},
        {".limine_requests_start", REAPER_ELF64_SHT_PROGBITS,
         REAPER_ELF64_SHF_ALLOC, 8u, 0u, start_marker, sizeof start_marker},
        {".limine_requests", REAPER_ELF64_SHT_PROGBITS,
         REAPER_ELF64_SHF_ALLOC, 8u, 0u, request_a, sizeof request_a},
        {".limine_requests", REAPER_ELF64_SHT_PROGBITS,
         REAPER_ELF64_SHF_ALLOC, 16u, 0u, request_b, sizeof request_b},
        {".limine_requests_end", REAPER_ELF64_SHT_PROGBITS,
         REAPER_ELF64_SHF_ALLOC, 8u, 0u, end_marker, sizeof end_marker}
    };
    const ReaperElf64Symbol entry = {
        "_start", 0u, 0u, sizeof text,
        REAPER_ELF64_STB_GLOBAL, REAPER_ELF64_STT_FUNC, 0u
    };
    const uint32_t count = include_markers ? 5u : 1u;
    const ReaperElf64Object model = {
        sections, count, &entry, 1u, NULL, 0u
    };
    return reaper_elf64_write_object(&model, object, error);
}

static void test_limine_high_half_group_and_physical_load(void) {
    const uint64_t virtual_base = UINT64_C(0xffffffff80000000);
    const uint64_t physical_base = UINT64_C(0x200000);
    static const char *request_names[] = {
        ".limine_requests_start",
        ".limine_requests",
        ".limine_requests",
        ".limine_requests_end"
    };
    static const uint32_t request_occurrences[] = {0u, 0u, 1u, 0u};
    static const uint8_t expected_start[16] = {
        0xf6u,0x69u,0x94u,0x96u,0x85u,0x62u,0xf2u,0x74u,
        0x86u,0x19u,0x6eu,0xdcu,0x88u,0x6eu,0x0bu,0x29u
    };
    static const uint8_t expected_request_a[24] = {
        0x11u,0x12u,0x13u,0x14u,0x15u,0x16u,0x17u,0x18u,
        0x21u,0x22u,0x23u,0x24u,0x25u,0x26u,0x27u,0x28u,
        0x31u,0x32u,0x33u,0x34u,0x35u,0x36u,0x37u,0x38u
    };
    static const uint8_t expected_request_b[16] = {
        0x41u,0x42u,0x43u,0x44u,0x45u,0x46u,0x47u,0x48u,
        0x51u,0x52u,0x53u,0x54u,0x55u,0x56u,0x57u,0x58u
    };
    static const uint8_t expected_end[16] = {
        0x8au,0x7bu,0x6cu,0x5du,0x4eu,0x3fu,0x20u,0x11u,
        0x10u,0x2fu,0x3eu,0x4du,0x5cu,0x6bu,0x7au,0x89u
    };
    static const uint8_t *request_bytes[] = {
        expected_start, expected_request_a, expected_request_b, expected_end
    };
    static const size_t request_sizes[] = {16u, 24u, 16u, 16u};
    ReaperElf64Buffer object = {0};
    ReaperElf64Buffer image = {0};
    ReaperElf64Error error = {0};
    assert(create_limine_object(1, &object, &error) == REAPER_ELF64_OK);

    const ReaperElf64Buffer objects[] = {object};
    const ReaperElf64LimineLinkInput input = {
        objects, 1u, "_start", virtual_base, physical_base, 4096u
    };
    assert(reaper_elf64_link_limine(&input, &image, &error) == REAPER_ELF64_OK);
    assert(read16(image.data + 16u) == 2u);
    assert(read16(image.data + 18u) == 62u);
    assert(read64(image.data + 24u) == virtual_base + 0x1000u);

    const uint16_t phnum = read16(image.data + 56u);
    const uint64_t phoff = read64(image.data + 32u);
    const uint8_t *group = NULL;
    uint32_t load_count = 0u;
    for (uint16_t i = 0u; i < phnum; ++i) {
        const uint8_t *ph = image.data + (size_t)phoff +
            (size_t)i * ELF_PHDR_SIZE;
        if (read32(ph) != ELF_PT_LOAD) continue;
        ++load_count;
        const uint64_t vaddr = read64(ph + 16u);
        const uint64_t paddr = read64(ph + 24u);
        assert(vaddr >= virtual_base);
        assert(paddr == physical_base + (vaddr - virtual_base));
        assert((vaddr & 4095u) == (read64(ph + 8u) & 4095u));
        if (read64(ph + 40u) >= 72u &&
            vaddr > virtual_base + 0x1000u &&
            (read32(ph + 4u) & 7u) == ELF_PF_R) {
            group = ph;
        }
    }
    assert(load_count == 3u);
    assert(group != NULL);

    uint64_t previous_end = 0u;
    for (size_t i = 0u; i < 4u; ++i) {
        const uint8_t *section = find_section(
            &image, request_names[i], request_occurrences[i]
        );
        assert(section != NULL);
        const uint64_t address = read64(section + 16u);
        const uint64_t offset = read64(section + 24u);
        const uint64_t size = read64(section + 32u);
        assert(size == request_sizes[i]);
        assert(address >= virtual_base);
        assert(offset >= read64(group + 8u));
        assert(address >= read64(group + 16u));
        assert(address + size <= read64(group + 16u) + read64(group + 40u));
        assert(offset + size <= read64(group + 8u) + read64(group + 32u));
        if (i != 0u) assert(address >= previous_end);
        previous_end = address + size;
        assert(memcmp(image.data + (size_t)offset, request_bytes[i], size) == 0);
    }
    assert(read64(group + 32u) >= previous_end - read64(group + 16u));
    reaper_elf64_buffer_destroy(&object);
    reaper_elf64_buffer_destroy(&image);
}

static void test_limine_profile_rejects_missing_markers(void) {
    ReaperElf64Buffer object = {0};
    ReaperElf64Buffer image = {0};
    ReaperElf64Error error = {0};
    assert(create_limine_object(0, &object, &error) == REAPER_ELF64_OK);
    const ReaperElf64Buffer objects[] = {object};
    const ReaperElf64LimineLinkInput input = {
        objects, 1u, "_start", UINT64_C(0xffffffff80000000),
        UINT64_C(0x200000), 4096u
    };
    assert(reaper_elf64_link_limine(&input, &image, &error) ==
           REAPER_ELF64_INVALID_ARGUMENT);
    assert(image.data == NULL);
    assert(strstr(error.message, "marker sections") != NULL);
    reaper_elf64_buffer_destroy(&object);
}

int main(void) {
    test_limine_high_half_group_and_physical_load();
    test_limine_profile_rejects_missing_markers();
    puts("ELF64 Limine linker tests passed");
    return 0;
}
