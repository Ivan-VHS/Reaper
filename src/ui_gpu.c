#include "reaper/ui_gpu.h"
#include "ui_gpu_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct ReaperUiGpuDevice {
    ReaperUiGpuBackend backend;
    ReaperUiGpuBackendDevice native;
};

int reaper_ui_gpu_backend_compiled(ReaperUiGpuBackend backend) {
    switch (backend) {
        case REAPER_UI_GPU_VULKAN:
#ifdef REAPER_UI_HAS_VULKAN
            return 1;
#else
            return 0;
#endif
        case REAPER_UI_GPU_D3D11:
        case REAPER_UI_GPU_D3D12:
#ifdef _WIN32
            return 1;
#else
            return 0;
#endif
        case REAPER_UI_GPU_METAL:
#ifdef REAPER_UI_HAS_METAL
            return 1;
#else
            return 0;
#endif
        default: return 0;
    }
}

ReaperUiGpuResult reaper_ui_gpu_device_open(ReaperUiGpuBackend backend,
                                             ReaperUiGpuDevice **out_device,
                                             ReaperUiGpuInfo *out_info) {
    ReaperUiGpuDevice *device;
    ReaperUiGpuResult result;
    if (out_device == NULL || out_info == NULL ||
        backend < REAPER_UI_GPU_VULKAN || backend >= REAPER_UI_GPU_BACKEND_COUNT)
        return REAPER_UI_GPU_INVALID_ARGUMENT;
    *out_device = NULL;
    memset(out_info, 0, sizeof *out_info);
    if (!reaper_ui_gpu_backend_compiled(backend)) return REAPER_UI_GPU_BACKEND_UNAVAILABLE;
    device = (ReaperUiGpuDevice *)calloc(1u, sizeof *device);
    if (device == NULL) return REAPER_UI_GPU_OUT_OF_MEMORY;
    device->backend = backend;
    switch (backend) {
        case REAPER_UI_GPU_VULKAN:
#ifdef REAPER_UI_HAS_VULKAN
            result = reaper_ui_gpu_vulkan_open(&device->native);
#else
            result = REAPER_UI_GPU_BACKEND_UNAVAILABLE;
#endif
            break;
        case REAPER_UI_GPU_D3D11:
#ifdef _WIN32
            result = reaper_ui_gpu_d3d11_open(&device->native);
#else
            result = REAPER_UI_GPU_BACKEND_UNAVAILABLE;
#endif
            break;
        case REAPER_UI_GPU_D3D12:
#ifdef _WIN32
            result = reaper_ui_gpu_d3d12_open(&device->native);
#else
            result = REAPER_UI_GPU_BACKEND_UNAVAILABLE;
#endif
            break;
        case REAPER_UI_GPU_METAL:
#ifdef REAPER_UI_HAS_METAL
            result = reaper_ui_gpu_metal_open(&device->native);
#else
            result = REAPER_UI_GPU_BACKEND_UNAVAILABLE;
#endif
            break;
        default: result = REAPER_UI_GPU_INVALID_ARGUMENT; break;
    }
    if (result != REAPER_UI_GPU_OK) {
        reaper_ui_gpu_device_close(device);
        return result;
    }
    *out_info = device->native.info;
    *out_device = device;
    return REAPER_UI_GPU_OK;
}

ReaperUiGpuResult reaper_ui_gpu_device_submit_barrier(ReaperUiGpuDevice *device) {
    if (device == NULL) return REAPER_UI_GPU_INVALID_ARGUMENT;
    switch (device->backend) {
        case REAPER_UI_GPU_VULKAN:
#ifdef REAPER_UI_HAS_VULKAN
            return reaper_ui_gpu_vulkan_submit(&device->native);
#else
            return REAPER_UI_GPU_BACKEND_UNAVAILABLE;
#endif
        case REAPER_UI_GPU_D3D11:
#ifdef _WIN32
            return reaper_ui_gpu_d3d11_submit(&device->native);
#else
            return REAPER_UI_GPU_BACKEND_UNAVAILABLE;
#endif
        case REAPER_UI_GPU_D3D12:
#ifdef _WIN32
            return reaper_ui_gpu_d3d12_submit(&device->native);
#else
            return REAPER_UI_GPU_BACKEND_UNAVAILABLE;
#endif
        case REAPER_UI_GPU_METAL:
#ifdef REAPER_UI_HAS_METAL
            return reaper_ui_gpu_metal_submit(&device->native);
#else
            return REAPER_UI_GPU_BACKEND_UNAVAILABLE;
#endif
        default: return REAPER_UI_GPU_INVALID_ARGUMENT;
    }
}

void reaper_ui_gpu_device_close(ReaperUiGpuDevice *device) {
    if (device == NULL) return;
    switch (device->backend) {
        case REAPER_UI_GPU_VULKAN:
#ifdef REAPER_UI_HAS_VULKAN
            reaper_ui_gpu_vulkan_close(&device->native);
#endif
            break;
        case REAPER_UI_GPU_D3D11:
#ifdef _WIN32
            reaper_ui_gpu_d3d11_close(&device->native);
#endif
            break;
        case REAPER_UI_GPU_D3D12:
#ifdef _WIN32
            reaper_ui_gpu_d3d12_close(&device->native);
#endif
            break;
        case REAPER_UI_GPU_METAL:
#ifdef REAPER_UI_HAS_METAL
            reaper_ui_gpu_metal_close(&device->native);
#endif
            break;
        default: break;
    }
    free(device);
}

const char *reaper_ui_gpu_backend_name(ReaperUiGpuBackend backend) {
    switch (backend) {
        case REAPER_UI_GPU_VULKAN: return "vulkan";
        case REAPER_UI_GPU_D3D11: return "direct3d11";
        case REAPER_UI_GPU_D3D12: return "direct3d12";
        case REAPER_UI_GPU_METAL: return "metal";
        default: return "unknown";
    }
}

const char *reaper_ui_gpu_result_name(ReaperUiGpuResult result) {
    switch (result) {
        case REAPER_UI_GPU_OK: return "ok";
        case REAPER_UI_GPU_INVALID_ARGUMENT: return "invalid-argument";
        case REAPER_UI_GPU_BACKEND_UNAVAILABLE: return "backend-unavailable";
        case REAPER_UI_GPU_DEVICE_UNAVAILABLE: return "device-unavailable";
        case REAPER_UI_GPU_OUT_OF_MEMORY: return "out-of-memory";
        case REAPER_UI_GPU_COMMAND_FAILED: return "command-failed";
        default: return "unknown";
    }
}
