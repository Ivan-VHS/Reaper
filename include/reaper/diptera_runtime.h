#ifndef REAPER_DIPTERA_RUNTIME_H
#define REAPER_DIPTERA_RUNTIME_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_DIPTERA_RUNTIME_ABI 1U

typedef enum {
    REAPER_DIPTERA_OK = 0,
    REAPER_DIPTERA_INVALID_ARGUMENT,
    REAPER_DIPTERA_CAPACITY,
    REAPER_DIPTERA_OVERFLOW
} ReaperDipteraStatus;

typedef struct {
    size_t offset;
    size_t count;
} ReaperDipteraRange;

typedef struct {
    size_t worker_index;
    size_t offset;
    size_t count;
} ReaperDipteraWorker;

/* Balanced contiguous partitions. A zero-item input produces empty ranges. */
ReaperDipteraStatus reaper_diptera_facet_plan(
    size_t item_count,
    size_t facet_count,
    ReaperDipteraRange *ranges,
    size_t range_capacity
);

/* Deterministic fan-out plan only; this function does not create threads. */
ReaperDipteraStatus reaper_diptera_pool_plan(
    size_t item_count,
    size_t worker_count,
    ReaperDipteraWorker *workers,
    size_t worker_capacity
);

/* attempt is zero-based; delay is base * 2^attempt, capped without overflow. */
ReaperDipteraStatus reaper_diptera_retry_delay(
    uint32_t attempt,
    uint32_t base_delay_ms,
    uint32_t maximum_delay_ms,
    uint32_t *delay_ms
);

/* Numeric watchdog comparison. All numeric inputs and outputs must be finite. */
ReaperDipteraStatus reaper_diptera_scope_drift(
    double goal,
    double observed,
    double tolerance,
    double *drift,
    int *stable
);

/* changed is nonzero when candidate differs from current. */
ReaperDipteraStatus reaper_diptera_saccade_transition(
    const char *current,
    const char *candidate,
    int *changed
);

/*
 * Normalize CRLF/CR to LF, remove ASCII C0/DEL controls except TAB/LF,
 * and remove trailing spaces/tabs from each line. UTF-8 bytes are preserved.
 * output_bytes excludes the terminating NUL. Source and destination ranges
 * must not overlap. On capacity failure destination is left untouched and
 * output_bytes is set to zero.
 */
ReaperDipteraStatus reaper_diptera_tarsate(
    const char *source,
    size_t source_bytes,
    char *destination,
    size_t destination_capacity,
    size_t *output_bytes
);

#ifdef __cplusplus
}
#endif

#endif
