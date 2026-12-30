#ifndef REAPER_NEKO_RUNTIME_H
#define REAPER_NEKO_RUNTIME_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_NEKO_RUNTIME_MAGIC_SIZE 8u
#define REAPER_NEKO_RUNTIME_HEADER_SIZE 12u
#define REAPER_NEKO_RUNTIME_MAX_MANIFEST_BYTES (1024u * 1024u)

typedef enum {
    REAPER_NEKO_RUNTIME_OK = 0,
    REAPER_NEKO_RUNTIME_INVALID_ARGUMENT,
    REAPER_NEKO_RUNTIME_TRUNCATED_HEADER,
    REAPER_NEKO_RUNTIME_INVALID_MAGIC,
    REAPER_NEKO_RUNTIME_INVALID_MANIFEST_LENGTH
} ReaperNekoRuntimeStatus;

/* Parse fixed framing only; the host adapter validates JSON and payload hashes. */
ReaperNekoRuntimeStatus reaper_neko_runtime_header_parse(
    const unsigned char *header,
    size_t header_size,
    uint32_t *manifest_length
);

const char *reaper_neko_runtime_status_name(ReaperNekoRuntimeStatus status);

#ifdef __cplusplus
}
#endif

#endif
