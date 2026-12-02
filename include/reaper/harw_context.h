#ifndef REAPER_HARW_CONTEXT_H
#define REAPER_HARW_CONTEXT_H

#include "reaper/harw.h"
#include "reaper/harw_value.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_HARW_CONTEXT_MAX_SCHEMAS 256u

typedef struct {
    ReaperHarwDictionary dictionary;
    ReaperHarwSchema *schemas;
    size_t schema_count;
    size_t schema_capacity;
    uint32_t epoch;
} ReaperHarwContext;

void reaper_harw_context_init(ReaperHarwContext *context);
void reaper_harw_context_free(ReaperHarwContext *context);

/* Apply one fully decoded record in stream order. dict/schema records update
 * context; doc/event records resolve dictionary refs and validate the active
 * schema named in the record header. All changes are monotonic and bounded. */
int reaper_harw_context_process_record(ReaperHarwContext *context,
                                      const ReaperHarwRecord *record,
                                      const void *payload,
                                      size_t payload_length,
                                      ReaperHarwValueError *error);

const ReaperHarwSchema *reaper_harw_context_find_schema(
    const ReaperHarwContext *context, const char *schema_id);

#ifdef __cplusplus
}
#endif

#endif
