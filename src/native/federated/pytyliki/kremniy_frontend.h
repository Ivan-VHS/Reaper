#ifndef PYTYLIKI_KREMNIY_FRONTEND_H
#define PYTYLIKI_KREMNIY_FRONTEND_H

#include "layout_contract.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define KREMNIY_MAX_SOURCE_BYTES UINT32_C(65536)

typedef enum {
    KREMNIY_OK = 0,
    KREMNIY_INVALID_ARGUMENT = 1,
    KREMNIY_LIMIT_EXCEEDED = 2,
    KREMNIY_SYNTAX_ERROR = 3,
    KREMNIY_UNSUPPORTED_TARGET = 4,
    KREMNIY_DUPLICATE_NAME = 5,
    KREMNIY_UNKNOWN_TYPE = 6,
    KREMNIY_UNKNOWN_FIELD = 7,
    KREMNIY_STATIC_ASSERT_FAILED = 8,
    KREMNIY_LAYOUT_REJECTED = 9,
    KREMNIY_UNSUPPORTED_DECLARATION = 10,
    KREMNIY_REGION_REJECTED = 11,
    KREMNIY_IRQ_REJECTED = 12,
    KREMNIY_BARRIER_REJECTED = 13
} kremniy_status;

typedef struct {
    uint32_t struct_size;
    uint32_t status;
    uint32_t line;
    uint32_t column;
    uint32_t type_count;
    uint32_t contract_count;
    uint32_t region_count;
    uint32_t irq_count;
    uint32_t barrier_count;
    uint32_t field_index;
    uint32_t layout_status;
    char message[128];
} kremniy_report_v1;

/* Parse and validate the implemented KREMNIY source subset.
   The operation is bounded, read-only and performs no allocation. */
kremniy_status kremniy_validate_source(const char *source,
                                       size_t source_length,
                                       kremniy_report_v1 *report);

const char *kremniy_status_code(kremniy_status status);

#ifdef __cplusplus
}
#endif

#endif
