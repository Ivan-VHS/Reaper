#include "reaper/hope_you_rise_architecture.h"

#include <assert.h>
#include <stddef.h>

int main(void)
{
    static const HyrArchModule modules[] = {
        {HYR_ARCH_MODULE_DAK_HOST, HYR_ARCH_OWNER_DAK, HYR_ARCH_RESP_HOST_SERVICES, HYR_ARCH_EFFECT_HOST},
        {HYR_ARCH_MODULE_HYR_RENDERER, HYR_ARCH_OWNER_HYR, HYR_ARCH_RESP_RENDERER, HYR_ARCH_EFFECT_NATIVE_RUNTIME},
        {HYR_ARCH_MODULE_HYR_WORLD, HYR_ARCH_OWNER_HYR, HYR_ARCH_RESP_SIMULATION_WORLD, HYR_ARCH_EFFECT_NATIVE_RUNTIME},
        {HYR_ARCH_MODULE_REAPER_ASSETS, HYR_ARCH_OWNER_REAPER, HYR_ARCH_RESP_ASSET_POLICY, HYR_ARCH_EFFECT_DETERMINISTIC_TOOLING},
        {HYR_ARCH_MODULE_REAPER_COMBAT, HYR_ARCH_OWNER_REAPER, HYR_ARCH_RESP_COMBAT_POLICY, HYR_ARCH_EFFECT_DETERMINISTIC_POLICY},
        {HYR_ARCH_MODULE_REAPER_PRESENTATION, HYR_ARCH_OWNER_REAPER, HYR_ARCH_RESP_PRESENTATION_POLICY, HYR_ARCH_EFFECT_DETERMINISTIC_POLICY},
        {HYR_ARCH_MODULE_VENTUSAMPLE_AUDIO, HYR_ARCH_OWNER_VENTUSAMPLE, HYR_ARCH_RESP_AUDIO_RUNTIME, HYR_ARCH_EFFECT_AUDIO}
    };
    static const HyrArchFlow flows[] = {
        {HYR_ARCH_MODULE_DAK_HOST, HYR_ARCH_MODULE_REAPER_COMBAT, HYR_ARCH_EVENT_NORMALIZED_INPUT, HYR_ARCH_ACCESS_INPUT_ONLY},
        {HYR_ARCH_MODULE_REAPER_COMBAT, HYR_ARCH_MODULE_HYR_WORLD, HYR_ARCH_EVENT_WORLD_COMMAND, HYR_ARCH_ACCESS_COMMAND_ONLY},
        {HYR_ARCH_MODULE_HYR_WORLD, HYR_ARCH_MODULE_REAPER_COMBAT, HYR_ARCH_EVENT_CONTACT_EVIDENCE, HYR_ARCH_ACCESS_READ_ONLY},
        {HYR_ARCH_MODULE_HYR_WORLD, HYR_ARCH_MODULE_REAPER_PRESENTATION, HYR_ARCH_EVENT_WORLD_SNAPSHOT, HYR_ARCH_ACCESS_READ_ONLY},
        {HYR_ARCH_MODULE_REAPER_PRESENTATION, HYR_ARCH_MODULE_HYR_RENDERER, HYR_ARCH_EVENT_RENDER_PACKET, HYR_ARCH_ACCESS_PRESENTATION_ONLY},
        {HYR_ARCH_MODULE_HYR_RENDERER, HYR_ARCH_MODULE_DAK_HOST, HYR_ARCH_EVENT_FRAMEBUFFER, HYR_ARCH_ACCESS_OUTPUT_ONLY},
        {HYR_ARCH_MODULE_REAPER_COMBAT, HYR_ARCH_MODULE_VENTUSAMPLE_AUDIO, HYR_ARCH_EVENT_CONFIRMED_AUDIO, HYR_ARCH_ACCESS_EVENT_ONLY}
    };
    const HyrArchModule forged_owner = {
        HYR_ARCH_MODULE_REAPER_COMBAT, HYR_ARCH_OWNER_HYR,
        HYR_ARCH_RESP_COMBAT_POLICY, HYR_ARCH_EFFECT_NATIVE_RUNTIME
    };
    const HyrArchModule unknown_module = {
        (HyrArchModuleId)99, HYR_ARCH_OWNER_REAPER,
        HYR_ARCH_RESP_COMBAT_POLICY, HYR_ARCH_EFFECT_DETERMINISTIC_POLICY
    };
    const HyrArchFlow forbidden_audio_feedback = {
        HYR_ARCH_MODULE_VENTUSAMPLE_AUDIO, HYR_ARCH_MODULE_REAPER_COMBAT,
        HYR_ARCH_EVENT_CONFIRMED_AUDIO, HYR_ARCH_ACCESS_READ_ONLY
    };
    const HyrArchFlow visual_hit_claim = {
        HYR_ARCH_MODULE_HYR_RENDERER, HYR_ARCH_MODULE_REAPER_COMBAT,
        HYR_ARCH_EVENT_CONTACT_EVIDENCE, HYR_ARCH_ACCESS_READ_ONLY
    };
    const HyrArchTickProfile default_profile = {60U, 4U, 8U, false, false};
    const HyrArchTickProfile max_profile = {240U, 4U, 64U, false, false};
    const HyrArchTickProfile wall_clock_profile = {60U, 4U, 8U, true, false};
    const HyrArchTickProfile render_driven_profile = {60U, 4U, 8U, false, true};
    const HyrArchTickProfile wrong_substeps_profile = {60U, 3U, 8U, false, false};
    const HyrArchReplayScope replay_scope = {true, true, true, true, false, false};
    const HyrArchReplayScope render_replay_scope = {true, true, true, true, true, false};
    const HyrArchReplayScope audio_replay_scope = {true, true, true, true, false, true};
    const HyrArchReplayScope incomplete_replay_scope = {true, true, true, false, false, false};
    size_t index;

    for (index = 0U; index < sizeof(modules) / sizeof(modules[0]); ++index) {
        assert(hyr_arch_module_valid(&modules[index]));
    }
    for (index = 0U; index < sizeof(flows) / sizeof(flows[0]); ++index) {
        assert(hyr_arch_flow_valid(&flows[index]));
    }

    assert(!hyr_arch_module_valid(NULL));
    assert(!hyr_arch_module_valid(&forged_owner));
    assert(!hyr_arch_module_valid(&unknown_module));
    assert(!hyr_arch_flow_valid(NULL));
    assert(!hyr_arch_flow_valid(&forbidden_audio_feedback));
    assert(!hyr_arch_flow_valid(&visual_hit_claim));

    assert(hyr_arch_tick_profile_valid(&default_profile));
    assert(hyr_arch_tick_profile_valid(&max_profile));
    assert(!hyr_arch_tick_profile_valid(NULL));
    assert(!hyr_arch_tick_profile_valid(&wall_clock_profile));
    assert(!hyr_arch_tick_profile_valid(&render_driven_profile));
    assert(!hyr_arch_tick_profile_valid(&wrong_substeps_profile));

    assert(hyr_arch_replay_scope_valid(&replay_scope));
    assert(!hyr_arch_replay_scope_valid(NULL));
    assert(!hyr_arch_replay_scope_valid(&render_replay_scope));
    assert(!hyr_arch_replay_scope_valid(&audio_replay_scope));
    assert(!hyr_arch_replay_scope_valid(&incomplete_replay_scope));
    return 0;
}
