#ifndef REAPER_UI_GPU_INTERNAL_H
#define REAPER_UI_GPU_INTERNAL_H

#include "reaper/ui_gpu.h"

typedef struct {
    void *native;
    ReaperUiGpuInfo info;
} ReaperUiGpuBackendDevice;

ReaperUiGpuResult reaper_ui_gpu_vulkan_open(ReaperUiGpuBackendDevice *device);
ReaperUiGpuResult reaper_ui_gpu_vulkan_submit(ReaperUiGpuBackendDevice *device);
void reaper_ui_gpu_vulkan_close(ReaperUiGpuBackendDevice *device);

ReaperUiGpuResult reaper_ui_gpu_d3d11_open(ReaperUiGpuBackendDevice *device);
ReaperUiGpuResult reaper_ui_gpu_d3d11_submit(ReaperUiGpuBackendDevice *device);
void reaper_ui_gpu_d3d11_close(ReaperUiGpuBackendDevice *device);

ReaperUiGpuResult reaper_ui_gpu_d3d12_open(ReaperUiGpuBackendDevice *device);
ReaperUiGpuResult reaper_ui_gpu_d3d12_submit(ReaperUiGpuBackendDevice *device);
void reaper_ui_gpu_d3d12_close(ReaperUiGpuBackendDevice *device);

ReaperUiGpuResult reaper_ui_gpu_metal_open(ReaperUiGpuBackendDevice *device);
ReaperUiGpuResult reaper_ui_gpu_metal_submit(ReaperUiGpuBackendDevice *device);
void reaper_ui_gpu_metal_close(ReaperUiGpuBackendDevice *device);

#endif
