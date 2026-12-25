#ifndef REAPER_STRICT_TYPES_V1_H
#define REAPER_STRICT_TYPES_V1_H

/*
 * Reaper strict domain records v1.
 *
 * rpr_str and rpr_bytes are borrowed views: they never own memory. The caller
 * must keep the pointed-to storage alive for the full duration of every use.
 * These records are in-process C17 layouts, not a serialized wire format.
 * Persisted or cross-process data must use explicit versioned serializers.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define RPR_STRICT_TYPES_ABI_VERSION UINT32_C(1)

typedef int64_t rpr_i64;
typedef uint64_t rpr_u64;
typedef double rpr_f64;
typedef bool rpr_bool;

typedef struct {
    const char *data;
    rpr_u64 len;
} rpr_str;

typedef struct {
    const uint8_t *data;
    rpr_u64 len;
} rpr_bytes;

typedef enum {
    RPR_OK = 0,
    RPR_ERR_INVALID_ARGUMENT,
    RPR_ERR_EMAIL_REQUIRED,
    RPR_ERR_INVALID_FORMAT,
    RPR_ERR_TENANT_DENIED,
    RPR_ERR_QUOTA_EXCEEDED,
    RPR_ERR_OVERFLOW,
    RPR_ERR_DIVISION_BY_ZERO,
    RPR_ERR_NOT_FOUND,
    RPR_ERR_CAPABILITY_DENIED,
    RPR_ERR_QUEUE_EMPTY,
    RPR_ERR_INVARIANT,
    RPR_ERR_TYPE_MISMATCH,
    RPR_ERR_INTEGER_RANGE
} rpr_error_code;

typedef enum {
    RPR_VALUE_NONE = 0,
    RPR_VALUE_BOOL,
    RPR_VALUE_I64,
    RPR_VALUE_U64,
    RPR_VALUE_F64,
    RPR_VALUE_STR,
    RPR_VALUE_BYTES
} rpr_value_tag;

typedef enum {
    RPR_INTEGER_TYPE_I8 = 0,
    RPR_INTEGER_TYPE_U8,
    RPR_INTEGER_TYPE_I16,
    RPR_INTEGER_TYPE_U16,
    RPR_INTEGER_TYPE_I32,
    RPR_INTEGER_TYPE_U32,
    RPR_INTEGER_TYPE_I64,
    RPR_INTEGER_TYPE_U64
} rpr_integer_type;

typedef enum {
    RPR_INTEGER_VALUE_INVALID = 0,
    RPR_INTEGER_VALUE_SIGNED,
    RPR_INTEGER_VALUE_UNSIGNED
} rpr_integer_value_tag;

typedef struct {
    rpr_integer_value_tag tag;
    union {
        rpr_i64 signed_value;
        rpr_u64 unsigned_value;
    } as;
} rpr_integer_value;

typedef struct {
    uint8_t bit_width;
    rpr_bool is_signed;
    rpr_i64 signed_minimum;
    rpr_i64 signed_maximum;
    rpr_u64 unsigned_maximum;
} rpr_integer_bounds;

typedef struct {
    rpr_value_tag tag;
    union {
        rpr_bool bool_value;
        rpr_i64 i64_value;
        rpr_u64 u64_value;
        rpr_f64 f64_value;
        rpr_str str_value;
        rpr_bytes bytes_value;
    } as;
} rpr_value;

/* NONE is represented by value.tag == RPR_VALUE_NONE; no parallel flag. */
typedef struct {
    rpr_value value;
} rpr_option;

/* code == RPR_OK indicates success. message is a borrowed static or caller view. */
typedef struct {
    rpr_error_code code;
    rpr_str message;
} rpr_status;

/* The result's payload is meaningful only when status.code == RPR_OK. */
typedef struct {
    rpr_status status;
    rpr_value value;
} rpr_result;

typedef struct {
    rpr_str id;
    rpr_str user_id;
    rpr_str tenant_id;
    rpr_i64 created_at;
    rpr_i64 expires_at;
    rpr_bool revoked;
} rpr_session;

enum {
    RPR_ROLE_SUPPORT_ADMIN = UINT64_C(1) << 0,
    RPR_ROLE_TENANT_ADMIN = UINT64_C(1) << 1,
    RPR_ROLE_BILLING_ADMIN = UINT64_C(1) << 2
};

typedef struct {
    rpr_str id;
    rpr_str email;
    rpr_str tenant_id;
    rpr_bool is_support_admin;
    rpr_bool impersonation_locked;
    rpr_u64 role_mask;
} rpr_user;

typedef struct {
    rpr_str sku;
    rpr_i64 qty;
    rpr_i64 unit_cents;
} rpr_line_item;

typedef struct {
    rpr_i64 subtotal_cents;
    rpr_i64 discount_cents;
    rpr_i64 taxable_cents;
    rpr_i64 tax_cents;
    rpr_i64 total_cents;
} rpr_invoice_totals;

typedef enum {
    RPR_SUB_STATUS_ACTIVE = 0,
    RPR_SUB_STATUS_PAST_DUE,
    RPR_SUB_STATUS_CANCELED,
    RPR_SUB_STATUS_TRIALING
} rpr_sub_status;

typedef struct {
    rpr_str id;
    rpr_str tenant_id;
    rpr_sub_status status;
    rpr_bool cancel_at_period_end;
    rpr_i64 current_period_end;
    rpr_i64 seats;
} rpr_subscription;

typedef struct {
    rpr_bool allowed;
    rpr_bool unlimited;
    rpr_i64 remaining;
    rpr_i64 overage;
} rpr_quota_check;

typedef enum {
    RPR_JOB_STATUS_PENDING = 0,
    RPR_JOB_STATUS_RUNNING,
    RPR_JOB_STATUS_RETRYING,
    RPR_JOB_STATUS_DEAD_LETTER,
    RPR_JOB_STATUS_COMPLETED
} rpr_job_status;

typedef struct {
    rpr_str id;
    rpr_str kind;
    rpr_bytes payload;
    rpr_i64 priority;
    rpr_i64 attempts;
    rpr_job_status status;
    rpr_i64 created_at;
    rpr_i64 updated_at;
    rpr_str last_error;
} rpr_job;

/* The queue borrows its backing array and all views stored in its jobs. */
typedef struct {
    rpr_job *jobs;
    rpr_u64 count;
    rpr_u64 capacity;
} rpr_job_queue;

typedef struct {
    rpr_bool enabled;
    const rpr_str *blocked_tenants;
    rpr_u64 blocked_tenant_count;
    const rpr_str *allowed_tenants;
    rpr_u64 allowed_tenant_count;
    const rpr_str *allowed_plans;
    rpr_u64 allowed_plan_count;
} rpr_feature_flag;

typedef struct {
    rpr_bool enabled;
    rpr_i64 start_at;
    rpr_i64 end_at;
} rpr_maintenance_window;

typedef struct {
    rpr_str actor_id;
    rpr_str tenant_id;
    rpr_str action;
    rpr_str target_kind;
    rpr_str target_id;
    rpr_i64 timestamp;
} rpr_audit_entry;

typedef struct {
    rpr_str id;
    rpr_str event;
    rpr_str tenant_id;
    rpr_i64 created_at;
    rpr_str api_version;
    rpr_bytes data;
} rpr_webhook_envelope;

typedef struct {
    rpr_bool active;
    const rpr_str *events;
    rpr_u64 event_count;
    rpr_str url;
} rpr_webhook_subscription;

rpr_bool rpr_str_is_valid(rpr_str value);
rpr_bool rpr_bytes_is_valid(rpr_bytes value);
rpr_bool rpr_str_equal(rpr_str left, rpr_str right);

/*
 * ASCII email normalization into caller-owned storage. The function writes a
 * trailing NUL for convenience and returns a borrowed view into output_buffer.
 * This is a conservative syntax check, not a complete RFC mailbox parser.
 */
rpr_status rpr_normalize_email(
    rpr_str raw_email,
    char *output_buffer,
    rpr_u64 output_capacity,
    rpr_str *normalized_email
);

rpr_bool rpr_is_valid_uuid_shape(rpr_str raw_id);
rpr_status rpr_require_tenant_access(
    rpr_str actor_tenant,
    rpr_str resource_tenant,
    rpr_bool is_super_admin
);
rpr_bool rpr_is_session_active(const rpr_session *session, rpr_i64 now_epoch);

/*
 * Exact fixed-width integer contracts. The output tag follows the target type:
 * signed types produce SIGNED values; unsigned types produce UNSIGNED values.
 * No truncation, wrapping, floating conversion or implicit signedness change
 * is permitted. Bounds are expressed in the matching signed/unsigned field.
 */
rpr_status rpr_integer_type_bounds(
    rpr_integer_type type,
    rpr_integer_bounds *out_bounds
);
rpr_status rpr_integer_cast_checked(
    rpr_integer_type target_type,
    rpr_integer_value source,
    rpr_integer_value *out_value
);

rpr_status rpr_i64_add_checked(rpr_i64 left, rpr_i64 right, rpr_i64 *out_value);
rpr_status rpr_i64_mul_checked(rpr_i64 left, rpr_i64 right, rpr_i64 *out_value);
rpr_status rpr_i64_floor_div_checked(rpr_i64 numerator, rpr_i64 denominator, rpr_i64 *out_value);
rpr_status rpr_calculate_prorated_amount(
    rpr_i64 monthly_cents,
    rpr_i64 used_days,
    rpr_i64 total_days,
    rpr_i64 *out_cents
);
rpr_status rpr_calculate_invoice_totals(
    const rpr_line_item *items,
    rpr_u64 count,
    rpr_i64 discount_pct,
    rpr_i64 tax_bps,
    rpr_invoice_totals *out_totals
);

/* Dequeue copies the selected job into out_job; it never returns static storage. */
rpr_status rpr_dequeue_next_job(rpr_job_queue *queue, rpr_job *out_job);
rpr_status rpr_mark_job_failed(
    rpr_job *job,
    rpr_str error_message,
    rpr_i64 now_epoch,
    rpr_i64 max_retries
);

rpr_status rpr_is_feature_enabled(
    const rpr_feature_flag *flag,
    rpr_str tenant_id,
    rpr_str user_plan,
    rpr_bool *out_enabled
);
rpr_bool rpr_is_maintenance_active(const rpr_maintenance_window *window, rpr_i64 now_epoch);
rpr_status rpr_webhook_subscription_accepts_event(
    const rpr_webhook_subscription *subscription,
    rpr_str event_name,
    rpr_bool *out_accepts
);

#ifdef __cplusplus
}
#endif

#if defined(__cplusplus)
static_assert(sizeof(rpr_i64) == 8, "rpr_i64 must be exactly 64 bits");
static_assert(sizeof(rpr_u64) == 8, "rpr_u64 must be exactly 64 bits");
static_assert(sizeof(rpr_f64) == 8, "rpr_f64 must be exactly 64 bits");
static_assert(offsetof(rpr_session, expires_at) > offsetof(rpr_session, created_at),
              "session time fields must retain their declared order");
#else
_Static_assert(sizeof(rpr_i64) == 8, "rpr_i64 must be exactly 64 bits");
_Static_assert(sizeof(rpr_u64) == 8, "rpr_u64 must be exactly 64 bits");
_Static_assert(sizeof(rpr_f64) == 8, "rpr_f64 must be exactly 64 bits");
_Static_assert(offsetof(rpr_session, expires_at) > offsetof(rpr_session, created_at),
               "session time fields must retain their declared order");
#endif

#endif
