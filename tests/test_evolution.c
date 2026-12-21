#include "reaper/evolution.h"

#include <assert.h>
#include <stdio.h>

static ReaperEvolutionEvidence complete_evidence(void) {
    ReaperEvolutionEvidence evidence = {
        8U, 12U, 5000U, 400U, 1000000U, 850000U,
        1, 1, 1, 1, 1, 1, 1
    };
    return evidence;
}

static void default_policy_has_real_thresholds(void) {
    ReaperEvolutionPolicy policy = reaper_evolution_default_policy();
    assert(policy.minimum_positive_tests == 1U);
    assert(policy.minimum_negative_tests == 1U);
    assert(policy.minimum_fuzz_cases == 1000U);
    assert(policy.minimum_differential_cases == 100U);
}

static void complete_evidence_is_eligible_only_after_approval(void) {
    ReaperEvolutionEvidence evidence = complete_evidence();
    ReaperEvolutionPolicy policy = reaper_evolution_default_policy();
    ReaperEvolutionDecision decision = reaper_evolution_evaluate(&evidence, &policy);
    assert(decision.state == REAPER_EVOLUTION_APPROVED_FOR_MANUAL_MERGE);
    assert(decision.blockers == 0U);
    evidence.maintainer_approved = 0;
    decision = reaper_evolution_evaluate(&evidence, &policy);
    assert(decision.state == REAPER_EVOLUTION_REVIEW_REQUIRED);
    assert(decision.blockers == REAPER_EVOLUTION_NEEDS_HUMAN_APPROVAL);
}

static void missing_evidence_fails_closed(void) {
    ReaperEvolutionEvidence evidence = complete_evidence();
    ReaperEvolutionPolicy policy = reaper_evolution_default_policy();
    evidence.security_reviewed = 0;
    evidence.rollback_available = 0;
    evidence.fuzz_cases = 0U;
    ReaperEvolutionDecision decision = reaper_evolution_evaluate(&evidence, &policy);
    assert(decision.state == REAPER_EVOLUTION_BLOCKED);
    assert((decision.blockers & REAPER_EVOLUTION_NEEDS_SECURITY) != 0U);
    assert((decision.blockers & REAPER_EVOLUTION_NEEDS_ROLLBACK) != 0U);
    assert((decision.blockers & REAPER_EVOLUTION_NEEDS_FUZZING) != 0U);
}

static void performance_claim_requires_measured_improvement(void) {
    ReaperEvolutionEvidence evidence = complete_evidence();
    ReaperEvolutionPolicy policy = reaper_evolution_default_policy();
    evidence.benchmark_after_ns = evidence.benchmark_before_ns;
    ReaperEvolutionDecision decision = reaper_evolution_evaluate(&evidence, &policy);
    assert((decision.blockers & REAPER_EVOLUTION_NEEDS_PERF_EVIDENCE) != 0U);
    evidence.performance_claimed = 0;
    decision = reaper_evolution_evaluate(&evidence, &policy);
    assert((decision.blockers & REAPER_EVOLUTION_NEEDS_PERF_EVIDENCE) == 0U);
}

static void null_inputs_fail_closed(void) {
    ReaperEvolutionDecision decision = reaper_evolution_evaluate(NULL, NULL);
    assert(decision.state == REAPER_EVOLUTION_BLOCKED);
    assert(decision.blockers == UINT32_MAX);
    assert(reaper_evolution_state_name(REAPER_EVOLUTION_BLOCKED)[0] == 'b');
}

static void task_history_requires_consistent_counts(void) {
    ReaperEvolutionHistory history = { 4U, 2U, 0U, 1U, 0U, 0U };
    ReaperEvolutionHistoryAssessment result = reaper_evolution_assess_history(&history);
    assert(result.trend == REAPER_EVOLUTION_TREND_INVALID);
    history.total_runs = 3U;
    result = reaper_evolution_assess_history(&history);
    assert(result.trend == REAPER_EVOLUTION_TREND_INSUFFICIENT);
    assert(result.recommended_actions == REAPER_EVOLUTION_ACTION_KEEP_OBSERVING);
}

static void repeated_task_failures_are_flagged_for_review(void) {
    ReaperEvolutionHistory history = { 4U, 2U, 2U, 0U, 1U, 0U };
    ReaperEvolutionHistoryAssessment result = reaper_evolution_assess_history(&history);
    assert(result.trend == REAPER_EVOLUTION_TREND_REPEATED_FAILURE);
    assert((result.recommended_actions & REAPER_EVOLUTION_ACTION_INVESTIGATE_FAILURES) != 0U);
}

static void stable_history_never_auto_promotes(void) {
    ReaperEvolutionHistory history = { 3U, 3U, 0U, 0U, 0U, 0U };
    ReaperEvolutionHistoryAssessment result = reaper_evolution_assess_history(&history);
    assert(result.trend == REAPER_EVOLUTION_TREND_STABLE);
    assert(result.recommended_actions == REAPER_EVOLUTION_ACTION_CONSIDER_CONFORMANCE_RFC);
}

static void regressions_take_priority(void) {
    ReaperEvolutionHistory history = { 3U, 1U, 2U, 0U, 1U, 1U };
    ReaperEvolutionHistoryAssessment result = reaper_evolution_assess_history(&history);
    assert(result.trend == REAPER_EVOLUTION_TREND_REGRESSION);
    assert((result.recommended_actions & REAPER_EVOLUTION_ACTION_REVIEW_REGRESSION) != 0U);
    assert(reaper_evolution_trend_name(result.trend)[0] == 'r');
}

int main(void) {
    default_policy_has_real_thresholds();
    complete_evidence_is_eligible_only_after_approval();
    missing_evidence_fails_closed();
    performance_claim_requires_measured_improvement();
    null_inputs_fail_closed();
    task_history_requires_consistent_counts();
    repeated_task_failures_are_flagged_for_review();
    stable_history_never_auto_promotes();
    regressions_take_priority();
    puts("native evolution tests: 9 groups passed");
    return 0;
}
