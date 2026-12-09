#include "reaper/akira_world.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef REAPER_AKIRA_WORLD_FIXTURE_PATH
#error "REAPER_AKIRA_WORLD_FIXTURE_PATH must point to the canonical JSON fixture"
#endif

static char *read_fixture(size_t *out_length)
{
    FILE *input = fopen(REAPER_AKIRA_WORLD_FIXTURE_PATH, "rb");
    assert(input != NULL);
    assert(fseek(input, 0L, SEEK_END) == 0);
    const long file_length = ftell(input);
    assert(file_length > 0L);
    assert((unsigned long)file_length <= 16UL * 1024UL * 1024UL);
    assert(fseek(input, 0L, SEEK_SET) == 0);
    char *bytes = (char *)malloc((size_t)file_length + 1u);
    assert(bytes != NULL);
    assert(fread(bytes, 1u, (size_t)file_length, input) == (size_t)file_length);
    bytes[(size_t)file_length] = '\0';
    assert(fclose(input) == 0);
    *out_length = (size_t)file_length;
    return bytes;
}

static char *replace_once(const char *source, const char *before, const char *after,
                          size_t *out_length)
{
    const char *match = strstr(source, before);
    assert(match != NULL);
    const size_t prefix_length = (size_t)(match - source);
    const size_t before_length = strlen(before);
    const size_t after_length = strlen(after);
    const size_t suffix_length = strlen(match + before_length);
    char *result = (char *)malloc(prefix_length + after_length + suffix_length + 1u);
    assert(result != NULL);
    memcpy(result, source, prefix_length);
    memcpy(result + prefix_length, after, after_length);
    memcpy(result + prefix_length + after_length, match + before_length, suffix_length);
    result[prefix_length + after_length + suffix_length] = '\0';
    *out_length = prefix_length + after_length + suffix_length;
    return result;
}

static void expect_failure(const char *json, size_t length,
                           ReaperAkiraWorldErrorCode expected_code)
{
    ReaperAkiraWorld world = {0};
    ReaperAkiraWorldError error = {0};
    assert(!reaper_akira_world_load_json(json, length, &world, &error));
    assert(error.code == expected_code);
    assert(world.loaded == 0);
    assert(world.document.nodes == NULL);
}

static void test_valid_world_and_queries(const char *json, size_t length)
{
    ReaperAkiraWorld world = {0};
    ReaperAkiraWorldError error = {0};
    ReaperAkiraCharacterView tetsuo = {0};
    ReaperAkiraEventView catastrophe = {0};

    assert(reaper_akira_world_load_json(json, length, &world, &error));
    assert(world.loaded == 1);
    assert(world.counts.sources == 1u);
    assert(world.counts.continuities == 3u);
    assert(world.counts.places == 5u);
    assert(world.counts.factions == 7u);
    assert(world.counts.characters == 9u);
    assert(world.counts.phenomena == 7u);
    assert(world.counts.events == 8u);
    assert(world.counts.relationships == 7u);
    assert(world.counts.themes == 5u);

    assert(reaper_akira_world_find_character(&world, "tetsuo", &tetsuo));
    assert(strcmp(tetsuo.name, "Тэцуо Сима") == 0);
    assert(strcmp(tetsuo.scope, "shared") == 0);
    assert(strstr(tetsuo.motivation, "признания") != NULL);
    assert(!reaper_akira_world_find_character(&world, "missing_character", &tetsuo));

    assert(reaper_akira_world_find_event(&world, "tokyo_1988_incident", &catastrophe));
    assert(strcmp(catastrophe.time_kind, "exact_date") == 0);
    assert(strcmp(catastrophe.time_value, "1988-07-16") == 0);
    assert(catastrophe.order == 20u);
    assert(!reaper_akira_world_find_event(&world, "missing_event", &catastrophe));

    reaper_akira_world_free(&world);
    assert(world.loaded == 0);
    assert(world.document.nodes == NULL);
}

static void test_duplicate_character_id(const char *json)
{
    size_t length = 0u;
    char *broken = replace_once(json, "\"id\": \"masaru\"", "\"id\": \"tetsuo\"", &length);
    expect_failure(broken, length, REAPER_AKIRA_WORLD_DUPLICATE_ID);
    free(broken);
}

static void test_unknown_character_reference(const char *json)
{
    size_t length = 0u;
    char *broken = replace_once(
        json,
        "\"character_ids\": [\n        \"shikishima\"\n      ]",
        "\"character_ids\": [\n        \"unknown_officer\"\n      ]",
        &length
    );
    expect_failure(broken, length, REAPER_AKIRA_WORLD_REFERENCE_ERROR);
    free(broken);
}

static void test_invalid_calendar_date(const char *json)
{
    size_t length = 0u;
    char *broken = replace_once(json, "1988-07-16", "1988-02-30", &length);
    expect_failure(broken, length, REAPER_AKIRA_WORLD_TIME_ERROR);
    free(broken);
}

static void test_non_predecessor_event_reference(const char *json)
{
    size_t length = 0u;
    char *broken = replace_once(
        json,
        "\\"cause_event_ids\\": [],\\n      \\"actor_ids\\": [\\n        \\"akira\\"",
        "\\"cause_event_ids\\": [\\n        \\"akira_stadium_confrontation\\"\\n      ],\\n      \\"actor_ids\\": [\\n        \\"akira\\"",
        &length
    );
    expect_failure(broken, length, REAPER_AKIRA_WORLD_TIME_ERROR);
    free(broken);
}

static void test_causal_cycle(const char *json)
{
    size_t first_length = 0u;
    char *first = replace_once(
        json,
        "\\"cause_event_ids\\": [],\\n      \\"actor_ids\\": [\\n        \\"akira\\"",
        "\\"cause_event_ids\\": [\\n        \\"akira_stadium_confrontation\\"\\n      ],\\n      \\"actor_ids\\": [\\n        \\"akira\\"",
        &first_length
    );
    size_t second_length = 0u;
    char *broken = replace_once(
        first,
        "\\"cause_event_ids\\": [\\n        \\"tetsuo_awakening\\"\\n      ],\\n      \\"actor_ids\\": [\\n        \\"kaneda\\"",
        "\\"cause_event_ids\\": [\\n        \\"esper_research_begins\\"\\n      ],\\n      \\"actor_ids\\": [\\n        \\"kaneda\\"",
        &second_length
    );
    expect_failure(broken, second_length, REAPER_AKIRA_WORLD_CAUSAL_CYCLE);
    free(broken);
    free(first);
}

static void test_unknown_fields_and_duplicate_references(const char *json)
{
    size_t length = 0u;
    char *unknown_root = replace_once(
        json,
        "\"schema\": \"reaper.akira-world-ir/v1\"",
        "\"unexpected_root_field\": true,\n  \"schema\": \"reaper.akira-world-ir/v1\"",
        &length
    );
    expect_failure(unknown_root, length, REAPER_AKIRA_WORLD_SCHEMA_ERROR);
    free(unknown_root);

    char *unknown_record = replace_once(
        json,
        "\"title\": \"Начало исследований психического потенциала детей\"",
        "\"unknown_event_property\": true,\n      \"title\": \"Начало исследований психического потенциала детей\"",
        &length
    );
    expect_failure(unknown_record, length, REAPER_AKIRA_WORLD_SCHEMA_ERROR);
    free(unknown_record);

    char *duplicate_reference = replace_once(
        json,
        "\"ability_ids\": [\n        \"psychokinesis\",\n        \"energy_release\"",
        "\"ability_ids\": [\n        \"psychokinesis\",\n        \"psychokinesis\"",
        &length
    );
    expect_failure(duplicate_reference, length, REAPER_AKIRA_WORLD_REFERENCE_ERROR);
    free(duplicate_reference);
}

static void test_wrong_schema_and_invalid_json(const char *json, size_t length)
{
    size_t changed_length = 0u;
    char *wrong_schema = replace_once(
        json, "reaper.akira-world-ir/v1", "reaper.akira-world-ir/v9",
        &changed_length
    );
    expect_failure(wrong_schema, changed_length, REAPER_AKIRA_WORLD_SCHEMA_ERROR);
    free(wrong_schema);

    expect_failure("{\"schema\":", 10u, REAPER_AKIRA_WORLD_JSON_ERROR);
    const char *duplicate_key_json = "{\"schema\":\"a\",\"schema\":\"b\"}";
    expect_failure(duplicate_key_json, strlen(duplicate_key_json),
                   REAPER_AKIRA_WORLD_JSON_ERROR);
    (void)length;
}

int main(void)
{
    size_t length = 0u;
    char *json = read_fixture(&length);

    test_valid_world_and_queries(json, length);
    test_duplicate_character_id(json);
    test_unknown_character_reference(json);
    test_invalid_calendar_date(json);
    test_non_predecessor_event_reference(json);
    test_causal_cycle(json);
    test_unknown_fields_and_duplicate_references(json);
    test_wrong_schema_and_invalid_json(json, length);

    free(json);
    return 0;
}
