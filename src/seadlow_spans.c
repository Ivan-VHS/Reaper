#include "reaper/seadlow_spans.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

#define Q16_ONE INT64_C(65536)
#define Q16_HALF INT64_C(32768)

static int fail(ReaperSeadlowSpanError *error, const char *message) {
    if (error != NULL) {
        (void)snprintf(error->message, sizeof error->message, "%s", message);
    }
    return 0;
}

static void clear_report(ReaperSeadlowSpanReport *report) {
    if (report != NULL) memset(report, 0, sizeof *report);
}

static int64_t ceil_q16_to_pixel(int64_t value) {
    const int64_t quotient = value / Q16_ONE;
    const int64_t remainder = value % Q16_ONE;
    return remainder > 0 ? quotient + INT64_C(1) : quotient;
}

static int edge_intersection_q16(
    ReaperSeadlowPoint first,
    ReaperSeadlowPoint second,
    int32_t row,
    int64_t *intersection
) {
    if (first.y == second.y) return 0;
    if (first.y > second.y) {
        const ReaperSeadlowPoint temporary = first;
        first = second;
        second = temporary;
    }

    const int64_t sample_y_twice = (int64_t)row * INT64_C(2) + INT64_C(1);
    const int64_t top_y_twice = (int64_t)first.y * INT64_C(2);
    const int64_t bottom_y_twice = (int64_t)second.y * INT64_C(2);
    if (sample_y_twice < top_y_twice || sample_y_twice >= bottom_y_twice) {
        return 0;
    }

    const int64_t delta_x = (int64_t)second.x - (int64_t)first.x;
    const int64_t delta_y = (int64_t)second.y - (int64_t)first.y;
    const int64_t sample_offset = sample_y_twice - top_y_twice;
    const int64_t scaled_delta = delta_x * sample_offset * Q16_HALF;
    *intersection = (int64_t)first.x * Q16_ONE + scaled_delta / delta_y;
    return 1;
}

static int triangle_span_at_row(
    const ReaperSeadlowPoint vertices[3],
    uint32_t width,
    int32_t row,
    ReaperSeadlowSpan *span
) {
    int64_t intersections[3] = {INT64_C(0), INT64_C(0), INT64_C(0)};
    size_t count = 0u;

    for (size_t edge = 0u; edge < 3u; ++edge) {
        const size_t next = edge == 2u ? 0u : edge + 1u;
        int64_t intersection = 0;
        if (edge_intersection_q16(vertices[edge], vertices[next], row,
                &intersection)) {
            intersections[count] = intersection;
            ++count;
        }
    }

    if (count < 2u) return 0;

    int64_t left = intersections[0];
    int64_t right = intersections[1];
    if (left > right) {
        const int64_t temporary = left;
        left = right;
        right = temporary;
    }
    for (size_t index = 2u; index < count; ++index) {
        if (intersections[index] < left) left = intersections[index];
        if (intersections[index] > right) right = intersections[index];
    }

    int64_t begin = ceil_q16_to_pixel(left - Q16_HALF);
    int64_t end = ceil_q16_to_pixel(right - Q16_HALF);
    if (begin < INT64_C(0)) begin = INT64_C(0);
    if (end > (int64_t)width) end = (int64_t)width;
    if (begin >= end) return 0;

    span->y = row;
    span->x_begin = (int32_t)begin;
    span->x_end = (int32_t)end;
    return 1;
}

int reaper_seadlow_triangle_spans(
    const ReaperSeadlowPoint vertices[3],
    uint32_t width,
    uint32_t height,
    ReaperSeadlowSpan *spans,
    size_t span_capacity,
    size_t *span_count,
    ReaperSeadlowSpanReport *report,
    ReaperSeadlowSpanError *error
) {
    clear_report(report);
    if (error != NULL) error->message[0] = '\0';
    if (span_count == NULL) return fail(error, "span count output is mandatory");
    *span_count = 0u;
    if (vertices == NULL) return fail(error, "triangle vertices are mandatory");
    if (width == 0u || height == 0u ||
        width > REAPER_SEADLOW_SPANS_MAX_DIMENSION ||
        height > REAPER_SEADLOW_SPANS_MAX_DIMENSION) {
        return fail(error, "target dimensions are outside the supported bounds");
    }

    /* Copy the small input before any output write, allowing safe aliasing. */
    ReaperSeadlowPoint points[3] = {vertices[0], vertices[1], vertices[2]};
    int32_t minimum_y = points[0].y;
    int32_t maximum_y = points[0].y;
    for (size_t index = 0u; index < 3u; ++index) {
        if (points[index].x < -REAPER_SEADLOW_SPANS_COORD_LIMIT ||
            points[index].x > REAPER_SEADLOW_SPANS_COORD_LIMIT ||
            points[index].y < -REAPER_SEADLOW_SPANS_COORD_LIMIT ||
            points[index].y > REAPER_SEADLOW_SPANS_COORD_LIMIT) {
            return fail(error, "triangle coordinate is outside the supported bounds");
        }
        if (points[index].y < minimum_y) minimum_y = points[index].y;
        if (points[index].y > maximum_y) maximum_y = points[index].y;
    }

    int32_t first_row = minimum_y < 0 ? 0 : minimum_y;
    int32_t last_row = maximum_y;
    if (last_row > (int32_t)height) last_row = (int32_t)height;
    if (first_row >= last_row) return 1;

    size_t required = 0u;
    for (int32_t row = first_row; row < last_row; ++row) {
        ReaperSeadlowSpan ignored = {0, 0, 0};
        if (triangle_span_at_row(points, width, row, &ignored)) ++required;
    }
    *span_count = required;
    if (report != NULL) {
        report->rows_tested = (size_t)(last_row - first_row);
    }
    if (required > span_capacity || (required != 0u && spans == NULL)) {
        return fail(error, "span buffer capacity is insufficient");
    }

    size_t written = 0u;
    for (int32_t row = first_row; row < last_row; ++row) {
        ReaperSeadlowSpan span = {0, 0, 0};
        if (triangle_span_at_row(points, width, row, &span)) {
            spans[written] = span;
            ++written;
        }
    }

    *span_count = written;
    if (report != NULL) report->spans_written = written;
    if (error != NULL) error->message[0] = '\0';
    return 1;
}
