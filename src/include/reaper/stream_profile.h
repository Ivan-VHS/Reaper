#ifndef REAPER_STREAM_PROFILE_H
#define REAPER_STREAM_PROFILE_H

#include "reaper/lexer.h"

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_STREAM_MAX_FLOWS 64u
#define REAPER_STREAM_MAX_STAGES 128u
#define REAPER_STREAM_NAME_MAX 64u
#define REAPER_STREAM_TYPE_MAX 96u
#define REAPER_NEKA_MAX_EXPORTS 64u
#define REAPER_NEKA_VERSION_MAX 16u

typedef struct {
    size_t byte_start;
    size_t byte_end;
    size_t line;
    size_t column;
} ReaperStreamSpan;

typedef struct {
    char name[REAPER_STREAM_NAME_MAX];
    ReaperStreamSpan span;
} ReaperStreamStage;

typedef struct {
    char name[REAPER_STREAM_NAME_MAX];
    char first_parameter[REAPER_STREAM_NAME_MAX];
    char input_type[REAPER_STREAM_TYPE_MAX];
    char output_type[REAPER_STREAM_TYPE_MAX];
    ReaperStreamStage stages[REAPER_STREAM_MAX_STAGES];
    size_t stage_count;
    ReaperStreamSpan span;
} ReaperStreamFlow;

typedef struct {
    ReaperStreamFlow flows[REAPER_STREAM_MAX_FLOWS];
    size_t flow_count;
    size_t stage_declaration_count;
} ReaperStreamProgram;

typedef struct {
    char name[REAPER_STREAM_NAME_MAX];
    char api_version[REAPER_NEKA_VERSION_MAX];
    char exports[REAPER_NEKA_MAX_EXPORTS][REAPER_STREAM_NAME_MAX];
    size_t export_count;
} ReaperNekaManifest;

typedef enum {
    REAPER_STREAM_ERROR_NONE = 0,
    REAPER_STREAM_ERROR_ARGUMENT,
    REAPER_STREAM_ERROR_LEX,
    REAPER_STREAM_ERROR_SYNTAX,
    REAPER_STREAM_ERROR_LIMIT,
    REAPER_STREAM_ERROR_DUPLICATE,
    REAPER_STREAM_ERROR_MANIFEST
} ReaperStreamErrorCode;

typedef struct {
    ReaperStreamErrorCode code;
    char stable_code[24];
    char message[256];
    ReaperStreamSpan span;
} ReaperStreamError;

/*
 * Parse the explicitly versioned Stream Processing proposal profile.
 * This is a structural front-end only: it does not change Semantic Core v1,
 * lower to executable IR, or claim a native stream runtime.
 */
int reaper_stream_parse_source(
    const char *source,
    ReaperStreamProgram *out_program,
    ReaperStreamError *error
);

/* Validate a code.neka.rpr manifest and its composite extension identity. */
int reaper_neka_validate_source(
    const char *path,
    const char *source,
    ReaperNekaManifest *out_manifest,
    ReaperStreamError *error
);

const char *reaper_stream_error_code_name(ReaperStreamErrorCode code);

#ifdef __cplusplus
}
#endif

#endif
