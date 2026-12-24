#include "layout_contract.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#define PL_LAYOUT_KNOWN_TYPE_FLAGS ((uint32_t)PL_LAYOUT_TYPE_PACKED)
#define PL_LAYOUT_KNOWN_FIELD_FLAGS ((uint32_t)PL_LAYOUT_FIELD_BITFIELD)

static int is_power_of_two_u32(uint32_t value) {
    return value != 0u && (value & (value - 1u)) == 0u;
}

static int add_u64(uint64_t left, uint64_t right, uint64_t *out) {
    if (out == NULL || right > UINT64_MAX - left) return 0;
    *out = left + right;
    return 1;
}

static int multiply_u64(uint64_t left, uint64_t right, uint64_t *out) {
    if (out == NULL || (left != 0u && right > UINT64_MAX / left)) return 0;
    *out = left * right;
    return 1;
}

static int align_up_u64(uint64_t value, uint32_t alignment, uint64_t *out) {
    uint64_t mask;
    if (out == NULL || !is_power_of_two_u32(alignment)) return 0;
    mask = (uint64_t)alignment - 1u;
    if (value > UINT64_MAX - mask) return 0;
    *out = (value + mask) & ~mask;
    return 1;
}

void pl_layout_error_init(pl_layout_error_v1 *error) {
    if (error == NULL) return;
    memset(error, 0, sizeof(*error));
    error->struct_size = (uint32_t)sizeof(*error);
    error->abi_version = PL_LAYOUT_ABI_VERSION;
    error->field_index = UINT32_MAX;
}

static pl_layout_status fail(pl_layout_error_v1 *error,
                             pl_layout_status status,
                             uint32_t field_index,
                             const char *message) {
    if (error != NULL) {
        error->status = (uint32_t)status;
        error->field_index = field_index;
        (void)snprintf(error->message, sizeof(error->message), "%s", message);
    }
    return status;
}

static pl_layout_status validate_field(const pl_layout_field_v1 *field,
                                       uint32_t index,
                                       pl_layout_error_v1 *error) {
    const char *terminator;
    if (field->struct_size != (uint32_t)sizeof(*field) ||
        field->abi_version != PL_LAYOUT_ABI_VERSION)
        return fail(error, PL_LAYOUT_UNSUPPORTED_ABI, index,
                    "unsupported field descriptor ABI");
    terminator = (const char *)memchr(field->name, '\0', sizeof(field->name));
    if (terminator == NULL || terminator == field->name ||
        field->size == 0u || !is_power_of_two_u32(field->alignment) ||
        (field->flags & ~PL_LAYOUT_KNOWN_FIELD_FLAGS) != 0u ||
        field->reserved != 0u)
        return fail(error, PL_LAYOUT_INVALID_FIELD, index,
                    "invalid field descriptor");
    if ((field->flags & PL_LAYOUT_FIELD_BITFIELD) != 0u) {
        uint64_t storage_width;
        uint64_t bit_end;
        if (field->size > UINT64_MAX / 8u)
            return fail(error, PL_LAYOUT_INVALID_BITFIELD, index,
                        "bitfield storage width overflows");
        storage_width = field->size * 8u;
        if (storage_width > 64u || field->storage_bits != storage_width ||
            field->bit_width == 0u ||
            !add_u64(field->bit_offset, field->bit_width, &bit_end) ||
            bit_end > field->storage_bits ||
            field->bit_width > field->storage_bits)
            return fail(error, PL_LAYOUT_INVALID_BITFIELD, index,
                        "invalid bitfield storage or bit range");
    } else if (field->bit_offset != 0u || field->bit_width != 0u ||
               field->storage_bits != 0u) {
        return fail(error, PL_LAYOUT_INVALID_FIELD, index,
                    "non-bitfield carries bitfield metadata");
    }
    if ((field->size % field->alignment) != 0u)
        return fail(error, PL_LAYOUT_INVALID_FIELD, index,
                    "field size is not a multiple of its alignment");
    return PL_LAYOUT_OK;
}

static int ranges_overlap(uint64_t left_start, uint64_t left_end,
                          uint64_t right_start, uint64_t right_end) {
    return left_start < right_end && right_start < left_end;
}

static pl_layout_status validate_aggregate(const pl_layout_type_v1 *type,
                                           pl_layout_error_v1 *error) {
    uint32_t index;
    uint32_t aggregate_alignment = 1u;
    uint64_t maximum_end = 0u;
    uint64_t expected_size;
    int packed = (type->flags & PL_LAYOUT_TYPE_PACKED) != 0u;

    if (type->field_count == 0u || type->field_count > PL_LAYOUT_MAX_FIELDS ||
        type->fields == NULL || type->element_size != 0u ||
        type->element_count != 0u || type->element_alignment != 0u)
        return fail(error, PL_LAYOUT_INVALID_TYPE, UINT32_MAX,
                    "aggregate requires a bounded non-empty field array");

    for (index = 0u; index < type->field_count; ++index) {
        const pl_layout_field_v1 *field = &type->fields[index];
        uint64_t end;
        uint32_t previous;
        pl_layout_status status = validate_field(field, index, error);
        if (status != PL_LAYOUT_OK) return status;

        if (type->kind == PL_LAYOUT_UNION && field->offset != 0u)
            return fail(error, PL_LAYOUT_INVALID_LAYOUT, index,
                        "union fields must start at offset zero");
        if (type->kind == PL_LAYOUT_STRUCT && !packed &&
            (field->offset % field->alignment) != 0u)
            return fail(error, PL_LAYOUT_MISALIGNED, index,
                        "field offset violates its alignment");
        if (!add_u64(field->offset, field->size, &end))
            return fail(error, PL_LAYOUT_OVERFLOW, index,
                        "field end overflows uint64");
        if (end > type->size)
            return fail(error, PL_LAYOUT_OUT_OF_BOUNDS, index,
                        "field extends beyond aggregate size");
        if (end > maximum_end) maximum_end = end;
        if (field->alignment > aggregate_alignment)
            aggregate_alignment = field->alignment;

        for (previous = 0u; previous < index; ++previous) {
            const pl_layout_field_v1 *other = &type->fields[previous];
            uint64_t other_end;
            if (strcmp(field->name, other->name) == 0)
                return fail(error, PL_LAYOUT_INVALID_FIELD, index,
                            "field names must be unique");
            if (type->kind == PL_LAYOUT_UNION) continue;
            if (!add_u64(other->offset, other->size, &other_end))
                return fail(error, PL_LAYOUT_OVERFLOW, previous,
                            "previous field end overflows uint64");
            if (ranges_overlap(field->offset, end, other->offset, other_end)) {
                int same_storage =
                    (field->flags & PL_LAYOUT_FIELD_BITFIELD) != 0u &&
                    (other->flags & PL_LAYOUT_FIELD_BITFIELD) != 0u &&
                    field->offset == other->offset &&
                    field->size == other->size &&
                    field->storage_bits == other->storage_bits;
                uint64_t field_bit_end =
                    (uint64_t)field->bit_offset + field->bit_width;
                uint64_t other_bit_end =
                    (uint64_t)other->bit_offset + other->bit_width;
                if (!same_storage ||
                    ranges_overlap(field->bit_offset, field_bit_end,
                                   other->bit_offset, other_bit_end))
                    return fail(error, PL_LAYOUT_OVERLAP, index,
                                "struct fields or bit ranges overlap");
            }
        }
    }

    if (packed) {
        if (type->alignment != 1u)
            return fail(error, PL_LAYOUT_INVALID_LAYOUT, UINT32_MAX,
                        "packed aggregate alignment must be one");
        aggregate_alignment = 1u;
    } else if (type->alignment < aggregate_alignment ||
               (type->alignment % aggregate_alignment) != 0u) {
        return fail(error, PL_LAYOUT_INVALID_LAYOUT, UINT32_MAX,
                    "aggregate alignment is smaller than or incompatible with its fields");
    }
    if (!align_up_u64(maximum_end, type->alignment, &expected_size))
        return fail(error, PL_LAYOUT_OVERFLOW, UINT32_MAX,
                    "aggregate size rounding overflows");
    if (type->size != expected_size)
        return fail(error, PL_LAYOUT_INVALID_LAYOUT, UINT32_MAX,
                    "aggregate size does not match its fields and padding");
    return PL_LAYOUT_OK;
}

static pl_layout_status validate_type(const pl_layout_type_v1 *type,
                                      pl_layout_error_v1 *error) {
    uint64_t expected_size;
    if (type->struct_size != (uint32_t)sizeof(*type) ||
        type->abi_version != PL_LAYOUT_ABI_VERSION)
        return fail(error, PL_LAYOUT_UNSUPPORTED_ABI, UINT32_MAX,
                    "unsupported type descriptor ABI");
    if (type->size == 0u || !is_power_of_two_u32(type->alignment) ||
        (type->flags & ~PL_LAYOUT_KNOWN_TYPE_FLAGS) != 0u ||
        type->reserved != 0u)
        return fail(error, PL_LAYOUT_INVALID_TYPE, UINT32_MAX,
                    "invalid type descriptor");

    switch ((pl_layout_kind)type->kind) {
        case PL_LAYOUT_SCALAR:
            if (type->flags != 0u || type->field_count != 0u ||
                type->fields != NULL || type->element_size != 0u ||
                type->element_count != 0u || type->element_alignment != 0u ||
                (type->size % type->alignment) != 0u)
                return fail(error, PL_LAYOUT_INVALID_TYPE, UINT32_MAX,
                            "invalid scalar size or metadata");
            return PL_LAYOUT_OK;

        case PL_LAYOUT_ARRAY:
            if (type->flags != 0u || type->field_count != 0u ||
                type->fields != NULL || type->element_size == 0u ||
                type->element_count == 0u ||
                !is_power_of_two_u32(type->element_alignment) ||
                type->element_alignment != type->alignment ||
                (type->element_size % type->element_alignment) != 0u)
                return fail(error, PL_LAYOUT_INVALID_TYPE, UINT32_MAX,
                            "invalid array element contract");
            if (!multiply_u64(type->element_size, type->element_count,
                              &expected_size))
                return fail(error, PL_LAYOUT_OVERFLOW, UINT32_MAX,
                            "array size multiplication overflows");
            if (type->size != expected_size)
                return fail(error, PL_LAYOUT_INVALID_LAYOUT, UINT32_MAX,
                            "array size does not equal count times element size");
            return PL_LAYOUT_OK;

        case PL_LAYOUT_STRUCT:
        case PL_LAYOUT_UNION:
            return validate_aggregate(type, error);

        default:
            return fail(error, PL_LAYOUT_INVALID_TYPE, UINT32_MAX,
                        "unknown layout kind");
    }
}

pl_layout_status pl_layout_contract_validate(
    const pl_layout_type_v1 *type,
    pl_layout_error_v1 *error) {
    if (error != NULL &&
        (error->struct_size != (uint32_t)sizeof(*error) ||
         error->abi_version != PL_LAYOUT_ABI_VERSION))
        return PL_LAYOUT_INVALID_ARGUMENT;
    if (error != NULL) {
        error->status = PL_LAYOUT_OK;
        error->field_index = UINT32_MAX;
        error->message[0] = '\0';
    }
    if (type == NULL)
        return fail(error, PL_LAYOUT_INVALID_ARGUMENT, UINT32_MAX,
                    "type descriptor is null");
    return validate_type(type, error);
}

const char *pl_layout_status_string(pl_layout_status status) {
    static const char *const names[] = {
        "PYT-LAYOUT-0000",
        "PYT-LAYOUT-0001",
        "PYT-LAYOUT-0002",
        "PYT-LAYOUT-0003",
        "PYT-LAYOUT-0004",
        "PYT-LAYOUT-0005",
        "PYT-LAYOUT-0006",
        "PYT-LAYOUT-0007",
        "PYT-LAYOUT-0008",
        "PYT-LAYOUT-0009",
        "PYT-LAYOUT-0010"
    };
    return (unsigned)status < (sizeof(names) / sizeof(names[0]))
        ? names[(unsigned)status] : "PYT-LAYOUT-UNKNOWN";
}
