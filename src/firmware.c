#include "reaper/firmware.h"

#include <stdio.h>
#include <string.h>

#define REQUIRED_CAPABILITIES ( \
    REAPER_FIRMWARE_CAP_PROBE | REAPER_FIRMWARE_CAP_VERIFY_IMAGE | \
    REAPER_FIRMWARE_CAP_BOOTLOADER | REAPER_FIRMWARE_CAP_FLASH_READ | \
    REAPER_FIRMWARE_CAP_FLASH_ERASE | REAPER_FIRMWARE_CAP_FLASH_WRITE | \
    REAPER_FIRMWARE_CAP_RESET)

static size_t bounded_length(const char *value, size_t capacity) {
    size_t length = 0;
    if (value == NULL) return 0;
    while (length < capacity && value[length] != '\0') ++length;
    return length;
}

static int text_present(const char *value, size_t capacity) {
    size_t length = bounded_length(value, capacity);
    return length > 0 && length < capacity;
}

static int buffers_overlap(
    const void *first, size_t first_size,
    const void *second, size_t second_size
) {
    uintptr_t first_start = (uintptr_t)first;
    uintptr_t second_start = (uintptr_t)second;
    uintptr_t first_length = (uintptr_t)first_size;
    uintptr_t second_length = (uintptr_t)second_size;

    if (first_size == 0 || second_size == 0) return 0;
    if ((size_t)first_length != first_size ||
        (size_t)second_length != second_size) return 1;
    if (first_length > UINTPTR_MAX - first_start ||
        second_length > UINTPTR_MAX - second_start) return 1;

    return first_start < second_start + second_length &&
           second_start < first_start + first_length;
}

static ReaperFirmwareStatus fail(
    ReaperFirmwareReport *report, ReaperFirmwareError *error,
    ReaperFirmwareStatus status, ReaperFirmwareStage stage,
    uint64_t address, size_t bytes_processed, const char *message
) {
    if (report != NULL) {
        report->status = status;
        report->stage = stage;
    }
    if (error != NULL) {
        error->status = status;
        error->stage = stage;
        error->address = address;
        error->bytes_processed = bytes_processed;
        (void)snprintf(error->message, sizeof error->message, "%s", message);
    }
    return status;
}

static int valid_header(uint32_t abi_version, uint32_t struct_size,
                        size_t expected_size) {
    return abi_version == REAPER_FIRMWARE_ABI_VERSION &&
           struct_size >= expected_size;
}

static ReaperFirmwareStatus validate_inputs(
    const ReaperFirmwareTarget *target,
    const ReaperFirmwareFlashRegion *region,
    const ReaperFirmwareImage *image,
    const ReaperFirmwareAdapter *adapter,
    const ReaperFirmwareRequest *request,
    ReaperFirmwareReport *report,
    ReaperFirmwareError *error
) {
    size_t i;
    int digest_nonzero = 0;

    if (target == NULL || region == NULL || image == NULL ||
        adapter == NULL || request == NULL) {
        return fail(report, error, REAPER_FIRMWARE_INVALID_ARGUMENT,
                    REAPER_FIRMWARE_STAGE_PREFLIGHT, 0, 0,
                    "target, region, image, adapter and request are required");
    }
    if (!valid_header(target->abi_version, target->struct_size, sizeof *target) ||
        !valid_header(region->abi_version, region->struct_size, sizeof *region) ||
        !valid_header(image->abi_version, image->struct_size, sizeof *image) ||
        !valid_header(adapter->abi_version, adapter->struct_size, sizeof *adapter) ||
        !valid_header(request->abi_version, request->struct_size, sizeof *request)) {
        return fail(report, error, REAPER_FIRMWARE_ABI_MISMATCH,
                    REAPER_FIRMWARE_STAGE_PREFLIGHT, 0, 0,
                    "one or more firmware ABI headers are incompatible");
    }
    if (!text_present(target->target_id, sizeof target->target_id) ||
        target->revision_min > target->revision_max) {
        return fail(report, error, REAPER_FIRMWARE_INVALID_TARGET,
                    REAPER_FIRMWARE_STAGE_PREFLIGHT, 0, 0,
                    "target identity or supported revision range is invalid");
    }
    if (region->size_bytes == 0 || region->erase_size_bytes == 0 ||
        region->write_size_bytes == 0 || region->max_transfer_bytes == 0 ||
        region->size_bytes > UINT64_MAX - region->base_address ||
        region->base_address % region->erase_size_bytes != 0 ||
        region->size_bytes % region->erase_size_bytes != 0 ||
        region->erase_size_bytes % region->write_size_bytes != 0 ||
        region->max_transfer_bytes < region->write_size_bytes ||
        region->max_transfer_bytes % region->write_size_bytes != 0) {
        return fail(report, error, REAPER_FIRMWARE_INVALID_REGION,
                    REAPER_FIRMWARE_STAGE_PREFLIGHT, region->base_address, 0,
                    "flash region geometry, alignment or address range is invalid");
    }
    if (image->data == NULL || image->size_bytes == 0 ||
        !text_present(image->target_id, sizeof image->target_id) ||
        !text_present(image->version, sizeof image->version) ||
        image->signature == NULL || image->signature_size == 0 ||
        image->load_address != region->base_address ||
        image->size_bytes > region->size_bytes ||
        image->size_bytes % region->erase_size_bytes != 0 ||
        image->size_bytes % region->write_size_bytes != 0 ||
        image->size_bytes > UINT64_MAX - image->load_address) {
        return fail(report, error, REAPER_FIRMWARE_INVALID_IMAGE,
                    REAPER_FIRMWARE_STAGE_PREFLIGHT, image->load_address, 0,
                    "image must be signed, target-qualified and erase/write aligned to the region base");
    }
    for (i = 0; i < sizeof image->sha256; ++i) {
        if (image->sha256[i] != 0U) digest_nonzero = 1;
    }
    if (!digest_nonzero) {
        return fail(report, error, REAPER_FIRMWARE_INVALID_IMAGE,
                    REAPER_FIRMWARE_STAGE_PREFLIGHT, image->load_address, 0,
                    "image SHA-256 metadata must not be empty");
    }
    if (adapter->inspect == NULL || adapter->verify_image == NULL ||
        adapter->enter_bootloader == NULL || adapter->read_flash == NULL ||
        adapter->erase_flash == NULL || adapter->write_flash == NULL ||
        adapter->reset_device == NULL) {
        return fail(report, error, REAPER_FIRMWARE_INVALID_ARGUMENT,
                    REAPER_FIRMWARE_STAGE_PREFLIGHT, 0, 0,
                    "all firmware adapter callbacks are required");
    }
    if ((request->granted_capabilities & REQUIRED_CAPABILITIES) !=
        REQUIRED_CAPABILITIES) {
        return fail(report, error, REAPER_FIRMWARE_CAPABILITY_DENIED,
                    REAPER_FIRMWARE_STAGE_PREFLIGHT, 0, 0,
                    "firmware update requires explicit probe, verify, bootloader, flash and reset grants");
    }
    if (request->backup_buffer == NULL ||
        request->backup_capacity < image->size_bytes ||
        request->scratch_buffer == NULL || request->chunk_size == 0 ||
        request->scratch_capacity < request->chunk_size ||
        request->chunk_size > region->max_transfer_bytes ||
        request->chunk_size % region->write_size_bytes != 0) {
        return fail(report, error, REAPER_FIRMWARE_BUFFER_TOO_SMALL,
                    REAPER_FIRMWARE_STAGE_PREFLIGHT, image->load_address, 0,
                    "caller-owned backup and scratch buffers do not satisfy image and transfer bounds");
    }
    if (buffers_overlap(image->data, image->size_bytes,
                        request->backup_buffer, image->size_bytes) ||
        buffers_overlap(image->data, image->size_bytes,
                        request->scratch_buffer, request->chunk_size) ||
        buffers_overlap(request->backup_buffer, image->size_bytes,
                        request->scratch_buffer, request->chunk_size)) {
        return fail(report, error, REAPER_FIRMWARE_INVALID_ARGUMENT,
                    REAPER_FIRMWARE_STAGE_PREFLIGHT, image->load_address, 0,
                    "image, backup and scratch buffers must not overlap");
    }
    return REAPER_FIRMWARE_OK;
}

static int read_chunks(const ReaperFirmwareAdapter *adapter, uint64_t address,
                       uint8_t *destination, size_t length, size_t chunk_size) {
    size_t offset = 0;
    while (offset < length) {
        size_t count = length - offset;
        if (count > chunk_size) count = chunk_size;
        if (!adapter->read_flash(adapter->context, address + (uint64_t)offset,
                                 destination + offset, count)) return 0;
        offset += count;
    }
    return 1;
}

static int write_chunks(const ReaperFirmwareAdapter *adapter, uint64_t address,
                        const uint8_t *source, size_t length, size_t chunk_size,
                        size_t *written) {
    size_t offset = 0;
    if (written != NULL) *written = 0;
    while (offset < length) {
        size_t count = length - offset;
        if (count > chunk_size) count = chunk_size;
        if (!adapter->write_flash(adapter->context,
                                  address + (uint64_t)offset,
                                  source + offset, count)) return 0;
        offset += count;
        if (written != NULL) *written = offset;
    }
    return 1;
}

static int compare_flash(
    const ReaperFirmwareAdapter *adapter, uint64_t address,
    const uint8_t *expected, size_t length, size_t chunk_size,
    uint8_t *scratch, size_t *matched
) {
    size_t offset = 0;
    if (matched != NULL) *matched = 0;
    while (offset < length) {
        size_t count = length - offset;
        if (count > chunk_size) count = chunk_size;
        if (!adapter->read_flash(adapter->context,
                                 address + (uint64_t)offset, scratch, count))
            return 0;
        if (memcmp(scratch, expected + offset, count) != 0) {
            if (matched != NULL) *matched = offset;
            return -1;
        }
        offset += count;
        if (matched != NULL) *matched = offset;
    }
    return 1;
}

static int restore_backup(
    const ReaperFirmwareAdapter *adapter,
    const ReaperFirmwareFlashRegion *region,
    const ReaperFirmwareRequest *request,
    size_t image_size,
    ReaperFirmwareReport *report
) {
    size_t written = 0;
    int compared;
    if (!adapter->erase_flash(adapter->context, region->base_address, image_size))
        return 0;
    if (!write_chunks(adapter, region->base_address, request->backup_buffer,
                      image_size, request->chunk_size, &written)) {
        if (report != NULL) report->rollback_bytes_written = written;
        return 0;
    }
    if (report != NULL) report->rollback_bytes_written = written;
    compared = compare_flash(adapter, region->base_address,
                             request->backup_buffer, image_size,
                             request->chunk_size, request->scratch_buffer, NULL);
    return compared == 1;
}

ReaperFirmwareStatus reaper_firmware_update(
    const ReaperFirmwareTarget *target,
    const ReaperFirmwareFlashRegion *region,
    const ReaperFirmwareImage *image,
    const ReaperFirmwareAdapter *adapter,
    const ReaperFirmwareRequest *request,
    ReaperFirmwareReport *report,
    ReaperFirmwareError *error
) {
    ReaperFirmwareDeviceInfo device;
    ReaperFirmwareStatus status;
    ReaperFirmwareStage failed_stage = REAPER_FIRMWARE_STAGE_NONE;
    const char *failure_message = "firmware update failed";
    uint64_t failure_address = 0;
    size_t failure_bytes = 0;
    size_t written = 0;
    int bootloader_entered = 0;

    if (report != NULL) {
        memset(report, 0, sizeof *report);
        report->abi_version = REAPER_FIRMWARE_ABI_VERSION;
        report->struct_size = (uint32_t)sizeof *report;
        report->status = REAPER_FIRMWARE_INVALID_ARGUMENT;
        report->stage = REAPER_FIRMWARE_STAGE_PREFLIGHT;
    }
    if (error != NULL) memset(error, 0, sizeof *error);

    status = validate_inputs(target, region, image, adapter, request, report, error);
    if (status != REAPER_FIRMWARE_OK) return status;
    if (report != NULL) report->backup_size = image->size_bytes;

    memset(&device, 0, sizeof device);
    device.abi_version = REAPER_FIRMWARE_ABI_VERSION;
    device.struct_size = (uint32_t)sizeof device;
    if (adapter->inspect(adapter->context, &device) == 0) {
        status = REAPER_FIRMWARE_ADAPTER_FAILURE;
        failed_stage = REAPER_FIRMWARE_STAGE_PROBE;
        failure_message = "device inspection adapter failed";
        goto fail_before_erase;
    }
    if (!valid_header(device.abi_version, device.struct_size, sizeof device)) {
        status = REAPER_FIRMWARE_ABI_MISMATCH;
        failed_stage = REAPER_FIRMWARE_STAGE_PROBE;
        failure_message = "device adapter returned an incompatible identity record";
        goto fail_before_erase;
    }
    if (!text_present(device.target_id, sizeof device.target_id) ||
        device.vendor_id != target->vendor_id ||
        device.product_id != target->product_id ||
        device.revision < target->revision_min ||
        device.revision > target->revision_max ||
        strcmp(device.target_id, target->target_id) != 0 ||
        strcmp(image->target_id, target->target_id) != 0) {
        status = REAPER_FIRMWARE_TARGET_MISMATCH;
        failed_stage = REAPER_FIRMWARE_STAGE_PROBE;
        failure_message = "connected device or image does not match the declared target profile";
        goto fail_before_erase;
    }
    if (adapter->verify_image(adapter->context, image) == 0) {
        status = REAPER_FIRMWARE_SIGNATURE_REJECTED;
        failed_stage = REAPER_FIRMWARE_STAGE_SIGNATURE;
        failure_message = "image digest or signature was rejected by the trusted verifier";
        goto fail_before_erase;
    }

    bootloader_entered = 1;
    if (adapter->enter_bootloader(adapter->context) == 0) {
        status = REAPER_FIRMWARE_ADAPTER_FAILURE;
        failed_stage = REAPER_FIRMWARE_STAGE_BOOTLOADER;
        failure_message = "device bootloader transition failed";
        goto finish_failure;
    }
    if (!read_chunks(adapter, region->base_address, request->backup_buffer,
                     image->size_bytes, request->chunk_size)) {
        status = REAPER_FIRMWARE_ADAPTER_FAILURE;
        failed_stage = REAPER_FIRMWARE_STAGE_BACKUP;
        failure_message = "flash backup read failed before erase";
        failure_address = region->base_address;
        goto fail_before_erase;
    }

    if (adapter->erase_flash(adapter->context, region->base_address,
                             image->size_bytes) == 0) {
        status = REAPER_FIRMWARE_ADAPTER_FAILURE;
        failed_stage = REAPER_FIRMWARE_STAGE_ERASE;
        failure_message = "flash erase adapter failed";
        failure_address = region->base_address;
        goto fail_after_erase;
    }
    if (!write_chunks(adapter, image->load_address, image->data,
                      image->size_bytes, request->chunk_size, &written)) {
        status = REAPER_FIRMWARE_ADAPTER_FAILURE;
        failed_stage = REAPER_FIRMWARE_STAGE_WRITE;
        failure_message = "firmware write adapter failed";
        failure_address = image->load_address + (uint64_t)written;
        failure_bytes = written;
        if (report != NULL) report->bytes_written = written;
        goto fail_after_erase;
    }
    if (report != NULL) report->bytes_written = written;

    {
        size_t matched = 0;
        int compared = compare_flash(adapter, image->load_address, image->data,
                                     image->size_bytes, request->chunk_size,
                                     request->scratch_buffer, &matched);
        if (compared != 1) {
            status = compared == 0 ? REAPER_FIRMWARE_ADAPTER_FAILURE
                                   : REAPER_FIRMWARE_READBACK_MISMATCH;
            failed_stage = REAPER_FIRMWARE_STAGE_READBACK;
            failure_message = compared == 0
                ? "flash read-back adapter failed"
                : "flash read-back differs from the signed firmware image";
            failure_address = image->load_address + (uint64_t)matched;
            failure_bytes = matched;
            goto fail_after_erase;
        }
    }

    if (adapter->reset_device(adapter->context) == 0) {
        status = REAPER_FIRMWARE_RESET_FAILED;
        failed_stage = REAPER_FIRMWARE_STAGE_RESET;
        failure_message = "new firmware verified but device reset failed";
        failure_address = image->load_address;
        failure_bytes = image->size_bytes;
        bootloader_entered = 0;
        goto finish_failure;
    }
    if (report != NULL) {
        report->status = REAPER_FIRMWARE_OK;
        report->stage = REAPER_FIRMWARE_STAGE_COMPLETE;
        report->reset_succeeded = 1;
    }
    if (error != NULL) {
        error->status = REAPER_FIRMWARE_OK;
        error->stage = REAPER_FIRMWARE_STAGE_COMPLETE;
        error->message[0] = '\0';
    }
    return REAPER_FIRMWARE_OK;

fail_after_erase:
    if (report != NULL) report->rollback_attempted = 1;
    if (restore_backup(adapter, region, request, image->size_bytes, report)) {
        if (report != NULL) report->rollback_succeeded = 1;
    } else {
        status = REAPER_FIRMWARE_ROLLBACK_FAILED;
        failed_stage = REAPER_FIRMWARE_STAGE_ROLLBACK;
        failure_message = "firmware operation failed and backup restoration could not be verified";
        failure_address = region->base_address;
    }
    goto finish_failure;

fail_before_erase:
    goto finish_failure;

finish_failure:
    if (bootloader_entered || (report != NULL && report->rollback_attempted)) {
        if (adapter->reset_device(adapter->context) != 0) {
            if (report != NULL) report->reset_succeeded = 1;
        } else if (status != REAPER_FIRMWARE_ROLLBACK_FAILED) {
            status = REAPER_FIRMWARE_RESET_FAILED;
            failed_stage = REAPER_FIRMWARE_STAGE_RESET;
            failure_message = "device reset failed while leaving the update or recovery path";
        }
    }
    return fail(report, error, status, failed_stage, failure_address,
                failure_bytes, failure_message);
}

const char *reaper_firmware_status_name(ReaperFirmwareStatus status) {
    static const char *const names[] = {
        "ok", "invalid-argument", "abi-mismatch", "invalid-target",
        "target-mismatch", "invalid-region", "invalid-image",
        "capability-denied", "signature-rejected", "buffer-too-small",
        "adapter-failure", "readback-mismatch", "rollback-failed",
        "reset-failed"
    };
    if ((unsigned)status >= sizeof names / sizeof names[0]) return "unknown";
    return names[(unsigned)status];
}

const char *reaper_firmware_stage_name(ReaperFirmwareStage stage) {
    static const char *const names[] = {
        "none", "preflight", "probe", "signature", "bootloader",
        "backup", "erase", "write", "readback", "rollback", "reset",
        "complete"
    };
    if ((unsigned)stage >= sizeof names / sizeof names[0]) return "unknown";
    return names[(unsigned)stage];
}
