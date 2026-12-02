#include "reaper/harw.h"
#include "reaper/harw_value.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void usage(FILE *output)
{
    (void)fputs(
        "Reaper HARW v1 tools\n"
        "Usage:\n"
        "  reaper-harw verify <file.harw>\n"
        "  reaper-harw verify-values <file.harw>\n"
        "  reaper-harw value-check <value.harw>\n"
        "  reaper-harw value-json <value.harw>\n",
        output);
}

static int read_value_file(const char *path, unsigned char **bytes,
                           size_t *length)
{
    FILE *stream = fopen(path, "rb");
    if (stream == NULL) return 0;
    if (fseek(stream, 0, SEEK_END) != 0) {
        (void)fclose(stream);
        return 0;
    }
    const long end = ftell(stream);
    if (end <= 0 ||
        (unsigned long)end > (unsigned long)REAPER_HARW_VALUE_MAX_BYTES ||
        fseek(stream, 0, SEEK_SET) != 0) {
        (void)fclose(stream);
        return 0;
    }
    const size_t size = (size_t)end;
    unsigned char *buffer = (unsigned char *)malloc(size);
    if (buffer == NULL) {
        (void)fclose(stream);
        return 0;
    }
    const size_t got = fread(buffer, 1u, size, stream);
    const int ok = got == size && !ferror(stream);
    (void)fclose(stream);
    if (!ok) {
        free(buffer);
        return 0;
    }
    *bytes = buffer;
    *length = size;
    return 1;
}

static int run_value_command(const char *command, const char *path)
{
    unsigned char *bytes = NULL;
    size_t length = 0u;
    if (!read_value_file(path, &bytes, &length)) {
        (void)fprintf(stderr, "reaper-harw: cannot read bounded value file %s\n",
                      path);
        return 2;
    }

    ReaperHarwValue value;
    ReaperHarwValueError error;
    if (!reaper_harw_value_parse(bytes, length, &value, &error)) {
        (void)fprintf(stderr, "reaper-harw: %s:%zu:%zu: %s\n",
                      path, error.line, error.column, error.message);
        free(bytes);
        return 1;
    }
    free(bytes);

    int result = 0;
    if (strcmp(command, "value-json") == 0) {
        if (!reaper_harw_value_write_json(&value, stdout)) {
            (void)fputs(
                "reaper-harw: value contains HARW-only typed data and "
                "cannot be exported to JSON without an explicit conversion\n",
                stderr);
            result = 1;
        }
    } else {
        (void)printf("HARW value: valid; %zu nodes; root=%s\n",
                     value.length,
                     reaper_harw_value_kind_name(
                         value.nodes[value.root].kind));
    }
    reaper_harw_value_free(&value);
    return result;
}

static int verify_stream(const char *path, int verify_values)
{
    FILE *stream = fopen(path, "rb");
    if (stream == NULL) {
        (void)fprintf(stderr, "reaper-harw: cannot open %s\n", path);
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
    size_t invalid_values = 0u;
    ReaperHarwRecord record;
    ReaperHarwReadStatus status;

    for (;;) {
        status = reaper_harw_reader_next(
            &reader, &record, payload,
            REAPER_HARW_DEFAULT_MAX_RECORD_BYTES, &error);
        if (status == REAPER_HARW_READ_RECORD) {
            ++valid_records;
            if (verify_values) {
                ReaperHarwValue value;
                ReaperHarwValueError value_error;
                if (!reaper_harw_value_parse(payload, record.payload_length,
                                             &value, &value_error)) {
                    ++invalid_values;
                    (void)fprintf(stderr,
                        "reaper-harw: invalid value in record %llu at %zu:%zu: %s\n",
                        (unsigned long long)record.sequence,
                        value_error.line, value_error.column,
                        value_error.message);
                } else {
                    reaper_harw_value_free(&value);
                }
            }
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
            (void)fprintf(stderr, "reaper-harw: %s at byte %llu\n",
                          error.message,
                          (unsigned long long)error.byte_offset);
            break;
        }
        break;
    }

    int exit_code = 0;
    if (status == REAPER_HARW_READ_EOF) {
        (void)printf(
            "HARW/1: %zu complete records; last sequence %llu; "
            "%zu invalid values\n",
            valid_records, (unsigned long long)reader.last_sequence,
            invalid_values);
        if (checksum_errors != 0u || invalid_values != 0u) exit_code = 1;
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

int main(int argc, char **argv)
{
    if (argc != 3) {
        usage(stderr);
        return 2;
    }
    if (strcmp(argv[1], "verify") == 0)
        return verify_stream(argv[2], 0);
    if (strcmp(argv[1], "verify-values") == 0)
        return verify_stream(argv[2], 1);
    if (strcmp(argv[1], "value-check") == 0 ||
        strcmp(argv[1], "value-json") == 0)
        return run_value_command(argv[1], argv[2]);
    usage(stderr);
    return 2;
}
