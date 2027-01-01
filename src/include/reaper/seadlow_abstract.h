#ifndef REAPER_SEADLOW_ABSTRACT_H
#define REAPER_SEADLOW_ABSTRACT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_SEADLOW_ABSTRACT_SCHEMA "reaper.seadlow-abstract-image.v1"
#define REAPER_SEADLOW_ABSTRACT_DIRECTION_COUNT 4u
#define REAPER_SEADLOW_ABSTRACT_PLANE_COUNT 5u

typedef enum {
    REAPER_SEADLOW_ABSTRACT_OCCUPANCY = 0,
    REAPER_SEADLOW_ABSTRACT_DIRECTION_VALID = 1,
    REAPER_SEADLOW_ABSTRACT_INTERFERENCE = 2,
    REAPER_SEADLOW_ABSTRACT_DENSITY = 3,
    REAPER_SEADLOW_ABSTRACT_DIRECTION = 4
} ReaperSeadlowAbstractPlane;

typedef enum {
    REAPER_SEADLOW_ABSTRACT_HORIZONTAL = 0,
    REAPER_SEADLOW_ABSTRACT_VERTICAL = 1,
    REAPER_SEADLOW_ABSTRACT_DIAGONAL_DOWN = 2,
    REAPER_SEADLOW_ABSTRACT_DIAGONAL_UP = 3
} ReaperSeadlowAbstractDirection;

typedef struct {
    size_t source_width;
    size_t source_height;
    size_t grid_width;
    size_t grid_height;
    size_t cell_count;
    size_t plane_offsets[REAPER_SEADLOW_ABSTRACT_PLANE_COUNT];
    size_t plane_sizes[REAPER_SEADLOW_ABSTRACT_PLANE_COUNT];
    uint8_t plane_bits_per_cell[REAPER_SEADLOW_ABSTRACT_PLANE_COUNT];
    size_t encoded_bytes;
    uint8_t luma_threshold;
    uint64_t ink_pixels;
    size_t occupied_cells;
    size_t direction_valid_cells;
    size_t interference_cells;
    size_t density_cells[4];
    uint64_t directional_energy[REAPER_SEADLOW_ABSTRACT_DIRECTION_COUNT];
} ReaperSeadlowAbstractReport;

typedef struct {
    char message[192];
} ReaperSeadlowAbstractError;

/* Returns the exact encoded size, or 0 for zero dimensions/overflow. */
size_t reaper_seadlow_abstract_required_bytes(size_t grid_width, size_t grid_height);

/*
 * Encode a decoded 8-bit grayscale raster into five deterministic bit planes.
 * Pixels <= luma_threshold are treated as ink. The source image is divided
 * evenly over grid_width * grid_height cells.
 *
 * Plane order:
 *   0: occupancy       1 bit/cell, any ink in the cell
 *   1: direction-valid 1 bit/cell, at least one adjacent ink pair
 *   2: interference    1 bit/cell, two orientations with comparable energy
 *   3: density         2 bits/cell, quantized ink coverage (0..3)
 *   4: direction       2 bits/cell, dominant H/V/diagonal-down/diagonal-up
 *
 * Bits are packed least-significant-bit first. The output buffer must not
 * overlap the source raster. No glyph, character, OCR or symbol recognition
 * is performed. The caller owns raster decoding and both buffers.
 */
int reaper_seadlow_abstract_encode(
    const uint8_t *luma,
    size_t width,
    size_t height,
    size_t stride,
    uint8_t luma_threshold,
    size_t grid_width,
    size_t grid_height,
    uint8_t *encoded,
    size_t encoded_capacity,
    ReaperSeadlowAbstractReport *report,
    ReaperSeadlowAbstractError *error
);

#ifdef __cplusplus
}
#endif

#endif
