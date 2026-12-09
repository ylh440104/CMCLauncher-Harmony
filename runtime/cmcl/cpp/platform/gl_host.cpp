#include "gl_host.h"
#include "cmcl_mg_source_identity.h"
#include <MG/init.h>
#include <EGL/egl.h>
#include <cstring>
#include <dlfcn.h>

#ifndef CMCL_MG_BENCHMARK_ENABLED
#define CMCL_MG_BENCHMARK_ENABLED 0
#endif
#if CMCL_MG_BENCHMARK_ENABLED
extern "C" int mg_multidraw_bench_progress(void);
extern "C" const char* mg_multidraw_bench_run(int, int);
#endif

extern "C" void* cmclMgRawGlXGetProcAddress(const char*);
extern "C" void* cmclMgRawGlXGetProcAddressARB(const char*);
extern "C" __eglMustCastToProperFunctionPointerType cmclMgRawEglGetProcAddress(const char*);
extern "C" CMCL_GL_HOST_PUBLIC void* glXGetProcAddress(const char*);
extern "C" CMCL_GL_HOST_PUBLIC void* glXGetProcAddressARB(const char*);

namespace {
void copyReport(CmclGlHostInitReportV1* target, const mg_init_report_v1& source) {
    if (!target || target->structSize < sizeof(CmclGlHostInitReportV1)) return;
    target->structSize = sizeof(CmclGlHostInitReportV1);
    target->abiVersion = 1;
    target->state = source.state;
    target->error = source.error;
    std::memcpy(target->stage, source.stage, sizeof(target->stage));
    target->stage[sizeof(target->stage) - 1] = 0;
}
void* resolverSelf(const char* name) {
    if (!name) return nullptr;
    if (std::strcmp(name, "glXGetProcAddress") == 0) return reinterpret_cast<void*>(&glXGetProcAddress);
    if (std::strcmp(name, "glXGetProcAddressARB") == 0) return reinterpret_cast<void*>(&glXGetProcAddressARB);
    if (std::strcmp(name, "eglGetProcAddress") == 0) return reinterpret_cast<void*>(&eglGetProcAddress);
    return nullptr;
}
void* owned(void* address) {
    if (!address) return nullptr;
    Dl_info owner{}, self{};
    if (!dladdr(address, &owner) || !dladdr(reinterpret_cast<void*>(&cmclGlHostSourceIdentityV1), &self)) return nullptr;
    return owner.dli_fbase == self.dli_fbase ? address : nullptr;
}
}
extern "C" int cmclGlHostInitializeV1(CmclGlHostInitReportV1* report) {
    mg_init_report_v1 value{sizeof(mg_init_report_v1), MG_INIT_ABI_VERSION, MG_INIT_STATE_COLD, MG_INIT_ERROR_NONE, {0}};
    const int ready = mg_initialize_v1(&value);
    copyReport(report, value);
    return ready;
}
extern "C" int cmclGlHostGetInitReportV1(CmclGlHostInitReportV1* report) {
    mg_init_report_v1 value{sizeof(mg_init_report_v1), MG_INIT_ABI_VERSION, MG_INIT_STATE_COLD, MG_INIT_ERROR_NONE, {0}};
    const int state = mg_get_init_report_v1(&value);
    copyReport(report, value);
    return state;
}
extern "C" void* cmclGlHostGetProcAddressV1(const char* name) {
    if (void* self = resolverSelf(name)) return self;
    return name ? owned(cmclMgRawGlXGetProcAddress(name)) : nullptr;
}
extern "C" void* cmclGlHostGetEglProcAddressV1(const char* name) {
    if (void* self = resolverSelf(name)) return self;
    return name ? owned(reinterpret_cast<void*>(cmclMgRawEglGetProcAddress(name))) : nullptr;
}
extern "C" const char* cmclGlHostSourceIdentityV1(void) { return CMCL_MG_BUILD_IDENTITY; }
extern "C" int cmclGlHostMobileGluesBenchmarkProgressV1(void) {
#if CMCL_MG_BENCHMARK_ENABLED
    return mg_multidraw_bench_progress();
#else
    return 0;
#endif
}
extern "C" const char* cmclGlHostMobileGluesBenchmarkRunV1(int startSections, int maxSections) {
#if CMCL_MG_BENCHMARK_ENABLED
    return mg_multidraw_bench_run(startSections, maxSections);
#else
    (void)startSections; (void)maxSections; return nullptr;
#endif
}
extern "C" CMCL_GL_HOST_PUBLIC void* glXGetProcAddress(const char* name) { return cmclGlHostGetProcAddressV1(name); }
extern "C" CMCL_GL_HOST_PUBLIC void* glXGetProcAddressARB(const char* name) { return cmclGlHostGetProcAddressV1(name); }
extern "C" CMCL_GL_HOST_PUBLIC EGLAPI __eglMustCastToProperFunctionPointerType EGLAPIENTRY eglGetProcAddress(const char* name) {
    return reinterpret_cast<__eglMustCastToProperFunctionPointerType>(cmclGlHostGetEglProcAddressV1(name));
}
