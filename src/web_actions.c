#include "reaper/web_actions.h"

#include <math.h>
#include <string.h>

#define WEB_ACTION_EVENT_BITS \
    (REAPER_WEB_ACTION_EVENT_BIT(REAPER_WEB_EVENT_CLICK) | \
     REAPER_WEB_ACTION_EVENT_BIT(REAPER_WEB_EVENT_INPUT) | \
     REAPER_WEB_ACTION_EVENT_BIT(REAPER_WEB_EVENT_CHANGE) | \
     REAPER_WEB_ACTION_EVENT_BIT(REAPER_WEB_EVENT_SUBMIT) | \
     REAPER_WEB_ACTION_EVENT_BIT(REAPER_WEB_EVENT_FOCUS) | \
     REAPER_WEB_ACTION_EVENT_BIT(REAPER_WEB_EVENT_BLUR) | \
     REAPER_WEB_ACTION_EVENT_BIT(REAPER_WEB_EVENT_KEY_DOWN) | \
     REAPER_WEB_ACTION_EVENT_BIT(REAPER_WEB_EVENT_KEY_UP) | \
     REAPER_WEB_ACTION_EVENT_BIT(REAPER_WEB_EVENT_POINTER_DOWN) | \
     REAPER_WEB_ACTION_EVENT_BIT(REAPER_WEB_EVENT_POINTER_UP) | \
     REAPER_WEB_ACTION_EVENT_BIT(REAPER_WEB_EVENT_POINTER_MOVE))

static void set_error(
    ReaperWebActionError *error_out,
    ReaperWebActionStatus status,
    size_t entry_index,
    uint32_t handler_id
) {
    if (error_out != NULL) {
        error_out->status = status;
        error_out->entry_index = entry_index;
        error_out->handler_id = handler_id;
    }
}

static int event_kind_valid(uint16_t kind) {
    return kind >= REAPER_WEB_EVENT_CLICK && kind <= REAPER_WEB_EVENT_POINTER_MOVE;
}

static int payload_kind_valid(uint16_t kind) {
    return kind <= REAPER_WEB_PAYLOAD_BYTES;
}

static int utf8_valid(const uint8_t *bytes, size_t length) {
    size_t index = 0u;

    while (index < length) {
        uint8_t first = bytes[index];
        size_t continuation_count;
        uint32_t codepoint;

        if (first <= 0x7fu) {
            index += 1u;
            continue;
        }
        if (first >= 0xc2u && first <= 0xdfu) {
            continuation_count = 1u;
            codepoint = (uint32_t)(first & 0x1fu);
        } else if (first >= 0xe0u && first <= 0xefu) {
            continuation_count = 2u;
            codepoint = (uint32_t)(first & 0x0fu);
        } else if (first >= 0xf0u && first <= 0xf4u) {
            continuation_count = 3u;
            codepoint = (uint32_t)(first & 0x07u);
        } else {
            return 0;
        }

        if (continuation_count > length - index - 1u) {
            return 0;
        }
        for (size_t offset = 1u; offset <= continuation_count; ++offset) {
            uint8_t next = bytes[index + offset];
            if ((next & 0xc0u) != 0x80u) {
                return 0;
            }
            codepoint = (codepoint << 6u) | (uint32_t)(next & 0x3fu);
        }

        if ((continuation_count == 1u && codepoint < 0x80u) ||
            (continuation_count == 2u && codepoint < 0x800u) ||
            (continuation_count == 3u && codepoint < 0x10000u) ||
            (codepoint >= 0xd800u && codepoint <= 0xdfffu) ||
            codepoint > 0x10ffffu) {
            return 0;
        }
        index += continuation_count + 1u;
    }
    return 1;
}

static int event_payload_valid(const ReaperWebEvent *event) {
    double number;

    if (event == NULL || event->sequence == 0u || event->node_id == 0u ||
        event->handler_id == 0u || !event_kind_valid(event->event_kind) ||
        !payload_kind_valid(event->payload_kind) ||
        event->payload_size > REAPER_WEB_ACTION_MAX_EXTERNAL_PAYLOAD_BYTES) {
        return 0;
    }

    switch (event->payload_kind) {
        case REAPER_WEB_PAYLOAD_NONE:
            return event->payload_size == 0u && event->payload_handle == 0u;
        case REAPER_WEB_PAYLOAD_BOOLEAN:
            return event->payload_size == 1u && event->payload_handle == 0u &&
                   event->payload[0] <= 1u;
        case REAPER_WEB_PAYLOAD_I64:
            return event->payload_size == sizeof(int64_t) && event->payload_handle == 0u;
        case REAPER_WEB_PAYLOAD_F64:
            if (event->payload_size != sizeof(double) || event->payload_handle != 0u) {
                return 0;
            }
            memcpy(&number, event->payload, sizeof(number));
            return isfinite(number) != 0;
        case REAPER_WEB_PAYLOAD_TEXT:
            if (event->payload_size <= REAPER_WEB_EVENT_PAYLOAD_CAPACITY) {
                return event->payload_handle == 0u &&
                    utf8_valid(event->payload, event->payload_size);
            }
            return event->payload_handle != 0u;
        case REAPER_WEB_PAYLOAD_BYTES:
            if (event->payload_size <= REAPER_WEB_EVENT_PAYLOAD_CAPACITY) {
                return event->payload_handle == 0u;
            }
            return event->payload_handle != 0u;
        default:
            return 0;
    }
}

static ReaperWebActionStatus validate_entry(
    const ReaperWebActionEntry *entry,
    size_t index,
    ReaperWebActionError *error_out
) {
    if (entry->handler_id == 0u || entry->event_mask == 0u ||
        (entry->event_mask & ~WEB_ACTION_EVENT_BITS) != 0u ||
        !payload_kind_valid(entry->payload_kind) || entry->reserved != 0u ||
        (entry->required_capabilities & ~REAPER_WEB_CAPABILITY_ALL) != 0u ||
        entry->invoke == NULL) {
        set_error(error_out, REAPER_WEB_ACTION_INVALID_ENTRY, index, entry->handler_id);
        return REAPER_WEB_ACTION_INVALID_ENTRY;
    }
    return REAPER_WEB_ACTION_OK;
}

ReaperWebActionStatus reaper_web_action_table_validate(
    const ReaperWebActionTable *table,
    ReaperWebActionError *error_out
) {
    if (table == NULL) {
        set_error(error_out, REAPER_WEB_ACTION_INVALID_ARGUMENT, 0u, 0u);
        return REAPER_WEB_ACTION_INVALID_ARGUMENT;
    }
    if (table->abi_version != REAPER_WEB_ACTION_ABI_VERSION) {
        set_error(error_out, REAPER_WEB_ACTION_UNSUPPORTED_ABI, 0u, 0u);
        return REAPER_WEB_ACTION_UNSUPPORTED_ABI;
    }
    if (table->entry_count > REAPER_WEB_ACTION_MAX_HANDLERS) {
        set_error(error_out, REAPER_WEB_ACTION_TABLE_LIMIT, 0u, 0u);
        return REAPER_WEB_ACTION_TABLE_LIMIT;
    }
    if (table->entry_count != 0u && table->entries == NULL) {
        set_error(error_out, REAPER_WEB_ACTION_INVALID_ARGUMENT, 0u, 0u);
        return REAPER_WEB_ACTION_INVALID_ARGUMENT;
    }

    for (size_t index = 0u; index < table->entry_count; ++index) {
        const ReaperWebActionEntry *entry = &table->entries[index];
        ReaperWebActionStatus status = validate_entry(entry, index, error_out);
        if (status != REAPER_WEB_ACTION_OK) {
            return status;
        }
        if (index != 0u) {
            uint32_t previous_id = table->entries[index - 1u].handler_id;
            if (entry->handler_id == previous_id) {
                set_error(error_out, REAPER_WEB_ACTION_DUPLICATE_HANDLER,
                          index, entry->handler_id);
                return REAPER_WEB_ACTION_DUPLICATE_HANDLER;
            }
            if (entry->handler_id < previous_id) {
                set_error(error_out, REAPER_WEB_ACTION_INVALID_ENTRY,
                          index, entry->handler_id);
                return REAPER_WEB_ACTION_INVALID_ENTRY;
            }
        }
    }

    set_error(error_out, REAPER_WEB_ACTION_OK, 0u, 0u);
    return REAPER_WEB_ACTION_OK;
}

ReaperWebActionStatus reaper_web_action_runtime_init(
    ReaperWebActionRuntime *runtime,
    const ReaperWebActionTable *table,
    uint64_t granted_capabilities,
    ReaperWebActionError *error_out
) {
    ReaperWebActionStatus status;

    if (runtime == NULL) {
        set_error(error_out, REAPER_WEB_ACTION_INVALID_ARGUMENT, 0u, 0u);
        return REAPER_WEB_ACTION_INVALID_ARGUMENT;
    }
    if ((granted_capabilities & ~REAPER_WEB_CAPABILITY_ALL) != 0u) {
        set_error(error_out, REAPER_WEB_ACTION_INVALID_ARGUMENT, 0u, 0u);
        return REAPER_WEB_ACTION_INVALID_ARGUMENT;
    }

    status = reaper_web_action_table_validate(table, error_out);
    if (status != REAPER_WEB_ACTION_OK) {
        return status;
    }

    runtime->table = table;
    runtime->granted_capabilities = granted_capabilities;
    runtime->abi_version = REAPER_WEB_ACTION_ABI_VERSION;
    set_error(error_out, REAPER_WEB_ACTION_OK, 0u, 0u);
    return REAPER_WEB_ACTION_OK;
}

ReaperWebActionStatus reaper_web_action_runtime_set_capabilities(
    ReaperWebActionRuntime *runtime,
    uint64_t granted_capabilities
) {
    if (runtime == NULL || runtime->abi_version != REAPER_WEB_ACTION_ABI_VERSION ||
        runtime->table == NULL ||
        (granted_capabilities & ~REAPER_WEB_CAPABILITY_ALL) != 0u) {
        return REAPER_WEB_ACTION_INVALID_ARGUMENT;
    }
    runtime->granted_capabilities = granted_capabilities;
    return REAPER_WEB_ACTION_OK;
}

static const ReaperWebActionEntry *find_entry(
    const ReaperWebActionTable *table,
    uint32_t handler_id
) {
    size_t low = 0u;
    size_t high = table->entry_count;

    while (low < high) {
        size_t middle = low + (high - low) / 2u;
        uint32_t candidate = table->entries[middle].handler_id;
        if (candidate < handler_id) {
            low = middle + 1u;
        } else if (candidate > handler_id) {
            high = middle;
        } else {
            return &table->entries[middle];
        }
    }
    return NULL;
}

ReaperWebActionStatus reaper_web_action_dispatch(
    ReaperWebActionRuntime *runtime,
    const ReaperWebEvent *event,
    ReaperWebActionError *error_out
) {
    const ReaperWebActionEntry *entry;
    uint32_t event_bit;

    if (runtime == NULL || runtime->abi_version != REAPER_WEB_ACTION_ABI_VERSION ||
        runtime->table == NULL || event == NULL) {
        set_error(error_out, REAPER_WEB_ACTION_INVALID_ARGUMENT, 0u,
                  event != NULL ? event->handler_id : 0u);
        return REAPER_WEB_ACTION_INVALID_ARGUMENT;
    }
    if (!event_payload_valid(event)) {
        set_error(error_out, REAPER_WEB_ACTION_INVALID_EVENT, 0u, event->handler_id);
        return REAPER_WEB_ACTION_INVALID_EVENT;
    }

    entry = find_entry(runtime->table, event->handler_id);
    if (entry == NULL) {
        set_error(error_out, REAPER_WEB_ACTION_HANDLER_NOT_FOUND, 0u, event->handler_id);
        return REAPER_WEB_ACTION_HANDLER_NOT_FOUND;
    }

    event_bit = REAPER_WEB_ACTION_EVENT_BIT(event->event_kind);
    if ((entry->event_mask & event_bit) == 0u) {
        set_error(error_out, REAPER_WEB_ACTION_EVENT_NOT_ALLOWED, 0u, event->handler_id);
        return REAPER_WEB_ACTION_EVENT_NOT_ALLOWED;
    }
    if (entry->payload_kind != event->payload_kind) {
        set_error(error_out, REAPER_WEB_ACTION_PAYLOAD_MISMATCH, 0u, event->handler_id);
        return REAPER_WEB_ACTION_PAYLOAD_MISMATCH;
    }
    if ((entry->required_capabilities & ~runtime->granted_capabilities) != 0u) {
        set_error(error_out, REAPER_WEB_ACTION_CAPABILITY_DENIED, 0u, event->handler_id);
        return REAPER_WEB_ACTION_CAPABILITY_DENIED;
    }
    if (entry->invoke(entry->context, event) == 0) {
        set_error(error_out, REAPER_WEB_ACTION_HANDLER_FAILED, 0u, event->handler_id);
        return REAPER_WEB_ACTION_HANDLER_FAILED;
    }

    set_error(error_out, REAPER_WEB_ACTION_OK, 0u, event->handler_id);
    return REAPER_WEB_ACTION_OK;
}
