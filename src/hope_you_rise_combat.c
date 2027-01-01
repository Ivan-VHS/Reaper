#include "reaper/hope_you_rise_combat.h"

#include <limits.h>
#include <stddef.h>
#include <stdint.h>

#define REAPER_HYR_MAX_ENTITY_SLOT UINT32_C(1048575)
#define REAPER_HYR_MAX_STREAK UINT8_C(4)
#define REAPER_HYR_IMPACT_WINDOW_TICKS UINT16_C(3)
#define REAPER_HYR_LOW_STAMINA_PERMILLE UINT16_C(150)
#define REAPER_HYR_DODGE_STAMINA_PERMILLE UINT16_C(100)
#define REAPER_HYR_SLIDE_STAMINA_PERMILLE UINT16_C(220)
#define REAPER_HYR_LIGHT_ATTACK_STAMINA_PERMILLE UINT16_C(120)
#define REAPER_HYR_HEAVY_ATTACK_STAMINA_PERMILLE UINT16_C(350)
#define REAPER_HYR_MAX_PROFILE_HITSTUN UINT16_C(240)
#define REAPER_HYR_MAX_PROFILE_KNOCKBACK_Q16 INT32_C(1048576)

static uint64_t integer_sqrt(uint64_t value) {
    uint64_t result = 0u;
    uint64_t bit = UINT64_C(1) << 62u;

    while (bit > value) {
        bit >>= 2u;
    }

    while (bit != 0u) {
        if (value >= result + bit) {
            value -= result + bit;
            result = (result >> 1u) + bit;
        } else {
            result >>= 1u;
        }
        bit >>= 2u;
    }

    return result;
}

static int valid_handle(const ReaperHyrEntityHandle *handle) {
    return handle != NULL &&
           handle->slot <= REAPER_HYR_MAX_ENTITY_SLOT &&
           handle->generation != 0u;
}

static int same_handle(
    const ReaperHyrEntityHandle *first,
    const ReaperHyrEntityHandle *second
) {
    return first->slot == second->slot &&
           first->generation == second->generation;
}

static int valid_position(const ReaperHyrVec2 *position) {
    return position != NULL &&
           position->x_q16 >= -REAPER_HYR_WORLD_LIMIT_Q16 &&
           position->x_q16 <= REAPER_HYR_WORLD_LIMIT_Q16 &&
           position->y_q16 >= -REAPER_HYR_WORLD_LIMIT_Q16 &&
           position->y_q16 <= REAPER_HYR_WORLD_LIMIT_Q16;
}

static int valid_facing(const ReaperHyrVec2 *facing) {
    int64_t x;
    int64_t y;
    int64_t length_squared;
    const int64_t one_squared =
        (int64_t)REAPER_HYR_Q16_ONE * (int64_t)REAPER_HYR_Q16_ONE;

    if (facing == NULL) {
        return 0;
    }

    x = (int64_t)facing->x_q16;
    y = (int64_t)facing->y_q16;
    length_squared = x * x + y * y;

    return x >= -REAPER_HYR_Q16_ONE && x <= REAPER_HYR_Q16_ONE &&
           y >= -REAPER_HYR_Q16_ONE && y <= REAPER_HYR_Q16_ONE &&
           length_squared >= (one_squared * 3) / 4 &&
           length_squared <= (one_squared * 5) / 4;
}

static int valid_flag(uint8_t value) {
    return value <= 1u;
}

static int valid_memory(const ReaperHyrCombatMemory *memory) {
    return memory != NULL &&
           memory->repeated_backstep <= REAPER_HYR_MAX_STREAK &&
           memory->repeated_dodge_left <= REAPER_HYR_MAX_STREAK &&
           memory->repeated_dodge_right <= REAPER_HYR_MAX_STREAK &&
           memory->repeated_block <= REAPER_HYR_MAX_STREAK &&
           memory->repeated_attack <= REAPER_HYR_MAX_STREAK &&
           memory->last_observed_move < REAPER_HYR_OBSERVED_COUNT;
}

static uint8_t advance_streak(
    uint8_t previous_move,
    uint8_t streak,
    ReaperHyrObservedMove current_move,
    ReaperHyrObservedMove expected_move
) {
    if (current_move != expected_move) {
        return 0u;
    }
    if (previous_move != (uint8_t)expected_move) {
        return 1u;
    }
    return streak < REAPER_HYR_MAX_STREAK
        ? (uint8_t)(streak + 1u)
        : REAPER_HYR_MAX_STREAK;
}

static int valid_frame(const ReaperHyrCombatFrame *frame) {
    if (frame == NULL || frame->world_generation == 0u ||
        !valid_handle(&frame->self) ||
        !valid_handle(&frame->target) ||
        same_handle(&frame->self, &frame->target) ||
        !valid_position(&frame->self_position) ||
        !valid_position(&frame->target_position) ||
        !valid_facing(&frame->self_facing)) {
        return 0;
    }

    if (frame->preferred_attack_range_q16 == 0u ||
        frame->preferred_attack_range_q16 >
            (uint32_t)REAPER_HYR_MAX_ATTACK_REACH_Q16 ||
        frame->ability_range_q16 == 0u ||
        frame->ability_range_q16 >
            (uint32_t)REAPER_HYR_MAX_ABILITY_REACH_Q16 ||
        frame->health_permille > 1000u ||
        frame->stamina_permille > 1000u ||
        frame->special_permille > 1000u ||
        frame->ability_cost_permille > 1000u ||
        frame->threat_ticks_to_impact > 1000u ||
        !valid_flag(frame->target_visible) ||
        !valid_flag(frame->line_of_sight) ||
        !valid_flag(frame->target_vulnerable) ||
        !valid_flag(frame->target_guarding) ||
        !valid_flag(frame->ally_in_attack_lane) ||
        !valid_flag(frame->space_left) ||
        !valid_flag(frame->space_right) ||
        !valid_flag(frame->space_back) ||
        !valid_flag(frame->space_forward) ||
        !valid_flag(frame->can_dodge) ||
        !valid_flag(frame->can_slide) ||
        !valid_flag(frame->can_block) ||
        (unsigned int)frame->incoming_threat >= REAPER_HYR_THREAT_COUNT ||
        (unsigned int)frame->style >= REAPER_HYR_STYLE_COUNT) {
        return 0;
    }

    return 1;
}

static ReaperHyrAction safer_strafe(
    const ReaperHyrCombatFrame *frame,
    const ReaperHyrCombatMemory *memory,
    int dodge
) {
    const int left = frame->space_left != 0u;
    const int right = frame->space_right != 0u;

    if (left && right) {
        if (memory->repeated_dodge_left < memory->repeated_dodge_right) {
            return dodge ? REAPER_HYR_ACTION_DODGE_LEFT
                         : REAPER_HYR_ACTION_STRAFE_LEFT;
        }
        if (memory->repeated_dodge_right < memory->repeated_dodge_left) {
            return dodge ? REAPER_HYR_ACTION_DODGE_RIGHT
                         : REAPER_HYR_ACTION_STRAFE_RIGHT;
        }
        return dodge ? REAPER_HYR_ACTION_DODGE_LEFT
                     : REAPER_HYR_ACTION_STRAFE_LEFT;
    }

    if (left) {
        return dodge ? REAPER_HYR_ACTION_DODGE_LEFT
                     : REAPER_HYR_ACTION_STRAFE_LEFT;
    }
    if (right) {
        return dodge ? REAPER_HYR_ACTION_DODGE_RIGHT
                     : REAPER_HYR_ACTION_STRAFE_RIGHT;
    }

    return REAPER_HYR_ACTION_WAIT;
}

static void set_decision(
    const ReaperHyrCombatFrame *frame,
    int32_t distance_q16,
    ReaperHyrAction action,
    ReaperHyrDecisionReason reason,
    uint16_t score,
    uint16_t confidence,
    ReaperHyrDecision *decision
) {
    decision->action = action;
    decision->reason = reason;
    decision->utility_score = score;
    decision->confidence_permille = confidence;
    decision->distance_q16 = distance_q16;
    decision->world_generation = frame->world_generation;
    decision->evaluated_tick = frame->tick;
}

ReaperHyrStatus reaper_hyr_distance_q16(
    const ReaperHyrVec2 *first,
    const ReaperHyrVec2 *second,
    int32_t *distance_q16
) {
    int64_t dx;
    int64_t dy;
    uint64_t squared;
    uint64_t distance;

    if (first == NULL || second == NULL || distance_q16 == NULL ||
        !valid_position(first) || !valid_position(second)) {
        return REAPER_HYR_INVALID_ARGUMENT;
    }

    dx = (int64_t)first->x_q16 - (int64_t)second->x_q16;
    dy = (int64_t)first->y_q16 - (int64_t)second->y_q16;
    squared = (uint64_t)(dx * dx) + (uint64_t)(dy * dy);
    distance = integer_sqrt(squared);
    if (distance > (uint64_t)INT32_MAX) {
        return REAPER_HYR_OUT_OF_RANGE;
    }

    *distance_q16 = (int32_t)distance;
    return REAPER_HYR_OK;
}

ReaperHyrStatus reaper_hyr_memory_observe(
    ReaperHyrCombatMemory *memory,
    ReaperHyrObservedMove move
) {
    uint8_t previous;

    if (memory == NULL || (unsigned int)move >= REAPER_HYR_OBSERVED_COUNT ||
        !valid_memory(memory)) {
        return REAPER_HYR_INVALID_ARGUMENT;
    }

    previous = memory->last_observed_move;
    memory->repeated_backstep = advance_streak(
        previous, memory->repeated_backstep, move, REAPER_HYR_OBSERVED_BACKSTEP);
    memory->repeated_dodge_left = advance_streak(
        previous, memory->repeated_dodge_left, move, REAPER_HYR_OBSERVED_DODGE_LEFT);
    memory->repeated_dodge_right = advance_streak(
        previous, memory->repeated_dodge_right, move, REAPER_HYR_OBSERVED_DODGE_RIGHT);
    memory->repeated_block = advance_streak(
        previous, memory->repeated_block, move, REAPER_HYR_OBSERVED_BLOCK);
    memory->repeated_attack = advance_streak(
        previous, memory->repeated_attack, move, REAPER_HYR_OBSERVED_ATTACK);
    memory->last_observed_move = (uint8_t)move;
    return REAPER_HYR_OK;
}

ReaperHyrStatus reaper_hyr_combat_decide(
    const ReaperHyrCombatFrame *frame,
    const ReaperHyrCombatMemory *memory,
    ReaperHyrDecision *decision
) {
    int32_t distance_q16;
    ReaperHyrAction action;
    ReaperHyrDecisionReason reason;
    uint16_t score;
    uint16_t confidence;

    if (decision == NULL || !valid_frame(frame) || !valid_memory(memory)) {
        return REAPER_HYR_INVALID_ARGUMENT;
    }

    if (reaper_hyr_distance_q16(
            &frame->self_position, &frame->target_position, &distance_q16) !=
        REAPER_HYR_OK) {
        return REAPER_HYR_OUT_OF_RANGE;
    }

    action = REAPER_HYR_ACTION_WAIT;
    reason = REAPER_HYR_REASON_NO_SAFE_ACTION;
    score = 0u;
    confidence = 1000u;

    if (frame->health_permille == 0u) {
        set_decision(frame, distance_q16, action, REAPER_HYR_REASON_DEFEATED,
                     score, confidence, decision);
        return REAPER_HYR_OK;
    }

    if (frame->target_visible == 0u || frame->line_of_sight == 0u) {
        if (frame->space_forward != 0u) {
            action = REAPER_HYR_ACTION_APPROACH;
        } else {
            action = safer_strafe(frame, memory, 0);
            if (action == REAPER_HYR_ACTION_WAIT && frame->space_back != 0u) {
                action = REAPER_HYR_ACTION_BACKSTEP;
            }
        }
        reason = REAPER_HYR_REASON_NO_LINE_OF_SIGHT;
        score = 700u;
        confidence = 850u;
        set_decision(frame, distance_q16, action, reason, score, confidence, decision);
        return REAPER_HYR_OK;
    }

    if (frame->incoming_threat != REAPER_HYR_THREAT_NONE &&
        frame->threat_ticks_to_impact <= REAPER_HYR_IMPACT_WINDOW_TICKS) {
        if (frame->incoming_threat == REAPER_HYR_THREAT_HIGH &&
            frame->can_slide != 0u &&
            frame->space_forward != 0u &&
            frame->stamina_permille >= REAPER_HYR_SLIDE_STAMINA_PERMILLE) {
            action = REAPER_HYR_ACTION_SLIDE;
            score = 960u;
        } else if ((frame->incoming_threat == REAPER_HYR_THREAT_AREA ||
                    frame->incoming_threat == REAPER_HYR_THREAT_SWEEP) &&
                   frame->space_back != 0u) {
            action = REAPER_HYR_ACTION_BACKSTEP;
            score = 910u;
        } else {
            const int can_dodge = frame->can_dodge != 0u &&
                frame->stamina_permille >= REAPER_HYR_DODGE_STAMINA_PERMILLE;
            action = safer_strafe(frame, memory, can_dodge);
            if (action != REAPER_HYR_ACTION_WAIT) {
                score = can_dodge ? 920u : 760u;
            } else if (frame->space_back != 0u) {
                action = REAPER_HYR_ACTION_BACKSTEP;
                score = 820u;
            } else if (frame->can_block != 0u &&
                       frame->stamina_permille >= 50u) {
                action = REAPER_HYR_ACTION_BLOCK;
                score = 800u;
            }
        }

        reason = REAPER_HYR_REASON_EVADE_TELEGRAPH;
        confidence = action == REAPER_HYR_ACTION_WAIT ? 650u : 950u;
        set_decision(frame, distance_q16, action, reason, score, confidence, decision);
        return REAPER_HYR_OK;
    }

    if (frame->ally_in_attack_lane != 0u) {
        action = safer_strafe(frame, memory, 0);
        if (action == REAPER_HYR_ACTION_WAIT && frame->space_back != 0u) {
            action = REAPER_HYR_ACTION_BACKSTEP;
        }
        reason = REAPER_HYR_REASON_ALLY_CLEARANCE;
        score = action == REAPER_HYR_ACTION_WAIT ? 0u : 880u;
        confidence = 900u;
        set_decision(frame, distance_q16, action, reason, score, confidence, decision);
        return REAPER_HYR_OK;
    }

    if (frame->target_recovery_ticks > 0u) {
        if (frame->target_vulnerable != 0u &&
            frame->ability_cooldown_ticks == 0u &&
            frame->special_permille >= frame->ability_cost_permille &&
            distance_q16 <= (int32_t)frame->ability_range_q16) {
            action = REAPER_HYR_ACTION_ABILITY;
            reason = REAPER_HYR_REASON_COUNTER_RECOVERY;
            score = 990u;
            confidence = 980u;
        } else if (distance_q16 <= (int32_t)frame->preferred_attack_range_q16 &&
                   frame->stamina_permille >= REAPER_HYR_LIGHT_ATTACK_STAMINA_PERMILLE) {
            action = frame->target_recovery_ticks >= 4u &&
                     frame->stamina_permille >=
                         REAPER_HYR_HEAVY_ATTACK_STAMINA_PERMILLE
                ? REAPER_HYR_ACTION_ATTACK_HEAVY
                : REAPER_HYR_ACTION_ATTACK_LIGHT;
            reason = REAPER_HYR_REASON_COUNTER_RECOVERY;
            score = action == REAPER_HYR_ACTION_ATTACK_HEAVY ? 940u : 880u;
            confidence = 950u;
        } else {
            action = frame->space_forward != 0u
                ? REAPER_HYR_ACTION_APPROACH
                : REAPER_HYR_ACTION_WAIT;
            reason = REAPER_HYR_REASON_CLOSE_DISTANCE;
            score = action == REAPER_HYR_ACTION_APPROACH ? 720u : 0u;
            confidence = 820u;
        }
        set_decision(frame, distance_q16, action, reason, score, confidence, decision);
        return REAPER_HYR_OK;
    }

    if (distance_q16 > (int32_t)frame->preferred_attack_range_q16) {
        if (memory->repeated_backstep >= 2u &&
            frame->style == REAPER_HYR_STYLE_AGGRESSOR &&
            frame->can_slide != 0u &&
            frame->space_forward != 0u &&
            frame->stamina_permille >= REAPER_HYR_SLIDE_STAMINA_PERMILLE) {
            action = REAPER_HYR_ACTION_SLIDE;
            reason = REAPER_HYR_REASON_ANTI_REPEAT;
            score = 850u;
            confidence = 880u;
        } else {
            action = frame->space_forward != 0u
                ? REAPER_HYR_ACTION_APPROACH
                : safer_strafe(frame, memory, 0);
            reason = REAPER_HYR_REASON_CLOSE_DISTANCE;
            score = action == REAPER_HYR_ACTION_APPROACH ? 760u : 620u;
            confidence = 850u;
        }
        set_decision(frame, distance_q16, action, reason, score, confidence, decision);
        return REAPER_HYR_OK;
    }

    if (frame->stamina_permille <= REAPER_HYR_LOW_STAMINA_PERMILLE) {
        if (frame->can_block != 0u) {
            action = REAPER_HYR_ACTION_BLOCK;
        } else if (frame->space_back != 0u) {
            action = REAPER_HYR_ACTION_BACKSTEP;
        } else {
            action = REAPER_HYR_ACTION_WAIT;
        }
        set_decision(frame, distance_q16, action,
                     REAPER_HYR_REASON_RESOURCE_PRESERVATION,
                     action == REAPER_HYR_ACTION_WAIT ? 0u : 780u,
                     900u, decision);
        return REAPER_HYR_OK;
    }

    if (frame->target_guarding != 0u && memory->repeated_block >= 2u &&
        frame->style != REAPER_HYR_STYLE_BREAKER) {
        set_decision(frame, distance_q16, REAPER_HYR_ACTION_FEINT,
                     REAPER_HYR_REASON_ANTI_REPEAT, 860u, 900u, decision);
        return REAPER_HYR_OK;
    }

    if (frame->style == REAPER_HYR_STYLE_DUELIST &&
        memory->repeated_attack >= 2u) {
        set_decision(frame, distance_q16, REAPER_HYR_ACTION_FEINT,
                     REAPER_HYR_REASON_ANTI_REPEAT, 820u, 870u, decision);
        return REAPER_HYR_OK;
    }

    if (frame->style == REAPER_HYR_STYLE_BREAKER &&
        frame->target_vulnerable != 0u &&
        frame->ability_cooldown_ticks == 0u &&
        frame->special_permille >= frame->ability_cost_permille &&
        distance_q16 <= (int32_t)frame->ability_range_q16) {
        action = REAPER_HYR_ACTION_ABILITY;
        score = 930u;
    } else if (frame->style == REAPER_HYR_STYLE_AGGRESSOR &&
               frame->stamina_permille >= 650u) {
        action = REAPER_HYR_ACTION_ATTACK_HEAVY;
        score = 880u;
    } else if (frame->style == REAPER_HYR_STYLE_BREAKER &&
               frame->stamina_permille >= 500u) {
        action = REAPER_HYR_ACTION_ATTACK_HEAVY;
        score = 840u;
    } else {
        action = REAPER_HYR_ACTION_ATTACK_LIGHT;
        score = 800u;
    }

    set_decision(frame, distance_q16, action,
                 REAPER_HYR_REASON_NO_THREAT, score, 900u, decision);
    return REAPER_HYR_OK;
}

static int valid_attack_profile(const ReaperHyrAttackProfile *profile) {
    return profile != NULL &&
           profile->windup_ticks >= 1u && profile->windup_ticks <= 120u &&
           profile->active_ticks >= 1u && profile->active_ticks <= 60u &&
           profile->recovery_ticks >= 1u && profile->recovery_ticks <= 240u &&
           profile->cancel_window_ticks <= profile->windup_ticks &&
           profile->damage_permille >= 1u &&
           profile->damage_permille <= 1000u &&
           profile->stamina_cost_permille <= 1000u &&
           profile->hitstun_ticks <= REAPER_HYR_MAX_PROFILE_HITSTUN &&
           profile->knockback_q16 <=
               (uint32_t)REAPER_HYR_MAX_PROFILE_KNOCKBACK_Q16;
}

ReaperHyrStatus reaper_hyr_attack_phase(
    const ReaperHyrAttackProfile *profile,
    uint64_t start_tick,
    uint64_t current_tick,
    ReaperHyrAttackPhase *phase
) {
    uint64_t elapsed;
    uint64_t active_end;
    uint64_t recovery_end;

    if (phase == NULL || !valid_attack_profile(profile)) {
        return REAPER_HYR_INVALID_ARGUMENT;
    }
    if (current_tick < start_tick) {
        return REAPER_HYR_OUT_OF_RANGE;
    }

    elapsed = current_tick - start_tick;
    if (elapsed < profile->windup_ticks) {
        *phase = REAPER_HYR_PHASE_WINDUP;
        return REAPER_HYR_OK;
    }

    active_end = (uint64_t)profile->windup_ticks + profile->active_ticks;
    if (elapsed < active_end) {
        *phase = REAPER_HYR_PHASE_ACTIVE;
        return REAPER_HYR_OK;
    }

    recovery_end = active_end + profile->recovery_ticks;
    *phase = elapsed < recovery_end
        ? REAPER_HYR_PHASE_RECOVERY
        : REAPER_HYR_PHASE_IDLE;
    return REAPER_HYR_OK;
}

ReaperHyrStatus reaper_hyr_cancel_admissible(
    const ReaperHyrAttackProfile *profile,
    uint64_t start_tick,
    uint64_t current_tick,
    int *admissible
) {
    uint64_t elapsed;

    if (admissible == NULL || !valid_attack_profile(profile)) {
        return REAPER_HYR_INVALID_ARGUMENT;
    }
    if (current_tick < start_tick) {
        return REAPER_HYR_OUT_OF_RANGE;
    }

    elapsed = current_tick - start_tick;
    *admissible = profile->cancel_window_ticks > 0u &&
                  elapsed < profile->cancel_window_ticks &&
                  elapsed < profile->windup_ticks;
    return REAPER_HYR_OK;
}

ReaperHyrStatus reaper_hyr_resolve_contact(
    const ReaperHyrAttackProfile *profile,
    const ReaperHyrAttackInstance *attack,
    const ReaperHyrContactEvidence *contact,
    uint64_t current_world_generation,
    ReaperHyrContactResolution *resolution
) {
    ReaperHyrAttackPhase phase;
    ReaperHyrContactResolution result;
    ReaperHyrStatus status;
    uint32_t damage;

    if (!valid_attack_profile(profile) || attack == NULL ||
        contact == NULL || resolution == NULL ||
        current_world_generation == 0u ||
        !valid_handle(&attack->attacker) ||
        !valid_handle(&attack->target) ||
        same_handle(&attack->attacker, &attack->target) ||
        !valid_handle(&contact->attacker) ||
        !valid_handle(&contact->target) ||
        (unsigned int)contact->kind >= REAPER_HYR_CONTACT_KIND_COUNT ||
        !valid_flag(contact->physics_confirmed) ||
        !valid_flag(contact->same_team) ||
        !valid_flag(contact->target_vulnerable) ||
        attack->sequence == 0u ||
        contact->attack_sequence == 0u ||
        attack->world_generation == 0u ||
        contact->world_generation == 0u) {
        return REAPER_HYR_INVALID_ARGUMENT;
    }

    if (contact->physics_confirmed == 0u) {
        return REAPER_HYR_UNCONFIRMED_CONTACT;
    }
    if (contact->same_team != 0u) {
        return REAPER_HYR_FRIENDLY_FIRE;
    }
    if (attack->world_generation != current_world_generation ||
        contact->world_generation != current_world_generation) {
        return REAPER_HYR_STALE_HANDLE;
    }
    if (!same_handle(&attack->attacker, &contact->attacker) ||
        !same_handle(&attack->target, &contact->target) ||
        attack->sequence != contact->attack_sequence) {
        return REAPER_HYR_SEQUENCE_MISMATCH;
    }

    status = reaper_hyr_attack_phase(
        profile, attack->start_tick, contact->tick, &phase);
    if (status != REAPER_HYR_OK) {
        return status;
    }
    if (phase != REAPER_HYR_PHASE_ACTIVE) {
        return REAPER_HYR_CONTACT_NOT_ACTIVE;
    }

    result.outcome = REAPER_HYR_OUTCOME_CLEAN_HIT;
    result.target_damage_permille = profile->damage_permille;
    result.target_stamina_damage_permille = 0u;
    result.target_hitstun_ticks = profile->hitstun_ticks;
    result.attacker_hitstun_ticks = 0u;
    result.knockback_q16 = profile->knockback_q16;

    if (contact->kind == REAPER_HYR_CONTACT_BLOCKED) {
        result.outcome = REAPER_HYR_OUTCOME_BLOCKED;
        result.target_damage_permille = 0u;
        result.target_stamina_damage_permille =
            (uint16_t)(profile->damage_permille / 2u + 1u);
        result.target_hitstun_ticks = 0u;
        result.knockback_q16 = 0u;
    } else if (contact->kind == REAPER_HYR_CONTACT_PARRIED) {
        result.outcome = REAPER_HYR_OUTCOME_PARRIED;
        result.target_damage_permille = 0u;
        result.target_stamina_damage_permille = 0u;
        result.target_hitstun_ticks = 0u;
        result.attacker_hitstun_ticks =
            profile->recovery_ticks < 60u ? profile->recovery_ticks : 60u;
        result.knockback_q16 = 0u;
    } else if (contact->kind == REAPER_HYR_CONTACT_ARMORED) {
        result.outcome = REAPER_HYR_OUTCOME_ARMORED;
        result.target_damage_permille = profile->damage_permille / 2u;
        result.target_stamina_damage_permille =
            profile->damage_permille / 4u;
        result.target_hitstun_ticks = profile->hitstun_ticks / 2u;
        result.knockback_q16 = profile->knockback_q16 / 2u;
    } else if (contact->target_vulnerable != 0u) {
        damage = ((uint32_t)profile->damage_permille * 1250u) / 1000u;
        result.target_damage_permille =
            (uint16_t)(damage > 1000u ? 1000u : damage);
    }

    *resolution = result;
    return REAPER_HYR_OK;
}
