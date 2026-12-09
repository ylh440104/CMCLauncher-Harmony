#include "gl_host.h"
#include <dlfcn.h>
#include <cstring>

extern "C" int cmclGlHostInitializeV1(CmclGlHostInitReportV1* report) {
    if (report && report->structSize >= sizeof(CmclGlHostInitReportV1)) {
        report->abiVersion = 1; report->state = 1; report->error = 0;
        std::strncpy(report->stage, "desktop-system-provider", sizeof(report->stage) - 1);
        report->stage[sizeof(report->stage) - 1] = 0;
    }
    return 1;
}
extern "C" int cmclGlHostGetInitReportV1(CmclGlHostInitReportV1* report) {
    return cmclGlHostInitializeV1(report);
}
extern "C" void* cmclGlHostGetProcAddressV1(const char* name) {
    if (!name) return nullptr;
    static void* library = dlopen("libGLv4.so", RTLD_NOW | RTLD_LOCAL);
    return library ? dlsym(library, name) : nullptr;
}
extern "C" void* cmclGlHostGetEglProcAddressV1(const char* name) {
    return cmclGlHostGetProcAddressV1(name);
}
extern "C" const char* cmclGlHostSourceIdentityV1(void) {
    return "system-desktop-provider";
}
