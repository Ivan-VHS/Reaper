#include "reaper/intent.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static ReaperIntentValue null_value(void)
{
    ReaperIntentValue value = {0};
    value.kind = REAPER_INTENT_VALUE_NULL;
    return value;
}

static ReaperIntentValue integer_value(int64_t number)
{
    ReaperIntentValue value = {0};
    value.kind = REAPER_INTENT_VALUE_I64;
    value.as.i64 = number;
    return value;
}

static ReaperIntentValue text_value(const char *text)
{
    ReaperIntentValue value = {0};
    value.kind = REAPER_INTENT_VALUE_TEXT;
    value.as.text.data = text;
    value.as.text.length = strlen(text);
    return value;
}

static void safe_get_test(void)
{
    const ReaperIntentValue values[] = {
        { .kind = REAPER_INTENT_VALUE_I64, .as.i64 = 0 },
        { .kind = REAPER_INTENT_VALUE_NULL }
    };
    ReaperIntentGetResult result;
    ReaperIntentError error;

    assert(reaper_intent_get_at(values, 2u, 0u, &result, &error));
    assert(result.status == REAPER_INTENT_GET_FOUND);
    assert(result.value.as.i64 == 0);

    assert(reaper_intent_get_at(values, 2u, 1u, &result, &error));
    assert(result.status == REAPER_INTENT_GET_EXPLICIT_NULL);
    assert(result.value.kind == REAPER_INTENT_VALUE_NULL);

    assert(reaper_intent_get_at(values, 2u, 2u, &result, &error));
    assert(result.status == REAPER_INTENT_GET_MISSING);
    assert(result.source_index == 2u);

    assert(reaper_intent_get_at(NULL, 0u, 0u, &result, &error));
    assert(result.status == REAPER_INTENT_GET_MISSING);
}

static void channel_projection_test(void)
{
    const ReaperIntentRecord records[] = {
        { REAPER_INTENT_STREAM_STREAM, "event", { .kind = REAPER_INTENT_VALUE_I64, .as.i64 = 1 }, 0u },
        { REAPER_INTENT_STREAM_STEM, "root.a", { .kind = REAPER_INTENT_VALUE_TEXT, .as.text = { "alpha", 5u } }, 1u },
        { REAPER_INTENT_STREAM_STEAM, "activate", { .kind = REAPER_INTENT_VALUE_BOOL, .as.boolean = 1 }, 2u },
        { REAPER_INTENT_STREAM_STEM, "root.b", { .kind = REAPER_INTENT_VALUE_TEXT, .as.text = { "beta", 4u } }, 3u },
        { REAPER_INTENT_STREAM_INITIATIVE, "intent", { .kind = REAPER_INTENT_VALUE_TEXT, .as.text = { "inspect", 7u } }, 4u }
    };
    ReaperIntentRecord selected[5];
    ReaperIntentError error;
    size_t count = 0u;

    assert(reaper_intent_get_stem(records, 5u, selected, 5u, &count, &error));
    assert(count == 2u);
    assert(strcmp(selected[0].key, "root.a") == 0);
    assert(strcmp(selected[1].key, "root.b") == 0);

    assert(reaper_intent_get_steam(records, 5u, selected, 5u, &count, &error));
    assert(count == 1u && strcmp(selected[0].key, "activate") == 0);

    assert(reaper_intent_get_stream(records, 5u, selected, 5u, &count, &error));
    assert(count == 1u && selected[0].source_order == 0u);

    assert(reaper_intent_get_initiative(records, 5u, selected, 5u, &count, &error));
    assert(count == 1u && strcmp(selected[0].key, "intent") == 0);

    assert(!reaper_intent_get_stem(records, 5u, selected, 1u, &count, &error));
    assert(error.code == REAPER_INTENT_ERROR_BUFFER_TOO_SMALL);
}

static void decart_test(void)
{
    const ReaperIntentValue first[] = {
        { .kind = REAPER_INTENT_VALUE_I64, .as.i64 = 1 },
        { .kind = REAPER_INTENT_VALUE_I64, .as.i64 = 2 }
    };
    const ReaperIntentValue second[] = {
        { .kind = REAPER_INTENT_VALUE_TEXT, .as.text = { "x", 1u } },
        { .kind = REAPER_INTENT_VALUE_TEXT, .as.text = { "y", 1u } },
        { .kind = REAPER_INTENT_VALUE_TEXT, .as.text = { "z", 1u } }
    };
    const ReaperIntentDimension dimensions[] = {
        { first, 2u },
        { second, 3u }
    };
    ReaperIntentValue output[6];
    ReaperIntentDecartResult result;
    ReaperIntentError error;

    assert(reaper_intent_decart_l(dimensions, 2u, 6u,
        output, 6u, &result, &error));
    assert(result.tuple_count == 6u && result.dimension_count == 2u);
    assert(output[0].as.i64 == 1 && output[0u + 1u].as.text.data[0] == 'x');
    assert(output[2].as.i64 == 1 && output[3].as.text.data[0] == 'y');
    assert(output[4].as.i64 == 1 && output[5].as.text.data[0] == 'z');
    assert(output[6u - 2u].as.i64 == 2);
    assert(output[6u - 1u].as.text.data[0] == 'z');

    {
        ReaperIntentValue canary[1] = { { .kind = REAPER_INTENT_VALUE_I64, .as.i64 = 99 } };
        assert(!reaper_intent_decart_l(dimensions, 2u, 5u,
            canary, 1u, &result, &error));
        assert(error.code == REAPER_INTENT_ERROR_LIMIT);
        assert(canary[0].as.i64 == 99);
    }

    {
        ReaperIntentDimension empty = { NULL, 0u };
        assert(reaper_intent_decart_l(&empty, 1u, 4u,
            NULL, 0u, &result, &error));
        assert(result.tuple_count == 0u);
    }

    assert(reaper_intent_decart_l(NULL, 0u, 1u,
        NULL, 0u, &result, &error));
    assert(result.tuple_count == 1u && result.dimension_count == 0u);
}

static void completeness_test(void)
{
    const char *required_operations[] = { "get", "decart", "stream" };
    const char *available_operations[] = { "get", "decart" };
    const char *required_includes[] = { "core", "null-guard" };
    const char *available_includes[] = { "core" };
    const ReaperIntentNameSet required_ops = { required_operations, 3u };
    const ReaperIntentNameSet available_ops = { available_operations, 2u };
    const ReaperIntentNameSet required_inc = { required_includes, 2u };
    const ReaperIntentNameSet available_inc = { available_includes, 1u };
    const char *missing_ops[3] = { NULL, NULL, NULL };
    const char *missing_inc[2] = { NULL, NULL };
    ReaperIntentCompleteness result;
    ReaperIntentError error;

    assert(reaper_intent_complete_all(required_ops, available_ops,
        required_inc, available_inc,
        (ReaperIntentNameBuffer){ missing_ops, 3u },
        (ReaperIntentNameBuffer){ missing_inc, 2u },
        &result, &error));
    assert(result.complete == 0);
    assert(result.missing_operation_count == 1u);
    assert(result.missing_include_count == 1u);
    assert(strcmp(missing_ops[0], "stream") == 0);
    assert(strcmp(missing_inc[0], "null-guard") == 0);

    {
        const char *all_operations[] = { "get", "decart", "stream" };
        const ReaperIntentNameSet all_ops = { all_operations, 3u };
        assert(reaper_intent_complete_all(required_ops, all_ops,
            required_inc, required_inc,
            (ReaperIntentNameBuffer){ NULL, 0u },
            (ReaperIntentNameBuffer){ NULL, 0u },
            &result, &error));
        assert(result.complete == 1);
        assert(result.missing_operation_count == 0u);
        assert(result.missing_include_count == 0u);
    }
}

static void method_and_sanctuary_test(void)
{
    ReaperIntentValue expected = text_value("same");
    ReaperIntentValue observed = text_value("same");
    ReaperIntentValue different = text_value("other");
    ReaperIntentError error;
    int matches = 0;
    int sanctuary = 0;

    assert(reaper_intent_method_example(&expected, &observed, &matches, &error));
    assert(matches == 1);
    assert(reaper_intent_method_example(&expected, &different, &matches, &error));
    assert(matches == 0);

    assert(reaper_intent_function_sanctuary(0u, &sanctuary, &error));
    assert(sanctuary == 1);
    assert(reaper_intent_function_sanctuary(REAPER_INTENT_EFFECT_IO, &sanctuary, &error));
    assert(sanctuary == 0);
    assert(!reaper_intent_function_sanctuary(UINT32_C(1) << 12, &sanctuary, &error));
    assert(error.code == REAPER_INTENT_ERROR_UNKNOWN_EFFECT);
}

static void framework_create_test(void)
{
    ReaperIntentFramework framework;
    ReaperIntentError error;
    assert(reaper_intent_framework_create(4096u, &framework, &error));
    assert(framework.abi_version == REAPER_INTENT_ABI_VERSION);
    assert(framework.maximum_dimensions == REAPER_INTENT_MAX_DIMENSIONS);
    assert(framework.maximum_combinations == 4096u);
    assert(framework.null_policy == REAPER_INTENT_NULL_EXPLICIT);
    assert(framework.permitted_effects == 0u);
    assert(framework.deterministic_order == 1);
    assert(framework.transactional_output == 1);
    assert(!reaper_intent_framework_create(0u, &framework, &error));
}

int main(void)
{
    safe_get_test();
    channel_projection_test();
    decart_test();
    completeness_test();
    method_and_sanctuary_test();
    framework_create_test();
    puts("native intent framework tests: 6 groups passed");
    return 0;
}
