#include "hyr/hyr_physics.h"

#include <limits.h>
#include <stdint.h>
#include <string.h>

#define TICK_UNITS UINT64_C(1000000000)

static int64_t abs_i64(int64_t value) {
    return value < 0 ? -value : value;
}

static int32_t clamp_i64_i32(int64_t value) {
    if (value > INT32_MAX) return INT32_MAX;
    if (value < INT32_MIN) return INT32_MIN;
    return (int32_t)value;
}

static int32_t q16_mul(int32_t left, int32_t right) {
    return clamp_i64_i32(((int64_t)left * right) / HYR_Q16_ONE);
}

static int valid_rigidbody(const HyrRigidBody *body) {
    if (body == NULL || body->restitution < 0 ||
        body->restitution > HYR_Q16_ONE ||
        body->friction < 0 || body->friction > HYR_Q16_ONE) {
        return 0;
    }
    if (body->type == HYR_RIGID_BODY_STATIC ||
        body->type == HYR_RIGID_BODY_KINEMATIC) {
        return body->inverse_mass == 0;
    }
    if (body->type == HYR_RIGID_BODY_DYNAMIC) {
        return body->inverse_mass > 0 &&
            body->inverse_mass <= INT32_C(64) * HYR_Q16_ONE;
    }
    return 0;
}

static int apply_axis_impulse(
    HyrEntity *a,
    HyrEntity *b,
    const HyrRigidBody *ra,
    const HyrRigidBody *rb,
    int normal_x,
    int normal_y,
    int32_t restitution,
    int32_t friction) {
    int32_t relative_normal;
    int32_t relative_tangent;
    int64_t inverse_mass_sum = (int64_t)ra->inverse_mass + rb->inverse_mass;
    int32_t normal_impulse;
    int32_t tangent_impulse;
    int32_t maximum_friction;

    if (inverse_mass_sum <= 0) return 0;
    relative_normal = normal_x != 0
        ? clamp_i64_i32(((int64_t)(ra->type == HYR_RIGID_BODY_STATIC ? 0 : b->velocity.x_per_sec) -
                         (ra->type == HYR_RIGID_BODY_STATIC ? 0 : a->velocity.x_per_sec)) * normal_x)
        : clamp_i64_i32(((int64_t)(rb->type == HYR_RIGID_BODY_STATIC ? 0 : b->velocity.y_per_sec) -
                         (rb->type == HYR_RIGID_BODY_STATIC ? 0 : a->velocity.y_per_sec)) * normal_y);
    if (relative_normal >= 0) return 0;

    normal_impulse = clamp_i64_i32(
        -((int64_t)relative_normal * (HYR_Q16_ONE + restitution)) /
        inverse_mass_sum);
    if (normal_impulse <= 0) return 0;

    if (normal_x != 0) {
        a->velocity.x_per_sec = clamp_i64_i32((int64_t)a->velocity.x_per_sec -
            (int64_t)normal_x * q16_mul(normal_impulse, ra->inverse_mass));
        b->velocity.x_per_sec = clamp_i64_i32((int64_t)b->velocity.x_per_sec +
            (int64_t)normal_x * q16_mul(normal_impulse, rb->inverse_mass));
        relative_tangent = clamp_i64_i32(
            (int64_t)(rb->type == HYR_RIGID_BODY_STATIC ? 0 : b->velocity.y_per_sec) -
            (ra->type == HYR_RIGID_BODY_STATIC ? 0 : a->velocity.y_per_sec));
    } else {
        a->velocity.y_per_sec = clamp_i64_i32((int64_t)a->velocity.y_per_sec -
            (int64_t)normal_y * q16_mul(normal_impulse, ra->inverse_mass));
        b->velocity.y_per_sec = clamp_i64_i32((int64_t)b->velocity.y_per_sec +
            (int64_t)normal_y * q16_mul(normal_impulse, rb->inverse_mass));
        relative_tangent = clamp_i64_i32(
            (int64_t)(rb->type == HYR_RIGID_BODY_STATIC ? 0 : b->velocity.x_per_sec) -
            (ra->type == HYR_RIGID_BODY_STATIC ? 0 : a->velocity.x_per_sec));
    }

    tangent_impulse = clamp_i64_i32(
        -((int64_t)relative_tangent * HYR_Q16_ONE) / inverse_mass_sum);
    maximum_friction = q16_mul(friction, normal_impulse);
    if (tangent_impulse > maximum_friction) tangent_impulse = maximum_friction;
    if (tangent_impulse < -maximum_friction) tangent_impulse = -maximum_friction;

    if (normal_x != 0) {
        a->velocity.y_per_sec = clamp_i64_i32((int64_t)a->velocity.y_per_sec -
            q16_mul(tangent_impulse, ra->inverse_mass));
        b->velocity.y_per_sec = clamp_i64_i32((int64_t)b->velocity.y_per_sec +
            q16_mul(tangent_impulse, rb->inverse_mass));
    } else {
        a->velocity.x_per_sec = clamp_i64_i32((int64_t)a->velocity.x_per_sec -
            q16_mul(tangent_impulse, ra->inverse_mass));
        b->velocity.x_per_sec = clamp_i64_i32((int64_t)b->velocity.x_per_sec +
            q16_mul(tangent_impulse, rb->inverse_mass));
    }
    return 1;
}

HyrStatus hyr_rigidbody_set(HyrWorld *world, HyrHandle handle, HyrRigidBody body) {
    HyrEntity *entity;
    if (world == NULL || handle.world_id != world->world_id ||
        handle.index >= HYR_MAX_ENTITIES || handle.generation == 0u) return HYR_STALE;
    entity = &world->entities[handle.index];
    if (entity->active != 1u || entity->generation != handle.generation) return HYR_STALE;
    if (!valid_rigidbody(&body) ||
        (entity->flags & UINT32_C(4)) == 0u) return HYR_INVALID;
    world->rigid_bodies[handle.index] = body;
    return HYR_OK;
}

HyrStatus hyr_physics_solve(
    HyrWorld *world,
    uint32_t iterations,
    int32_t penetration_slop_q16,
    int32_t correction_percent_q16,
    HyrPhysicsReport *out_report) {
    HyrPhysicsReport report = {0u, 0u, 0};
    HyrPair pairs[HYR_MAX_PAIRS];
    size_t required = 0u;
    uint32_t iteration;

    if (world == NULL || out_report == NULL || world->world_id == 0u ||
        iterations == 0u || iterations > 8u ||
        penetration_slop_q16 < 0 ||
        correction_percent_q16 < 0 ||
        correction_percent_q16 > HYR_Q16_ONE) return HYR_INVALID;

    for (iteration = 0u; iteration < iterations; ++iteration) {
        size_t pair_index;
        HyrStatus status = hyr_collide_aabb(world, pairs, HYR_MAX_PAIRS, &required);
        if (status != HYR_OK) return status;
        if (iteration == 0u) {
            report.candidate_pairs = (uint32_t)required;
        }

        for (pair_index = 0u; pair_index < required; ++pair_index) {
            uint32_t ai = pairs[pair_index].a;
            uint32_t bi = pairs[pair_index].b;
            HyrEntity *a = &world->entities[ai];
            HyrEntity *b = &world->entities[bi];
            HyrRigidBody *ra = &world->rigid_bodies[ai];
            HyrRigidBody *rb = &world->rigid_bodies[bi];
            int64_t dx;
            int64_t dy;
            int64_t overlap_x;
            int64_t overlap_y;
            int normal_x = 0;
            int normal_y = 0;
            int64_t penetration;
            int32_t friction;
            int32_t restitution;
            int64_t inverse_mass_sum;
            int32_t correction;

            if (!valid_rigidbody(ra) || !valid_rigidbody(rb)) continue;
            inverse_mass_sum = (int64_t)ra->inverse_mass + rb->inverse_mass;
            if (inverse_mass_sum == 0) continue;

            dx = (int64_t)b->transform.x - a->transform.x;
            dy = (int64_t)b->transform.y - a->transform.y;
            overlap_x = (int64_t)a->body.half_w + b->body.half_w - abs_i64(dx);
            overlap_y = (int64_t)a->body.half_h + b->body.half_h - abs_i64(dy);
            if (overlap_x <= 0 || overlap_y <= 0) continue;

            if (overlap_x <= overlap_y) {
                penetration = overlap_x;
                normal_x = dx >= 0 ? 1 : -1;
            } else {
                penetration = overlap_y;
                normal_y = dy >= 0 ? 1 : -1;
            }
            if (penetration > report.maximum_penetration_q16) {
                report.maximum_penetration_q16 = clamp_i64_i32(penetration);
            }

            correction = clamp_i64_i32(
                ((penetration > penetration_slop_q16
                    ? penetration - penetration_slop_q16 : 0) *
                    correction_percent_q16) / inverse_mass_sum);
            if (correction > 0) {
                int32_t move_a = q16_mul(correction, ra->inverse_mass);
                int32_t move_b = q16_mul(correction, rb->inverse_mass);
                if (normal_x != 0) {
                    a->transform.x = clamp_i64_i32((int64_t)a->transform.x -
                        (int64_t)normal_x * move_a);
                    b->transform.x = clamp_i64_i32((int64_t)b->transform.x +
                        (int64_t)normal_x * move_b);
                } else {
                    a->transform.y = clamp_i64_i32((int64_t)a->transform.y -
                        (int64_t)normal_y * move_a);
                    b->transform.y = clamp_i64_i32((int64_t)b->transform.y +
                        (int64_t)normal_y * move_b);
                }
            }

            restitution = ra->restitution < rb->restitution
                ? ra->restitution : rb->restitution;
            friction = ra->friction < rb->friction
                ? ra->friction : rb->friction;
            if (apply_axis_impulse(a, b, ra, rb, normal_x, normal_y,
                                   restitution, friction) != 0) {
                ++report.resolved_contacts;
            }
        }
    }

    *out_report = report;
    return HYR_OK;
}

HyrStatus hyr_physics_advance(
    HyrWorld *world,
    uint64_t elapsed_ns,
    uint32_t max_steps,
    uint32_t solver_iterations,
    int32_t penetration_slop_q16,
    int32_t correction_percent_q16,
    HyrReport *out_report,
    HyrPhysicsReport *out_physics_report) {
    HyrWorld staged;
    HyrReport step_report = {0u, 0u, 0u};
    HyrPhysicsReport combined = {0u, 0u, 0};
    uint32_t steps = 0u;
    uint64_t pending_ns = elapsed_ns;
    int first = 1;

    if (world == NULL || out_report == NULL || out_physics_report == NULL ||
        max_steps == 0u || max_steps > 64u || solver_iterations == 0u ||
        solver_iterations > 8u || penetration_slop_q16 < 0 ||
        correction_percent_q16 < 0 || correction_percent_q16 > HYR_Q16_ONE) {
        return HYR_INVALID;
    }
    staged = *world;

    do {
        HyrPhysicsReport tick_report = {0u, 0u, 0};
        HyrStatus status = hyr_advance(
            &staged, first != 0 ? pending_ns : 0u, 1u, &step_report);
        if (status != HYR_OK) return status;
        first = 0;
        pending_ns = 0u;
        if (step_report.steps == 0u) break;

        status = hyr_physics_solve(
            &staged, solver_iterations, penetration_slop_q16,
            correction_percent_q16, &tick_report);
        if (status != HYR_OK) return status;
        ++steps;
        if (UINT32_MAX - combined.candidate_pairs < tick_report.candidate_pairs) {
            combined.candidate_pairs = UINT32_MAX;
        } else {
            combined.candidate_pairs += tick_report.candidate_pairs;
        }
        if (UINT32_MAX - combined.resolved_contacts < tick_report.resolved_contacts) {
            combined.resolved_contacts = UINT32_MAX;
        } else {
            combined.resolved_contacts += tick_report.resolved_contacts;
        }
        if (tick_report.maximum_penetration_q16 > combined.maximum_penetration_q16) {
            combined.maximum_penetration_q16 = tick_report.maximum_penetration_q16;
        }
    } while (steps < max_steps && step_report.backlog > 0u);

    *world = staged;
    *out_report = (HyrReport){steps, staged.tick, staged.accumulator / TICK_UNITS};
    *out_physics_report = combined;
    return HYR_OK;
}
