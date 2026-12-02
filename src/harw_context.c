#include "reaper/harw_context.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void context_error(ReaperHarwValueError *error, const char *message)
{
    if (error == NULL) return;
    memset(error, 0, sizeof *error);
    error->code = 1;
    (void)snprintf(error->message, sizeof error->message, "%s", message);
}

static uint32_t object_find(const ReaperHarwValue *value, uint32_t object,
                            const char *name)
{
    if (value == NULL || (size_t)object >= value->length ||
        value->nodes[object].kind != REAPER_HARW_VALUE_OBJECT) {
        return REAPER_HARW_VALUE_NO_NODE;
    }
    const size_t length = strlen(name);
    uint32_t child = value->nodes[object].first_child;
    for (uint32_t i = 0u; i < value->nodes[object].child_count; ++i) {
        if ((size_t)child >= value->length) return REAPER_HARW_VALUE_NO_NODE;
        const ReaperHarwValueNode *field = &value->nodes[child];
        if (field->key_is_dictionary_ref == 0 &&
            field->key_length == length &&
            memcmp(field->key, name, length) == 0) return child;
        child = field->next_sibling;
    }
    return REAPER_HARW_VALUE_NO_NODE;
}

static int object_has_only_keys(const ReaperHarwValue *value, uint32_t object,
                                const char *const *allowed, size_t count)
{
    if ((size_t)object >= value->length ||
        value->nodes[object].kind != REAPER_HARW_VALUE_OBJECT) return 0;
    uint32_t child = value->nodes[object].first_child;
    for (uint32_t i = 0u; i < value->nodes[object].child_count; ++i) {
        if ((size_t)child >= value->length) return 0;
        const ReaperHarwValueNode *field = &value->nodes[child];
        int known = 0;
        if (field->key_is_dictionary_ref == 0 && field->key != NULL) {
            for (size_t j = 0u; j < count; ++j) {
                const size_t length = strlen(allowed[j]);
                if (field->key_length == length &&
                    memcmp(field->key, allowed[j], length) == 0) {
                    known = 1;
                    break;
                }
            }
        }
        if (!known) return 0;
        child = field->next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int node_string(const ReaperHarwValue *value, uint32_t node,
                       const char **text, size_t *length)
{
    if ((size_t)node >= value->length ||
        value->nodes[node].kind != REAPER_HARW_VALUE_STRING ||
        value->nodes[node].text == NULL) return 0;
    *text = value->nodes[node].text;
    *length = value->nodes[node].text_length;
    return 1;
}

static int node_boolean(const ReaperHarwValue *value, uint32_t node,
                        int *boolean_value)
{
    if ((size_t)node >= value->length ||
        value->nodes[node].kind != REAPER_HARW_VALUE_BOOLEAN) return 0;
    *boolean_value = value->nodes[node].boolean_value;
    return 1;
}

static int node_u32(const ReaperHarwValue *value, uint32_t node,
                    uint32_t *number)
{
    if ((size_t)node >= value->length ||
        value->nodes[node].kind != REAPER_HARW_VALUE_NUMBER) return 0;
    const ReaperHarwValueNode *value_node = &value->nodes[node];
    if (value_node->text == NULL || value_node->text_length == 0u ||
        value_node->text_length > 10u ||
        (value_node->text_length > 1u && value_node->text[0] == '0')) return 0;

    uint32_t result = 0u;
    for (size_t i = 0u; i < value_node->text_length; ++i) {
        const char c = value_node->text[i];
        if (c < '0' || c > '9') return 0;
        const uint32_t digit = (uint32_t)(c - '0');
        if (result > (UINT32_MAX - digit) / 10u) return 0;
        result = result * 10u + digit;
    }
    *number = result;
    return 1;
}

static int context_advance_epoch(ReaperHarwContext *context, uint32_t epoch,
                                 ReaperHarwValueError *error)
{
    if (epoch < context->epoch ||
        !reaper_harw_dictionary_advance_epoch(
            &context->dictionary, epoch, error)) {
        context_error(error, "HARW context epoch cannot move backwards");
        return 0;
    }
    context->epoch = epoch;
    return 1;
}

static void dictionary_swap(ReaperHarwDictionary *left,
                            ReaperHarwDictionary *right)
{
    const ReaperHarwDictionary temporary = *left;
    *left = *right;
    *right = temporary;
}

static int dictionary_clone(const ReaperHarwDictionary *source,
                            uint32_t next_epoch,
                            ReaperHarwDictionary *destination,
                            ReaperHarwValueError *error)
{
    reaper_harw_dictionary_init(destination);
    if (next_epoch < source->epoch ||
        !reaper_harw_dictionary_advance_epoch(destination, source->epoch,
                                               error)) {
        context_error(error, "invalid HARW dictionary epoch transition");
        return 0;
    }
    for (size_t i = 0u; i < source->length; ++i) {
        const ReaperHarwDictionaryEntry *entry = &source->entries[i];
        if (!reaper_harw_dictionary_add(destination, entry->id,
                                        entry->text, entry->text_length,
                                        error)) {
            reaper_harw_dictionary_free(destination);
            return 0;
        }
    }
    if (!reaper_harw_dictionary_advance_epoch(destination, next_epoch, error)) {
        reaper_harw_dictionary_free(destination);
        return 0;
    }
    return 1;
}

static int apply_dictionary_value(ReaperHarwContext *context,
                                  const ReaperHarwValue *value,
                                  uint32_t epoch,
                                  ReaperHarwValueError *error)
{
    static const char *const root_keys[] = {"entries"};
    if (epoch <= context->epoch ||
        value->nodes[value->root].kind != REAPER_HARW_VALUE_OBJECT ||
        !object_has_only_keys(value, value->root, root_keys, 1u)) {
        context_error(error, "HARW dict record requires an object with only an entries field");
        return 0;
    }

    const uint32_t entries_index = object_find(value, value->root, "entries");
    if (entries_index == REAPER_HARW_VALUE_NO_NODE ||
        value->nodes[entries_index].kind != REAPER_HARW_VALUE_ARRAY) {
        context_error(error, "HARW dict entries must be an array");
        return 0;
    }

    ReaperHarwDictionary staged;
    if (!dictionary_clone(&context->dictionary, epoch, &staged, error))
        return 0;

    uint32_t entry_index = value->nodes[entries_index].first_child;
    for (uint32_t i = 0u; i < value->nodes[entries_index].child_count; ++i) {
        static const char *const entry_keys[] = {"id", "value"};
        if ((size_t)entry_index >= value->length ||
            value->nodes[entry_index].kind != REAPER_HARW_VALUE_OBJECT ||
            !object_has_only_keys(value, entry_index, entry_keys, 2u)) {
            context_error(error, "HARW dict entry must contain only id and value");
            reaper_harw_dictionary_free(&staged);
            return 0;
        }
        const uint32_t id_index = object_find(value, entry_index, "id");
        const uint32_t text_index = object_find(value, entry_index, "value");
        uint32_t id = 0u;
        const char *text = NULL;
        size_t text_length = 0u;
        if (id_index == REAPER_HARW_VALUE_NO_NODE ||
            text_index == REAPER_HARW_VALUE_NO_NODE ||
            !node_u32(value, id_index, &id) ||
            !node_string(value, text_index, &text, &text_length) ||
            !reaper_harw_dictionary_add(&staged, id, text, text_length,
                                        error)) {
            if (error == NULL || error->message[0] == '\0')
                context_error(error, "HARW dict entry has an invalid ID or value");
            reaper_harw_dictionary_free(&staged);
            return 0;
        }
        entry_index = value->nodes[entry_index].next_sibling;
    }

    dictionary_swap(&context->dictionary, &staged);
    reaper_harw_dictionary_free(&staged);
    context->epoch = epoch;
    return 1;
}

static int schema_type_from_text(const char *text, size_t length,
                                 ReaperHarwValueKind *kind)
{
    static const struct {
        const char *name;
        ReaperHarwValueKind kind;
    } types[] = {
        {"null", REAPER_HARW_VALUE_NULL},
        {"boolean", REAPER_HARW_VALUE_BOOLEAN},
        {"number", REAPER_HARW_VALUE_NUMBER},
        {"string", REAPER_HARW_VALUE_STRING},
        {"array", REAPER_HARW_VALUE_ARRAY},
        {"object", REAPER_HARW_VALUE_OBJECT},
        {"typed", REAPER_HARW_VALUE_TYPED}
    };
    for (size_t i = 0u; i < sizeof types / sizeof types[0]; ++i) {
        const size_t name_length = strlen(types[i].name);
        if (length == name_length &&
            memcmp(text, types[i].name, length) == 0) {
            *kind = types[i].kind;
            return 1;
        }
    }
    return 0;
}

static int context_find_schema_index(const ReaperHarwContext *context,
                                     const char *id, size_t id_length)
{
    for (size_t i = 0u; i < context->schema_count; ++i) {
        const ReaperHarwSchema *schema = &context->schemas[i];
        if (schema->id_length == id_length &&
            memcmp(schema->id, id, id_length) == 0) return (int)i;
    }
    return -1;
}

static int apply_schema_value(ReaperHarwContext *context,
                              const ReaperHarwValue *value,
                              uint32_t epoch,
                              ReaperHarwValueError *error)
{
    static const char *const root_keys[] = {
        "id", "version", "allow_unknown_fields", "fields"
    };
    if (epoch <= context->epoch ||
        value->nodes[value->root].kind != REAPER_HARW_VALUE_OBJECT ||
        !object_has_only_keys(value, value->root, root_keys,
                              sizeof root_keys / sizeof root_keys[0])) {
        context_error(error, "HARW schema record contains an invalid root object or context epoch");
        return 0;
    }

    const uint32_t id_index = object_find(value, value->root, "id");
    const uint32_t version_index = object_find(value, value->root, "version");
    const uint32_t allow_index = object_find(
        value, value->root, "allow_unknown_fields");
    const uint32_t fields_index = object_find(value, value->root, "fields");
    const char *id = NULL;
    size_t id_length = 0u;
    uint32_t version = 0u;
    int allow_unknown = 0;

    if (id_index == REAPER_HARW_VALUE_NO_NODE ||
        version_index == REAPER_HARW_VALUE_NO_NODE ||
        fields_index == REAPER_HARW_VALUE_NO_NODE ||
        !node_string(value, id_index, &id, &id_length) ||
        !node_u32(value, version_index, &version) || version == 0u ||
        value->nodes[fields_index].kind != REAPER_HARW_VALUE_ARRAY ||
        (allow_index != REAPER_HARW_VALUE_NO_NODE &&
         !node_boolean(value, allow_index, &allow_unknown))) {
        context_error(error, "HARW schema requires id, positive version and fields array");
        return 0;
    }

    ReaperHarwSchema staged;
    if (!reaper_harw_schema_init(&staged, id, id_length,
                                 version, epoch, allow_unknown, error)) return 0;

    uint32_t field_index = value->nodes[fields_index].first_child;
    for (uint32_t i = 0u; i < value->nodes[fields_index].child_count; ++i) {
        static const char *const field_keys[] = {
            "name", "type", "constructor", "required"
        };
        if ((size_t)field_index >= value->length ||
            value->nodes[field_index].kind != REAPER_HARW_VALUE_OBJECT ||
            !object_has_only_keys(value, field_index, field_keys, 4u)) {
            context_error(error, "HARW schema field descriptor is malformed");
            reaper_harw_schema_free(&staged);
            return 0;
        }

        const uint32_t name_index = object_find(value, field_index, "name");
        const uint32_t type_index = object_find(value, field_index, "type");
        const uint32_t constructor_index = object_find(
            value, field_index, "constructor");
        const uint32_t required_index = object_find(
            value, field_index, "required");

        const char *name = NULL;
        size_t name_length = 0u;
        const char *type = NULL;
        size_t type_length = 0u;
        const char *constructor = NULL;
        size_t constructor_length = 0u;
        int required = 0;
        ReaperHarwValueKind kind;

        if (name_index == REAPER_HARW_VALUE_NO_NODE ||
            type_index == REAPER_HARW_VALUE_NO_NODE ||
            !node_string(value, name_index, &name, &name_length) ||
            !node_string(value, type_index, &type, &type_length) ||
            !schema_type_from_text(type, type_length, &kind) ||
            (required_index != REAPER_HARW_VALUE_NO_NODE &&
             !node_boolean(value, required_index, &required))) {
            context_error(error, "HARW schema field has an invalid name, type or required flag");
            reaper_harw_schema_free(&staged);
            return 0;
        }
        if (constructor_index != REAPER_HARW_VALUE_NO_NODE &&
            !node_string(value, constructor_index,
                         &constructor, &constructor_length)) {
            context_error(error, "HARW schema constructor must be a string");
            reaper_harw_schema_free(&staged);
            return 0;
        }
        if (kind == REAPER_HARW_VALUE_TYPED &&
            constructor_index == REAPER_HARW_VALUE_NO_NODE) {
            context_error(error, "typed HARW schema field requires a constructor");
            reaper_harw_schema_free(&staged);
            return 0;
        }
        if (kind != REAPER_HARW_VALUE_TYPED &&
            constructor_index != REAPER_HARW_VALUE_NO_NODE) {
            context_error(error, "constructor is only valid for typed schema fields");
            reaper_harw_schema_free(&staged);
            return 0;
        }
        if (!reaper_harw_schema_add_field(
                &staged, name, name_length, kind,
                constructor, constructor_length, required, error)) {
            reaper_harw_schema_free(&staged);
            return 0;
        }
        field_index = value->nodes[field_index].next_sibling;
    }

    const int old_index = context_find_schema_index(
        context, staged.id, staged.id_length);
    if (old_index >= 0) {
        if (!reaper_harw_schema_can_evolve(
                &context->schemas[old_index], &staged, error)) {
            reaper_harw_schema_free(&staged);
            return 0;
        }
    } else {
        if (context->schema_count >= REAPER_HARW_CONTEXT_MAX_SCHEMAS) {
            context_error(error, "HARW context exceeds the 256-schema limit");
            reaper_harw_schema_free(&staged);
            return 0;
        }
        if (context->schema_count == context->schema_capacity) {
            size_t next = context->schema_capacity == 0u
                ? 8u : context->schema_capacity * 2u;
            if (next < context->schema_capacity ||
                next > REAPER_HARW_CONTEXT_MAX_SCHEMAS)
                next = REAPER_HARW_CONTEXT_MAX_SCHEMAS;
            if (next <= context->schema_capacity ||
                next > SIZE_MAX / sizeof *context->schemas) {
                context_error(error, "HARW schema registry allocation overflow");
                reaper_harw_schema_free(&staged);
                return 0;
            }
            ReaperHarwSchema *schemas = (ReaperHarwSchema *)realloc(
                context->schemas, next * sizeof *schemas);
            if (schemas == NULL) {
                context_error(error, "out of memory while growing HARW schema registry");
                reaper_harw_schema_free(&staged);
                return 0;
            }
            context->schemas = schemas;
            context->schema_capacity = next;
        }
    }

    if (!context_advance_epoch(context, epoch, error)) {
        reaper_harw_schema_free(&staged);
        return 0;
    }
    if (old_index >= 0) {
        reaper_harw_schema_free(&context->schemas[old_index]);
        context->schemas[old_index] = staged;
    } else {
        context->schemas[context->schema_count++] = staged;
    }
    return 1;
}

void reaper_harw_context_init(ReaperHarwContext *context)
{
    if (context == NULL) return;
    memset(context, 0, sizeof *context);
    reaper_harw_dictionary_init(&context->dictionary);
}

void reaper_harw_context_free(ReaperHarwContext *context)
{
    if (context == NULL) return;
    reaper_harw_dictionary_free(&context->dictionary);
    for (size_t i = 0u; i < context->schema_count; ++i)
        reaper_harw_schema_free(&context->schemas[i]);
    free(context->schemas);
    memset(context, 0, sizeof *context);
}

const ReaperHarwSchema *reaper_harw_context_find_schema(
    const ReaperHarwContext *context, const char *schema_id)
{
    if (context == NULL || schema_id == NULL) return NULL;
    const size_t id_length = strlen(schema_id);
    const int index = context_find_schema_index(
        context, schema_id, id_length);
    return index < 0 ? NULL : &context->schemas[index];
}

int reaper_harw_context_process_record(ReaperHarwContext *context,
                                       const ReaperHarwRecord *record,
                                       const void *payload,
                                       size_t payload_length,
                                       ReaperHarwValueError *error)
{
    if (error != NULL) memset(error, 0, sizeof *error);
    if (context == NULL || record == NULL || payload == NULL ||
        payload_length == 0u ||
        payload_length > REAPER_HARW_VALUE_MAX_BYTES) {
        context_error(error, "HARW context record arguments are invalid");
        return 0;
    }

    ReaperHarwValue value;
    if (!reaper_harw_value_parse(payload, payload_length, &value, error))
        return 0;

    int result = 0;
    if (strcmp(record->kind, "dict") == 0) {
        result = apply_dictionary_value(context, &value,
                                        record->context_epoch, error);
    } else if (strcmp(record->kind, "schema") == 0) {
        result = apply_schema_value(context, &value,
                                    record->context_epoch, error);
    } else if (record->context_epoch < context->epoch) {
        context_error(error, "HARW record context epoch moved backwards");
    } else if (!context_advance_epoch(context, record->context_epoch, error)) {
        result = 0;
    } else {
        result = 1;
        if (strcmp(record->kind, "doc") == 0 ||
            strcmp(record->kind, "event") == 0) {
            if (!reaper_harw_value_resolve_dictionary(
                    &value, &context->dictionary, record->context_epoch,
                    error)) {
                result = 0;
            } else if (strcmp(record->schema, "-") != 0 &&
                       record->schema[0] != '\0') {
                const ReaperHarwSchema *schema =
                    reaper_harw_context_find_schema(context, record->schema);
                if (schema == NULL ||
                    schema->context_epoch > record->context_epoch) {
                    context_error(error, "HARW record references an unavailable schema");
                    result = 0;
                } else if (!reaper_harw_schema_validate(&value, schema,
                                                        error)) {
                    result = 0;
                }
            }
        }
    }

    reaper_harw_value_free(&value);
    return result;
}
