#ifndef HYR_PHYSICS_H
#define HYR_PHYSICS_H

#include "hyr/hyr.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct HyrPhysicsReport {
    uint32_t candidate_pairs;
    uint32_t resolved_contacts;
    int32_t maximum_penetration_q16;
} HyrPhysicsReport;

/* Call after hyr_advance on each fixed simulation tick. The solver only
 * resolves contacts; integration remains owned by HYR's fixed-step advance.
 * Iterations are bounded to 8. Percent and slop are Q16.16. */
HyrStatus hyr_physics_solve(
    HyrWorld *world,
    uint32_t iterations,
    int32_t penetration_slop_q16,
    int32_t correction_percent_q16,
    HyrPhysicsReport *out_report);

/* Integrated fixed-step helper. Runs the collision solver after each tick,
 * even when one host frame contains multiple catch-up ticks. The world is
 * committed only after all requested physics steps succeed. */
HyrStatus hyr_physics_advance(
    HyrWorld *world,
    uint64_t elapsed_ns,
    uint32_t max_steps,
    uint32_t solver_iterations,
    int32_t penetration_slop_q16,
    int32_t correction_percent_q16,
    HyrReport *out_report,
    HyrPhysicsReport *out_physics_report);

#ifdef __cplusplus
}
#endif
#endif
