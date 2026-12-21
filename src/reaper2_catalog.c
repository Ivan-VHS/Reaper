#include "reaper/reaper2_catalog.h"

#include <stdint.h>

static ReaperSystemStatus selection_fail(
    ReaperSystemError *error,
    ReaperSystemStatus status,
    const char *message,
    uint8_t *selected_bitmap,
    size_t selected_capacity,
    uint8_t *visited_bitmap,
    size_t visited_capacity,
    size_t *install_count
) {
    if (selected_bitmap != NULL)
        for (size_t index = 0U; index < selected_capacity; ++index)
            selected_bitmap[index] = 0U;
    if (visited_bitmap != NULL)
        for (size_t index = 0U; index < visited_capacity; ++index)
            visited_bitmap[index] = 0U;
    if (install_count != NULL) *install_count = 0U;
    if (error != NULL) {
        size_t index = 0U;
        while (message[index] != '\0' && index + 1U < sizeof error->message) {
            error->message[index] = message[index];
            ++index;
        }
        error->message[index] = '\0';
        error->status = status;
    }
    return status;
}

ReaperSystemStatus reaper_system_package_selection_plan(
    size_t package_count,
    const uint8_t *dependency_matrix,
    size_t dependency_matrix_bytes,
    const size_t *requested_indices,
    size_t requested_count,
    uint8_t *selected_bitmap,
    size_t selected_capacity,
    uint8_t *visited_bitmap,
    size_t visited_capacity,
    size_t *install_order,
    size_t install_order_capacity,
    size_t *install_count,
    ReaperSystemError *error
) {
    if (install_count != NULL) *install_count = 0U;
    if (selected_bitmap != NULL)
        for (size_t index = 0U; index < selected_capacity; ++index)
            selected_bitmap[index] = 0U;
    if (visited_bitmap != NULL)
        for (size_t index = 0U; index < visited_capacity; ++index)
            visited_bitmap[index] = 0U;
    if (error != NULL) {
        error->status = REAPER_SYSTEM_OK;
        error->message[0] = '\0';
    }

    if (install_count == NULL)
        return selection_fail(error, REAPER_SYSTEM_INVALID_ARGUMENT,
            "install_count output is required", selected_bitmap, selected_capacity,
            visited_bitmap, visited_capacity, NULL);

    if (package_count == 0U) {
        if (requested_count != 0U || dependency_matrix_bytes != 0U)
            return selection_fail(error, REAPER_SYSTEM_INVALID_ARGUMENT,
                "an empty catalog cannot have selections or dependencies",
                selected_bitmap, selected_capacity, visited_bitmap, visited_capacity, install_count);
        return REAPER_SYSTEM_OK;
    }

    if (package_count > SIZE_MAX / package_count)
        return selection_fail(error, REAPER_SYSTEM_OVERFLOW,
            "package dependency matrix size overflows size_t",
            selected_bitmap, selected_capacity, visited_bitmap, visited_capacity, install_count);

    const size_t required_matrix_bytes = package_count * package_count;
    if (dependency_matrix == NULL || dependency_matrix_bytes != required_matrix_bytes ||
        requested_count > package_count || (requested_count > 0U && requested_indices == NULL) ||
        selected_bitmap == NULL || visited_bitmap == NULL || install_order == NULL ||
        selected_capacity < package_count || visited_capacity < package_count ||
        install_order_capacity < package_count)
        return selection_fail(error, REAPER_SYSTEM_INVALID_ARGUMENT,
            "catalog matrix, selections and full-capacity outputs are required",
            selected_bitmap, selected_capacity, visited_bitmap, visited_capacity, install_count);

    for (size_t index = 0U; index < required_matrix_bytes; ++index) {
        if (dependency_matrix[index] > 1U)
            return selection_fail(error, REAPER_SYSTEM_INVALID_FORMAT,
                "dependency matrix entries must be boolean bytes",
                selected_bitmap, selected_capacity, visited_bitmap, visited_capacity, install_count);
    }

    for (size_t index = 0U; index < requested_count; ++index) {
        const size_t requested = requested_indices[index];
        if (requested >= package_count)
            return selection_fail(error, REAPER_SYSTEM_OUT_OF_RANGE,
                "selected package index is outside the catalog",
                selected_bitmap, selected_capacity, visited_bitmap, visited_capacity, install_count);
        if (selected_bitmap[requested] != 0U)
            return selection_fail(error, REAPER_SYSTEM_INVALID_FORMAT,
                "selected package indices must be unique",
                selected_bitmap, selected_capacity, visited_bitmap, visited_capacity, install_count);
        selected_bitmap[requested] = 1U;
    }

    /* Fixed-point closure handles arbitrarily deep dependency chains without a
     * hidden package-count ceiling or a runtime-sized stack allocation. */
    for (;;) {
        int changed = 0;
        for (size_t package = 0U; package < package_count; ++package) {
            if (selected_bitmap[package] == 0U) continue;
            for (size_t dependency = 0U; dependency < package_count; ++dependency) {
                if (dependency_matrix[package * package_count + dependency] != 0U &&
                    selected_bitmap[dependency] == 0U) {
                    selected_bitmap[dependency] = 1U;
                    changed = 1;
                }
            }
        }
        if (!changed) break;
    }

    size_t selected_count = 0U;
    for (size_t package = 0U; package < package_count; ++package)
        if (selected_bitmap[package] != 0U) ++selected_count;

    /* Lowest catalog index wins when several packages are ready, making the
     * plan deterministic across machines and repeated invocations. */
    for (size_t output_index = 0U; output_index < selected_count; ++output_index) {
        size_t ready = package_count;
        for (size_t package = 0U; package < package_count; ++package) {
            if (selected_bitmap[package] == 0U || visited_bitmap[package] != 0U)
                continue;
            int dependencies_ready = 1;
            for (size_t dependency = 0U; dependency < package_count; ++dependency) {
                if (dependency_matrix[package * package_count + dependency] != 0U &&
                    visited_bitmap[dependency] == 0U) {
                    dependencies_ready = 0;
                    break;
                }
            }
            if (dependencies_ready) {
                ready = package;
                break;
            }
        }
        if (ready == package_count)
            return selection_fail(error, REAPER_SYSTEM_DEPENDENCY_CYCLE,
                "selected package dependencies contain a cycle",
                selected_bitmap, selected_capacity, visited_bitmap, visited_capacity, install_count);
        visited_bitmap[ready] = 1U;
        install_order[output_index] = ready;
    }

    *install_count = selected_count;
    return REAPER_SYSTEM_OK;
}
