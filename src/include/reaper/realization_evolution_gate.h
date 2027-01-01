#ifndef REAPER_REALIZATION_EVOLUTION_GATE_H
#define REAPER_REALIZATION_EVOLUTION_GATE_H

#include "reaper/evolution.h"
#include "reaper/realization.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ReaperRealizationEvolutionGate {
    ReaperEvolutionEvidence evidence;
    ReaperEvolutionPolicy policy;
} ReaperRealizationEvolutionGate;

/*
 * Copies immutable release evidence and either the caller's policy or
 * Reaper's conservative default evidence policy into a gate context.
 */
int reaper_realization_evolution_gate_init(
    ReaperRealizationEvolutionGate *gate,
    const ReaperEvolutionEvidence *evidence,
    const ReaperEvolutionPolicy *policy
);

/*
 * Drop-in Reaper global verifier for reaper_realization_seal().
 * A verified ledger is released only when the existing Reaper evolution
 * policy approves the specification, implementation, positive/negative
 * tests, fuzzing, differential tests, compatibility, security, rollback,
 * performance evidence when claimed, and maintainer approval.
 */
int reaper_realization_evolution_gate_verify(
    void *context,
    const ReaperRealizationEntry *entries,
    size_t entry_count,
    const char sealed_digest[REAPER_REALIZATION_DIGEST_HEX_SIZE]
);

#ifdef __cplusplus
}
#endif

#endif
