#ifndef REAPER_HOPE_YOU_RISE_ARCHITECTURE_H
#define REAPER_HOPE_YOU_RISE_ARCHITECTURE_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum HyrArchModuleId {
    HYR_ARCH_MODULE_DAK_HOST = 1,
    HYR_ARCH_MODULE_HYR_RENDERER,
    HYR_ARCH_MODULE_HYR_WORLD,
    HYR_ARCH_MODULE_REAPER_ASSETS,
    HYR_ARCH_MODULE_REAPER_COMBAT,
    HYR_ARCH_MODULE_REAPER_PRESENTATION,
    HYR_ARCH_MODULE_VENTUSAMPLE_AUDIO
} HyrArchModuleId;

typedef enum HyrArchOwner {
    HYR_ARCH_OWNER_DAK = 1,
    HYR_ARCH_OWNER_HYR,
    HYR_ARCH_OWNER_REAPER,
    HYR_ARCH_OWNER_VENTUSAMPLE
} HyrArchOwner;

typedef enum HyrArchResponsibility {
    HYR_ARCH_RESP_HOST_SERVICES = 1,
    HYR_ARCH_RESP_RENDERER,
    HYR_ARCH_RESP_SIMULATION_WORLD,
    HYR_ARCH_RESP_ASSET_POLICY,
    HYR_ARCH_RESP_COMBAT_POLICY,
    HYR_ARCH_RESP_PRESENTATION_POLICY,
    HYR_ARCH_RESP_AUDIO_RUNTIME
} HyrArchResponsibility;

typedef enum HyrArchEffectClass {
    HYR_ARCH_EFFECT_HOST = 1,
    HYR_ARCH_EFFECT_NATIVE_RUNTIME,
    HYR_ARCH_EFFECT_DETERMINISTIC_TOOLING,
    HYR_ARCH_EFFECT_DETERMINISTIC_POLICY,
    HYR_ARCH_EFFECT_AUDIO
} HyrArchEffectClass;

typedef struct HyrArchModule {
    HyrArchModuleId id;
    HyrArchOwner owner;
    HyrArchResponsibility responsibility;
    HyrArchEffectClass effect_class;
} HyrArchModule;

typedef enum HyrArchEventKind {
    HYR_ARCH_EVENT_NORMALIZED_INPUT = 1,
    HYR_ARCH_EVENT_WORLD_COMMAND,
    HYR_ARCH_EVENT_CONTACT_EVIDENCE,
    HYR_ARCH_EVENT_WORLD_SNAPSHOT,
    HYR_ARCH_EVENT_RENDER_PACKET,
    HYR_ARCH_EVENT_FRAMEBUFFER,
    HYR_ARCH_EVENT_CONFIRMED_AUDIO
} HyrArchEventKind;

typedef enum HyrArchAccessClass {
    HYR_ARCH_ACCESS_INPUT_ONLY = 1,
    HYR_ARCH_ACCESS_COMMAND_ONLY,
    HYR_ARCH_ACCESS_READ_ONLY,
    HYR_ARCH_ACCESS_PRESENTATION_ONLY,
    HYR_ARCH_ACCESS_OUTPUT_ONLY,
    HYR_ARCH_ACCESS_EVENT_ONLY
} HyrArchAccessClass;

typedef struct HyrArchFlow {
    HyrArchModuleId source;
    HyrArchModuleId target;
    HyrArchEventKind event_kind;
    HyrArchAccessClass access_class;
} HyrArchFlow;

typedef struct HyrArchTickProfile {
    uint16_t tick_rate_hz;
    uint8_t collision_substeps;
    uint8_t max_backlog_ticks;
    bool wall_clock_inside_simulation;
    bool render_controls_simulation;
} HyrArchTickProfile;

typedef struct HyrArchReplayScope {
    bool includes_world_state;
    bool includes_input_records;
    bool includes_seed;
    bool includes_rules_revision;
    bool includes_render_buffers;
    bool includes_audio_buffers;
} HyrArchReplayScope;

/* These guards validate architecture metadata; they grant no host capability. */
bool hyr_arch_module_valid(const HyrArchModule *module);
bool hyr_arch_flow_valid(const HyrArchFlow *flow);
bool hyr_arch_tick_profile_valid(const HyrArchTickProfile *profile);
bool hyr_arch_replay_scope_valid(const HyrArchReplayScope *scope);

#ifdef __cplusplus
}
#endif

#endif
