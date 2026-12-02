#include "reaper/harw.h"
#include "reaper/harw_value.h"

#include <inttypes.h>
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
        "  reaper-harw value-json <value.harw>\n"
        "  reaper-harw import-jsonl <input.jsonl> <output.harw>\n"
        "  reaper-harw export-jsonl <input.harw> <output.jsonl>\n"
        "  reaper-harw import-json <input.json> <output.harw>\n"
        "  reaper-harw export-json <input.harw> <output.json>\n",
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
                        "reaper-harw: invalid value in record %" PRIu64
                        " at %zu:%zu: %s\n",
                        record.sequence, value_error.line,
                        value_error.column, value_error.message);
                } else {
                    reaper_harw_value_free(&value);
                }
            }
            continue;
        }
        if (status == REAPER_HARW_READ_CHECKSUM) {
            ++checksum_errors;
            (void)fprintf(stderr,
                "reaper-harw: checksum mismatch at byte %" PRIu64
                " (record %" PRIu64 ")\n",
                error.byte_offset, record.sequence);
            continue;
        }
        if (status == REAPER_HARW_READ_LIMIT) {
            (void)fprintf(stderr, "reaper-harw: %s at byte %" PRIu64 "\n",
                          error.message, error.byte_offset);
            break;
        }
        break;
    }

    int exit_code = 0;
    if (status == REAPER_HARW_READ_EOF) {
        (void)printf(
            "HARW/1: %zu complete records; last sequence %" PRIu64
            "; %zu invalid values\n",
            valid_records, reader.last_sequence, invalid_values);
        if (checksum_errors != 0u || invalid_values != 0u) exit_code = 1;
    } else if (status == REAPER_HARW_READ_TRUNCATED) {
        (void)fprintf(stderr,
            "HARW/1: recoverable truncated tail after %zu complete records "
            "(byte %" PRIu64 "): %s\n",
            valid_records, error.byte_offset, error.message);
        exit_code = 2;
    } else {
        (void)fprintf(stderr,
            "reaper-harw: invalid stream at byte %" PRIu64 ": %s\n",
            error.byte_offset, error.message);
        exit_code = 1;
    }

    free(payload);
    (void)fclose(stream);
    return exit_code;
}

typedef enum {
    HARW_LINE_ERROR = -1,
    HARW_LINE_LIMIT = -2,
    HARW_LINE_EOF = 0,
    HARW_LINE_VALUE = 1
} HarwLineStatus;

static HarwLineStatus read_jsonl_line(FILE *input, unsigned char *buffer,
                                      size_t capacity, size_t *length)
{
    size_t used = 0u;
    int saw_byte = 0;
    int byte;

    while ((byte = fgetc(input)) != EOF && byte != '\n') {
        saw_byte = 1;
        if (used == capacity) return HARW_LINE_LIMIT;
        buffer[used++] = (unsigned char)byte;
    }
    if (byte == EOF && ferror(input)) return HARW_LINE_ERROR;
    if (byte == EOF && !saw_byte) return HARW_LINE_EOF;

    if (used != 0u && buffer[used - 1u] == '\r') --used;
    *length = used;
    return HARW_LINE_VALUE;
}

static int copy_stream(FILE *source, FILE *destination)
{
    unsigned char buffer[8192];
    for (;;) {
        const size_t got = fread(buffer, 1u, sizeof buffer, source);
        if (got != 0u && fwrite(buffer, 1u, got, destination) != got)
            return 0;
        if (got < sizeof buffer) {
            if (ferror(source)) return 0;
            break;
        }
    }
    return fflush(destination) == 0;
}

static int import_jsonl(const char *input_path, const char *output_path)
{
    FILE *input = fopen(input_path, "rb");
    if (input == NULL) {
        (void)fprintf(stderr, "reaper-harw: cannot open JSONL input %s\n",
                      input_path);
        return 2;
    }
    FILE *staging = tmpfile();
    if (staging == NULL) {
        (void)fputs("reaper-harw: cannot create transactional staging file\n",
                    stderr);
        (void)fclose(input);
        return 2;
    }

    unsigned char *line = (unsigned char *)malloc(
        REAPER_HARW_VALUE_MAX_BYTES);
    if (line == NULL) {
        (void)fputs("reaper-harw: cannot allocate bounded JSONL line buffer\n",
                    stderr);
        (void)fclose(staging);
        (void)fclose(input);
        return 2;
    }

    ReaperHarwWriter writer;
    ReaperHarwError frame_error;
    if (!reaper_harw_writer_open(&writer, staging, 0u, 0u, 1,
                                 &frame_error)) {
        (void)fprintf(stderr, "reaper-harw: %s\n", frame_error.message);
        free(line);
        (void)fclose(staging);
        (void)fclose(input);
        return 2;
    }

    uint64_t sequence = 0u;
    size_t line_number = 0u;
    int result = 0;

    for (;;) {
        size_t length = 0u;
        const HarwLineStatus line_status = read_jsonl_line(
            input, line, REAPER_HARW_VALUE_MAX_BYTES, &length);
        if (line_status == HARW_LINE_EOF) break;
        ++line_number;
        if (line_status == HARW_LINE_ERROR) {
            (void)fprintf(stderr,
                "reaper-harw: I/O error while reading JSONL line %zu\n",
                line_number);
            result = 2;
            break;
        }
        if (line_status == HARW_LINE_LIMIT) {
            (void)fprintf(stderr,
                "reaper-harw: JSONL line %zu exceeds the 16 MiB limit\n",
                line_number);
            result = 1;
            break;
        }
        if (length == 0u) {
            (void)fprintf(stderr,
                "reaper-harw: empty JSONL line %zu is not permitted\n",
                line_number);
            result = 1;
            break;
        }

        ReaperHarwValue parsed;
        ReaperHarwValueError value_error;
        if (!reaper_harw_value_parse_json(line, length, &parsed,
                                          &value_error)) {
            (void)fprintf(stderr,
                "reaper-harw: invalid JSONL line %zu at %zu:%zu: %s\n",
                line_number, value_error.line, value_error.column,
                value_error.message);
            result = 1;
            break;
        }
        reaper_harw_value_free(&parsed);

        if (sequence == UINT64_MAX) {
            (void)fputs("reaper-harw: JSONL record sequence overflow\n",
                        stderr);
            result = 1;
            break;
        }
        ++sequence;

        ReaperHarwRecord record;
        memset(&record, 0, sizeof record);
        record.sequence = sequence;
        (void)snprintf(record.kind, sizeof record.kind, "%s", "event");
        (void)snprintf(record.channel, sizeof record.channel, "%s", "jsonl");
        (void)snprintf(record.id, sizeof record.id,
                       "jsonl-%" PRIu64, sequence);
        (void)snprintf(record.schema, sizeof record.schema, "%s",
                       "json.value.v1");
        record.context_epoch = 0u;
        record.payload_length = length;

        if (!reaper_harw_writer_append(&writer, &record, line,
                                       &frame_error)) {
            (void)fprintf(stderr,
                "reaper-harw: cannot frame JSONL line %zu: %s\n",
                line_number, frame_error.message);
            result = 2;
            break;
        }
    }

    if (result == 0 && !reaper_harw_writer_flush(&writer, &frame_error)) {
        (void)fprintf(stderr, "reaper-harw: %s\n", frame_error.message);
        result = 2;
    }
    if (fclose(input) != 0 && result == 0) result = 2;
    free(line);

    if (result == 0) {
        if (fseek(staging, 0, SEEK_SET) != 0) {
            result = 2;
        } else {
            FILE *output = fopen(output_path, "wb");
            if (output == NULL) {
                (void)fprintf(stderr,
                    "reaper-harw: cannot open HARW output %s\n", output_path);
                result = 2;
            } else {
                if (!copy_stream(staging, output)) result = 2;
                if (fclose(output) != 0) result = 2;
            }
        }
    }

    (void)fclose(staging);
    if (result == 0) {
        (void)printf("HARW/1: imported %" PRIu64
                     " JSONL records from %s\n", sequence, input_path);
    }
    return result;
}

static int import_json_document(const char *input_path,
                                const char *output_path)
{
    unsigned char *source = NULL;
    size_t source_length = 0u;
    if (!read_value_file(input_path, &source, &source_length)) {
        (void)fprintf(stderr, "reaper-harw: cannot read bounded JSON input %s\n",
                      input_path);
        return 2;
    }

    ReaperHarwValue value;
    ReaperHarwValueError value_error;
    if (!reaper_harw_value_parse_json(source, source_length,
                                      &value, &value_error)) {
        (void)fprintf(stderr, "reaper-harw: invalid JSON at %zu:%zu: %s\n",
                      value_error.line, value_error.column,
                      value_error.message);
        free(source);
        return 1;
    }
    reaper_harw_value_free(&value);

    FILE *staging = tmpfile();
    if (staging == NULL) {
        (void)fputs("reaper-harw: cannot create transactional staging file\n",
                    stderr);
        free(source);
        return 2;
    }

    ReaperHarwWriter writer;
    ReaperHarwError frame_error;
    int result = 0;
    if (!reaper_harw_writer_open(&writer, staging, 0u, 0u, 1,
                                 &frame_error)) {
        (void)fprintf(stderr, "reaper-harw: %s\n", frame_error.message);
        result = 2;
    } else {
        ReaperHarwRecord record;
        memset(&record, 0, sizeof record);
        record.sequence = 1u;
        (void)snprintf(record.kind, sizeof record.kind, "%s", "doc");
        (void)snprintf(record.channel, sizeof record.channel, "%s", "json");
        (void)snprintf(record.id, sizeof record.id, "%s", "json-doc-1");
        (void)snprintf(record.schema, sizeof record.schema, "%s",
                       "json.value.v1");
        record.payload_length = source_length;
        if (!reaper_harw_writer_append(&writer, &record, source,
                                       &frame_error) ||
            !reaper_harw_writer_flush(&writer, &frame_error)) {
            (void)fprintf(stderr, "reaper-harw: %s\n", frame_error.message);
            result = 2;
        }
    }
    free(source);

    if (result == 0) {
        if (fseek(staging, 0, SEEK_SET) != 0) {
            result = 2;
        } else {
            FILE *output = fopen(output_path, "wb");
            if (output == NULL) {
                (void)fprintf(stderr,
                    "reaper-harw: cannot open HARW output %s\n", output_path);
                result = 2;
            } else {
                if (!copy_stream(staging, output)) result = 2;
                if (fclose(output) != 0) result = 2;
            }
        }
    }
    (void)fclose(staging);
    if (result == 0)
        (void)printf("HARW/1: imported one JSON document from %s\n",
                     input_path);
    return result;
}

static int export_json_document(const char *input_path,
                                const char *output_path)
{
    FILE *input = fopen(input_path, "rb");
    if (input == NULL) {
        (void)fprintf(stderr, "reaper-harw: cannot open HARW input %s\n",
                      input_path);
        return 2;
    }
    FILE *staging = tmpfile();
    unsigned char *payload = (unsigned char *)malloc(
        REAPER_HARW_DEFAULT_MAX_RECORD_BYTES);
    if (staging == NULL || payload == NULL) {
        (void)fputs("reaper-harw: cannot allocate transactional export resources\n",
                    stderr);
        if (staging != NULL) (void)fclose(staging);
        free(payload);
        (void)fclose(input);
        return 2;
    }

    ReaperHarwReader reader;
    ReaperHarwError frame_error;
    if (!reaper_harw_reader_open(&reader, input, 0u, &frame_error)) {
        (void)fprintf(stderr, "reaper-harw: %s\n", frame_error.message);
        free(payload);
        (void)fclose(staging);
        (void)fclose(input);
        return 1;
    }

    ReaperHarwRecord record;
    ReaperHarwReadStatus status = reaper_harw_reader_next(
        &reader, &record, payload,
        REAPER_HARW_DEFAULT_MAX_RECORD_BYTES, &frame_error);
    int result = 0;
    if (status != REAPER_HARW_READ_RECORD ||
        strcmp(record.kind, "doc") != 0) {
        (void)fputs("reaper-harw: JSON export requires exactly one doc record\n",
                    stderr);
        result = 1;
    } else {
        ReaperHarwValue value;
        ReaperHarwValueError value_error;
        if (!reaper_harw_value_parse(payload, record.payload_length,
                                     &value, &value_error)) {
            (void)fprintf(stderr,
                "reaper-harw: invalid document value at %zu:%zu: %s\n",
                value_error.line, value_error.column, value_error.message);
            result = 1;
        } else {
            if (!reaper_harw_value_write_json(&value, staging)) {
                (void)fputs(
                    "reaper-harw: document contains HARW-only values and "
                    "cannot be exported to JSON losslessly\n", stderr);
                result = 1;
            }
            reaper_harw_value_free(&value);
        }
    }

    if (result == 0) {
        status = reaper_harw_reader_next(
            &reader, &record, payload,
            REAPER_HARW_DEFAULT_MAX_RECORD_BYTES, &frame_error);
        if (status != REAPER_HARW_READ_EOF) {
            (void)fputs("reaper-harw: JSON export requires exactly one record\n",
                        stderr);
            result = 1;
        }
    }

    free(payload);
    if (fclose(input) != 0 && result == 0) result = 2;
    if (result == 0) {
        if (fseek(staging, 0, SEEK_SET) != 0) {
            result = 2;
        } else {
            FILE *output = fopen(output_path, "wb");
            if (output == NULL) {
                (void)fprintf(stderr,
                    "reaper-harw: cannot open JSON output %s\n", output_path);
                result = 2;
            } else {
                if (!copy_stream(staging, output)) result = 2;
                if (fclose(output) != 0) result = 2;
            }
        }
    }

    (void)fclose(staging);
    if (result == 0)
        (void)printf("HARW/1: exported one JSON document to %s\n",
                     output_path);
    return result;
}

static int export_jsonl(const char *input_path, const char *output_path)
{
    FILE *input = fopen(input_path, "rb");
    if (input == NULL) {
        (void)fprintf(stderr, "reaper-harw: cannot open HARW input %s\n",
                      input_path);
        return 2;
    }
    FILE *staging = tmpfile();
    if (staging == NULL) {
        (void)fputs("reaper-harw: cannot create transactional staging file\n",
                    stderr);
        (void)fclose(input);
        return 2;
    }

    unsigned char *payload = (unsigned char *)malloc(
        REAPER_HARW_DEFAULT_MAX_RECORD_BYTES);
    if (payload == NULL) {
        (void)fputs("reaper-harw: cannot allocate bounded record buffer\n",
                    stderr);
        (void)fclose(staging);
        (void)fclose(input);
        return 2;
    }

    ReaperHarwReader reader;
    ReaperHarwError frame_error;
    if (!reaper_harw_reader_open(&reader, input, 0u, &frame_error)) {
        (void)fprintf(stderr, "reaper-harw: %s\n", frame_error.message);
        free(payload);
        (void)fclose(staging);
        (void)fclose(input);
        return 1;
    }

    size_t exported = 0u;
    int result = 0;
    for (;;) {
        ReaperHarwRecord record;
        const ReaperHarwReadStatus status = reaper_harw_reader_next(
            &reader, &record, payload,
            REAPER_HARW_DEFAULT_MAX_RECORD_BYTES, &frame_error);
        if (status == REAPER_HARW_READ_EOF) break;
        if (status != REAPER_HARW_READ_RECORD) {
            (void)fprintf(stderr,
                "reaper-harw: cannot export stream at byte %" PRIu64 ": %s\n",
                frame_error.byte_offset, frame_error.message);
            result = status == REAPER_HARW_READ_TRUNCATED ? 2 : 1;
            break;
        }
        if (strcmp(record.kind, "doc") != 0 &&
            strcmp(record.kind, "event") != 0) {
            (void)fprintf(stderr,
                "reaper-harw: record %" PRIu64
                " has kind '%s'; JSONL export accepts doc/event only\n",
                record.sequence, record.kind);
            result = 1;
            break;
        }

        ReaperHarwValue value;
        ReaperHarwValueError value_error;
        if (!reaper_harw_value_parse(payload, record.payload_length,
                                     &value, &value_error)) {
            (void)fprintf(stderr,
                "reaper-harw: invalid value in record %" PRIu64
                " at %zu:%zu: %s\n",
                record.sequence, value_error.line, value_error.column,
                value_error.message);
            result = 1;
            break;
        }
        if (!reaper_harw_value_write_json(&value, staging)) {
            (void)fprintf(stderr,
                "reaper-harw: record %" PRIu64
                " contains HARW-only values and cannot be exported losslessly\n",
                record.sequence);
            reaper_harw_value_free(&value);
            result = 1;
            break;
        }
        reaper_harw_value_free(&value);
        ++exported;
    }

    free(payload);
    if (fclose(input) != 0 && result == 0) result = 2;

    if (result == 0) {
        if (fseek(staging, 0, SEEK_SET) != 0) {
            result = 2;
        } else {
            FILE *output = fopen(output_path, "wb");
            if (output == NULL) {
                (void)fprintf(stderr,
                    "reaper-harw: cannot open JSONL output %s\n", output_path);
                result = 2;
            } else {
                if (!copy_stream(staging, output)) result = 2;
                if (fclose(output) != 0) result = 2;
            }
        }
    }

    (void)fclose(staging);
    if (result == 0) {
        (void)printf("HARW/1: exported %zu JSONL records to %s\n",
                     exported, output_path);
    }
    return result;
}

int main(int argc, char **argv)
{
    if (argc == 3 && strcmp(argv[1], "verify") == 0)
        return verify_stream(argv[2], 0);
    if (argc == 3 && strcmp(argv[1], "verify-values") == 0)
        return verify_stream(argv[2], 1);
    if (argc == 3 && strcmp(argv[1], "value-check") == 0)
        return run_value_command(argv[1], argv[2]);
    if (argc == 3 && strcmp(argv[1], "value-json") == 0)
        return run_value_command(argv[1], argv[2]);
    if (argc == 4 && strcmp(argv[1], "import-json") == 0)
        return import_json_document(argv[2], argv[3]);
    if (argc == 4 && strcmp(argv[1], "export-json") == 0)
        return export_json_document(argv[2], argv[3]);
    if (argc == 4 && strcmp(argv[1], "import-jsonl") == 0)
        return import_jsonl(argv[2], argv[3]);
    if (argc == 4 && strcmp(argv[1], "export-jsonl") == 0)
        return export_jsonl(argv[2], argv[3]);
    usage(stderr);
    return 2;
}
