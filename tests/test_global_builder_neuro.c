#include "reaper/global_builder_neuro.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    ReaperNeuroMatch matches[8];
    ReaperNeuroAction action;
    const ReaperNeuroFunction *function;
    size_t count;
    char oversized_query[REAPER_NEURO_QUERY_MAX + 1u];

    assert(reaper_neuro_function_count() == 456u);
    assert(reaper_neuro_family_count() == 24u);
    assert(reaper_neuro_catalog_validate());
    assert(reaper_neuro_function_at(0u) != NULL);
    assert(reaper_neuro_function_at(455u) != NULL);
    assert(reaper_neuro_function_at(456u) == NULL);
    assert(reaper_neuro_family_at(24u) == NULL);

    function = reaper_neuro_find("NFX-001");
    assert(function != NULL);
    assert(strcmp(function->name, "neuro_project_fingerprint") == 0);
    assert(reaper_neuro_find("neuro_project_fingerprint") == function);
    assert(reaper_neuro_find("NFX-999") == NULL);
    assert(reaper_neuro_find(NULL) == NULL);

    count = reaper_neuro_recommend("project fingerprint", 19u, matches, 8u);
    assert(count > 0u);
    assert(strcmp(matches[0].function->name, "neuro_project_fingerprint") == 0);
    assert(matches[0].confidence > 0u);
    assert(matches[0].matched_terms == 2u);

    count = reaper_neuro_recommend("UI layout compose", 17u, matches, 8u);
    assert(count > 0u);
    assert(strcmp(matches[0].function->name, "neuro_ui_layout_compose") == 0);

    count = reaper_neuro_recommend("release package checksum", 24u, matches, 1u);
    assert(count == 1u);
    assert(matches[0].confidence > 0u);

    assert(reaper_neuro_recommend(NULL, 10u, matches, 8u) == 0u);
    assert(reaper_neuro_recommend("x", 0u, matches, 8u) == 0u);
    assert(reaper_neuro_recommend("x", REAPER_NEURO_QUERY_MAX + 1u,
                                  matches, 8u) == 0u);
    assert(reaper_neuro_recommend("x", 1u, NULL, 8u) == 0u);
    assert(reaper_neuro_recommend("x", 1u, matches, 0u) == 0u);
    memset(oversized_query, 'a', sizeof(oversized_query));
    assert(reaper_neuro_recommend(oversized_query, sizeof(oversized_query),
                                  matches, 8u) == 0u);

    assert(reaper_neuro_prepare("NFX-001", NULL, 0u, &action) ==
           REAPER_NEURO_STATUS_OK);
    assert(action.function == function);
    assert(action.preview_only == 1u);
    assert(action.confirmation_required == 0u);

    function = reaper_neuro_find("neuro_code_scaffold_generate");
    assert(function != NULL);
    assert(function->effect == REAPER_NEURO_EFFECT_WORKSPACE_PREVIEW);
    assert(reaper_neuro_prepare(function->id, "{}", 2u, &action) ==
           REAPER_NEURO_STATUS_OK);
    assert(action.preview_only == 1u);
    assert(action.confirmation_required == 1u);
    assert(action.request_payload_size == 2u);
    assert(strcmp(action.request_payload, "{}") == 0);

    assert(reaper_neuro_prepare("NFX-999", NULL, 0u, &action) ==
           REAPER_NEURO_STATUS_NOT_FOUND);
    assert(reaper_neuro_prepare("NFX-001", NULL, 2u, &action) ==
           REAPER_NEURO_STATUS_INVALID_ARGUMENT);
    assert(reaper_neuro_prepare("NFX-001", "x",
                                REAPER_NEURO_PAYLOAD_MAX + 1u, &action) ==
           REAPER_NEURO_STATUS_LIMIT_EXCEEDED);
    assert(reaper_neuro_prepare("NFX-001", NULL, 0u, NULL) ==
           REAPER_NEURO_STATUS_INVALID_ARGUMENT);

    puts("Reaper Global Native Builder NeuroForge 456 tests passed.");
    return 0;
}
