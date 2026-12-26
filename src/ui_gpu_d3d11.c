#define COBJMACROS
#include "ui_gpu_internal.h"

#include <d3d11.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    ID3D11Device *device;
    ID3D11DeviceContext *context;
} D3D11Context;

ReaperUiGpuResult reaper_ui_gpu_d3d11_open(ReaperUiGpuBackendDevice *backend) {
    D3D11Context *context;
    D3D_FEATURE_LEVEL obtained;
    HRESULT status;
    if (backend == NULL) return REAPER_UI_GPU_INVALID_ARGUMENT;
    context = (D3D11Context *)calloc(1u, sizeof *context);
    if (context == NULL) return REAPER_UI_GPU_OUT_OF_MEMORY;
    status = D3D11CreateDevice(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, 0u, NULL, 0u,
        D3D11_SDK_VERSION, &context->device, &obtained, &context->context);
    if (FAILED(status)) { free(context); return REAPER_UI_GPU_DEVICE_UNAVAILABLE; }
    backend->native = context;
    backend->info.backend = REAPER_UI_GPU_D3D11;
    (void)snprintf(backend->info.device_name, sizeof backend->info.device_name, "%s", "Direct3D 11 hardware device");
    (void)snprintf(backend->info.api_version, sizeof backend->info.api_version, "%s", "11");
    backend->info.hardware_accelerated = 1;
    backend->info.graphics_queue = 1;
    backend->info.compute_queue = 1;
    backend->info.max_texture_dimension_2d = D3D11_REQ_TEXTURE2D_U_OR_V_DIMENSION;
    return REAPER_UI_GPU_OK;
}

ReaperUiGpuResult reaper_ui_gpu_d3d11_submit(ReaperUiGpuBackendDevice *backend) {
    D3D11Context *context;
    if (backend == NULL || backend->native == NULL) return REAPER_UI_GPU_INVALID_ARGUMENT;
    context = (D3D11Context *)backend->native;
    ID3D11DeviceContext_Flush(context->context);
    return REAPER_UI_GPU_OK;
}

void reaper_ui_gpu_d3d11_close(ReaperUiGpuBackendDevice *backend) {
    D3D11Context *context;
    if (backend == NULL || backend->native == NULL) return;
    context = (D3D11Context *)backend->native;
    if (context->context != NULL) ID3D11DeviceContext_Release(context->context);
    if (context->device != NULL) ID3D11Device_Release(context->device);
    free(context);
    backend->native = NULL;
}
