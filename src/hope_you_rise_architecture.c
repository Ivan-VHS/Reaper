#include "reaper/hope_you_rise_architecture.h"

#include <stddef.h>

bool hyr_arch_module_valid(const HyrArchModule *module)
{
    if (module == NULL) {
        return false;
    }

    switch (module->id) {
    case HYR_ARCH_MODULE_DAK_HOST:
        return module->owner == HYR_ARCH_OWNER_DAK &&
               module->responsibility == HYR_ARCH_RESP_HOST_SERVICES &&
               module->effect_class == HYR_ARCH_EFFECT_HOST;
    case HYR_ARCH_MODULE_HYR_RENDERER:
        return module->owner == HYR_ARCH_OWNER_HYR &&
               module->responsibility == HYR_ARCH_RESP_RENDERER &&
               module->effect_class == HYR_ARCH_EFFECT_NATIVE_RUNTIME;
    case HYR_ARCH_MODULE_HYR_WORLD:
        return module->owner == HYR_ARCH_OWNER_HYR &&
               module->responsibility == HYR_ARCH_RESP_SIMULATION_WORLD &&
               module->effect_class == HYR_ARCH_EFFECT_NATIVE_RUNTIME;
    case HYR_ARCH_MODULE_REAPER_ASSETS:
        return module->owner == HYR_ARCH_OWNER_REAPER &&
               module->responsibility == HYR_ARCH_RESP_ASSET_POLICY &&
               module->effect_class == HYR_ARCH_EFFECT_DETERMINISTIC_TOOLING;
    case HYR_ARCH_MODULE_REAPER_COMBAT:
        return module->owner == HYR_ARCH_OWNER_REAPER &&
               module->responsibility == HYR_ARCH_RESP_COMBAT_POLICY &&
               module->effect_class == HYR_ARCH_EFFECT_DETERMINISTIC_POLICY;
    case HYR_ARCH_MODULE_REAPER_PRESENTATION:
        return module->owner == HYR_ARCH_OWNER_REAPER &&
               module->responsibility == HYR_ARCH_RESP_PRESENTATION_POLICY &&
               module->effect_class == HYR_ARCH_EFFECT_DETERMINISTIC_POLICY;
    case HYR_ARCH_MODULE_VENTUSAMPLE_AUDIO:
        return module->owner == HYR_ARCH_OWNER_VENTUSAMPLE &&
               module->responsibility == HYR_ARCH_RESP_AUDIO_RUNTIME &&
               module->effect_class == HYR_ARCH_EFFECT_AUDIO;
    default:
        return false;
    }
}

bool hyr_arch_flow_valid(const HyrArchFlow *flow)
{
    if (flow == NULL) {
        return false;
    }

    switch (flow->event_kind) {
    case HYR_ARCH_EVENT_NORMALIZED_INPUT:
        return flow->source == HYR_ARCH_MODULE_DAK_HOST &&
               flow->target == HYR_ARCH_MODULE_REAPER_COMBAT &&
               flow->access_class == HYR_ARCH_ACCESS_INPUT_ONLY;
    case HYR_ARCH_EVENT_WORLD_COMMAND:
        return flow->source == HYR_ARCH_MODULE_REAPER_COMBAT &&
               flow->target == HYR_ARCH_MODULE_HYR_WORLD &&
               flow->access_class == HYR_ARCH_ACCESS_COMMAND_ONLY;
    case HYR_ARCH_EVENT_CONTACT_EVIDENCE:
        return flow->source == HYR_ARCH_MODULE_HYR_WORLD &&
               flow->target == HYR_ARCH_MODULE_REAPER_COMBAT &&
               flow->access_class == HYR_ARCH_ACCESS_READ_ONLY;
    case HYR_ARCH_EVENT_WORLD_SNAPSHOT:
        return flow->source == HYR_ARCH_MODULE_HYR_WORLD &&
               flow->target == HYR_ARCH_MODULE_REAPER_PRESENTATION &&
               flow->access_class == HYR_ARCH_ACCESS_READ_ONLY;
    case HYR_ARCH_EVENT_RENDER_PACKET:
        return flow->source == HYR_ARCH_MODULE_REAPER_PRESENTATION &&
               flow->target == HYR_ARCH_MODULE_HYR_RENDERER &&
               flow->access_class == HYR_ARCH_ACCESS_PRESENTATION_ONLY;
    case HYR_ARCH_EVENT_FRAMEBUFFER:
        return flow->source == HYR_ARCH_MODULE_HYR_RENDERER &&
               flow->target == HYR_ARCH_MODULE_DAK_HOST &&
               flow->access_class == HYR_ARCH_ACCESS_OUTPUT_ONLY;
    case HYR_ARCH_EVENT_CONFIRMED_AUDIO:
        return flow->source == HYR_ARCH_MODULE_REAPER_COMBAT &&
               flow->target == HYR_ARCH_MODULE_VENTUSAMPLE_AUDIO &&
               flow->access_class == HYR_ARCH_ACCESS_EVENT_ONLY;
    default:
        return false;
    }
}

bool hyr_arch_tick_profile_valid(const HyrArchTickProfile *profile)
{
    return profile != NULL &&
           profile->tick_rate_hz >= 30U && profile->tick_rate_hz <= 240U &&
           profile->collision_substeps == 4U &&
           profile->max_backlog_ticks <= 64U &&
           !profile->wall_clock_inside_simulation &&
           !profile->render_controls_simulation;
}

bool hyr_arch_replay_scope_valid(const HyrArchReplayScope *scope)
{
    return scope != NULL && scope->includes_world_state &&
           scope->includes_input_records && scope->includes_seed &&
           scope->includes_rules_revision && !scope->includes_render_buffers &&
           !scope->includes_audio_buffers;
}
