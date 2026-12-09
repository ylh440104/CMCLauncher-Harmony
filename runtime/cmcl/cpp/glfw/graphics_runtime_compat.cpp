// 旧GLFW前缀ABI只保留无状态转发。公共服务实际归属libcmcl_graphics_runtime，
// 不在此处重新解析环境、装载翻译器、创建函数表或维护第二份呈现统计。
#include "../platform/graphics_runtime_binding.h"
#include "../platform/graphics_observation_abi.h"
extern "C" {
CMCL_GRAPHICS_PUBLIC int glfwOHOS_BindGraphicsRuntimeV1(const char* profile, const char* api, char* error, int capacity) {
    return cmclGraphicsBindRuntimeV1(profile, api, error, capacity);
}
CMCL_GRAPHICS_PUBLIC void* glfwOHOS_GraphicsGlProcV1(const char* name) { return cmclGraphicsGlProcV1(name); }
CMCL_GRAPHICS_PUBLIC void* glfwOHOS_GraphicsEglProcV1(const char* name) { return cmclGraphicsEglProcV1(name); }
CMCL_GRAPHICS_PUBLIC const char* glfwOHOS_GraphicsBoundProfileV1() { return cmclGraphicsBoundProfileV1(); }
CMCL_GRAPHICS_PUBLIC const char* glfwOHOS_GraphicsBoundApiV1() { return cmclGraphicsBoundApiV1(); }
CMCL_GRAPHICS_PUBLIC int glfwOHOS_PublishGraphicsObserverV1() { return cmclGraphicsPublishObserverV1(); }
CMCL_GRAPHICS_PUBLIC void glfwOHOS_GraphicsPresentedV1(const char* provider) { cmclGraphicsPresentedV1(provider); }
CMCL_GRAPHICS_PUBLIC void glfwOHOS_GraphicsSwapV1(const char* provider, uint64_t elapsed, int success, uint32_t error) {
    cmclGraphicsSwapV1(provider, elapsed, success, error);
}
CMCL_GRAPHICS_PUBLIC void glfwOHOS_GraphicsFatalV1(const char* stage, uint32_t error, uint64_t generation) {
    cmclGraphicsFatalV1(stage, error, generation);
}
CMCL_GRAPHICS_PUBLIC void glfwOHOS_GraphicsForegroundV1(int visible) { cmclGraphicsForegroundV1(visible); }
CMCL_GRAPHICS_PUBLIC const char* glfwOHOS_GraphicsRuntimeJsonV1() { return cmclGraphicsRuntimeJsonV1(); }
CMCL_GRAPHICS_PUBLIC const char* glfwOHOS_GraphicsFailureJsonV1() { return cmclGraphicsFailureJsonV1(); }
}
