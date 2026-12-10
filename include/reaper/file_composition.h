#ifndef REAPER_FILE_COMPOSITION_H
#define REAPER_FILE_COMPOSITION_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_FILE_COMPOSITION_ABI_VERSION UINT32_C(0x00010000)
#define REAPER_FILE_EXTENSION_MAX_ATOMS 8u
#define REAPER_FILE_EXTENSION_MAX_BYTES (REAPER_FILE_EXTENSION_MAX_ATOMS * 2u + 1u)
#define REAPER_NEURAL_MODULE_MAX_COUNT 128u
#define REAPER_NEURAL_MODULE_ID_MAX 64u
#define REAPER_NEURAL_COMPOSITION_HEADER_MAX 4096u

typedef enum {
    REAPER_COMPOSE_OK = 0,
    REAPER_COMPOSE_INVALID_ARGUMENT,
    REAPER_COMPOSE_UNSUPPORTED_ATOM,
    REAPER_COMPOSE_DUPLICATE_ATOM,
    REAPER_COMPOSE_CAPACITY_EXCEEDED,
    REAPER_COMPOSE_INVALID_FILENAME,
    REAPER_COMPOSE_INVALID_MODULE_ID,
    REAPER_COMPOSE_DUPLICATE_MODULE,
    REAPER_COMPOSE_CONFLICTING_MODULE,
    REAPER_COMPOSE_MISSING_DEPENDENCY,
    REAPER_COMPOSE_DEPENDENCY_CYCLE,
    REAPER_COMPOSE_NON_NEURAL_SOURCE,
    REAPER_COMPOSE_MALFORMED_SOURCE
} ReaperComposeStatus;

typedef enum {
    REAPER_SOURCE_OTHER = 0,
    REAPER_SOURCE_NEURAL,
    REAPER_SOURCE_KNOWLEDGE_ADAPTER,
    REAPER_SOURCE_COMPOSITION_PROFILE
} ReaperSourceKind;

typedef struct {
    ReaperComposeStatus status;
    size_t item_index;
    char message[192];
} ReaperComposeError;

typedef struct {
    const char *module_id;
    const char *extension_atom; /* ne, ka or cp */
    const char *source;
    size_t source_bytes;
    const char *const *depends_on;
    size_t dependency_count;
} ReaperNeuralSource;

/* Compose registered two-letter atoms into one suffix, e.g. ne + ka -> neka.
 * The output contains no leading dot and is always NUL-terminated on success. */
ReaperComposeStatus reaper_file_extension_compose(
    const char *const *atoms,
    size_t atom_count,
    char *output,
    size_t output_capacity,
    ReaperComposeError *error
);

/* Parse names such as code.neka.rpr. compound receives neka; language
 * receives rpr. A plain code.rpr returns an empty compound suffix. */
ReaperComposeStatus reaper_file_extension_parse(
    const char *path,
    char *compound,
    size_t compound_capacity,
    char *language,
    size_t language_capacity,
    ReaperComposeError *error
);

/* Content-based classification is deterministic and advisory. Explicit
 * reaper-extension comment metadata takes precedence over heuristics. */
ReaperSourceKind reaper_source_classify(
    const char *source,
    size_t source_bytes,
    unsigned *confidence
);
const char *reaper_source_kind_atom(ReaperSourceKind kind);
const char *reaper_compose_status_name(ReaperComposeStatus status);

/* Build one deterministic Reaper source unit. Dependencies are topologically
 * ordered; unrelated modules use stable module-id ordering. The caller owns
 * output storage. No source is executed by this function. */
ReaperComposeStatus reaper_neural_compose(
    const ReaperNeuralSource *sources,
    size_t source_count,
    char *output,
    size_t output_capacity,
    size_t *output_bytes,
    char *compound_extension,
    size_t extension_capacity,
    ReaperComposeError *error
);

#ifdef __cplusplus
}
#endif
#endif
