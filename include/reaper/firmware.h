#ifndef REAPER_FIRMWARE_H
#define REAPER_FIRMWARE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_FIRMWARE_ABI_VERSION UINT32_C(1)
#define REAPER_FIRMWARE_TARGET_ID_CAPACITY 64U
#define REAPER_FIRMWARE_VERSION_CAPACITY 32U
#define REAPER_FIRMWARE_MESSAGE_CAPACITY 160U

typedef enum {
    REAPER_FIRMWARE_OK = 0,
    REAPER_FIRMWARE_INVALID_ARGUMENT,
    REAPER_FIRMWARE_ABI_MISMATCH,
    REAPER_FIRMWARE_INVALID_TARGET,
    REAPER_FIRMWARE_TARGET_MISMATCH,
    REAPER_FIRMWARE_INVALID_REGION,
    REAPER_FIRMWARE_INVALID_IMAGE,
    REAPER_FIRMWARE_CAPABILITY_DENIED,
    REAPER_FIRMWARE_SIGNATURE_REJECTED,
    REAPER_FIRMWARE_BUFFER_TOO_SMALL,
    REAPER_FIRMWARE_ADAPTER_FAILURE,
    REAPER_FIRMWARE_READBACK_MISMATCH,
    REAPER_FIRMWARE_ROLLBACK_FAILED,
    REAPER_FIRMWARE_RESET_FAILED
} ReaperFirmwareStatus;

typedef enum {
    REAPER_FIRMWARE_STAGE_NONE = 0,
    REAPER_FIRMWARE_STAGE_PREFLIGHT,
    REAPER_FIRMWARE_STAGE_PROBE,
    REAPER_FIRMWARE_STAGE_SIGNATURE,
    REAPER_FIRMWARE_STAGE_BOOTLOADER,
    REAPER_FIRMWARE_STAGE_BACKUP,
    REAPER_FIRMWARE_STAGE_ERASE,
    REAPER_FIRMWARE_STAGE_WRITE,
    REAPER_FIRMWARE_STAGE_READBACK,
    REAPER_FIRMWARE_STAGE_ROLLBACK,
    REAPER_FIRMWARE_STAGE_RESET,
    REAPER_FIRMWARE_STAGE_COMPLETE
} ReaperFirmwareStage;

enum {
    REAPER_FIRMWARE_CAP_PROBE = UINT32_C(1) << 0,
    REAPER_FIRMWARE_CAP_VERIFY_IMAGE = UINT32_C(1) << 1,
    REAPER_FIRMWARE_CAP_BOOTLOADER = UINT32_C(1) << 2,
    REAPER_FIRMWARE_CAP_FLASH_READ = UINT32_C(1) << 3,
    REAPER_FIRMWARE_CAP_FLASH_ERASE = UINT32_C(1) << 4,
    REAPER_FIRMWARE_CAP_FLASH_WRITE = UINT32_C(1) << 5,
    REAPER_FIRMWARE_CAP_RESET = UINT32_C(1) << 6
};

typedef struct {
    uint32_t abi_version;
    uint32_t struct_size;
    uint16_t vendor_id;
    uint16_t product_id;
    uint32_t revision_min;
    uint32_t revision_max;
    char target_id[REAPER_FIRMWARE_TARGET_ID_CAPACITY];
} ReaperFirmwareTarget;

typedef struct {
    uint32_t abi_version;
    uint32_t struct_size;
    uint16_t vendor_id;
    uint16_t product_id;
    uint32_t revision;
    char target_id[REAPER_FIRMWARE_TARGET_ID_CAPACITY];
} ReaperFirmwareDeviceInfo;

typedef struct {
    uint32_t abi_version;
    uint32_t struct_size;
    uint64_t base_address;
    uint64_t size_bytes;
    uint32_t erase_size_bytes;
    uint32_t write_size_bytes;
    uint32_t max_transfer_bytes;
} ReaperFirmwareFlashRegion;

typedef struct {
    uint32_t abi_version;
    uint32_t struct_size;
    const uint8_t *data;
    size_t size_bytes;
    uint64_t load_address;
    char target_id[REAPER_FIRMWARE_TARGET_ID_CAPACITY];
    char version[REAPER_FIRMWARE_VERSION_CAPACITY];
    uint8_t sha256[32];
    const uint8_t *signature;
    size_t signature_size;
} ReaperFirmwareImage;

typedef struct {
    uint32_t abi_version;
    uint32_t struct_size;
    void *context;
    int (*inspect)(void *context, ReaperFirmwareDeviceInfo *device);
    /* Recompute SHA-256 over data and verify the signature against a trusted
       key and the declared target. The digest field alone is not proof. */
    int (*verify_image)(void *context, const ReaperFirmwareImage *image);
    int (*enter_bootloader)(void *context);
    int (*read_flash)(void *context, uint64_t address, uint8_t *destination,
                      size_t size_bytes);
    int (*erase_flash)(void *context, uint64_t address, size_t size_bytes);
    int (*write_flash)(void *context, uint64_t address, const uint8_t *source,
                       size_t size_bytes);
    int (*reset_device)(void *context);
} ReaperFirmwareAdapter;

typedef struct {
    uint32_t abi_version;
    uint32_t struct_size;
    uint32_t granted_capabilities;
    uint8_t *backup_buffer;
    size_t backup_capacity;
    uint8_t *scratch_buffer;
    size_t scratch_capacity;
    size_t chunk_size;
} ReaperFirmwareRequest;

typedef struct {
    uint32_t abi_version;
    uint32_t struct_size;
    ReaperFirmwareStatus status;
    ReaperFirmwareStage stage;
    size_t bytes_written;
    size_t rollback_bytes_written;
    size_t backup_size;
    int rollback_attempted;
    int rollback_succeeded;
    int reset_succeeded;
} ReaperFirmwareReport;

typedef struct {
    ReaperFirmwareStatus status;
    ReaperFirmwareStage stage;
    uint64_t address;
    size_t bytes_processed;
    char message[REAPER_FIRMWARE_MESSAGE_CAPACITY];
} ReaperFirmwareError;

/* One bounded full-image transaction through a trusted adapter. All storage
   is caller-owned; no heap allocation or ambient device access occurs. */
ReaperFirmwareStatus reaper_firmware_update(
    const ReaperFirmwareTarget *target,
    const ReaperFirmwareFlashRegion *region,
    const ReaperFirmwareImage *image,
    const ReaperFirmwareAdapter *adapter,
    const ReaperFirmwareRequest *request,
    ReaperFirmwareReport *report,
    ReaperFirmwareError *error
);

const char *reaper_firmware_status_name(ReaperFirmwareStatus status);
const char *reaper_firmware_stage_name(ReaperFirmwareStage stage);

#ifdef __cplusplus
}
#endif

#endif
