#include "reaper/hope_you_rise_combat.h"

#include <limits.h>
#include <string.h>

enum {
    HYR_SIMULATION_SUBSTEPS = 4,
    HYR_DEFAULT_STUN_TICKS = 6
};

typedef struct {
    uint16_t startup_ticks;
    uint16_t active_ticks;
    uint16_t recovery_ticks;
    uint16_t damage;
    uint16_t stamina_cost;
    int32_t range_q16;
    int32_t half_width_q16;
    int32_t knockback_q16;
    int32_t height_min_q16;
    int32_t height_max_q16;
} HyrAttackSpec;

typedef struct {
    uint8_t attacker_index;
    uint8_t target_index;
    uint16_t damage;
    HyrCombatEventType event_type;
    int32_t knockback_x;
    int32_t knockback_y;
} HyrPendingHit;

static const HyrCombatVec2 hyr_facing_vectors[8] = {
    { HYR_COMBAT_Q16_ONE, 0 },
    { INT32_C(46341), INT32_C(46341) },
    { 0, HYR_COMBAT_Q16_ONE },
    { -INT32_C(46341), INT32_C(46341) },
    { -HYR_COMBAT_Q16_ONE, 0 },
    { -INT32_C(46341), -INT32_C(46341) },
    { 0, -HYR_COMBAT_Q16_ONE },
    { INT32_C(46341), -INT32_C(46341) }
};

static const HyrAttackSpec hyr_light_attack = {
    3u, 3u, 8u, 120u, 70u,
    INT32_C(98304), INT32_C(18350), INT32_C(163840),
    INT32_C(19661), INT32_C(104858)
};

static const HyrAttackSpec hyr_heavy_attack = {
    8u, 4u, 16u, 260u, 180u,
    INT32_C(124518), INT32_C(49152), INT32_C(294912),
    INT32_C(58982), INT32_C(131072)
};

static const HyrAttackSpec hyr_special_attack = {
    6u, 5u, 22u, 340u, 300u,
    INT32_C(157286), INT32_C(52429), INT32_C(393216),
    0, INT32_C(163840)
};

static const HyrAttackSpec hyr_slide_attack = {
    1u, 4u, 5u, 70u, 170u,
    INT32_C(52429), INT32_C(26214), INT32_C(98304),
    0, INT32_C(42598)
};

static int hyr_q16_coordinate_valid(int32_t value) {
    return value >= -HYR_COMBAT_COORD_LIMIT_Q16 && value <= HYR_COMBAT_COORD_LIMIT_Q16;
}

static int hyr_vec_valid(HyrCombatVec2 value) {
    return hyr_q16_coordinate_valid(value.x) && hyr_q16_coordinate_valid(value.y);
}

static int hyr_facing_valid(HyrCombatFacing facing) {
    return (unsigned int)facing < 8u;
}

static int hyr_action_valid(HyrCombatAction action) {
    return (unsigned int)action <= (unsigned int)HYR_ACTION_BLOCK;
}

static int hyr_config_valid(const HyrCombatConfig *config) {
    if (config == NULL) return 0;
    if (config->tick_rate_hz < 30u || config->tick_rate_hz > 240u) return 0;
    if (config->max_fighters < 2u || config->max_fighters > HYR_COMBAT_MAX_FIGHTERS) return 0;
    if (!hyr_vec_valid(config->arena.minimum) || !hyr_vec_valid(config->arena.maximum)) return 0;
    if (config->arena.minimum.x >= config->arena.maximum.x ||
        config->arena.minimum.y >= config->arena.maximum.y) return 0;
    if ((int64_t)config->arena.maximum.x - config->arena.minimum.x < INT64_C(4) * HYR_COMBAT_Q16_ONE ||
        (int64_t)config->arena.maximum.y - config->arena.minimum.y < INT64_C(4) * HYR_COMBAT_Q16_ONE) return 0;
    return 1;
}

static uint64_t hyr_isqrt(uint64_t value) {
    uint64_t result = 0u;
    uint64_t bit = UINT64_C(1) << 62;
    while (bit > value) bit >>= 2;
    while (bit != 0u) {
        if (value >= result + bit) {
            value -= result + bit;
            result = (result >> 1) + bit;
        } else {
            result >>= 1;
        }
        bit >>= 2;
    }
    return result;
}

static uint64_t hyr_distance_squared(HyrCombatVec2 first, HyrCombatVec2 second) {
    const int64_t dx = (int64_t)second.x - first.x;
    const int64_t dy = (int64_t)second.y - first.y;
    return (uint64_t)(dx * dx) + (uint64_t)(dy * dy);
}

static int32_t hyr_clamp_i64_to_i32(int64_t value) {
    if (value > INT32_MAX) return INT32_MAX;
    if (value < INT32_MIN) return INT32_MIN;
    return (int32_t)value;
}

static int32_t hyr_mul_q16(int32_t first, int32_t second) {
    return hyr_clamp_i64_to_i32(((int64_t)first * second) / HYR_COMBAT_Q16_ONE);
}

static int32_t hyr_add_q16(int32_t first, int32_t second) {
    return hyr_clamp_i64_to_i32((int64_t)first + second);
}

static HyrCombatVec2 hyr_direction_vector(HyrCombatFacing facing) {
    return hyr_facing_vectors[(unsigned int)facing & 7u];
}

static HyrCombatFacing hyr_facing_toward(HyrCombatVec2 from, HyrCombatVec2 to) {
    const int64_t dx = (int64_t)to.x - from.x;
    const int64_t dy = (int64_t)to.y - from.y;
    int64_t best_dot = INT64_MIN;
    HyrCombatFacing best = HYR_FACING_E;
    unsigned int index;
    for (index = 0u; index < 8u; ++index) {
        const int64_t dot = dx * hyr_facing_vectors[index].x + dy * hyr_facing_vectors[index].y;
        if (dot > best_dot) {
            best_dot = dot;
            best = (HyrCombatFacing)index;
        }
    }
    return best;
}

static HyrCombatFighter *hyr_resolve_fighter(HyrCombatWorld *world, HyrCombatHandle handle) {
    HyrCombatFighter *fighter;
    if (world == NULL || handle.slot >= world->config.max_fighters) return NULL;
    fighter = &world->fighters[handle.slot];
    if (fighter->active == 0u || fighter->generation == 0u || fighter->generation != handle.generation) return NULL;
    return fighter;
}

static const HyrCombatFighter *hyr_resolve_fighter_const(const HyrCombatWorld *world, HyrCombatHandle handle) {
    const HyrCombatFighter *fighter;
    if (world == NULL || handle.slot >= world->config.max_fighters) return NULL;
    fighter = &world->fighters[handle.slot];
    if (fighter->active == 0u || fighter->generation == 0u || fighter->generation != handle.generation) return NULL;
    return fighter;
}

static int hyr_position_inside_arena(const HyrCombatWorld *world, HyrCombatVec2 position, int32_t radius) {
    return position.x >= world->config.arena.minimum.x + radius &&
           position.x <= world->config.arena.maximum.x - radius &&
           position.y >= world->config.arena.minimum.y + radius &&
           position.y <= world->config.arena.maximum.y - radius;
}

static int hyr_rect_valid_inside_arena(const HyrCombatWorld *world, const HyrCombatBounds *bounds) {
    if (bounds == NULL || !hyr_vec_valid(bounds->minimum) || !hyr_vec_valid(bounds->maximum)) return 0;
    if (bounds->minimum.x >= bounds->maximum.x || bounds->minimum.y >= bounds->maximum.y) return 0;
    return bounds->minimum.x > world->config.arena.minimum.x &&
           bounds->minimum.y > world->config.arena.minimum.y &&
           bounds->maximum.x < world->config.arena.maximum.x &&
           bounds->maximum.y < world->config.arena.maximum.y;
}

static int hyr_spawn_position_clear(const HyrCombatWorld *world, HyrCombatVec2 position, int32_t radius) {
    uint16_t index;
    for (index = 0u; index < world->obstacle_count; ++index) {
        const HyrCombatBounds *bounds = &world->obstacles[index].bounds;
        int32_t nearest_x = position.x;
        int32_t nearest_y = position.y;
        const int64_t dx = (int64_t)position.x - (nearest_x < bounds->minimum.x ? bounds->minimum.x : (nearest_x > bounds->maximum.x ? bounds->maximum.x : nearest_x));
        const int64_t dy = (int64_t)position.y - (nearest_y < bounds->minimum.y ? bounds->minimum.y : (nearest_y > bounds->maximum.y ? bounds->maximum.y : nearest_y));
        const uint64_t distance_squared = (uint64_t)(dx * dx) + (uint64_t)(dy * dy);
        if (distance_squared < (uint64_t)((int64_t)radius * radius)) return 0;
    }
    return 1;
}

static const HyrAttackSpec *hyr_attack_spec(HyrCombatAction action) {
    switch (action) {
        case HYR_ACTION_LIGHT_ATTACK: return &hyr_light_attack;
        case HYR_ACTION_HEAVY_ATTACK: return &hyr_heavy_attack;
        case HYR_ACTION_SPECIAL: return &hyr_special_attack;
        case HYR_ACTION_SLIDE: return &hyr_slide_attack;
        default: return NULL;
    }
}

static int hyr_action_is_attack(HyrCombatAction action) {
    return hyr_attack_spec(action) != NULL;
}

static uint16_t hyr_action_duration(HyrCombatAction action) {
    const HyrAttackSpec *spec = hyr_attack_spec(action);
    if (spec != NULL) return (uint16_t)(spec->startup_ticks + spec->active_ticks + spec->recovery_ticks);
    switch (action) {
        case HYR_ACTION_DODGE: return 7u;
        case HYR_ACTION_BACKSTEP: return 9u;
        case HYR_ACTION_JUMP: return 12u;
        case HYR_ACTION_BLOCK: return 8u;
        case HYR_ACTION_IDLE: return 0u;
        default: return 0u;
    }
}

static void hyr_emit_event(HyrCombatWorld *world, HyrCombatEvent event) {
    size_t tail;
    if (world->event_count >= HYR_COMBAT_EVENT_CAPACITY) {
        ++world->dropped_events;
        return;
    }
    tail = (world->event_head + world->event_count) % HYR_COMBAT_EVENT_CAPACITY;
    world->events[tail] = event;
    ++world->event_count;
}

static HyrCombatHandle hyr_fighter_handle(const HyrCombatFighter *fighter, uint16_t slot) {
    HyrCombatHandle handle;
    handle.slot = slot;
    handle.reserved = 0u;
    handle.generation = fighter->generation;
    return handle;
}

static void hyr_set_velocity(HyrCombatFighter *fighter, HyrCombatVec2 direction, int32_t speed_q16) {
    fighter->velocity.x = hyr_mul_q16(direction.x, speed_q16);
    fighter->velocity.y = hyr_mul_q16(direction.y, speed_q16);
}

static int hyr_attack_locked(const HyrCombatFighter *fighter) {
    const HyrAttackSpec *spec = hyr_attack_spec((HyrCombatAction)fighter->action);
    if (spec == NULL) return 0;
    return fighter->action_elapsed_ticks >= spec->startup_ticks;
}

static void hyr_record_action(HyrCombatFighter *fighter, HyrCombatAction action) {
    fighter->recent_actions[fighter->recent_action_cursor] = (uint8_t)action;
    fighter->recent_action_cursor = (uint8_t)((fighter->recent_action_cursor + 1u) % 8u);
    if (fighter->recent_action_count < 8u) ++fighter->recent_action_count;
}

static unsigned int hyr_recent_action_streak(const HyrCombatFighter *fighter, HyrCombatAction action) {
    unsigned int streak = 0u;
    while (streak < fighter->recent_action_count && streak < 8u) {
        const unsigned int index = (unsigned int)((fighter->recent_action_cursor + 7u - streak) % 8u);
        if (fighter->recent_actions[index] != (uint8_t)action) break;
        ++streak;
    }
    return streak;
}

static HyrCombatResult hyr_begin_action(HyrCombatWorld *world, uint16_t slot,
                                        HyrCombatFighter *fighter,
                                        HyrCombatAction action,
                                        HyrCombatFacing direction) {
    const HyrAttackSpec *spec = hyr_attack_spec(action);
    const HyrCombatVec2 vector = hyr_direction_vector(direction);
    uint16_t stamina_cost = 0u;
    int32_t movement_speed = 0;
    if (fighter->stun_ticks > 0u || fighter->health == 0u) return HYR_COMBAT_INVALID_STATE;
    if (hyr_action_is_attack(action)) {
        stamina_cost = spec->stamina_cost;
        if (action == HYR_ACTION_SLIDE) movement_speed = INT32_C(458752);
    }
    else {
        switch (action) {
            case HYR_ACTION_DODGE: stamina_cost = 140u; movement_speed = INT32_C(786432); break;
            case HYR_ACTION_BACKSTEP: stamina_cost = 90u; movement_speed = INT32_C(327680); break;
            case HYR_ACTION_SLIDE: stamina_cost = hyr_slide_attack.stamina_cost; movement_speed = INT32_C(458752); break;
            case HYR_ACTION_JUMP: stamina_cost = 100u; movement_speed = INT32_C(229376); break;
            case HYR_ACTION_BLOCK: stamina_cost = 35u; break;
            case HYR_ACTION_IDLE: break;
            default: return HYR_COMBAT_INVALID_ARGUMENT;
        }
    }
    if (fighter->stamina < stamina_cost) return HYR_COMBAT_INVALID_STATE;

    fighter->stamina = (uint16_t)(fighter->stamina - stamina_cost);
    fighter->action = (uint8_t)action;
    hyr_record_action(fighter, action);
    fighter->action_elapsed_ticks = 0u;
    fighter->action_duration_ticks = hyr_action_duration(action);
    fighter->action_direction = vector;
    fighter->hit_targets_mask = 0u;
    fighter->facing = (uint8_t)direction;
    fighter->velocity.x = 0;
    fighter->velocity.y = 0;
    fighter->posture = HYR_POSTURE_STANDING;
    if (movement_speed > 0) hyr_set_velocity(fighter, vector, movement_speed);
    if (action == HYR_ACTION_DODGE) fighter->invulnerability_ticks = 3u;
    if (action == HYR_ACTION_SLIDE) fighter->posture = HYR_POSTURE_LOW;
    if (action == HYR_ACTION_JUMP) fighter->posture = HYR_POSTURE_AIRBORNE;

    {
        HyrCombatEvent event;
        event.tick = world->tick;
        event.type = HYR_EVENT_ACTION_STARTED;
        event.attacker = hyr_fighter_handle(fighter, slot);
        event.target.slot = UINT16_MAX;
        event.target.reserved = 0u;
        event.target.generation = 0u;
        event.action = action;
        event.damage = 0u;
        hyr_emit_event(world, event);
    }
    return HYR_COMBAT_OK;
}

static int hyr_attack_active(const HyrCombatFighter *fighter) {
    const HyrAttackSpec *spec = hyr_attack_spec((HyrCombatAction)fighter->action);
    return spec != NULL && fighter->action_elapsed_ticks >= spec->startup_ticks &&
           fighter->action_elapsed_ticks < (uint16_t)(spec->startup_ticks + spec->active_ticks);
}

static void hyr_posture_height(HyrCombatPosture posture, int32_t *minimum, int32_t *maximum) {
    switch (posture) {
        case HYR_POSTURE_LOW:
            *minimum = 0;
            *maximum = INT32_C(42598);
            break;
        case HYR_POSTURE_AIRBORNE:
            *minimum = INT32_C(58982);
            *maximum = INT32_C(170394);
            break;
        default:
            *minimum = 0;
            *maximum = INT32_C(117965);
            break;
    }
}

static int hyr_height_intersects(const HyrCombatFighter *target, const HyrAttackSpec *spec) {
    int32_t body_min;
    int32_t body_max;
    hyr_posture_height((HyrCombatPosture)target->posture, &body_min, &body_max);
    return body_min <= spec->height_max_q16 && spec->height_min_q16 <= body_max;
}

static int hyr_attack_intersects(const HyrCombatFighter *attacker,
                                 const HyrCombatFighter *target,
                                 const HyrAttackSpec *spec) {
    const int64_t dx = (int64_t)target->position.x - attacker->position.x;
    const int64_t dy = (int64_t)target->position.y - attacker->position.y;
    const int64_t forward = (dx * attacker->action_direction.x + dy * attacker->action_direction.y) /
                            HYR_COMBAT_Q16_ONE;
    const int64_t cross = (dx * attacker->action_direction.y - dy * attacker->action_direction.x) /
                          HYR_COMBAT_Q16_ONE;
    const int64_t lateral_limit = (int64_t)spec->half_width_q16 + target->radius;
    if (forward < 0 || forward > spec->range_q16) return 0;
    if (cross < -lateral_limit || cross > lateral_limit) return 0;
    return hyr_height_intersects(target, spec);
}

static int hyr_block_faces_attacker(const HyrCombatFighter *target, const HyrCombatFighter *attacker) {
    const int64_t dx = (int64_t)attacker->position.x - target->position.x;
    const int64_t dy = (int64_t)attacker->position.y - target->position.y;
    const int64_t dot = dx * hyr_facing_vectors[target->facing].x + dy * hyr_facing_vectors[target->facing].y;
    return dot > 0;
}

static void hyr_resolve_obstacles(HyrCombatWorld *world, HyrCombatFighter *fighter) {
    uint16_t index;
    for (index = 0u; index < world->obstacle_count; ++index) {
        const HyrCombatBounds *bounds = &world->obstacles[index].bounds;
        int32_t nearest_x = fighter->position.x;
        int32_t nearest_y = fighter->position.y;
        int64_t dx;
        int64_t dy;
        uint64_t distance_squared;
        uint64_t distance;
        if (nearest_x < bounds->minimum.x) nearest_x = bounds->minimum.x;
        else if (nearest_x > bounds->maximum.x) nearest_x = bounds->maximum.x;
        if (nearest_y < bounds->minimum.y) nearest_y = bounds->minimum.y;
        else if (nearest_y > bounds->maximum.y) nearest_y = bounds->maximum.y;
        dx = (int64_t)fighter->position.x - nearest_x;
        dy = (int64_t)fighter->position.y - nearest_y;
        distance_squared = (uint64_t)(dx * dx) + (uint64_t)(dy * dy);
        if (distance_squared >= (uint64_t)((int64_t)fighter->radius * fighter->radius)) continue;
        distance = hyr_isqrt(distance_squared);
        if (distance == 0u) {
            const int32_t left = fighter->position.x - bounds->minimum.x;
            const int32_t right = bounds->maximum.x - fighter->position.x;
            const int32_t top = fighter->position.y - bounds->minimum.y;
            const int32_t bottom = bounds->maximum.y - fighter->position.y;
            int32_t smallest = left;
            int direction = 0;
            if (right < smallest) { smallest = right; direction = 1; }
            if (top < smallest) { smallest = top; direction = 2; }
            if (bottom < smallest) direction = 3;
            if (direction == 0) fighter->position.x = bounds->minimum.x - fighter->radius;
            else if (direction == 1) fighter->position.x = bounds->maximum.x + fighter->radius;
            else if (direction == 2) fighter->position.y = bounds->minimum.y - fighter->radius;
            else fighter->position.y = bounds->maximum.y + fighter->radius;
        } else {
            const int64_t push = (int64_t)fighter->radius - (int64_t)distance;
            fighter->position.x = hyr_clamp_i64_to_i32((int64_t)fighter->position.x + dx * push / (int64_t)distance);
            fighter->position.y = hyr_clamp_i64_to_i32((int64_t)fighter->position.y + dy * push / (int64_t)distance);
        }
    }
}

static void hyr_clamp_to_arena(const HyrCombatWorld *world, HyrCombatFighter *fighter) {
    const int32_t minimum_x = world->config.arena.minimum.x + fighter->radius;
    const int32_t maximum_x = world->config.arena.maximum.x - fighter->radius;
    const int32_t minimum_y = world->config.arena.minimum.y + fighter->radius;
    const int32_t maximum_y = world->config.arena.maximum.y - fighter->radius;
    if (fighter->position.x < minimum_x) { fighter->position.x = minimum_x; fighter->velocity.x = 0; }
    else if (fighter->position.x > maximum_x) { fighter->position.x = maximum_x; fighter->velocity.x = 0; }
    if (fighter->position.y < minimum_y) { fighter->position.y = minimum_y; fighter->velocity.y = 0; }
    else if (fighter->position.y > maximum_y) { fighter->position.y = maximum_y; fighter->velocity.y = 0; }
}

static void hyr_resolve_fighter_overlap(HyrCombatWorld *world) {
    uint16_t first;
    for (first = 0u; first < world->config.max_fighters; ++first) {
        uint16_t second;
        HyrCombatFighter *a = &world->fighters[first];
        if (a->active == 0u || a->health == 0u) continue;
        for (second = (uint16_t)(first + 1u); second < world->config.max_fighters; ++second) {
            HyrCombatFighter *b = &world->fighters[second];
            const int64_t dx = (int64_t)b->position.x - a->position.x;
            const int64_t dy = (int64_t)b->position.y - a->position.y;
            const int64_t radius_sum = (int64_t)a->radius + b->radius;
            const uint64_t distance_squared = hyr_distance_squared(a->position, b->position);
            const uint64_t distance = hyr_isqrt(distance_squared);
            int64_t push;
            int64_t push_x;
            int64_t push_y;
            if (b->active == 0u || b->health == 0u || distance_squared >= (uint64_t)(radius_sum * radius_sum)) continue;
            if (distance == 0u) {
                push_x = (first < second) ? HYR_COMBAT_Q16_ONE / 8 : -HYR_COMBAT_Q16_ONE / 8;
                push_y = 0;
            } else {
                push = radius_sum - (int64_t)distance;
                push_x = dx * push / (int64_t)distance / 2;
                push_y = dy * push / (int64_t)distance / 2;
            }
            a->position.x = hyr_clamp_i64_to_i32((int64_t)a->position.x - push_x);
            a->position.y = hyr_clamp_i64_to_i32((int64_t)a->position.y - push_y);
            b->position.x = hyr_clamp_i64_to_i32((int64_t)b->position.x + push_x);
            b->position.y = hyr_clamp_i64_to_i32((int64_t)b->position.y + push_y);
            hyr_clamp_to_arena(world, a);
            hyr_clamp_to_arena(world, b);
        }
    }
}

static void hyr_run_agent(HyrCombatWorld *world, uint16_t slot, HyrCombatFighter *fighter) {
    uint16_t target_slot = UINT16_MAX;
    uint64_t closest_distance = UINT64_MAX;
    uint16_t index;
    HyrCombatFacing toward;
    uint64_t distance;
    const HyrCombatFighter *target;
    if (fighter->control != HYR_CONTROL_AGENT || fighter->health == 0u || fighter->stun_ticks > 0u) return;
    if (fighter->action != HYR_ACTION_IDLE && fighter->action_elapsed_ticks < fighter->action_duration_ticks) return;
    for (index = 0u; index < world->config.max_fighters; ++index) {
        const HyrCombatFighter *candidate = &world->fighters[index];
        uint64_t candidate_distance;
        if (index == slot || candidate->active == 0u || candidate->health == 0u || candidate->faction == fighter->faction) continue;
        candidate_distance = hyr_distance_squared(fighter->position, candidate->position);
        if (candidate_distance < closest_distance) {
            closest_distance = candidate_distance;
            target_slot = index;
        }
    }
    if (target_slot == UINT16_MAX) return;
    target = &world->fighters[target_slot];
    toward = hyr_facing_toward(fighter->position, target->position);
    distance = hyr_isqrt(closest_distance);
    if (target->action == HYR_ACTION_LIGHT_ATTACK || target->action == HYR_ACTION_HEAVY_ATTACK ||
        target->action == HYR_ACTION_SPECIAL || target->action == HYR_ACTION_SLIDE) {
        const HyrAttackSpec *threat = hyr_attack_spec((HyrCombatAction)target->action);
        const uint16_t active_start = threat != NULL ? threat->startup_ticks : 0u;
        const uint16_t active_end = threat != NULL ? (uint16_t)(threat->startup_ticks + threat->active_ticks) : 0u;
        const int is_imminent = threat != NULL && target->action_elapsed_ticks + 2u >= active_start &&
                                target->action_elapsed_ticks < active_end;
        if (is_imminent && distance < (uint64_t)(INT64_C(2) * HYR_COMBAT_Q16_ONE)) {
            const HyrCombatFacing escape = (world->tick + slot) % 2u == 0u ?
                (HyrCombatFacing)(((unsigned int)toward + 2u) & 7u) :
                (HyrCombatFacing)(((unsigned int)toward + 6u) & 7u);
            (void)hyr_begin_action(world, slot, fighter, HYR_ACTION_DODGE, escape);
            return;
        }
    }
    if (distance <= UINT64_C(147456) && fighter->stamina >= hyr_special_attack.stamina_cost &&
        (hyr_recent_action_streak(target, HYR_ACTION_DODGE) >= 3u ||
         hyr_recent_action_streak(target, HYR_ACTION_BACKSTEP) >= 3u)) {
        (void)hyr_begin_action(world, slot, fighter, HYR_ACTION_SPECIAL, toward);
    } else if (distance <= UINT64_C(98304)) {
        if (target->action_elapsed_ticks >= (uint16_t)(hyr_heavy_attack.startup_ticks + hyr_heavy_attack.active_ticks) && target->action == HYR_ACTION_HEAVY_ATTACK && fighter->stamina >= 70u) {
            (void)hyr_begin_action(world, slot, fighter, HYR_ACTION_LIGHT_ATTACK, toward);
        } else if (distance <= UINT64_C(85197) && fighter->stamina >= hyr_light_attack.stamina_cost) {
            (void)hyr_begin_action(world, slot, fighter, HYR_ACTION_LIGHT_ATTACK, toward);
        } else if (fighter->stamina >= hyr_slide_attack.stamina_cost) {
            (void)hyr_begin_action(world, slot, fighter, HYR_ACTION_SLIDE, toward);
        }
    } else if (fighter->stamina >= hyr_slide_attack.stamina_cost) {
        (void)hyr_begin_action(world, slot, fighter, HYR_ACTION_SLIDE, toward);
    }
}

static void hyr_move_substep(HyrCombatWorld *world) {
    uint16_t index;
    const int32_t denominator = (int32_t)world->config.tick_rate_hz * HYR_SIMULATION_SUBSTEPS;
    for (index = 0u; index < world->config.max_fighters; ++index) {
        HyrCombatFighter *fighter = &world->fighters[index];
        if (fighter->active == 0u || fighter->health == 0u) continue;
        fighter->position.x = hyr_add_q16(fighter->position.x, fighter->velocity.x / denominator);
        fighter->position.y = hyr_add_q16(fighter->position.y, fighter->velocity.y / denominator);
        hyr_clamp_to_arena(world, fighter);
        hyr_resolve_obstacles(world, fighter);
        hyr_clamp_to_arena(world, fighter);
    }
    hyr_resolve_fighter_overlap(world);
}

static size_t hyr_collect_hits(HyrCombatWorld *world, HyrPendingHit *pending, size_t capacity) {
    size_t hit_count = 0u;
    uint16_t attacker_index;
    for (attacker_index = 0u; attacker_index < world->config.max_fighters; ++attacker_index) {
        HyrCombatFighter *attacker = &world->fighters[attacker_index];
        const HyrAttackSpec *spec;
        uint16_t target_index;
        if (attacker->active == 0u || attacker->health == 0u || hyr_attack_active(attacker) == 0) continue;
        spec = hyr_attack_spec((HyrCombatAction)attacker->action);
        if (spec == NULL) continue;
        for (target_index = 0u; target_index < world->config.max_fighters; ++target_index) {
            HyrCombatFighter *target = &world->fighters[target_index];
            const uint32_t target_bit = UINT32_C(1) << target_index;
            HyrPendingHit *hit;
            uint16_t damage = spec->damage;
            HyrCombatEventType event_type = HYR_EVENT_HIT;
            if (attacker_index == target_index || target->active == 0u || target->health == 0u ||
                target->faction == attacker->faction || target->invulnerability_ticks > 0u ||
                (attacker->hit_targets_mask & target_bit) != 0u) continue;
            if (hyr_attack_intersects(attacker, target, spec) == 0) continue;
            if (target->action == HYR_ACTION_BLOCK && hyr_block_faces_attacker(target, attacker) != 0 && target->stamina >= 60u) {
                target->stamina = (uint16_t)(target->stamina - 60u);
                damage = (uint16_t)(damage / 4u);
                event_type = HYR_EVENT_BLOCKED;
            }
            attacker->hit_targets_mask |= target_bit;
            if (hit_count >= capacity) continue;
            hit = &pending[hit_count++];
            hit->attacker_index = (uint8_t)attacker_index;
            hit->target_index = (uint8_t)target_index;
            hit->damage = damage;
            hit->event_type = event_type;
            hit->knockback_x = hyr_mul_q16(attacker->action_direction.x, spec->knockback_q16);
            hit->knockback_y = hyr_mul_q16(attacker->action_direction.y, spec->knockback_q16);
        }
    }
    return hit_count;
}

static void hyr_apply_hits(HyrCombatWorld *world, const HyrPendingHit *pending, size_t hit_count) {
    uint32_t accumulated_damage[HYR_COMBAT_MAX_FIGHTERS] = { 0u };
    int64_t accumulated_knockback_x[HYR_COMBAT_MAX_FIGHTERS] = { 0 };
    int64_t accumulated_knockback_y[HYR_COMBAT_MAX_FIGHTERS] = { 0 };
    uint8_t has_hit[HYR_COMBAT_MAX_FIGHTERS] = { 0u };
    size_t index;
    for (index = 0u; index < hit_count; ++index) {
        const HyrPendingHit *hit = &pending[index];
        const HyrCombatFighter *attacker = &world->fighters[hit->attacker_index];
        HyrCombatFighter *target = &world->fighters[hit->target_index];
        HyrCombatEvent event;
        accumulated_damage[hit->target_index] += hit->damage;
        accumulated_knockback_x[hit->target_index] += hit->knockback_x;
        accumulated_knockback_y[hit->target_index] += hit->knockback_y;
        has_hit[hit->target_index] = 1u;
        event.tick = world->tick;
        event.type = hit->event_type;
        event.attacker = hyr_fighter_handle(attacker, hit->attacker_index);
        event.target = hyr_fighter_handle(target, hit->target_index);
        event.action = (HyrCombatAction)attacker->action;
        event.damage = hit->damage;
        hyr_emit_event(world, event);
    }
    for (index = 0u; index < world->config.max_fighters; ++index) {
        HyrCombatFighter *target = &world->fighters[index];
        if (has_hit[index] == 0u || target->active == 0u || target->health == 0u) continue;
        if (accumulated_damage[index] >= target->health) target->health = 0u;
        else target->health = (uint16_t)(target->health - accumulated_damage[index]);
        if (accumulated_damage[index] > 0u) {
            target->stun_ticks = HYR_DEFAULT_STUN_TICKS;
            target->action = HYR_ACTION_IDLE;
            target->action_elapsed_ticks = 0u;
            target->action_duration_ticks = 0u;
            target->posture = HYR_POSTURE_STANDING;
            target->velocity.x = hyr_clamp_i64_to_i32(accumulated_knockback_x[index]);
            target->velocity.y = hyr_clamp_i64_to_i32(accumulated_knockback_y[index]);
            if (accumulated_damage[index] >= 200u) {
                HyrCombatEvent event;
                event.tick = world->tick;
                event.type = HYR_EVENT_KNOCKDOWN;
                event.attacker.slot = UINT16_MAX;
                event.attacker.reserved = 0u;
                event.attacker.generation = 0u;
                event.target = hyr_fighter_handle(target, (uint16_t)index);
                event.action = HYR_ACTION_IDLE;
                event.damage = (uint16_t)(accumulated_damage[index] > UINT16_MAX ? UINT16_MAX : accumulated_damage[index]);
                hyr_emit_event(world, event);
            }
        }
    }
}

                event.damage = (uint16_t)(accumulated_damage[index] > UINT16_MAX ? UINT16_MAX : accumulated_damage[index]);
                hyr_emit_event(world, event);
            }
        }
    }
}

int hyr_combat_q16_from_integer(int32_t value, int32_t *result) {
    const int64_t scaled = (int64_t)value * HYR_COMBAT_Q16_ONE;
    if (result == NULL || scaled < INT32_MIN || scaled > INT32_MAX) return 0;
    *result = (int32_t)scaled;
    return 1;
}

int hyr_combat_world_init(HyrCombatWorld *world, const HyrCombatConfig *config) {
    if (world == NULL || hyr_config_valid(config) == 0) return 0;
    memset(world, 0, sizeof(*world));
    world->config = *config;
    return 1;
}

HyrCombatResult hyr_combat_add_obstacle(HyrCombatWorld *world, const HyrCombatBounds *bounds) {
    HyrCombatObstacle *obstacle;
    if (world == NULL || hyr_config_valid(&world->config) == 0 || bounds == NULL) return HYR_COMBAT_INVALID_ARGUMENT;
    if (hyr_rect_valid_inside_arena(world, bounds) == 0) return HYR_COMBAT_INVALID_ARGUMENT;
    if (world->obstacle_count >= HYR_COMBAT_MAX_OBSTACLES) return HYR_COMBAT_CAPACITY_EXCEEDED;
    obstacle = &world->obstacles[world->obstacle_count++];
    obstacle->bounds = *bounds;
    obstacle->is_active = 1u;
    return HYR_COMBAT_OK;
}

HyrCombatResult hyr_combat_spawn(HyrCombatWorld *world, HyrCombatVec2 position,
                                 int32_t radius_q16, uint8_t faction,
                                 HyrCombatFacing facing, HyrCombatControl control,
                                 HyrCombatHandle *handle) {
    uint16_t index;
    HyrCombatFighter *fighter = NULL;
    if (world == NULL || handle == NULL || hyr_config_valid(&world->config) == 0 ||
        !hyr_vec_valid(position) || !hyr_facing_valid(facing) ||
        (control != HYR_CONTROL_PLAYER && control != HYR_CONTROL_AGENT) ||
        radius_q16 < INT32_C(9830) || radius_q16 > INT32_C(65536) ||
        !hyr_position_inside_arena(world, position, radius_q16) ||
        !hyr_spawn_position_clear(world, position, radius_q16)) return HYR_COMBAT_INVALID_ARGUMENT;
    if (world->active_fighters >= world->config.max_fighters) return HYR_COMBAT_CAPACITY_EXCEEDED;
    for (index = 0u; index < world->config.max_fighters; ++index) {
        if (world->fighters[index].active == 0u) { fighter = &world->fighters[index]; break; }
    }
    if (fighter == NULL) return HYR_COMBAT_CAPACITY_EXCEEDED;
    if (fighter->generation == 0u) fighter->generation = 1u;
    {
        uint32_t generation = fighter->generation;
        if (generation == 0u) generation = 1u;
        memset(fighter, 0, sizeof(*fighter));
        fighter->generation = generation;
    }
    fighter->position = position;
    fighter->radius = radius_q16;
    fighter->health = HYR_COMBAT_HEALTH_MAX;
    fighter->stamina = HYR_COMBAT_STAMINA_MAX;
    fighter->faction = faction;
    fighter->facing = (uint8_t)facing;
    fighter->control = (uint8_t)control;
    fighter->action = HYR_ACTION_IDLE;
    fighter->posture = HYR_POSTURE_STANDING;
    fighter->active = 1u;
    ++world->active_fighters;
    handle->slot = index;
    handle->reserved = 0u;
    handle->generation = fighter->generation;
    return HYR_COMBAT_OK;
}

HyrCombatResult hyr_combat_despawn(HyrCombatWorld *world, HyrCombatHandle handle) {
    HyrCombatFighter *fighter = hyr_resolve_fighter(world, handle);
    uint32_t next_generation;
    if (fighter == NULL) return HYR_COMBAT_STALE_HANDLE;
    next_generation = fighter->generation + 1u;
    if (next_generation == 0u) next_generation = 1u;
    memset(fighter, 0, sizeof(*fighter));
    fighter->generation = next_generation;
    --world->active_fighters;
    return HYR_COMBAT_OK;
}

HyrCombatResult hyr_combat_command(HyrCombatWorld *world, HyrCombatHandle handle,
                                   HyrCombatAction action, HyrCombatFacing direction) {
    HyrCombatFighter *fighter = hyr_resolve_fighter(world, handle);
    if (fighter == NULL) return HYR_COMBAT_STALE_HANDLE;
    if (!hyr_action_valid(action) || !hyr_facing_valid(direction)) return HYR_COMBAT_INVALID_ARGUMENT;
    if (fighter->stun_ticks > 0u || fighter->health == 0u) return HYR_COMBAT_INVALID_STATE;
    if (fighter->action != HYR_ACTION_IDLE && fighter->action_elapsed_ticks < fighter->action_duration_ticks) {
        if (hyr_action_is_attack((HyrCombatAction)fighter->action) != 0 && hyr_attack_locked(fighter) != 0)
            return HYR_COMBAT_INVALID_STATE;
    }
    if (action == HYR_ACTION_IDLE) {
        fighter->action = HYR_ACTION_IDLE;
        fighter->action_elapsed_ticks = 0u;
        fighter->action_duration_ticks = 0u;
        fighter->posture = HYR_POSTURE_STANDING;
        fighter->velocity.x = 0;
        fighter->velocity.y = 0;
        return HYR_COMBAT_OK;
    }
    return hyr_begin_action(world, handle.slot, fighter, action, direction);
}

HyrCombatResult hyr_combat_step(HyrCombatWorld *world) {
    HyrPendingHit pending[HYR_COMBAT_MAX_FIGHTERS * HYR_COMBAT_MAX_FIGHTERS];
    uint16_t index;
    unsigned int substep;
    size_t hit_count;
    if (world == NULL || hyr_config_valid(&world->config) == 0) return HYR_COMBAT_INVALID_ARGUMENT;
    for (index = 0u; index < world->config.max_fighters; ++index) {
        HyrCombatFighter *fighter = &world->fighters[index];
        if (fighter->active == 0u || fighter->health == 0u) continue;
        if (fighter->stun_ticks > 0u) {
            --fighter->stun_ticks;
            if (fighter->stun_ticks == 0u) fighter->velocity.x = fighter->velocity.y = 0;
            continue;
        }
        if (fighter->action != HYR_ACTION_IDLE && fighter->action_elapsed_ticks >= fighter->action_duration_ticks) {
            fighter->action = HYR_ACTION_IDLE;
            fighter->action_elapsed_ticks = 0u;
            fighter->action_duration_ticks = 0u;
            fighter->posture = HYR_POSTURE_STANDING;
        }
        hyr_run_agent(world, index, fighter);
        if (fighter->action == HYR_ACTION_IDLE) {
            fighter->velocity.x = (fighter->velocity.x * 3) / 4;
            fighter->velocity.y = (fighter->velocity.y * 3) / 4;
            if (fighter->stamina < HYR_COMBAT_STAMINA_MAX) {
                const uint16_t restored = (uint16_t)(fighter->stamina + 8u);
                fighter->stamina = restored > HYR_COMBAT_STAMINA_MAX ? HYR_COMBAT_STAMINA_MAX : restored;
            }
        }
    }
    for (substep = 0u; substep < HYR_SIMULATION_SUBSTEPS; ++substep) {
        hyr_move_substep(world);
        hit_count = hyr_collect_hits(world, pending, HYR_COMBAT_MAX_FIGHTERS * HYR_COMBAT_MAX_FIGHTERS);
        hyr_apply_hits(world, pending, hit_count);
    }
    for (index = 0u; index < world->config.max_fighters; ++index) {
        HyrCombatFighter *fighter = &world->fighters[index];
        if (fighter->active == 0u || fighter->health == 0u) continue;
        if (fighter->invulnerability_ticks > 0u) --fighter->invulnerability_ticks;
        if (fighter->stun_ticks == 0u && fighter->action != HYR_ACTION_IDLE) {
            ++fighter->action_elapsed_ticks;
            if (fighter->action_elapsed_ticks >= fighter->action_duration_ticks) {
                fighter->action = HYR_ACTION_IDLE;
                fighter->action_elapsed_ticks = 0u;
                fighter->action_duration_ticks = 0u;
                fighter->posture = HYR_POSTURE_STANDING;
            }
        }
    }
    ++world->tick;
    return HYR_COMBAT_OK;
}

HyrCombatResult hyr_combat_get_fighter(const HyrCombatWorld *world,
                                       HyrCombatHandle handle,
                                       HyrCombatFighterView *view) {
    const HyrCombatFighter *fighter = hyr_resolve_fighter_const(world, handle);
    if (fighter == NULL) return HYR_COMBAT_STALE_HANDLE;
    if (view == NULL) return HYR_COMBAT_INVALID_ARGUMENT;
    view->handle = handle;
    view->position = fighter->position;
    view->velocity = fighter->velocity;
    view->facing = (HyrCombatFacing)fighter->facing;
    view->action = (HyrCombatAction)fighter->action;
    view->posture = (HyrCombatPosture)fighter->posture;
    view->health = fighter->health;
    view->stamina = fighter->stamina;
    view->action_elapsed_ticks = fighter->action_elapsed_ticks;
    view->stun_ticks = fighter->stun_ticks;
    view->invulnerability_ticks = fighter->invulnerability_ticks;
    view->faction = fighter->faction;
    view->control = fighter->control;
    view->is_active = fighter->active;
    return HYR_COMBAT_OK;
}

int hyr_combat_event_pop(HyrCombatWorld *world, HyrCombatEvent *event) {
    if (world == NULL || event == NULL || world->event_count == 0u) return 0;
    *event = world->events[world->event_head];
    world->event_head = (world->event_head + 1u) % HYR_COMBAT_EVENT_CAPACITY;
    --world->event_count;
    return 1;
}
