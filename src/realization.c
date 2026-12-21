#include "reaper/realization.h"
#include "reaper/sha256.h"

#include <ctype.h>
#include <string.h>

static int ledger_is_valid(const ReaperRealizationLedger *ledger) {
    return ledger != NULL &&
        ledger->abi_version == REAPER_REALIZATION_ABI_VERSION &&
        ledger->sealed <= 1U &&
        ledger->count <= REAPER_REALIZATION_MAX_ENTRIES;
}

static size_t bounded_text_length(const char *text, size_t capacity) {
    size_t length = 0U;
    if (text == NULL) return capacity;
    while (length < capacity && text[length] != '\0') ++length;
    return length;
}

static int valid_id(const char *id, size_t *length_out) {
    const size_t length = bounded_text_length(id, REAPER_REALIZATION_ID_MAX);
    if (id == NULL || length == 0U || length >= REAPER_REALIZATION_ID_MAX)
        return 0;
    for (size_t index = 0U; index < length; ++index) {
        const unsigned char ch = (unsigned char)id[index];
        if (!(isalnum(ch) || ch == '_' || ch == '-' || ch == '.'))
            return 0;
    }
    if (length_out != NULL) *length_out = length;
    return 1;
}

static int valid_digest(char digest[REAPER_REALIZATION_DIGEST_HEX_SIZE]) {
    if (digest == NULL || digest[64] != '\0') return 0;
    for (size_t index = 0U; index < 64U; ++index) {
        const unsigned char ch = (unsigned char)digest[index];
        if (!isxdigit(ch)) return 0;
        digest[index] = (char)tolower(ch);
    }
    return 1;
}

static ReaperRealizationEntry *find_mutable(
    ReaperRealizationLedger *ledger,
    const char *id
) {
    if (!ledger_is_valid(ledger) || !valid_id(id, NULL)) return NULL;
    for (size_t index = 0U; index < ledger->count; ++index) {
        if (strcmp(ledger->entries[index].id, id) == 0)
            return &ledger->entries[index];
    }
    return NULL;
}

static int callbacks_complete(const ReaperRealizationCallbacks *callbacks) {
    return callbacks != NULL &&
        callbacks->capture != NULL &&
        callbacks->execute != NULL &&
        callbacks->verify != NULL &&
        callbacks->restore != NULL;
}

static int hash_u32(ReaperSha256Context *hash, uint32_t value) {
    uint8_t bytes[4];
    for (size_t index = 0U; index < 4U; ++index)
        bytes[3U - index] = (uint8_t)(value >> (index * 8U));
    return reaper_sha256_update(hash, bytes, sizeof bytes);
}

static int hash_u64(ReaperSha256Context *hash, uint64_t value) {
    uint8_t bytes[8];
    for (size_t index = 0U; index < 8U; ++index)
        bytes[7U - index] = (uint8_t)(value >> (index * 8U));
    return reaper_sha256_update(hash, bytes, sizeof bytes);
}

static int hash_field(ReaperSha256Context *hash, const void *data, size_t size) {
    return hash_u64(hash, (uint64_t)size) &&
        reaper_sha256_update(hash, data, size);
}

static int calculate_sealed_digest(
    const ReaperRealizationLedger *ledger,
    char output[REAPER_REALIZATION_DIGEST_HEX_SIZE]
) {
    ReaperSha256Context hash;
    uint8_t raw_digest[32];

    reaper_sha256_init(&hash);
    if (!hash_u32(&hash, ledger->abi_version) ||
        !hash_u32(&hash, 1U) ||
        !hash_u64(&hash, ledger->generation + 1U) ||
        !hash_u64(&hash, (uint64_t)ledger->count)) return 0;

    for (size_t index = 0U; index < ledger->count; ++index) {
        const ReaperRealizationEntry *entry = &ledger->entries[index];
        const size_t id_length = strlen(entry->id);
        if (!hash_field(&hash, entry->id, id_length) ||
            !hash_u32(&hash, entry->version) ||
            !hash_u32(&hash, (uint32_t)REAPER_REALIZATION_RELEASED) ||
            !hash_u64(&hash, entry->attempts) ||
            !hash_field(&hash, entry->evidence_digest,
                        strlen(entry->evidence_digest))) return 0;
    }

    reaper_sha256_final(&hash, raw_digest);
    reaper_sha256_hex(raw_digest, output);
    return 1;
}

static ReaperRealizationStatus restore_after_failure(
    ReaperRealizationEntry *entry,
    const uint8_t *snapshot,
    size_t snapshot_size,
    ReaperRealizationStatus failure
) {
    if (!entry->callbacks.restore(entry->context, snapshot, snapshot_size)) {
        entry->state = REAPER_REALIZATION_BLOCKED;
        entry->last_status = REAPER_REALIZATION_ROLLBACK_FAILED;
        entry->evidence_digest[0] = '\0';
        return REAPER_REALIZATION_ROLLBACK_FAILED;
    }
    entry->state = REAPER_REALIZATION_IMPLEMENTED;
    entry->last_status = failure;
    entry->evidence_digest[0] = '\0';
    return failure;
}

ReaperRealizationStatus reaper_realization_init(ReaperRealizationLedger *ledger) {
    if (ledger == NULL) return REAPER_REALIZATION_INVALID_ARGUMENT;
    memset(ledger, 0, sizeof(*ledger));
    ledger->abi_version = REAPER_REALIZATION_ABI_VERSION;
    return REAPER_REALIZATION_OK;
}

ReaperRealizationStatus reaper_realization_declare(
    ReaperRealizationLedger *ledger,
    const char *id,
    uint32_t version,
    void *context
) {
    size_t id_length;
    if (!ledger_is_valid(ledger) || !valid_id(id, &id_length) || version == 0U)
        return REAPER_REALIZATION_INVALID_ARGUMENT;
    if (ledger->sealed != 0U) return REAPER_REALIZATION_SEALED;
    if (find_mutable(ledger, id) != NULL) return REAPER_REALIZATION_DUPLICATE;
    if (ledger->count == REAPER_REALIZATION_MAX_ENTRIES)
        return REAPER_REALIZATION_CAPACITY;

    ReaperRealizationEntry *entry = &ledger->entries[ledger->count];
    memset(entry, 0, sizeof(*entry));
    memcpy(entry->id, id, id_length);
    entry->id[id_length] = '\0';
    entry->version = version;
    entry->state = REAPER_REALIZATION_DECLARED;
    entry->last_status = REAPER_REALIZATION_OK;
    entry->context = context;
    ++ledger->count;
    return REAPER_REALIZATION_OK;
}

ReaperRealizationStatus reaper_realization_bind(
    ReaperRealizationLedger *ledger,
    const char *id,
    const ReaperRealizationCallbacks *callbacks
) {
    if (!ledger_is_valid(ledger) || !valid_id(id, NULL) ||
        !callbacks_complete(callbacks))
        return REAPER_REALIZATION_INVALID_ARGUMENT;
    if (ledger->sealed != 0U) return REAPER_REALIZATION_SEALED;

    ReaperRealizationEntry *entry = find_mutable(ledger, id);
    if (entry == NULL) return REAPER_REALIZATION_NOT_FOUND;
    if (entry->state != REAPER_REALIZATION_DECLARED || entry->attempts != 0U)
        return REAPER_REALIZATION_INVALID_STATE;

    entry->callbacks = *callbacks;
    entry->state = REAPER_REALIZATION_IMPLEMENTED;
    entry->last_status = REAPER_REALIZATION_OK;
    return REAPER_REALIZATION_OK;
}

ReaperRealizationStatus reaper_realization_run(
    ReaperRealizationLedger *ledger,
    const char *id,
    uint8_t *snapshot,
    size_t snapshot_capacity
) {
    size_t snapshot_size = 0U;
    char evidence_digest[REAPER_REALIZATION_DIGEST_HEX_SIZE] = {0};
    if (!ledger_is_valid(ledger) || !valid_id(id, NULL) ||
        snapshot == NULL || snapshot_capacity == 0U)
        return REAPER_REALIZATION_INVALID_ARGUMENT;
    if (ledger->sealed != 0U) return REAPER_REALIZATION_SEALED;

    ReaperRealizationEntry *entry = find_mutable(ledger, id);
    if (entry == NULL) return REAPER_REALIZATION_NOT_FOUND;
    if (entry->state == REAPER_REALIZATION_DECLARED ||
        !callbacks_complete(&entry->callbacks))
        return REAPER_REALIZATION_NOT_IMPLEMENTED;
    if (entry->state == REAPER_REALIZATION_BLOCKED)
        return REAPER_REALIZATION_INVALID_STATE;
    if (entry->state != REAPER_REALIZATION_IMPLEMENTED)
        return REAPER_REALIZATION_INVALID_STATE;
    if (entry->attempts == UINT64_MAX || ledger->generation == UINT64_MAX)
        return REAPER_REALIZATION_LIMIT;

    if (!entry->callbacks.capture(entry->context, snapshot,
                                  snapshot_capacity, &snapshot_size) ||
        snapshot_size > snapshot_capacity) {
        entry->last_status = REAPER_REALIZATION_SNAPSHOT_FAILED;
        return REAPER_REALIZATION_SNAPSHOT_FAILED;
    }

    ++entry->attempts;
    if (!entry->callbacks.execute(entry->context)) {
        return restore_after_failure(entry, snapshot, snapshot_size,
                                     REAPER_REALIZATION_EXECUTION_FAILED);
    }
    if (!entry->callbacks.verify(entry->context, evidence_digest) ||
        !valid_digest(evidence_digest)) {
        return restore_after_failure(entry, snapshot, snapshot_size,
                                     REAPER_REALIZATION_POST_VERIFY_FAILED);
    }

    memcpy(entry->evidence_digest, evidence_digest, sizeof(evidence_digest));
    entry->state = REAPER_REALIZATION_VERIFIED;
    entry->last_status = REAPER_REALIZATION_OK;
    ++ledger->generation;
    return REAPER_REALIZATION_OK;
}

ReaperRealizationStatus reaper_realization_seal(
    ReaperRealizationLedger *ledger,
    ReaperRealizationGlobalVerifier global_verifier,
    void *verifier_context,
    char sealed_digest[REAPER_REALIZATION_DIGEST_HEX_SIZE]
) {
    char candidate_digest[REAPER_REALIZATION_DIGEST_HEX_SIZE];
    if (!ledger_is_valid(ledger) || global_verifier == NULL || sealed_digest == NULL)
        return REAPER_REALIZATION_INVALID_ARGUMENT;

    if (ledger->sealed != 0U) {
        memcpy(sealed_digest, ledger->digest, sizeof(ledger->digest));
        return REAPER_REALIZATION_OK;
    }
    if (ledger->count == 0U) return REAPER_REALIZATION_INCOMPLETE;
    if (ledger->generation == UINT64_MAX) return REAPER_REALIZATION_LIMIT;

    for (size_t index = 0U; index < ledger->count; ++index) {
        if (ledger->entries[index].state != REAPER_REALIZATION_VERIFIED)
            return REAPER_REALIZATION_INCOMPLETE;
    }
    if (!calculate_sealed_digest(ledger, candidate_digest))
        return REAPER_REALIZATION_LIMIT;
    if (!global_verifier(verifier_context, ledger->entries,
                         ledger->count, candidate_digest))
        return REAPER_REALIZATION_GLOBAL_VERIFY_FAILED;

    for (size_t index = 0U; index < ledger->count; ++index)
        ledger->entries[index].state = REAPER_REALIZATION_RELEASED;
    ledger->sealed = 1U;
    ++ledger->generation;
    memcpy(ledger->digest, candidate_digest, sizeof(ledger->digest));
    memcpy(sealed_digest, candidate_digest, sizeof(candidate_digest));
    return REAPER_REALIZATION_OK;
}

const ReaperRealizationEntry *reaper_realization_find(
    const ReaperRealizationLedger *ledger,
    const char *id
) {
    if (!ledger_is_valid(ledger) || !valid_id(id, NULL)) return NULL;
    for (size_t index = 0U; index < ledger->count; ++index) {
        if (strcmp(ledger->entries[index].id, id) == 0)
            return &ledger->entries[index];
    }
    return NULL;
}

const char *reaper_realization_state_name(ReaperRealizationState state) {
    switch (state) {
    case REAPER_REALIZATION_DECLARED: return "declared";
    case REAPER_REALIZATION_IMPLEMENTED: return "implemented";
    case REAPER_REALIZATION_VERIFIED: return "verified";
    case REAPER_REALIZATION_RELEASED: return "released";
    case REAPER_REALIZATION_BLOCKED: return "blocked";
    default: return "invalid";
    }
}

const char *reaper_realization_status_name(ReaperRealizationStatus status) {
    switch (status) {
    case REAPER_REALIZATION_OK: return "ok";
    case REAPER_REALIZATION_INVALID_ARGUMENT: return "invalid-argument";
    case REAPER_REALIZATION_CAPACITY: return "capacity";
    case REAPER_REALIZATION_DUPLICATE: return "duplicate";
    case REAPER_REALIZATION_NOT_FOUND: return "not-found";
    case REAPER_REALIZATION_NOT_IMPLEMENTED: return "not-implemented";
    case REAPER_REALIZATION_INVALID_STATE: return "invalid-state";
    case REAPER_REALIZATION_SNAPSHOT_FAILED: return "snapshot-failed";
    case REAPER_REALIZATION_EXECUTION_FAILED: return "execution-failed";
    case REAPER_REALIZATION_POST_VERIFY_FAILED: return "post-verify-failed";
    case REAPER_REALIZATION_ROLLBACK_FAILED: return "rollback-failed";
    case REAPER_REALIZATION_INCOMPLETE: return "incomplete";
    case REAPER_REALIZATION_GLOBAL_VERIFY_FAILED: return "global-verify-failed";
    case REAPER_REALIZATION_SEALED: return "sealed";
    case REAPER_REALIZATION_LIMIT: return "limit";
    default: return "invalid-status";
    }
}
