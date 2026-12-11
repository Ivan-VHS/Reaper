#include "reaper/federation_gate.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static ReaperFederationCandidate valid_candidate(void) {
    ReaperFederationCandidate candidate = {0};
    candidate.repository = "Ivan-VHS/Reaper";
    candidate.source_path = "reaper/semantic_graph.py";
    candidate.contract_sha256 = "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa";
    candidate.contract_version = 1u;
    candidate.adapter_version = 1u;
    candidate.adapter_declared = 1u;
    candidate.evidence_flags = REAPER_FEDERATION_EVIDENCE_REQUIRED;
    candidate.requested_effects = REAPER_FEDERATION_EFFECT_FILE_READ |
                                  REAPER_FEDERATION_EFFECT_AUDIO_RENDER;
    candidate.granted_effects = candidate.requested_effects;
    return candidate;
}

int main(void) {
    ReaperFederationCandidate candidate = valid_candidate();
    ReaperFederationDecision decision;

    assert(reaper_federation_evaluate(&candidate, &decision) == REAPER_FEDERATION_OK);
    assert(decision.execution_admitted == 1u);
    assert(decision.missing_evidence == 0u && decision.missing_effects == 0u);

    candidate = valid_candidate();
    candidate.evidence_flags &= ~REAPER_FEDERATION_EVIDENCE_SANDBOX_CONFIRMED;
    assert(reaper_federation_evaluate(&candidate, &decision) == REAPER_FEDERATION_EVIDENCE_INCOMPLETE);
    assert(decision.execution_admitted == 0u);
    assert((decision.missing_evidence & REAPER_FEDERATION_EVIDENCE_SANDBOX_CONFIRMED) != 0u);

    candidate = valid_candidate();
    candidate.granted_effects &= ~REAPER_FEDERATION_EFFECT_AUDIO_RENDER;
    assert(reaper_federation_evaluate(&candidate, &decision) == REAPER_FEDERATION_EFFECT_NOT_GRANTED);
    assert(decision.execution_admitted == 0u);
    assert(decision.missing_effects == REAPER_FEDERATION_EFFECT_AUDIO_RENDER);

    candidate = valid_candidate();
    candidate.adapter_version = 2u;
    assert(reaper_federation_evaluate(&candidate, &decision) == REAPER_FEDERATION_VERSION_MISMATCH);
    assert(decision.execution_admitted == 0u);

    candidate = valid_candidate();
    candidate.source_path = "../outside.c";
    assert(reaper_federation_evaluate(&candidate, &decision) == REAPER_FEDERATION_INVALID_SOURCE_PATH);
    assert(decision.execution_admitted == 0u);

    candidate = valid_candidate();
    candidate.repository = "Ivan-VHS/Reaper/extra";
    assert(reaper_federation_evaluate(&candidate, &decision) == REAPER_FEDERATION_INVALID_REPOSITORY);

    candidate = valid_candidate();
    candidate.repository = "../Reaper";
    assert(reaper_federation_evaluate(&candidate, &decision) == REAPER_FEDERATION_INVALID_REPOSITORY);

    candidate = valid_candidate();
    candidate.contract_sha256 = "not-a-hash";
    assert(reaper_federation_evaluate(&candidate, &decision) == REAPER_FEDERATION_INVALID_DIGEST);

    candidate = valid_candidate();
    candidate.evidence_flags |= (1u << 31);
    assert(reaper_federation_evaluate(&candidate, &decision) == REAPER_FEDERATION_INVALID_ARGUMENT);
    assert(decision.execution_admitted == 0u);

    candidate = valid_candidate();
    candidate.adapter_declared = 0u;
    candidate.evidence_flags &= ~REAPER_FEDERATION_EVIDENCE_ADAPTER_AVAILABLE;
    assert(reaper_federation_evaluate(&candidate, &decision) == REAPER_FEDERATION_EVIDENCE_INCOMPLETE);
    assert(decision.execution_admitted == 0u);

    assert(reaper_federation_evaluate(NULL, &decision) == REAPER_FEDERATION_INVALID_ARGUMENT);
    assert(decision.execution_admitted == 0u);
    assert(strcmp(reaper_federation_status_name(REAPER_FEDERATION_OK), "ok") == 0);
    puts("Reaper federation gate tests passed.");
    return 0;
}
