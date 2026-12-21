#include "reaper/seadlow_abstract.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int bit_at(const uint8_t *bytes, size_t index) {
    return (bytes[index / 8u] >> (unsigned)(index % 8u)) & 1u;
}

static unsigned two_bits_at(const uint8_t *bytes, size_t index) {
    return (unsigned)((bytes[index / 4u] >> (unsigned)((index % 4u) * 2u)) & 3u);
}

static const uint8_t *plane(
    const uint8_t *encoded,
    const ReaperSeadlowAbstractReport *report,
    ReaperSeadlowAbstractPlane id
) {
    return encoded + report->plane_offsets[(size_t)id];
}

static void encode_one(
    const uint8_t pixels[64],
    uint8_t *encoded,
    ReaperSeadlowAbstractReport *report
) {
    ReaperSeadlowAbstractError error = {{0}};
    const size_t bytes = reaper_seadlow_abstract_required_bytes(1u, 1u);
    assert(bytes == 5u);
    assert(reaper_seadlow_abstract_encode(pixels, 8u, 8u, 8u, 127u,
        1u, 1u, encoded, bytes, report, &error));
    assert(error.message[0] == '\0');
}

static void test_sizes_and_invalid_dimensions(void) {
    assert(reaper_seadlow_abstract_required_bytes(1u, 1u) == 5u);
    assert(reaper_seadlow_abstract_required_bytes(8u, 8u) == 56u);
    assert(reaper_seadlow_abstract_required_bytes(0u, 8u) == 0u);
    assert(reaper_seadlow_abstract_required_bytes(SIZE_MAX, 2u) == 0u);
}

static void test_blank_and_full_coverage(void) {
    uint8_t pixels[64];
    uint8_t encoded[5];
    ReaperSeadlowAbstractReport report;
    memset(pixels, 255, sizeof pixels);
    encode_one(pixels, encoded, &report);

    assert(report.ink_pixels == 0u);
    assert(report.occupied_cells == 0u);
    assert(report.direction_valid_cells == 0u);
    assert(report.interference_cells == 0u);
    assert(two_bits_at(plane(encoded, &report, REAPER_SEADLOW_ABSTRACT_DENSITY), 0u) == 0u);

    memset(pixels, 0, sizeof pixels);
    encode_one(pixels, encoded, &report);
    assert(report.ink_pixels == 64u);
    assert(report.occupied_cells == 1u);
    assert(report.density_cells[3] == 1u);
    assert(bit_at(plane(encoded, &report, REAPER_SEADLOW_ABSTRACT_OCCUPANCY), 0u));
    assert(bit_at(plane(encoded, &report, REAPER_SEADLOW_ABSTRACT_DIRECTION_VALID), 0u));
    assert(bit_at(plane(encoded, &report, REAPER_SEADLOW_ABSTRACT_INTERFERENCE), 0u));
    assert(two_bits_at(plane(encoded, &report, REAPER_SEADLOW_ABSTRACT_DENSITY), 0u) == 3u);
}

static void test_directional_fields(void) {
    uint8_t pixels[64];
    uint8_t encoded[5];
    ReaperSeadlowAbstractReport report;

    memset(pixels, 255, sizeof pixels);
    for (size_t x = 0u; x < 8u; ++x) pixels[3u * 8u + x] = 0u;
    encode_one(pixels, encoded, &report);
    assert(two_bits_at(plane(encoded, &report, REAPER_SEADLOW_ABSTRACT_DIRECTION), 0u) ==
        REAPER_SEADLOW_ABSTRACT_HORIZONTAL);
    assert(!bit_at(plane(encoded, &report, REAPER_SEADLOW_ABSTRACT_INTERFERENCE), 0u));

    memset(pixels, 255, sizeof pixels);
    for (size_t y = 0u; y < 8u; ++y) pixels[y * 8u + 3u] = 0u;
    encode_one(pixels, encoded, &report);
    assert(two_bits_at(plane(encoded, &report, REAPER_SEADLOW_ABSTRACT_DIRECTION), 0u) ==
        REAPER_SEADLOW_ABSTRACT_VERTICAL);

    memset(pixels, 255, sizeof pixels);
    for (size_t i = 0u; i < 8u; ++i) pixels[i * 8u + i] = 0u;
    encode_one(pixels, encoded, &report);
    assert(two_bits_at(plane(encoded, &report, REAPER_SEADLOW_ABSTRACT_DIRECTION), 0u) ==
        REAPER_SEADLOW_ABSTRACT_DIAGONAL_DOWN);

    memset(pixels, 255, sizeof pixels);
    for (size_t i = 0u; i < 8u; ++i) pixels[(7u - i) * 8u + i] = 0u;
    encode_one(pixels, encoded, &report);
    assert(two_bits_at(plane(encoded, &report, REAPER_SEADLOW_ABSTRACT_DIRECTION), 0u) ==
        REAPER_SEADLOW_ABSTRACT_DIAGONAL_UP);
}

static void test_interference_marks_overlapping_directions(void) {
    uint8_t pixels[64];
    uint8_t encoded[5];
    ReaperSeadlowAbstractReport report;
    memset(pixels, 255, sizeof pixels);
    for (size_t x = 0u; x < 8u; ++x) pixels[3u * 8u + x] = 0u;
    for (size_t y = 0u; y < 8u; ++y) pixels[y * 8u + 3u] = 0u;
    encode_one(pixels, encoded, &report);
    assert(report.interference_cells == 1u);
    assert(bit_at(plane(encoded, &report, REAPER_SEADLOW_ABSTRACT_INTERFERENCE), 0u));
}

static void test_strided_non_divisible_grid_and_tail_bits(void) {
    enum { WIDTH = 11, HEIGHT = 7, STRIDE = 14, GRID_WIDTH = 3, GRID_HEIGHT = 2 };
    uint8_t pixels[STRIDE * HEIGHT];
    const size_t bytes = reaper_seadlow_abstract_required_bytes(GRID_WIDTH, GRID_HEIGHT);
    uint8_t encoded[32];
    ReaperSeadlowAbstractReport report;
    ReaperSeadlowAbstractError error = {{0}};

    memset(pixels, 255, sizeof pixels);
    for (size_t y = 0u; y < HEIGHT; ++y) {
        pixels[y * STRIDE + 2u] = 10u;
        pixels[y * STRIDE + 6u] = 10u;
        pixels[y * STRIDE + 10u] = 10u;
    }
    assert(bytes == 7u);
    assert(reaper_seadlow_abstract_encode(pixels, WIDTH, HEIGHT, STRIDE, 127u,
        GRID_WIDTH, GRID_HEIGHT, encoded, sizeof encoded, &report, &error));
    assert(report.cell_count == 6u);
    assert(report.encoded_bytes == bytes);
    assert(report.source_width == WIDTH && report.source_height == HEIGHT);
    assert(report.plane_offsets[0] == 0u);
    assert(report.plane_offsets[1] == 1u);
    assert(report.plane_offsets[2] == 2u);
    assert(report.plane_offsets[3] == 3u);
    assert(report.plane_offsets[4] == 5u);
    assert((encoded[0] & 0xC0u) == 0u); /* Two unused occupancy bits. */
    assert((encoded[1] & 0xC0u) == 0u); /* Two unused direction-valid bits. */
    assert((encoded[2] & 0xC0u) == 0u); /* Two unused interference bits. */
    assert((encoded[4] & 0xF0u) == 0u); /* Two unused density lanes. */
    assert((encoded[6] & 0xF0u) == 0u); /* Two unused direction lanes. */
}

static void test_rejects_invalid_input_and_overlap(void) {
    uint8_t pixels[64];
    uint8_t encoded[8];
    ReaperSeadlowAbstractReport report;
    ReaperSeadlowAbstractError error = {{0}};
    memset(pixels, 255, sizeof pixels);

    assert(!reaper_seadlow_abstract_encode(NULL, 8u, 8u, 8u, 127u,
        1u, 1u, encoded, sizeof encoded, &report, &error));
    assert(error.message[0] != '\0');

    assert(!reaper_seadlow_abstract_encode(pixels, 8u, 8u, 7u, 127u,
        1u, 1u, encoded, sizeof encoded, &report, &error));
    assert(strstr(error.message, "stride") != NULL);

    assert(!reaper_seadlow_abstract_encode(pixels, 8u, 8u, 8u, 127u,
        9u, 1u, encoded, sizeof encoded, &report, &error));
    assert(strstr(error.message, "at least one") != NULL);

    assert(!reaper_seadlow_abstract_encode(pixels, 8u, 8u, 8u, 127u,
        1u, 1u, encoded, 4u, &report, &error));
    assert(strstr(error.message, "capacity") != NULL);

    assert(!reaper_seadlow_abstract_encode(pixels, 8u, 8u, 8u, 127u,
        1u, 1u, pixels + 1u, 5u, &report, &error));
    assert(strstr(error.message, "overlap") != NULL);
}

int main(void) {
    test_sizes_and_invalid_dimensions();
    test_blank_and_full_coverage();
    test_directional_fields();
    test_interference_marks_overlapping_directions();
    test_strided_non_divisible_grid_and_tail_bits();
    test_rejects_invalid_input_and_overlap();
    puts("Seadlow abstract image tests passed.");
    return 0;
}
