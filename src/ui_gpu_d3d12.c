#define COBJMACROS
#include "ui_gpu_internal.h"

#include <d3d12.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    ID3D12Device *device;
    ID3D12CommandQueue *queue;
    ID3D12Fence *fence;
    HANDLE event_handle;
    UINT64 fence_value;
} D3D12Context;

ReaperUiGpuResult reaper_ui_gpu_d3d12_open(ReaperUiGpuBackendDevice *backend) {
    D3D12Context *context;
    D3D12_COMMAND_QUEUE_DESC queue_desc;
    HRESULT status;
    if (backend == NULL) return REAPER_UI_GPU_INVALID_ARGUMENT;
    context = (D3D12Context *)calloc(1u, sizeof *context);
    if (context == NULL) return REAPER_UI_GPU_OUT_OF_MEMORY;
    status = D3D12CreateDevice(NULL, D3D_FEATURE_LEVEL_11_0, &IID_ID3D12Device,
                               (void **)&context->device);
    if (FAILED(status)) goto unavailable;
    memset(&queue_desc, 0, sizeof queue_desc);
    queue_desc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    status = ID3D12Device_CreateCommandQueue(context->device, &queue_desc,
                                              &IID_ID3D12CommandQueue, (void **)&context->queue);
    if (FAILED(status)) goto unavailable;
    status = ID3D12Device_CreateFence(context->device, 0u, D3D12_FENCE_FLAG_NONE,
                                      &IID_ID3D12Fence, (void **)&context->fence);
    if (FAILED(status)) goto unavailable;
    context->event_handle = CreateEventW(NULL, FALSE, FALSE, NULL);
    if (context->event_handle == NULL) goto unavailable;
    backend->native = context;
    backend->info.backend = REAPER_UI_GPU_D3D12;
    (void)snprintf(backend->info.device_name, sizeof backend->info.device_name, "%s", "Direct3D 12 hardware device");
    (void)snprintf(backend->info.api_version, sizeof backend->info.api_version, "%s", "12");
    backend->info.hardware_accelerated = 1;
    backend->info.graphics_queue = 1;
    backend->info.compute_queue = 1;
    backend->info.max_texture_dimension_2d = D3D12_REQ_TEXTURE2D_U_OR_V_DIMENSION;
    return REAPER_UI_GPU_OK;
unavailable:
    if (context->event_handle != NULL) CloseHandle(context->event_handle);
    if (context->fence != NULL) ID3D12Fence_Release(context->fence);
    if (context->queue != NULL) ID3D12CommandQueue_Release(context->queue);
    if (context->device != NULL) ID3D12Device_Release(context->device);
    free(context);
    return REAPER_UI_GPU_DEVICE_UNAVAILABLE;
}

ReaperUiGpuResult reaper_ui_gpu_d3d12_submit(ReaperUiGpuBackendDevice *backend) {
    D3D12Context *context;
    if (backend == NULL || backend->native == NULL) return REAPER_UI_GPU_INVALID_ARGUMENT;
    context = (D3D12Context *)backend->native;
    ++context->fence_value;
    if (FAILED(ID3D12CommandQueue_Signal(context->queue, context->fence, context->fence_value)))
        return REAPER_UI_GPU_COMMAND_FAILED;
    if (ID3D12Fence_GetCompletedValue(context->fence) < context->fence_value) {
        if (FAILED(ID3D12Fence_SetEventOnCompletion(context->fence, context->fence_value,
                                                     context->event_handle)))
            return REAPER_UI_GPU_COMMAND_FAILED;
        if (WaitForSingleObject(context->event_handle, 5000u) != WAIT_OBJECT_0)
            return REAPER_UI_GPU_COMMAND_FAILED;
    }
    return REAPER_UI_GPU_OK;
}

void reaper_ui_gpu_d3d12_close(ReaperUiGpuBackendDevice *backend) {
    D3D12Context *context;
    if (backend == NULL || backend->native == NULL) return;
    context = (D3D12Context *)backend->native;
    if (context->event_handle != NULL) CloseHandle(context->event_handle);
    if (context->fence != NULL) ID3D12Fence_Release(context->fence);
    if (context->queue != NULL) ID3D12CommandQueue_Release(context->queue);
    if (context->device != NULL) ID3D12Device_Release(context->device);
    free(context);
    backend->native = NULL;
}
