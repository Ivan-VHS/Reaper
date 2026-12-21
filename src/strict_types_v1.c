#include "reaper/strict_types_v1.h"

#include <limits.h>
#include <string.h>

static rpr_status rpr_make_status(rpr_error_code code, const char *message) {
    rpr_status status;
    status.code = code;
    status.message.data = message;
    status.message.len = message == NULL ? UINT64_C(0) : (rpr_u64)strlen(message);
    return status;
}

static rpr_status rpr_ok_status(void) {
    return rpr_make_status(RPR_OK, "");
}

static rpr_status rpr_integer_type_width(
    rpr_integer_type type,
    uint8_t *out_width,
    rpr_bool *out_signed
) {
    if (out_width == NULL || out_signed == NULL) {
        return rpr_make_status(RPR_ERR_INVALID_ARGUMENT, "integer type metadata outputs are required");
    }

    switch (type) {
        case RPR_INTEGER_TYPE_I8:  *out_width = UINT8_C(8);  *out_signed = true;  break;
        case RPR_INTEGER_TYPE_U8:  *out_width = UINT8_C(8);  *out_signed = false; break;
        case RPR_INTEGER_TYPE_I16: *out_width = UINT8_C(16); *out_signed = true;  break;
        case RPR_INTEGER_TYPE_U16: *out_width = UINT8_C(16); *out_signed = false; break;
        case RPR_INTEGER_TYPE_I32: *out_width = UINT8_C(32); *out_signed = true;  break;
        case RPR_INTEGER_TYPE_U32: *out_width = UINT8_C(32); *out_signed = false; break;
        case RPR_INTEGER_TYPE_I64: *out_width = UINT8_C(64); *out_signed = true;  break;
        case RPR_INTEGER_TYPE_U64: *out_width = UINT8_C(64); *out_signed = false; break;
        default:
            return rpr_make_status(RPR_ERR_INVALID_ARGUMENT, "unknown fixed-width integer type");
    }
    return rpr_ok_status();
}

rpr_status rpr_integer_type_bounds(
    rpr_integer_type type,
    rpr_integer_bounds *out_bounds
) {
    rpr_status status;
    uint8_t width = UINT8_C(0);
    rpr_bool is_signed = false;

    if (out_bounds == NULL) {
        return rpr_make_status(RPR_ERR_INVALID_ARGUMENT, "integer bounds output is required");
    }
    *out_bounds = (rpr_integer_bounds){0};

    status = rpr_integer_type_width(type, &width, &is_signed);
    if (status.code != RPR_OK) {
        return status;
    }

    out_bounds->bit_width = width;
    out_bounds->is_signed = is_signed;
    if (is_signed) {
        if (width == UINT8_C(64)) {
            out_bounds->signed_minimum = INT64_MIN;
            out_bounds->signed_maximum = INT64_MAX;
        } else {
            const rpr_i64 half_range = INT64_C(1) << (width - UINT8_C(1));
            out_bounds->signed_minimum = -half_range;
            out_bounds->signed_maximum = half_range - INT64_C(1);
        }
    } else {
        out_bounds->unsigned_maximum = width == UINT8_C(64)
            ? UINT64_MAX
            : (UINT64_C(1) << width) - UINT64_C(1);
    }
    return rpr_ok_status();
}

rpr_status rpr_integer_cast_checked(
    rpr_integer_type target_type,
    rpr_integer_value source,
    rpr_integer_value *out_value
) {
    rpr_integer_bounds bounds;
    rpr_status status;
    rpr_u64 unsigned_value = UINT64_C(0);
    rpr_i64 signed_value = INT64_C(0);

    if (out_value == NULL) {
        return rpr_make_status(RPR_ERR_INVALID_ARGUMENT, "integer cast output is required");
    }
    *out_value = (rpr_integer_value){0};

    status = rpr_integer_type_bounds(target_type, &bounds);
    if (status.code != RPR_OK) {
        return status;
    }

    if (source.tag == RPR_INTEGER_VALUE_SIGNED) {
        signed_value = source.as.signed_value;
        if (bounds.is_signed) {
            if (signed_value < bounds.signed_minimum ||
                signed_value > bounds.signed_maximum) {
                return rpr_make_status(RPR_ERR_INTEGER_RANGE, "value does not fit the signed target type");
            }
            out_value->tag = RPR_INTEGER_VALUE_SIGNED;
            out_value->as.signed_value = signed_value;
            return rpr_ok_status();
        }
        if (signed_value < INT64_C(0)) {
            return rpr_make_status(RPR_ERR_INTEGER_RANGE, "negative value cannot be converted to an unsigned target type");
        }
        unsigned_value = (rpr_u64)signed_value;
    } else if (source.tag == RPR_INTEGER_VALUE_UNSIGNED) {
        unsigned_value = source.as.unsigned_value;
        if (bounds.is_signed) {
            if (unsigned_value > (rpr_u64)bounds.signed_maximum) {
                return rpr_make_status(RPR_ERR_INTEGER_RANGE, "unsigned value exceeds the signed target maximum");
            }
            out_value->tag = RPR_INTEGER_VALUE_SIGNED;
            out_value->as.signed_value = (rpr_i64)unsigned_value;
            return rpr_ok_status();
        }
    } else {
        return rpr_make_status(RPR_ERR_TYPE_MISMATCH, "integer cast source must carry a signed or unsigned integer tag");
    }

    if (unsigned_value > bounds.unsigned_maximum) {
        return rpr_make_status(RPR_ERR_INTEGER_RANGE, "value exceeds the unsigned target maximum");
    }
    out_value->tag = RPR_INTEGER_VALUE_UNSIGNED;
    out_value->as.unsigned_value = unsigned_value;
    return rpr_ok_status();
}


rpr_bool rpr_str_is_valid(rpr_str value) {
    return value.len <= (rpr_u64)SIZE_MAX &&
        (value.len == UINT64_C(0) || value.data != NULL);
}

rpr_bool rpr_bytes_is_valid(rpr_bytes value) {
    return value.len <= (rpr_u64)SIZE_MAX &&
        (value.len == UINT64_C(0) || value.data != NULL);
}

rpr_bool rpr_str_equal(rpr_str left, rpr_str right) {
    if (!rpr_str_is_valid(left) || !rpr_str_is_valid(right) || left.len != right.len) {
        return false;
    }
    if (left.len == UINT64_C(0)) {
        return true;
    }
    return memcmp(left.data, right.data, (size_t)left.len) == 0;
}

rpr_status rpr_normalize_email(
    rpr_str raw_email,
    char *output_buffer,
    rpr_u64 output_capacity,
    rpr_str *normalized_email
) {
    const rpr_u64 no_at = UINT64_MAX;
    rpr_u64 at_index = no_at;
    rpr_bool domain_has_dot = false;
    rpr_bool previous_was_dot = false;

    if (normalized_email == NULL || output_buffer == NULL || !rpr_str_is_valid(raw_email)) {
        return rpr_make_status(RPR_ERR_INVALID_ARGUMENT, "invalid email normalization arguments");
    }
    normalized_email->data = NULL;
    normalized_email->len = UINT64_C(0);
    if (raw_email.len == UINT64_C(0)) {
        return rpr_make_status(RPR_ERR_EMAIL_REQUIRED, "email is required");
    }
    if (raw_email.data == NULL || raw_email.len > UINT64_C(254) ||
        output_capacity <= raw_email.len) {
        return rpr_make_status(RPR_ERR_INVALID_FORMAT, "email exceeds the supported size or output capacity");
    }

    for (rpr_u64 index = UINT64_C(0); index < raw_email.len; ++index) {
        unsigned char ch = (unsigned char)raw_email.data[index];

        if (ch <= UINT8_C(32) || ch >= UINT8_C(127)) {
            return rpr_make_status(RPR_ERR_INVALID_FORMAT, "email must contain printable ASCII without whitespace");
        }
        if (ch == (unsigned char)'@') {
            if (at_index != no_at || index == UINT64_C(0) ||
                previous_was_dot || index + UINT64_C(1) >= raw_email.len) {
                return rpr_make_status(RPR_ERR_INVALID_FORMAT, "email has an invalid local/domain boundary");
            }
            at_index = index;
            previous_was_dot = false;
            output_buffer[index] = (char)ch;
            continue;
        }

        if (at_index == no_at) {
            const rpr_bool local_char =
                (ch >= (unsigned char)'a' && ch <= (unsigned char)'z') ||
                (ch >= (unsigned char)'A' && ch <= (unsigned char)'Z') ||
                (ch >= (unsigned char)'0' && ch <= (unsigned char)'9') ||
                ch == (unsigned char)'.' || ch == (unsigned char)'_' ||
                ch == (unsigned char)'+' || ch == (unsigned char)'-';
            if (!local_char || (ch == (unsigned char)'.' &&
                (index == UINT64_C(0) || previous_was_dot))) {
                return rpr_make_status(RPR_ERR_INVALID_FORMAT, "email local part contains an unsupported character");
            }
            previous_was_dot = ch == (unsigned char)'.';
        } else {
            const rpr_bool domain_char =
                (ch >= (unsigned char)'a' && ch <= (unsigned char)'z') ||
                (ch >= (unsigned char)'A' && ch <= (unsigned char)'Z') ||
                (ch >= (unsigned char)'0' && ch <= (unsigned char)'9') ||
                ch == (unsigned char)'.' || ch == (unsigned char)'-';
            if (!domain_char || (ch == (unsigned char)'.' &&
                (index == at_index + UINT64_C(1) || previous_was_dot)) ||
                (ch == (unsigned char)'-' &&
                (index == at_index + UINT64_C(1) || previous_was_dot))) {
                return rpr_make_status(RPR_ERR_INVALID_FORMAT, "email domain contains an unsupported character");
            }
            if (ch == (unsigned char)'.') {
                domain_has_dot = true;
            }
            previous_was_dot = ch == (unsigned char)'.' || ch == (unsigned char)'-';
        }

        if (ch >= (unsigned char)'A' && ch <= (unsigned char)'Z') {
            ch = (unsigned char)(ch + (unsigned char)('a' - 'A'));
        }
        output_buffer[index] = (char)ch;
    }

    if (at_index == no_at || !domain_has_dot || previous_was_dot ||
        output_buffer[at_index - UINT64_C(1)] == '.' ||
        output_buffer[raw_email.len - UINT64_C(1)] == '-') {
        return rpr_make_status(RPR_ERR_INVALID_FORMAT, "email must contain a valid dotted domain");
    }

    output_buffer[raw_email.len] = '\0';
    normalized_email->data = output_buffer;
    normalized_email->len = raw_email.len;
    return rpr_ok_status();
}

rpr_bool rpr_is_valid_uuid_shape(rpr_str raw_id) {
    if (!rpr_str_is_valid(raw_id) || raw_id.data == NULL || raw_id.len != UINT64_C(36)) {
        return false;
    }

    for (rpr_u64 index = UINT64_C(0); index < raw_id.len; ++index) {
        const unsigned char ch = (unsigned char)raw_id.data[index];
        const rpr_bool dash_position =
            index == UINT64_C(8) || index == UINT64_C(13) ||
            index == UINT64_C(18) || index == UINT64_C(23);
        const rpr_bool is_hex =
            (ch >= (unsigned char)'0' && ch <= (unsigned char)'9') ||
            (ch >= (unsigned char)'a' && ch <= (unsigned char)'f') ||
            (ch >= (unsigned char)'A' && ch <= (unsigned char)'F');

        if (dash_position) {
            if (ch != (unsigned char)'-') {
                return false;
            }
        } else if (!is_hex) {
            return false;
        }
    }
    return true;
}

rpr_status rpr_require_tenant_access(
    rpr_str actor_tenant,
    rpr_str resource_tenant,
    rpr_bool is_super_admin
) {
    if (is_super_admin) {
        return rpr_ok_status();
    }
    if (!rpr_str_is_valid(actor_tenant) || !rpr_str_is_valid(resource_tenant) ||
        actor_tenant.len == UINT64_C(0) || resource_tenant.len == UINT64_C(0)) {
        return rpr_make_status(RPR_ERR_TENANT_DENIED, "tenant context is required");
    }
    if (!rpr_str_equal(actor_tenant, resource_tenant)) {
        return rpr_make_status(RPR_ERR_TENANT_DENIED, "tenant access denied");
    }
    return rpr_ok_status();
}

rpr_bool rpr_is_session_active(const rpr_session *session, rpr_i64 now_epoch) {
    if (session == NULL || session->revoked ||
        !rpr_str_is_valid(session->id) ||
        !rpr_str_is_valid(session->user_id) ||
        !rpr_str_is_valid(session->tenant_id)) {
        return false;
    }
    return session->created_at <= now_epoch &&
        session->expires_at > now_epoch &&
        session->expires_at > session->created_at;
}

rpr_status rpr_i64_add_checked(rpr_i64 left, rpr_i64 right, rpr_i64 *out_value) {
    if (out_value == NULL) {
        return rpr_make_status(RPR_ERR_INVALID_ARGUMENT, "addition output is required");
    }
    if ((right > 0 && left > INT64_MAX - right) ||
        (right < 0 && left < INT64_MIN - right)) {
        return rpr_make_status(RPR_ERR_OVERFLOW, "signed integer overflow in addition");
    }
    *out_value = left + right;
    return rpr_ok_status();
}

rpr_status rpr_i64_mul_checked(rpr_i64 left, rpr_i64 right, rpr_i64 *out_value) {
    if (out_value == NULL) {
        return rpr_make_status(RPR_ERR_INVALID_ARGUMENT, "multiplication output is required");
    }
    if (left == 0 || right == 0) {
        *out_value = 0;
        return rpr_ok_status();
    }

    if ((left > 0 && right > 0 && left > INT64_MAX / right) ||
        (left > 0 && right < 0 && right < INT64_MIN / left) ||
        (left < 0 && right > 0 && left < INT64_MIN / right) ||
        (left < 0 && right < 0 && right < INT64_MAX / left)) {
        return rpr_make_status(RPR_ERR_OVERFLOW, "signed integer overflow in multiplication");
    }

    *out_value = left * right;
    return rpr_ok_status();
}

rpr_status rpr_i64_floor_div_checked(rpr_i64 numerator, rpr_i64 denominator, rpr_i64 *out_value) {
    rpr_i64 quotient;
    rpr_i64 remainder;

    if (out_value == NULL) {
        return rpr_make_status(RPR_ERR_INVALID_ARGUMENT, "division output is required");
    }
    if (denominator == 0) {
        return rpr_make_status(RPR_ERR_DIVISION_BY_ZERO, "division by zero");
    }
    if (numerator == INT64_MIN && denominator == -1) {
        return rpr_make_status(RPR_ERR_OVERFLOW, "signed integer overflow in division");
    }

    quotient = numerator / denominator;
    remainder = numerator % denominator;
    if (remainder != 0 && ((remainder < 0) != (denominator < 0))) {
        --quotient;
    }
    *out_value = quotient;
    return rpr_ok_status();
}

rpr_status rpr_calculate_prorated_amount(
    rpr_i64 monthly_cents,
    rpr_i64 used_days,
    rpr_i64 total_days,
    rpr_i64 *out_cents
) {
    rpr_i64 clamped_days;
    rpr_i64 numerator;
    rpr_status status;

    if (out_cents == NULL || total_days <= 0 || used_days < 0) {
        return rpr_make_status(RPR_ERR_INVALID_ARGUMENT, "proration requires valid output and non-negative days");
    }
    if (used_days == 0) {
        *out_cents = 0;
        return rpr_ok_status();
    }
    clamped_days = used_days > total_days ? total_days : used_days;
    status = rpr_i64_mul_checked(monthly_cents, clamped_days, &numerator);
    if (status.code != RPR_OK) {
        return status;
    }
    return rpr_i64_floor_div_checked(numerator, total_days, out_cents);
}

rpr_status rpr_calculate_invoice_totals(
    const rpr_line_item *items,
    rpr_u64 count,
    rpr_i64 discount_pct,
    rpr_i64 tax_bps,
    rpr_invoice_totals *out_totals
) {
    rpr_invoice_totals totals = {0};
    rpr_i64 discount_multiplier;
    rpr_i64 intermediate;
    rpr_status status;

    if (out_totals == NULL ||
        count > (rpr_u64)(SIZE_MAX / sizeof(*items)) ||
        (count > UINT64_C(0) && items == NULL) || tax_bps < 0) {
        return rpr_make_status(RPR_ERR_INVALID_ARGUMENT, "invoice arguments are invalid");
    }
    if (discount_pct < 0) {
        discount_pct = 0;
    } else if (discount_pct > 100) {
        discount_pct = 100;
    }

    for (rpr_u64 index = UINT64_C(0); index < count; ++index) {
        rpr_i64 line_total;
        if (!rpr_str_is_valid(items[index].sku) ||
            items[index].qty < 0 || items[index].unit_cents < 0) {
            return rpr_make_status(RPR_ERR_INVALID_ARGUMENT, "invoice line item is invalid");
        }
        status = rpr_i64_mul_checked(items[index].qty, items[index].unit_cents, &line_total);
        if (status.code != RPR_OK) {
            return status;
        }
        status = rpr_i64_add_checked(totals.subtotal_cents, line_total, &totals.subtotal_cents);
        if (status.code != RPR_OK) {
            return status;
        }
    }

    status = rpr_i64_mul_checked(totals.subtotal_cents, discount_pct, &intermediate);
    if (status.code != RPR_OK) {
        return status;
    }
    status = rpr_i64_floor_div_checked(intermediate, INT64_C(100), &totals.discount_cents);
    if (status.code != RPR_OK) {
        return status;
    }
    status = rpr_i64_add_checked(
        totals.subtotal_cents,
        -totals.discount_cents,
        &totals.taxable_cents
    );
    if (status.code != RPR_OK) {
        return status;
    }

    discount_multiplier = tax_bps;
    status = rpr_i64_mul_checked(totals.taxable_cents, discount_multiplier, &intermediate);
    if (status.code != RPR_OK) {
        return status;
    }
    status = rpr_i64_floor_div_checked(intermediate, INT64_C(10000), &totals.tax_cents);
    if (status.code != RPR_OK) {
        return status;
    }
    status = rpr_i64_add_checked(
        totals.taxable_cents,
        totals.tax_cents,
        &totals.total_cents
    );
    if (status.code != RPR_OK) {
        return status;
    }

    *out_totals = totals;
    return rpr_ok_status();
}

rpr_status rpr_dequeue_next_job(rpr_job_queue *queue, rpr_job *out_job) {
    rpr_u64 best_index = UINT64_C(0);

    if (queue == NULL || out_job == NULL ||
        (queue->count > UINT64_C(0) && queue->jobs == NULL) ||
        queue->count > queue->capacity ||
        queue->count > (rpr_u64)(SIZE_MAX / sizeof(*queue->jobs))) {
        return rpr_make_status(RPR_ERR_INVALID_ARGUMENT, "job queue is invalid");
    }
    if (queue->count == UINT64_C(0)) {
        return rpr_make_status(RPR_ERR_QUEUE_EMPTY, "job queue is empty");
    }

    for (rpr_u64 index = UINT64_C(1); index < queue->count; ++index) {
        if (queue->jobs[index].priority > queue->jobs[best_index].priority) {
            best_index = index;
        }
    }

    *out_job = queue->jobs[best_index];
    for (rpr_u64 index = best_index; index + UINT64_C(1) < queue->count; ++index) {
        queue->jobs[index] = queue->jobs[index + UINT64_C(1)];
    }
    --queue->count;
    return rpr_ok_status();
}

rpr_status rpr_mark_job_failed(
    rpr_job *job,
    rpr_str error_message,
    rpr_i64 now_epoch,
    rpr_i64 max_retries
) {
    if (job == NULL || !rpr_str_is_valid(error_message) ||
        job->attempts < 0 || max_retries < 0) {
        return rpr_make_status(RPR_ERR_INVALID_ARGUMENT, "job retry arguments are invalid");
    }
    if (job->attempts == INT64_MAX) {
        return rpr_make_status(RPR_ERR_OVERFLOW, "job attempt counter overflow");
    }

    ++job->attempts;
    job->updated_at = now_epoch;
    job->last_error = error_message;
    job->status = job->attempts >= max_retries
        ? RPR_JOB_STATUS_DEAD_LETTER
        : RPR_JOB_STATUS_RETRYING;
    return rpr_ok_status();
}

static rpr_status rpr_validate_str_array(const rpr_str *values, rpr_u64 count) {
    if (count > (rpr_u64)(SIZE_MAX / sizeof(*values)) ||
        (count > UINT64_C(0) && values == NULL)) {
        return rpr_make_status(RPR_ERR_INVALID_ARGUMENT, "string allowlist storage is missing");
    }
    for (rpr_u64 index = UINT64_C(0); index < count; ++index) {
        if (!rpr_str_is_valid(values[index])) {
            return rpr_make_status(RPR_ERR_INVALID_ARGUMENT, "string allowlist contains an invalid view");
        }
    }
    return rpr_ok_status();
}

static rpr_bool rpr_str_array_contains(const rpr_str *values, rpr_u64 count, rpr_str target) {
    for (rpr_u64 index = UINT64_C(0); index < count; ++index) {
        if (rpr_str_equal(values[index], target)) {
            return true;
        }
    }
    return false;
}

rpr_status rpr_is_feature_enabled(
    const rpr_feature_flag *flag,
    rpr_str tenant_id,
    rpr_str user_plan,
    rpr_bool *out_enabled
) {
    rpr_status status;

    if (flag == NULL || out_enabled == NULL ||
        !rpr_str_is_valid(tenant_id) || !rpr_str_is_valid(user_plan)) {
        return rpr_make_status(RPR_ERR_INVALID_ARGUMENT, "feature flag arguments are invalid");
    }
    *out_enabled = false;

    status = rpr_validate_str_array(flag->blocked_tenants, flag->blocked_tenant_count);
    if (status.code != RPR_OK) {
        return status;
    }
    status = rpr_validate_str_array(flag->allowed_tenants, flag->allowed_tenant_count);
    if (status.code != RPR_OK) {
        return status;
    }
    status = rpr_validate_str_array(flag->allowed_plans, flag->allowed_plan_count);
    if (status.code != RPR_OK) {
        return status;
    }

    if (!flag->enabled ||
        rpr_str_array_contains(flag->blocked_tenants, flag->blocked_tenant_count, tenant_id)) {
        return rpr_ok_status();
    }
    if (flag->allowed_tenant_count > UINT64_C(0) &&
        !rpr_str_array_contains(flag->allowed_tenants, flag->allowed_tenant_count, tenant_id)) {
        return rpr_ok_status();
    }
    if (flag->allowed_plan_count > UINT64_C(0) &&
        !rpr_str_array_contains(flag->allowed_plans, flag->allowed_plan_count, user_plan)) {
        return rpr_ok_status();
    }

    *out_enabled = true;
    return rpr_ok_status();
}

rpr_bool rpr_is_maintenance_active(const rpr_maintenance_window *window, rpr_i64 now_epoch) {
    if (window == NULL || !window->enabled || window->end_at <= window->start_at) {
        return false;
    }
    return window->start_at <= now_epoch && now_epoch < window->end_at;
}

rpr_status rpr_webhook_subscription_accepts_event(
    const rpr_webhook_subscription *subscription,
    rpr_str event_name,
    rpr_bool *out_accepts
) {
    rpr_status status;

    if (subscription == NULL || out_accepts == NULL ||
        !rpr_str_is_valid(event_name) || !rpr_str_is_valid(subscription->url)) {
        return rpr_make_status(RPR_ERR_INVALID_ARGUMENT, "webhook subscription arguments are invalid");
    }
    *out_accepts = false;
    status = rpr_validate_str_array(subscription->events, subscription->event_count);
    if (status.code != RPR_OK) {
        return status;
    }
    if (!subscription->active || event_name.len == UINT64_C(0)) {
        return rpr_ok_status();
    }

    *out_accepts = rpr_str_array_contains(
        subscription->events,
        subscription->event_count,
        event_name
    );
    return rpr_ok_status();
}
