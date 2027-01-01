#include "reaper/studio_input.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>

void reaper_studio_input_gate_reset(ReaperStudioInputGate *gate) {
    if (gate == NULL) return;
    gate->direction = REAPER_STUDIO_INPUT_NONE;
    gate->last_emit_ms = 0u;
    gate->repeat_count = 0u;
    gate->has_emitted = 0;
}

static int valid_gate(const ReaperStudioInputGate *gate) {
    return gate != NULL &&
        gate->direction >= REAPER_STUDIO_INPUT_NONE &&
        gate->direction <= REAPER_STUDIO_INPUT_RIGHT &&
        (gate->has_emitted == 0 || gate->has_emitted == 1);
}

int reaper_studio_input_gate_update(
    ReaperStudioInputGate *gate,
    float axis_x,
    float axis_y,
    uint64_t now_ms,
    float press_threshold,
    float release_threshold,
    uint32_t repeat_delay_ms,
    uint32_t repeat_interval_ms
) {
    float horizontal;
    float vertical;
    float magnitude;
    float threshold;
    uint64_t elapsed;
    uint32_t required_delay;
    int direction;

    if (!valid_gate(gate) ||
        !isfinite(axis_x) || !isfinite(axis_y) ||
        axis_x < -1.0f || axis_x > 1.0f ||
        axis_y < -1.0f || axis_y > 1.0f ||
        !isfinite(press_threshold) || !isfinite(release_threshold) ||
        release_threshold < 0.0f ||
        press_threshold <= release_threshold || press_threshold > 1.0f ||
        repeat_delay_ms == 0u || repeat_delay_ms > 10000u ||
        repeat_interval_ms == 0u || repeat_interval_ms > 10000u) {
        return -1;
    }

    horizontal = fabsf(axis_x);
    vertical = fabsf(axis_y);
    magnitude = horizontal > vertical ? horizontal : vertical;
    threshold = gate->direction == REAPER_STUDIO_INPUT_NONE
        ? press_threshold
        : release_threshold;

    if (magnitude < threshold) {
        reaper_studio_input_gate_reset(gate);
        return REAPER_STUDIO_INPUT_NONE;
    }

    if (horizontal > vertical) {
        direction = axis_x > 0.0f
            ? REAPER_STUDIO_INPUT_RIGHT
            : REAPER_STUDIO_INPUT_LEFT;
    } else {
        direction = axis_y > 0.0f
            ? REAPER_STUDIO_INPUT_DOWN
            : REAPER_STUDIO_INPUT_UP;
    }

    if (direction != gate->direction || gate->has_emitted == 0) {
        gate->direction = direction;
        gate->last_emit_ms = now_ms;
        gate->repeat_count = 0u;
        gate->has_emitted = 1;
        return direction;
    }

    if (now_ms < gate->last_emit_ms) {
        gate->last_emit_ms = now_ms;
        return REAPER_STUDIO_INPUT_NONE;
    }

    elapsed = now_ms - gate->last_emit_ms;
    required_delay = gate->repeat_count == 0u
        ? repeat_delay_ms
        : repeat_interval_ms;
    if (elapsed < (uint64_t)required_delay) {
        return REAPER_STUDIO_INPUT_NONE;
    }

    gate->last_emit_ms = now_ms;
    if (gate->repeat_count < UINT32_MAX) ++gate->repeat_count;
    return direction;
}
