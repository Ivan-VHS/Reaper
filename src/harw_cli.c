#include "reaper/harw.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void usage(FILE *output)
{
    (void)fputs("Reaper HARW v1 stream verifier\n"
               "Usage: reaper-harw verify <file.harw>\n", output);
}

int main(int argc, char **argv)
{
    if (argc != 3 || strcmp(argv[1], "verify") != 0) {
        usage(stderr);
        return 2;
    }

    FILE *stream = fopen(argv[2], "rb");
    if (stream == NULL) {
        (void)fprintf(stderr, "reaper-harw: cannot open %s\n", argv[2]);
        return 2;
    }

    unsigned char *payload = (unsigned char *)malloc(
        REAPER_HARW_DEFAULT_MAX_RECORD_BYTES);
    if (payload == NULL) {
        (void)fputs("reaper-harw: cannot allocate bounded record buffer\n",
                    stderr);
        (void)fclose(stream);
        return 2;
    }

    ReaperHarwReader reader;
    ReaperHarwError error;
    if (!reaper_harw_reader_open(&reader, stream, 0u, &error)) {
        (void)fprintf(stderr, "reaper-harw: %s at byte %llu\n",
                      error.message, (unsigned long long)error.byte_offset);
        free(payload);
        (void)fclose(stream);
        return 1;
    }

    size_t valid_records = 0u;
    size_t checksum_errors = 0u;
    size_t limit_errors = 0u;
    ReaperHarwRecord record;
    ReaperHarwReadStatus status;

    for (;;) {
        status = reaper_harw_reader_next(
            &reader, &record, payload,
            REAPER_HARW_DEFAULT_MAX_RECORD_BYTES, &error);
        if (status == REAPER_HARW_READ_RECORD) {
            ++valid_records;
            continue;
        }
        if (status == REAPER_HARW_READ_CHECKSUM) {
            ++checksum_errors;
            (void)fprintf(stderr,
                "reaper-harw: checksum mismatch at byte %llu (record %llu)\n",
                (unsigned long long)error.byte_offset,
                (unsigned long long)record.sequence);
            continue;
        }
        if (status == REAPER_HARW_READ_LIMIT) {
            ++limit_errors;
            (void)fprintf(stderr,
                "reaper-harw: record %llu exceeds the configured limit\n",
                (unsigned long long)record.sequence);
            continue;
        }
        break;
    }

    int exit_code = 0;
    if (status == REAPER_HARW_READ_EOF) {
        (void)printf("HARW/1: %zu complete records; last sequence %llu\n",
                     valid_records,
                     (unsigned long long)reader.last_sequence);
        if (checksum_errors != 0u || limit_errors != 0u) exit_code = 1;
    } else if (status == REAPER_HARW_READ_TRUNCATED) {
        (void)fprintf(stderr,
            "HARW/1: recoverable truncated tail after %zu complete records "
            "(byte %llu): %s\n",
            valid_records, (unsigned long long)error.byte_offset,
            error.message);
        exit_code = 2;
    } else {
        (void)fprintf(stderr, "reaper-harw: invalid stream at byte %llu: %s\n",
                      (unsigned long long)error.byte_offset, error.message);
        exit_code = 1;
    }

    free(payload);
    (void)fclose(stream);
    return exit_code;
}
