#include "reaper/ecosystem_addons.h"

#include <string.h>

static const rpr_ecosystem_addon kReaperEcosystemAddons[] = {
    { "reaper.addon.reaper", "Ivan-VHS/Reaper", "language-and-toolchain", "reaper-c17-subset", "addons/ecosystem/reaper/addon.rpr" },
    { "reaper.addon.dak", "Ivan-VHS/DAK", "kernel-and-os-abi", "dak-dabi64-v1", "addons/ecosystem/dak/addon.rpr" },
    { "reaper.addon.dind", "Ivan-VHS/DIND", "pipeline-and-orchestration", "x86_64", "addons/ecosystem/dind/addon.rpr" },
    { "reaper.addon.builder_upt", "Ivan-VHS/Builder-UPT", "native-build-system", "elf64", "addons/ecosystem/builder_upt/addon.rpr" },
    { "reaper.addon.noi", "Ivan-VHS/Noi", "graphics-and-shaders", "x86_64", "addons/ecosystem/noi/addon.rpr" },
    { "reaper.addon.kungen", "Ivan-VHS/Kungen", "learning-and-stdlib", "dak-dabi64-v1", "addons/ecosystem/kungen/addon.rpr" },
    { "reaper.addon.sam", "Ivan-VHS/SAM", "control-plane-and-merge", "x86_64", "addons/ecosystem/sam/addon.rpr" },
    { "reaper.addon.kaskad", "Ivan-VHS/Kaskad", "research-and-math-ir", "x86_64", "addons/ecosystem/kaskad/addon.rpr" },
    { "reaper.addon.ventusample", "Ivan-VHS/VentuSample", "audio-dsp-native", "x86_64", "addons/ecosystem/ventusample/addon.rpr" },
    { "reaper.addon.pytyliki", "Ivan-VHS/Pytyliki", "hardware-and-low-level-ir", "elf64", "addons/ecosystem/pytyliki/addon.rpr" },
    { "reaper.addon.oplague", "Ivan-VHS/OPlague", "device-safety-and-drivers", "elf64", "addons/ecosystem/oplague/addon.rpr" },
    { "reaper.addon.potreby", "Ivan-VHS/Potreby", "game-and-asset-runtime", "x86_64", "addons/ecosystem/potreby/addon.rpr" },
    { "reaper.addon.hope_you_rise", "Ivan-VHS/HopeYouRise", "deterministic-game-engine", "hyr-c17", "addons/ecosystem/hope_you_rise/addon.rpr" }
};

static const size_t kReaperEcosystemAddonCount =
    sizeof(kReaperEcosystemAddons) / sizeof(kReaperEcosystemAddons[0]);

size_t rpr_ecosystem_addon_count(void) {
    return kReaperEcosystemAddonCount;
}

const rpr_ecosystem_addon *rpr_ecosystem_addon_at(size_t index) {
    if (index >= kReaperEcosystemAddonCount) {
        return NULL;
    }
    return &kReaperEcosystemAddons[index];
}

const rpr_ecosystem_addon *rpr_ecosystem_addon_find(const char *id) {
    size_t i;
    if (id == NULL || id[0] == '\0') {
        return NULL;
    }
    for (i = 0U; i < kReaperEcosystemAddonCount; i++) {
        if (strcmp(kReaperEcosystemAddons[i].id, id) == 0) {
            return &kReaperEcosystemAddons[i];
        }
    }
    return NULL;
}
