#ifndef REAPER_STUDIO_INPUT_H
#define REAPER_STUDIO_INPUT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum ReaperStudioInputDirection {
    REAPER_STUDIO_INPUT_NONE = 0,
    REAPER_STUDIO_INPUT_UP = 1,
    REAPER_STUDIO_INPUT_DOWN = 2,
    REAPER_STUDIO_INPUT_LEFT = 3,
    REAPER_STUDIO_INPUT_RIGHT = 4
} ReaperStudioInputDirection;

typedef struct ReaperStudioInputGate {
    int direction;
    uint64_t last_emit_ms;
    uint32_t repeat_count;
    int has_emitted;
} ReaperStudioInputGate;

void reaper_studio_input_gate_reset(ReaperStudioInputGate *gate);

/* Return a direction or -1 for invalid arguments. */
int reaper_studio_input_gate_update(
    ReaperStudioInputGate *gate,
    float axis_x,
    float axis_y,
    uint64_t now_ms,
    float press_threshold,
    float release_threshold,
    uint32_t repeat_delay_ms,
    uint32_t repeat_interval_ms
);

#ifdef __cplusplus
}
#endif

#endif
