#include "reaper/volt15.h"
#include "reaper/intrinsics.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static void registry_is_complete_and_stable(void) {
    assert(reaper_volt15_module_count() == REAPER_VOLT15_MODULE_COUNT);
    for (size_t index = 0U; index < reaper_volt15_module_count(); ++index) {
        const ReaperVolt15Module *module = reaper_volt15_module_at(index);
        assert(module != NULL);
        assert(module->id == (uint32_t)(index + 1U));
        assert(module->slug != NULL && module->slug[0] != '\0');
        assert(module->category != NULL && module->category[0] != '\0');
        assert(module->title != NULL && module->title[0] != '\0');
        assert(module->archetype != NULL && module->archetype[0] != '\0');
        assert(module->accent_role != NULL && module->accent_role[0] != '\0');
    }
    assert(reaper_volt15_module_at(REAPER_VOLT15_MODULE_COUNT) == NULL);
    assert(reaper_volt15_find_id(1U) == reaper_volt15_module_at(0U));
    assert(reaper_volt15_find_id(15U) == reaper_volt15_module_at(14U));
    assert(reaper_volt15_find_id(0U) == NULL);
    assert(reaper_volt15_find_id(16U) == NULL);
    assert(reaper_volt15_find_slug("bento-grid") == reaper_volt15_module_at(1U));
    assert(reaper_volt15_find_slug("BENTO-GRID") == NULL);
    assert(reaper_volt15_find_selector("02") == reaper_volt15_module_at(1U));
    assert(reaper_volt15_find_selector("switchboard") == reaper_volt15_module_at(14U));
    assert(reaper_volt15_find_selector("0") == NULL);
    assert(reaper_volt15_find_selector("999999999999999999999") == NULL);
    assert(reaper_volt15_find_selector("missing") == NULL);
    assert(reaper_volt15_module_matches(reaper_volt15_module_at(1U), "GRID"));
    assert(reaper_volt15_module_matches(reaper_volt15_module_at(13U), "typography") == 0);
    assert(reaper_volt15_module_matches(reaper_volt15_module_at(13U), "POSTER"));
    assert(reaper_volt15_module_matches(reaper_volt15_module_at(0U), NULL));
}

static void context_and_abi_are_versioned(void) {
    ReaperVolt15Context context;
    ReaperVolt15Context invalid;
    ReaperVolt15Result result;
    ReaperVolt15Error error;

    reaper_volt15_context_init(&context);
    assert(context.abi_version == REAPER_VOLT15_ABI_VERSION);
    assert(context.struct_size == sizeof context);
    assert(context.seed == 2026U);
    assert(context.param == NULL);

    invalid = context;
    invalid.abi_version = 99U;
    memset(&result, 0xA5, sizeof result);
    assert(reaper_volt15_execute(1U, &invalid, &result, &error) ==
           REAPER_VOLT15_ABI_MISMATCH);
    assert(error.code == REAPER_VOLT15_ABI_MISMATCH);
    assert(result.abi_version == UINT32_C(0xA5A5A5A5));

    invalid = context;
    invalid.struct_size = (uint32_t)sizeof context - 1U;
    assert(reaper_volt15_execute(1U, &invalid, &result, &error) ==
           REAPER_VOLT15_ABI_MISMATCH);
}

static void all_fifteen_native_handlers_execute(void) {
    ReaperVolt15Context context;
    ReaperVolt15Result results[REAPER_VOLT15_MODULE_COUNT];
    ReaperVolt15Error error;
    size_t count = 0U;

    reaper_volt15_context_init(&context);
    assert(reaper_volt15_execute_all(NULL, &context, results,
                                     REAPER_VOLT15_MODULE_COUNT, &count, &error) ==
           REAPER_VOLT15_OK);
    assert(count == REAPER_VOLT15_MODULE_COUNT);

    for (size_t index = 0U; index < count; ++index) {
        assert(results[index].abi_version == REAPER_VOLT15_ABI_VERSION);
        assert(results[index].struct_size == sizeof results[index]);
        assert(results[index].module_id == (uint32_t)(index + 1U));
        assert(results[index].ok == 1U);
        assert(isfinite(results[index].score));
        assert(results[index].title[0] != '\0');
        assert(results[index].archetype[0] != '\0');
        assert(results[index].summary[0] != '\0');
    }

    assert(fabs(results[0].score - 18.4) < 1e-12);
    assert(fabs(results[1].score - 81.0) < 1e-12);
    assert(fabs(results[3].score - 98.25) < 1e-12);
    assert(fabs(results[4].score - 22.0) < 1e-12);
    assert(fabs(results[6].score - 88.5) < 1e-12);
    assert(fabs(results[7].score - 90.7) < 1e-12);
    assert(fabs(results[8].score - 99.4) < 1e-12);
    assert(fabs(results[9].score - 89.5) < 1e-12);
    assert(fabs(results[10].score - 48.0) < 1e-12);
    assert(fabs(results[11].score - 92.6) < 1e-12);
    assert(fabs(results[12].score - 90.0) < 1e-12);
    assert(fabs(results[13].score - 90.0) < 1e-12);
    assert(fabs(results[14].score - 96.0) < 1e-12);
}

static void seed_and_parameter_semantics_are_deterministic(void) {
    ReaperVolt15Context context;
    ReaperVolt15Result first;
    ReaperVolt15Result second;
    ReaperVolt15Error error;

    reaper_volt15_context_init(&context);
    context.param = "4";
    assert(reaper_volt15_execute(2U, &context, &first, &error) == REAPER_VOLT15_OK);
    assert(strstr(first.summary, "Grid 4x3 (12 cells)") != NULL);
    assert(fabs(first.score - 81.0) < 1e-12);

    context.seed = 7U;
    assert(reaper_volt15_execute(2U, &context, &second, &error) == REAPER_VOLT15_OK);
    assert(fabs(second.score - first.score) > 1e-12);
    assert(reaper_volt15_execute(2U, &context, &first, &error) == REAPER_VOLT15_OK);
    assert(first.score == second.score);
    assert(strcmp(first.summary, second.summary) == 0);

    context.seed = 2026U;
    context.param = "hello";
    assert(reaper_volt15_execute(3U, &context, &first, &error) == REAPER_VOLT15_OK);
    assert(strstr(first.summary, "checksum=0x4F9F2CAB") != NULL);
    assert(fabs(first.score - 72.3) < 1e-12);

    context.param = "0.85";
    assert(reaper_volt15_execute(6U, &context, &first, &error) == REAPER_VOLT15_OK);
    assert(fabs(first.score - sin(0.85 * 3.14159265358979323846 / 2.0) * 100.0) < 1e-9);
}

static void ids_slugs_and_filters_share_the_same_dispatcher(void) {
    ReaperVolt15Context context;
    ReaperVolt15Result by_id;
    ReaperVolt15Result by_slug;
    ReaperVolt15Result filtered[REAPER_VOLT15_MODULE_COUNT];
    ReaperVolt15Error error;
    size_t count = 0U;

    reaper_volt15_context_init(&context);
    context.param = "0.85";
    assert(reaper_volt15_execute(6U, &context, &by_id, &error) == REAPER_VOLT15_OK);
    assert(reaper_volt15_execute_by_slug("param-sandbox", &context, &by_slug, &error) ==
           REAPER_VOLT15_OK);
    assert(by_id.module_id == by_slug.module_id);
    assert(by_id.score == by_slug.score);
    assert(strcmp(by_id.summary, by_slug.summary) == 0);

    assert(reaper_volt15_execute_all("typography", &context, filtered,
                                     REAPER_VOLT15_MODULE_COUNT, &count, &error) ==
           REAPER_VOLT15_OK);
    assert(count == 2U);
    assert(filtered[0].module_id == 4U);
    assert(filtered[1].module_id == 14U);

    assert(reaper_volt15_execute_all("does-not-match", &context, NULL, 0U,
                                     &count, &error) == REAPER_VOLT15_OK);
    assert(count == 0U);
}

static void failures_are_checked_and_outputs_are_transactional(void) {
    ReaperVolt15Context context;
    ReaperVolt15Context invalid;
    ReaperVolt15Result result;
    ReaperVolt15Result results[2];
    ReaperVolt15Result before[2];
    ReaperVolt15Error error;
    size_t count = 777U;

    reaper_volt15_context_init(&context);
    memset(&result, 0x5A, sizeof result);
    assert(reaper_volt15_execute(99U, &context, &result, &error) ==
           REAPER_VOLT15_NOT_FOUND);
    assert(result.abi_version == UINT32_C(0x5A5A5A5A));

    context.param = "0.58junk";
    assert(reaper_volt15_execute(1U, &context, &result, &error) ==
           REAPER_VOLT15_INVALID_PARAMETER);
    assert(error.module_id == 1U);
    assert(result.abi_version == UINT32_C(0x5A5A5A5A));

    context.param = "1e999";
    assert(reaper_volt15_execute(6U, &context, &result, &error) ==
           REAPER_VOLT15_INVALID_PARAMETER);

    context.param = "not-a-number";
    assert(reaper_volt15_execute(2U, &context, &result, NULL) ==
           REAPER_VOLT15_INVALID_PARAMETER);

    context.param = NULL;
    memset(results, 0xA5, sizeof results);
    (void)memcpy(before, results, sizeof results);
    assert(reaper_volt15_execute_all(NULL, &context, results, 2U, &count, &error) ==
           REAPER_VOLT15_CAPACITY);
    assert(count == 0U);
    assert(memcmp(results, before, sizeof results) == 0);

    invalid = context;
    invalid.param = "12345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890";
    assert(reaper_volt15_execute(1U, &invalid, &result, &error) ==
           REAPER_VOLT15_INVALID_PARAMETER);
}

static void reports_are_bounded_and_escape_untrusted_text(void) {
    ReaperVolt15Context context;
    ReaperVolt15Result result;
    ReaperVolt15Error error;
    const char hostile[] = "x\"'><script>&\nnext";
    size_t json_required = 0U;
    size_t html_required = 0U;
    char json[8192];
    char html[8192];
    char too_small[8] = "keep";

    reaper_volt15_context_init(&context);
    context.param = hostile;
    assert(reaper_volt15_execute(5U, &context, &result, &error) == REAPER_VOLT15_OK);

    assert(reaper_volt15_render_json(&result, 1U, NULL, 0U,
                                    &json_required, &error) == REAPER_VOLT15_OK);
    assert(json_required > 1U && json_required <= sizeof json);
    assert(reaper_volt15_render_json(&result, 1U, too_small, sizeof too_small,
                                    &json_required, &error) == REAPER_VOLT15_CAPACITY);
    assert(strcmp(too_small, "keep") == 0);

    assert(reaper_volt15_render_json(&result, 1U, json, sizeof json,
                                    &json_required, &error) == REAPER_VOLT15_OK);
    assert(strstr(json, "\"schema\":\"reaper.volt15.report/v1\"") != NULL);
    assert(strstr(json, "x\\\"'><script>&\\nnext") != NULL);
    assert(strstr(json, "x\"'><script>&\nnext") == NULL);
    assert(strstr(json, "\\\"") != NULL);
    assert(strstr(json, "\\u003C") == NULL); /* JSON preserves UTF-8 and escapes only JSON-required bytes. */
    assert(strstr(json, "\\nnext") != NULL);

    assert(reaper_volt15_render_html(&result, 1U, NULL, 0U,
                                    &html_required, &error) == REAPER_VOLT15_OK);
    assert(html_required > 1U && html_required <= sizeof html);
    assert(reaper_volt15_render_html(&result, 1U, html, sizeof html,
                                    &html_required, &error) == REAPER_VOLT15_OK);
    assert(strstr(html, "&lt;script&gt;") != NULL);
    assert(strstr(html, "&quot;") != NULL);
    assert(strstr(html, "&#39;") != NULL);
    assert(strstr(html, "&amp;") != NULL);
    assert(strstr(html, "<script>") == NULL);
}

static void intrinsic_dispatch_requires_target_effects_and_capabilities(void) {
    ReaperVolt15Context context;
    ReaperVolt15Result result;
    ReaperVolt15Error error;
    const uint64_t effects =
        REAPER_INTRINSIC_EFFECT_MEMORY_READ |
        REAPER_INTRINSIC_EFFECT_MEMORY_WRITE;

    reaper_volt15_context_init(&context);
    context.param = "0.85";
    memset(&result, 0xA5, sizeof result);

    assert(reaper_volt15_execute_authorized(
        6U, &context, REAPER_INTRINSIC_TARGET_HOSTED, effects,
        REAPER_INTRINSIC_CAP_MEMORY_ACCESS, &result, &error) == REAPER_VOLT15_OK);
    assert(result.module_id == 6U);
    assert(result.abi_version == REAPER_VOLT15_ABI_VERSION);
    assert(result.score > 90.0 && result.score < 100.0);

    memset(&result, 0xA5, sizeof result);
    assert(reaper_volt15_execute_authorized(
        6U, &context, REAPER_INTRINSIC_TARGET_HOSTED,
        REAPER_INTRINSIC_EFFECT_MEMORY_READ,
        REAPER_INTRINSIC_CAP_MEMORY_ACCESS, &result, &error) ==
        REAPER_VOLT15_EFFECT_DENIED);
    assert(error.code == REAPER_VOLT15_EFFECT_DENIED);
    assert(result.abi_version == UINT32_C(0xA5A5A5A5));

    assert(reaper_volt15_execute_authorized(
        6U, &context, REAPER_INTRINSIC_TARGET_HOSTED, effects, 0U,
        &result, &error) == REAPER_VOLT15_CAPABILITY_DENIED);
    assert(result.abi_version == UINT32_C(0xA5A5A5A5));

    assert(reaper_volt15_execute_authorized(
        6U, &context, REAPER_INTRINSIC_TARGET_WASM32, effects,
        REAPER_INTRINSIC_CAP_MEMORY_ACCESS, &result, &error) ==
        REAPER_VOLT15_TARGET_DENIED);
    assert(result.abi_version == UINT32_C(0xA5A5A5A5));

    assert(reaper_volt15_execute_authorized(
        99U, &context, REAPER_INTRINSIC_TARGET_HOSTED, effects,
        REAPER_INTRINSIC_CAP_MEMORY_ACCESS, &result, &error) ==
        REAPER_VOLT15_NOT_FOUND);
}

static void report_renderer_rejects_forged_results(void) {
    ReaperVolt15Context context;
    ReaperVolt15Result result;
    ReaperVolt15Error error;
    size_t required = 0U;
    char output[4096] = "untouched";

    reaper_volt15_context_init(&context);
    assert(reaper_volt15_execute(1U, &context, &result, &error) == REAPER_VOLT15_OK);
    result.title[0] = 'X';
    assert(reaper_volt15_render_json(&result, 1U, output, sizeof output,
                                    &required, &error) == REAPER_VOLT15_INVALID_RESULT);
    assert(strcmp(output, "untouched") == 0);
}

int main(void) {
    registry_is_complete_and_stable();
    context_and_abi_are_versioned();
    all_fifteen_native_handlers_execute();
    seed_and_parameter_semantics_are_deterministic();
    ids_slugs_and_filters_share_the_same_dispatcher();
    failures_are_checked_and_outputs_are_transactional();
    reports_are_bounded_and_escape_untrusted_text();
    intrinsic_dispatch_requires_target_effects_and_capabilities();
    report_renderer_rejects_forged_results();
    puts("native VOLT15 backend tests: 9 groups passed (15 handlers + intrinsic dispatch)");
    return 0;
}
