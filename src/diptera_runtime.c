#include "reaper/diptera_runtime.h"

#include <math.h>
#include <string.h>

ReaperDipteraStatus reaper_diptera_facet_plan(
    size_t item_count,
    size_t facet_count,
    ReaperDipteraRange *ranges,
    size_t range_capacity
) {
    if (facet_count == 0U || ranges == NULL) {
        return REAPER_DIPTERA_INVALID_ARGUMENT;
    }
    if (range_capacity < facet_count) {
        return REAPER_DIPTERA_CAPACITY;
    }

    const size_t base = item_count / facet_count;
    const size_t extra = item_count % facet_count;
    size_t offset = 0U;
    for (size_t index = 0U; index < facet_count; ++index) {
        const size_t width = base + (index < extra ? 1U : 0U);
        ranges[index].offset = offset;
        ranges[index].count = width;
        offset += width;
    }
    return REAPER_DIPTERA_OK;
}

ReaperDipteraStatus reaper_diptera_pool_plan(
    size_t item_count,
    size_t worker_count,
    ReaperDipteraWorker *workers,
    size_t worker_capacity
) {
    if (worker_count == 0U || workers == NULL) {
        return REAPER_DIPTERA_INVALID_ARGUMENT;
    }
    if (worker_capacity < worker_count) {
        return REAPER_DIPTERA_CAPACITY;
    }

    const size_t base = item_count / worker_count;
    const size_t extra = item_count % worker_count;
    size_t offset = 0U;
    for (size_t index = 0U; index < worker_count; ++index) {
        const size_t width = base + (index < extra ? 1U : 0U);
        workers[index].worker_index = index;
        workers[index].offset = offset;
        workers[index].count = width;
        offset += width;
    }
    return REAPER_DIPTERA_OK;
}

ReaperDipteraStatus reaper_diptera_retry_delay(
    uint32_t attempt,
    uint32_t base_delay_ms,
    uint32_t maximum_delay_ms,
    uint32_t *delay_ms
) {
    if (delay_ms == NULL || base_delay_ms == 0U ||
        maximum_delay_ms < base_delay_ms) {
        return REAPER_DIPTERA_INVALID_ARGUMENT;
    }

    uint32_t delay = base_delay_ms;
    for (uint32_t step = 0U; step < attempt && delay < maximum_delay_ms; ++step) {
        if (delay > maximum_delay_ms / 2U) {
            delay = maximum_delay_ms;
        } else {
            delay *= 2U;
        }
    }
    *delay_ms = delay;
    return REAPER_DIPTERA_OK;
}

ReaperDipteraStatus reaper_diptera_scope_drift(
    double goal,
    double observed,
    double tolerance,
    double *drift,
    int *stable
) {
    if (drift == NULL || stable == NULL ||
        !isfinite(goal) || !isfinite(observed) ||
        !isfinite(tolerance) || tolerance < 0.0) {
        return REAPER_DIPTERA_INVALID_ARGUMENT;
    }

    const double difference = goal - observed;
    if (!isfinite(difference)) {
        return REAPER_DIPTERA_OVERFLOW;
    }
    const double magnitude = fabs(difference);
    *drift = magnitude;
    *stable = magnitude <= tolerance ? 1 : 0;
    return REAPER_DIPTERA_OK;
}

ReaperDipteraStatus reaper_diptera_saccade_transition(
    const char *current,
    const char *candidate,
    int *changed
) {
    if (current == NULL || candidate == NULL || changed == NULL ||
        current[0] == '\0' || candidate[0] == '\0') {
        return REAPER_DIPTERA_INVALID_ARGUMENT;
    }
    *changed = strcmp(current, candidate) == 0 ? 0 : 1;
    return REAPER_DIPTERA_OK;
}

static int is_disallowed_control(unsigned char value) {
    return (value < 0x20U && value != (unsigned char)'\n' &&
            value != (unsigned char)'\t') || value == 0x7FU;
}

static ReaperDipteraStatus copy_clean_line(
    const unsigned char *source,
    size_t start,
    size_t end,
    char *destination,
    size_t *written
) {
    while (end > start) {
        const unsigned char value = source[end - 1U];
        if (value == (unsigned char)' ' ||
            value == (unsigned char)'\t' ||
            is_disallowed_control(value)) {
            --end;
            continue;
        }
        break;
    }

    for (size_t index = start; index < end; ++index) {
        const unsigned char value = source[index];
        if (is_disallowed_control(value)) {
            continue;
        }
        if (*written == SIZE_MAX) {
            return REAPER_DIPTERA_OVERFLOW;
        }
        if (destination != NULL) {
            destination[*written] = (char)value;
        }
        ++(*written);
    }
    return REAPER_DIPTERA_OK;
}

static ReaperDipteraStatus sanitize_pass(
    const unsigned char *source,
    size_t source_bytes,
    char *destination,
    size_t *written
) {
    size_t position = 0U;
    size_t line_start = 0U;
    *written = 0U;

    while (position < source_bytes) {
        const unsigned char value = source[position];
        if (value != (unsigned char)'\r' && value != (unsigned char)'\n') {
            ++position;
            continue;
        }

        ReaperDipteraStatus status = copy_clean_line(
            source, line_start, position, destination, written);
        if (status != REAPER_DIPTERA_OK) {
            return status;
        }
        if (*written == SIZE_MAX) {
            return REAPER_DIPTERA_OVERFLOW;
        }
        if (destination != NULL) {
            destination[*written] = '\n';
        }
        ++(*written);

        if (value == (unsigned char)'\r' &&
            position + 1U < source_bytes &&
            source[position + 1U] == (unsigned char)'\n') {
            position += 2U;
        } else {
            ++position;
        }
        line_start = position;
    }

    return copy_clean_line(
        source, line_start, source_bytes, destination, written);
}

ReaperDipteraStatus reaper_diptera_tarsate(
    const char *source,
    size_t source_bytes,
    char *destination,
    size_t destination_capacity,
    size_t *output_bytes
) {
    if (source == NULL || destination == NULL || output_bytes == NULL ||
        destination_capacity == 0U) {
        return REAPER_DIPTERA_INVALID_ARGUMENT;
    }
    *output_bytes = 0U;

    size_t required = 0U;
    ReaperDipteraStatus status = sanitize_pass(
        (const unsigned char *)source, source_bytes, NULL, &required);
    if (status != REAPER_DIPTERA_OK) {
        return status;
    }
    if (required >= destination_capacity) {
        return REAPER_DIPTERA_CAPACITY;
    }

    size_t written = 0U;
    status = sanitize_pass(
        (const unsigned char *)source, source_bytes, destination, &written);
    if (status != REAPER_DIPTERA_OK) {
        return status;
    }
    destination[written] = '\0';
    *output_bytes = written;
    return REAPER_DIPTERA_OK;
}
