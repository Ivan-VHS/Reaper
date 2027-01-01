#ifndef REAPER_AKIRA_WORLD_H
#define REAPER_AKIRA_WORLD_H

#include "reaper/harw_value.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_AKIRA_WORLD_SCHEMA "reaper.akira-world-ir/v1"
#define REAPER_AKIRA_WORLD_MAX_RECORDS 512u

typedef enum {
    REAPER_AKIRA_WORLD_OK = 0,
    REAPER_AKIRA_WORLD_INVALID_ARGUMENT,
    REAPER_AKIRA_WORLD_JSON_ERROR,
    REAPER_AKIRA_WORLD_SCHEMA_ERROR,
    REAPER_AKIRA_WORLD_DUPLICATE_ID,
    REAPER_AKIRA_WORLD_REFERENCE_ERROR,
    REAPER_AKIRA_WORLD_TIME_ERROR,
    REAPER_AKIRA_WORLD_CAUSAL_CYCLE,
    REAPER_AKIRA_WORLD_LIMIT_ERROR,
    REAPER_AKIRA_WORLD_NOT_FOUND
} ReaperAkiraWorldErrorCode;

typedef struct {
    ReaperAkiraWorldErrorCode code;
    size_t node_index;
    size_t byte_offset;
    size_t line;
    size_t column;
    char message[192];
} ReaperAkiraWorldError;

typedef struct {
    size_t sources;
    size_t continuities;
    size_t places;
    size_t factions;
    size_t characters;
    size_t phenomena;
    size_t events;
    size_t relationships;
    size_t themes;
} ReaperAkiraWorldCounts;

/*
 * A loaded world owns its HARW parse tree. All string views returned by the
 * lookup functions borrow from that tree and remain valid until free().
 */
typedef struct {
    ReaperHarwValue document;
    ReaperAkiraWorldCounts counts;
    int loaded;
} ReaperAkiraWorld;

typedef struct {
    const char *id;
    const char *name;
    const char *scope;
    const char *narrative_role;
    const char *starting_state;
    const char *motivation;
    const char *arc;
} ReaperAkiraCharacterView;

typedef struct {
    const char *id;
    const char *title;
    const char *kind;
    const char *time_kind;
    const char *time_value;
    const char *time_label;
    const char *summary;
    uint32_t order;
} ReaperAkiraEventView;

/*
 * Parse strict JSON, then validate the Akira World IR v1 domain contract.
 * The output must be zero-initialized before the first call and must not
 * already own a loaded document. It is empty on failure. Input is bounded by
 * HARW's 16 MiB parser limit. Duplicate JSON keys, malformed UTF-8 and
 * trailing bytes are rejected.
 */
int reaper_akira_world_load_json(
    const void *json,
    size_t json_length,
    ReaperAkiraWorld *out_world,
    ReaperAkiraWorldError *error
);

/* Validate a previously parsed strict-JSON value without taking ownership. */
int reaper_akira_world_validate_document(
    const ReaperHarwValue *document,
    ReaperAkiraWorldCounts *out_counts,
    ReaperAkiraWorldError *error
);

void reaper_akira_world_free(ReaperAkiraWorld *world);

int reaper_akira_world_find_character(
    const ReaperAkiraWorld *world,
    const char *character_id,
    ReaperAkiraCharacterView *out_character
);

int reaper_akira_world_find_event(
    const ReaperAkiraWorld *world,
    const char *event_id,
    ReaperAkiraEventView *out_event
);

const char *reaper_akira_world_error_name(ReaperAkiraWorldErrorCode code);

#ifdef __cplusplus
}
#endif

#endif
