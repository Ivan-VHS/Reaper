#ifndef REAPER_HARW_H
#define REAPER_HARW_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_HARW_VERSION "1"
#define REAPER_HARW_MAGIC "HARW/1\n"
#define REAPER_HARW_HEADER_MAX 512u
#define REAPER_HARW_TOKEN_MAX 63u
#define REAPER_HARW_DEFAULT_MAX_RECORD_BYTES (16u * 1024u * 1024u)

typedef enum {
    REAPER_HARW_READ_ERROR = -6,
    REAPER_HARW_READ_BUFFER_TOO_SMALL = -5,
    REAPER_HARW_READ_LIMIT = -4,
    REAPER_HARW_READ_CHECKSUM = -3,
    REAPER_HARW_READ_INVALID = -2,
    REAPER_HARW_READ_TRUNCATED = -1,
    REAPER_HARW_READ_EOF = 0,
    REAPER_HARW_READ_RECORD = 1
} ReaperHarwReadStatus;

typedef struct {
    uint64_t sequence;
    int has_timestamp;
    uint64_t timestamp_ns;
    uint32_t context_epoch;
    char kind[16];
    char channel[REAPER_HARW_TOKEN_MAX + 1u];
    char id[REAPER_HARW_TOKEN_MAX + 1u];
    char parent[REAPER_HARW_TOKEN_MAX + 1u];
    char schema[REAPER_HARW_TOKEN_MAX + 1u];
    size_t payload_length;
    uint32_t checksum;
} ReaperHarwRecord;

typedef struct {
    int code;
    uint64_t byte_offset;
    char message[160];
} ReaperHarwError;

typedef struct {
    FILE *stream;
    uint64_t last_sequence;
    uint32_t last_epoch;
    uint64_t byte_offset;
    size_t max_record_bytes;
    int initialized;
    int failed;
} ReaperHarwReader;

typedef struct {
    FILE *stream;
    uint64_t last_sequence;
    uint32_t last_epoch;
    int initialized;
    int failed;
} ReaperHarwWriter;

/* Start a new stream when write_magic is non-zero. For append mode, pass
 * the last committed sequence and context epoch discovered by a reader. */
int reaper_harw_writer_open(
    ReaperHarwWriter *writer,
    FILE *stream,
    uint64_t previous_sequence,
    uint32_t previous_epoch,
    int write_magic,
    ReaperHarwError *error
);

/* Append one complete record. A failed write poisons the writer; the caller
 * must discard or truncate the incomplete tail before writing again. */
int reaper_harw_writer_append(
    ReaperHarwWriter *writer,
    const ReaperHarwRecord *record,
    const void *payload,
    ReaperHarwError *error
);

int reaper_harw_writer_flush(
    ReaperHarwWriter *writer,
    ReaperHarwError *error
);

/* Reader and writer never close the FILE*: ownership stays with the caller. */
int reaper_harw_reader_open(
    ReaperHarwReader *reader,
    FILE *stream,
    size_t max_record_bytes,
    ReaperHarwError *error
);

/* payload_capacity may be smaller than the record. In that case the record
 * is consumed and READ_BUFFER_TOO_SMALL is returned, preserving alignment.
 * CHECKSUM and LIMIT also consume the complete frame, so reading may continue.
 * INVALID is terminal because a malformed header has no trustworthy length. */
ReaperHarwReadStatus reaper_harw_reader_next(
    ReaperHarwReader *reader,
    ReaperHarwRecord *record,
    void *payload,
    size_t payload_capacity,
    ReaperHarwError *error
);

uint32_t reaper_harw_crc32c(const void *data, size_t length);

#ifdef __cplusplus
}
#endif

#endif
