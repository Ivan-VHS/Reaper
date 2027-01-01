#ifndef VHS_VHS_AGENT_ASSISTANT_GUARD_H
#define VHS_VHS_AGENT_ASSISTANT_GUARD_H

#include <stddef.h>

#define ASSISTANT_GUARD_MAX_INPUT 65536u

/*
 * Redact common credential forms in a bounded event payload.
 * Returns 0 on success, -1 for invalid arguments, -2 for oversized input,
 * and -3 when the output buffer is too small.
 */
int assistant_guard_sanitize(const char *input,
                             size_t input_size,
                             char *output,
                             size_t output_capacity,
                             size_t *output_size);

#endif