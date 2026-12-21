#include "reaper/realization_evolution_gate.h"

#include <ctype.h>
#include <string.h>

static int valid_digest(const char digest[REAPER_REALIZATION_DIGEST_HEX_SIZE]) {
    if (digest == NULL || digest[64] != '\0') return 0;
    for (size_t index = 0U; index < 64U; ++index) {
        if (!isxdigit((unsigned char)digest[index])) return 0;
    }
    return 1;
}

int reaper_realization_evolution_gate_init(
    ReaperRealizationEvolutionGate *gate,
    const ReaperEvolutionEvidence *evidence,
    const ReaperEvolutionPolicy *policy
) {
    if (gate == NULL || evidence == NULL) return 0;
    gate->evidence = *evidence;
    gate->policy = policy != NULL ? *policy : reaper_evolution_default_policy();
    return 1;
}

int reaper_realization_evolution_gate_verify(
    void *context,
    const ReaperRealizationEntry *entries,
    size_t entry_count,
    const char sealed_digest[REAPER_REALIZATION_DIGEST_HEX_SIZE]
) {
    const ReaperRealizationEvolutionGate *gate =
        (const ReaperRealizationEvolutionGate *)context;

    if (gate == NULL || entries == NULL || entry_count == 0U ||
        !valid_digest(sealed_digest)) return 0;

    for (size_t index = 0U; index < entry_count; ++index) {
        const ReaperRealizationEntry *entry = &entries[index];
        if (entry->state != REAPER_REALIZATION_VERIFIED ||
            entry->version == 0U || entry->attempts == 0U ||
            !valid_digest(entry->evidence_digest)) return 0;
    }

    return reaper_evolution_evaluate(&gate->evidence, &gate->policy).state ==
        REAPER_EVOLUTION_APPROVED_FOR_MANUAL_MERGE;
}
