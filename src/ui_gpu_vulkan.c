#include "ui_gpu_internal.h"

#include <vulkan/vulkan.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    VkInstance instance;
    VkPhysicalDevice physical;
    VkDevice device;
    VkQueue queue;
    VkCommandPool pool;
    uint32_t family;
} VulkanContext;

static void copy_name(char *out, size_t capacity, const char *name) {
    if (capacity == 0u) return;
    (void)snprintf(out, capacity, "%s", name != NULL ? name : "Vulkan device");
}

ReaperUiGpuResult reaper_ui_gpu_vulkan_open(ReaperUiGpuBackendDevice *backend) {
    VulkanContext *context;
    VkApplicationInfo app;
    VkInstanceCreateInfo instance_info;
    uint32_t physical_count = 0u, family_count = 0u, index;
    VkPhysicalDeviceProperties properties;
    VkQueueFamilyProperties *families = NULL;
    VkDeviceQueueCreateInfo queue_info;
    VkDeviceCreateInfo device_info;
    float priority = 1.0f;
    VkCommandPoolCreateInfo pool_info;
    VkResult status;
    if (backend == NULL) return REAPER_UI_GPU_INVALID_ARGUMENT;
    context = (VulkanContext *)calloc(1u, sizeof *context);
    if (context == NULL) return REAPER_UI_GPU_OUT_OF_MEMORY;

    memset(&app, 0, sizeof app);
    app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app.pApplicationName = "Reaper UI";
    app.applicationVersion = 1u;
    app.pEngineName = "Reaper UI Runtime";
    app.engineVersion = 1u;
    app.apiVersion = VK_API_VERSION_1_0;
    memset(&instance_info, 0, sizeof instance_info);
    instance_info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    instance_info.pApplicationInfo = &app;
    status = vkCreateInstance(&instance_info, NULL, &context->instance);
    if (status != VK_SUCCESS) goto fail;

    status = vkEnumeratePhysicalDevices(context->instance, &physical_count, NULL);
    if (status != VK_SUCCESS || physical_count == 0u) goto fail;
    {
        VkPhysicalDevice *devices = (VkPhysicalDevice *)calloc(physical_count, sizeof *devices);
        if (devices == NULL) { status = VK_ERROR_OUT_OF_HOST_MEMORY; goto fail; }
        status = vkEnumeratePhysicalDevices(context->instance, &physical_count, devices);
        if (status != VK_SUCCESS) { free(devices); goto fail; }
        context->physical = devices[0];
        free(devices);
    }
    vkGetPhysicalDeviceQueueFamilyProperties(context->physical, &family_count, NULL);
    if (family_count == 0u) goto fail;
    families = (VkQueueFamilyProperties *)calloc(family_count, sizeof *families);
    if (families == NULL) { status = VK_ERROR_OUT_OF_HOST_MEMORY; goto fail; }
    vkGetPhysicalDeviceQueueFamilyProperties(context->physical, &family_count, families);
    context->family = UINT32_MAX;
    for (index = 0u; index < family_count; ++index) {
        if ((families[index].queueFlags & VK_QUEUE_GRAPHICS_BIT) != 0u &&
            families[index].queueCount > 0u) {
            context->family = index;
            break;
        }
    }
    free(families);
    families = NULL;
    if (context->family == UINT32_MAX) goto fail;

    memset(&queue_info, 0, sizeof queue_info);
    queue_info.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queue_info.queueFamilyIndex = context->family;
    queue_info.queueCount = 1u;
    queue_info.pQueuePriorities = &priority;
    memset(&device_info, 0, sizeof device_info);
    device_info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    device_info.queueCreateInfoCount = 1u;
    device_info.pQueueCreateInfos = &queue_info;
    status = vkCreateDevice(context->physical, &device_info, NULL, &context->device);
    if (status != VK_SUCCESS) goto fail;
    vkGetDeviceQueue(context->device, context->family, 0u, &context->queue);
    memset(&pool_info, 0, sizeof pool_info);
    pool_info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    pool_info.queueFamilyIndex = context->family;
    pool_info.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    status = vkCreateCommandPool(context->device, &pool_info, NULL, &context->pool);
    if (status != VK_SUCCESS) goto fail;

    vkGetPhysicalDeviceProperties(context->physical, &properties);
    memset(&backend->info, 0, sizeof backend->info);
    backend->info.backend = REAPER_UI_GPU_VULKAN;
    copy_name(backend->info.device_name, sizeof backend->info.device_name, properties.deviceName);
    (void)snprintf(backend->info.api_version, sizeof backend->info.api_version,
                   "%u.%u.%u", VK_VERSION_MAJOR(properties.apiVersion),
                   VK_VERSION_MINOR(properties.apiVersion), VK_VERSION_PATCH(properties.apiVersion));
    backend->info.vendor_id = properties.vendorID;
    backend->info.device_id = properties.deviceID;
    backend->info.max_texture_dimension_2d = properties.limits.maxImageDimension2D;
    backend->info.hardware_accelerated = properties.deviceType != VK_PHYSICAL_DEVICE_TYPE_CPU;
    backend->info.graphics_queue = 1;
    backend->info.compute_queue = 1;
    backend->native = context;
    return REAPER_UI_GPU_OK;

fail:
    if (families != NULL) free(families);
    if (context->device != VK_NULL_HANDLE) vkDestroyDevice(context->device, NULL);
    if (context->instance != VK_NULL_HANDLE) vkDestroyInstance(context->instance, NULL);
    free(context);
    return status == VK_ERROR_OUT_OF_HOST_MEMORY ? REAPER_UI_GPU_OUT_OF_MEMORY :
           REAPER_UI_GPU_DEVICE_UNAVAILABLE;
}

ReaperUiGpuResult reaper_ui_gpu_vulkan_submit(ReaperUiGpuBackendDevice *backend) {
    VulkanContext *context;
    VkCommandBufferAllocateInfo allocate_info;
    VkCommandBuffer command;
    VkCommandBufferBeginInfo begin_info;
    VkSubmitInfo submit_info;
    VkFenceCreateInfo fence_info;
    VkFence fence = VK_NULL_HANDLE;
    VkResult status;
    if (backend == NULL || backend->native == NULL) return REAPER_UI_GPU_INVALID_ARGUMENT;
    context = (VulkanContext *)backend->native;
    memset(&allocate_info, 0, sizeof allocate_info);
    allocate_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocate_info.commandPool = context->pool;
    allocate_info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocate_info.commandBufferCount = 1u;
    status = vkAllocateCommandBuffers(context->device, &allocate_info, &command);
    if (status != VK_SUCCESS) return REAPER_UI_GPU_COMMAND_FAILED;
    memset(&begin_info, 0, sizeof begin_info);
    begin_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    begin_info.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    status = vkBeginCommandBuffer(command, &begin_info);
    if (status == VK_SUCCESS) {
        vkCmdPipelineBarrier(command, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
            VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0u, 0u, NULL, 0u, NULL, 0u, NULL);
        status = vkEndCommandBuffer(command);
    }
    if (status == VK_SUCCESS) {
        memset(&fence_info, 0, sizeof fence_info);
        fence_info.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        status = vkCreateFence(context->device, &fence_info, NULL, &fence);
    }
    if (status == VK_SUCCESS) {
        memset(&submit_info, 0, sizeof submit_info);
        submit_info.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        submit_info.commandBufferCount = 1u;
        submit_info.pCommandBuffers = &command;
        status = vkQueueSubmit(context->queue, 1u, &submit_info, fence);
        if (status == VK_SUCCESS)
            status = vkWaitForFences(context->device, 1u, &fence, VK_TRUE, UINT64_MAX);
    }
    if (fence != VK_NULL_HANDLE) vkDestroyFence(context->device, fence, NULL);
    vkFreeCommandBuffers(context->device, context->pool, 1u, &command);
    return status == VK_SUCCESS ? REAPER_UI_GPU_OK : REAPER_UI_GPU_COMMAND_FAILED;
}

void reaper_ui_gpu_vulkan_close(ReaperUiGpuBackendDevice *backend) {
    VulkanContext *context;
    if (backend == NULL || backend->native == NULL) return;
    context = (VulkanContext *)backend->native;
    if (context->device != VK_NULL_HANDLE) (void)vkDeviceWaitIdle(context->device);
    if (context->pool != VK_NULL_HANDLE) vkDestroyCommandPool(context->device, context->pool, NULL);
    if (context->device != VK_NULL_HANDLE) vkDestroyDevice(context->device, NULL);
    if (context->instance != VK_NULL_HANDLE) vkDestroyInstance(context->instance, NULL);
    free(context);
    backend->native = NULL;
}
