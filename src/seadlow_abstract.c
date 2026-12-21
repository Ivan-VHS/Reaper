#include "reaper/seadlow_abstract.h"

#include "reaper/seadlow.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int fail(ReaperSeadlowAbstractError *error, const char *message) {
    if (error != NULL) {
        (void)snprintf(error->message, sizeof error->message, "%s", message);
    }
    return 0;
}

static int checked_add_size(size_t left, size_t right, size_t *result) {
    if (right > SIZE_MAX - left) return 0;
    *result = left + right;
    return 1;
}

static int checked_mul_size(size_t left, size_t right, size_t *result) {
    if (left != 0u && right > SIZE_MAX / left) return 0;
    *result = left * right;
    return 1;
}

static int ranges_overlap(
    const void *left,
    size_t left_bytes,
    const void *right,
    size_t right_bytes
) {
    if (left_bytes == 0u || right_bytes == 0u) return 0;

    const uintptr_t left_start = (uintptr_t)left;
    const uintptr_t right_start = (uintptr_t)right;
    if ((uintmax_t)left_bytes > (uintmax_t)(UINTPTR_MAX - left_start) ||
        (uintmax_t)right_bytes > (uintmax_t)(UINTPTR_MAX - right_start)) {
        return -1;
    }

    const uintptr_t left_end = left_start + (uintptr_t)left_bytes;
    const uintptr_t right_end = right_start + (uintptr_t)right_bytes;
    return left_start < right_end && right_start < left_end;
}

size_t reaper_seadlow_abstract_required_bytes(
    size_t grid_width,
    size_t grid_height
) {
    size_t cell_count = 0u;
    if (grid_width == 0u || grid_height == 0u ||
        !checked_mul_size(grid_width, grid_height, &cell_count)) {
        return 0u;
    }

    const size_t one_bit_bytes = cell_count / 8u +
        (cell_count % 8u != 0u ? 1u : 0u);
    const size_t two_bit_bytes = cell_count / 4u +
        (cell_count % 4u != 0u ? 1u : 0u);
    size_t one_bit_total = 0u;
    size_t two_bit_total = 0u;
    size_t total = 0u;

    if (!checked_mul_size(one_bit_bytes, 3u, &one_bit_total) ||
        !checked_mul_size(two_bit_bytes, 2u, &two_bit_total) ||
        !checked_add_size(one_bit_total, two_bit_total, &total)) {
        return 0u;
    }
    return total;
}

static void set_bit(uint8_t *plane, size_t index) {
    plane[index / 8u] = (uint8_t)(
        plane[index / 8u] | (uint8_t)(1u << (unsigned)(index % 8u))
    );
}

static void set_two_bits(uint8_t *plane, size_t index, uint8_t value) {
    const unsigned shift = (unsigned)((index % 4u) * 2u);
    const uint8_t mask = (uint8_t)(3u << shift);
    plane[index / 4u] = (uint8_t)(
        (plane[index / 4u] & (uint8_t)~mask) |
        (uint8_t)((value & 3u) << shift)
    );
}

/* Even partitioning without multiplying potentially large dimensions. */
static void partition_axis(
    size_t extent,
    size_t parts,
    size_t part,
    size_t *start,
    size_t *end
) {
    const size_t base = extent / parts;
    const size_t extra = extent % parts;
    const size_t before_extra = part < extra ? part : extra;
    *start = part * base + before_extra;
    *end = *start + base + (part < extra ? 1u : 0u);
}

static int is_ink(const uint8_t *luma, size_t stride, size_t x, size_t y,
    uint8_t threshold) {
    return luma[y * stride + x] <= threshold;
}

static uint8_t density_level(size_t ink_pixels, size_t cell_pixels) {
    if (ink_pixels == 0u) return 0u;
    if (ink_pixels <= cell_pixels / 4u) return 1u;
    if (ink_pixels <= cell_pixels / 2u) return 2u;
    return 3u;
}

static uint64_t ceil_half_u64(uint64_t value) {
    return value / UINT64_C(2) + value % UINT64_C(2);
}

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
) {
    if (report != NULL) memset(report, 0, sizeof *report);
    if (error != NULL) error->message[0] = '\0';

    if (luma == NULL || encoded == NULL) {
        return fail(error, "source raster and output buffer are mandatory");
    }
    if (width == 0u || height == 0u || grid_width == 0u || grid_height == 0u) {
        return fail(error, "source and grid dimensions must be non-zero");
    }
    if (stride < width) {
        return fail(error, "source stride is smaller than its width");
    }
    if (grid_width > width || grid_height > height) {
        return fail(error, "every abstract cell must cover at least one source pixel");
    }

    size_t last_row_offset = 0u;
    size_t source_bytes = 0u;
    if (!checked_mul_size(height - 1u, stride, &last_row_offset) ||
        !checked_add_size(last_row_offset, width, &source_bytes)) {
        return fail(error, "source raster extent overflows size_t");
    }

    const size_t required = reaper_seadlow_abstract_required_bytes(
        grid_width, grid_height
    );
    if (required == 0u) {
        return fail(error, "abstract grid size is zero or exceeds size_t limits");
    }
    if (encoded_capacity < required) {
        return fail(error, "output capacity is smaller than the encoded plane set");
    }

    const int overlap = ranges_overlap(luma, source_bytes, encoded, required);
    if (overlap < 0) return fail(error, "source or output address range overflows");
    if (overlap != 0) {
        return fail(error, "source raster and encoded output must not overlap");
    }

    size_t cell_count = 0u;
    if (!checked_mul_size(grid_width, grid_height, &cell_count)) {
        return fail(error, "abstract cell count overflows size_t");
    }

    const size_t one_bit_bytes = cell_count / 8u +
        (cell_count % 8u != 0u ? 1u : 0u);
    const size_t two_bit_bytes = cell_count / 4u +
        (cell_count % 4u != 0u ? 1u : 0u);

    size_t offsets[REAPER_SEADLOW_ABSTRACT_PLANE_COUNT] = {0u};
    size_t sizes[REAPER_SEADLOW_ABSTRACT_PLANE_COUNT] = {
        one_bit_bytes, one_bit_bytes, one_bit_bytes,
        two_bit_bytes, two_bit_bytes
    };
    size_t cursor = 0u;
    for (size_t plane = 0u; plane < REAPER_SEADLOW_ABSTRACT_PLANE_COUNT; ++plane) {
        offsets[plane] = cursor;
        if (!checked_add_size(cursor, sizes[plane], &cursor)) {
            return fail(error, "encoded plane offsets overflow size_t");
        }
    }
    if (cursor != required) {
        return fail(error, "internal encoded plane layout mismatch");
    }

    memset(encoded, 0, required);

    uint8_t *occupancy = encoded + offsets[REAPER_SEADLOW_ABSTRACT_OCCUPANCY];
    uint8_t *direction_valid =
        encoded + offsets[REAPER_SEADLOW_ABSTRACT_DIRECTION_VALID];
    uint8_t *interference =
        encoded + offsets[REAPER_SEADLOW_ABSTRACT_INTERFERENCE];
    uint8_t *density =
        encoded + offsets[REAPER_SEADLOW_ABSTRACT_DENSITY];
    uint8_t *direction =
        encoded + offsets[REAPER_SEADLOW_ABSTRACT_DIRECTION];

    ReaperSeadlowAbstractReport local = {0};
    local.source_width = width;
    local.source_height = height;
    local.grid_width = grid_width;
    local.grid_height = grid_height;
    local.cell_count = cell_count;
    local.encoded_bytes = required;
    local.luma_threshold = luma_threshold;
    for (size_t plane = 0u; plane < REAPER_SEADLOW_ABSTRACT_PLANE_COUNT; ++plane) {
        local.plane_offsets[plane] = offsets[plane];
        local.plane_sizes[plane] = sizes[plane];
        local.plane_bits_per_cell[plane] =
            (uint8_t)(plane >= REAPER_SEADLOW_ABSTRACT_DENSITY ? 2u : 1u);
    }

    for (size_t gy = 0u; gy < grid_height; ++gy) {
        size_t y0 = 0u, y1 = 0u;
        partition_axis(height, grid_height, gy, &y0, &y1);
        for (size_t gx = 0u; gx < grid_width; ++gx) {
            size_t x0 = 0u, x1 = 0u;
            partition_axis(width, grid_width, gx, &x0, &x1);

            size_t ink_count = 0u;
            uint64_t energy[REAPER_SEADLOW_ABSTRACT_DIRECTION_COUNT] = {
                UINT64_C(0), UINT64_C(0), UINT64_C(0), UINT64_C(0)
            };

            for (size_t y = y0; y < y1; ++y) {
                for (size_t x = x0; x < x1; ++x) {
                    if (is_ink(luma, stride, x, y, luma_threshold)) {
                        ++ink_count;
                    }
                }
            }

            for (size_t y = y0; y < y1; ++y) {
                for (size_t x = x0; x < x1; ++x) {
                    if (!is_ink(luma, stride, x, y, luma_threshold)) continue;
                    if (x + 1u < x1 &&
                        is_ink(luma, stride, x + 1u, y, luma_threshold)) {
                        ++energy[REAPER_SEADLOW_ABSTRACT_HORIZONTAL];
                    }
                    if (y + 1u < y1 &&
                        is_ink(luma, stride, x, y + 1u, luma_threshold)) {
                        ++energy[REAPER_SEADLOW_ABSTRACT_VERTICAL];
                    }
                    if (x + 1u < x1 && y + 1u < y1 &&
                        is_ink(luma, stride, x + 1u, y + 1u, luma_threshold)) {
                        ++energy[REAPER_SEADLOW_ABSTRACT_DIAGONAL_DOWN];
                    }
                }
            }
            for (size_t y = y0; y + 1u < y1; ++y) {
                for (size_t x = x0; x + 1u < x1; ++x) {
                    if (is_ink(luma, stride, x + 1u, y, luma_threshold) &&
                        is_ink(luma, stride, x, y + 1u, luma_threshold)) {
                        ++energy[REAPER_SEADLOW_ABSTRACT_DIAGONAL_UP];
                    }
                }
            }

            const size_t cell_index = gy * grid_width + gx;
            const size_t cell_width = x1 - x0;
            const size_t cell_height = y1 - y0;
            size_t cell_pixels = 0u;
            if (!checked_mul_size(cell_width, cell_height, &cell_pixels)) {
                return fail(error, "abstract cell area overflows size_t");
            }

            if (ink_count != 0u) {
                set_bit(occupancy, cell_index);
                ++local.occupied_cells;
            }
            if ((uintmax_t)ink_count > (uintmax_t)(UINT64_MAX - local.ink_pixels)) {
                return fail(error, "ink pixel counter overflows uint64");
            }
            local.ink_pixels += (uint64_t)ink_count;

            const uint8_t density_code = density_level(ink_count, cell_pixels);
            set_two_bits(density, cell_index, density_code);
            ++local.density_cells[density_code];

            for (size_t d = 0u; d < REAPER_SEADLOW_ABSTRACT_DIRECTION_COUNT; ++d) {
                if (energy[d] > UINT64_MAX - local.directional_energy[d]) {
                    return fail(error, "directional energy counter overflows uint64");
                }
                local.directional_energy[d] += energy[d];
            }

            size_t dominant = 0u;
            uint64_t dominant_energy = energy[0];
            uint64_t second_energy = 0u;
            for (size_t d = 1u; d < REAPER_SEADLOW_ABSTRACT_DIRECTION_COUNT; ++d) {
                if (energy[d] > dominant_energy) {
                    second_energy = dominant_energy;
                    dominant_energy = energy[d];
                    dominant = d;
                } else if (energy[d] > second_energy) {
                    second_energy = energy[d];
                }
            }

            if (dominant_energy != 0u) {
                set_bit(direction_valid, cell_index);
                set_two_bits(direction, cell_index, (uint8_t)dominant);
                ++local.direction_valid_cells;
                if (second_energy != 0u &&
                    second_energy >= ceil_half_u64(dominant_energy)) {
                    set_bit(interference, cell_index);
                    ++local.interference_cells;
                }
            }
        }
    }

    ReaperSeadlowError bit_error = {{0}};
    size_t counted = 0u;
    if (!reaper_seadlow_popcount(occupancy, cell_count, &counted, NULL, &bit_error)) {
        return fail(error, bit_error.message[0] != '\0'
            ? bit_error.message : "Seadlow popcount failed for occupancy plane");
    }
    if (counted != local.occupied_cells) {
        return fail(error, "occupancy popcount does not match the abstract report");
    }
    if (!reaper_seadlow_popcount(direction_valid, cell_count, &counted, NULL, &bit_error)) {
        return fail(error, bit_error.message[0] != '\0'
            ? bit_error.message : "Seadlow popcount failed for direction plane");
    }
    if (counted != local.direction_valid_cells) {
        return fail(error, "direction popcount does not match the abstract report");
    }
    if (!reaper_seadlow_popcount(interference, cell_count, &counted, NULL, &bit_error)) {
        return fail(error, bit_error.message[0] != '\0'
            ? bit_error.message : "Seadlow popcount failed for interference plane");
    }
    if (counted != local.interference_cells) {
        return fail(error, "interference popcount does not match the abstract report");
    }

    if (report != NULL) *report = local;
    if (error != NULL) error->message[0] = '\0';
    return 1;
}
