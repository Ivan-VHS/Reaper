#import <Metal/Metal.h>
#include "ui_gpu_internal.h"

#include <stdio.h>
#include <stdlib.h>

typedef struct {
    id<MTLDevice> device;
    id<MTLCommandQueue> queue;
} MetalContext;

ReaperUiGpuResult reaper_ui_gpu_metal_open(ReaperUiGpuBackendDevice *backend) {
    MetalContext *context;
    if (backend == NULL) return REAPER_UI_GPU_INVALID_ARGUMENT;
    context = (MetalContext *)calloc(1u, sizeof *context);
    if (context == NULL) return REAPER_UI_GPU_OUT_OF_MEMORY;
    context->device = MTLCreateSystemDefaultDevice();
    if (context->device == nil) { free(context); return REAPER_UI_GPU_DEVICE_UNAVAILABLE; }
    context->queue = [context->device newCommandQueue];
    if (context->queue == nil) { free(context); return REAPER_UI_GPU_OUT_OF_MEMORY; }
    backend->native = context;
    backend->info.backend = REAPER_UI_GPU_METAL;
    (void)snprintf(backend->info.device_name, sizeof backend->info.device_name, "%s",
                   [[context->device name] UTF8String]);
    (void)snprintf(backend->info.api_version, sizeof backend->info.api_version, "%s", "Metal");
    backend->info.hardware_accelerated = 1;
    backend->info.graphics_queue = 1;
    backend->info.compute_queue = 1;
    backend->info.max_texture_dimension_2d = (uint32_t)[context->device maxTextureDimension2D];
    return REAPER_UI_GPU_OK;
}

ReaperUiGpuResult reaper_ui_gpu_metal_submit(ReaperUiGpuBackendDevice *backend) {
    MetalContext *context;
    id<MTLCommandBuffer> command;
    if (backend == NULL || backend->native == NULL) return REAPER_UI_GPU_INVALID_ARGUMENT;
    context = (MetalContext *)backend->native;
    command = [context->queue commandBuffer];
    if (command == nil) return REAPER_UI_GPU_COMMAND_FAILED;
    [command commit];
    [command waitUntilCompleted];
    return [command status] == MTLCommandBufferStatusCompleted ?
        REAPER_UI_GPU_OK : REAPER_UI_GPU_COMMAND_FAILED;
}

void reaper_ui_gpu_metal_close(ReaperUiGpuBackendDevice *backend) {
    MetalContext *context;
    if (backend == NULL || backend->native == NULL) return;
    context = (MetalContext *)backend->native;
    if (context->queue != nil) [context->queue release];
    if (context->device != nil) [context->device release];
    free(context);
    backend->native = NULL;
}
