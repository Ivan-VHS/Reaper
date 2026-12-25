#include "reaper/ui_gpu.h"

#include <assert.h>
#include <stdio.h>

int main(void) {
    ReaperUiGpuDevice *device = NULL;
    ReaperUiGpuInfo info;
    ReaperUiGpuBackend backend;
    int compiled_count = 0;
    for (backend = REAPER_UI_GPU_VULKAN; backend < REAPER_UI_GPU_BACKEND_COUNT; ++backend) {
        if (reaper_ui_gpu_backend_compiled(backend)) {
            ReaperUiGpuResult result = reaper_ui_gpu_device_open(backend, &device, &info);
            if (result == REAPER_UI_GPU_OK) {
                assert(device != NULL);
                assert(info.graphics_queue == 1);
                assert(reaper_ui_gpu_device_submit_barrier(device) == REAPER_UI_GPU_OK);
                reaper_ui_gpu_device_close(device);
                device = NULL;
                ++compiled_count;
            } else {
                assert(result == REAPER_UI_GPU_DEVICE_UNAVAILABLE ||
                       result == REAPER_UI_GPU_OUT_OF_MEMORY);
            }
        } else {
            assert(reaper_ui_gpu_device_open(backend, &device, &info) ==
                   REAPER_UI_GPU_BACKEND_UNAVAILABLE);
        }
    }
    assert(reaper_ui_gpu_device_open(REAPER_UI_GPU_BACKEND_COUNT, &device, &info) ==
           REAPER_UI_GPU_INVALID_ARGUMENT);
    printf("Reaper GPU device-bootstrap tests passed (%d backend(s) compiled).\n", compiled_count);
    return 0;
}
