#pragma once
#include "../glfw/cmcl_native_window_lease_broker_abi.h"
#include <stdint.h>

#if defined(_WIN32) && defined(CMCL_VK_BUILD_DLL)
#define CMCL_VK_EXPORT __declspec(dllexport)
#elif defined(_WIN32)
#define CMCL_VK_EXPORT
#else
#define CMCL_VK_EXPORT __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

// The loader/session DSO has no dependency on GLFW, EGL or MobileGlues. Handles
// cross this ABI as pointer/uint64_t values; Vulkan resource owners retain their
// original allocation callbacks. Admission is set only by the native launcher.
CMCL_VK_EXPORT int cmclVulkanSetAdmission(int admitted, const char* profile, const char* requirement);
CMCL_VK_EXPORT int cmclVulkanAdmissionGranted(void);
CMCL_VK_EXPORT int cmclVulkanSetLoader(void* getInstanceProcAddr);
CMCL_VK_EXPORT void* cmclVulkanGetInstanceProcAddr(void* instance, const char* name);
CMCL_VK_EXPORT void* cmclVulkanGetDeviceProcAddr(void* device, const char* name);
CMCL_VK_EXPORT const char* const* cmclVulkanRequiredExtensions(uint32_t* count);
CMCL_VK_EXPORT int cmclVulkanCreateSurface(void* instance, uint64_t windowId,
    const CmclNativeWindowLeaseBrokerV2* broker, const void* allocator, uint64_t* surface);
CMCL_VK_EXPORT int cmclVulkanWindowHasLiveSurface(uint64_t windowId);

typedef struct CmclVulkanWsiStats {
    uint32_t structSize;
    uint64_t created;
    uint64_t destroyed;
    uint64_t live;
    uint64_t rejected;
} CmclVulkanWsiStats;
CMCL_VK_EXPORT int cmclVulkanGetStats(CmclVulkanWsiStats* stats);

#ifdef __cplusplus
}
#endif
