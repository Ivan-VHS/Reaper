#include "reaper/hope_you_rise_combat.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static ReaperHyrCombatFrame make_frame(void) {
    ReaperHyrCombatFrame frame;
    memset(&frame, 0, sizeof(frame));
    frame.world_generation = 1u;
    frame.tick = 100u;
    frame.self.slot = 1u;
    frame.self.generation = 1u;
    frame.target.slot = 2u;
    frame.target.generation = 1u;
    frame.target_position.x_q16 = REAPER_HYR_Q16_ONE;
    frame.self_facing.x_q16 = REAPER_HYR_Q16_ONE;
    frame.preferred_attack_range_q16 = 2u * (uint32_t)REAPER_HYR_Q16_ONE;
    frame.ability_range_q16 = 4u * (uint32_t)REAPER_HYR_Q16_ONE;
    frame.health_permille = 1000u;
    frame.stamina_permille = 1000u;
    frame.special_permille = 1000u;
    frame.ability_cost_permille = 300u;
    frame.target_visible = 1u;
    frame.line_of_sight = 1u;
    frame.target_vulnerable = 1u;
    frame.space_left = 1u;
    frame.space_right = 1u;
    frame.space_back = 1u;
    frame.space_forward = 1u;
    frame.can_dodge = 1u;
    frame.can_slide = 1u;
    frame.can_block = 1u;
    frame.incoming_threat = REAPER_HYR_THREAT_NONE;
    frame.style = REAPER_HYR_STYLE_AGGRESSOR;
    return frame;
}

static ReaperHyrAttackProfile make_attack_profile(void) {
    ReaperHyrAttackProfile profile = {
        3u, 2u, 5u, 2u, 400u, 120u, 18u,
        (uint32_t)REAPER_HYR_Q16_ONE
    };
    return profile;
}

static ReaperHyrContactEvidence make_contact(uint64_t tick) {
    ReaperHyrContactEvidence contact;
    memset(&contact, 0, sizeof(contact));
    contact.attacker.slot = 1u;
    contact.attacker.generation = 1u;
    contact.target.slot = 2u;
    contact.target.generation = 1u;
    contact.attack_sequence = 7u;
    contact.tick = tick;
    contact.world_generation = 1u;
    contact.physics_confirmed = 1u;
    contact.target_vulnerable = 1u;
    contact.kind = REAPER_HYR_CONTACT_CLEAN;
    return contact;
}

static void test_continuous_distance(void) {
    ReaperHyrVec2 first = {0, 0};
    ReaperHyrVec2 second = {
        3 * REAPER_HYR_Q16_ONE,
        4 * REAPER_HYR_Q16_ONE
    };
    int32_t distance = -1;

    assert(reaper_hyr_distance_q16(&first, &second, &distance) == REAPER_HYR_OK);
    assert(distance == 5 * REAPER_HYR_Q16_ONE);
    second.x_q16 = REAPER_HYR_WORLD_LIMIT_Q16 + 1;
    assert(reaper_hyr_distance_q16(&first, &second, &distance) ==
           REAPER_HYR_INVALID_ARGUMENT);
    assert(distance == 5 * REAPER_HYR_Q16_ONE);
}

static void test_online_decision_branches(void) {
    ReaperHyrCombatFrame frame = make_frame();
    ReaperHyrCombatMemory memory = {0};
    ReaperHyrDecision decision;

    assert(reaper_hyr_combat_decide(&frame, &memory, &decision) == REAPER_HYR_OK);
    assert(decision.action == REAPER_HYR_ACTION_ATTACK_HEAVY);
    assert(decision.evaluated_tick == frame.tick);
    assert(decision.distance_q16 == REAPER_HYR_Q16_ONE);

    frame.incoming_threat = REAPER_HYR_THREAT_HIGH;
    frame.threat_ticks_to_impact = 1u;
    assert(reaper_hyr_combat_decide(&frame, &memory, &decision) == REAPER_HYR_OK);
    assert(decision.action == REAPER_HYR_ACTION_SLIDE);
    assert(decision.reason == REAPER_HYR_REASON_EVADE_TELEGRAPH);

    frame.can_slide = 0u;
    frame.space_left = 0u;
    assert(reaper_hyr_combat_decide(&frame, &memory, &decision) == REAPER_HYR_OK);
    assert(decision.action == REAPER_HYR_ACTION_DODGE_RIGHT);

    frame.space_right = 0u;
    frame.space_back = 0u;
    frame.can_block = 1u;
    assert(reaper_hyr_combat_decide(&frame, &memory, &decision) == REAPER_HYR_OK);
    assert(decision.action == REAPER_HYR_ACTION_BLOCK);

    frame.incoming_threat = REAPER_HYR_THREAT_NONE;
    frame.threat_ticks_to_impact = 0u;
    frame.target_recovery_ticks = 6u;
    frame.target_vulnerable = 1u;
    frame.special_permille = 500u;
    frame.ability_cooldown_ticks = 0u;
    assert(reaper_hyr_combat_decide(&frame, &memory, &decision) == REAPER_HYR_OK);
    assert(decision.action == REAPER_HYR_ACTION_ABILITY);

    frame.ally_in_attack_lane = 1u;
    frame.space_left = 1u;
    frame.target_recovery_ticks = 0u;
    assert(reaper_hyr_combat_decide(&frame, &memory, &decision) == REAPER_HYR_OK);
    assert(decision.action == REAPER_HYR_ACTION_STRAFE_LEFT);
    assert(decision.reason == REAPER_HYR_REASON_ALLY_CLEARANCE);

    frame.ally_in_attack_lane = 0u;
    frame.target_position.x_q16 = 8 * REAPER_HYR_Q16_ONE;
    frame.preferred_attack_range_q16 = 2u * (uint32_t)REAPER_HYR_Q16_ONE;
    assert(reaper_hyr_combat_decide(&frame, &memory, &decision) == REAPER_HYR_OK);
    assert(decision.action == REAPER_HYR_ACTION_APPROACH);

    memory.repeated_backstep = 2u;
    frame.style = REAPER_HYR_STYLE_AGGRESSOR;
    frame.can_slide = 1u;
    frame.space_forward = 1u;
    frame.stamina_permille = 800u;
    assert(reaper_hyr_combat_decide(&frame, &memory, &decision) == REAPER_HYR_OK);
    assert(decision.action == REAPER_HYR_ACTION_SLIDE);
    assert(decision.reason == REAPER_HYR_REASON_ANTI_REPEAT);

    frame.target_visible = 0u;
    assert(reaper_hyr_combat_decide(&frame, &memory, &decision) == REAPER_HYR_OK);
    assert(decision.action == REAPER_HYR_ACTION_APPROACH);
    assert(decision.reason == REAPER_HYR_REASON_NO_LINE_OF_SIGHT);

    frame.target_visible = 1u;
    frame.target_position.x_q16 = REAPER_HYR_Q16_ONE;
    frame.target_guarding = 1u;
    frame.style = REAPER_HYR_STYLE_DUELIST;
    memory.repeated_block = 2u;
    assert(reaper_hyr_combat_decide(&frame, &memory, &decision) == REAPER_HYR_OK);
    assert(decision.action == REAPER_HYR_ACTION_FEINT);
}

static void test_memory_streaks_and_validation(void) {
    ReaperHyrCombatMemory memory = {0};

    assert(reaper_hyr_memory_observe(&memory, REAPER_HYR_OBSERVED_BACKSTEP) ==
           REAPER_HYR_OK);
    assert(memory.repeated_backstep == 1u);
    assert(reaper_hyr_memory_observe(&memory, REAPER_HYR_OBSERVED_BACKSTEP) ==
           REAPER_HYR_OK);
    assert(memory.repeated_backstep == 2u);
    assert(reaper_hyr_memory_observe(&memory, REAPER_HYR_OBSERVED_BACKSTEP) ==
           REAPER_HYR_OK);
    assert(memory.repeated_backstep == 3u);
    assert(reaper_hyr_memory_observe(&memory, REAPER_HYR_OBSERVED_BLOCK) ==
           REAPER_HYR_OK);
    assert(memory.repeated_backstep == 0u);
    assert(memory.repeated_block == 1u);
    assert(reaper_hyr_memory_observe(&memory, REAPER_HYR_OBSERVED_COUNT) ==
           REAPER_HYR_INVALID_ARGUMENT);

    memory.repeated_block = 99u;
    assert(reaper_hyr_memory_observe(&memory, REAPER_HYR_OBSERVED_BLOCK) ==
           REAPER_HYR_INVALID_ARGUMENT);

    memset(&memory, 0, sizeof(memory));
    for (unsigned int index = 0u; index < 8u; ++index) {
        assert(reaper_hyr_memory_observe(&memory, REAPER_HYR_OBSERVED_BACKSTEP) ==
               REAPER_HYR_OK);
    }
    assert(memory.repeated_backstep == 4u);
}

static void test_attack_timing_and_cancel(void) {
    ReaperHyrAttackProfile profile = make_attack_profile();
    ReaperHyrAttackPhase phase = REAPER_HYR_PHASE_IDLE;
    int admissible = -1;

    assert(reaper_hyr_attack_phase(&profile, 100u, 100u, &phase) == REAPER_HYR_OK);
    assert(phase == REAPER_HYR_PHASE_WINDUP);
    assert(reaper_hyr_attack_phase(&profile, 100u, 102u, &phase) == REAPER_HYR_OK);
    assert(phase == REAPER_HYR_PHASE_WINDUP);
    assert(reaper_hyr_attack_phase(&profile, 100u, 103u, &phase) == REAPER_HYR_OK);
    assert(phase == REAPER_HYR_PHASE_ACTIVE);
    assert(reaper_hyr_attack_phase(&profile, 100u, 104u, &phase) == REAPER_HYR_OK);
    assert(phase == REAPER_HYR_PHASE_ACTIVE);
    assert(reaper_hyr_attack_phase(&profile, 100u, 105u, &phase) == REAPER_HYR_OK);
    assert(phase == REAPER_HYR_PHASE_RECOVERY);
    assert(reaper_hyr_attack_phase(&profile, 100u, 109u, &phase) == REAPER_HYR_OK);
    assert(phase == REAPER_HYR_PHASE_RECOVERY);
    assert(reaper_hyr_attack_phase(&profile, 100u, 110u, &phase) == REAPER_HYR_OK);
    assert(phase == REAPER_HYR_PHASE_IDLE);
    assert(reaper_hyr_attack_phase(&profile, 101u, 100u, &phase) ==
           REAPER_HYR_OUT_OF_RANGE);

    assert(reaper_hyr_cancel_admissible(&profile, 100u, 100u, &admissible) ==
           REAPER_HYR_OK);
    assert(admissible == 1);
    assert(reaper_hyr_cancel_admissible(&profile, 100u, 101u, &admissible) ==
           REAPER_HYR_OK);
    assert(admissible == 1);
    assert(reaper_hyr_cancel_admissible(&profile, 100u, 102u, &admissible) ==
           REAPER_HYR_OK);
    assert(admissible == 0);

    profile.cancel_window_ticks = (uint16_t)(profile.windup_ticks + 1u);
    assert(reaper_hyr_attack_phase(&profile, 100u, 100u, &phase) ==
           REAPER_HYR_INVALID_ARGUMENT);
}

static void test_contact_adjudication(void) {
    ReaperHyrAttackProfile profile = make_attack_profile();
    ReaperHyrAttackInstance attack;
    ReaperHyrContactEvidence contact = make_contact(103u);
    ReaperHyrContactResolution resolution;

    memset(&attack, 0, sizeof(attack));
    attack.attacker.slot = 1u;
    attack.attacker.generation = 1u;
    attack.target.slot = 2u;
    attack.target.generation = 1u;
    attack.sequence = 7u;
    attack.start_tick = 100u;
    attack.world_generation = 1u;
    memset(&resolution, 0xA5, sizeof(resolution));

    assert(reaper_hyr_resolve_contact(&profile, &attack, &contact, 1u, &resolution) ==
           REAPER_HYR_OK);
    assert(resolution.outcome == REAPER_HYR_OUTCOME_CLEAN_HIT);
    assert(resolution.target_damage_permille == 500u);
    assert(resolution.target_hitstun_ticks == profile.hitstun_ticks);
    assert(resolution.knockback_q16 == profile.knockback_q16);

    contact.target_vulnerable = 0u;
    contact.kind = REAPER_HYR_CONTACT_BLOCKED;
    assert(reaper_hyr_resolve_contact(&profile, &attack, &contact, 1u, &resolution) ==
           REAPER_HYR_OK);
    assert(resolution.outcome == REAPER_HYR_OUTCOME_BLOCKED);
    assert(resolution.target_damage_permille == 0u);
    assert(resolution.target_stamina_damage_permille > 0u);

    contact.kind = REAPER_HYR_CONTACT_PARRIED;
    assert(reaper_hyr_resolve_contact(&profile, &attack, &contact, 1u, &resolution) ==
           REAPER_HYR_OK);
    assert(resolution.outcome == REAPER_HYR_OUTCOME_PARRIED);
    assert(resolution.attacker_hitstun_ticks == profile.recovery_ticks);

    contact.kind = REAPER_HYR_CONTACT_ARMORED;
    assert(reaper_hyr_resolve_contact(&profile, &attack, &contact, 1u, &resolution) ==
           REAPER_HYR_OK);
    assert(resolution.outcome == REAPER_HYR_OUTCOME_ARMORED);
    assert(resolution.target_damage_permille == profile.damage_permille / 2u);

    contact.kind = REAPER_HYR_CONTACT_CLEAN;
    contact.tick = 102u;
    assert(reaper_hyr_resolve_contact(&profile, &attack, &contact, 1u, &resolution) ==
           REAPER_HYR_CONTACT_NOT_ACTIVE);
    contact.tick = 110u;
    assert(reaper_hyr_resolve_contact(&profile, &attack, &contact, 1u, &resolution) ==
           REAPER_HYR_CONTACT_NOT_ACTIVE);

    contact.tick = 103u;
    contact.world_generation = 2u;
    assert(reaper_hyr_resolve_contact(&profile, &attack, &contact, 1u, &resolution) ==
           REAPER_HYR_STALE_HANDLE);
    contact.world_generation = 1u;
    contact.attack_sequence = 8u;
    assert(reaper_hyr_resolve_contact(&profile, &attack, &contact, 1u, &resolution) ==
           REAPER_HYR_SEQUENCE_MISMATCH);
    contact.attack_sequence = 7u;
    contact.physics_confirmed = 0u;
    assert(reaper_hyr_resolve_contact(&profile, &attack, &contact, 1u, &resolution) ==
           REAPER_HYR_UNCONFIRMED_CONTACT);
    contact.physics_confirmed = 1u;
    contact.same_team = 1u;
    assert(reaper_hyr_resolve_contact(&profile, &attack, &contact, 1u, &resolution) ==
           REAPER_HYR_FRIENDLY_FIRE);
}

static void test_decision_is_deterministic_and_rejects_bad_frame(void) {
    ReaperHyrCombatFrame frame = make_frame();
    ReaperHyrCombatMemory memory = {0};
    ReaperHyrDecision first;
    ReaperHyrDecision second;

    assert(reaper_hyr_combat_decide(&frame, &memory, &first) == REAPER_HYR_OK);
    assert(reaper_hyr_combat_decide(&frame, &memory, &second) == REAPER_HYR_OK);
    assert(first.action == second.action);
    assert(first.reason == second.reason);
    assert(first.utility_score == second.utility_score);
    assert(first.confidence_permille == second.confidence_permille);
    assert(first.distance_q16 == second.distance_q16);
    assert(first.world_generation == second.world_generation);
    assert(first.evaluated_tick == second.evaluated_tick);

    frame.world_generation = 0u;
    memset(&first, 0x5A, sizeof(first));
    second = first;
    assert(reaper_hyr_combat_decide(&frame, &memory, &first) ==
           REAPER_HYR_INVALID_ARGUMENT);
    assert(memcmp(&first, &second, sizeof(first)) == 0);
}

int main(void) {
    test_continuous_distance();
    test_online_decision_branches();
    test_memory_streaks_and_validation();
    test_attack_timing_and_cancel();
    test_contact_adjudication();
    test_decision_is_deterministic_and_rejects_bad_frame();

    puts("HopeYouRise real-time combat tests passed.");
    return 0;
}
