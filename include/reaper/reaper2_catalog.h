#ifndef REAPER_REAPER2_CATALOG_H
#define REAPER_REAPER2_CATALOG_H

#include "reaper/system_runtime.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Resolve a selected package set to a stable dependency-first install order.
 *
 * dependency_matrix is a row-major package_count x package_count byte matrix:
 * matrix[package * package_count + dependency] is 1 when package requires
 * dependency and 0 otherwise. Requested indices refer to the same catalog.
 *
 * All output/scratch arrays are caller-owned. On failure, selected_bitmap,
 * visited_bitmap and install_count are cleared when their storage is valid.
 * The function does not perform file, process, network or privilege operations.
 */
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
);

#ifdef __cplusplus
}
#endif

#endif
