#ifndef PYTYLIKI_KREMNIY_ELF64_H
#define PYTYLIKI_KREMNIY_ELF64_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define KREMNIY_ELF64_PROBE_SIZE ((size_t)528u)
#define KREMNIY_ELF64_MAX_TEXT_BYTES ((size_t)65536u)
#define KREMNIY_ELF64_MAX_SYMBOL_NAME ((size_t)128u)
#define KREMNIY_ELF64_MAX_OBJECT_SIZE (KREMNIY_ELF64_MAX_TEXT_BYTES + (size_t)1024u)

typedef enum {
    KREMNIY_ELF64_OK = 0,
    KREMNIY_ELF64_INVALID_ARGUMENT = 1,
    KREMNIY_ELF64_BUFFER_TOO_SMALL = 2,
    KREMNIY_ELF64_INVALID_ELF_INPUT = 3
} kremniy_elf64_status;

/* Emit a deterministic ELF64 ET_REL probe with one x86-64 function symbol.
   Output storage is caller-owned; this routine performs no allocation. */
kremniy_elf64_status kremniy_emit_probe_elf64(uint8_t *output,
                                              size_t capacity,
                                              size_t *written);

/* Emit a bounded ELF64 ET_REL x86-64 object with one global function.
   Inputs are caller-owned and must not overlap output. No allocation or
   execution occurs; output is unchanged when capacity is insufficient. */
kremniy_elf64_status kremniy_emit_x86_64_elf64_object(
    uint8_t *output, size_t capacity,
    const uint8_t *text, size_t text_size,
    const char *symbol_name, size_t symbol_name_size,
    size_t *written);

const char *kremniy_elf64_status_code(kremniy_elf64_status status);

#ifdef __cplusplus
}
#endif

#endif
