#include "reaper/hope_you_rise_combat.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static int32_t q16(int32_t value) {
    int32_t result = 0;
    assert(hyr_combat_q16_from_integer(value, &result));
    return result;
}

static HyrCombatConfig make_config(void) {
    HyrCombatConfig config;
    config.tick_rate_hz = 60u;
    config.max_fighters = 8u;
    config.arena.minimum.x = q16(-5);
    config.arena.minimum.y = q16(-5);
    config.arena.maximum.x = q16(5);
    config.arena.maximum.y = q16(5);
    return config;
}

static HyrCombatHandle spawn_fighter(HyrCombatWorld *world, int32_t x, int32_t y,
                                     uint8_t faction, HyrCombatFacing facing,
                                     HyrCombatControl control) {
    HyrCombatHandle handle;
    HyrCombatVec2 position = { q16(x), q16(y) };
    assert(hyr_combat_spawn(world, position, q16(1) / 4, faction, facing, control, &handle) == HYR_COMBAT_OK);
    return handle;
}

static HyrCombatFighterView fighter_view(const HyrCombatWorld *world, HyrCombatHandle handle) {
    HyrCombatFighterView view;
    memset(&view, 0, sizeof(view));
    assert(hyr_combat_get_fighter(world, handle, &view) == HYR_COMBAT_OK);
    return view;
}

static void test_input_validation_and_generation(void) {
    HyrCombatWorld world;
    HyrCombatConfig config = make_config();
    HyrCombatHandle first;
    HyrCombatHandle replacement;
    HyrCombatFighterView view;
    int32_t converted = 123;

    assert(!hyr_combat_q16_from_integer(40000, &converted));
    assert(converted == 123);
    assert(!hyr_combat_world_init(NULL, &config));
    config.tick_rate_hz = 29u;
    assert(!hyr_combat_world_init(&world, &config));
    config = make_config();
    assert(hyr_combat_world_init(&world, &config));
    assert(hyr_combat_spawn(&world, (HyrCombatVec2){ q16(6), 0 }, q16(1) / 4, 0u,
                            HYR_FACING_E, HYR_CONTROL_PLAYER, &first) == HYR_COMBAT_INVALID_ARGUMENT);
    first = spawn_fighter(&world, -2, 0, 0u, HYR_FACING_E, HYR_CONTROL_PLAYER);
    assert(hyr_combat_despawn(&world, first) == HYR_COMBAT_OK);
    replacement = spawn_fighter(&world, -2, 0, 0u, HYR_FACING_E, HYR_CONTROL_PLAYER);
    assert(replacement.slot == first.slot);
    assert(replacement.generation != first.generation);
    assert(hyr_combat_get_fighter(&world, first, &view) == HYR_COMBAT_STALE_HANDLE);
    assert(hyr_combat_get_fighter(&world, replacement, &view) == HYR_COMBAT_OK);
}

static void test_attack_startup_and_hit_event(void) {
    HyrCombatWorld world;
    HyrCombatConfig config = make_config();
    HyrCombatHandle attacker;
    HyrCombatHandle target;
    HyrCombatFighterView target_view;
    HyrCombatEvent event;
    unsigned int tick;

    assert(hyr_combat_world_init(&world, &config));
    attacker = spawn_fighter(&world, -1, 0, 1u, HYR_FACING_E, HYR_CONTROL_PLAYER);
    target = spawn_fighter(&world, 0, 0, 2u, HYR_FACING_W, HYR_CONTROL_PLAYER);
    assert(hyr_combat_command(&world, attacker, HYR_ACTION_LIGHT_ATTACK, HYR_FACING_E) == HYR_COMBAT_OK);
    for (tick = 0u; tick < 3u; ++tick) assert(hyr_combat_step(&world) == HYR_COMBAT_OK);
    target_view = fighter_view(&world, target);
    assert(target_view.health == HYR_COMBAT_HEALTH_MAX);
    assert(hyr_combat_step(&world) == HYR_COMBAT_OK);
    target_view = fighter_view(&world, target);
    assert(target_view.health < HYR_COMBAT_HEALTH_MAX);
    assert(target_view.stun_ticks > 0u);
    assert(hyr_combat_event_pop(&world, &event));
    assert(event.type == HYR_EVENT_ACTION_STARTED && event.action == HYR_ACTION_LIGHT_ATTACK);
    assert(hyr_combat_event_pop(&world, &event));
    assert(event.type == HYR_EVENT_HIT && event.attacker.slot == attacker.slot && event.target.slot == target.slot);
}

static void test_dodge_uses_motion_and_invulnerability(void) {
    HyrCombatWorld world;
    HyrCombatConfig config = make_config();
    HyrCombatHandle attacker;
    HyrCombatHandle defender;
    HyrCombatFighterView before;
    HyrCombatFighterView after;
    unsigned int tick;

    assert(hyr_combat_world_init(&world, &config));
    attacker = spawn_fighter(&world, -1, 0, 1u, HYR_FACING_E, HYR_CONTROL_PLAYER);
    defender = spawn_fighter(&world, 0, 0, 2u, HYR_FACING_W, HYR_CONTROL_PLAYER);
    before = fighter_view(&world, defender);
    assert(hyr_combat_command(&world, attacker, HYR_ACTION_LIGHT_ATTACK, HYR_FACING_E) == HYR_COMBAT_OK);
    assert(hyr_combat_command(&world, defender, HYR_ACTION_DODGE, HYR_FACING_S) == HYR_COMBAT_OK);
    assert(fighter_view(&world, defender).invulnerability_ticks == 3u);
    for (tick = 0u; tick < 5u; ++tick) assert(hyr_combat_step(&world) == HYR_COMBAT_OK);
    after = fighter_view(&world, defender);
    assert(after.position.y > before.position.y);
    assert(after.health == HYR_COMBAT_HEALTH_MAX);
}

static void test_slide_posture_and_high_attack_window(void) {
    HyrCombatWorld world;
    HyrCombatConfig config = make_config();
    HyrCombatHandle attacker;
    HyrCombatHandle defender;
    HyrCombatFighterView view;
    unsigned int tick;

    assert(hyr_combat_world_init(&world, &config));
    attacker = spawn_fighter(&world, -1, 0, 1u, HYR_FACING_E, HYR_CONTROL_PLAYER);
    defender = spawn_fighter(&world, 0, 0, 2u, HYR_FACING_N, HYR_CONTROL_PLAYER);
    assert(hyr_combat_command(&world, attacker, HYR_ACTION_HEAVY_ATTACK, HYR_FACING_E) == HYR_COMBAT_OK);
    assert(hyr_combat_command(&world, defender, HYR_ACTION_SLIDE, HYR_FACING_N) == HYR_COMBAT_OK);
    view = fighter_view(&world, defender);
    assert(view.posture == HYR_POSTURE_LOW);
    assert(hyr_combat_step(&world) == HYR_COMBAT_OK);
    view = fighter_view(&world, defender);
    assert(view.position.y < 0);
    for (tick = 0u; tick < 9u; ++tick) assert(hyr_combat_step(&world) == HYR_COMBAT_OK);
    view = fighter_view(&world, defender);
    assert(view.health == HYR_COMBAT_HEALTH_MAX);
}

static void test_obstacle_and_arena_bounds(void) {
    HyrCombatWorld world;
    HyrCombatConfig config = make_config();
    HyrCombatBounds obstacle;
    HyrCombatHandle fighter;
    HyrCombatFighterView view;
    unsigned int tick;

    assert(hyr_combat_world_init(&world, &config));
    obstacle.minimum = (HyrCombatVec2){ q16(0), q16(-1) };
    obstacle.maximum = (HyrCombatVec2){ q16(1), q16(1) };
    assert(hyr_combat_add_obstacle(&world, &obstacle) == HYR_COMBAT_OK);
    assert(hyr_combat_add_obstacle(&world, &obstacle) == HYR_COMBAT_OK);
    {
        HyrCombatHandle rejected;
        assert(hyr_combat_spawn(&world, (HyrCombatVec2){ q16(1) / 2, 0 }, q16(1) / 4, 1u,
                                HYR_FACING_E, HYR_CONTROL_PLAYER, &rejected) == HYR_COMBAT_INVALID_ARGUMENT);
    }
    fighter = spawn_fighter(&world, -1, 0, 1u, HYR_FACING_E, HYR_CONTROL_PLAYER);
    assert(hyr_combat_command(&world, fighter, HYR_ACTION_SLIDE, HYR_FACING_E) == HYR_COMBAT_OK);
    for (tick = 0u; tick < 30u; ++tick) assert(hyr_combat_step(&world) == HYR_COMBAT_OK);
    view = fighter_view(&world, fighter);
    assert(view.position.x <= -q16(1) / 4 + 4);
}

static void test_agents_adapt_and_replay_deterministically(void) {
    HyrCombatWorld first_world;
    HyrCombatWorld second_world;
    HyrCombatConfig config = make_config();
    HyrCombatHandle first_agent;
    HyrCombatHandle first_target;
    HyrCombatHandle second_agent;
    HyrCombatHandle second_target;
    HyrCombatFighterView first_view;
    HyrCombatFighterView second_view;
    unsigned int tick;

    assert(hyr_combat_world_init(&first_world, &config));
    assert(hyr_combat_world_init(&second_world, &config));
    first_agent = spawn_fighter(&first_world, -2, 0, 1u, HYR_FACING_E, HYR_CONTROL_AGENT);
    first_target = spawn_fighter(&first_world, 2, 0, 2u, HYR_FACING_W, HYR_CONTROL_AGENT);
    second_agent = spawn_fighter(&second_world, -2, 0, 1u, HYR_FACING_E, HYR_CONTROL_AGENT);
    second_target = spawn_fighter(&second_world, 2, 0, 2u, HYR_FACING_W, HYR_CONTROL_AGENT);
    assert(hyr_combat_step(&first_world) == HYR_COMBAT_OK);
    assert(hyr_combat_step(&second_world) == HYR_COMBAT_OK);
    first_view = fighter_view(&first_world, first_agent);
    assert(first_view.action == HYR_ACTION_SLIDE);
    for (tick = 0u; tick < 59u; ++tick) {
        assert(hyr_combat_step(&first_world) == HYR_COMBAT_OK);
        assert(hyr_combat_step(&second_world) == HYR_COMBAT_OK);
    }
    first_view = fighter_view(&first_world, first_agent);
    second_view = fighter_view(&second_world, second_agent);
    assert(first_view.position.x == second_view.position.x);
    assert(first_view.position.y == second_view.position.y);
    assert(first_view.health == second_view.health);
    assert(first_view.stamina == second_view.stamina);
    assert(first_view.action == second_view.action);
    first_view = fighter_view(&first_world, first_target);
    second_view = fighter_view(&second_world, second_target);
    assert(first_view.position.x == second_view.position.x);
    assert(first_view.position.y == second_view.position.y);
    assert(first_view.health == second_view.health);
}

static void test_agent_counters_repeated_dodges(void) {
    HyrCombatWorld world;
    HyrCombatConfig config = make_config();
    HyrCombatHandle agent;
    HyrCombatHandle evader;
    unsigned int cycle;
    unsigned int tick;

    assert(hyr_combat_world_init(&world, &config));
    agent = spawn_fighter(&world, -1, 0, 1u, HYR_FACING_E, HYR_CONTROL_AGENT);
    evader = spawn_fighter(&world, 0, 0, 2u, HYR_FACING_W, HYR_CONTROL_PLAYER);
    /* Hold the agent while the test records an observable repeated-evasion pattern. */
    world.fighters[agent.slot].stun_ticks = 200u;
    for (cycle = 0u; cycle < 3u; ++cycle) {
        const HyrCombatFacing direction = cycle == 1u ? HYR_FACING_N : HYR_FACING_S;
        assert(hyr_combat_command(&world, evader, HYR_ACTION_DODGE, direction) == HYR_COMBAT_OK);
        for (tick = 0u; tick < 7u; ++tick) assert(hyr_combat_step(&world) == HYR_COMBAT_OK);
    }
    assert(world.fighters[evader.slot].recent_action_count == 3u);
    assert(world.fighters[agent.slot].stun_ticks > 0u);
    world.fighters[agent.slot].stun_ticks = 0u;
    assert(hyr_combat_step(&world) == HYR_COMBAT_OK);
    assert(fighter_view(&world, agent).action == HYR_ACTION_SPECIAL);
}

static void test_simultaneous_attacks_resolve_from_same_substep(void) {
    HyrCombatWorld world;
    HyrCombatConfig config = make_config();
    HyrCombatHandle east;
    HyrCombatHandle west;
    unsigned int tick;

    assert(hyr_combat_world_init(&world, &config));
    east = spawn_fighter(&world, -1, 0, 1u, HYR_FACING_E, HYR_CONTROL_PLAYER);
    west = spawn_fighter(&world, 0, 0, 2u, HYR_FACING_W, HYR_CONTROL_PLAYER);
    assert(hyr_combat_command(&world, east, HYR_ACTION_LIGHT_ATTACK, HYR_FACING_E) == HYR_COMBAT_OK);
    assert(hyr_combat_command(&world, west, HYR_ACTION_LIGHT_ATTACK, HYR_FACING_W) == HYR_COMBAT_OK);
    for (tick = 0u; tick < 5u; ++tick) assert(hyr_combat_step(&world) == HYR_COMBAT_OK);
    assert(fighter_view(&world, east).health < HYR_COMBAT_HEALTH_MAX);
    assert(fighter_view(&world, west).health < HYR_COMBAT_HEALTH_MAX);
}

static void test_blocking_and_attack_cancel_windows(void) {
    HyrCombatWorld world;
    HyrCombatConfig config = make_config();
    HyrCombatHandle attacker;
    HyrCombatHandle defender;
    HyrCombatFighterView view;
    HyrCombatEvent event;
    unsigned int tick;

    assert(hyr_combat_world_init(&world, &config));
    attacker = spawn_fighter(&world, -1, 0, 1u, HYR_FACING_E, HYR_CONTROL_PLAYER);
    defender = spawn_fighter(&world, 0, 0, 2u, HYR_FACING_W, HYR_CONTROL_PLAYER);
    assert(hyr_combat_command(&world, defender, HYR_ACTION_BLOCK, HYR_FACING_W) == HYR_COMBAT_OK);
    assert(hyr_combat_command(&world, attacker, HYR_ACTION_LIGHT_ATTACK, HYR_FACING_E) == HYR_COMBAT_OK);
    for (tick = 0u; tick < 4u; ++tick) assert(hyr_combat_step(&world) == HYR_COMBAT_OK);
    view = fighter_view(&world, defender);
    assert(view.health == HYR_COMBAT_HEALTH_MAX - 30u);
    while (hyr_combat_event_pop(&world, &event)) {
        if (event.type == HYR_EVENT_BLOCKED) break;
    }
    assert(event.type == HYR_EVENT_BLOCKED);

    assert(hyr_combat_world_init(&world, &config));
    attacker = spawn_fighter(&world, -1, 0, 1u, HYR_FACING_E, HYR_CONTROL_PLAYER);
    assert(hyr_combat_command(&world, attacker, HYR_ACTION_HEAVY_ATTACK, HYR_FACING_E) == HYR_COMBAT_OK);
    assert(hyr_combat_step(&world) == HYR_COMBAT_OK);
    assert(hyr_combat_step(&world) == HYR_COMBAT_OK);
    assert(hyr_combat_command(&world, attacker, HYR_ACTION_DODGE, HYR_FACING_S) == HYR_COMBAT_OK);
    assert(fighter_view(&world, attacker).action == HYR_ACTION_DODGE);

    assert(hyr_combat_world_init(&world, &config));
    attacker = spawn_fighter(&world, -1, 0, 1u, HYR_FACING_E, HYR_CONTROL_PLAYER);
    assert(hyr_combat_command(&world, attacker, HYR_ACTION_HEAVY_ATTACK, HYR_FACING_E) == HYR_COMBAT_OK);
    for (tick = 0u; tick < 8u; ++tick) assert(hyr_combat_step(&world) == HYR_COMBAT_OK);
    assert(hyr_combat_command(&world, attacker, HYR_ACTION_DODGE, HYR_FACING_S) == HYR_COMBAT_INVALID_STATE);
}

int main(void) {
    test_input_validation_and_generation();
    test_attack_startup_and_hit_event();
    test_dodge_uses_motion_and_invulnerability();
    test_slide_posture_and_high_attack_window();
    test_obstacle_and_arena_bounds();
    test_agents_adapt_and_replay_deterministically();
    test_agent_counters_repeated_dodges();
    test_simultaneous_attacks_resolve_from_same_substep();
    test_blocking_and_attack_cancel_windows();
    puts("HopeYouRise real-time combat tests passed.");
    return 0;
}
