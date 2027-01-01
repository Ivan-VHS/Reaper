#include "reaper/ecosystem_core.h"

#include <string.h>

static const rpr_core_subsystem kCoreSubsystems[] = {
    { "language_toolchain", "reaper.addon.reaper", "Ivan-VHS/Reaper", "reaper-c17-subset" },
    { "kernel_abi", "reaper.addon.dak", "Ivan-VHS/DAK", "dak-dabi64-v1" },
    { "pipeline", "reaper.addon.dind", "Ivan-VHS/DIND", "x86_64" },
    { "builder", "reaper.addon.builder_upt", "Ivan-VHS/Builder-UPT", "elf64" },
    { "graphics", "reaper.addon.noi", "Ivan-VHS/Noi", "x86_64" },
    { "stdlib_learning", "reaper.addon.kungen", "Ivan-VHS/Kungen", "dak-dabi64-v1" },
    { "control_plane", "reaper.addon.sam", "Ivan-VHS/SAM", "x86_64" },
    { "math_ir", "reaper.addon.kaskad", "Ivan-VHS/Kaskad", "x86_64" },
    { "audio_dsp", "reaper.addon.ventusample", "Ivan-VHS/VentuSample", "x86_64" },
    { "hardware_ir", "reaper.addon.pytyliki", "Ivan-VHS/Pytyliki", "elf64" },
    { "device_safety", "reaper.addon.oplague", "Ivan-VHS/OPlague", "elf64" },
    { "simulation", "reaper.addon.potreby", "Ivan-VHS/Potreby", "x86_64" },
    { "game_engine", "reaper.addon.hope_you_rise", "Ivan-VHS/HopeYouRise", "hyr-c17" }
};

static const size_t kCoreSubsystemCount =
    sizeof(kCoreSubsystems) / sizeof(kCoreSubsystems[0]);

size_t rpr_core_subsystem_count(void) {
    return kCoreSubsystemCount;
}

const rpr_core_subsystem *rpr_core_subsystem_at(size_t index) {
    if (index >= kCoreSubsystemCount) {
        return NULL;
    }
    return &kCoreSubsystems[index];
}

int rpr_core_has_subsystem(const char *subsystem) {
    size_t i;
    if (subsystem == NULL || subsystem[0] == '\0') {
        return 0;
    }
    for (i = 0U; i < kCoreSubsystemCount; i++) {
        if (strcmp(kCoreSubsystems[i].subsystem, subsystem) == 0) {
            return 1;
        }
    }
    return 0;
}

const char *rpr_core_resolve_target(const char *subsystem) {
    size_t i;
    if (subsystem == NULL || subsystem[0] == '\0') {
        return NULL;
    }
    for (i = 0U; i < kCoreSubsystemCount; i++) {
        if (strcmp(kCoreSubsystems[i].subsystem, subsystem) == 0) {
            return kCoreSubsystems[i].native_target;
        }
    }
    return NULL;
}
