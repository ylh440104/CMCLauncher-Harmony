#pragma once
#include <stdint.h>
#if defined(_WIN32)
#define CMCL_GL_HOST_PUBLIC __declspec(dllexport)
#else
#define CMCL_GL_HOST_PUBLIC __attribute__((visibility("default")))
#endif
#ifdef __cplusplus
extern "C" {
#endif
typedef struct CmclGlHostInitReportV1 {
    uint32_t structSize;
    uint32_t abiVersion;
    int32_t state;
    int32_t error;
    char stage[64];
} CmclGlHostInitReportV1;
CMCL_GL_HOST_PUBLIC int cmclGlHostInitializeV1(CmclGlHostInitReportV1* report);
CMCL_GL_HOST_PUBLIC int cmclGlHostGetInitReportV1(CmclGlHostInitReportV1* report);
CMCL_GL_HOST_PUBLIC void* cmclGlHostGetProcAddressV1(const char* name);
CMCL_GL_HOST_PUBLIC void* cmclGlHostGetEglProcAddressV1(const char* name);
CMCL_GL_HOST_PUBLIC const char* cmclGlHostSourceIdentityV1(void);
CMCL_GL_HOST_PUBLIC int cmclGlHostMobileGluesBenchmarkProgressV1(void);
CMCL_GL_HOST_PUBLIC const char* cmclGlHostMobileGluesBenchmarkRunV1(int startSections, int maxSections);
#ifdef __cplusplus
}
#endif
