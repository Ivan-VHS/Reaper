#ifndef REAPER_HOPE_YOU_RISE_COMBAT_H
#define REAPER_HOPE_YOU_RISE_COMBAT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_HYR_COMBAT_VERSION 1u
#define REAPER_HYR_Q16_ONE INT32_C(65536)
#define REAPER_HYR_WORLD_LIMIT_Q16 INT32_C(16777216)
#define REAPER_HYR_MAX_ATTACK_REACH_Q16 INT32_C(1048576)
#define REAPER_HYR_MAX_ABILITY_REACH_Q16 INT32_C(2097152)

typedef enum {
    REAPER_HYR_OK = 0,
    REAPER_HYR_INVALID_ARGUMENT = 1,
    REAPER_HYR_OUT_OF_RANGE = 2,
    REAPER_HYR_STALE_HANDLE = 3,
    REAPER_HYR_SEQUENCE_MISMATCH = 4,
    REAPER_HYR_CONTACT_NOT_ACTIVE = 5,
    REAPER_HYR_FRIENDLY_FIRE = 6,
    REAPER_HYR_UNCONFIRMED_CONTACT = 7
} ReaperHyrStatus;

typedef struct {
    uint32_t slot;
    uint32_t generation;
} ReaperHyrEntityHandle;

typedef struct {
    int32_t x_q16;
    int32_t y_q16;
} ReaperHyrVec2;

typedef enum {
    REAPER_HYR_ACTION_WAIT = 0,
    REAPER_HYR_ACTION_APPROACH,
    REAPER_HYR_ACTION_STRAFE_LEFT,
    REAPER_HYR_ACTION_STRAFE_RIGHT,
    REAPER_HYR_ACTION_BACKSTEP,
    REAPER_HYR_ACTION_SLIDE,
    REAPER_HYR_ACTION_DODGE_LEFT,
    REAPER_HYR_ACTION_DODGE_RIGHT,
    REAPER_HYR_ACTION_BLOCK,
    REAPER_HYR_ACTION_FEINT,
    REAPER_HYR_ACTION_ATTACK_LIGHT,
    REAPER_HYR_ACTION_ATTACK_HEAVY,
    REAPER_HYR_ACTION_ABILITY,
    REAPER_HYR_ACTION_COUNT
} ReaperHyrAction;

typedef enum {
    REAPER_HYR_STYLE_AGGRESSOR = 0,
    REAPER_HYR_STYLE_DUELIST,
    REAPER_HYR_STYLE_BREAKER,
    REAPER_HYR_STYLE_COUNT
} ReaperHyrStyle;

typedef enum {
    REAPER_HYR_THREAT_NONE = 0,
    REAPER_HYR_THREAT_HIGH,
    REAPER_HYR_THREAT_MID,
    REAPER_HYR_THREAT_LOW,
    REAPER_HYR_THREAT_SWEEP,
    REAPER_HYR_THREAT_AREA,
    REAPER_HYR_THREAT_PROJECTILE,
    REAPER_HYR_THREAT_COUNT
} ReaperHyrThreatClass;

typedef enum {
    REAPER_HYR_REASON_NO_THREAT = 0,
    REAPER_HYR_REASON_EVADE_TELEGRAPH,
    REAPER_HYR_REASON_COUNTER_RECOVERY,
    REAPER_HYR_REASON_CLOSE_DISTANCE,
    REAPER_HYR_REASON_RESOURCE_PRESERVATION,
    REAPER_HYR_REASON_ANTI_REPEAT,
    REAPER_HYR_REASON_ALLY_CLEARANCE,
    REAPER_HYR_REASON_NO_LINE_OF_SIGHT,
    REAPER_HYR_REASON_DEFEATED,
    REAPER_HYR_REASON_NO_SAFE_ACTION
} ReaperHyrDecisionReason;

typedef enum {
    REAPER_HYR_OBSERVED_UNKNOWN = 0,
    REAPER_HYR_OBSERVED_BACKSTEP,
    REAPER_HYR_OBSERVED_DODGE_LEFT,
    REAPER_HYR_OBSERVED_DODGE_RIGHT,
    REAPER_HYR_OBSERVED_BLOCK,
    REAPER_HYR_OBSERVED_ATTACK,
    REAPER_HYR_OBSERVED_OTHER,
    REAPER_HYR_OBSERVED_COUNT
} ReaperHyrObservedMove;

typedef struct {
    uint8_t repeated_backstep;
    uint8_t repeated_dodge_left;
    uint8_t repeated_dodge_right;
    uint8_t repeated_block;
    uint8_t repeated_attack;
    uint8_t last_observed_move;
} ReaperHyrCombatMemory;

typedef struct {
    uint64_t world_generation;
    uint64_t tick;
    ReaperHyrEntityHandle self;
    ReaperHyrEntityHandle target;
    ReaperHyrVec2 self_position;
    ReaperHyrVec2 target_position;
    ReaperHyrVec2 self_facing;
    uint32_t preferred_attack_range_q16;
    uint32_t ability_range_q16;
    uint16_t health_permille;
    uint16_t stamina_permille;
    uint16_t special_permille;
    uint16_t ability_cost_permille;
    uint16_t ability_cooldown_ticks;
    uint16_t target_recovery_ticks;
    uint16_t threat_ticks_to_impact;
    uint8_t target_visible;
    uint8_t line_of_sight;
    uint8_t target_vulnerable;
    uint8_t target_guarding;
    uint8_t ally_in_attack_lane;
    uint8_t space_left;
    uint8_t space_right;
    uint8_t space_back;
    uint8_t space_forward;
    uint8_t can_dodge;
    uint8_t can_slide;
    uint8_t can_block;
    ReaperHyrThreatClass incoming_threat;
    ReaperHyrStyle style;
} ReaperHyrCombatFrame;

typedef struct {
    ReaperHyrAction action;
    ReaperHyrDecisionReason reason;
    uint16_t utility_score;
    uint16_t confidence_permille;
    int32_t distance_q16;
    uint64_t world_generation;
    uint64_t evaluated_tick;
} ReaperHyrDecision;

typedef enum {
    REAPER_HYR_PHASE_IDLE = 0,
    REAPER_HYR_PHASE_WINDUP,
    REAPER_HYR_PHASE_ACTIVE,
    REAPER_HYR_PHASE_RECOVERY
} ReaperHyrAttackPhase;

typedef struct {
    uint16_t windup_ticks;
    uint16_t active_ticks;
    uint16_t recovery_ticks;
    uint16_t cancel_window_ticks;
    uint16_t damage_permille;
    uint16_t stamina_cost_permille;
    uint16_t hitstun_ticks;
    uint32_t knockback_q16;
} ReaperHyrAttackProfile;

typedef struct {
    ReaperHyrEntityHandle attacker;
    ReaperHyrEntityHandle target;
    uint64_t sequence;
    uint64_t start_tick;
    uint64_t world_generation;
} ReaperHyrAttackInstance;

typedef enum {
    REAPER_HYR_CONTACT_CLEAN = 0,
    REAPER_HYR_CONTACT_BLOCKED,
    REAPER_HYR_CONTACT_PARRIED,
    REAPER_HYR_CONTACT_ARMORED,
    REAPER_HYR_CONTACT_KIND_COUNT
} ReaperHyrContactKind;

typedef struct {
    ReaperHyrEntityHandle attacker;
    ReaperHyrEntityHandle target;
    uint64_t attack_sequence;
    uint64_t tick;
    uint64_t world_generation;
    uint8_t physics_confirmed;
    uint8_t same_team;
    uint8_t target_vulnerable;
    ReaperHyrContactKind kind;
} ReaperHyrContactEvidence;

typedef enum {
    REAPER_HYR_OUTCOME_CLEAN_HIT = 0,
    REAPER_HYR_OUTCOME_BLOCKED,
    REAPER_HYR_OUTCOME_PARRIED,
    REAPER_HYR_OUTCOME_ARMORED
} ReaperHyrContactOutcome;

typedef struct {
    ReaperHyrContactOutcome outcome;
    uint16_t target_damage_permille;
    uint16_t target_stamina_damage_permille;
    uint16_t target_hitstun_ticks;
    uint16_t attacker_hitstun_ticks;
    uint32_t knockback_q16;
} ReaperHyrContactResolution;

/* Q16.16 coordinates are continuous world positions, not grid-cell indices. */
ReaperHyrStatus reaper_hyr_distance_q16(
    const ReaperHyrVec2 *first,
    const ReaperHyrVec2 *second,
    int32_t *distance_q16
);

/* One deterministic decision per authoritative fixed tick. */
ReaperHyrStatus reaper_hyr_combat_decide(
    const ReaperHyrCombatFrame *frame,
    const ReaperHyrCombatMemory *memory,
    ReaperHyrDecision *decision
);

ReaperHyrStatus reaper_hyr_memory_observe(
    ReaperHyrCombatMemory *memory,
    ReaperHyrObservedMove move
);

/* Phase intervals are half-open: windup, active, recovery, then idle. */
ReaperHyrStatus reaper_hyr_attack_phase(
    const ReaperHyrAttackProfile *profile,
    uint64_t start_tick,
    uint64_t current_tick,
    ReaperHyrAttackPhase *phase
);

ReaperHyrStatus reaper_hyr_cancel_admissible(
    const ReaperHyrAttackProfile *profile,
    uint64_t start_tick,
    uint64_t current_tick,
    int *admissible
);

/*
 * Contact evidence must be supplied by the trusted physics adapter.
 * This adjudicates combat rules; it does not authenticate the adapter
 * or perform collision detection.
 */
ReaperHyrStatus reaper_hyr_resolve_contact(
    const ReaperHyrAttackProfile *profile,
    const ReaperHyrAttackInstance *attack,
    const ReaperHyrContactEvidence *contact,
    uint64_t current_world_generation,
    ReaperHyrContactResolution *resolution
);

#ifdef __cplusplus
}
#endif

#endif
