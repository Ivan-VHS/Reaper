#include "reaper/discourse.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static ReaperDiscourseEnvelope valid_envelope(void) {
    ReaperDiscourseEnvelope value = {0};
    value.abi_version = REAPER_DISCOURSE_ABI_VERSION;
    value.message_id = "memo-404";
    value.message_id_bytes = sizeof "memo-404" - 1u;
    value.core = "Initial statement";
    value.core_bytes = sizeof "Initial statement" - 1u;
    value.body = "Revised statement";
    value.body_bytes = sizeof "Revised statement" - 1u;
    value.facet_count = REAPER_DISCOURSE_MAX_FACETS;
    value.amendment_count = REAPER_DISCOURSE_MAX_AMENDMENTS;
    value.preamble_count = REAPER_DISCOURSE_MAX_PREAMBLE;
    value.route_mode = REAPER_DISCOURSE_ROUTE_NORMAL;
    value.route_state = REAPER_DISCOURSE_STATE_ALLOWED;
    value.jurisdiction = "general";
    value.jurisdiction_bytes = sizeof "general" - 1u;
    value.allowed_topic_count = REAPER_DISCOURSE_MAX_TOPICS;
    value.hum_mode = REAPER_DISCOURSE_HUM_OFF;
    return value;
}

static void test_operator_registry(void) {
    const ReaperDiscourseOperator *item;

    assert(reaper_discourse_operator_count() == 7u);
    item = reaper_discourse_operator_at(0u);
    assert(item != NULL && item->id == REAPER_DISCOURSE_OPERATOR_FACETATOR);
    assert(strcmp(item->name, "facetator") == 0);
    item = reaper_discourse_operator_find("vetograph");
    assert(item != NULL && item->id == REAPER_DISCOURSE_OPERATOR_VETOGRAPH);
    item = reaper_discourse_operator_find("hum_regulator");
    assert(item != NULL && item->id == REAPER_DISCOURSE_OPERATOR_HUM_REGULATOR);
    assert(reaper_discourse_operator_find("unknown") == NULL);
    assert(reaper_discourse_operator_find(NULL) == NULL);
    assert(reaper_discourse_operator_at(7u) == NULL);
}

static void test_valid_envelope_and_collection_boundaries(void) {
    ReaperDiscourseEnvelope value = valid_envelope();
    ReaperDiscourseError error;

    assert(reaper_discourse_validate(&value, &error) == REAPER_DISCOURSE_OK);
    assert(error.status == REAPER_DISCOURSE_OK);
    assert(error.field == NULL);

    value.facet_count = REAPER_DISCOURSE_MAX_FACETS + 1u;
    assert(reaper_discourse_validate(&value, &error) == REAPER_DISCOURSE_RESOURCE_LIMIT);
    assert(strcmp(error.field, "record_count") == 0);
}

static void test_route_state_machine(void) {
    ReaperDiscourseEnvelope value = valid_envelope();
    ReaperDiscourseError error;

    value.route_mode = REAPER_DISCOURSE_ROUTE_PRELIMINARY;
    value.route_state = REAPER_DISCOURSE_STATE_VETOED;
    assert(reaper_discourse_validate(&value, &error) == REAPER_DISCOURSE_INVALID_ROUTE);

    value.route_reason = "authority check";
    value.route_reason_bytes = sizeof "authority check" - 1u;
    assert(reaper_discourse_validate(&value, &error) == REAPER_DISCOURSE_OK);

    value.route_mode = REAPER_DISCOURSE_ROUTE_SUSPENSIVE;
    value.route_state = REAPER_DISCOURSE_STATE_DEFERRED;
    assert(reaper_discourse_validate(&value, &error) == REAPER_DISCOURSE_OK);

    value.route_mode = REAPER_DISCOURSE_ROUTE_DEFLECT;
    value.route_state = REAPER_DISCOURSE_STATE_DEFLECTED;
    assert(reaper_discourse_validate(&value, &error) == REAPER_DISCOURSE_INVALID_ROUTE);

    value.alternate_route = "appendix";
    value.alternate_route_bytes = sizeof "appendix" - 1u;
    assert(reaper_discourse_validate(&value, &error) == REAPER_DISCOURSE_OK);

    value.route_state = REAPER_DISCOURSE_STATE_VETOED;
    assert(reaper_discourse_validate(&value, &error) == REAPER_DISCOURSE_INVALID_ROUTE);
}

static void test_empty_explicit_jurisdiction_rejected(void) {
    ReaperDiscourseEnvelope value = valid_envelope();
    ReaperDiscourseError error;

    value.allowed_topic_count = 0u;
    assert(reaper_discourse_validate(&value, &error) == REAPER_DISCOURSE_OK);

    value.jurisdiction = "policy";
    value.jurisdiction_bytes = sizeof "policy" - 1u;
    assert(reaper_discourse_validate(&value, &error) == REAPER_DISCOURSE_INVALID_JURISDICTION);
    assert(strcmp(error.field, "jurisdiction") == 0);
}

static void test_local_focus_lifecycle(void) {
    ReaperDiscourseEnvelope value = valid_envelope();
    ReaperDiscourseError error;

    value.landing_target = "line-18";
    value.landing_target_bytes = sizeof "line-18" - 1u;
    value.landing_observation = "Inspect one local source span.";
    value.landing_observation_bytes = sizeof "Inspect one local source span." - 1u;
    value.landing_steps_remaining = REAPER_DISCOURSE_MAX_LANDING_STEPS;
    assert(reaper_discourse_validate(&value, &error) == REAPER_DISCOURSE_OK);

    value.landing_steps_remaining = REAPER_DISCOURSE_MAX_LANDING_STEPS + 1u;
    assert(reaper_discourse_validate(&value, &error) == REAPER_DISCOURSE_RESOURCE_LIMIT);

    value.landing_steps_remaining = 0u;
    assert(reaper_discourse_validate(&value, &error) == REAPER_DISCOURSE_INVALID_LANDING);
}

static void test_utf8_character_bounds(void) {
    static const char unicode_id[] = "\xD0\xBC\xD0\xB5\xD0\xBC\xD0\xBE-01";
    static const char invalid_utf8[] = "\xC0\xAF";
    char too_many_unicode_characters[65u * 2u];
    size_t index;
    ReaperDiscourseEnvelope value = valid_envelope();
    ReaperDiscourseError error;

    value.message_id = unicode_id;
    value.message_id_bytes = sizeof unicode_id - 1u;
    assert(reaper_discourse_validate(&value, &error) == REAPER_DISCOURSE_OK);

    value.message_id = invalid_utf8;
    value.message_id_bytes = sizeof invalid_utf8 - 1u;
    assert(reaper_discourse_validate(&value, &error) == REAPER_DISCOURSE_INVALID_IDENTITY);

    for (index = 0u; index < 65u; ++index) {
        too_many_unicode_characters[index * 2u] = (char)0xD1;
        too_many_unicode_characters[index * 2u + 1u] = (char)0x8F;
    }
    value = valid_envelope();
    value.message_id = too_many_unicode_characters;
    value.message_id_bytes = sizeof too_many_unicode_characters;
    assert(reaper_discourse_validate(&value, &error) == REAPER_DISCOURSE_INVALID_IDENTITY);
}

static void test_hum_modes_and_invalid_text(void) {
    ReaperDiscourseEnvelope value = valid_envelope();
    ReaperDiscourseError error;

    value.hum_mode = REAPER_DISCOURSE_HUM_STEADY;
    value.hum_density = 35u;
    value.hum_cadence = 60u;
    assert(reaper_discourse_validate(&value, &error) == REAPER_DISCOURSE_OK);

    value.hum_mode = REAPER_DISCOURSE_HUM_OFF;
    assert(reaper_discourse_validate(&value, &error) == REAPER_DISCOURSE_INVALID_HUM);

    value = valid_envelope();
    value.body = "bad";
    value.body_bytes = 4u;
    assert(reaper_discourse_validate(&value, &error) == REAPER_DISCOURSE_INVALID_TEXT);

    value = valid_envelope();
    value.message_id = NULL;
    assert(reaper_discourse_validate(&value, &error) == REAPER_DISCOURSE_INVALID_IDENTITY);
}

static void test_null_and_version_fail_closed(void) {
    ReaperDiscourseError error;
    ReaperDiscourseEnvelope value = valid_envelope();

    assert(reaper_discourse_validate(NULL, &error) == REAPER_DISCOURSE_INVALID_ARGUMENT);
    assert(strcmp(error.field, "envelope") == 0);

    value.abi_version = REAPER_DISCOURSE_ABI_VERSION + 1u;
    assert(reaper_discourse_validate(&value, &error) == REAPER_DISCOURSE_UNSUPPORTED_VERSION);
}

int main(void) {
    test_operator_registry();
    test_valid_envelope_and_collection_boundaries();
    test_route_state_machine();
    test_empty_explicit_jurisdiction_rejected();
    test_local_focus_lifecycle();
    test_hum_modes_and_invalid_text();
    test_utf8_character_bounds();
    test_null_and_version_fail_closed();
    puts("Reaper discourse C17 boundary tests: PASS");
    return 0;
}
