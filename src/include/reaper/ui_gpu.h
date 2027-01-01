#ifndef REAPER_UI_GPU_H
#define REAPER_UI_GPU_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_UI_GPU_DEVICE_NAME_BYTES 128u
#define REAPER_UI_GPU_API_VERSION_BYTES 32u

typedef enum {
    REAPER_UI_GPU_VULKAN = 0,
    REAPER_UI_GPU_D3D11,
    REAPER_UI_GPU_D3D12,
    REAPER_UI_GPU_METAL,
    REAPER_UI_GPU_BACKEND_COUNT
} ReaperUiGpuBackend;

typedef enum {
    REAPER_UI_GPU_OK = 0,
    REAPER_UI_GPU_INVALID_ARGUMENT,
    REAPER_UI_GPU_BACKEND_UNAVAILABLE,
    REAPER_UI_GPU_DEVICE_UNAVAILABLE,
    REAPER_UI_GPU_OUT_OF_MEMORY,
    REAPER_UI_GPU_COMMAND_FAILED
} ReaperUiGpuResult;

typedef struct {
    ReaperUiGpuBackend backend;
    char device_name[REAPER_UI_GPU_DEVICE_NAME_BYTES];
    char api_version[REAPER_UI_GPU_API_VERSION_BYTES];
    uint32_t vendor_id;
    uint32_t device_id;
    uint32_t max_texture_dimension_2d;
    int hardware_accelerated;
    int graphics_queue;
    int compute_queue;
} ReaperUiGpuInfo;

typedef struct ReaperUiGpuDevice ReaperUiGpuDevice;

/* Real device/queue bootstrap. This ABI does not claim swapchain or compositor support. */
int reaper_ui_gpu_backend_compiled(ReaperUiGpuBackend backend);
ReaperUiGpuResult reaper_ui_gpu_device_open(ReaperUiGpuBackend backend,
                                             ReaperUiGpuDevice **out_device,
                                             ReaperUiGpuInfo *out_info);
ReaperUiGpuResult reaper_ui_gpu_device_submit_barrier(ReaperUiGpuDevice *device);
void reaper_ui_gpu_device_close(ReaperUiGpuDevice *device);
const char *reaper_ui_gpu_backend_name(ReaperUiGpuBackend backend);
const char *reaper_ui_gpu_result_name(ReaperUiGpuResult result);

#ifdef __cplusplus
}
#endif
#endif
