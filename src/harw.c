#include "reaper/harw.h"

#include <inttypes.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void set_error(ReaperHarwError *error, int code, uint64_t offset,
                      const char *message)
{
    if (error == NULL) return;
    error->code = code;
    error->byte_offset = offset;
    (void)snprintf(error->message, sizeof error->message, "%s", message);
}

static uint32_t crc32c_update(uint32_t crc, const unsigned char *bytes,
                              size_t length)
{
    for (size_t i = 0u; i < length; ++i) {
        crc ^= (uint32_t)bytes[i];
        for (unsigned bit = 0u; bit < 8u; ++bit) {
            const uint32_t mask = (uint32_t)-(int32_t)(crc & 1u);
            crc = (crc >> 1u) ^ (UINT32_C(0x82F63B78) & mask);
        }
    }
    return crc;
}

uint32_t reaper_harw_crc32c(const void *data, size_t length)
{
    if (data == NULL && length != 0u) return 0u;
    return crc32c_update(UINT32_MAX, (const unsigned char *)data, length)
           ^ UINT32_MAX;
}

static int utf8_valid(const unsigned char *s, size_t length)
{
    size_t i = 0u;
    while (i < length) {
        const unsigned char lead = s[i];
        size_t width = 0u;
        if (lead == 0u) return 0;
        if (lead <= 0x7fu) width = 1u;
        else if (lead >= 0xc2u && lead <= 0xdfu) width = 2u;
        else if (lead >= 0xe0u && lead <= 0xefu) width = 3u;
        else if (lead >= 0xf0u && lead <= 0xf4u) width = 4u;
        else return 0;
        if (width > length - i) return 0;
        for (size_t j = 1u; j < width; ++j) {
            const unsigned char next = s[i + j];
            if ((next & 0xc0u) != 0x80u) return 0;
            if (j == 1u &&
                ((lead == 0xe0u && next < 0xa0u) ||
                 (lead == 0xedu && next > 0x9fu) ||
                 (lead == 0xf0u && next < 0x90u) ||
                 (lead == 0xf4u && next > 0x8fu))) return 0;
        }
        i += width;
    }
    return 1;
}

typedef struct {
    uint32_t codepoint;
    uint32_t minimum;
    unsigned remaining;
} ReaperHarwUtf8State;

static int utf8_feed(ReaperHarwUtf8State *state,
                     const unsigned char *bytes, size_t length)
{
    for (size_t i = 0u; i < length; ++i) {
        const unsigned char byte = bytes[i];
        if (state->remaining == 0u) {
            if (byte == 0u) return 0;
            if (byte <= 0x7fu) continue;
            if (byte >= 0xc2u && byte <= 0xdfu) {
                state->codepoint = (uint32_t)(byte & 0x1fu);
                state->minimum = 0x80u;
                state->remaining = 1u;
            } else if (byte >= 0xe0u && byte <= 0xefu) {
                state->codepoint = (uint32_t)(byte & 0x0fu);
                state->minimum = 0x800u;
                state->remaining = 2u;
            } else if (byte >= 0xf0u && byte <= 0xf4u) {
                state->codepoint = (uint32_t)(byte & 0x07u);
                state->minimum = 0x10000u;
                state->remaining = 3u;
            } else {
                return 0;
            }
        } else {
            if ((byte & 0xc0u) != 0x80u) return 0;
            state->codepoint = (state->codepoint << 6u) |
                               (uint32_t)(byte & 0x3fu);
            --state->remaining;
            if (state->remaining == 0u &&
                (state->codepoint < state->minimum ||
                 state->codepoint > 0x10ffffu ||
                 (state->codepoint >= 0xd800u &&
                  state->codepoint <= 0xdfffu))) return 0;
        }
    }
    return 1;
}

static int utf8_finished(const ReaperHarwUtf8State *state)
{
    return state->remaining == 0u;
}

static int token_valid(const char *token, size_t capacity)
{
    size_t length = 0u;
    if (token == NULL || capacity == 0u) return 0;
    while (length < capacity && token[length] != '\0') ++length;
    if (length == 0u || length >= capacity || length > REAPER_HARW_TOKEN_MAX)
        return 0;
    if (length == 1u && token[0] == '-') return 1;
    for (size_t i = 0u; i < length; ++i) {
        const unsigned char c = (unsigned char)token[i];
        const int alpha = (c >= 'A' && c <= 'Z') ||
                          (c >= 'a' && c <= 'z');
        const int digit = c >= '0' && c <= '9';
        if (!alpha && !digit && c != '_' && c != '-' && c != '.' &&
            c != ':' && c != '/') return 0;
    }
    return 1;
}

static int optional_token_valid(const char *token, size_t capacity)
{
    return token != NULL && token[0] == '\0' ? 1 : token_valid(token, capacity);
}

static int kind_valid(const char *kind)
{
    static const char *const kinds[] = {
        "doc", "event", "dict", "schema", "link",
        "window", "checkpoint", "block", "tombstone",
        "begin", "commit", "abort"
    };
    for (size_t i = 0u; i < sizeof kinds / sizeof kinds[0]; ++i)
        if (strcmp(kind, kinds[i]) == 0) return 1;
    return 0;
}

static int parse_u64(const char *text, uint64_t *value)
{
    uint64_t result = 0u;
    if (text == NULL || text[0] == '\0') return 0;
    if (text[0] == '0' && text[1] != '\0') return 0;
    for (size_t i = 0u; text[i] != '\0'; ++i) {
        const unsigned char c = (unsigned char)text[i];
        if (c < '0' || c > '9') return 0;
        const uint64_t digit = (uint64_t)(c - '0');
        if (result > (UINT64_MAX - digit) / 10u) return 0;
        result = result * 10u + digit;
    }
    *value = result;
    return 1;
}

static int parse_u32(const char *text, uint32_t *value)
{
    uint64_t parsed = 0u;
    if (!parse_u64(text, &parsed) || parsed > UINT32_MAX) return 0;
    *value = (uint32_t)parsed;
    return 1;
}

static int parse_size(const char *text, size_t *value)
{
    uint64_t parsed = 0u;
    if (!parse_u64(text, &parsed) || parsed > (uint64_t)SIZE_MAX) return 0;
    *value = (size_t)parsed;
    return 1;
}

static int parse_hex32(const char *text, uint32_t *value)
{
    uint32_t result = 0u;
    if (text == NULL || strlen(text) != 8u) return 0;
    for (size_t i = 0u; i < 8u; ++i) {
        const unsigned char c = (unsigned char)text[i];
        uint32_t digit;
        if (c >= '0' && c <= '9') digit = (uint32_t)(c - '0');
        else if (c >= 'a' && c <= 'f') digit = (uint32_t)(c - 'a') + 10u;
        else if (c >= 'A' && c <= 'F') digit = (uint32_t)(c - 'A') + 10u;
        else return 0;
        result = (result << 4u) | digit;
    }
    *value = result;
    return 1;
}

static int write_all(FILE *stream, const void *data, size_t length)
{
    return length == 0u || fwrite(data, 1u, length, stream) == length;
}

static void copy_token(char *destination, size_t capacity, const char *source)
{
    (void)snprintf(destination, capacity, "%s", source);
}

int reaper_harw_writer_open(ReaperHarwWriter *writer, FILE *stream,
                            uint64_t previous_sequence,
                            uint32_t previous_epoch, int write_magic,
                            ReaperHarwError *error)
{
    if (writer == NULL || stream == NULL) {
        set_error(error, REAPER_HARW_READ_INVALID, 0u,
                  "writer and stream are required");
        return 0;
    }
    memset(writer, 0, sizeof *writer);
    writer->stream = stream;
    writer->last_sequence = previous_sequence;
    writer->last_epoch = previous_epoch;
    if (write_magic != 0 && !write_all(stream, REAPER_HARW_MAGIC,
                                      sizeof REAPER_HARW_MAGIC - 1u)) {
        writer->failed = 1;
        set_error(error, REAPER_HARW_READ_ERROR, 0u,
                  "cannot write HARW stream header");
        return 0;
    }
    writer->initialized = 1;
    return 1;
}

int reaper_harw_writer_append(ReaperHarwWriter *writer,
                              const ReaperHarwRecord *record,
                              const void *payload,
                              ReaperHarwError *error)
{
    char timestamp[32];
    char prefix[REAPER_HARW_HEADER_MAX];
    char header[REAPER_HARW_HEADER_MAX];
    const char *channel;
    const char *id;
    const char *parent;
    const char *schema;
    int prefix_length;
    int header_length;
    uint32_t crc;
    static const unsigned char line_feed = '\n';

    if (writer == NULL || record == NULL || !writer->initialized ||
        writer->failed || writer->stream == NULL) {
        set_error(error, REAPER_HARW_READ_INVALID, 0u,
                  "writer is not in a writable state");
        return 0;
    }
    if (record->sequence <= writer->last_sequence ||
        record->context_epoch < writer->last_epoch) {
        set_error(error, REAPER_HARW_READ_INVALID, 0u,
                  "sequence and context epoch must not move backwards");
        return 0;
    }
    if (!token_valid(record->kind, sizeof record->kind) ||
        !kind_valid(record->kind) ||
        !optional_token_valid(record->channel, sizeof record->channel) ||
        !optional_token_valid(record->id, sizeof record->id) ||
        !optional_token_valid(record->parent, sizeof record->parent) ||
        !optional_token_valid(record->schema, sizeof record->schema)) {
        set_error(error, REAPER_HARW_READ_INVALID, 0u,
                  "record kind or metadata token is invalid");
        return 0;
    }
    if (record->payload_length == 0u || payload == NULL ||
        record->payload_length > REAPER_HARW_DEFAULT_MAX_RECORD_BYTES ||
        !utf8_valid((const unsigned char *)payload, record->payload_length)) {
        set_error(error, REAPER_HARW_READ_INVALID, 0u,
                  "payload must be non-empty, bounded, valid UTF-8");
        return 0;
    }

    if (record->has_timestamp) {
        (void)snprintf(timestamp, sizeof timestamp, "%" PRIu64,
                       record->timestamp_ns);
    } else {
        copy_token(timestamp, sizeof timestamp, "-");
    }
    channel = record->channel[0] == '\0' ? "-" : record->channel;
    id = record->id[0] == '\0' ? "-" : record->id;
    parent = record->parent[0] == '\0' ? "-" : record->parent;
    schema = record->schema[0] == '\0' ? "-" : record->schema;

    prefix_length = snprintf(prefix, sizeof prefix,
        "@%" PRIu64 " %s %s %s %s %s %s %" PRIu32 " %zu ",
        record->sequence, record->kind, timestamp, channel, id, parent,
        schema, record->context_epoch, record->payload_length);
    if (prefix_length < 0 || (size_t)prefix_length >= sizeof prefix) {
        set_error(error, REAPER_HARW_READ_INVALID, 0u,
                  "record header exceeds the HARW header limit");
        return 0;
    }

    crc = UINT32_MAX;
    crc = crc32c_update(crc, (const unsigned char *)prefix,
                        (size_t)prefix_length);
    crc = crc32c_update(crc, &line_feed, 1u);
    crc = crc32c_update(crc, (const unsigned char *)payload,
                        record->payload_length) ^ UINT32_MAX;

    header_length = snprintf(header, sizeof header, "%s%08x\n", prefix, crc);
    if (header_length < 0 || (size_t)header_length >= sizeof header) {
        set_error(error, REAPER_HARW_READ_INVALID, 0u,
                  "final record header exceeds the HARW header limit");
        return 0;
    }

    if (!write_all(writer->stream, header, (size_t)header_length) ||
        !write_all(writer->stream, payload, record->payload_length) ||
        !write_all(writer->stream, &line_feed, 1u)) {
        writer->failed = 1;
        set_error(error, REAPER_HARW_READ_ERROR, 0u,
                  "record write failed; the stream tail is incomplete");
        return 0;
    }
    writer->last_sequence = record->sequence;
    writer->last_epoch = record->context_epoch;
    return 1;
}

int reaper_harw_writer_flush(ReaperHarwWriter *writer,
                             ReaperHarwError *error)
{
    if (writer == NULL || !writer->initialized || writer->failed ||
        writer->stream == NULL) {
        set_error(error, REAPER_HARW_READ_INVALID, 0u,
                  "writer is not in a flushable state");
        return 0;
    }
    if (fflush(writer->stream) != 0) {
        writer->failed = 1;
        set_error(error, REAPER_HARW_READ_ERROR, 0u,
                  "cannot flush HARW stream");
        return 0;
    }
    return 1;
}

int reaper_harw_reader_open(ReaperHarwReader *reader, FILE *stream,
                            size_t max_record_bytes,
                            ReaperHarwError *error)
{
    const unsigned char expected[] = REAPER_HARW_MAGIC;
    if (reader == NULL || stream == NULL) {
        set_error(error, REAPER_HARW_READ_INVALID, 0u,
                  "reader and stream are required");
        return 0;
    }
    memset(reader, 0, sizeof *reader);
    reader->stream = stream;
    reader->max_record_bytes = max_record_bytes == 0u
        ? REAPER_HARW_DEFAULT_MAX_RECORD_BYTES : max_record_bytes;
    for (size_t i = 0u; i < sizeof expected - 1u; ++i) {
        const int byte = fgetc(stream);
        if (byte == EOF || (unsigned char)byte != expected[i]) {
            set_error(error, byte == EOF ? REAPER_HARW_READ_TRUNCATED
                                         : REAPER_HARW_READ_INVALID,
                      reader->byte_offset, "invalid or truncated HARW header");
            return 0;
        }
        ++reader->byte_offset;
    }
    reader->initialized = 1;
    return 1;
}

static int read_header_line(ReaperHarwReader *reader, char *line,
                            size_t capacity, size_t *length,
                            ReaperHarwReadStatus *status,
                            ReaperHarwError *error)
{
    size_t used = 0u;
    for (;;) {
        const int byte = fgetc(reader->stream);
        if (byte == EOF) {
            if (ferror(reader->stream)) {
                *status = REAPER_HARW_READ_ERROR;
                set_error(error, *status, reader->byte_offset,
                          "I/O error while reading record header");
            } else if (used == 0u) {
                *status = REAPER_HARW_READ_EOF;
            } else {
                *status = REAPER_HARW_READ_TRUNCATED;
                set_error(error, *status, reader->byte_offset,
                          "truncated record header");
            }
            return 0;
        }
        ++reader->byte_offset;
        if (byte == '\n') break;
        if (used + 1u >= capacity) {
            *status = REAPER_HARW_READ_INVALID;
            reader->failed = 1;
            set_error(error, *status, reader->byte_offset,
                      "record header exceeds the HARW header limit");
            return 0;
        }
        line[used++] = (char)byte;
    }
    line[used] = '\0';
    *length = used;
    return 1;
}

static int parse_header(char *line, size_t line_length,
                        ReaperHarwRecord *record, char *prefix,
                        size_t prefix_capacity, size_t *prefix_length)
{
    char *tokens[10];
    size_t token_count = 0u;
    char *last_space = NULL;

    if (line_length == 0u || line[0] != '@') return 0;
    for (size_t i = 0u; i < line_length; ++i)
        if (line[i] == ' ') last_space = &line[i];
    if (last_space == NULL || last_space == line ||
        (size_t)(last_space - line + 1) > prefix_capacity) return 0;

    *prefix_length = (size_t)(last_space - line + 1);
    memcpy(prefix, line, *prefix_length);

    for (size_t i = 0u; i < line_length;) {
        size_t start;
        if (line[i] == ' ') return 0;
        start = i;
        while (i < line_length && line[i] != ' ') ++i;
        if (token_count >= sizeof tokens / sizeof tokens[0]) return 0;
        tokens[token_count++] = &line[start];
        if (i < line_length) {
            line[i++] = '\0';
            if (i == line_length || line[i] == ' ') return 0;
        }
    }
    if (token_count != 10u) return 0;
    if (tokens[0][0] != '@' || tokens[0][1] == '\0') return 0;

    uint64_t sequence = 0u;
    if (!parse_u64(tokens[0] + 1, &sequence) || sequence == 0u) return 0;
    if (!kind_valid(tokens[1])) return 0;

    memset(record, 0, sizeof *record);
    record->sequence = sequence;
    if (strcmp(tokens[2], "-") != 0) {
        if (!parse_u64(tokens[2], &record->timestamp_ns)) return 0;
        record->has_timestamp = 1;
    }
    if (!token_valid(tokens[3], REAPER_HARW_TOKEN_MAX + 1u) ||
        !token_valid(tokens[4], REAPER_HARW_TOKEN_MAX + 1u) ||
        !token_valid(tokens[5], REAPER_HARW_TOKEN_MAX + 1u) ||
        !token_valid(tokens[6], REAPER_HARW_TOKEN_MAX + 1u) ||
        !parse_u32(tokens[7], &record->context_epoch) ||
        !parse_size(tokens[8], &record->payload_length) ||
        !parse_hex32(tokens[9], &record->checksum)) return 0;

    copy_token(record->kind, sizeof record->kind, tokens[1]);
    copy_token(record->channel, sizeof record->channel, tokens[3]);
    copy_token(record->id, sizeof record->id, tokens[4]);
    copy_token(record->parent, sizeof record->parent, tokens[5]);
    copy_token(record->schema, sizeof record->schema, tokens[6]);
    return 1;
}

ReaperHarwReadStatus reaper_harw_reader_next(
    ReaperHarwReader *reader, ReaperHarwRecord *record, void *payload,
    size_t payload_capacity, ReaperHarwError *error)
{
    char line[REAPER_HARW_HEADER_MAX];
    char prefix[REAPER_HARW_HEADER_MAX];
    size_t line_length = 0u;
    size_t prefix_length = 0u;
    ReaperHarwReadStatus line_status = REAPER_HARW_READ_INVALID;
    uint32_t crc = UINT32_MAX;
    size_t remaining;
    int store_payload;
    int capacity_short;
    int over_limit;
    static const unsigned char line_feed = '\n';

    if (reader == NULL || record == NULL || !reader->initialized ||
        reader->failed || reader->stream == NULL) {
        set_error(error, REAPER_HARW_READ_INVALID, 0u,
                  "reader is not in a readable state");
        return REAPER_HARW_READ_INVALID;
    }
    if (!read_header_line(reader, line, sizeof line, &line_length,
                          &line_status, error)) {
        if (line_status == REAPER_HARW_READ_TRUNCATED ||
            line_status == REAPER_HARW_READ_ERROR ||
            line_status == REAPER_HARW_READ_INVALID) reader->failed = 1;
        return line_status;
    }
    if (!parse_header(line, line_length, record, prefix, sizeof prefix,
                      &prefix_length)) {
        reader->failed = 1;
        set_error(error, REAPER_HARW_READ_INVALID, reader->byte_offset,
                  "malformed HARW record header");
        return REAPER_HARW_READ_INVALID;
    }
    if (record->sequence <= reader->last_sequence ||
        record->context_epoch < reader->last_epoch ||
        record->payload_length == 0u) {
        reader->failed = 1;
        set_error(error, REAPER_HARW_READ_INVALID, reader->byte_offset,
                  "sequence, epoch or payload length violates the stream contract");
        return REAPER_HARW_READ_INVALID;
    }
    if (record->payload_length > reader->max_record_bytes) {
        reader->failed = 1;
        set_error(error, REAPER_HARW_READ_LIMIT, reader->byte_offset,
                  "HARW payload exceeds the configured record limit");
        return REAPER_HARW_READ_LIMIT;
    }

    crc = crc32c_update(crc, (const unsigned char *)prefix, prefix_length);
    crc = crc32c_update(crc, &line_feed, 1u);
    remaining = record->payload_length;
    capacity_short = payload == NULL || payload_capacity < remaining;
    over_limit = remaining > reader->max_record_bytes;
    store_payload = !capacity_short && !over_limit;
    unsigned char chunk[4096];
    size_t copied = 0u;

    while (remaining > 0u) {
        const size_t wanted = remaining < sizeof chunk
            ? remaining : sizeof chunk;
        const size_t got = fread(chunk, 1u, wanted, reader->stream);
        if (got == 0u) {
            reader->failed = 1;
            set_error(error, ferror(reader->stream) ? REAPER_HARW_READ_ERROR
                                                    : REAPER_HARW_READ_TRUNCATED,
                      reader->byte_offset, "truncated HARW payload");
            return ferror(reader->stream) ? REAPER_HARW_READ_ERROR
                                          : REAPER_HARW_READ_TRUNCATED;
        }
        reader->byte_offset += (uint64_t)got;
        crc = crc32c_update(crc, chunk, got);
        if (payload_utf8_valid &&
            !utf8_feed(&utf8_state, chunk, got)) {
            payload_utf8_valid = 0;
        }
        if (store_payload) {
            memcpy((unsigned char *)payload + copied, chunk, got);
            copied += got;
        }
        remaining -= got;
    }
    crc ^= UINT32_MAX;

    const int trailer = fgetc(reader->stream);
    if (trailer == EOF) {
        reader->failed = 1;
        set_error(error, REAPER_HARW_READ_TRUNCATED, reader->byte_offset,
                  "missing HARW payload terminator");
        return ferror(reader->stream) ? REAPER_HARW_READ_ERROR
                                      : REAPER_HARW_READ_TRUNCATED;
    }
    ++reader->byte_offset;
    if (trailer != '\n') {
        reader->failed = 1;
        set_error(error, REAPER_HARW_READ_INVALID, reader->byte_offset,
                  "HARW payload terminator must be LF");
        return REAPER_HARW_READ_INVALID;
    }

    reader->last_sequence = record->sequence;
    reader->last_epoch = record->context_epoch;
    if (crc != record->checksum) {
        set_error(error, REAPER_HARW_READ_CHECKSUM, reader->byte_offset,
                  "HARW CRC32C mismatch");
        return REAPER_HARW_READ_CHECKSUM;
    }
    if (over_limit) {
        set_error(error, REAPER_HARW_READ_LIMIT, reader->byte_offset,
                  "HARW payload exceeds the configured record limit");
        return REAPER_HARW_READ_LIMIT;
    }
    if (capacity_short) {
        set_error(error, REAPER_HARW_READ_BUFFER_TOO_SMALL,
                  reader->byte_offset,
                  "payload buffer is smaller than the record");
        return REAPER_HARW_READ_BUFFER_TOO_SMALL;
    }
    if (!payload_utf8_valid || !utf8_finished(&utf8_state)) {
        reader->failed = 1;
        set_error(error, REAPER_HARW_READ_INVALID, reader->byte_offset,
                  "HARW text payload is not valid UTF-8");
        return REAPER_HARW_READ_INVALID;
    }
    return REAPER_HARW_READ_RECORD;
}
