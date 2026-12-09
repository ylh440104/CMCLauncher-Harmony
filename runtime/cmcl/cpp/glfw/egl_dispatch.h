#pragma once

#include "../platform/gl_host.h"
#include "../platform/system_egl.h"
#include "../platform/native_gl.h"
#include "../platform/egl_provider_dispatch.h"
#include "../platform/graphics_runtime_binding.h"
#include <cstdlib>
#include <utility>

namespace cmcl::desktop {
/** 从已冻结注册表取得 provider 公开 client API。MG 的 GLES、MobileGL 的 Vulkan
 * 是 provider 内部 transport，不替代游戏 context 的桌面请求与实际授予身份。
 */
inline bool UsesDesktopOpenGlContext() {
    const auto* runtime = cmcl::graphics::RequireGraphicsRuntime();
    return runtime && runtime->desktopGl();
}
/** 名称判断只读冻结后的身份，不重新消费环境；用于生命周期适配器的确切实现分支。 */
inline bool RuntimeProfileIs(const char* id) {
    const auto* runtime = cmcl::graphics::RequireGraphicsRuntime();
    return runtime && runtime->is(id);
}
// 生命周期事务一次取得同一 provider 的函数表，保证 GLES parking 也经过 MG wrapper。
// 计划已经在启动边界锁存；函数表只用于当前事务，不跨进程缓存或降级到其他 provider。
inline SystemEglApi LifecycleEglApi() {
    const auto* runtime = cmcl::graphics::RequireGraphicsRuntime();
    return runtime ? runtime->egl : SystemEglApi{};
}

template<typename Function, typename... Args>
auto DispatchEgl(const char* name, Function SystemEglApi::*member, Args... args)
    -> decltype(std::declval<Function>()(args...)) {
    (void)name;
    const auto* runtime = cmcl::graphics::RequireGraphicsRuntime();
    const Function function = runtime ? runtime->egl.*member : nullptr;
    return function ? function(args...) : decltype(function(args...)){};
}
}
#define CMCL_DISPATCH_EGL(name, ...) ::cmcl::desktop::DispatchEgl(#name, &::cmcl::desktop::SystemEglApi::name, __VA_ARGS__)
#define eglGetDisplay(...) CMCL_DISPATCH_EGL(eglGetDisplay, __VA_ARGS__)
#define eglInitialize(...) CMCL_DISPATCH_EGL(eglInitialize, __VA_ARGS__)
#define eglBindAPI(...) CMCL_DISPATCH_EGL(eglBindAPI, __VA_ARGS__)
#define eglChooseConfig(...) CMCL_DISPATCH_EGL(eglChooseConfig, __VA_ARGS__)
#define eglGetConfigAttrib(...) CMCL_DISPATCH_EGL(eglGetConfigAttrib, __VA_ARGS__)
#define eglCreateContext(...) CMCL_DISPATCH_EGL(eglCreateContext, __VA_ARGS__)
#define eglCreateWindowSurface(...) CMCL_DISPATCH_EGL(eglCreateWindowSurface, __VA_ARGS__)
#define eglCreatePbufferSurface(...) CMCL_DISPATCH_EGL(eglCreatePbufferSurface, __VA_ARGS__)
#define eglDestroySurface(...) CMCL_DISPATCH_EGL(eglDestroySurface, __VA_ARGS__)
#define eglDestroyContext(...) CMCL_DISPATCH_EGL(eglDestroyContext, __VA_ARGS__)
#define eglMakeCurrent(...) CMCL_DISPATCH_EGL(eglMakeCurrent, __VA_ARGS__)
#define eglGetCurrentContext() ::cmcl::desktop::DispatchEgl("eglGetCurrentContext", &::cmcl::desktop::SystemEglApi::eglGetCurrentContext)
#define eglGetCurrentDisplay() ::cmcl::desktop::DispatchEgl("eglGetCurrentDisplay", &::cmcl::desktop::SystemEglApi::eglGetCurrentDisplay)
#define eglGetCurrentSurface(...) CMCL_DISPATCH_EGL(eglGetCurrentSurface, __VA_ARGS__)
#define eglSwapBuffers(...) CMCL_DISPATCH_EGL(eglSwapBuffers, __VA_ARGS__)
#define eglSwapInterval(...) CMCL_DISPATCH_EGL(eglSwapInterval, __VA_ARGS__)
#define eglQuerySurface(...) CMCL_DISPATCH_EGL(eglQuerySurface, __VA_ARGS__)
#define eglQueryString(...) CMCL_DISPATCH_EGL(eglQueryString, __VA_ARGS__)
#define eglGetError() ::cmcl::desktop::DispatchEgl("eglGetError", &::cmcl::desktop::SystemEglApi::eglGetError)
#define eglTerminate(...) CMCL_DISPATCH_EGL(eglTerminate, __VA_ARGS__)
