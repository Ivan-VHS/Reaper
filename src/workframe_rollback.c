#define _POSIX_C_SOURCE 200809L

#include "reaper/workframe_rollback.h"
#include "reaper/crc32c.h"

#include <limits.h>
#include <stdlib.h>
#include <stdio.h>
#if !defined(_WIN32)
#include <sys/types.h>
#endif
#include <string.h>

#if defined(_WIN32)
#include <io.h>
#else
#include <unistd.h>
#endif

static const uint8_t wflog_magic[8] = {
    'W', 'F', 'R', 'L', 0, 1, 0, 0
};
static const uint8_t trailer_magic[8] = {
    'W', 'F', 'R', 'L', 'C', 'M', '1', 0
};
static const uint8_t chain_domain[] = "REAPER/WFRL/1/CHAIN";

typedef struct WfLogCandidate {
    size_t entry_index;
    uint16_t topo_depth;
    uint32_t seq;
} WfLogCandidate;

static void set_error(ReaperWfLogError *error, ReaperWfLogStatus code,
                      uint64_t offset, const char *message)
{
    if (error == NULL) return;
    error->code = (int)code;
    error->byte_offset = offset;
    (void)snprintf(error->message, sizeof error->message, "%s", message);
}

static void put_u16_le(uint8_t *output, uint16_t value)
{
    output[0] = (uint8_t)value;
    output[1] = (uint8_t)(value >> 8u);
}

static void put_u32_le(uint8_t *output, uint32_t value)
{
    unsigned index;
    for (index = 0u; index < 4u; ++index)
        output[index] = (uint8_t)(value >> (index * 8u));
}

static void put_u64_le(uint8_t *output, uint64_t value)
{
    unsigned index;
    for (index = 0u; index < 8u; ++index)
        output[index] = (uint8_t)(value >> (index * 8u));
}

static uint16_t get_u16_le(const uint8_t *input)
{
    return (uint16_t)((uint16_t)input[0] | ((uint16_t)input[1] << 8u));
}

static uint32_t get_u32_le(const uint8_t *input)
{
    uint32_t value = 0u;
    unsigned index;
    for (index = 0u; index < 4u; ++index)
        value |= (uint32_t)input[index] << (index * 8u);
    return value;
}

static uint64_t get_u64_le(const uint8_t *input)
{
    uint64_t value = 0u;
    unsigned index;
    for (index = 0u; index < 8u; ++index)
        value |= (uint64_t)input[index] << (index * 8u);
    return value;
}

void reaper_wflog_encode_target_seq(uint32_t target_seq, uint8_t output[4])
{
    if (output != NULL) put_u32_le(output, target_seq);
}

uint32_t reaper_wflog_decode_target_seq(const uint8_t input[4])
{
    return input == NULL ? 0u : get_u32_le(input);
}

static int sync_stream(FILE *stream)
{
    int descriptor;
    if (stream == NULL || fflush(stream) != 0) return 0;
#if defined(_WIN32)
    descriptor = _fileno(stream);
    return descriptor >= 0 && _commit(descriptor) == 0;
#else
    descriptor = fileno(stream);
    return descriptor >= 0 && fsync(descriptor) == 0;
#endif
}

static int truncate_stream(FILE *stream, uint64_t length)
{
    int descriptor;
    if (stream == NULL || length > (uint64_t)INT64_MAX || fflush(stream) != 0)
        return 0;
#if defined(_WIN32)
    descriptor = _fileno(stream);
    if (descriptor < 0 || _chsize_s(descriptor, (long long)length) != 0 ||
        _commit(descriptor) != 0) return 0;
    return _fseeki64(stream, (__int64)length, SEEK_SET) == 0;
#else
    descriptor = fileno(stream);
    if (descriptor < 0 || ftruncate(descriptor, (off_t)length) != 0 ||
        fsync(descriptor) != 0) return 0;
    return fseeko(stream, (off_t)length, SEEK_SET) == 0;
#endif
}

static int write_all(FILE *stream, const void *data, size_t length)
{
    return length == 0u || fwrite(data, 1u, length, stream) == length;
}

static size_t read_some(FILE *stream, void *data, size_t length)
{
    return fread(data, 1u, length, stream);
}

static int valid_kind(uint16_t kind)
{
    return kind >= (uint16_t)REAPER_WF_LOG_STEP_ENTER &&
           kind <= (uint16_t)REAPER_WF_LOG_ISOLATION_BOUNDARY;
}

static void encode_header(const ReaperWfLogHeader *header, uint8_t bytes[64])
{
    memcpy(bytes, wflog_magic, sizeof wflog_magic);
    put_u64_le(bytes + 8u, header->epoch);
    put_u64_le(bytes + 16u, header->run_id);
    put_u32_le(bytes + 24u, header->flags);
    memcpy(bytes + 28u, header->tensor_digest, REAPER_WFLOG_DIGEST_SIZE);
    put_u32_le(bytes + 60u, reaper_crc32c(bytes, 60u));
}

static int decode_header(const uint8_t bytes[64], ReaperWfLogHeader *header)
{
    if (memcmp(bytes, wflog_magic, sizeof wflog_magic) != 0 ||
        reaper_crc32c(bytes, 60u) != get_u32_le(bytes + 60u)) return 0;
    header->epoch = get_u64_le(bytes + 8u);
    header->run_id = get_u64_le(bytes + 16u);
    header->flags = get_u32_le(bytes + 24u);
    memcpy(header->tensor_digest, bytes + 28u, REAPER_WFLOG_DIGEST_SIZE);
    return header->run_id != 0u;
}

static void encode_record(const ReaperWfLogRecord *record, uint8_t bytes[32],
                          uint32_t checksum)
{
    put_u32_le(bytes, record->seq);
    put_u16_le(bytes + 4u, record->kind);
    put_u16_le(bytes + 6u, record->topo_depth);
    put_u64_le(bytes + 8u, record->step_hash);
    put_u64_le(bytes + 16u, record->undo_ref_id);
    put_u32_le(bytes + 24u, record->payload_len);
    put_u32_le(bytes + 28u, checksum);
}

static void decode_record(const uint8_t bytes[32], ReaperWfLogRecord *record)
{
    record->seq = get_u32_le(bytes);
    record->kind = get_u16_le(bytes + 4u);
    record->topo_depth = get_u16_le(bytes + 6u);
    record->step_hash = get_u64_le(bytes + 8u);
    record->undo_ref_id = get_u64_le(bytes + 16u);
    record->payload_len = get_u32_le(bytes + 24u);
    record->record_crc32c = get_u32_le(bytes + 28u);
}

static int chain_start(ReaperSha256Context *chain, const uint8_t header[64])
{
    reaper_sha256_init(chain);
    return reaper_sha256_update(chain, chain_domain, sizeof chain_domain) &&
           reaper_sha256_update(chain, header, REAPER_WFLOG_HEADER_SIZE);
}

static int durable_write(FILE *stream, const void *data, size_t length)
{
    return write_all(stream, data, length) && sync_stream(stream);
}

int reaper_wflog_writer_open(ReaperWfLogWriter *writer, FILE *stream,
                             const ReaperWfLogHeader *header,
                             ReaperWfLogError *error)
{
    uint8_t encoded[REAPER_WFLOG_HEADER_SIZE];
    long position;
    if (writer == NULL || stream == NULL || header == NULL || header->run_id == 0u) {
        set_error(error, REAPER_WF_LOG_INVALID_ARGUMENT, 0u,
                  "writer, stream and non-zero run_id are required");
        return 0;
    }
    position = ftell(stream);
    if (position != 0L || fseek(stream, 0L, SEEK_END) != 0 || ftell(stream) != 0L ||
        fseek(stream, 0L, SEEK_SET) != 0) {
        set_error(error, REAPER_WF_LOG_INVALID_ARGUMENT, 0u,
                  "new WFRL stream must be empty and seekable");
        return 0;
    }
    memset(writer, 0, sizeof *writer);
    writer->stream = stream;
    writer->header = *header;
    encode_header(header, encoded);
    if (!durable_write(stream, encoded, sizeof encoded) ||
        !chain_start(&writer->chain, encoded)) {
        writer->failed = 1;
        set_error(error, REAPER_WF_LOG_IO_ERROR, 0u,
                  "cannot write durable WFRL header");
        return 0;
    }
    writer->byte_offset = REAPER_WFLOG_HEADER_SIZE;
    writer->initialized = 1;
    return 1;
}

int reaper_wflog_writer_append(ReaperWfLogWriter *writer,
                               const ReaperWfLogRecord *record,
                               const void *payload,
                               ReaperWfLogError *error)
{
    uint8_t *block;
    uint8_t record_header[REAPER_WFLOG_RECORD_HEADER_SIZE];
    size_t raw_length;
    size_t padded_length;
    uint32_t checksum;
    if (writer == NULL || record == NULL || !writer->initialized ||
        writer->failed || writer->stream == NULL) {
        set_error(error, REAPER_WF_LOG_INVALID_ARGUMENT, 0u,
                  "writer is not in an appendable state");
        return 0;
    }
    if (!valid_kind(record->kind) || record->seq == 0u ||
        (writer->last_seq == UINT32_MAX) || record->seq != writer->last_seq + 1u) {
        set_error(error, REAPER_WF_LOG_SEQUENCE, writer->byte_offset,
                  "record sequence must increase by exactly one");
        return 0;
    }
    if (record->payload_len > REAPER_WFLOG_MAX_PAYLOAD ||
        (record->payload_len > 0u && payload == NULL) ||
        ((record->kind == (uint16_t)REAPER_WF_LOG_COMPENSATE_OK ||
          record->kind == (uint16_t)REAPER_WF_LOG_COMPENSATE_FAIL) &&
         record->payload_len != 4u) ||
        (record->kind == (uint16_t)REAPER_WF_LOG_ISOLATION_BOUNDARY &&
         record->payload_len != 0u)) {
        set_error(error, REAPER_WF_LOG_INVALID_ARGUMENT, writer->byte_offset,
                  "record payload or kind-specific payload is invalid");
        return 0;
    }
    raw_length = REAPER_WFLOG_RECORD_HEADER_SIZE + (size_t)record->payload_len;
    if (raw_length > SIZE_MAX - (REAPER_WFLOG_ALIGNMENT - 1u)) {
        set_error(error, REAPER_WF_LOG_LIMIT, writer->byte_offset,
                  "record alignment overflows address space");
        return 0;
    }
    padded_length = (raw_length + (REAPER_WFLOG_ALIGNMENT - 1u)) &
                    ~(size_t)(REAPER_WFLOG_ALIGNMENT - 1u);
    block = (uint8_t *)calloc(padded_length, 1u);
    if (block == NULL) {
        set_error(error, REAPER_WF_LOG_LIMIT, writer->byte_offset,
                  "cannot allocate bounded WFRL record buffer");
        return 0;
    }
    encode_record(record, record_header, 0u);
    memcpy(block, record_header, sizeof record_header);
    if (record->payload_len > 0u)
        memcpy(block + REAPER_WFLOG_RECORD_HEADER_SIZE, payload,
               (size_t)record->payload_len);
    checksum = reaper_crc32c(block, raw_length);
    put_u32_le(block + 28u, checksum);

    if (!write_all(writer->stream, block, padded_length) ||
        !sync_stream(writer->stream) ||
        !reaper_sha256_update(&writer->chain, block, padded_length)) {
        writer->failed = 1;
        free(block);
        set_error(error, REAPER_WF_LOG_IO_ERROR, writer->byte_offset,
                  "record append or durable sync failed; inspect the final tail");
        return 0;
    }
    writer->byte_offset += (uint64_t)padded_length;
    writer->last_seq = record->seq;
    free(block);
    return 1;
}

int reaper_wflog_writer_seal(ReaperWfLogWriter *writer,
                             ReaperWfLogTrailerKind trailer_kind,
                             ReaperWfLogError *error)
{
    uint8_t trailer[REAPER_WFLOG_TRAILER_SIZE] = {0};
    uint8_t chain_digest[REAPER_WFLOG_DIGEST_SIZE];
    if (writer == NULL || !writer->initialized || writer->failed ||
        writer->stream == NULL ||
        (trailer_kind != REAPER_WF_LOG_TRAILER_COMMIT &&
         trailer_kind != REAPER_WF_LOG_TRAILER_ABORT)) {
        set_error(error, REAPER_WF_LOG_INVALID_ARGUMENT,
                  writer == NULL ? 0u : writer->byte_offset,
                  "writer or trailer kind is invalid");
        return 0;
    }
    memcpy(trailer, trailer_magic, sizeof trailer_magic);
    put_u32_le(trailer + 8u, (uint32_t)trailer_kind);
    put_u32_le(trailer + 12u, writer->last_seq);
    reaper_sha256_final(&writer->chain, chain_digest);
    memcpy(trailer + 16u, chain_digest, sizeof chain_digest);
    put_u32_le(trailer + 48u, reaper_crc32c(trailer, 48u));
    if (!durable_write(writer->stream, trailer, sizeof trailer)) {
        writer->failed = 1;
        set_error(error, REAPER_WF_LOG_IO_ERROR, writer->byte_offset,
                  "cannot durably write WFRL trailer");
        return 0;
    }
    writer->byte_offset += REAPER_WFLOG_TRAILER_SIZE;
    writer->initialized = 0;
    return 1;
}

int reaper_wflog_reader_open(ReaperWfLogReader *reader, FILE *stream,
                             const uint8_t expected_tensor_digest[32],
                             ReaperWfLogError *error)
{
    uint8_t encoded[REAPER_WFLOG_HEADER_SIZE];
    if (reader == NULL || stream == NULL || expected_tensor_digest == NULL ||
        fseek(stream, 0L, SEEK_SET) != 0) {
        set_error(error, REAPER_WF_LOG_INVALID_ARGUMENT, 0u,
                  "reader, seekable stream and expected tensor digest are required");
        return 0;
    }
    memset(reader, 0, sizeof *reader);
    reader->stream = stream;
    if (read_some(stream, encoded, sizeof encoded) != sizeof encoded) {
        set_error(error, REAPER_WF_LOG_CORRUPT, 0u,
                  "WFRL header is truncated");
        return 0;
    }
        return 0;
    }
    if (!decode_header(encoded, &reader->header)) {
        set_error(error, REAPER_WF_LOG_CORRUPT, 0u,
                  "WFRL magic or header CRC32C is invalid");
        return 0;
    }
    if (memcmp(reader->header.tensor_digest, expected_tensor_digest,
               REAPER_WFLOG_DIGEST_SIZE) != 0) {
        set_error(error, REAPER_WF_LOG_DIGEST_MISMATCH, 28u,
                  "E_DIGEST_MISMATCH: journal belongs to a different tensor plan");
        return 0;
    }
    if (!chain_start(&reader->chain, encoded)) {
        set_error(error, REAPER_WF_LOG_IO_ERROR, 0u,
                  "cannot initialize WFRL chain digest");
        return 0;
    }
    reader->byte_offset = REAPER_WFLOG_HEADER_SIZE;
    reader->last_good_offset = REAPER_WFLOG_HEADER_SIZE;
    reader->initialized = 1;
    return 1;
}

int reaper_wflog_reader_next(ReaperWfLogReader *reader,
                             ReaperWfLogEntry *entry,
                             ReaperWfLogError *error)
{
    uint8_t first[8];
    size_t got;
    if (reader == NULL || entry == NULL || !reader->initialized || reader->failed) {
        set_error(error, REAPER_WF_LOG_INVALID_ARGUMENT,
                  reader == NULL ? 0u : reader->byte_offset,
                  "reader is not in a readable state");
        return REAPER_WF_LOG_INVALID_ARGUMENT;
    }
    memset(entry, 0, sizeof *entry);
    if (reader->sealed) return 0;

    got = read_some(reader->stream, first, sizeof first);
    reader->byte_offset += (uint64_t)got;
    if (got == 0u) {
        if (ferror(reader->stream)) {
            reader->failed = 1;
            set_error(error, REAPER_WF_LOG_IO_ERROR, reader->byte_offset,
                      "I/O error while reading WFRL stream");
            return REAPER_WF_LOG_IO_ERROR;
        }
        return 0;
    }
    if (got != sizeof first) {
        if (ferror(reader->stream)) {
            reader->failed = 1;
            set_error(error, REAPER_WF_LOG_IO_ERROR, reader->byte_offset,
                      "I/O error while reading WFRL tail");
            return REAPER_WF_LOG_IO_ERROR;
        }
        reader->truncated_tail_dropped = 1;
        return 0;
    }

    if (memcmp(first, trailer_magic, sizeof first) == 0) {
        uint8_t trailer[REAPER_WFLOG_TRAILER_SIZE] = {0};
        uint8_t expected_chain[REAPER_WFLOG_DIGEST_SIZE];
        uint8_t actual_chain[REAPER_WFLOG_DIGEST_SIZE];
        memcpy(trailer, first, sizeof first);
        got = read_some(reader->stream, trailer + sizeof first,
                        sizeof trailer - sizeof first);
        reader->byte_offset += (uint64_t)got;
        if (got != sizeof trailer - sizeof first) {
            if (ferror(reader->stream)) {
                reader->failed = 1;
                set_error(error, REAPER_WF_LOG_IO_ERROR, reader->byte_offset,
                          "I/O error while reading WFRL trailer");
                return REAPER_WF_LOG_IO_ERROR;
            }
            reader->truncated_tail_dropped = 1;
            return 0;
        }
        if (reaper_crc32c(trailer, 48u) != get_u32_le(trailer + 48u) ||
            get_u32_le(trailer + 12u) != reader->last_seq ||
            (get_u32_le(trailer + 8u) != (uint32_t)REAPER_WF_LOG_TRAILER_COMMIT &&
             get_u32_le(trailer + 8u) != (uint32_t)REAPER_WF_LOG_TRAILER_ABORT)) {
            reader->failed = 1;
            set_error(error, REAPER_WF_LOG_CORRUPT, reader->byte_offset - 64u,
                      "WFRL trailer CRC, sequence or state is invalid");
            return REAPER_WF_LOG_CORRUPT;
        }
        for (size_t index = 52u; index < sizeof trailer; ++index) {
            if (trailer[index] != 0u) {
                reader->failed = 1;
                set_error(error, REAPER_WF_LOG_CORRUPT, reader->byte_offset - 64u,
                          "WFRL trailer reserved bytes must be zero");
                return REAPER_WF_LOG_CORRUPT;
            }
        }
        memcpy(expected_chain, trailer + 16u, sizeof expected_chain);
        reaper_sha256_final(&reader->chain, actual_chain);
        if (memcmp(expected_chain, actual_chain, sizeof actual_chain) != 0) {
            reader->failed = 1;
            set_error(error, REAPER_WF_LOG_CORRUPT, reader->byte_offset - 48u,
                      "WFRL SHA-256 record chain digest mismatch");
            return REAPER_WF_LOG_CORRUPT;
        }
        if (fgetc(reader->stream) != EOF || ferror(reader->stream)) {
            reader->failed = 1;
            set_error(error, REAPER_WF_LOG_CORRUPT, reader->byte_offset,
                      "bytes appear after the WFRL trailer");
            return REAPER_WF_LOG_CORRUPT;
        }
        reader->sealed = 1;
        reader->trailer_kind = (int)get_u32_le(trailer + 8u);
        reader->last_good_offset = reader->byte_offset;
        return 0;
    }

    {
        uint8_t *block;
        size_t raw_length;
        size_t padded_length;
        uint8_t record_header[REAPER_WFLOG_RECORD_HEADER_SIZE];
        uint32_t stored_crc;
        uint32_t actual_crc;
        uint32_t payload_length;
        got = read_some(reader->stream, record_header + sizeof first,
                        sizeof record_header - sizeof first);
        reader->byte_offset += (uint64_t)got;
        if (got != sizeof record_header - sizeof first) {
            if (ferror(reader->stream)) {
                reader->failed = 1;
                set_error(error, REAPER_WF_LOG_IO_ERROR, reader->byte_offset,
                          "I/O error while reading WFRL record header");
                return REAPER_WF_LOG_IO_ERROR;
            }
            reader->truncated_tail_dropped = 1;
            return 0;
        }
        memcpy(record_header, first, sizeof first);
        decode_record(record_header, &entry->record);
        payload_length = entry->record.payload_len;
        if (!valid_kind(entry->record.kind) || entry->record.seq == 0u ||
            reader->last_seq == UINT32_MAX ||
            entry->record.seq != reader->last_seq + 1u ||
            payload_length > REAPER_WFLOG_MAX_PAYLOAD ||
            ((entry->record.kind == (uint16_t)REAPER_WF_LOG_COMPENSATE_OK ||
              entry->record.kind == (uint16_t)REAPER_WF_LOG_COMPENSATE_FAIL) &&
             payload_length != 4u) ||
            (entry->record.kind == (uint16_t)REAPER_WF_LOG_ISOLATION_BOUNDARY &&
             payload_length != 0u)) {
            reader->failed = 1;
            set_error(error, REAPER_WF_LOG_CORRUPT, reader->byte_offset - 32u,
                      "WFRL record header or sequence is invalid");
            return REAPER_WF_LOG_CORRUPT;
        }
        raw_length = REAPER_WFLOG_RECORD_HEADER_SIZE + (size_t)payload_length;
        padded_length = (raw_length + (REAPER_WFLOG_ALIGNMENT - 1u)) &
                        ~(size_t)(REAPER_WFLOG_ALIGNMENT - 1u);
        block = (uint8_t *)calloc(padded_length, 1u);
        if (block == NULL) {
            reader->failed = 1;
            set_error(error, REAPER_WF_LOG_LIMIT, reader->byte_offset - 32u,
                      "cannot allocate bounded WFRL record buffer");
            return REAPER_WF_LOG_LIMIT;
        }
        memcpy(block, record_header, sizeof record_header);
        got = read_some(reader->stream, block + sizeof record_header,
                        padded_length - sizeof record_header);
        reader->byte_offset += (uint64_t)got;
        if (got != padded_length - sizeof record_header) {
            free(block);
            if (ferror(reader->stream)) {
                reader->failed = 1;
                set_error(error, REAPER_WF_LOG_IO_ERROR, reader->byte_offset,
                          "I/O error while reading WFRL record payload");
                return REAPER_WF_LOG_IO_ERROR;
            }
            reader->truncated_tail_dropped = 1;
            return 0;
        }
        stored_crc = get_u32_le(block + 28u);
        memset(block + 28u, 0, 4u);
        actual_crc = reaper_crc32c(block, raw_length);
        put_u32_le(block + 28u, stored_crc);
        if (actual_crc != stored_crc) {
            free(block);
            reader->failed = 1;
            set_error(error, REAPER_WF_LOG_CORRUPT, reader->byte_offset -
                      (uint64_t)padded_length,
                      "WFRL record CRC32C mismatch");
            return REAPER_WF_LOG_CORRUPT;
        }
        for (size_t index = raw_length; index < padded_length; ++index) {
            if (block[index] != 0u) {
                free(block);
                reader->failed = 1;
                set_error(error, REAPER_WF_LOG_CORRUPT,
                          reader->byte_offset - (uint64_t)padded_length,
                          "WFRL alignment padding must be zero");
                return REAPER_WF_LOG_CORRUPT;
            }
        }
        if (!reaper_sha256_update(&reader->chain, block, padded_length)) {
            free(block);
            reader->failed = 1;
            set_error(error, REAPER_WF_LOG_IO_ERROR, reader->byte_offset,
                      "cannot update WFRL SHA-256 chain");
            return REAPER_WF_LOG_IO_ERROR;
        }
        if (payload_length > 0u) {
            entry->payload = (uint8_t *)malloc((size_t)payload_length);
            if (entry->payload == NULL) {
                free(block);
                reader->failed = 1;
                set_error(error, REAPER_WF_LOG_LIMIT, reader->byte_offset,
                          "cannot allocate WFRL payload");
                return REAPER_WF_LOG_LIMIT;
            }
            memcpy(entry->payload, block + REAPER_WFLOG_RECORD_HEADER_SIZE,
                   (size_t)payload_length);
        }
        free(block);
        reader->last_seq = entry->record.seq;
        reader->last_good_offset = reader->byte_offset;
    }
    return 1;
}

void reaper_wflog_entry_release(ReaperWfLogEntry *entry)
{
    if (entry == NULL) return;
    free(entry->payload);
    entry->payload = NULL;
    memset(&entry->record, 0, sizeof entry->record);
}

static int candidate_compare(const void *left, const void *right)
{
    const WfLogCandidate *a = (const WfLogCandidate *)left;
    const WfLogCandidate *b = (const WfLogCandidate *)right;
    if (a->topo_depth > b->topo_depth) return -1;
    if (a->topo_depth < b->topo_depth) return 1;
    if (a->seq > b->seq) return -1;
    if (a->seq < b->seq) return 1;
    return 0;
}

static int entry_target_seq(const ReaperWfLogEntry *entry, uint32_t *target)
{
    if (entry == NULL || target == NULL || entry->payload == NULL ||
        entry->record.payload_len != 4u) return 0;
    *target = reaper_wflog_decode_target_seq(entry->payload);
    return *target != 0u;
}

static int has_compensation_failure(const ReaperWfLogEntry *entries,
                                    size_t count, size_t *failure_index)
{
    size_t index;
    for (index = 0u; index < count; ++index) {
        if (entries[index].record.kind == (uint16_t)REAPER_WF_LOG_COMPENSATE_FAIL) {
            if (failure_index != NULL) *failure_index = index;
            return 1;
        }
    }
    return 0;
}

typedef struct WfLogStepRef {
    uint64_t step_hash;
    size_t entry_index;
} WfLogStepRef;

static int step_ref_compare(const void *left, const void *right)
{
    const WfLogStepRef *a = (const WfLogStepRef *)left;
    const WfLogStepRef *b = (const WfLogStepRef *)right;
    if (a->step_hash < b->step_hash) return -1;
    if (a->step_hash > b->step_hash) return 1;
    return a->entry_index < b->entry_index ? -1 :
           (a->entry_index > b->entry_index ? 1 : 0);
}

static int validate_journal_semantics(const ReaperWfLogEntry *entries,
                                      size_t count,
                                      ReaperWfLogError *error)
{
    WfLogStepRef *step_refs;
    uint8_t *compensation_seen;
    size_t step_ref_count = 0u;
    size_t index;
    int valid = 0;

    step_refs = (WfLogStepRef *)calloc(count == 0u ? 1u : count,
                                       sizeof *step_refs);
    compensation_seen = (uint8_t *)calloc(count + 1u, sizeof *compensation_seen);
    if (step_refs == NULL || compensation_seen == NULL) {
        set_error(error, REAPER_WF_LOG_LIMIT, 0u,
                  "cannot allocate bounded WFRL semantic index");
        goto cleanup;
    }

    for (index = 0u; index < count; ++index) {
        const ReaperWfLogRecord *record = &entries[index].record;
        if (record->kind == (uint16_t)REAPER_WF_LOG_STEP_ENTER ||
            record->kind == (uint16_t)REAPER_WF_LOG_STEP_COMMIT ||
            record->kind == (uint16_t)REAPER_WF_LOG_STEP_FAIL) {
            step_refs[step_ref_count].step_hash = record->step_hash;
            step_refs[step_ref_count].entry_index = index;
            ++step_ref_count;
        } else if (record->kind == (uint16_t)REAPER_WF_LOG_COMPENSATE_OK ||
                   record->kind == (uint16_t)REAPER_WF_LOG_COMPENSATE_FAIL) {
            uint32_t target_seq = 0u;
            const ReaperWfLogRecord *target;
            if (!entry_target_seq(&entries[index], &target_seq) ||
                target_seq > count || target_seq >= record->seq ||
                compensation_seen[target_seq] != 0u) {
                set_error(error, REAPER_WF_LOG_CORRUPT, 0u,
                          "compensation target is missing, duplicated or out of order");
                goto cleanup;
            }
            target = &entries[(size_t)target_seq - 1u].record;
            if (target->kind != (uint16_t)REAPER_WF_LOG_STEP_COMMIT ||
                target->step_hash != record->step_hash ||
                target->undo_ref_id != record->undo_ref_id ||
                target->topo_depth != record->topo_depth) {
                set_error(error, REAPER_WF_LOG_CORRUPT, 0u,
                          "compensation record does not match its committed step");
                goto cleanup;
            }
            compensation_seen[target_seq] = 1u;
        }
    }

    qsort(step_refs, step_ref_count, sizeof *step_refs, step_ref_compare);
    index = 0u;
    while (index < step_ref_count) {
        size_t end = index + 1u;
        const ReaperWfLogRecord *entered = NULL;
        const ReaperWfLogRecord *committed = NULL;
        const ReaperWfLogRecord *failed = NULL;
        while (end < step_ref_count &&
               step_refs[end].step_hash == step_refs[index].step_hash) ++end;
        for (size_t item = index; item < end; ++item) {
            const ReaperWfLogRecord *record =
                &entries[step_refs[item].entry_index].record;
            if (record->kind == (uint16_t)REAPER_WF_LOG_STEP_ENTER) {
                if (entered != NULL) goto invalid_step_group;
                entered = record;
            } else if (record->kind == (uint16_t)REAPER_WF_LOG_STEP_COMMIT) {
                if (committed != NULL) goto invalid_step_group;
                committed = record;
            } else if (record->kind == (uint16_t)REAPER_WF_LOG_STEP_FAIL) {
                if (failed != NULL) goto invalid_step_group;
                failed = record;
            }
        }
        if ((committed != NULL || failed != NULL) && entered == NULL)
            goto invalid_step_group;
        if (committed != NULL && failed != NULL)
            goto invalid_step_group;
        if (entered != NULL && committed != NULL &&
            (committed->seq <= entered->seq ||
             committed->undo_ref_id == 0u ||
             committed->undo_ref_id != entered->undo_ref_id ||
             committed->topo_depth != entered->topo_depth))
            goto invalid_step_group;
        if (entered != NULL && failed != NULL &&
            (failed->seq <= entered->seq ||
             failed->undo_ref_id != entered->undo_ref_id ||
             failed->topo_depth != entered->topo_depth))
            goto invalid_step_group;
        index = end;
        continue;

invalid_step_group:
        set_error(error, REAPER_WF_LOG_CORRUPT, 0u,
                  "STEP_ENTER/COMMIT/FAIL records do not form a valid step lifecycle");
        goto cleanup;
    }

    valid = 1;
cleanup:
    free(step_refs);
    free(compensation_seen);
    return valid;
}

static void release_entries(ReaperWfLogEntry *entries, size_t count)
{
    size_t index;
    for (index = 0u; index < count; ++index)
        reaper_wflog_entry_release(&entries[index]);
    free(entries);
}

static void writer_resume(ReaperWfLogWriter *writer, FILE *stream,
                          const ReaperWfLogReader *reader)
{
    memset(writer, 0, sizeof *writer);
    writer->stream = stream;
    writer->header = reader->header;
    writer->chain = reader->chain;
    writer->byte_offset = reader->last_good_offset;
    writer->last_seq = reader->last_seq;
    writer->initialized = 1;
}

static int append_compensation(ReaperWfLogWriter *writer,
                               const ReaperWfLogRecord *source,
                               uint16_t kind, uint32_t target_seq,
                               ReaperWfLogError *error)
{
    ReaperWfLogRecord record;
    uint8_t payload[4];
    memset(&record, 0, sizeof record);
    if (writer->last_seq == UINT32_MAX) {
        set_error(error, REAPER_WF_LOG_LIMIT, writer->byte_offset,
                  "WFRL sequence space is exhausted");
        return 0;
    }
    record.seq = writer->last_seq + 1u;
    record.kind = kind;
    record.topo_depth = source->topo_depth;
    record.step_hash = source->step_hash;
    record.undo_ref_id = source->undo_ref_id;
    record.payload_len = 4u;
    reaper_wflog_encode_target_seq(target_seq, payload);
    return reaper_wflog_writer_append(writer, &record, payload, error);
}

ReaperWfLogStatus reaper_wflog_rollback(
    FILE *stream,
    const uint8_t expected_tensor_digest[REAPER_WFLOG_DIGEST_SIZE],
    uint32_t timeout_ms,
    ReaperWfLogUndoFn undo,
    ReaperWfLogUndoBudgetFn budget_for_undo,
    ReaperWfLogQuarantineFn quarantine,
    void *context,
    ReaperWfLogReport *report,
    ReaperWfLogError *error)
{
    ReaperWfLogReader reader;
    ReaperWfLogWriter writer;
    ReaperWfLogEntry *entries = NULL;
    WfLogCandidate *candidates = NULL;
    size_t count = 0u;
    size_t capacity = 0u;
    size_t candidate_count = 0u;
    size_t total_payload = 0u;
    uint8_t *compensated_seq = NULL;
    size_t failure_index = SIZE_MAX;
    uint32_t failure_seq = UINT32_MAX;
    uint32_t boundary_seq = 0u;
    size_t index;
    ReaperWfLogStatus result = REAPER_WF_LOG_OK;

    if (report != NULL) memset(report, 0, sizeof *report);
    if (stream == NULL || expected_tensor_digest == NULL || timeout_ms == 0u ||
        undo == NULL || report == NULL || error == NULL) {
        set_error(error, REAPER_WF_LOG_INVALID_ARGUMENT, 0u,
                  "stream, expected digest, timeout, undo hook and report are required");
        return REAPER_WF_LOG_INVALID_ARGUMENT;
    }
    if (!reaper_wflog_reader_open(&reader, stream, expected_tensor_digest, error)) {
        if (error != NULL && error->code == REAPER_WF_LOG_DIGEST_MISMATCH)
            return REAPER_WF_LOG_DIGEST_MISMATCH;
        return error != NULL ? (ReaperWfLogStatus)error->code : REAPER_WF_LOG_CORRUPT;
    }

    for (;;) {
        ReaperWfLogEntry entry;
        const int read_status = reaper_wflog_reader_next(&reader, &entry, error);
        if (read_status < 0) {
            result = (ReaperWfLogStatus)read_status;
            goto cleanup;
        }
        if (read_status == 0) break;
        if (count >= REAPER_WFLOG_MAX_RECORDS ||
            (size_t)entry.record.payload_len >
                REAPER_WFLOG_MAX_TOTAL_PAYLOAD - total_payload) {
            reaper_wflog_entry_release(&entry);
            set_error(error, REAPER_WF_LOG_LIMIT, reader.byte_offset,
                      "WFRL replay exceeds its bounded record or payload budget");
            result = REAPER_WF_LOG_LIMIT;
            goto cleanup;
        }
        if (count == capacity) {
            size_t next_capacity = capacity == 0u ? 32u : capacity * 2u;
            ReaperWfLogEntry *next_entries;
            if (next_capacity > REAPER_WFLOG_MAX_RECORDS)
                next_capacity = REAPER_WFLOG_MAX_RECORDS;
            next_entries = (ReaperWfLogEntry *)realloc(
                entries, next_capacity * sizeof *entries);
            if (next_entries == NULL) {
                reaper_wflog_entry_release(&entry);
                set_error(error, REAPER_WF_LOG_LIMIT, reader.byte_offset,
                          "cannot grow bounded WFRL replay index");
                result = REAPER_WF_LOG_LIMIT;
                goto cleanup;
            }
            entries = next_entries;
            capacity = next_capacity;
        }
        total_payload += (size_t)entry.record.payload_len;
        entries[count++] = entry;
    }
    report->records_read = (uint32_t)count;
    report->last_sequence = reader.last_seq;
    if (!validate_journal_semantics(entries, count, error)) {
        result = error != NULL ? (ReaperWfLogStatus)error->code :
                                 REAPER_WF_LOG_CORRUPT;
        goto cleanup;
    }
    report->truncated_tail_dropped = reader.truncated_tail_dropped;
    if (has_compensation_failure(entries, count, &failure_index)) {
        const ReaperWfLogRecord *failed = &entries[failure_index].record;
        report->needs_manual_review = 1;
        report->quarantine_step_hash = failed->step_hash;
        report->escalation_epoch = reader.header.epoch > 0u
            ? reader.header.epoch - 1u : 0u;
        if (quarantine != NULL)
            quarantine(context, failed->step_hash, failed->undo_ref_id);
        set_error(error, REAPER_WF_LOG_QUARANTINED, reader.last_good_offset,
                  "COMPENSATE_FAIL already exists; manual review is required");
        result = REAPER_WF_LOG_QUARANTINED;
        goto cleanup;
    }
    if (reader.sealed) {
        set_error(error, REAPER_WF_LOG_SEALED, reader.last_good_offset,
                  "sealed WFRL journals are immutable and cannot be replayed");
        result = REAPER_WF_LOG_SEALED;
        goto cleanup;
    }

    for (index = 0u; index < count; ++index) {
        const ReaperWfLogRecord *record = &entries[index].record;
        if (record->kind == (uint16_t)REAPER_WF_LOG_STEP_FAIL &&
            record->seq < failure_seq) {
            failure_seq = record->seq;
        }
    }
    for (index = 0u; index < count; ++index) {
        const ReaperWfLogRecord *record = &entries[index].record;
        if (record->kind == (uint16_t)REAPER_WF_LOG_ISOLATION_BOUNDARY &&
            record->seq < failure_seq && record->seq > boundary_seq)
            boundary_seq = record->seq;
    }

    compensated_seq = (uint8_t *)calloc(count + 1u, sizeof *compensated_seq);
    candidates = (WfLogCandidate *)calloc(count == 0u ? 1u : count,
                                           sizeof *candidates);
    if (compensated_seq == NULL || candidates == NULL) {
        set_error(error, REAPER_WF_LOG_LIMIT, reader.last_good_offset,
                  "cannot allocate WFRL rollback order");
        result = REAPER_WF_LOG_LIMIT;
        goto cleanup;
    }
    for (index = 0u; index < count; ++index) {
        uint32_t target_seq = 0u;
        if (entries[index].record.kind == (uint16_t)REAPER_WF_LOG_COMPENSATE_OK &&
            entry_target_seq(&entries[index], &target_seq) && target_seq <= count)
            compensated_seq[target_seq] = 1u;
    }
    for (index = 0u; index < count; ++index) {
        const ReaperWfLogRecord *record = &entries[index].record;
        if (record->kind != (uint16_t)REAPER_WF_LOG_STEP_COMMIT ||
            record->seq <= boundary_seq || record->seq >= failure_seq)
            continue;
        ++report->committed_steps;
        if (compensated_seq[record->seq] != 0u) {
            ++report->skipped_steps;
            ++report->compensated_steps;
            continue;
        }
        candidates[candidate_count].entry_index = index;
        candidates[candidate_count].topo_depth = record->topo_depth;
        candidates[candidate_count].seq = record->seq;
        ++candidate_count;
    }
    qsort(candidates, candidate_count, sizeof *candidates, candidate_compare);

    if (!truncate_stream(stream, reader.last_good_offset)) {
        set_error(error, REAPER_WF_LOG_IO_ERROR, reader.last_good_offset,
                  "cannot discard the torn tail before appending rollback results");
        result = REAPER_WF_LOG_IO_ERROR;
        goto cleanup;
    }
    writer_resume(&writer, stream, &reader);

    for (index = 0u; index < candidate_count; ++index) {
        ReaperWfLogEntry *entry = &entries[candidates[index].entry_index];
        const uint32_t hook_budget = budget_for_undo != NULL
            ? budget_for_undo(context, entry->record.undo_ref_id) : timeout_ms;
        const int undo_status = hook_budget == 0u ? -1 :
            undo(context, reader.header.run_id,
                 entry->record.seq,
                 entry->record.undo_ref_id,
                 entry->payload,
                 entry->record.payload_len,
                 hook_budget);
        const uint16_t compensation_kind = undo_status == 0
            ? (uint16_t)REAPER_WF_LOG_COMPENSATE_OK
            : (uint16_t)REAPER_WF_LOG_COMPENSATE_FAIL;
        if (undo_status != 0) {
            report->needs_manual_review = 1;
            report->quarantine_step_hash = entry->record.step_hash;
            report->escalation_epoch = reader.header.epoch > 0u
                ? reader.header.epoch - 1u : 0u;
        }
        if (!append_compensation(&writer, &entry->record, compensation_kind,
                                 entry->record.seq, error)) {
            if (undo_status != 0 && quarantine != NULL)
                quarantine(context, entry->record.step_hash,
                           entry->record.undo_ref_id);
            result = REAPER_WF_LOG_IO_ERROR;
            goto cleanup;
        }
        if (undo_status != 0) {
            report->needs_manual_review = 1;
            report->quarantine_step_hash = entry->record.step_hash;
            report->escalation_epoch = reader.header.epoch > 0u
                ? reader.header.epoch - 1u : 0u;
            if (quarantine != NULL)
                quarantine(context, entry->record.step_hash,
                           entry->record.undo_ref_id);
            (void)reaper_wflog_writer_seal(&writer, REAPER_WF_LOG_TRAILER_ABORT,
                                          error);
            set_error(error, REAPER_WF_LOG_QUARANTINED, writer.byte_offset,
                      "undo hook failed or exceeded its declared budget; node quarantined");
            result = REAPER_WF_LOG_QUARANTINED;
            goto cleanup;
        }
        ++report->compensated_steps;
    }

    if (!reaper_wflog_writer_seal(&writer, REAPER_WF_LOG_TRAILER_ABORT, error)) {
        result = REAPER_WF_LOG_IO_ERROR;
        goto cleanup;
    }
    report->last_sequence = writer.last_seq;
    result = REAPER_WF_LOG_OK;

cleanup:
    free(compensated_seq);
    free(candidates);
    release_entries(entries, count);
    return result;
}

const char *reaper_wflog_status_name(ReaperWfLogStatus status)
{
    switch (status) {
        case REAPER_WF_LOG_OK: return "ok";
        case REAPER_WF_LOG_INVALID_ARGUMENT: return "invalid-argument";
        case REAPER_WF_LOG_IO_ERROR: return "io-error";
        case REAPER_WF_LOG_CORRUPT: return "corrupt";
        case REAPER_WF_LOG_DIGEST_MISMATCH: return "E_DIGEST_MISMATCH";
        case REAPER_WF_LOG_LIMIT: return "limit";
        case REAPER_WF_LOG_UNDO_FAILED: return "undo-failed";
        case REAPER_WF_LOG_QUARANTINED: return "quarantined";
        case REAPER_WF_LOG_SEALED: return "sealed";
        case REAPER_WF_LOG_SEQUENCE: return "sequence";
        default: return "unknown";
    }
}
