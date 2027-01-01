#ifndef PYTYLIKI_LAYOUT_CONTRACT_H
#define PYTYLIKI_LAYOUT_CONTRACT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PL_LAYOUT_ABI_VERSION UINT32_C(1)
#define PL_LAYOUT_MAX_FIELDS UINT32_C(256)
#define PL_LAYOUT_NAME_MAX 32u
#define PL_LAYOUT_ERROR_MESSAGE_CAP 96u

typedef enum {
    PL_LAYOUT_OK = 0,
    PL_LAYOUT_INVALID_ARGUMENT = 1,
    PL_LAYOUT_UNSUPPORTED_ABI = 2,
    PL_LAYOUT_INVALID_TYPE = 3,
    PL_LAYOUT_INVALID_FIELD = 4,
    PL_LAYOUT_MISALIGNED = 5,
    PL_LAYOUT_OVERLAP = 6,
    PL_LAYOUT_OUT_OF_BOUNDS = 7,
    PL_LAYOUT_OVERFLOW = 8,
    PL_LAYOUT_INVALID_BITFIELD = 9,
    PL_LAYOUT_INVALID_LAYOUT = 10
} pl_layout_status;

typedef enum {
    PL_LAYOUT_SCALAR = 1,
    PL_LAYOUT_ARRAY = 2,
    PL_LAYOUT_STRUCT = 3,
    PL_LAYOUT_UNION = 4
} pl_layout_kind;

enum {
    PL_LAYOUT_TYPE_PACKED = UINT32_C(1) << 0,
    PL_LAYOUT_FIELD_BITFIELD = UINT32_C(1) << 0
};

typedef struct {
    uint32_t struct_size;
    uint32_t abi_version;
    char name[PL_LAYOUT_NAME_MAX];
    uint64_t offset;
    uint64_t size;
    uint32_t alignment;
    uint32_t flags;
    uint32_t bit_offset;
    uint32_t bit_width;
    uint32_t storage_bits;
    uint32_t reserved;
} pl_layout_field_v1;

typedef struct {
    uint32_t struct_size;
    uint32_t abi_version;
    uint32_t kind;
    uint32_t flags;
    uint64_t size;
    uint32_t alignment;
    uint32_t field_count;
    uint64_t element_size;
    uint64_t element_count;
    uint32_t element_alignment;
    uint32_t reserved;
    const pl_layout_field_v1 *fields;
} pl_layout_type_v1;

typedef struct {
    uint32_t struct_size;
    uint32_t abi_version;
    uint32_t status;
    uint32_t field_index;
    char message[PL_LAYOUT_ERROR_MESSAGE_CAP];
} pl_layout_error_v1;

/* Initialize before passing a non-null diagnostic record to the validator. */
void pl_layout_error_init(pl_layout_error_v1 *error);

/* Validate caller-owned layout descriptors. The function performs no allocation. */
pl_layout_status pl_layout_contract_validate(
    const pl_layout_type_v1 *type,
    pl_layout_error_v1 *error);

const char *pl_layout_status_string(pl_layout_status status);

#ifdef __cplusplus
}
#endif

#endif
