#include "reaper/strict_types_v1.h"

#include <assert.h>
#include <limits.h>
#include <string.h>

#define RPR_VIEW(text) ((rpr_str){(text), (rpr_u64)(sizeof(text) - 1U)})

static void assert_ok(rpr_status status) {
    assert(status.code == RPR_OK);
}

static void test_string_views_and_email(void) {
    char buffer[256];
    rpr_str normalized = {NULL, UINT64_C(0)};
    rpr_status status;

    status = rpr_normalize_email(
        RPR_VIEW("Alice.Example+Billing@EXAMPLE.COM"),
        buffer,
        (rpr_u64)sizeof(buffer),
        &normalized
    );
    assert_ok(status);
    assert(rpr_str_equal(normalized, RPR_VIEW("alice.example+billing@example.com")));
    assert(strcmp(buffer, "alice.example+billing@example.com") == 0);

    status = rpr_normalize_email(
        RPR_VIEW("missing-at-sign.example"),
        buffer,
        (rpr_u64)sizeof(buffer),
        &normalized
    );
    assert(status.code == RPR_ERR_INVALID_FORMAT);

    status = rpr_normalize_email(
        (rpr_str){NULL, UINT64_C(0)},
        buffer,
        (rpr_u64)sizeof(buffer),
        &normalized
    );
    assert(status.code == RPR_ERR_EMAIL_REQUIRED);
    assert(!rpr_str_equal(RPR_VIEW("same"), RPR_VIEW("different")));
}

static void test_uuid_tenant_and_session(void) {
    const rpr_session session = {
        .id = RPR_VIEW("session-1"),
        .user_id = RPR_VIEW("user-1"),
        .tenant_id = RPR_VIEW("tenant-1"),
        .created_at = INT64_C(100),
        .expires_at = INT64_C(200),
        .revoked = false
    };

    assert(rpr_is_valid_uuid_shape(RPR_VIEW("550e8400-e29b-41d4-a716-446655440000")));
    assert(!rpr_is_valid_uuid_shape(RPR_VIEW("550e8400-e29b-41d4-a716-44665544000z")));
    assert_ok(rpr_require_tenant_access(RPR_VIEW("tenant-1"), RPR_VIEW("tenant-1"), false));
    assert(rpr_require_tenant_access(RPR_VIEW("tenant-1"), RPR_VIEW("tenant-2"), false).code ==
           RPR_ERR_TENANT_DENIED);
    assert_ok(rpr_require_tenant_access((rpr_str){NULL, 0}, (rpr_str){NULL, 0}, true));
    assert(rpr_is_session_active(&session, INT64_C(150)));
    assert(!rpr_is_session_active(&session, INT64_C(200)));
    assert(!rpr_is_session_active(&session, INT64_C(99)));
}

static void test_checked_arithmetic_and_invoice(void) {
    rpr_i64 result = INT64_C(0);
    rpr_invoice_totals totals = {0};
    const rpr_line_item items[] = {
        {.sku = RPR_VIEW("SKU-A"), .qty = INT64_C(2), .unit_cents = INT64_C(100)},
        {.sku = RPR_VIEW("SKU-B"), .qty = INT64_C(3), .unit_cents = INT64_C(200)}
    };

    assert_ok(rpr_i64_add_checked(INT64_C(40), INT64_C(2), &result));
    assert(result == INT64_C(42));
    assert(rpr_i64_add_checked(INT64_MAX, INT64_C(1), &result).code == RPR_ERR_OVERFLOW);
    assert(rpr_i64_mul_checked(INT64_MAX, INT64_C(2), &result).code == RPR_ERR_OVERFLOW);
    assert(rpr_i64_floor_div_checked(INT64_C(-7), INT64_C(3), &result).code == RPR_OK);
    assert(result == INT64_C(-3));
    assert(rpr_i64_floor_div_checked(INT64_C(1), INT64_C(0), &result).code ==
           RPR_ERR_DIVISION_BY_ZERO);

    assert_ok(rpr_calculate_prorated_amount(
        INT64_C(10000), INT64_C(15), INT64_C(30), &result
    ));
    assert(result == INT64_C(5000));

    assert_ok(rpr_calculate_invoice_totals(
        items,
        (rpr_u64)(sizeof(items) / sizeof(items[0])),
        INT64_C(10),
        INT64_C(875),
        &totals
    ));
    assert(totals.subtotal_cents == INT64_C(800));
    assert(totals.discount_cents == INT64_C(80));
    assert(totals.taxable_cents == INT64_C(720));
    assert(totals.tax_cents == INT64_C(63));
    assert(totals.total_cents == INT64_C(783));
    assert(rpr_calculate_invoice_totals(NULL, UINT64_C(1), 0, 0, &totals).code ==
           RPR_ERR_INVALID_ARGUMENT);
}

static void test_queue_and_retry_state(void) {
    rpr_job jobs[] = {
        {
            .id = RPR_VIEW("job-low"),
            .kind = RPR_VIEW("render"),
            .priority = INT64_C(1),
            .attempts = INT64_C(0),
            .status = RPR_JOB_STATUS_PENDING
        },
        {
            .id = RPR_VIEW("job-high-first"),
            .kind = RPR_VIEW("render"),
            .priority = INT64_C(9),
            .attempts = INT64_C(0),
            .status = RPR_JOB_STATUS_PENDING
        },
        {
            .id = RPR_VIEW("job-high-second"),
            .kind = RPR_VIEW("render"),
            .priority = INT64_C(9),
            .attempts = INT64_C(0),
            .status = RPR_JOB_STATUS_PENDING
        }
    };
    rpr_job_queue queue = {
        .jobs = jobs,
        .count = (rpr_u64)(sizeof(jobs) / sizeof(jobs[0])),
        .capacity = (rpr_u64)(sizeof(jobs) / sizeof(jobs[0]))
    };
    rpr_job selected = {0};

    assert_ok(rpr_dequeue_next_job(&queue, &selected));
    assert(rpr_str_equal(selected.id, RPR_VIEW("job-high-first")));
    assert(queue.count == UINT64_C(2));
    assert_ok(rpr_mark_job_failed(
        &selected,
        RPR_VIEW("transient failure"),
        INT64_C(1700000000),
        INT64_C(3)
    ));
    assert(selected.status == RPR_JOB_STATUS_RETRYING);
    assert(selected.attempts == INT64_C(1));
    assert(rpr_str_equal(selected.last_error, RPR_VIEW("transient failure")));

    assert_ok(rpr_mark_job_failed(
        &selected,
        RPR_VIEW("persistent failure"),
        INT64_C(1700000001),
        INT64_C(2)
    ));
    assert(selected.status == RPR_JOB_STATUS_DEAD_LETTER);
    assert(selected.attempts == INT64_C(2));

    assert_ok(rpr_dequeue_next_job(&queue, &selected));
    assert(rpr_str_equal(selected.id, RPR_VIEW("job-high-second")));
    assert(queue.count == UINT64_C(1));
}

static void test_feature_flags_windows_and_webhooks(void) {
    const rpr_str blocked_tenants[] = {RPR_VIEW("tenant-blocked")};
    const rpr_str allowed_tenants[] = {RPR_VIEW("tenant-allowed")};
    const rpr_str allowed_plans[] = {RPR_VIEW("pro")};
    const rpr_str event_names[] = {
        RPR_VIEW("invoice.paid"),
        RPR_VIEW("subscription.updated")
    };
    const rpr_feature_flag flag = {
        .enabled = true,
        .blocked_tenants = blocked_tenants,
        .blocked_tenant_count = UINT64_C(1),
        .allowed_tenants = allowed_tenants,
        .allowed_tenant_count = UINT64_C(1),
        .allowed_plans = allowed_plans,
        .allowed_plan_count = UINT64_C(1)
    };
    const rpr_maintenance_window window = {
        .enabled = true,
        .start_at = INT64_C(10),
        .end_at = INT64_C(20)
    };
    const rpr_webhook_subscription webhook = {
        .active = true,
        .events = event_names,
        .event_count = UINT64_C(2),
        .url = RPR_VIEW("https://example.invalid/hook")
    };
    rpr_bool enabled = false;
    rpr_bool accepts = false;

    assert_ok(rpr_is_feature_enabled(
        &flag, RPR_VIEW("tenant-allowed"), RPR_VIEW("pro"), &enabled
    ));
    assert(enabled);
    assert_ok(rpr_is_feature_enabled(
        &flag, RPR_VIEW("tenant-allowed"), RPR_VIEW("basic"), &enabled
    ));
    assert(!enabled);
    assert_ok(rpr_is_feature_enabled(
        &flag, RPR_VIEW("tenant-blocked"), RPR_VIEW("pro"), &enabled
    ));
    assert(!enabled);

    assert(rpr_is_maintenance_active(&window, INT64_C(10)));
    assert(rpr_is_maintenance_active(&window, INT64_C(19)));
    assert(!rpr_is_maintenance_active(&window, INT64_C(20)));

    assert_ok(rpr_webhook_subscription_accepts_event(
        &webhook, RPR_VIEW("invoice.paid"), &accepts
    ));
    assert(accepts);
    assert_ok(rpr_webhook_subscription_accepts_event(
        &webhook, RPR_VIEW("invoice.failed"), &accepts
    ));
    assert(!accepts);
}


static rpr_integer_value signed_integer(rpr_i64 value) {
    return (rpr_integer_value){
        .tag = RPR_INTEGER_VALUE_SIGNED,
        .as.signed_value = value
    };
}

static rpr_integer_value unsigned_integer(rpr_u64 value) {
    return (rpr_integer_value){
        .tag = RPR_INTEGER_VALUE_UNSIGNED,
        .as.unsigned_value = value
    };
}

static void test_fixed_width_integer_contracts(void) {
    rpr_integer_bounds bounds = {0};
    rpr_integer_value converted = {0};
    rpr_status status;

    assert_ok(rpr_integer_type_bounds(RPR_INTEGER_TYPE_I8, &bounds));
    assert(bounds.bit_width == UINT8_C(8) && bounds.is_signed);
    assert(bounds.signed_minimum == INT64_C(-128));
    assert(bounds.signed_maximum == INT64_C(127));

    assert_ok(rpr_integer_type_bounds(RPR_INTEGER_TYPE_U64, &bounds));
    assert(bounds.bit_width == UINT8_C(64) && !bounds.is_signed);
    assert(bounds.unsigned_maximum == UINT64_MAX);

    assert_ok(rpr_integer_cast_checked(RPR_INTEGER_TYPE_I8, signed_integer(-128), &converted));
    assert(converted.tag == RPR_INTEGER_VALUE_SIGNED && converted.as.signed_value == -128);
    assert_ok(rpr_integer_cast_checked(RPR_INTEGER_TYPE_I8, signed_integer(127), &converted));
    assert(converted.as.signed_value == 127);
    assert(rpr_integer_cast_checked(RPR_INTEGER_TYPE_I8, signed_integer(-129), &converted).code ==
           RPR_ERR_INTEGER_RANGE);
    assert(rpr_integer_cast_checked(RPR_INTEGER_TYPE_I8, signed_integer(128), &converted).code ==
           RPR_ERR_INTEGER_RANGE);

    assert_ok(rpr_integer_cast_checked(RPR_INTEGER_TYPE_U8, signed_integer(0), &converted));
    assert(converted.tag == RPR_INTEGER_VALUE_UNSIGNED && converted.as.unsigned_value == UINT64_C(0));
    assert_ok(rpr_integer_cast_checked(RPR_INTEGER_TYPE_U8, unsigned_integer(UINT64_C(255)), &converted));
    assert(converted.as.unsigned_value == UINT64_C(255));
    assert(rpr_integer_cast_checked(RPR_INTEGER_TYPE_U8, signed_integer(-1), &converted).code ==
           RPR_ERR_INTEGER_RANGE);
    assert(rpr_integer_cast_checked(RPR_INTEGER_TYPE_U8, unsigned_integer(UINT64_C(256)), &converted).code ==
           RPR_ERR_INTEGER_RANGE);

    assert_ok(rpr_integer_cast_checked(RPR_INTEGER_TYPE_I32, unsigned_integer(UINT64_C(2147483647)), &converted));
    assert(converted.tag == RPR_INTEGER_VALUE_SIGNED && converted.as.signed_value == INT64_C(2147483647));
    assert(rpr_integer_cast_checked(RPR_INTEGER_TYPE_I32, unsigned_integer(UINT64_C(2147483648)), &converted).code ==
           RPR_ERR_INTEGER_RANGE);

    assert_ok(rpr_integer_cast_checked(RPR_INTEGER_TYPE_U64, signed_integer(INT64_MAX), &converted));
    assert(converted.tag == RPR_INTEGER_VALUE_UNSIGNED &&
           converted.as.unsigned_value == (rpr_u64)INT64_MAX);
    assert(rpr_integer_cast_checked(RPR_INTEGER_TYPE_U64, signed_integer(INT64_MIN), &converted).code ==
           RPR_ERR_INTEGER_RANGE);

    assert_ok(rpr_integer_cast_checked(RPR_INTEGER_TYPE_I64, unsigned_integer((rpr_u64)INT64_MAX), &converted));
    assert(converted.tag == RPR_INTEGER_VALUE_SIGNED && converted.as.signed_value == INT64_MAX);
    assert(rpr_integer_cast_checked(RPR_INTEGER_TYPE_I64, unsigned_integer((rpr_u64)INT64_MAX + UINT64_C(1)), &converted).code ==
           RPR_ERR_INTEGER_RANGE);

    assert(rpr_integer_type_bounds((rpr_integer_type)99, &bounds).code == RPR_ERR_INVALID_ARGUMENT);
    assert(rpr_integer_type_bounds(RPR_INTEGER_TYPE_I8, NULL).code == RPR_ERR_INVALID_ARGUMENT);
    assert(rpr_integer_cast_checked(RPR_INTEGER_TYPE_I8, signed_integer(1), NULL).code ==
           RPR_ERR_INVALID_ARGUMENT);
    assert(rpr_integer_cast_checked(RPR_INTEGER_TYPE_I8, (rpr_integer_value){0}, &converted).code ==
           RPR_ERR_TYPE_MISMATCH);
}

int main(void) {
    const rpr_option none = {.value = {.tag = RPR_VALUE_NONE}};
    const rpr_result result = {
        .status = {.code = RPR_OK, .message = {NULL, UINT64_C(0)}},
        .value = {.tag = RPR_VALUE_I64, .as.i64_value = INT64_C(7)}
    };

    assert(none.value.tag == RPR_VALUE_NONE);
    assert(result.status.code == RPR_OK);
    assert(result.value.tag == RPR_VALUE_I64);
    assert(result.value.as.i64_value == INT64_C(7));

    test_fixed_width_integer_contracts();
    test_string_views_and_email();
    test_uuid_tenant_and_session();
    test_checked_arithmetic_and_invoice();
    test_queue_and_retry_state();
    test_feature_flags_windows_and_webhooks();
    return 0;
}
