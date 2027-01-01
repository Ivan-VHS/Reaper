#include "reaper/studio_input.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>

int main(void) {
    ReaperStudioInputGate gate = {0, 0u, 0u, 0};
    int event;

    reaper_studio_input_gate_reset(&gate);
    event = reaper_studio_input_gate_update(&gate, 0.20f, 0.0f, 0u, 0.55f, 0.32f, 360u, 140u);
    assert(event == REAPER_STUDIO_INPUT_NONE);

    event = reaper_studio_input_gate_update(&gate, 0.80f, 0.0f, 100u, 0.55f, 0.32f, 360u, 140u);
    assert(event == REAPER_STUDIO_INPUT_RIGHT);
    event = reaper_studio_input_gate_update(&gate, 0.80f, 0.0f, 459u, 0.55f, 0.32f, 360u, 140u);
    assert(event == REAPER_STUDIO_INPUT_NONE);
    event = reaper_studio_input_gate_update(&gate, 0.80f, 0.0f, 460u, 0.55f, 0.32f, 360u, 140u);
    assert(event == REAPER_STUDIO_INPUT_RIGHT);
    event = reaper_studio_input_gate_update(&gate, 0.80f, 0.0f, 599u, 0.55f, 0.32f, 360u, 140u);
    assert(event == REAPER_STUDIO_INPUT_NONE);
    event = reaper_studio_input_gate_update(&gate, 0.80f, 0.0f, 600u, 0.55f, 0.32f, 360u, 140u);
    assert(event == REAPER_STUDIO_INPUT_RIGHT);

    /* A lower release threshold filters stick jitter. */
    event = reaper_studio_input_gate_update(&gate, 0.40f, 0.0f, 610u, 0.55f, 0.32f, 360u, 140u);
    assert(event == REAPER_STUDIO_INPUT_NONE);
    event = reaper_studio_input_gate_update(&gate, 0.20f, 0.0f, 620u, 0.55f, 0.32f, 360u, 140u);
    assert(event == REAPER_STUDIO_INPUT_NONE);

    event = reaper_studio_input_gate_update(&gate, 0.0f, -0.90f, 700u, 0.55f, 0.32f, 360u, 140u);
    assert(event == REAPER_STUDIO_INPUT_UP);
    event = reaper_studio_input_gate_update(&gate, 0.0f, 0.0f, 710u, 0.55f, 0.32f, 360u, 140u);
    assert(event == REAPER_STUDIO_INPUT_NONE);

    assert(reaper_studio_input_gate_update(&gate, NAN, 0.0f, 0u, 0.55f, 0.32f, 360u, 140u) == -1);
    assert(reaper_studio_input_gate_update(&gate, 0.0f, 0.0f, 0u, 0.30f, 0.32f, 360u, 140u) == -1);
    assert(reaper_studio_input_gate_update(&gate, 0.0f, 0.0f, 0u, 0.55f, 0.32f, 0u, 140u) == -1);
    assert(reaper_studio_input_gate_update(NULL, 0.0f, 0.0f, 0u, 0.55f, 0.32f, 360u, 140u) == -1);

    puts("Reaper Studio input tests passed.");
    return 0;
}
