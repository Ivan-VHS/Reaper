#ifndef REAPER_WORKFRAME_ROLLBACK_H
#define REAPER_WORKFRAME_ROLLBACK_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "reaper/sha256.h"

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_WFLOG_VERSION 1u
#define REAPER_WFLOG_HEADER_SIZE 64u
#define REAPER_WFLOG_RECORD_HEADER_SIZE 32u
#define REAPER_WFLOG_ALIGNMENT 64u
#define REAPER_WFLOG_TRAILER_SIZE 64u
#define REAPER_WFLOG_DIGEST_SIZE 32u
#define REAPER_WFLOG_MAX_PAYLOAD (16u * 1024u * 1024u)
#define REAPER_WFLOG_MAX_RECORDS 65536u
#define REAPER_WFLOG_MAX_TOTAL_PAYLOAD (128u * 1024u * 1024u)

typedef enum ReaperWfLogKind {
    REAPER_WF_LOG_STEP_ENTER = 1,
    REAPER_WF_LOG_STEP_COMMIT = 2,
    REAPER_WF_LOG_STEP_FAIL = 3,
    REAPER_WF_LOG_COMPENSATE_OK = 4,
    REAPER_WF_LOG_COMPENSATE_FAIL = 5,
    REAPER_WF_LOG_EPOCH_SEAL = 6,
    REAPER_WF_LOG_ISOLATION_BOUNDARY = 7
} ReaperWfLogKind;

typedef enum ReaperWfLogTrailerKind {
    REAPER_WF_LOG_TRAILER_COMMIT = 1,
    REAPER_WF_LOG_TRAILER_ABORT = 2
} ReaperWfLogTrailerKind;

typedef enum ReaperWfLogStatus {
    REAPER_WF_LOG_OK = 0,
    REAPER_WF_LOG_INVALID_ARGUMENT = -1,
    REAPER_WF_LOG_IO_ERROR = -2,
    REAPER_WF_LOG_CORRUPT = -3,
    REAPER_WF_LOG_DIGEST_MISMATCH = -4,
    REAPER_WF_LOG_LIMIT = -5,
    REAPER_WF_LOG_UNDO_FAILED = -6,
    REAPER_WF_LOG_QUARANTINED = -7,
    REAPER_WF_LOG_SEALED = -8,
    REAPER_WF_LOG_SEQUENCE = -9
} ReaperWfLogStatus;

typedef struct ReaperWfLogHeader {
    uint64_t epoch;
    uint64_t run_id;
    uint32_t flags;
    uint8_t tensor_digest[REAPER_WFLOG_DIGEST_SIZE];
} ReaperWfLogHeader;

/* This is the logical 32-byte record header. Disk encoding is always LE. */
typedef struct ReaperWfLogRecord {
    uint32_t seq;
    uint16_t kind;
    uint16_t topo_depth;
    uint64_t step_hash;
    uint64_t undo_ref_id;
    uint32_t payload_len;
    uint32_t record_crc32c;
} ReaperWfLogRecord;

typedef struct ReaperWfLogEntry {
    ReaperWfLogRecord record;
    uint8_t *payload;
} ReaperWfLogEntry;

typedef struct ReaperWfLogError {
    int code;
    uint64_t byte_offset;
    char message[160];
} ReaperWfLogError;

typedef struct ReaperWfLogWriter {
    FILE *stream;
    ReaperWfLogHeader header;
    ReaperSha256Context chain;
    uint64_t byte_offset;
    uint32_t last_seq;
    int initialized;
    int failed;
} ReaperWfLogWriter;

typedef struct ReaperWfLogReader {
    FILE *stream;
    ReaperWfLogHeader header;
    ReaperSha256Context chain;
    uint64_t byte_offset;
    uint64_t last_good_offset;
    uint32_t last_seq;
    int initialized;
    int failed;
    int sealed;
    int truncated_tail_dropped;
    int trailer_kind;
} ReaperWfLogReader;

typedef struct ReaperWfLogReport {
    uint32_t records_read;
    uint32_t committed_steps;
    uint32_t compensated_steps;
    uint32_t skipped_steps;
    uint32_t last_sequence;
    uint64_t quarantine_step_hash;
    uint64_t escalation_epoch;
    int truncated_tail_dropped;
    int needs_manual_review;
} ReaperWfLogReport;

/*
 * Undo callbacks MUST make (run_id, target_seq) an atomic deduplication key
 * in the target domain. This closes the crash window between applying an undo
 * and appending COMPENSATE_OK. The callback must enforce timeout_ms itself.
 * Return zero only after the compensation is durably committed.
 */
typedef int (*ReaperWfLogUndoFn)(
    void *context,
    uint64_t run_id,
    uint32_t target_seq,
    uint64_t undo_ref_id,
    const void *snapshot,
    uint32_t snapshot_length,
    uint32_t timeout_ms
);

typedef uint32_t (*ReaperWfLogUndoBudgetFn)(void *context, uint64_t undo_ref_id);

typedef void (*ReaperWfLogQuarantineFn)(
    void *context,
    uint64_t step_hash,
    uint64_t undo_ref_id
);

int reaper_wflog_writer_open(
    ReaperWfLogWriter *writer,
    FILE *stream,
    const ReaperWfLogHeader *header,
    ReaperWfLogError *error
);

int reaper_wflog_writer_append(
    ReaperWfLogWriter *writer,
    const ReaperWfLogRecord *record,
    const void *payload,
    ReaperWfLogError *error
);

int reaper_wflog_writer_seal(
    ReaperWfLogWriter *writer,
    ReaperWfLogTrailerKind trailer_kind,
    ReaperWfLogError *error
);

int reaper_wflog_reader_open(
    ReaperWfLogReader *reader,
    FILE *stream,
    const uint8_t expected_tensor_digest[REAPER_WFLOG_DIGEST_SIZE],
    ReaperWfLogError *error
);

/* Returns 1 for a record, 0 for clean EOF/seal/torn tail, and a negative status. */
int reaper_wflog_reader_next(
    ReaperWfLogReader *reader,
    ReaperWfLogEntry *entry,
    ReaperWfLogError *error
);

void reaper_wflog_entry_release(ReaperWfLogEntry *entry);

/*
 * Verify the complete log before invoking any undo hook. The stream must be
 * opened as "r+b" and remain seekable. A torn final record is discarded at
 * the last validated 64-byte boundary before compensation records are appended.
 */
ReaperWfLogStatus reaper_wflog_rollback(
    FILE *stream,
    const uint8_t expected_tensor_digest[REAPER_WFLOG_DIGEST_SIZE],
    uint32_t timeout_ms,
    ReaperWfLogUndoFn undo,
    ReaperWfLogUndoBudgetFn budget_for_undo,
    ReaperWfLogQuarantineFn quarantine,
    void *context,
    ReaperWfLogReport *report,
    ReaperWfLogError *error
);

/* The first four payload bytes of COMPENSATE_OK/FAIL are the original commit seq. */
void reaper_wflog_encode_target_seq(uint32_t target_seq, uint8_t output[4]);
uint32_t reaper_wflog_decode_target_seq(const uint8_t input[4]);

const char *reaper_wflog_status_name(ReaperWfLogStatus status);

#ifdef __cplusplus
}
#endif
#endif
