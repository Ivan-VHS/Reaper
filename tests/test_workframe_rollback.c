#define _POSIX_C_SOURCE 200809L

#include "reaper/workframe_rollback.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(_WIN32)
#include <io.h>
#else
#include <unistd.h>
#endif

typedef struct TestUndoContext {
    uint64_t expected_run_id;
    uint32_t order[16];
    uint32_t budgets[16];
    size_t calls;
    uint32_t fail_on_seq;
    uint32_t preapplied_seq;
    uint32_t mutations[16];
    size_t quarantine_calls;
    uint64_t quarantined_hash;
} TestUndoContext;

static const uint8_t lock_digest[REAPER_WFLOG_DIGEST_SIZE] = {
    0x10u, 0x11u, 0x12u, 0x13u, 0x14u, 0x15u, 0x16u, 0x17u,
    0x18u, 0x19u, 0x1au, 0x1bu, 0x1cu, 0x1du, 0x1eu, 0x1fu,
    0x20u, 0x21u, 0x22u, 0x23u, 0x24u, 0x25u, 0x26u, 0x27u,
    0x28u, 0x29u, 0x2au, 0x2bu, 0x2cu, 0x2du, 0x2eu, 0x2fu
};

static int append_record(ReaperWfLogWriter *writer, uint32_t seq,
                         ReaperWfLogKind kind, uint16_t depth,
                         uint64_t step_hash, uint64_t undo_ref_id,
                         const void *payload, uint32_t payload_len,
                         ReaperWfLogError *error)
{
    ReaperWfLogRecord record;
    memset(&record, 0, sizeof record);
    record.seq = seq;
    record.kind = (uint16_t)kind;
    record.topo_depth = depth;
    record.step_hash = step_hash;
    record.undo_ref_id = undo_ref_id;
    record.payload_len = payload_len;
    return reaper_wflog_writer_append(writer, &record, payload, error);
}

static FILE *make_log(uint64_t run_id, int add_fail, int add_boundary,
                      ReaperWfLogWriter *writer, ReaperWfLogError *error)
{
    ReaperWfLogHeader header;
    FILE *stream = tmpfile();
    assert(stream != NULL);
    memset(&header, 0, sizeof header);
    header.epoch = 9u;
    header.run_id = run_id;
    memcpy(header.tensor_digest, lock_digest, sizeof lock_digest);
    assert(reaper_wflog_writer_open(writer, stream, &header, error));

    assert(append_record(writer, 1u, REAPER_WF_LOG_STEP_ENTER, 1u,
                         UINT64_C(0x1111), 101u, NULL, 0u, error));
    assert(append_record(writer, 2u, REAPER_WF_LOG_STEP_COMMIT, 1u,
                         UINT64_C(0x1111), 101u, "snapshot-A", 10u, error));
    if (add_boundary) {
        assert(append_record(writer, 3u, REAPER_WF_LOG_ISOLATION_BOUNDARY, 1u,
                             UINT64_C(0xaaaa), 0u, NULL, 0u, error));
        assert(append_record(writer, 4u, REAPER_WF_LOG_STEP_ENTER, 2u,
                             UINT64_C(0x2222), 202u, NULL, 0u, error));
        assert(append_record(writer, 5u, REAPER_WF_LOG_STEP_COMMIT, 2u,
                             UINT64_C(0x2222), 202u, "snapshot-B", 10u, error));
        if (add_fail) {
            assert(append_record(writer, 6u, REAPER_WF_LOG_STEP_ENTER, 3u,
                                 UINT64_C(0x3333), 303u, NULL, 0u, error));
            assert(append_record(writer, 7u, REAPER_WF_LOG_STEP_FAIL, 3u,
                                 UINT64_C(0x3333), 303u, NULL, 0u, error));
        }
    } else {
        assert(append_record(writer, 3u, REAPER_WF_LOG_STEP_ENTER, 2u,
                             UINT64_C(0x2222), 202u, NULL, 0u, error));
        assert(append_record(writer, 4u, REAPER_WF_LOG_STEP_COMMIT, 2u,
                             UINT64_C(0x2222), 202u, "snapshot-B", 10u, error));
        if (add_fail) {
            assert(append_record(writer, 5u, REAPER_WF_LOG_STEP_ENTER, 3u,
                                 UINT64_C(0x3333), 303u, NULL, 0u, error));
            assert(append_record(writer, 6u, REAPER_WF_LOG_STEP_FAIL, 3u,
                                 UINT64_C(0x3333), 303u, NULL, 0u, error));
        }
    }
    return stream;
}

static uint32_t budget_for_undo(void *opaque, uint64_t undo_ref_id)
{
    (void)opaque;
    if (undo_ref_id == 202u) return 25u;
    if (undo_ref_id == 101u) return 35u;
    if (undo_ref_id == 303u) return 45u;
    return 0u;
}

static int apply_undo(void *opaque, uint64_t run_id, uint32_t target_seq,
                      uint64_t undo_ref_id, const void *snapshot,
                      uint32_t snapshot_length, uint32_t timeout_ms)
{
    TestUndoContext *context = (TestUndoContext *)opaque;
    const size_t index = context->calls;
    assert(run_id == context->expected_run_id);
    assert(index < sizeof context->order / sizeof context->order[0]);
    assert(undo_ref_id != 0u);
    assert(snapshot != NULL && snapshot_length == 10u);
    context->order[index] = target_seq;
    context->budgets[index] = timeout_ms;
    ++context->calls;
    if (target_seq == context->fail_on_seq) return -1;
    if (target_seq == context->preapplied_seq) return 0;
    assert(target_seq < sizeof context->mutations / sizeof context->mutations[0]);
    ++context->mutations[target_seq];
    return 0;
}

static void quarantine_node(void *opaque, uint64_t step_hash, uint64_t undo_ref_id)
{
    TestUndoContext *context = (TestUndoContext *)opaque;
    assert(undo_ref_id != 0u);
    ++context->quarantine_calls;
    context->quarantined_hash = step_hash;
}

static void append_existing_compensation(ReaperWfLogWriter *writer,
                                          uint32_t seq, uint32_t target_seq,
                                          uint64_t step_hash, uint64_t undo_ref_id,
                                          uint16_t depth,
                                          ReaperWfLogError *error)
{
    uint8_t payload[4];
    reaper_wflog_encode_target_seq(target_seq, payload);
    assert(append_record(writer, seq, REAPER_WF_LOG_COMPENSATE_OK,
                         depth, step_hash, undo_ref_id,
                         payload, sizeof payload, error));
}

static size_t stream_length(FILE *stream)
{
    long length;
    assert(fseek(stream, 0L, SEEK_END) == 0);
    length = ftell(stream);
    assert(length >= 0L);
    return (size_t)length;
}

static void test_reverse_topological_rollback(void)
{
    ReaperWfLogWriter writer;
    ReaperWfLogError error = {0};
    ReaperWfLogReport report;
    TestUndoContext context = {0};
    FILE *stream = make_log(77u, 1, 0, &writer, &error);
    context.expected_run_id = 77u;

    assert(reaper_wflog_rollback(stream, lock_digest, 500u, apply_undo,
                                 budget_for_undo, quarantine_node,
                                 &context, &report, &error) == REAPER_WF_LOG_OK);
    assert(context.calls == 2u);
    assert(context.order[0] == 4u && context.order[1] == 2u);
    assert(context.budgets[0] == 25u && context.budgets[1] == 35u);
    assert(context.mutations[4] == 1u && context.mutations[2] == 1u);
    assert(report.committed_steps == 2u && report.compensated_steps == 2u);
    assert(report.needs_manual_review == 0);

    assert(fseek(stream, 0L, SEEK_SET) == 0);
    ReaperWfLogReader reader;
    ReaperWfLogEntry entry;
    assert(reaper_wflog_reader_open(&reader, stream, lock_digest, &error));
    uint32_t ok_targets[2] = {0u, 0u};
    size_t ok_count = 0u;
    int read_status;
    while ((read_status = reaper_wflog_reader_next(&reader, &entry, &error)) > 0) {
        if (entry.record.kind == (uint16_t)REAPER_WF_LOG_COMPENSATE_OK) {
            assert(ok_count < 2u);
            ok_targets[ok_count++] = reaper_wflog_decode_target_seq(entry.payload);
        }
        reaper_wflog_entry_release(&entry);
    }
    assert(read_status == 0 && reader.sealed);
    assert(ok_count == 2u && ok_targets[0] == 4u && ok_targets[1] == 2u);
    fclose(stream);
}

static void test_replay_deduplicates_after_crash_window(void)
{
    ReaperWfLogWriter writer;
    ReaperWfLogError error = {0};
    ReaperWfLogReport report;
    TestUndoContext context = {0};
    FILE *stream = make_log(78u, 1, 0, &writer, &error);
    context.expected_run_id = 78u;
    context.preapplied_seq = 4u; /* External transaction committed before SIGKILL. */

    assert(reaper_wflog_rollback(stream, lock_digest, 500u, apply_undo,
                                 budget_for_undo, quarantine_node,
                                 &context, &report, &error) == REAPER_WF_LOG_OK);
    assert(context.calls == 2u);
    assert(context.order[0] == 4u && context.order[1] == 2u);
    assert(context.mutations[4] == 0u); /* Idempotency key (run_id, target_seq). */
    assert(context.mutations[2] == 1u);
    fclose(stream);
}

static void test_existing_compensation_is_skipped(void)
{
    ReaperWfLogWriter writer;
    ReaperWfLogError error = {0};
    ReaperWfLogReport report;
    TestUndoContext context = {0};
    FILE *stream = make_log(79u, 1, 0, &writer, &error);
    context.expected_run_id = 79u;
    append_existing_compensation(&writer, 7u, 4u, UINT64_C(0x2222), 202u, 2u, &error);
