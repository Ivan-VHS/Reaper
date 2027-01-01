#ifdef NDEBUG
#undef NDEBUG
#endif
#include "reaper/elf64_link.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint16_t read16(const uint8_t *p) {
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8u));
}
static uint32_t read32(const uint8_t *p) {
    uint32_t value = 0u;
    for (unsigned i = 0u; i < 4u; ++i) value |= (uint32_t)p[i] << (i * 8u);
    return value;
}
static uint64_t read64(const uint8_t *p) {
    uint64_t value = 0u;
    for (unsigned i = 0u; i < 8u; ++i) value |= (uint64_t)p[i] << (i * 8u);
    return value;
}

static void test_static_link_and_relocation(void) {
    static const uint8_t text[] = {
        0x48, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0,
        0xc3
    };
    static const uint8_t data[] = {1,2,3,4,5,6,7,8};
    const ReaperElf64Section sections[] = {
        {".text", REAPER_ELF64_SHT_PROGBITS, 0x6u, 16u, 0u, text, sizeof text},
        {".data", REAPER_ELF64_SHT_PROGBITS, 0x3u, 8u, 0u, data, sizeof data}
    };
    const ReaperElf64Symbol symbols[] = {
        {"_start", 0u, 0u, sizeof text, REAPER_ELF64_STB_GLOBAL,
         REAPER_ELF64_STT_FUNC, 0u},
        {"target", 1u, 0u, sizeof data, REAPER_ELF64_STB_GLOBAL,
         REAPER_ELF64_STT_OBJECT, 0u}
    };
    const ReaperElf64Relocation relocations[] = {
        {0u, 2u, 1u, REAPER_ELF64_R_X86_64_64, 0}
    };
    const ReaperElf64Object model = {sections, 2u, symbols, 2u, relocations, 1u};
    ReaperElf64Buffer object = {0}, executable = {0};
    ReaperElf64Error error = {0};
    assert(reaper_elf64_write_object(&model, &object, &error) == REAPER_ELF64_OK);

    ReaperElf64Buffer input_objects[] = {object};
    ReaperElf64LinkInput input = {input_objects, 1u, "_start", 0x400000u, 4096u};
    assert(reaper_elf64_link(&input, &executable, &error) == REAPER_ELF64_OK);
    assert(executable.size > 0x2000u);
    assert(memcmp(executable.data, "\x7f" "ELF", 4u) == 0);
    assert(read16(executable.data + 16u) == 2u);
    assert(read16(executable.data + 18u) == 62u);
    assert(read64(executable.data + 24u) == 0x401000u);
    assert(read64(executable.data + 32u) == 64u);
    assert(read16(executable.data + 56u) == 3u);

    const uint8_t *ph_text = executable.data + 64u + 56u;
    const uint8_t *ph_data = executable.data + 64u + 112u;
    assert(read32(ph_text) == 1u);
    assert((read32(ph_text + 4u) & 5u) == 5u);
    assert(read64(ph_text + 8u) == 0x1000u);
    assert(read64(ph_text + 16u) == 0x401000u);
    assert(read32(ph_data) == 1u);
    assert((read32(ph_data + 4u) & 6u) == 6u);
    assert(read64(ph_data + 8u) == 0x2000u);
    assert(read64(executable.data + 0x1002u) == 0x402000u);

    reaper_elf64_buffer_destroy(&object);
    reaper_elf64_buffer_destroy(&executable);
}

static void test_cross_object_symbol_resolution(void) {
    static const uint8_t caller_text[] = {0xe8, 0, 0, 0, 0, 0xc3};
    static const uint8_t callee_text[] = {0xc3};
    const ReaperElf64Section caller_sections[] = {
        {".text", REAPER_ELF64_SHT_PROGBITS, 0x6u, 16u, 0u,
         caller_text, sizeof caller_text}
    };
    const ReaperElf64Symbol caller_symbols[] = {
        {"_start", 0u, 0u, sizeof caller_text, REAPER_ELF64_STB_GLOBAL,
         REAPER_ELF64_STT_FUNC, 0u},
        {"external_fn", REAPER_ELF64_NO_SECTION, 0u, 0u,
         REAPER_ELF64_STB_GLOBAL, REAPER_ELF64_STT_NOTYPE, 0u}
    };
    const ReaperElf64Relocation caller_relocations[] = {
        {0u, 1u, 1u, REAPER_ELF64_R_X86_64_PLT32, -4}
    };
    const ReaperElf64Object caller_model = {
        caller_sections, 1u, caller_symbols, 2u, caller_relocations, 1u
    };
    const ReaperElf64Section callee_sections[] = {
        {".text", REAPER_ELF64_SHT_PROGBITS, 0x6u, 16u, 0u,
         callee_text, sizeof callee_text}
    };
    const ReaperElf64Symbol callee_symbols[] = {
        {"external_fn", 0u, 0u, sizeof callee_text, REAPER_ELF64_STB_GLOBAL,
         REAPER_ELF64_STT_FUNC, 0u}
    };
    const ReaperElf64Object callee_model = {
        callee_sections, 1u, callee_symbols, 1u, NULL, 0u
    };

    ReaperElf64Buffer objects[2] = {{0}};
    ReaperElf64Buffer executable = {0};
    ReaperElf64Error error = {0};
    assert(reaper_elf64_write_object(&caller_model, &objects[0], &error) == REAPER_ELF64_OK);
    assert(reaper_elf64_write_object(&callee_model, &objects[1], &error) == REAPER_ELF64_OK);
    ReaperElf64LinkInput input = {objects, 2u, "_start", 0x400000u, 4096u};
    assert(reaper_elf64_link(&input, &executable, &error) == REAPER_ELF64_OK);
    assert(read64(executable.data + 24u) == 0x401000u);
    assert((int32_t)read32(executable.data + 0x1001u) == 0xffbu);

    reaper_elf64_buffer_destroy(&objects[0]);
    reaper_elf64_buffer_destroy(&objects[1]);
    reaper_elf64_buffer_destroy(&executable);
}

static void test_duplicate_strong_symbol_rejected(void) {
    static const uint8_t code_a[] = {0xc3};
    static const uint8_t code_b[] = {0xc3};
    const ReaperElf64Section section_a = {
        ".text", REAPER_ELF64_SHT_PROGBITS, 0x6u, 16u, 0u, code_a, sizeof code_a
    };
    const ReaperElf64Section section_b = {
        ".text", REAPER_ELF64_SHT_PROGBITS, 0x6u, 16u, 0u, code_b, sizeof code_b
    };
    const ReaperElf64Symbol symbol_a = {
        "_start", 0u, 0u, 1u, REAPER_ELF64_STB_GLOBAL, REAPER_ELF64_STT_FUNC, 0u
    };
    const ReaperElf64Symbol symbol_b = {
        "_start", 0u, 0u, 1u, REAPER_ELF64_STB_GLOBAL, REAPER_ELF64_STT_FUNC, 0u
    };
    const ReaperElf64Object model_a = {&section_a, 1u, &symbol_a, 1u, NULL, 0u};
    const ReaperElf64Object model_b = {&section_b, 1u, &symbol_b, 1u, NULL, 0u};
    ReaperElf64Buffer objects[2] = {{0}};
    ReaperElf64Buffer output = {0};
    ReaperElf64Error error = {0};
    assert(reaper_elf64_write_object(&model_a, &objects[0], &error) == REAPER_ELF64_OK);
    assert(reaper_elf64_write_object(&model_b, &objects[1], &error) == REAPER_ELF64_OK);
    ReaperElf64LinkInput input = {objects, 2u, "_start", 0x400000u, 4096u};
    assert(reaper_elf64_link(&input, &output, &error) == REAPER_ELF64_INVALID_ARGUMENT);
    assert(output.data == NULL);
    reaper_elf64_buffer_destroy(&objects[0]);
    reaper_elf64_buffer_destroy(&objects[1]);
}

static void test_unresolved_symbol_and_wx_rejected(void) {
    static const uint8_t text[] = {0xe8, 0, 0, 0, 0, 0xc3};
    const ReaperElf64Section sections[] = {
        {".text", REAPER_ELF64_SHT_PROGBITS, 0x6u, 16u, 0u, text, sizeof text}
    };
    const ReaperElf64Symbol symbols[] = {
        {"_start", 0u, 0u, sizeof text, REAPER_ELF64_STB_GLOBAL,
         REAPER_ELF64_STT_FUNC, 0u},
        {"missing", REAPER_ELF64_NO_SECTION, 0u, 0u,
         REAPER_ELF64_STB_GLOBAL, REAPER_ELF64_STT_NOTYPE, 0u}
    };
    const ReaperElf64Relocation relocation = {
        0u, 1u, 1u, REAPER_ELF64_R_X86_64_PC32, -4
    };
    const ReaperElf64Object model = {sections, 1u, symbols, 2u, &relocation, 1u};
    ReaperElf64Buffer object = {0}, executable = {0};
    ReaperElf64Error error = {0};
    assert(reaper_elf64_write_object(&model, &object, &error) == REAPER_ELF64_OK);
    ReaperElf64Buffer input_objects[] = {object};
    ReaperElf64LinkInput input = {input_objects, 1u, "_start", 0x400000u, 4096u};
    assert(reaper_elf64_link(&input, &executable, &error) == REAPER_ELF64_UNSUPPORTED);
    assert(executable.data == NULL);

    reaper_elf64_buffer_destroy(&object);
    ReaperElf64Section wx = sections[0];
    wx.flags = 0x7u;
    const ReaperElf64Symbol local_symbols[] = {
        {"_start", 0u, 0u, sizeof text, REAPER_ELF64_STB_GLOBAL,
         REAPER_ELF64_STT_FUNC, 0u}
    };
    const ReaperElf64Object wx_model = {&wx, 1u, local_symbols, 1u, NULL, 0u};
    assert(reaper_elf64_write_object(&wx_model, &object, &error) == REAPER_ELF64_OK);
    input_objects[0] = object;
    assert(reaper_elf64_link(&input, &executable, &error) == REAPER_ELF64_UNSUPPORTED);
    reaper_elf64_buffer_destroy(&object);
}

static const uint8_t *find_section(
    const ReaperElf64Buffer *image,
    const char *wanted_name
) {
    const uint64_t shoff = read64(image->data + 40u);
    const uint16_t shentsize = read16(image->data + 58u);
    const uint16_t shnum = read16(image->data + 60u);
    const uint16_t shstrndx = read16(image->data + 62u);
    assert(shoff != 0u && shentsize == 64u && shnum >= 2u);
    assert(shstrndx < shnum);

    const uint8_t *shstr = image->data + (size_t)shoff +
        (size_t)shstrndx * shentsize;
    const uint64_t strings_offset = read64(shstr + 24u);
    const uint64_t strings_size = read64(shstr + 32u);
    assert(strings_offset <= image->size &&
           strings_size <= image->size - strings_offset);
    const char *strings = (const char *)(image->data + (size_t)strings_offset);

    for (uint16_t i = 1u; i < shnum; ++i) {
        const uint8_t *header = image->data + (size_t)shoff +
            (size_t)i * shentsize;
        const uint32_t name_offset = read32(header);
        if ((uint64_t)name_offset >= strings_size) continue;
        const char *name = strings + name_offset;
        if (memchr(name, '\\0', (size_t)(strings_size - name_offset)) == NULL)
            continue;
        if (strcmp(name, wanted_name) == 0) return header;
    }
    return NULL;
}

static void test_limine_request_sections_survive_link(void) {
    static const uint8_t text[] = {0xc3u};
    static const uint8_t requests_start[16] = {
        0x11u, 0x22u, 0x33u, 0x44u, 0x55u, 0x66u, 0x77u, 0x88u,
        0x91u, 0xa2u, 0xb3u, 0xc4u, 0xd5u, 0xe6u, 0xf7u, 0x08u
    };
    static const uint8_t requests[32] = {
        0x10u, 0x20u, 0x30u, 0x40u, 0x50u, 0x60u, 0x70u, 0x80u,
        0x01u, 0x02u, 0x03u, 0x04u, 0x05u, 0x06u, 0x07u, 0x08u,
        0x90u, 0xa0u, 0xb0u, 0xc0u, 0xd0u, 0xe0u, 0xf0u, 0x00u,
        0x09u, 0x19u, 0x29u, 0x39u, 0x49u, 0x59u, 0x69u, 0x79u
    };
    static const uint8_t requests_end[16] = {
        0xf1u, 0xe2u, 0xd3u, 0xc4u, 0xb5u, 0xa6u, 0x97u, 0x88u,
        0x81u, 0x72u, 0x63u, 0x54u, 0x45u, 0x36u, 0x27u, 0x18u
    };
    const ReaperElf64Section sections[] = {
        {".text", REAPER_ELF64_SHT_PROGBITS, 0x6u, 16u, 0u,
         text, sizeof text},
        {".limine_requests_start", REAPER_ELF64_SHT_PROGBITS, 0x2u, 8u, 0u,
         requests_start, sizeof requests_start},
        {".limine_requests", REAPER_ELF64_SHT_PROGBITS, 0x2u, 8u, 0u,
         requests, sizeof requests},
        {".limine_requests_end", REAPER_ELF64_SHT_PROGBITS, 0x2u, 8u, 0u,
         requests_end, sizeof requests_end}
    };
    const ReaperElf64Symbol entry = {
        "_start", 0u, 0u, sizeof text, REAPER_ELF64_STB_GLOBAL,
        REAPER_ELF64_STT_FUNC, 0u
    };
    const ReaperElf64Object model = {
        sections, 4u, &entry, 1u, NULL, 0u
    };
    ReaperElf64Buffer object = {0};
    ReaperElf64Buffer executable = {0};
    ReaperElf64Error error = {0};
    assert(reaper_elf64_write_object(&model, &object, &error) ==
           REAPER_ELF64_OK);

    ReaperElf64Buffer objects[] = {object};
    const ReaperElf64LinkInput input = {
        objects, 1u, "_start", 0x400000u, 4096u
    };
    assert(reaper_elf64_link(&input, &executable, &error) ==
           REAPER_ELF64_OK);
    assert(read64(executable.data + 40u) != 0u);
    assert(read16(executable.data + 58u) == 64u);
    assert(read16(executable.data + 60u) == 6u);
    assert(read16(executable.data + 62u) == 5u);

    const char *names[] = {
        ".limine_requests_start", ".limine_requests",
        ".limine_requests_end"
    };
    const uint8_t *expected[] = {
        requests_start, requests, requests_end
    };
    const size_t sizes[] = {
        sizeof requests_start, sizeof requests, sizeof requests_end
    };
    for (size_t i = 0u; i < 3u; ++i) {
        const uint8_t *section = find_section(&executable, names[i]);
        assert(section != NULL);
        assert(read32(section + 4u) == REAPER_ELF64_SHT_PROGBITS);
        assert((read64(section + 8u) & REAPER_ELF64_SHF_ALLOC) != 0u);
        const uint64_t offset = read64(section + 24u);
        const uint64_t size = read64(section + 32u);
        assert(size == sizes[i]);
        assert(offset <= executable.size && size <= executable.size - offset);
        assert(memcmp(executable.data + (size_t)offset, expected[i],
                      sizes[i]) == 0);
    }

    reaper_elf64_buffer_destroy(&object);
    reaper_elf64_buffer_destroy(&executable);
}

int main(void) {
    test_static_link_and_relocation();
    test_limine_request_sections_survive_link();
    test_unresolved_symbol_and_wx_rejected();
    test_cross_object_symbol_resolution();
    test_duplicate_strong_symbol_rejected();
    puts("ELF64 static linker tests passed");
    return 0;
}
