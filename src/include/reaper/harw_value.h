#ifndef REAPER_HARW_VALUE_H
#define REAPER_HARW_VALUE_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_HARW_VALUE_MAX_BYTES (16u * 1024u * 1024u)
#define REAPER_HARW_VALUE_MAX_NODES 262144u
#define REAPER_HARW_VALUE_MAX_DEPTH 128u
#define REAPER_HARW_VALUE_MAX_OBJECT_FIELDS 512u
#define REAPER_HARW_DICTIONARY_MAX_ENTRIES 65536u
#define REAPER_HARW_VALUE_NO_NODE UINT32_MAX

typedef enum {
    REAPER_HARW_VALUE_INVALID = 0,
    REAPER_HARW_VALUE_NULL,
    REAPER_HARW_VALUE_BOOLEAN,
    REAPER_HARW_VALUE_NUMBER,
    REAPER_HARW_VALUE_STRING,
    REAPER_HARW_VALUE_ARRAY,
    REAPER_HARW_VALUE_OBJECT,
    REAPER_HARW_VALUE_TYPED,
    REAPER_HARW_VALUE_DICTIONARY_REF
} ReaperHarwValueKind;

typedef struct {
    ReaperHarwValueKind kind;
    uint32_t first_child;
    uint32_t last_child;
    uint32_t next_sibling;
    uint32_t child_count;
    char *key;
    size_t key_length;
    int key_is_dictionary_ref;
    char *text;
    size_t text_length;
    int boolean_value;
} ReaperHarwValueNode;

typedef struct {
    ReaperHarwValueNode *nodes;
    size_t length;
    size_t capacity;
    uint32_t root;
} ReaperHarwValue;

typedef struct {
    uint32_t id;
    char *text;
    size_t text_length;
} ReaperHarwDictionaryEntry;

typedef struct {
    ReaperHarwDictionaryEntry *entries;
    size_t length;
    size_t capacity;
    uint32_t epoch;
} ReaperHarwDictionary;

typedef struct {
    char *name;
    size_t name_length;
    ReaperHarwValueKind kind;
    char *typed_name;
    size_t typed_name_length;
    int required;
} ReaperHarwSchemaField;

typedef struct {
    char *id;
    size_t id_length;
    uint32_t version;
    uint32_t context_epoch;
    ReaperHarwSchemaField *fields;
    size_t field_count;
    size_t field_capacity;
    int allow_unknown_fields;
} ReaperHarwSchema;

typedef struct {
    int code;
    size_t byte_offset;
    size_t line;
    size_t column;
    char message[160];
} ReaperHarwValueError;

/* Parse one complete UTF-8 HARW value. The input is not modified.
 * Duplicate object keys, raw NUL bytes, malformed UTF-8, unsupported typed
 * constructors, trailing data and excessive depth/nodes are rejected. */
int reaper_harw_value_parse(const void *source, size_t source_length,
                           ReaperHarwValue *out,
                           ReaperHarwValueError *error);

/* Strict JSON mode rejects HARW comments, bare keys, typed constructors,
 * dictionary references and the HARW-only Unicode scalar escape. */
int reaper_harw_value_parse_json(const void *source, size_t source_length,
                                 ReaperHarwValue *out,
                                 ReaperHarwValueError *error);

void reaper_harw_value_free(ReaperHarwValue *value);
const char *reaper_harw_value_kind_name(ReaperHarwValueKind kind);

/* Dictionary entries are immutable within a context. Advance the epoch
 * before adding a new declaration set. Resolution is transactional: unknown
 * IDs or key collisions leave the entire value tree unchanged. */
void reaper_harw_dictionary_init(ReaperHarwDictionary *dictionary);
void reaper_harw_dictionary_free(ReaperHarwDictionary *dictionary);
int reaper_harw_dictionary_advance_epoch(ReaperHarwDictionary *dictionary,
                                         uint32_t next_epoch,
                                         ReaperHarwValueError *error);
int reaper_harw_dictionary_add(ReaperHarwDictionary *dictionary,
                               uint32_t id, const void *utf8_text,
                               size_t text_length,
                               ReaperHarwValueError *error);
int reaper_harw_value_resolve_dictionary(ReaperHarwValue *value,
                                         const ReaperHarwDictionary *dictionary,
                                         uint32_t required_epoch,
                                         ReaperHarwValueError *error);

/* In-memory schema descriptors support bounded object validation and
 * additive-only evolution. Stream schema-record decoding/registry persistence
 * is a separate layer. */
int reaper_harw_schema_init(ReaperHarwSchema *schema, const char *id,
                            size_t id_length, uint32_t version,
                            uint32_t context_epoch, int allow_unknown_fields,
                            ReaperHarwValueError *error);
void reaper_harw_schema_free(ReaperHarwSchema *schema);
int reaper_harw_schema_add_field(ReaperHarwSchema *schema,
                                 const char *name, size_t name_length,
                                 ReaperHarwValueKind kind,
                                 const char *typed_name,
                                 size_t typed_name_length, int required,
                                 ReaperHarwValueError *error);
int reaper_harw_schema_validate(const ReaperHarwValue *value,
                                const ReaperHarwSchema *schema,
                                ReaperHarwValueError *error);
int reaper_harw_schema_can_evolve(const ReaperHarwSchema *previous,
                                  const ReaperHarwSchema *next,
                                  ReaperHarwValueError *error);

/* Write deterministic compact HARW or JSON. Object keys are emitted in
 * UTF-8 byte order. JSON export rejects typed values and dictionary refs
 * before writing any bytes; it never stringifies unsupported values. */
int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output);
int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output);

#ifdef __cplusplus
}
#endif

#endif
