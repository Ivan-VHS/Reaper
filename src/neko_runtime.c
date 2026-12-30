#include "reaper/neko_runtime.h"

#include <string.h>

static const unsigned char runtime_magic[REAPER_NEKO_RUNTIME_MAGIC_SIZE] = {
    (unsigned char)'R', (unsigned char)'N', (unsigned char)'E', (unsigned char)'K',
    (unsigned char)'O', (unsigned char)'\r', (unsigned char)'\n', 0x1au
};

ReaperNekoRuntimeStatus reaper_neko_runtime_header_parse(
    const unsigned char *header,
    size_t header_size,
    uint32_t *manifest_length
)
{
    uint32_t length;

    if (manifest_length != NULL) {
        *manifest_length = 0u;
    }
    if (header == NULL || manifest_length == NULL) {
        return REAPER_NEKO_RUNTIME_INVALID_ARGUMENT;
    }
    if (header_size < REAPER_NEKO_RUNTIME_HEADER_SIZE) {
        return REAPER_NEKO_RUNTIME_TRUNCATED_HEADER;
    }
    if (memcmp(header, runtime_magic, REAPER_NEKO_RUNTIME_MAGIC_SIZE) != 0) {
        return REAPER_NEKO_RUNTIME_INVALID_MAGIC;
    }

    length =
        ((uint32_t)header[8] << 24u) |
        ((uint32_t)header[9] << 16u) |
        ((uint32_t)header[10] << 8u) |
        (uint32_t)header[11];
    if (length < 2u || length > REAPER_NEKO_RUNTIME_MAX_MANIFEST_BYTES) {
        return REAPER_NEKO_RUNTIME_INVALID_MANIFEST_LENGTH;
    }

    *manifest_length = length;
    return REAPER_NEKO_RUNTIME_OK;
}

const char *reaper_neko_runtime_status_name(ReaperNekoRuntimeStatus status)
{
    switch (status) {
    case REAPER_NEKO_RUNTIME_OK: return "ok";
    case REAPER_NEKO_RUNTIME_INVALID_ARGUMENT: return "invalid_argument";
    case REAPER_NEKO_RUNTIME_TRUNCATED_HEADER: return "truncated_header";
    case REAPER_NEKO_RUNTIME_INVALID_MAGIC: return "invalid_magic";
    case REAPER_NEKO_RUNTIME_INVALID_MANIFEST_LENGTH: return "invalid_manifest_length";
    }
    return "unknown_status";
}
