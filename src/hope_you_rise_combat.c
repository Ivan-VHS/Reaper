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
