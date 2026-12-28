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
    uint64_t simulated_state_hash;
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
    context->simulated_state_hash -= target_seq;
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
    const uint64_t pre_flush_hash = UINT64_C(0x8badf00d12340000);
    context.expected_run_id = 77u;
    context.simulated_state_hash = pre_flush_hash + 2u + 4u;

    assert(reaper_wflog_rollback(stream, lock_digest, 500u, apply_undo,
                                 budget_for_undo, quarantine_node,
                                 &context, &report, &error) == REAPER_WF_LOG_OK);
    assert(context.calls == 2u);
    assert(context.order[0] == 4u && context.order[1] == 2u);
    assert(context.budgets[0] == 25u && context.budgets[1] == 35u);
    assert(context.mutations[4] == 1u && context.mutations[2] == 1u);
    assert(context.simulated_state_hash == pre_flush_hash);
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
    context.preapplied_seq = 4u; /* Undo committed before SIGKILL; its log marker did not. */
    context.simulated_state_hash = UINT64_C(0x8badf00d12340000) + 2u;

    assert(reaper_wflog_rollback(stream, lock_digest, 500u, apply_undo,
                                 budget_for_undo, quarantine_node,
                                 &context, &report, &error) == REAPER_WF_LOG_OK);
    assert(context.calls == 2u);
    assert(context.order[0] == 4u && context.order[1] == 2u);
    assert(context.mutations[4] == 0u); /* Idempotency key (run_id, target_seq). */
    assert(context.mutations[2] == 1u);
    assert(context.simulated_state_hash == UINT64_C(0x8badf00d12340000));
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

    assert(reaper_wflog_rollback(stream, lock_digest, 500u, apply_undo,
                                 budget_for_undo, quarantine_node,
                                 &context, &report, &error) == REAPER_WF_LOG_OK);
    assert(report.skipped_steps == 1u);
    assert(context.calls == 1u && context.order[0] == 2u);
    assert(context.mutations[4] == 0u && context.mutations[2] == 1u);
    fclose(stream);
}

static void test_truncated_tail_is_dropped(void)
{
    ReaperWfLogWriter writer;
    ReaperWfLogError error = {0};
    ReaperWfLogReport report;
    TestUndoContext context = {0};
    FILE *stream = make_log(80u, 1, 0, &writer, &error);
    const size_t length = stream_length(stream);
    int duplicate_fd;
    assert(length >= 11u);
    assert(fflush(stream) == 0);
#if defined(_WIN32)
    duplicate_fd = _dup(_fileno(stream));
#else
    duplicate_fd = dup(fileno(stream));
#endif
    assert(duplicate_fd >= 0);
    assert(fclose(stream) == 0);
#if defined(_WIN32)
    assert(_chsize_s(duplicate_fd, (long long)(length - 11u)) == 0);
    stream = _fdopen(duplicate_fd, "r+b");
#else
    assert(ftruncate(duplicate_fd, (off_t)(length - 11u)) == 0);
    stream = fdopen(duplicate_fd, "r+b");
#endif
    assert(stream != NULL);
    context.expected_run_id = 80u;
    assert(reaper_wflog_rollback(stream, lock_digest, 500u, apply_undo,
                                 budget_for_undo, quarantine_node,
                                 &context, &report, &error) == REAPER_WF_LOG_OK);
    assert(report.truncated_tail_dropped == 1);
    assert(context.calls == 2u && context.order[0] == 4u && context.order[1] == 2u);
    fclose(stream);
}

static void test_compensation_failure_quarantines(void)
{
    ReaperWfLogWriter writer;
    ReaperWfLogError error = {0};
    ReaperWfLogReport report;
    TestUndoContext context = {0};
    FILE *stream = make_log(81u, 1, 0, &writer, &error);
    context.expected_run_id = 81u;
    context.fail_on_seq = 4u;

    assert(reaper_wflog_rollback(stream, lock_digest, 500u, apply_undo,
                                 budget_for_undo, quarantine_node,
                                 &context, &report, &error) == REAPER_WF_LOG_QUARANTINED);
    assert(report.needs_manual_review == 1);
    assert(report.escalation_epoch == 8u);
    assert(report.quarantine_step_hash == UINT64_C(0x2222));
    assert(context.quarantine_calls == 1u);
    assert(context.quarantined_hash == UINT64_C(0x2222));

    /* A restart must retain the manual-review state from the sealed abort log. */
    memset(&context, 0, sizeof context);
    context.expected_run_id = 81u;
    assert(reaper_wflog_rollback(stream, lock_digest, 500u, apply_undo,
                                 budget_for_undo, quarantine_node,
                                 &context, &report, &error) == REAPER_WF_LOG_QUARANTINED);
    assert(report.needs_manual_review == 1 && context.quarantine_calls == 1u);
    fclose(stream);
}

static void test_digest_mismatch_has_no_side_effects(void)
{
    ReaperWfLogWriter writer;
    ReaperWfLogError error = {0};
    ReaperWfLogReport report;
    TestUndoContext context = {0};
    uint8_t wrong_digest[REAPER_WFLOG_DIGEST_SIZE];
    FILE *stream = make_log(82u, 1, 0, &writer, &error);
    size_t before = stream_length(stream);
    memcpy(wrong_digest, lock_digest, sizeof wrong_digest);
    wrong_digest[0] ^= 0xffu;
    context.expected_run_id = 82u;

    assert(reaper_wflog_rollback(stream, wrong_digest, 500u, apply_undo,
                                 budget_for_undo, quarantine_node,
                                 &context, &report, &error) == REAPER_WF_LOG_DIGEST_MISMATCH);
    assert(context.calls == 0u && context.mutations[2] == 0u);
    assert(stream_length(stream) == before);
    fclose(stream);
}

static void test_isolation_boundary_stops_older_domain(void)
{
    ReaperWfLogWriter writer;
    ReaperWfLogError error = {0};
    ReaperWfLogReport report;
    TestUndoContext context = {0};
    FILE *stream = make_log(83u, 1, 1, &writer, &error);
    context.expected_run_id = 83u;

    assert(reaper_wflog_rollback(stream, lock_digest, 500u, apply_undo,
                                 budget_for_undo, quarantine_node,
                                 &context, &report, &error) == REAPER_WF_LOG_OK);
    assert(context.calls == 1u && context.order[0] == 5u);
    assert(context.mutations[2] == 0u && context.mutations[5] == 1u);
    fclose(stream);
}

static void test_canonical_sequence_is_seed_independent(void)
{
    uint32_t baseline_seq[8];
    uint16_t baseline_kind[8];
    uint64_t baseline_hash[8];
    size_t baseline_count = 0u;
    for (uint32_t seed = 0u; seed < 50u; ++seed) {
        ReaperWfLogWriter writer;
        ReaperWfLogError error = {0};
        ReaperWfLogReport report;
        TestUndoContext context = {0};
        FILE *stream = make_log(90u, 1, 0, &writer, &error);
        context.expected_run_id = 90u;
        context.fail_on_seq = 0u;
        /* Vary a test-only seed; it must not enter canonical scheduling data. */
        context.mutations[0] = seed;
        assert(reaper_wflog_rollback(stream, lock_digest, 500u, apply_undo,
                                     budget_for_undo, quarantine_node,
                                     &context, &report, &error) == REAPER_WF_LOG_OK);
        assert(fseek(stream, 0L, SEEK_SET) == 0);
        ReaperWfLogReader reader;
        ReaperWfLogEntry entry;
        assert(reaper_wflog_reader_open(&reader, stream, lock_digest, &error));
        size_t count = 0u;
        int status;
        while ((status = reaper_wflog_reader_next(&reader, &entry, &error)) > 0) {
            if (seed == 0u) {
                assert(count < 8u);
                baseline_seq[count] = entry.record.seq;
                baseline_kind[count] = entry.record.kind;
                baseline_hash[count] = entry.record.step_hash;
                ++baseline_count;
            } else {
                assert(count < baseline_count);
                assert(entry.record.seq == baseline_seq[count]);
                assert(entry.record.kind == baseline_kind[count]);
                assert(entry.record.step_hash == baseline_hash[count]);
            }
            ++count;
            reaper_wflog_entry_release(&entry);
        }
        assert(status == 0 && reader.sealed);
        assert(count == baseline_count);
        fclose(stream);
    }
}

static void test_bad_crc_is_rejected_before_undo(void)
{
    ReaperWfLogWriter writer;
    ReaperWfLogError error = {0};
    ReaperWfLogReport report;
    TestUndoContext context = {0};
    FILE *stream = make_log(91u, 1, 0, &writer, &error);
    assert(fseek(stream, 64L + 64L + 3L, SEEK_SET) == 0);
    int byte = fgetc(stream);
    assert(byte != EOF);
    assert(fseek(stream, -1L, SEEK_CUR) == 0);
    assert(fputc(byte ^ 0x01, stream) != EOF);
    fflush(stream);
    context.expected_run_id = 91u;

    assert(reaper_wflog_rollback(stream, lock_digest, 500u, apply_undo,
                                 budget_for_undo, quarantine_node,
                                 &context, &report, &error) == REAPER_WF_LOG_CORRUPT);
    assert(context.calls == 0u);
    fclose(stream);
}

int main(void)
{
    test_reverse_topological_rollback();
    test_replay_deduplicates_after_crash_window();
    test_existing_compensation_is_skipped();
    test_truncated_tail_is_dropped();
    test_compensation_failure_quarantines();
    test_digest_mismatch_has_no_side_effects();
    test_isolation_boundary_stops_older_domain();
    test_canonical_sequence_is_seed_independent();
    test_bad_crc_is_rejected_before_undo();
    puts("native Workframe rollback log v1: 9 scenarios passed");
    return 0;
}
