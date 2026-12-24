#include "reaper/seadlow_spans.h"

#include <assert.h>
#include <stddef.h>
#include <stdint.h>

static void test_triangle_and_winding_are_deterministic(void) {
    const ReaperSeadlowPoint vertices[3] = {{1, 1}, {5, 1}, {1, 5}};
    const ReaperSeadlowPoint reversed[3] = {{1, 5}, {5, 1}, {1, 1}};
    ReaperSeadlowSpan forward[8] = {{0, 0, 0}};
    ReaperSeadlowSpan backward[8] = {{0, 0, 0}};
    size_t forward_count = 0u;
    size_t backward_count = 0u;
    ReaperSeadlowSpanReport report = {0u, 0u};
    ReaperSeadlowSpanError error = {{0}};

    assert(reaper_seadlow_triangle_spans(vertices, 8u, 8u, forward, 8u,
        &forward_count, &report, &error));
    assert(reaper_seadlow_triangle_spans(reversed, 8u, 8u, backward, 8u,
        &backward_count, NULL, &error));
    assert(forward_count == 3u);
    assert(backward_count == forward_count);
    assert(forward[0].y == 1 && forward[0].x_begin == 1 && forward[0].x_end == 4);
    assert(forward[1].y == 2 && forward[1].x_begin == 1 && forward[1].x_end == 3);
    assert(forward[2].y == 3 && forward[2].x_begin == 1 && forward[2].x_end == 2);
    for (size_t index = 0u; index < forward_count; ++index) {
        assert(forward[index].y == backward[index].y);
        assert(forward[index].x_begin == backward[index].x_begin);
        assert(forward[index].x_end == backward[index].x_end);
    }
    assert(report.rows_tested == 4u);
    assert(report.spans_written == 3u);
    assert(error.message[0] == '\0');
}

static void test_clipping_and_empty_triangles(void) {
    const ReaperSeadlowPoint clipped[3] = {{-2, -2}, {4, -2}, {-2, 4}};
    const ReaperSeadlowPoint outside[3] = {{20, 20}, {24, 20}, {20, 24}};
    const ReaperSeadlowPoint flat[3] = {{0, 2}, {4, 2}, {8, 2}};
    ReaperSeadlowSpan spans[8] = {{0, 0, 0}};
    size_t count = 0u;
    ReaperSeadlowSpanError error = {{0}};

    assert(reaper_seadlow_triangle_spans(clipped, 4u, 4u, spans, 8u,
        &count, NULL, &error));
    assert(count == 1u);
    assert(spans[0].y == 0 && spans[0].x_begin == 0 && spans[0].x_end == 1);

    assert(reaper_seadlow_triangle_spans(outside, 4u, 4u, spans, 8u,
        &count, NULL, &error));
    assert(count == 0u);
    assert(reaper_seadlow_triangle_spans(flat, 8u, 8u, spans, 8u,
        &count, NULL, &error));
    assert(count == 0u);
}

static void test_capacity_failure_does_not_partially_write(void) {
    const ReaperSeadlowPoint vertices[3] = {{1, 1}, {5, 1}, {1, 5}};
    ReaperSeadlowSpan spans[2] = {{77, 77, 77}, {88, 88, 88}};
    const ReaperSeadlowSpan expected[2] = {{77, 77, 77}, {88, 88, 88}};
    size_t count = 0u;
    ReaperSeadlowSpanError error = {{0}};

    assert(!reaper_seadlow_triangle_spans(vertices, 8u, 8u, spans, 2u,
        &count, NULL, &error));
    assert(count == 3u);
    assert(spans[0].y == expected[0].y && spans[0].x_begin == expected[0].x_begin);
    assert(spans[1].y == expected[1].y && spans[1].x_end == expected[1].x_end);
    assert(error.message[0] != '\0');
}

static void test_invalid_inputs_fail_closed(void) {
    const ReaperSeadlowPoint vertices[3] = {{0, 0}, {2, 0}, {0, 2}};
    const ReaperSeadlowPoint invalid[3] = {{0, 0}, {2, 0}, {32769, 2}};
    ReaperSeadlowSpan spans[4] = {{0, 0, 0}};
    size_t count = 0u;
    ReaperSeadlowSpanError error = {{0}};

    assert(!reaper_seadlow_triangle_spans(vertices, 0u, 4u, spans, 4u,
        &count, NULL, &error));
    assert(!reaper_seadlow_triangle_spans(vertices,
        REAPER_SEADLOW_SPANS_MAX_DIMENSION + 1u, 4u, spans, 4u,
        &count, NULL, &error));
    assert(!reaper_seadlow_triangle_spans(invalid, 4u, 4u, spans, 4u,
        &count, NULL, &error));
    assert(!reaper_seadlow_triangle_spans(NULL, 4u, 4u, spans, 4u,
        &count, NULL, &error));
    assert(!reaper_seadlow_triangle_spans(vertices, 4u, 4u, spans, 4u,
        NULL, NULL, &error));
}

int main(void) {
    test_triangle_and_winding_are_deterministic();
    test_clipping_and_empty_triangles();
    test_capacity_failure_does_not_partially_write();
    test_invalid_inputs_fail_closed();
    return 0;
}
