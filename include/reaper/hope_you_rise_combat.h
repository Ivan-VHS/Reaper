#ifndef REAPER_HOPE_YOU_RISE_COMBAT_H
#define REAPER_HOPE_YOU_RISE_COMBAT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_COMBAT_SCHEMA_VERSION 1u
#define HYR_COMBAT_Q16_ONE INT32_C(65536)
#define HYR_COMBAT_MAX_FIGHTERS 32u
#define HYR_COMBAT_MAX_OBSTACLES 16u
#define HYR_COMBAT_EVENT_CAPACITY 128u
#define HYR_COMBAT_HEALTH_MAX 1000u
#define HYR_COMBAT_STAMINA_MAX 1000u
#define HYR_COMBAT_COORD_LIMIT_Q16 INT32_C(268435456)

typedef enum {
    HYR_COMBAT_OK = 0,
    HYR_COMBAT_INVALID_ARGUMENT = 1,
    HYR_COMBAT_CAPACITY_EXCEEDED = 2,
    HYR_COMBAT_STALE_HANDLE = 3,
    HYR_COMBAT_INVALID_STATE = 4
} HyrCombatResult;

typedef struct {
    uint16_t slot;
    uint16_t reserved;
    uint32_t generation;
} HyrCombatHandle;

typedef struct {
    int32_t x;
    int32_t y;
} HyrCombatVec2;

typedef struct {
    HyrCombatVec2 minimum;
    HyrCombatVec2 maximum;
} HyrCombatBounds;

typedef enum {
    HYR_FACING_E = 0,
    HYR_FACING_SE = 1,
    HYR_FACING_S = 2,
    HYR_FACING_SW = 3,
    HYR_FACING_W = 4,
    HYR_FACING_NW = 5,
    HYR_FACING_N = 6,
    HYR_FACING_NE = 7
} HyrCombatFacing;

typedef enum {
    HYR_CONTROL_PLAYER = 0,
    HYR_CONTROL_AGENT = 1
} HyrCombatControl;

typedef enum {
    HYR_ACTION_IDLE = 0,
    HYR_ACTION_LIGHT_ATTACK = 1,
    HYR_ACTION_HEAVY_ATTACK = 2,
    HYR_ACTION_SPECIAL = 3,
    HYR_ACTION_DODGE = 4,
    HYR_ACTION_BACKSTEP = 5,
    HYR_ACTION_SLIDE = 6,
    HYR_ACTION_JUMP = 7,
    HYR_ACTION_BLOCK = 8
} HyrCombatAction;

typedef enum {
    HYR_POSTURE_STANDING = 0,
    HYR_POSTURE_LOW = 1,
    HYR_POSTURE_AIRBORNE = 2
} HyrCombatPosture;

typedef enum {
    HYR_EVENT_ACTION_STARTED = 0,
    HYR_EVENT_HIT = 1,
    HYR_EVENT_BLOCKED = 2,
    HYR_EVENT_KNOCKDOWN = 3
} HyrCombatEventType;

typedef struct {
    uint16_t tick_rate_hz;
    uint16_t max_fighters;
    HyrCombatBounds arena;
} HyrCombatConfig;

typedef struct {
    HyrCombatHandle handle;
    HyrCombatVec2 position;
    HyrCombatVec2 velocity;
    HyrCombatFacing facing;
    HyrCombatAction action;
    HyrCombatPosture posture;
    uint16_t health;
    uint16_t stamina;
    uint16_t action_elapsed_ticks;
    uint16_t stun_ticks;
    uint16_t invulnerability_ticks;
    uint8_t faction;
    uint8_t control;
    uint8_t is_active;
} HyrCombatFighterView;

typedef struct {
    uint64_t tick;
    HyrCombatEventType type;
    HyrCombatHandle attacker;
    HyrCombatHandle target;
    HyrCombatAction action;
    uint16_t damage;
} HyrCombatEvent;

typedef struct {
    HyrCombatBounds bounds;
    uint8_t is_active;
} HyrCombatObstacle;

typedef struct {
    uint32_t generation;
    uint32_t hit_targets_mask;
    HyrCombatVec2 position;
    HyrCombatVec2 velocity;
    HyrCombatVec2 action_direction;
    int32_t radius;
    uint16_t health;
    uint16_t stamina;
    uint16_t action_elapsed_ticks;
    uint16_t stun_ticks;
    uint16_t invulnerability_ticks;
    uint16_t action_duration_ticks;
    uint8_t faction;
    uint8_t control;
    uint8_t facing;
    uint8_t action;
    uint8_t posture;
    uint8_t recent_actions[8];
    uint8_t recent_action_count;
    uint8_t recent_action_cursor;
    uint8_t active;
} HyrCombatFighter;

typedef struct {
    HyrCombatConfig config;
    uint64_t tick;
    uint32_t active_fighters;
    HyrCombatFighter fighters[HYR_COMBAT_MAX_FIGHTERS];
    HyrCombatObstacle obstacles[HYR_COMBAT_MAX_OBSTACLES];
    uint16_t obstacle_count;
    HyrCombatEvent events[HYR_COMBAT_EVENT_CAPACITY];
    size_t event_head;
    size_t event_count;
    uint64_t dropped_events;
} HyrCombatWorld;

/* All coordinates, velocities, radii and distances use signed Q16.16. */
int hyr_combat_q16_from_integer(int32_t value, int32_t *result);
int hyr_combat_world_init(HyrCombatWorld *world, const HyrCombatConfig *config);
HyrCombatResult hyr_combat_add_obstacle(HyrCombatWorld *world, const HyrCombatBounds *bounds);
HyrCombatResult hyr_combat_spawn(HyrCombatWorld *world, HyrCombatVec2 position,
                                 int32_t radius_q16, uint8_t faction,
                                 HyrCombatFacing facing, HyrCombatControl control,
                                 HyrCombatHandle *handle);
HyrCombatResult hyr_combat_despawn(HyrCombatWorld *world, HyrCombatHandle handle);
HyrCombatResult hyr_combat_command(HyrCombatWorld *world, HyrCombatHandle handle,
                                   HyrCombatAction action, HyrCombatFacing direction);
HyrCombatResult hyr_combat_step(HyrCombatWorld *world);
HyrCombatResult hyr_combat_get_fighter(const HyrCombatWorld *world,
                                       HyrCombatHandle handle,
                                       HyrCombatFighterView *view);
int hyr_combat_event_pop(HyrCombatWorld *world, HyrCombatEvent *event);

#ifdef __cplusplus
}
#endif
#endif
