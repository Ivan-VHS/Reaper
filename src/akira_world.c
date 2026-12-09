#include "reaper/akira_world.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define AKIRA_NO_NODE REAPER_HARW_VALUE_NO_NODE
#define AKIRA_MAX_EVENTS REAPER_AKIRA_WORLD_MAX_RECORDS

typedef struct {
    const char *ids[REAPER_AKIRA_WORLD_MAX_RECORDS];
    uint32_t nodes[REAPER_AKIRA_WORLD_MAX_RECORDS];
    size_t count;
} AkiraIdIndex;

typedef struct {
    uint32_t nodes[AKIRA_MAX_EVENTS];
    const char *ids[AKIRA_MAX_EVENTS];
    uint32_t orders[AKIRA_MAX_EVENTS];
    unsigned char colors[AKIRA_MAX_EVENTS];
    size_t count;
    const ReaperHarwValue *document;
} AkiraEventGraph;

static void akira_error(ReaperAkiraWorldError *error,
                        ReaperAkiraWorldErrorCode code,
                        size_t node_index,
                        const char *message)
{
    if (error == NULL) return;
    error->code = code;
    error->node_index = node_index;
    error->byte_offset = 0u;
    error->line = 0u;
    error->column = 0u;
    (void)snprintf(error->message, sizeof error->message, "%s",
                   message == NULL ? "Akira World validation failed" : message);
}

static const ReaperHarwValueNode *node_at(
    const ReaperHarwValue *document,
    uint32_t index)
{
    if (document == NULL || (size_t)index >= document->length) return NULL;
    return &document->nodes[index];
}

static uint32_t object_field(
    const ReaperHarwValue *document,
    uint32_t object_index,
    const char *field_name)
{
    const ReaperHarwValueNode *object = node_at(document, object_index);
    if (object == NULL || object->kind != REAPER_HARW_VALUE_OBJECT ||
        field_name == NULL) return AKIRA_NO_NODE;

    uint32_t child = object->first_child;
    while (child != AKIRA_NO_NODE) {
        const ReaperHarwValueNode *node = node_at(document, child);
        if (node == NULL) return AKIRA_NO_NODE;
        if (node->key != NULL && strcmp(node->key, field_name) == 0)
            return child;
        child = node->next_sibling;
    }
    return AKIRA_NO_NODE;
}

static uint32_t array_item(
    const ReaperHarwValue *document,
    uint32_t array_index,
    size_t wanted_index)
{
    const ReaperHarwValueNode *array = node_at(document, array_index);
    if (array == NULL || array->kind != REAPER_HARW_VALUE_ARRAY) return AKIRA_NO_NODE;

    uint32_t child = array->first_child;
    size_t position = 0u;
    while (child != AKIRA_NO_NODE && position < wanted_index) {
        const ReaperHarwValueNode *node = node_at(document, child);
        if (node == NULL) return AKIRA_NO_NODE;
        child = node->next_sibling;
        ++position;
    }
    return position == wanted_index ? child : AKIRA_NO_NODE;
}

static const char *string_value(
    const ReaperHarwValue *document,
    uint32_t index)
{
    const ReaperHarwValueNode *node = node_at(document, index);
    return node != NULL && node->kind == REAPER_HARW_VALUE_STRING
        ? node->text : NULL;
}

static int string_is(
    const ReaperHarwValue *document,
    uint32_t index,
    const char *expected)
{
    const char *actual = string_value(document, index);
    return actual != NULL && expected != NULL && strcmp(actual, expected) == 0;
}

static int valid_id_text(const char *text)
{
    if (text == NULL || text[0] < 'a' || text[0] > 'z') return 0;
    size_t length = 1u;
    while (text[length] != '\0') {
        const char ch = text[length];
        if (!((ch >= 'a' && ch <= 'z') ||
              (ch >= '0' && ch <= '9') || ch == '_')) return 0;
        ++length;
        if (length > 64u) return 0;
    }
    return length >= 2u;
}

static int read_u32(
    const ReaperHarwValue *document,
    uint32_t index,
    uint32_t *out_value)
{
    const ReaperHarwValueNode *node = node_at(document, index);
    if (node == NULL || node->kind != REAPER_HARW_VALUE_NUMBER ||
        node->text == NULL || node->text[0] == '\0' || out_value == NULL) return 0;

    uint32_t value = 0u;
    for (size_t i = 0u; i < node->text_length; ++i) {
        const unsigned char ch = (unsigned char)node->text[i];
        if (ch < (unsigned char)'0' || ch > (unsigned char)'9') return 0;
        const uint32_t digit = (uint32_t)(ch - (unsigned char)'0');
        if (value > (UINT32_MAX - digit) / 10u) return 0;
        value = value * 10u + digit;
    }
    *out_value = value;
    return 1;
}

static int has_string(
    const ReaperHarwValue *document,
    uint32_t index,
    const char *const *allowed,
    size_t allowed_count)
{
    const char *value = string_value(document, index);
    if (value == NULL || allowed == NULL) return 0;
    for (size_t i = 0u; i < allowed_count; ++i) {
        if (strcmp(value, allowed[i]) == 0) return 1;
    }
    return 0;
}

static int validate_object_fields(
    const ReaperHarwValue *document,
    uint32_t object_index,
    const char *const *allowed,
    size_t allowed_count,
    ReaperAkiraWorldError *error)
{
    const ReaperHarwValueNode *object = node_at(document, object_index);
    if (object == NULL || object->kind != REAPER_HARW_VALUE_OBJECT) {
        akira_error(error, REAPER_AKIRA_WORLD_SCHEMA_ERROR, object_index,
                    "record must be a JSON object");
        return 0;
    }

    uint32_t child = object->first_child;
    while (child != AKIRA_NO_NODE) {
        const ReaperHarwValueNode *field = node_at(document, child);
        if (field == NULL || field->key == NULL) {
            akira_error(error, REAPER_AKIRA_WORLD_SCHEMA_ERROR, child,
                        "object field has no valid key");
            return 0;
        }
        int recognized = 0;
        for (size_t i = 0u; i < allowed_count; ++i) {
            if (strcmp(field->key, allowed[i]) == 0) {
                recognized = 1;
                break;
            }
        }
        if (!recognized) {
            akira_error(error, REAPER_AKIRA_WORLD_SCHEMA_ERROR, child,
                        "object contains a field not declared by the Story IR v1 schema");
            return 0;
        }
        child = field->next_sibling;
    }
    return 1;
}

static int required_string(
    const ReaperHarwValue *document,
    uint32_t object_index,
    const char *field_name,
    ReaperAkiraWorldError *error)
{
    const uint32_t index = object_field(document, object_index, field_name);
    const char *value = string_value(document, index);
    if (value == NULL || value[0] == '\0') {
        akira_error(error, REAPER_AKIRA_WORLD_SCHEMA_ERROR, object_index,
                    "required text field is missing, empty or has the wrong JSON type");
        return 0;
    }
    return 1;
}

static int required_enum(
    const ReaperHarwValue *document,
    uint32_t object_index,
    const char *field_name,
    const char *const *allowed,
    size_t allowed_count,
    ReaperAkiraWorldError *error)
{
    const uint32_t index = object_field(document, object_index, field_name);
    if (!has_string(document, index, allowed, allowed_count)) {
        akira_error(error, REAPER_AKIRA_WORLD_SCHEMA_ERROR, object_index,
                    "field contains an unsupported enum value");
        return 0;
    }
    return 1;
}

static int index_contains(const AkiraIdIndex *index, const char *id)
{
    if (index == NULL || id == NULL) return 0;
    for (size_t i = 0u; i < index->count; ++i) {
        if (strcmp(index->ids[i], id) == 0) return 1;
    }
    return 0;
}

static int collect_ids(
    const ReaperHarwValue *document,
    uint32_t root,
    const char *section_name,
    size_t minimum_count,
    AkiraIdIndex *out_index,
    ReaperAkiraWorldError *error)
{
    if (out_index == NULL) return 0;
    memset(out_index, 0, sizeof *out_index);

    const uint32_t section = object_field(document, root, section_name);
    const ReaperHarwValueNode *array = node_at(document, section);
    if (array == NULL || array->kind != REAPER_HARW_VALUE_ARRAY) {
        akira_error(error, REAPER_AKIRA_WORLD_SCHEMA_ERROR, root,
                    "required record collection is missing or is not an array");
        return 0;
    }
    if ((size_t)array->child_count < minimum_count ||
        (size_t)array->child_count > REAPER_AKIRA_WORLD_MAX_RECORDS) {
        akira_error(error, REAPER_AKIRA_WORLD_LIMIT_ERROR, section,
                    "record collection count is outside the supported bounds");
        return 0;
    }

    uint32_t child = array->first_child;
    while (child != AKIRA_NO_NODE) {
        const ReaperHarwValueNode *record = node_at(document, child);
        if (record == NULL || record->kind != REAPER_HARW_VALUE_OBJECT) {
            akira_error(error, REAPER_AKIRA_WORLD_SCHEMA_ERROR, child,
                        "collection entries must be JSON objects");
            return 0;
        }
        const char *id = string_value(document, object_field(document, child, "id"));
        if (!valid_id_text(id)) {
            akira_error(error, REAPER_AKIRA_WORLD_SCHEMA_ERROR, child,
                        "record ID must be a lower-case stable identifier");
            return 0;
        }
        if (index_contains(out_index, id)) {
            akira_error(error, REAPER_AKIRA_WORLD_DUPLICATE_ID, child,
                        "duplicate ID inside a record collection");
            return 0;
        }
        out_index->ids[out_index->count] = id;
        out_index->nodes[out_index->count] = child;
        ++out_index->count;
        child = record->next_sibling;
    }
    return 1;
}

static int validate_section_fields(
    const ReaperHarwValue *document,
    const AkiraIdIndex *records,
    const char *const *allowed,
    size_t allowed_count,
    ReaperAkiraWorldError *error)
{
    for (size_t i = 0u; i < records->count; ++i) {
        if (!validate_object_fields(document, records->nodes[i],
                                    allowed, allowed_count, error)) return 0;
    }
    return 1;
}

static int validate_string_array(
    const ReaperHarwValue *document,
    uint32_t object_index,
    const char *field_name,
    int require_item,
    ReaperAkiraWorldError *error)
{
    const uint32_t array_index = object_field(document, object_index, field_name);
    const ReaperHarwValueNode *array = node_at(document, array_index);
    if (array == NULL || array->kind != REAPER_HARW_VALUE_ARRAY ||
        (require_item && array->child_count == 0u) ||
        array->child_count > REAPER_AKIRA_WORLD_MAX_RECORDS) {
        akira_error(error, REAPER_AKIRA_WORLD_SCHEMA_ERROR, object_index,
                    "required string array is missing, empty or has the wrong JSON type");
        return 0;
    }

    uint32_t child = array->first_child;
    while (child != AKIRA_NO_NODE) {
        const char *value = string_value(document, child);
        if (value == NULL || value[0] == '\0') {
            akira_error(error, REAPER_AKIRA_WORLD_SCHEMA_ERROR, child,
                        "string arrays may contain only non-empty strings");
            return 0;
        }
        uint32_t previous = array->first_child;
        while (previous != child) {
            const char *prior_value = string_value(document, previous);
            if (prior_value != NULL && strcmp(prior_value, value) == 0) {
                akira_error(error, REAPER_AKIRA_WORLD_SCHEMA_ERROR, child,
                            "string arrays must not contain duplicate values");
                return 0;
            }
            previous = document->nodes[previous].next_sibling;
        }
        child = document->nodes[child].next_sibling;
    }
    return 1;
}

static int validate_reference_array(
    const ReaperHarwValue *document,
    uint32_t object_index,
    const char *field_name,
    const AkiraIdIndex *target,
    ReaperAkiraWorldError *error)
{
    const uint32_t array_index = object_field(document, object_index, field_name);
    const ReaperHarwValueNode *array = node_at(document, array_index);
    if (array == NULL || array->kind != REAPER_HARW_VALUE_ARRAY ||
        target == NULL || array->child_count > target->count) {
        akira_error(error, REAPER_AKIRA_WORLD_SCHEMA_ERROR, object_index,
                    "reference field must be an array");
        return 0;
    }
    uint32_t child = array->first_child;
    while (child != AKIRA_NO_NODE) {
        const char *reference = string_value(document, child);
        if (reference == NULL || !index_contains(target, reference)) {
            akira_error(error, REAPER_AKIRA_WORLD_REFERENCE_ERROR, child,
                        "array contains a reference to an unknown ID");
            return 0;
        }
        uint32_t previous = array->first_child;
        while (previous != child) {
            const char *prior_reference = string_value(document, previous);
            if (prior_reference != NULL && strcmp(prior_reference, reference) == 0) {
                akira_error(error, REAPER_AKIRA_WORLD_REFERENCE_ERROR, child,
                            "reference arrays must not contain duplicate IDs");
                return 0;
            }
            previous = document->nodes[previous].next_sibling;
        }
        child = document->nodes[child].next_sibling;
    }
    return 1;
}

static int validate_scope(
    const ReaperHarwValue *document,
    uint32_t object_index,
    ReaperAkiraWorldError *error)
{
    static const char *const scopes[] = {"shared", "manga", "film", "interpretation"};
    return required_enum(document, object_index, "scope", scopes,
                         sizeof scopes / sizeof scopes[0], error);
}

static int validate_continuities(
    const ReaperHarwValue *document,
    uint32_t root,
    const AkiraIdIndex *continuities,
    ReaperAkiraWorldError *error)
{
    static const char *const media[] = {"shared", "manga", "film"};
    for (size_t i = 0u; i < continuities->count; ++i) {
        const uint32_t record = continuities->nodes[i];
        if (!required_enum(document, record, "medium", media,
                          sizeof media / sizeof media[0], error) ||
            !required_string(document, record, "label", error) ||
            !required_string(document, record, "scope_note", error)) return 0;
    }
    (void)root;
    return 1;
}

static int validate_sources(
    const ReaperHarwValue *document,
    const AkiraIdIndex *sources,
    ReaperAkiraWorldError *error)
{
    static const char *const kinds[] = {
        "user_supplied_summary", "manga", "animated_film", "editorial_note"
    };
    for (size_t i = 0u; i < sources->count; ++i) {
        const uint32_t record = sources->nodes[i];
        if (!validate_scope(document, record, error) ||
            !required_enum(document, record, "kind", kinds,
                           sizeof kinds / sizeof kinds[0], error) ||
            !required_string(document, record, "description", error)) return 0;
    }
    return 1;
}

static int validate_places(
    const ReaperHarwValue *document,
    const AkiraIdIndex *places,
    const AkiraIdIndex *continuities,
    ReaperAkiraWorldError *error)
{
    static const char *const kinds[] = {"city", "district", "facility", "landmark", "ruins"};
    for (size_t i = 0u; i < places->count; ++i) {
        const uint32_t record = places->nodes[i];
        if (!required_string(document, record, "name", error) ||
            !required_enum(document, record, "kind", kinds,
                           sizeof kinds / sizeof kinds[0], error) ||
            !validate_scope(document, record, error) ||
            !required_string(document, record, "summary", error) ||
            !validate_reference_array(document, record, "continuity_ids",
                                      continuities, error)) return 0;
    }
    return 1;
}

static int validate_factions(
    const ReaperHarwValue *document,
    const AkiraIdIndex *factions,
    const AkiraIdIndex *characters,
    ReaperAkiraWorldError *error)
{
    (void)factions;
    for (size_t i = 0u; i < factions->count; ++i) {
        const uint32_t record = factions->nodes[i];
        if (!required_string(document, record, "name", error) ||
            !validate_scope(document, record, error) ||
            !required_string(document, record, "role", error) ||
            !validate_string_array(document, record, "methods", 1, error) ||
            !required_string(document, record, "conflict", error) ||
            !validate_reference_array(document, record, "character_ids",
                                      characters, error)) return 0;
    }
    return 1;
}

static int validate_characters(
    const ReaperHarwValue *document,
    const AkiraIdIndex *characters,
    const AkiraIdIndex *factions,
    const AkiraIdIndex *phenomena,
    const AkiraIdIndex *relationships,
    ReaperAkiraWorldError *error)
{
    (void)characters;
    for (size_t i = 0u; i < characters->count; ++i) {
        const uint32_t record = characters->nodes[i];
        if (!required_string(document, record, "name", error) ||
            !validate_scope(document, record, error) ||
            !required_string(document, record, "narrative_role", error) ||
            !required_string(document, record, "starting_state", error) ||
            !required_string(document, record, "motivation", error) ||
            !required_string(document, record, "arc", error) ||
            !validate_reference_array(document, record, "ability_ids",
                                      phenomena, error) ||
            !validate_reference_array(document, record, "faction_ids",
                                      factions, error) ||
            !validate_reference_array(document, record, "relationship_ids",
                                      relationships, error)) return 0;
    }
    return 1;
}

static int validate_phenomena(
    const ReaperHarwValue *document,
    const AkiraIdIndex *phenomena,
    const AkiraIdIndex *characters,
    ReaperAkiraWorldError *error)
{
    static const char *const categories[] = {
        "psychokinesis", "telepathy", "precognition", "energy_release",
        "matter_distortion", "spatial_distortion", "biological_overload"
    };
    for (size_t i = 0u; i < phenomena->count; ++i) {
        const uint32_t record = phenomena->nodes[i];
        if (!required_string(document, record, "name", error) ||
            !required_enum(document, record, "category", categories,
                           sizeof categories / sizeof categories[0], error) ||
            !validate_scope(document, record, error) ||
            !validate_string_array(document, record, "manifestations", 1, error) ||
            !required_string(document, record, "cost", error) ||
            !required_string(document, record, "failure_mode", error) ||
            !validate_reference_array(document, record, "known_bearer_ids",
                                      characters, error)) return 0;
    }
    return 1;
}

static int leap_year(uint32_t year)
{
    return year % 400u == 0u || (year % 4u == 0u && year % 100u != 0u);
}

static int valid_date(const char *date)
{
    static const uint8_t days_in_month[] = {
        31u, 28u, 31u, 30u, 31u, 30u, 31u, 31u, 30u, 31u, 30u, 31u
    };
    if (date == NULL || strlen(date) != 10u ||
        date[4] != '-' || date[7] != '-') return 0;
    for (size_t i = 0u; i < 10u; ++i) {
        if (i == 4u || i == 7u) continue;
        if (date[i] < '0' || date[i] > '9') return 0;
    }
    const uint32_t year = (uint32_t)(date[0] - '0') * 1000u +
                          (uint32_t)(date[1] - '0') * 100u +
                          (uint32_t)(date[2] - '0') * 10u +
                          (uint32_t)(date[3] - '0');
    const uint32_t month = (uint32_t)(date[5] - '0') * 10u +
                           (uint32_t)(date[6] - '0');
    const uint32_t day = (uint32_t)(date[8] - '0') * 10u +
                         (uint32_t)(date[9] - '0');
    if (year < 1900u || year > 2200u || month == 0u || month > 12u) return 0;
    uint32_t maximum = (uint32_t)days_in_month[month - 1u];
    if (month == 2u && leap_year(year)) maximum = 29u;
    return day >= 1u && day <= maximum;
}

static int validate_time(
    const ReaperHarwValue *document,
    uint32_t event,
    ReaperAkiraWorldError *error)
{
    static const char *const kinds[] = {"exact_date", "year", "relative"};
    const uint32_t time = object_field(document, event, "time");
    const ReaperHarwValueNode *time_node = node_at(document, time);
    if (time_node == NULL || time_node->kind != REAPER_HARW_VALUE_OBJECT) {
        akira_error(error, REAPER_AKIRA_WORLD_TIME_ERROR, event,
                    "event time must be an object");
        return 0;
    }
    static const char *const time_fields[] = {"kind", "value", "label"};
    if (!validate_object_fields(document, time, time_fields, 3u, error)) {
        akira_error(error, REAPER_AKIRA_WORLD_TIME_ERROR, time,
                    "event time contains fields outside its v1 contract");
        return 0;
    }
    const uint32_t kind_node = object_field(document, time, "kind");
    const uint32_t value_node = object_field(document, time, "value");
    if (!has_string(document, kind_node, kinds, sizeof kinds / sizeof kinds[0]) ||
        !required_string(document, time, "label", error)) {
        akira_error(error, REAPER_AKIRA_WORLD_TIME_ERROR, time,
                    "event time kind or label is invalid");
        return 0;
    }
    if (string_is(document, kind_node, "exact_date")) {
        if (!valid_date(string_value(document, value_node))) {
            akira_error(error, REAPER_AKIRA_WORLD_TIME_ERROR, time,
                        "exact_date must be a real YYYY-MM-DD calendar date");
            return 0;
        }
        return 1;
    }
    if (string_is(document, kind_node, "year")) {
        uint32_t year = 0u;
        if (!read_u32(document, value_node, &year) || year < 1900u || year > 2200u) {
            akira_error(error, REAPER_AKIRA_WORLD_TIME_ERROR, time,
                        "year must be an integer from 1900 through 2200");
            return 0;
        }
        return 1;
    }
    if (!valid_id_text(string_value(document, value_node))) {
        akira_error(error, REAPER_AKIRA_WORLD_TIME_ERROR, time,
                    "relative time value must be a stable event anchor ID");
        return 0;
    }
    return 1;
}

static int validate_events(
    const ReaperHarwValue *document,
    const AkiraIdIndex *events,
    const AkiraIdIndex *characters,
    const AkiraIdIndex *places,
    const AkiraIdIndex *phenomena,
    AkiraEventGraph *graph,
    ReaperAkiraWorldError *error)
{
    static const char *const kinds[] = {
        "experiment", "catastrophe", "war", "reconstruction",
        "social_unrest", "accident", "awakening", "confrontation"
    };
    memset(graph, 0, sizeof *graph);
    graph->document = document;
    graph->count = events->count;

    for (size_t i = 0u; i < events->count; ++i) {
        const uint32_t record = events->nodes[i];
        uint32_t order = 0u;
        if (!validate_scope(document, record, error) ||
            !required_enum(document, record, "kind", kinds,
                           sizeof kinds / sizeof kinds[0], error) ||
            !required_string(document, record, "title", error) ||
            !validate_time(document, record, error) ||
            !required_string(document, record, "summary", error) ||
            !validate_reference_array(document, record, "cause_event_ids",
                                      events, error) ||
            !validate_reference_array(document, record, "actor_ids",
                                      characters, error) ||
            !validate_reference_array(document, record, "phenomenon_ids",
                                      phenomena, error) ||
            !read_u32(document, object_field(document, record, "order"), &order)) {
            if (error != NULL && error->code == REAPER_AKIRA_WORLD_OK)
                akira_error(error, REAPER_AKIRA_WORLD_SCHEMA_ERROR, record,
                            "event order must be an unsigned 32-bit integer");
            return 0;
        }

        const uint32_t place = object_field(document, record, "place_id");
        const ReaperHarwValueNode *place_node = node_at(document, place);
        if (place_node == NULL ||
            (place_node->kind != REAPER_HARW_VALUE_NULL &&
             (place_node->kind != REAPER_HARW_VALUE_STRING ||
              !index_contains(places, place_node->text)))) {
            akira_error(error, REAPER_AKIRA_WORLD_REFERENCE_ERROR, record,
                        "event place_id must be null or reference a known place");
            return 0;
        }

        if (i > 0u && order <= graph->orders[i - 1u]) {
            akira_error(error, REAPER_AKIRA_WORLD_TIME_ERROR, record,
                        "timeline order must be strictly increasing");
            return 0;
        }
        graph->nodes[i] = record;
        graph->ids[i] = events->ids[i];
        graph->orders[i] = order;
    }

    return 1;
}

static size_t event_index(const AkiraEventGraph *graph, const char *id);

static int validate_causal_order(
    const AkiraEventGraph *graph,
    ReaperAkiraWorldError *error)
{
    for (size_t i = 0u; i < graph->count; ++i) {
        const uint32_t causes = object_field(
            graph->document, graph->nodes[i], "cause_event_ids");
        uint32_t cause = graph->document->nodes[causes].first_child;
        while (cause != AKIRA_NO_NODE) {
            const char *cause_id = string_value(graph->document, cause);
            const size_t predecessor = event_index(graph, cause_id);
            if (predecessor == SIZE_MAX ||
                graph->orders[predecessor] >= graph->orders[i]) {
                akira_error(error, REAPER_AKIRA_WORLD_TIME_ERROR, cause,
                            "a causal predecessor must have a strictly earlier timeline order");
                return 0;
            }
            cause = graph->document->nodes[cause].next_sibling;
        }
    }
    return 1;
}

static size_t event_index(const AkiraEventGraph *graph, const char *id)
{
    if (graph == NULL || id == NULL) return SIZE_MAX;
    for (size_t i = 0u; i < graph->count; ++i) {
        if (strcmp(graph->ids[i], id) == 0) return i;
    }
    return SIZE_MAX;
}

static int visit_event(
    AkiraEventGraph *graph,
    size_t index,
    ReaperAkiraWorldError *error)
{
    if (graph->colors[index] == 1u) {
        akira_error(error, REAPER_AKIRA_WORLD_CAUSAL_CYCLE,
                    graph->nodes[index], "causal event graph contains a cycle");
        return 0;
    }
    if (graph->colors[index] == 2u) return 1;
    graph->colors[index] = 1u;

    const uint32_t causes = object_field(graph->document, graph->nodes[index],
                                         "cause_event_ids");
    uint32_t child = graph->document->nodes[causes].first_child;
    while (child != AKIRA_NO_NODE) {
        const size_t predecessor = event_index(
            graph, string_value(graph->document, child));
        if (predecessor == SIZE_MAX ||
            !visit_event(graph, predecessor, error)) return 0;
        child = graph->document->nodes[child].next_sibling;
    }

    graph->colors[index] = 2u;
    return 1;
}

static int validate_relationships(
    const ReaperHarwValue *document,
    const AkiraIdIndex *relationships,
    const AkiraIdIndex *characters,
    const AkiraIdIndex *factions,
    const AkiraIdIndex *places,
    const AkiraIdIndex *phenomena,
    ReaperAkiraWorldError *error)
{
    static const char *const endpoint_kinds[] = {
        "character", "faction", "place", "phenomenon"
    };
    static const char *const relations[] = {
        "friend_of", "rival_of", "protects", "controls", "opposes",
        "member_of", "located_in", "studies", "worships", "awakens",
        "causes", "allied_with"
    };
    for (size_t i = 0u; i < relationships->count; ++i) {
        const uint32_t record = relationships->nodes[i];
        if (!required_enum(document, record, "from_kind", endpoint_kinds,
                           sizeof endpoint_kinds / sizeof endpoint_kinds[0], error) ||
            !required_enum(document, record, "to_kind", endpoint_kinds,
                           sizeof endpoint_kinds / sizeof endpoint_kinds[0], error) ||
            !required_enum(document, record, "relation", relations,
                           sizeof relations / sizeof relations[0], error) ||
            !required_enum(document, record, "scope",
                           (const char *const[]){"shared", "manga", "film", "interpretation"},
                           4u, error) ||
            !required_string(document, record, "description", error)) return 0;

        const char *from_kind = string_value(document, object_field(document, record, "from_kind"));
        const char *to_kind = string_value(document, object_field(document, record, "to_kind"));
        const char *from_id = string_value(document, object_field(document, record, "from_id"));
        const char *to_id = string_value(document, object_field(document, record, "to_id"));
        const AkiraIdIndex *from_index = strcmp(from_kind, "character") == 0 ? characters :
            strcmp(from_kind, "faction") == 0 ? factions :
            strcmp(from_kind, "place") == 0 ? places : phenomena;
        const AkiraIdIndex *to_index = strcmp(to_kind, "character") == 0 ? characters :
            strcmp(to_kind, "faction") == 0 ? factions :
            strcmp(to_kind, "place") == 0 ? places : phenomena;
        if (!index_contains(from_index, from_id) || !index_contains(to_index, to_id)) {
            akira_error(error, REAPER_AKIRA_WORLD_REFERENCE_ERROR, record,
                        "relationship endpoint does not resolve in its declared entity collection");
            return 0;
        }
    }
    return 1;
}

static int validate_themes(
    const ReaperHarwValue *document,
    const AkiraIdIndex *themes,
    const AkiraIdIndex *events,
    ReaperAkiraWorldError *error)
{
    for (size_t i = 0u; i < themes->count; ++i) {
        const uint32_t record = themes->nodes[i];
        if (!required_string(document, record, "name", error) ||
            !required_string(document, record, "statement", error) ||
            !validate_reference_array(document, record, "evidence_event_ids",
                                      events, error)) return 0;
    }
    return 1;
}

static int validate_adaptation_notes(
    const ReaperHarwValue *document,
    const AkiraIdIndex *notes,
    ReaperAkiraWorldError *error)
{
    static const char *const media[] = {"manga", "film"};
    for (size_t i = 0u; i < notes->count; ++i) {
        const uint32_t child = notes->nodes[i];
        if (!required_enum(document, child, "medium", media, 2u, error) ||
            !required_string(document, child, "focus", error) ||
            !required_string(document, child, "difference", error)) return 0;
    }
    return 1;
}

static int validate_open_questions(
    const ReaperHarwValue *document,
    const AkiraIdIndex *questions,
    ReaperAkiraWorldError *error)
{
    for (size_t i = 0u; i < questions->count; ++i) {
        const uint32_t child = questions->nodes[i];
        if (!required_string(document, child, "question", error) ||
            !required_string(document, child, "handling", error)) return 0;
    }
    return 1;
}

static int validate_work_and_policy(
    const ReaperHarwValue *document,
    uint32_t root,
    ReaperAkiraWorldError *error)
{
    static const char *const work_fields[] = {
        "id", "title", "creator", "media", "manga_publication", "film_release_year"
    };
    static const char *const publication_fields[] = {"start_year", "end_year"};
    static const char *const policy_fields[] = {
        "separation", "unknown_date_policy", "interpretation_policy", "power_model"
    };
    const uint32_t work = object_field(document, root, "work");
    const uint32_t publication = object_field(document, work, "manga_publication");
    const uint32_t policy = object_field(document, root, "canon_policy");
    uint32_t start_year = 0u;
    if (!validate_object_fields(document, work, work_fields, 6u, error) ||
        !validate_object_fields(document, publication, publication_fields, 2u, error) ||
        !validate_object_fields(document, policy, policy_fields, 4u, error)) return 0;
    uint32_t end_year = 0u;
    uint32_t film_year = 0u;
    if (!string_is(document, object_field(document, work, "id"), "akira") ||
        !string_is(document, object_field(document, work, "title"), "Akira") ||
        !string_is(document, object_field(document, work, "creator"), "Katsuhiro Otomo") ||
        !read_u32(document, object_field(document, publication, "start_year"), &start_year) ||
        !read_u32(document, object_field(document, publication, "end_year"), &end_year) ||
        !read_u32(document, object_field(document, work, "film_release_year"), &film_year) ||
        start_year != 1982u || end_year != 1990u || film_year != 1988u) {
        akira_error(error, REAPER_AKIRA_WORLD_SCHEMA_ERROR, work,
                    "work identity or publication metadata does not match Akira IR v1");
        return 0;
    }

    if (!string_is(document, object_field(document, policy, "separation"),
                   "manga_and_film_are_distinct_continuities") ||
        !string_is(document, object_field(document, policy, "unknown_date_policy"),
                   "preserve_relative_order_without_inventing_calendar_dates") ||
        !string_is(document, object_field(document, policy, "interpretation_policy"),
                   "label_analysis_separately_from_in_world_fact") ||
        !string_is(document, object_field(document, policy, "power_model"),
                   "fictional_psychic_phenomena_not_real_world_scientific_claims")) {
        akira_error(error, REAPER_AKIRA_WORLD_SCHEMA_ERROR, policy,
                    "canon policy must preserve continuity, chronology and interpretation boundaries");
        return 0;
    }
    return 1;
}

int reaper_akira_world_validate_document(
    const ReaperHarwValue *document,
    ReaperAkiraWorldCounts *out_counts,
    ReaperAkiraWorldError *error)
{
    static const char *const media[] = {"manga", "animated_film"};
    AkiraIdIndex sources, continuities, places, factions, characters;
    AkiraIdIndex phenomena, events, relationships, themes;
    AkiraIdIndex adaptation_notes, open_questions;
    AkiraEventGraph graph;

    if (out_counts != NULL) memset(out_counts, 0, sizeof *out_counts);
    if (error != NULL) {
        error->code = REAPER_AKIRA_WORLD_OK;
        error->node_index = 0u;
        error->byte_offset = 0u;
        error->line = 0u;
        error->column = 0u;
        error->message[0] = '\0';
    }
    if (document == NULL || document->nodes == NULL || document->length == 0u ||
        document->root >= document->length) {
        akira_error(error, REAPER_AKIRA_WORLD_INVALID_ARGUMENT, 0u,
                    "a parsed HARW JSON document is required");
        return 0;
    }

    const uint32_t root = document->root;
    static const char *const root_fields[] = {
        "schema", "version", "work", "canon_policy", "sources",
        "continuities", "places", "factions", "characters", "phenomena",
        "timeline", "relationships", "themes", "adaptation_notes", "open_questions"
    };
    const ReaperHarwValueNode *root_node = node_at(document, root);
    if (!validate_object_fields(document, root, root_fields, 15u, error)) return 0;
    if (root_node == NULL || root_node->kind != REAPER_HARW_VALUE_OBJECT ||
        !string_is(document, object_field(document, root, "schema"),
                   REAPER_AKIRA_WORLD_SCHEMA) ||
        !read_u32(document, object_field(document, root, "version"),
                  &(uint32_t){0u})) {
        akira_error(error, REAPER_AKIRA_WORLD_SCHEMA_ERROR, root,
                    "root must identify reaper.akira-world-ir/v1");
        return 0;
    }
    uint32_t version = 0u;
    if (!read_u32(document, object_field(document, root, "version"), &version) ||
        version != 1u || !validate_work_and_policy(document, root, error)) {
        if (error != NULL && error->code == REAPER_AKIRA_WORLD_OK)
            akira_error(error, REAPER_AKIRA_WORLD_SCHEMA_ERROR, root,
                        "unsupported Akira World IR version");
        return 0;
    }

    if (!collect_ids(document, root, "sources", 1u, &sources, error) ||
        !collect_ids(document, root, "continuities", 3u, &continuities, error) ||
        !collect_ids(document, root, "places", 1u, &places, error) ||
        !collect_ids(document, root, "factions", 1u, &factions, error) ||
        !collect_ids(document, root, "characters", 1u, &characters, error) ||
        !collect_ids(document, root, "phenomena", 1u, &phenomena, error) ||
        !collect_ids(document, root, "timeline", 1u, &events, error) ||
        !collect_ids(document, root, "relationships", 0u, &relationships, error) ||
        !collect_ids(document, root, "themes", 0u, &themes, error) ||
        !collect_ids(document, root, "adaptation_notes", 0u, &adaptation_notes, error) ||
        !collect_ids(document, root, "open_questions", 0u, &open_questions, error)) return 0;

    static const char *const source_fields[] = {"id", "kind", "description", "locator"};
    static const char *const continuity_fields[] = {"id", "medium", "label", "scope_note"};
    static const char *const place_fields[] = {"id", "name", "kind", "scope", "summary", "continuity_ids"};
    static const char *const faction_fields[] = {"id", "name", "scope", "role", "methods", "conflict", "character_ids"};
    static const char *const character_fields[] = {
        "id", "name", "scope", "narrative_role", "starting_state", "motivation",
        "arc", "ability_ids", "faction_ids", "relationship_ids"
    };
    static const char *const phenomenon_fields[] = {
        "id", "name", "category", "scope", "manifestations", "cost",
        "failure_mode", "known_bearer_ids"
    };
    static const char *const event_fields[] = {
        "id", "order", "scope", "kind", "title", "time", "summary",
        "cause_event_ids", "actor_ids", "place_id", "phenomenon_ids"
    };
    static const char *const relationship_fields[] = {
        "id", "from_kind", "from_id", "relation", "to_kind", "to_id", "scope", "description"
    };
    static const char *const theme_fields[] = {"id", "name", "statement", "evidence_event_ids"};
    static const char *const adaptation_fields[] = {"id", "medium", "focus", "difference"};
    static const char *const question_fields[] = {"id", "question", "handling"};

    if (!validate_section_fields(document, &sources, source_fields, 4u, error) ||
        !validate_section_fields(document, &continuities, continuity_fields, 4u, error) ||
        !validate_section_fields(document, &places, place_fields, 6u, error) ||
        !validate_section_fields(document, &factions, faction_fields, 7u, error) ||
        !validate_section_fields(document, &characters, character_fields, 10u, error) ||
        !validate_section_fields(document, &phenomena, phenomenon_fields, 8u, error) ||
        !validate_section_fields(document, &events, event_fields, 11u, error) ||
        !validate_section_fields(document, &relationships, relationship_fields, 8u, error) ||
        !validate_section_fields(document, &themes, theme_fields, 4u, error) ||
        !validate_section_fields(document, &adaptation_notes, adaptation_fields, 4u, error) ||
        !validate_section_fields(document, &open_questions, question_fields, 3u, error)) return 0;

    if (!validate_sources(document, &sources, error) ||
        !validate_continuities(document, root, &continuities, error) ||
        !validate_places(document, &places, &continuities, error) ||
        !validate_factions(document, &factions, &characters, error) ||
        !validate_characters(document, &characters, &factions, &phenomena,
                             &relationships, error) ||
        !validate_phenomena(document, &phenomena, &characters, error) ||
        !validate_events(document, &events, &characters, &places, &phenomena,
                         &graph, error) ||
        !validate_relationships(document, &relationships, &characters, &factions,
                                &places, &phenomena, error) ||
        !validate_themes(document, &themes, &events, error) ||
        !validate_adaptation_notes(document, &adaptation_notes, error) ||
        !validate_open_questions(document, &open_questions, error)) return 0;

    for (size_t i = 0u; i < graph.count; ++i) {
        if (!visit_event(&graph, i, error)) return 0;
    }
    if (!validate_causal_order(&graph, error)) return 0;

    const uint32_t work_media = object_field(document,
        object_field(document, root, "work"), "media");
    const ReaperHarwValueNode *media_node = node_at(document, work_media);
    if (media_node == NULL || media_node->kind != REAPER_HARW_VALUE_ARRAY ||
        media_node->child_count != 2u ||
        !has_string(document, array_item(document, work_media, 0u), media, 2u) ||
        !has_string(document, array_item(document, work_media, 1u), media, 2u) ||
        string_is(document, array_item(document, work_media, 0u),
                  string_value(document, array_item(document, work_media, 1u)))) {
        akira_error(error, REAPER_AKIRA_WORLD_SCHEMA_ERROR, work_media,
                    "work media must contain manga and animated_film exactly once");
        return 0;
    }
    if (!has_string(document, array_item(document, work_media, 0u),
                    (const char *const[]){"manga", "animated_film"}, 2u) ||
        !has_string(document, array_item(document, work_media, 1u),
                    (const char *const[]){"manga", "animated_film"}, 2u)) {
        akira_error(error, REAPER_AKIRA_WORLD_SCHEMA_ERROR, work_media,
                    "unsupported work media entry");
        return 0;
    }

    if (out_counts != NULL) {
        out_counts->sources = sources.count;
        out_counts->continuities = continuities.count;
        out_counts->places = places.count;
        out_counts->factions = factions.count;
        out_counts->characters = characters.count;
        out_counts->phenomena = phenomena.count;
        out_counts->events = events.count;
        out_counts->relationships = relationships.count;
        out_counts->themes = themes.count;
    }
    return 1;
}

int reaper_akira_world_load_json(
    const void *json,
    size_t json_length,
    ReaperAkiraWorld *out_world,
    ReaperAkiraWorldError *error)
{
    ReaperHarwValueError parse_error;
    if (out_world == NULL) {
        akira_error(error, REAPER_AKIRA_WORLD_INVALID_ARGUMENT, 0u,
                    "output world is required");
        return 0;
    }
    memset(out_world, 0, sizeof *out_world);
    if (error != NULL) memset(error, 0, sizeof *error);
    if (json == NULL || json_length == 0u) {
        akira_error(error, REAPER_AKIRA_WORLD_INVALID_ARGUMENT, 0u,
                    "non-empty JSON input is required");
        return 0;
    }

    if (!reaper_harw_value_parse_json(json, json_length,
                                      &out_world->document, &parse_error)) {
        akira_error(error, REAPER_AKIRA_WORLD_JSON_ERROR, 0u,
                    parse_error.message);
        if (error != NULL) {
            error->byte_offset = parse_error.byte_offset;
            error->line = parse_error.line;
            error->column = parse_error.column;
        }
        return 0;
    }

    if (!reaper_akira_world_validate_document(
            &out_world->document, &out_world->counts, error)) {
        reaper_harw_value_free(&out_world->document);
        memset(out_world, 0, sizeof *out_world);
        return 0;
    }
    out_world->loaded = 1;
    return 1;
}

void reaper_akira_world_free(ReaperAkiraWorld *world)
{
    if (world == NULL) return;
    reaper_harw_value_free(&world->document);
    memset(world, 0, sizeof *world);
}

static const ReaperHarwValueNode *find_record_by_id(
    const ReaperAkiraWorld *world,
    const char *section_name,
    const char *record_id)
{
    if (world == NULL || !world->loaded || record_id == NULL) return NULL;
    const uint32_t section = object_field(&world->document,
                                           world->document.root, section_name);
    const ReaperHarwValueNode *array = node_at(&world->document, section);
    if (array == NULL || array->kind != REAPER_HARW_VALUE_ARRAY) return NULL;
    uint32_t child = array->first_child;
    while (child != AKIRA_NO_NODE) {
        const char *id = string_value(&world->document,
            object_field(&world->document, child, "id"));
        if (id != NULL && strcmp(id, record_id) == 0)
            return node_at(&world->document, child);
        child = world->document.nodes[child].next_sibling;
    }
    return NULL;
}

int reaper_akira_world_find_character(
    const ReaperAkiraWorld *world,
    const char *character_id,
    ReaperAkiraCharacterView *out_character)
{
    if (out_character == NULL) return 0;
    memset(out_character, 0, sizeof *out_character);
    const ReaperHarwValueNode *record = find_record_by_id(
        world, "characters", character_id);
    if (record == NULL) return 0;
    const uint32_t record_index = (uint32_t)(record - world->document.nodes);
    const ReaperHarwValue *document = &world->document;
    out_character->id = string_value(document, object_field(document, record_index, "id"));
    out_character->name = string_value(document, object_field(document, record_index, "name"));
    out_character->scope = string_value(document, object_field(document, record_index, "scope"));
    out_character->narrative_role = string_value(document, object_field(document, record_index, "narrative_role"));
    out_character->starting_state = string_value(document, object_field(document, record_index, "starting_state"));
    out_character->motivation = string_value(document, object_field(document, record_index, "motivation"));
    out_character->arc = string_value(document, object_field(document, record_index, "arc"));
    return 1;
}

int reaper_akira_world_find_event(
    const ReaperAkiraWorld *world,
    const char *event_id,
    ReaperAkiraEventView *out_event)
{
    if (out_event == NULL) return 0;
    memset(out_event, 0, sizeof *out_event);
    const ReaperHarwValueNode *record = find_record_by_id(
        world, "timeline", event_id);
    if (record == NULL) return 0;
    const uint32_t record_index = (uint32_t)(record - world->document.nodes);
    const ReaperHarwValue *document = &world->document;
    const uint32_t time = object_field(document, record_index, "time");
    const uint32_t time_value = object_field(document, time, "value");
    const ReaperHarwValueNode *time_node = node_at(document, time_value);
    uint32_t order = 0u;
    if (!read_u32(document, object_field(document, record_index, "order"), &order))
        return 0;
    out_event->id = string_value(document, object_field(document, record_index, "id"));
    out_event->title = string_value(document, object_field(document, record_index, "title"));
    out_event->kind = string_value(document, object_field(document, record_index, "kind"));
    out_event->time_kind = string_value(document, object_field(document, time, "kind"));
    out_event->time_value = time_node == NULL ? NULL : time_node->text;
    out_event->time_label = string_value(document, object_field(document, time, "label"));
    out_event->summary = string_value(document, object_field(document, record_index, "summary"));
    out_event->order = order;
    return 1;
}

const char *reaper_akira_world_error_name(ReaperAkiraWorldErrorCode code)
{
    switch (code) {
    case REAPER_AKIRA_WORLD_OK: return "ok";
    case REAPER_AKIRA_WORLD_INVALID_ARGUMENT: return "invalid_argument";
    case REAPER_AKIRA_WORLD_JSON_ERROR: return "json_error";
    case REAPER_AKIRA_WORLD_SCHEMA_ERROR: return "schema_error";
    case REAPER_AKIRA_WORLD_DUPLICATE_ID: return "duplicate_id";
    case REAPER_AKIRA_WORLD_REFERENCE_ERROR: return "reference_error";
    case REAPER_AKIRA_WORLD_TIME_ERROR: return "time_error";
    case REAPER_AKIRA_WORLD_CAUSAL_CYCLE: return "causal_cycle";
    case REAPER_AKIRA_WORLD_LIMIT_ERROR: return "limit_error";
    case REAPER_AKIRA_WORLD_NOT_FOUND: return "not_found";
    default: return "unknown_error";
    }
}
