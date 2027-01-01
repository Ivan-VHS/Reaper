#ifndef REAPER_SEADLOW_SPANS_H
#define REAPER_SEADLOW_SPANS_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_SEADLOW_SPANS_MAX_DIMENSION 32768u
#define REAPER_SEADLOW_SPANS_COORD_LIMIT 32768

typedef struct {
    int32_t x;
    int32_t y;
} ReaperSeadlowPoint;

typedef struct {
    int32_t y;
    int32_t x_begin;
    int32_t x_end;
} ReaperSeadlowSpan;

typedef struct {
    size_t rows_tested;
    size_t spans_written;
} ReaperSeadlowSpanReport;

typedef struct {
    char message[192];
} ReaperSeadlowSpanError;

/*
 * Rasterize one triangle into clipped, half-open horizontal spans.
 * Pixel centers are sampled at (x + 0.5, y + 0.5); upper edges are included
 * and lower edges are excluded. x_end is exclusive. The function performs
 * no allocation, clips to [0, width) x [0, height), and has deterministic
 * integer arithmetic. On insufficient capacity, *span_count receives the
 * required number of spans and the output buffer is left untouched.
 *
 * Coordinates must be in [-32768, 32768], dimensions in [1, 32768].
 */
int reaper_seadlow_triangle_spans(
    const ReaperSeadlowPoint vertices[3],
    uint32_t width,
    uint32_t height,
    ReaperSeadlowSpan *spans,
    size_t span_capacity,
    size_t *span_count,
    ReaperSeadlowSpanReport *report,
    ReaperSeadlowSpanError *error
);

#ifdef __cplusplus
}
#endif

#endif
