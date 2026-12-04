#include "reaper/firmware.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    uint8_t flash[64];
    uint64_t base;
    uint16_t vendor_id;
    uint16_t product_id;
    uint32_t revision;
    int verify_ok;
    int boot_ok;
    int reset_ok;
    int inspect_calls;
    int verify_calls;
    int boot_calls;
    int erase_calls;
    int write_calls;
    int read_calls;
    int reset_calls;
    int fail_write_call;
    int fail_erase_call;
    int corrupt_read_call;
} FakeDevice;

static int fake_inspect(void *context, ReaperFirmwareDeviceInfo *device) {
    FakeDevice *fake = (FakeDevice *)context;
    ++fake->inspect_calls;
    device->vendor_id = fake->vendor_id;
    device->product_id = fake->product_id;
    device->revision = fake->revision;
    (void)snprintf(device->target_id, sizeof device->target_id, "%s", "board-v2");
    return 1;
}

static int fake_verify(void *context, const ReaperFirmwareImage *image) {
    FakeDevice *fake = (FakeDevice *)context;
    ++fake->verify_calls;
    assert(image->data != NULL);
    return fake->verify_ok;
}

static int fake_boot(void *context) {
    FakeDevice *fake = (FakeDevice *)context;
    ++fake->boot_calls;
    return fake->boot_ok;
}

static int flash_range(FakeDevice *fake, uint64_t address, size_t size,
                       size_t *offset) {
    if (address < fake->base) return 0;
    *offset = (size_t)(address - fake->base);
    return *offset <= sizeof fake->flash && size <= sizeof fake->flash - *offset;
}

static int fake_read(void *context, uint64_t address, uint8_t *destination,
                     size_t size) {
    FakeDevice *fake = (FakeDevice *)context;
    size_t offset = 0;
    ++fake->read_calls;
    if (!flash_range(fake, address, size, &offset)) return 0;
    memcpy(destination, fake->flash + offset, size);
    if (fake->corrupt_read_call == fake->read_calls && size > 0)
        destination[0] ^= UINT8_C(0xFF);
    return 1;
}

static int fake_erase(void *context, uint64_t address, size_t size) {
    FakeDevice *fake = (FakeDevice *)context;
    size_t offset = 0;
    ++fake->erase_calls;
    if (fake->fail_erase_call == fake->erase_calls) return 0;
    if (!flash_range(fake, address, size, &offset)) return 0;
    memset(fake->flash + offset, 0xFF, size);
    return 1;
}

static int fake_write(void *context, uint64_t address, const uint8_t *source,
                      size_t size) {
    FakeDevice *fake = (FakeDevice *)context;
    size_t offset = 0;
    ++fake->write_calls;
    if (fake->fail_write_call == fake->write_calls) return 0;
    if (!flash_range(fake, address, size, &offset)) return 0;
    memcpy(fake->flash + offset, source, size);
    return 1;
}

static int fake_reset(void *context) {
    FakeDevice *fake = (FakeDevice *)context;
    ++fake->reset_calls;
    return fake->reset_ok;
}

static void setup(
    FakeDevice *fake,
    ReaperFirmwareTarget *target,
    ReaperFirmwareFlashRegion *region,
    ReaperFirmwareImage *image,
    ReaperFirmwareAdapter *adapter,
    ReaperFirmwareRequest *request,
    uint8_t *image_bytes,
    uint8_t *backup,
    uint8_t *scratch
) {
    size_t i;
    memset(fake, 0, sizeof *fake);
    fake->base = UINT64_C(0x1000);
    fake->vendor_id = UINT16_C(0x1234);
    fake->product_id = UINT16_C(0x5678);
    fake->revision = 2;
    fake->verify_ok = 1;
    fake->boot_ok = 1;
    fake->reset_ok = 1;
    for (i = 0; i < sizeof fake->flash; ++i) fake->flash[i] = (uint8_t)(i + 1U);
    for (i = 0; i < 16; ++i) image_bytes[i] = (uint8_t)(0xA0U + i);

    memset(target, 0, sizeof *target);
    target->abi_version = REAPER_FIRMWARE_ABI_VERSION;
    target->struct_size = (uint32_t)sizeof *target;
    target->vendor_id = fake->vendor_id;
    target->product_id = fake->product_id;
    target->revision_min = 1;
    target->revision_max = 3;
    (void)snprintf(target->target_id, sizeof target->target_id, "%s", "board-v2");

    memset(region, 0, sizeof *region);
    region->abi_version = REAPER_FIRMWARE_ABI_VERSION;
    region->struct_size = (uint32_t)sizeof *region;
    region->base_address = fake->base;
    region->size_bytes = sizeof fake->flash;
    region->erase_size_bytes = 8;
    region->write_size_bytes = 4;
    region->max_transfer_bytes = 8;

    memset(image, 0, sizeof *image);
    image->abi_version = REAPER_FIRMWARE_ABI_VERSION;
    image->struct_size = (uint32_t)sizeof *image;
    image->data = image_bytes;
    image->size_bytes = 16;
    image->load_address = fake->base;
    (void)snprintf(image->target_id, sizeof image->target_id, "%s", "board-v2");
    (void)snprintf(image->version, sizeof image->version, "%s", "2.4.0");
    image->sha256[0] = 1;
    image->signature = image_bytes;
    image->signature_size = 16;

    memset(adapter, 0, sizeof *adapter);
    adapter->abi_version = REAPER_FIRMWARE_ABI_VERSION;
    adapter->struct_size = (uint32_t)sizeof *adapter;
    adapter->context = fake;
    adapter->inspect = fake_inspect;
    adapter->verify_image = fake_verify;
    adapter->enter_bootloader = fake_boot;
    adapter->read_flash = fake_read;
    adapter->erase_flash = fake_erase;
    adapter->write_flash = fake_write;
    adapter->reset_device = fake_reset;

    memset(request, 0, sizeof *request);
    request->abi_version = REAPER_FIRMWARE_ABI_VERSION;
    request->struct_size = (uint32_t)sizeof *request;
    request->granted_capabilities =
        REAPER_FIRMWARE_CAP_PROBE | REAPER_FIRMWARE_CAP_VERIFY_IMAGE |
        REAPER_FIRMWARE_CAP_BOOTLOADER | REAPER_FIRMWARE_CAP_FLASH_READ |
        REAPER_FIRMWARE_CAP_FLASH_ERASE | REAPER_FIRMWARE_CAP_FLASH_WRITE |
        REAPER_FIRMWARE_CAP_RESET;
    request->backup_buffer = backup;
    request->backup_capacity = 16;
    request->scratch_buffer = scratch;
    request->scratch_capacity = 8;
    request->chunk_size = 8;
}

static void test_successful_update(void) {
    FakeDevice fake;
    ReaperFirmwareTarget target;
    ReaperFirmwareFlashRegion region;
    ReaperFirmwareImage image;
    ReaperFirmwareAdapter adapter;
    ReaperFirmwareRequest request;
    ReaperFirmwareReport report;
    ReaperFirmwareError error;
    uint8_t image_bytes[16], backup[16], scratch[8];

    setup(&fake, &target, &region, &image, &adapter, &request,
          image_bytes, backup, scratch);
    assert(reaper_firmware_update(&target, &region, &image, &adapter,
                                  &request, &report, &error) == REAPER_FIRMWARE_OK);
    assert(memcmp(fake.flash, image_bytes, sizeof image_bytes) == 0);
    assert(report.stage == REAPER_FIRMWARE_STAGE_COMPLETE);
    assert(report.bytes_written == sizeof image_bytes);
    assert(report.backup_size == sizeof image_bytes);
    assert(report.reset_succeeded == 1);
    assert(report.rollback_attempted == 0);
    assert(fake.erase_calls == 1 && fake.write_calls == 2);
    assert(fake.reset_calls == 1);
}

static void test_missing_capability_does_not_touch_device(void) {
    FakeDevice fake;
    ReaperFirmwareTarget target;
    ReaperFirmwareFlashRegion region;
    ReaperFirmwareImage image;
    ReaperFirmwareAdapter adapter;
    ReaperFirmwareRequest request;
    ReaperFirmwareReport report;
    ReaperFirmwareError error;
    uint8_t image_bytes[16], backup[16], scratch[8];

    setup(&fake, &target, &region, &image, &adapter, &request,
          image_bytes, backup, scratch);
    request.granted_capabilities &= ~(uint32_t)REAPER_FIRMWARE_CAP_FLASH_ERASE;
    assert(reaper_firmware_update(&target, &region, &image, &adapter,
                                  &request, &report, &error) == REAPER_FIRMWARE_CAPABILITY_DENIED);
    assert(fake.inspect_calls == 0 && fake.erase_calls == 0);
}

static void test_target_and_signature_rejection(void) {
    FakeDevice fake;
    ReaperFirmwareTarget target;
    ReaperFirmwareFlashRegion region;
    ReaperFirmwareImage image;
    ReaperFirmwareAdapter adapter;
    ReaperFirmwareRequest request;
    ReaperFirmwareReport report;
    ReaperFirmwareError error;
    uint8_t image_bytes[16], backup[16], scratch[8];

    setup(&fake, &target, &region, &image, &adapter, &request,
          image_bytes, backup, scratch);
    fake.vendor_id++;
    assert(reaper_firmware_update(&target, &region, &image, &adapter,
                                  &request, &report, &error) == REAPER_FIRMWARE_TARGET_MISMATCH);
    assert(fake.boot_calls == 0 && fake.erase_calls == 0);

    setup(&fake, &target, &region, &image, &adapter, &request,
          image_bytes, backup, scratch);
    fake.verify_ok = 0;
    assert(reaper_firmware_update(&target, &region, &image, &adapter,
                                  &request, &report, &error) == REAPER_FIRMWARE_SIGNATURE_REJECTED);
    assert(fake.boot_calls == 0 && fake.erase_calls == 0);
}

static void test_failed_write_restores_backup(void) {
    FakeDevice fake;
    ReaperFirmwareTarget target;
    ReaperFirmwareFlashRegion region;
    ReaperFirmwareImage image;
    ReaperFirmwareAdapter adapter;
    ReaperFirmwareRequest request;
    ReaperFirmwareReport report;
    ReaperFirmwareError error;
    uint8_t image_bytes[16], backup[16], scratch[8], original[16];

    setup(&fake, &target, &region, &image, &adapter, &request,
          image_bytes, backup, scratch);
    memcpy(original, fake.flash, sizeof original);
    fake.fail_write_call = 2;
    assert(reaper_firmware_update(&target, &region, &image, &adapter,
                                  &request, &report, &error) == REAPER_FIRMWARE_ADAPTER_FAILURE);
    assert(memcmp(fake.flash, original, sizeof original) == 0);
    assert(report.rollback_attempted == 1);
    assert(report.rollback_succeeded == 1);
    assert(report.rollback_bytes_written == sizeof original);
    assert(report.reset_succeeded == 1);
}

static void test_readback_mismatch_rolls_back(void) {
    FakeDevice fake;
    ReaperFirmwareTarget target;
    ReaperFirmwareFlashRegion region;
    ReaperFirmwareImage image;
    ReaperFirmwareAdapter adapter;
    ReaperFirmwareRequest request;
    ReaperFirmwareReport report;
    ReaperFirmwareError error;
    uint8_t image_bytes[16], backup[16], scratch[8], original[16];

    setup(&fake, &target, &region, &image, &adapter, &request,
          image_bytes, backup, scratch);
    memcpy(original, fake.flash, sizeof original);
    fake.corrupt_read_call = 3;
    assert(reaper_firmware_update(&target, &region, &image, &adapter,
                                  &request, &report, &error) == REAPER_FIRMWARE_READBACK_MISMATCH);
    assert(memcmp(fake.flash, original, sizeof original) == 0);
    assert(report.rollback_succeeded == 1);
}

static void test_rollback_failure_is_explicit(void) {
    FakeDevice fake;
    ReaperFirmwareTarget target;
    ReaperFirmwareFlashRegion region;
    ReaperFirmwareImage image;
    ReaperFirmwareAdapter adapter;
    ReaperFirmwareRequest request;
    ReaperFirmwareReport report;
    ReaperFirmwareError error;
    uint8_t image_bytes[16], backup[16], scratch[8];

    setup(&fake, &target, &region, &image, &adapter, &request,
          image_bytes, backup, scratch);
    fake.fail_write_call = 2;
    fake.fail_erase_call = 2;
    assert(reaper_firmware_update(&target, &region, &image, &adapter,
                                  &request, &report, &error) == REAPER_FIRMWARE_ROLLBACK_FAILED);
    assert(report.rollback_attempted == 1);
    assert(report.rollback_succeeded == 0);
    assert(strcmp(reaper_firmware_status_name(error.status), "rollback-failed") == 0);
}

static void test_invalid_geometry_and_small_backup(void) {
    FakeDevice fake;
    ReaperFirmwareTarget target;
    ReaperFirmwareFlashRegion region;
    ReaperFirmwareImage image;
    ReaperFirmwareAdapter adapter;
    ReaperFirmwareRequest request;
    ReaperFirmwareReport report;
    ReaperFirmwareError error;
    uint8_t image_bytes[16], backup[16], scratch[8];

    setup(&fake, &target, &region, &image, &adapter, &request,
          image_bytes, backup, scratch);
    region.write_size_bytes = 3;
    assert(reaper_firmware_update(&target, &region, &image, &adapter,
                                  &request, &report, &error) == REAPER_FIRMWARE_INVALID_REGION);
    assert(fake.inspect_calls == 0);

    setup(&fake, &target, &region, &image, &adapter, &request,
          image_bytes, backup, scratch);
    request.backup_capacity = 8;
    assert(reaper_firmware_update(&target, &region, &image, &adapter,
                                  &request, &report, &error) == REAPER_FIRMWARE_BUFFER_TOO_SMALL);
    assert(fake.erase_calls == 0);
}

static void test_overlapping_transaction_buffers_are_rejected(void) {
    FakeDevice fake;
    ReaperFirmwareTarget target;
    ReaperFirmwareFlashRegion region;
    ReaperFirmwareImage image;
    ReaperFirmwareAdapter adapter;
    ReaperFirmwareRequest request;
    ReaperFirmwareReport report;
    ReaperFirmwareError error;
    uint8_t image_bytes[16], scratch[8];

    setup(&fake, &target, &region, &image, &adapter, &request,
          image_bytes, image_bytes, scratch);
    request.backup_buffer = image_bytes;
    assert(reaper_firmware_update(&target, &region, &image, &adapter,
                                  &request, &report, &error) == REAPER_FIRMWARE_INVALID_ARGUMENT);
    assert(fake.inspect_calls == 0 && fake.erase_calls == 0);
}

static void test_abi_mismatch_is_rejected_before_probe(void) {
    FakeDevice fake;
    ReaperFirmwareTarget target;
    ReaperFirmwareFlashRegion region;
    ReaperFirmwareImage image;
    ReaperFirmwareAdapter adapter;
    ReaperFirmwareRequest request;
    ReaperFirmwareReport report;
    ReaperFirmwareError error;
    uint8_t image_bytes[16], backup[16], scratch[8];

    setup(&fake, &target, &region, &image, &adapter, &request,
          image_bytes, backup, scratch);
    target.abi_version = 99;
    assert(reaper_firmware_update(&target, &region, &image, &adapter,
                                  &request, &report, &error) == REAPER_FIRMWARE_ABI_MISMATCH);
    assert(fake.inspect_calls == 0);
}

static void test_reset_failure_is_reported_after_verified_write(void) {
    FakeDevice fake;
    ReaperFirmwareTarget target;
    ReaperFirmwareFlashRegion region;
    ReaperFirmwareImage image;
    ReaperFirmwareAdapter adapter;
    ReaperFirmwareRequest request;
    ReaperFirmwareReport report;
    ReaperFirmwareError error;
    uint8_t image_bytes[16], backup[16], scratch[8];

    setup(&fake, &target, &region, &image, &adapter, &request,
          image_bytes, backup, scratch);
    fake.reset_ok = 0;
    assert(reaper_firmware_update(&target, &region, &image, &adapter,
                                  &request, &report, &error) == REAPER_FIRMWARE_RESET_FAILED);
    assert(memcmp(fake.flash, image_bytes, sizeof image_bytes) == 0);
    assert(report.bytes_written == sizeof image_bytes);
    assert(report.rollback_attempted == 0);
    assert(fake.reset_calls == 1);
}

int main(void) {
    test_successful_update();
    test_missing_capability_does_not_touch_device();
    test_target_and_signature_rejection();
    test_failed_write_restores_backup();
    test_readback_mismatch_rolls_back();
    test_rollback_failure_is_explicit();
    test_invalid_geometry_and_small_backup();
    test_abi_mismatch_is_rejected_before_probe();
    test_overlapping_transaction_buffers_are_rejected();
    test_reset_failure_is_reported_after_verified_write();
    puts("FIRMWARE_BACKEND_OK");
    return 0;
}
