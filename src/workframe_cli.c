#include "reaper/workframe_rollback.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *kind_name(uint16_t kind)
{
    switch (kind) {
        case REAPER_WF_LOG_STEP_ENTER: return "STEP_ENTER";
        case REAPER_WF_LOG_STEP_COMMIT: return "STEP_COMMIT";
        case REAPER_WF_LOG_STEP_FAIL: return "STEP_FAIL";
        case REAPER_WF_LOG_COMPENSATE_OK: return "COMPENSATE_OK";
        case REAPER_WF_LOG_COMPENSATE_FAIL: return "COMPENSATE_FAIL";
        case REAPER_WF_LOG_EPOCH_SEAL: return "EPOCH_SEAL";
        case REAPER_WF_LOG_ISOLATION_BOUNDARY: return "ISOLATION_BOUNDARY";
        default: return "UNKNOWN";
    }
}

static int parse_digest(const char *text, uint8_t digest[32])
{
    size_t index;
    if (text == NULL || strlen(text) != 64u) return 0;
    for (index = 0u; index < 32u; ++index) {
        const unsigned char high = (unsigned char)text[index * 2u];
        const unsigned char low = (unsigned char)text[index * 2u + 1u];
        unsigned high_value;
        unsigned low_value;
        if (high >= '0' && high <= '9') high_value = (unsigned)(high - '0');
        else if (high >= 'a' && high <= 'f') high_value = (unsigned)(high - 'a' + 10u);
        else if (high >= 'A' && high <= 'F') high_value = (unsigned)(high - 'A' + 10u);
        else return 0;
        if (low >= '0' && low <= '9') low_value = (unsigned)(low - '0');
        else if (low >= 'a' && low <= 'f') low_value = (unsigned)(low - 'a' + 10u);
        else if (low >= 'A' && low <= 'F') low_value = (unsigned)(low - 'A' + 10u);
        else return 0;
        digest[index] = (uint8_t)((high_value << 4u) | low_value);
    }
    return 1;
}

static int print_record(const ReaperWfLogEntry *entry)
{
    const ReaperWfLogRecord *record = &entry->record;
    if (printf("{\"seq\":%" PRIu32 ",\"kind\":\"%s\","
               "\"topo_depth\":%" PRIu16 ",\"step_hash\":\"0x%016" PRIx64 "\","
               "\"undo_ref_id\":%" PRIu64 ",\"payload_len\":%" PRIu32 ","
               "\"record_crc32c\":\"0x%08" PRIx32 "\"",
               record->seq, kind_name(record->kind), record->topo_depth,
               record->step_hash, record->undo_ref_id, record->payload_len,
               record->record_crc32c) < 0) return 0;
    if (record->kind == (uint16_t)REAPER_WF_LOG_COMPENSATE_OK ||
        record->kind == (uint16_t)REAPER_WF_LOG_COMPENSATE_FAIL) {
        const uint32_t target = reaper_wflog_decode_target_seq(entry->payload);
        if (printf(",\"target_seq\":%" PRIu32, target) < 0) return 0;
    }
    return puts("}") >= 0;
}

static int command_dump(int argc, char **argv)
{
    const char *path;
    FILE *stream;
    uint8_t header[REAPER_WFLOG_HEADER_SIZE];
    uint8_t digest[REAPER_WFLOG_DIGEST_SIZE];
    ReaperWfLogReader reader;
    ReaperWfLogError error = {0};
    int only_compensations = 0;
    int status;
    if (argc < 4) return 2;
    path = argv[3];
    for (int index = 4; index < argc; ++index) {
        if (strcmp(argv[index], "--only-compensations") == 0)
            only_compensations = 1;
        else if (strcmp(argv[index], "--canonical") == 0) {
            /* JSONL output is canonical by construction. */
        } else {
            fprintf(stderr, "wf-cli: unknown log dump option: %s\n", argv[index]);
            return 2;
        }
    }
    stream = fopen(path, "rb");
    if (stream == NULL) {
        perror("wf-cli: open log");
        return 2;
    }
    if (fread(header, 1u, sizeof header, stream) != sizeof header) {
        fprintf(stderr, "wf-cli: truncated WFRL header\n");
        fclose(stream);
        return 3;
    }
    memcpy(digest, header + 28u, sizeof digest);
    if (!reaper_wflog_reader_open(&reader, stream, digest, &error)) {
        fprintf(stderr, "wf-cli: %s at byte %" PRIu64 ": %s\n",
                reaper_wflog_status_name((ReaperWfLogStatus)error.code),
                error.byte_offset, error.message);
        fclose(stream);
        return 3;
    }
    for (;;) {
        ReaperWfLogEntry entry;
        status = reaper_wflog_reader_next(&reader, &entry, &error);
        if (status < 0) {
            fprintf(stderr, "wf-cli: %s at byte %" PRIu64 ": %s\n",
                    reaper_wflog_status_name((ReaperWfLogStatus)status),
                    error.byte_offset, error.message);
            fclose(stream);
            return 3;
        }
        if (status == 0) break;
        if (!only_compensations ||
            entry.record.kind == (uint16_t)REAPER_WF_LOG_COMPENSATE_OK ||
            entry.record.kind == (uint16_t)REAPER_WF_LOG_COMPENSATE_FAIL) {
            if (!print_record(&entry)) {
                reaper_wflog_entry_release(&entry);
                fclose(stream);
                return 4;
            }
        }
        reaper_wflog_entry_release(&entry);
    }
    if (reader.truncated_tail_dropped)
        fprintf(stderr, "wf-cli: truncated_tail_dropped=true; validated prefix shown\n");
    if (!reader.sealed)
        fprintf(stderr, "wf-cli: journal is open (no commit/abort trailer yet)\n");
    if (fclose(stream) != 0) return 4;
    return 0;
}

static int command_verify(int argc, char **argv)
{
    const char *path;
    const char *digest_text = NULL;
    uint8_t digest[REAPER_WFLOG_DIGEST_SIZE];
    FILE *stream;
    ReaperWfLogReader reader;
    ReaperWfLogError error = {0};
    uint32_t records = 0u;
    int status;
    if (argc < 5) return 2;
    path = argv[3];
    for (int index = 4; index + 1 < argc; ++index) {
        if (strcmp(argv[index], "--tensor-digest") == 0)
            digest_text = argv[++index];
        else {
            fprintf(stderr, "wf-cli: unknown verify option: %s\n", argv[index]);
            return 2;
        }
    }
    if (!parse_digest(digest_text, digest)) {
        fprintf(stderr, "wf-cli: --tensor-digest must be 64 hexadecimal characters\n");
        return 2;
    }
    stream = fopen(path, "rb");
    if (stream == NULL) {
        perror("wf-cli: open log");
        return 2;
    }
    if (!reaper_wflog_reader_open(&reader, stream, digest, &error)) {
        fprintf(stderr, "wf-cli: %s: %s\n",
                reaper_wflog_status_name((ReaperWfLogStatus)error.code), error.message);
        fclose(stream);
        return error.code == REAPER_WF_LOG_DIGEST_MISMATCH ? 5 : 3;
    }
    for (;;) {
        ReaperWfLogEntry entry;
        status = reaper_wflog_reader_next(&reader, &entry, &error);
        if (status < 0) {
            fprintf(stderr, "wf-cli: %s: %s\n",
                    reaper_wflog_status_name((ReaperWfLogStatus)status), error.message);
            fclose(stream);
            return 3;
        }
        if (status == 0) break;
        ++records;
        reaper_wflog_entry_release(&entry);
    }
    if (reader.truncated_tail_dropped) {
        printf("WFRL_VERIFY:PARTIAL records=%" PRIu32 " truncated_tail_dropped=true\n", records);
    } else if (reader.sealed) {
        printf("WFRL_VERIFY:PASS records=%" PRIu32 " sealed=true\n", records);
    } else {
        printf("WFRL_VERIFY:PARTIAL records=%" PRIu32 " sealed=false\n", records);
    }
    if (fclose(stream) != 0) return 4;
    return 0;
}

static void print_usage(void)
{
    fprintf(stderr,
        "Usage:\n"
        "  wf-cli log dump FILE [--only-compensations] [--canonical]\n"
        "  wf-cli log verify FILE --tensor-digest HEX64\n");
}

int main(int argc, char **argv)
{
    if (argc >= 2 && strcmp(argv[1], "log") == 0 &&
        argc >= 3 && strcmp(argv[2], "dump") == 0)
        return command_dump(argc, argv);
    if (argc >= 2 && strcmp(argv[1], "log") == 0 &&
        argc >= 3 && strcmp(argv[2], "verify") == 0)
        return command_verify(argc, argv);
    print_usage();
    return 2;
}
