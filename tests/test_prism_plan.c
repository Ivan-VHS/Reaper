#include "reaper/prism_plan.h"

#include <assert.h>
#include <stdio.h>

static void stable_dependency_order(void) {
    const ReaperPrismTask tasks[] = {
        {"link"}, {"scan"}, {"compile"}, {"parse"}
    };
    const ReaperPrismDependency dependencies[] = {
        {"link", "compile"}, {"compile", "parse"}
    };
    const size_t expected[] = {3U, 2U, 0U, 1U};
    size_t ordered[4] = {99U, 99U, 99U, 99U};
    size_t count = 0U;
    ReaperPrismPlanError error = {REAPER_PRISM_PLAN_INVALID_ARGUMENT, 0U};

    assert(reaper_prism_plan_order(
        tasks, 4U, dependencies, 2U, ordered, 4U, &count, &error
    ) == REAPER_PRISM_PLAN_OK);
    assert(count == 4U);
    assert(ordered[0] == expected[0]);
    assert(ordered[1] == expected[1]);
    assert(ordered[2] == expected[2]);
    assert(ordered[3] == expected[3]);
    assert(error.status == REAPER_PRISM_PLAN_OK);
}

static void ready_tasks_use_lexical_tie_break(void) {
    const ReaperPrismTask tasks[] = {{"zeta"}, {"alpha"}, {"beta"}};
    const size_t expected[] = {1U, 2U, 0U};
    size_t ordered[3] = {0U, 0U, 0U};
    size_t count = 0U;

    assert(reaper_prism_plan_order(
        tasks, 3U, NULL, 0U, ordered, 3U, &count, NULL
    ) == REAPER_PRISM_PLAN_OK);
    assert(count == 3U);
    assert(ordered[0] == expected[0]);
    assert(ordered[1] == expected[1]);
    assert(ordered[2] == expected[2]);
}

static void cycles_fail_without_partial_output(void) {
    const ReaperPrismTask tasks[] = {{"alpha"}, {"beta"}};
    const ReaperPrismDependency dependencies[] = {
        {"alpha", "beta"}, {"beta", "alpha"}
    };
    size_t ordered[] = {77U, 88U};
    size_t count = 12U;

    assert(reaper_prism_plan_order(
        tasks, 2U, dependencies, 2U, ordered, 2U, &count, NULL
    ) == REAPER_PRISM_PLAN_CYCLE);
    assert(count == 0U);
    assert(ordered[0] == 77U && ordered[1] == 88U);
}

static void malformed_graphs_are_rejected(void) {
    const ReaperPrismTask duplicate_tasks[] = {{"alpha"}, {"alpha"}};
    const ReaperPrismTask invalid_task[] = {{"Alpha"}};
    const ReaperPrismTask task[] = {{"alpha"}};
    const ReaperPrismDependency unknown[] = {{"alpha", "missing"}};
    const ReaperPrismDependency self[] = {{"alpha", "alpha"}};
    const ReaperPrismDependency duplicate_edges[] = {
        {"alpha", "beta"}, {"alpha", "beta"}
    };
    const ReaperPrismTask pair[] = {{"alpha"}, {"beta"}};
    size_t ordered[2] = {0U, 0U};
    size_t count = 0U;

    assert(reaper_prism_plan_order(
        duplicate_tasks, 2U, NULL, 0U, ordered, 2U, &count, NULL
    ) == REAPER_PRISM_PLAN_DUPLICATE_TASK);
    assert(reaper_prism_plan_order(
        invalid_task, 1U, NULL, 0U, ordered, 2U, &count, NULL
    ) == REAPER_PRISM_PLAN_INVALID_IDENTIFIER);
    assert(reaper_prism_plan_order(
        task, 1U, unknown, 1U, ordered, 2U, &count, NULL
    ) == REAPER_PRISM_PLAN_UNKNOWN_TASK);
    assert(reaper_prism_plan_order(
        task, 1U, self, 1U, ordered, 2U, &count, NULL
    ) == REAPER_PRISM_PLAN_SELF_DEPENDENCY);
    assert(reaper_prism_plan_order(
        pair, 2U, duplicate_edges, 2U, ordered, 2U, &count, NULL
    ) == REAPER_PRISM_PLAN_DUPLICATE_DEPENDENCY);
}

static void output_capacity_is_checked_before_writing(void) {
    const ReaperPrismTask tasks[] = {{"alpha"}, {"beta"}};
    size_t ordered[] = {17U, 23U};
    size_t count = 0U;

    assert(reaper_prism_plan_order(
        tasks, 2U, NULL, 0U, ordered, 1U, &count, NULL
    ) == REAPER_PRISM_PLAN_OUTPUT_TOO_SMALL);
    assert(count == 2U);
    assert(ordered[0] == 17U && ordered[1] == 23U);
}

static void empty_and_invalid_arguments_are_distinct(void) {
    size_t count = 99U;

    assert(reaper_prism_plan_order(
        NULL, 0U, NULL, 0U, NULL, 0U, &count, NULL
    ) == REAPER_PRISM_PLAN_OK);
    assert(count == 0U);
    assert(reaper_prism_plan_order(
        NULL, 1U, NULL, 0U, NULL, 0U, &count, NULL
    ) == REAPER_PRISM_PLAN_INVALID_ARGUMENT);
    assert(reaper_prism_plan_order(
        NULL, 0U, NULL, 0U, NULL, 0U, NULL, NULL
    ) == REAPER_PRISM_PLAN_INVALID_ARGUMENT);
}

static void limits_are_checked_before_reading_input(void) {
    ReaperPrismTask too_many[REAPER_PRISM_PLAN_MAX_TASKS + 1U] = {{"alpha"}};
    size_t count = 0U;

    assert(reaper_prism_plan_order(
        too_many, REAPER_PRISM_PLAN_MAX_TASKS + 1U, NULL, 0U,
        NULL, 0U, &count, NULL
    ) == REAPER_PRISM_PLAN_LIMIT_EXCEEDED);
    assert(count == 0U);
}

static void status_names_are_stable(void) {
    assert(reaper_prism_plan_status_name(REAPER_PRISM_PLAN_OK)[0] == 'o');
    assert(reaper_prism_plan_status_name(REAPER_PRISM_PLAN_CYCLE)[0] == 'c');
    assert(reaper_prism_plan_status_name((ReaperPrismPlanStatus)999)[0] == 'i');
}

int main(void) {
    stable_dependency_order();
    ready_tasks_use_lexical_tie_break();
    cycles_fail_without_partial_output();
    malformed_graphs_are_rejected();
    output_capacity_is_checked_before_writing();
    empty_and_invalid_arguments_are_distinct();
    limits_are_checked_before_reading_input();
    status_names_are_stable();
    puts("native prism plan tests: 8 groups passed");
    return 0;
}
