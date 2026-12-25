#include "reaper/harw.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static ReaperHarwRecord make_record(uint64_t sequence, const char *kind,
                                    const char *id, const char *parent,
                                    uint32_t epoch, const char *payload)
{
    ReaperHarwRecord record;
    memset(&record, 0, sizeof record);
    record.sequence = sequence;
    record.has_timestamp = 1;
    record.timestamp_ns = 1700000000000000000ULL + sequence;
    record.context_epoch = epoch;
    (void)snprintf(record.kind, sizeof record.kind, "%s", kind);
    (void)snprintf(record.channel, sizeof record.channel, "%s", "system.cpu");
    (void)snprintf(record.id, sizeof record.id, "%s", id);
    (void)snprintf(record.parent, sizeof record.parent, "%s", parent);
    (void)snprintf(record.schema, sizeof record.schema, "%s", "cpu.sample.v1");
    record.payload_length = strlen(payload);
    return record;
}

static void crc32c_test(void)
{
    static const char vector[] = "123456789";
    assert(reaper_harw_crc32c(vector, sizeof vector - 1u) == 0xe3069283u);
}

static void roundtrip_test(void)
{
    static const char first[] =
        "{\n  name: \"load\",\n  value: f64(0.75)\n}";
    static const char second[] =
        "[{from: \"cpu-1\", to: \"alert-7\", relation: \"caused_by\"}]";
    FILE *stream = tmpfile();
    assert(stream != NULL);

    ReaperHarwWriter writer;
    ReaperHarwError error;
    ReaperHarwRecord a = make_record(1u, "event", "cpu-1", "", 1u, first);
    ReaperHarwRecord b = make_record(2u, "link", "edge-7", "cpu-1", 1u, second);
    assert(reaper_harw_writer_open(&writer, stream, 0u, 0u, 1, &error));
    assert(reaper_harw_writer_append(&writer, &a, first, &error));
    assert(reaper_harw_writer_append(&writer, &b, second, &error));
    assert(reaper_harw_writer_flush(&writer, &error));

    rewind(stream);
    ReaperHarwReader reader;
    assert(reaper_harw_reader_open(&reader, stream, 4096u, &error));

    unsigned char payload[256];
    ReaperHarwRecord read_record;
    assert(reaper_harw_reader_next(&reader, &read_record, payload,
                                   sizeof payload, &error) ==
           REAPER_HARW_READ_RECORD);
    assert(read_record.sequence == 1u);
    assert(strcmp(read_record.kind, "event") == 0);
    assert(strcmp(read_record.channel, "system.cpu") == 0);
    assert(strcmp(read_record.parent, "-") == 0);
    assert(read_record.timestamp_ns == a.timestamp_ns);
    assert(read_record.payload_length == sizeof first - 1u);
    assert(memcmp(payload, first, sizeof first - 1u) == 0);

    assert(reaper_harw_reader_next(&reader, &read_record, payload,
                                   sizeof payload, &error) ==
           REAPER_HARW_READ_RECORD);
    assert(read_record.sequence == 2u);
    assert(strcmp(read_record.kind, "link") == 0);
    assert(strcmp(read_record.parent, "cpu-1") == 0);
    assert(memcmp(payload, second, sizeof second - 1u) == 0);

    assert(reaper_harw_reader_next(&reader, &read_record, payload,
                                   sizeof payload, &error) ==
           REAPER_HARW_READ_EOF);
    fclose(stream);
}

static void checksum_recovery_test(void)
{
    static const char payload_text[] = "{value: 17}";
    FILE *source = tmpfile();
    FILE *damaged = tmpfile();
    assert(source != NULL && damaged != NULL);

    ReaperHarwWriter writer;
    ReaperHarwError error;
    ReaperHarwRecord record = make_record(1u, "event", "e1", "", 0u,
                                          payload_text);
    assert(reaper_harw_writer_open(&writer, source, 0u, 0u, 1, &error));
    assert(reaper_harw_writer_append(&writer, &record, payload_text, &error));
    assert(reaper_harw_writer_flush(&writer, &error));

    assert(fseek(source, 0, SEEK_END) == 0);
    const long file_length = ftell(source);
    assert(file_length > 0);
    assert(fseek(source, 0, SEEK_SET) == 0);
    char *bytes = (char *)malloc((size_t)file_length);
    assert(bytes != NULL);
    assert(fread(bytes, 1u, (size_t)file_length, source) == (size_t)file_length);

    char *header_end = memchr(bytes + (sizeof REAPER_HARW_MAGIC - 1u), '\n',
                              (size_t)file_length -
                              (sizeof REAPER_HARW_MAGIC - 1u));
    assert(header_end != NULL);
    char *body = header_end + 1;
    assert((size_t)(body - bytes) < (size_t)file_length);
    body[2] = '9';
    assert(fwrite(bytes, 1u, (size_t)file_length, damaged) ==
           (size_t)file_length);
    free(bytes);
    rewind(damaged);

    ReaperHarwReader reader;
    assert(reaper_harw_reader_open(&reader, damaged, 4096u, &error));
    unsigned char output[128];
    ReaperHarwRecord parsed;
    assert(reaper_harw_reader_next(&reader, &parsed, output,
                                   sizeof output, &error) ==
           REAPER_HARW_READ_CHECKSUM);
    assert(reaper_harw_reader_next(&reader, &parsed, output,
                                   sizeof output, &error) ==
           REAPER_HARW_READ_EOF);
    fclose(source);
    fclose(damaged);
}

static void truncation_test(void)
{
    static const char broken[] =
        "HARW/1\n@1 event 1 - e1 - - 0 5 00000000\nabc";
    FILE *stream = tmpfile();
    assert(stream != NULL);
    assert(fwrite(broken, 1u, sizeof broken - 1u, stream) ==
           sizeof broken - 1u);
    rewind(stream);

    ReaperHarwReader reader;
    ReaperHarwError error;
    ReaperHarwRecord record;
    unsigned char payload[32];
    assert(reaper_harw_reader_open(&reader, stream, 128u, &error));
    assert(reaper_harw_reader_next(&reader, &record, payload,
                                   sizeof payload, &error) ==
           REAPER_HARW_READ_TRUNCATED);
    fclose(stream);
}

static void small_buffer_test(void)
{
    static const char body[] = "{message: \"buffer boundary\"}";
    FILE *stream = tmpfile();
    assert(stream != NULL);
    ReaperHarwWriter writer;
    ReaperHarwError error;
    ReaperHarwRecord record = make_record(1u, "doc", "doc-1", "", 0u, body);
    assert(reaper_harw_writer_open(&writer, stream, 0u, 0u, 1, &error));
    assert(reaper_harw_writer_append(&writer, &record, body, &error));
    rewind(stream);

    ReaperHarwReader reader;
    ReaperHarwRecord parsed;
    unsigned char tiny[3];
    assert(reaper_harw_reader_open(&reader, stream, 128u, &error));
    assert(reaper_harw_reader_next(&reader, &parsed, tiny,
                                   sizeof tiny, &error) ==
           REAPER_HARW_READ_BUFFER_TOO_SMALL);
    assert(reaper_harw_reader_next(&reader, &parsed, tiny,
                                   sizeof tiny, &error) ==
           REAPER_HARW_READ_EOF);
    fclose(stream);
}

static void sequence_and_utf8_rejection_test(void)
{
    static const char good[] = "null";
    static const unsigned char bad_utf8[] = {0xc0u, 0xafu};
    static const unsigned char raw_nul[] = {'a', 0u, 'b'};
    FILE *stream = tmpfile();
    assert(stream != NULL);
    ReaperHarwWriter writer;
    ReaperHarwError error;
    ReaperHarwRecord first = make_record(3u, "event", "e3", "", 0u, good);
    ReaperHarwRecord duplicate = make_record(3u, "event", "e3b", "", 0u, good);
    ReaperHarwRecord invalid = make_record(4u, "event", "e4", "", 0u, good);
    ReaperHarwRecord invalid_nul = make_record(5u, "event", "e5", "", 0u, good);
    invalid.payload_length = sizeof bad_utf8;
    invalid_nul.payload_length = sizeof raw_nul;

    assert(reaper_harw_writer_open(&writer, stream, 0u, 0u, 1, &error));
    assert(reaper_harw_writer_append(&writer, &first, good, &error));
    assert(!reaper_harw_writer_append(&writer, &duplicate, good, &error));
    assert(!reaper_harw_writer_append(&writer, &invalid, bad_utf8, &error));
    assert(!reaper_harw_writer_append(&writer, &invalid_nul, raw_nul, &error));
    fclose(stream);
}

static void skipped_payload_utf8_test(void)
{
    static const unsigned char bad_utf8[] = {0xc0u, 0xafu};
    static const unsigned char lf = '\n';
    char prefix[128];
    char header[160];
    unsigned char checksum_input[160];
    const int prefix_length = snprintf(prefix, sizeof prefix,
        "@1 doc - - doc-1 - - 0 %zu ", sizeof bad_utf8);
    assert(prefix_length > 0);
    memcpy(checksum_input, prefix, (size_t)prefix_length);
    checksum_input[(size_t)prefix_length] = lf;
    memcpy(checksum_input + (size_t)prefix_length + 1u,
           bad_utf8, sizeof bad_utf8);
    const uint32_t checksum = reaper_harw_crc32c(
        checksum_input, (size_t)prefix_length + 1u + sizeof bad_utf8);
    const int header_length = snprintf(header, sizeof header,
                                       "%s%08x\n", prefix, checksum);
    assert(header_length > 0);

    FILE *stream = tmpfile();
    assert(stream != NULL);
    assert(fwrite(REAPER_HARW_MAGIC, 1u,
                  sizeof REAPER_HARW_MAGIC - 1u, stream) ==
           sizeof REAPER_HARW_MAGIC - 1u);
    assert(fwrite(header, 1u, (size_t)header_length, stream) ==
           (size_t)header_length);
    assert(fwrite(bad_utf8, 1u, sizeof bad_utf8, stream) ==
           sizeof bad_utf8);
    assert(fwrite(&lf, 1u, 1u, stream) == 1u);
    rewind(stream);

    ReaperHarwReader reader;
    ReaperHarwRecord record;
    ReaperHarwError error;
    unsigned char too_small[1];
    assert(reaper_harw_reader_open(&reader, stream, 16u, &error));
    assert(reaper_harw_reader_next(&reader, &record, too_small,
                                   sizeof too_small, &error) ==
           REAPER_HARW_READ_INVALID);
    fclose(stream);
}

static void configured_limit_test(void)
{
    static const char body[] = "{value: 42}";
    FILE *stream = tmpfile();
    assert(stream != NULL);
    ReaperHarwWriter writer;
    ReaperHarwError error;
    ReaperHarwRecord record = make_record(1u, "doc", "doc-1", "", 0u, body);
    assert(reaper_harw_writer_open(&writer, stream, 0u, 0u, 1, &error));
    assert(reaper_harw_writer_append(&writer, &record, body, &error));
    rewind(stream);

    ReaperHarwReader reader;
    ReaperHarwRecord parsed;
    unsigned char payload[64];
    assert(reaper_harw_reader_open(&reader, stream, 4u, &error));
    assert(reaper_harw_reader_next(&reader, &parsed, payload,
                                   sizeof payload, &error) ==
           REAPER_HARW_READ_LIMIT);
    fclose(stream);
}

int main(void)
{
    crc32c_test();
    roundtrip_test();
    checksum_recovery_test();
    truncation_test();
    small_buffer_test();
    sequence_and_utf8_rejection_test();
    configured_limit_test();
    skipped_payload_utf8_test();
    puts("native HARW tests: 8 groups passed");
    return 0;
}
