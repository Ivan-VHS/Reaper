#ifndef REAPER_REALIZATION_H
#define REAPER_REALIZATION_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_REALIZATION_ABI_VERSION UINT32_C(1)
#define REAPER_REALIZATION_MAX_ENTRIES 128U
#define REAPER_REALIZATION_ID_MAX 96U
#define REAPER_REALIZATION_DIGEST_HEX_SIZE 65U

typedef enum ReaperRealizationState {
    REAPER_REALIZATION_DECLARED = 0,
    REAPER_REALIZATION_IMPLEMENTED = 1,
    REAPER_REALIZATION_VERIFIED = 2,
    REAPER_REALIZATION_RELEASED = 3,
    REAPER_REALIZATION_BLOCKED = 4
} ReaperRealizationState;

typedef enum ReaperRealizationStatus {
    REAPER_REALIZATION_OK = 0,
    REAPER_REALIZATION_INVALID_ARGUMENT,
    REAPER_REALIZATION_CAPACITY,
    REAPER_REALIZATION_DUPLICATE,
    REAPER_REALIZATION_NOT_FOUND,
    REAPER_REALIZATION_NOT_IMPLEMENTED,
    REAPER_REALIZATION_INVALID_STATE,
    REAPER_REALIZATION_SNAPSHOT_FAILED,
    REAPER_REALIZATION_EXECUTION_FAILED,
    REAPER_REALIZATION_POST_VERIFY_FAILED,
    REAPER_REALIZATION_ROLLBACK_FAILED,
    REAPER_REALIZATION_INCOMPLETE,
    REAPER_REALIZATION_GLOBAL_VERIFY_FAILED,
    REAPER_REALIZATION_SEALED,
    REAPER_REALIZATION_LIMIT
} ReaperRealizationStatus;

/*
 * The callbacks form one indivisible implementation contract:
 * capture -> execute -> verify -> restore-on-failure.
 *
 * capture writes a complete, caller-owned snapshot and sets snapshot_size.
 * execute performs the actual domain operation.
 * verify must check the resulting domain state and return a SHA-256 digest
 * of the canonical evidence for that operation (64 hexadecimal characters).
 * restore must restore the complete state captured before execute.
 *
 * No callback is treated as an implementation merely because it exists:
 * execute and verify are both run before an entry becomes VERIFIED.
 */
typedef struct ReaperRealizationCallbacks {
    int (*capture)(void *context, uint8_t *snapshot, size_t capacity,
                   size_t *snapshot_size);
    int (*execute)(void *context);
    int (*verify)(void *context, char evidence_digest[REAPER_REALIZATION_DIGEST_HEX_SIZE]);
    int (*restore)(void *context, const uint8_t *snapshot, size_t snapshot_size);
} ReaperRealizationCallbacks;

typedef struct ReaperRealizationEntry {
    char id[REAPER_REALIZATION_ID_MAX];
    uint32_t version;
    ReaperRealizationState state;
    ReaperRealizationStatus last_status;
    uint64_t attempts;
    char evidence_digest[REAPER_REALIZATION_DIGEST_HEX_SIZE];
    ReaperRealizationCallbacks callbacks;
    void *context;
} ReaperRealizationEntry;

typedef struct ReaperRealizationLedger {
    uint32_t abi_version;
    uint32_t sealed;
    uint64_t generation;
    size_t count;
    char digest[REAPER_REALIZATION_DIGEST_HEX_SIZE];
    ReaperRealizationEntry entries[REAPER_REALIZATION_MAX_ENTRIES];
} ReaperRealizationLedger;

/*
 * Called exactly once by seal(), after every entry has passed its local
 * post-verifier. It must check repository-wide invariants and test evidence.
 * The digest is the canonical digest of the prospective sealed ledger.
 */
typedef int (*ReaperRealizationGlobalVerifier)(
    void *context,
    const ReaperRealizationEntry *entries,
    size_t entry_count,
    const char sealed_digest[REAPER_REALIZATION_DIGEST_HEX_SIZE]
);

ReaperRealizationStatus reaper_realization_init(ReaperRealizationLedger *ledger);

/* A declaration is backlog metadata only; it is never executable by itself. */
ReaperRealizationStatus reaper_realization_declare(
    ReaperRealizationLedger *ledger,
    const char *id,
    uint32_t version,
    void *context
);

/* All four callbacks are required before the entry becomes IMPLEMENTED. */
ReaperRealizationStatus reaper_realization_bind(
    ReaperRealizationLedger *ledger,
    const char *id,
    const ReaperRealizationCallbacks *callbacks
);

/*
 * Runs one real implementation with a caller-supplied snapshot buffer.
 * Execution or post-verification failure invokes restore before returning.
 * A failed restore permanently blocks the entry and reports ROLLBACK_FAILED.
 */
ReaperRealizationStatus reaper_realization_run(
    ReaperRealizationLedger *ledger,
    const char *id,
    uint8_t *snapshot,
    size_t snapshot_capacity
);

/*
 * Sealing is the only transition to RELEASED. It refuses declared,
 * implemented, or blocked entries and runs the global verifier before
 * publishing the sealed state. The operation is idempotent after success.
 */
ReaperRealizationStatus reaper_realization_seal(
    ReaperRealizationLedger *ledger,
    ReaperRealizationGlobalVerifier global_verifier,
    void *verifier_context,
    char sealed_digest[REAPER_REALIZATION_DIGEST_HEX_SIZE]
);

const ReaperRealizationEntry *reaper_realization_find(
    const ReaperRealizationLedger *ledger,
    const char *id
);

const char *reaper_realization_state_name(ReaperRealizationState state);
const char *reaper_realization_status_name(ReaperRealizationStatus status);

#ifdef __cplusplus
}
#endif

#endif
