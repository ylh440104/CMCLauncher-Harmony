#ifndef CMCL_INPUT_SURFACE_CONTEXT_SNAPSHOT_H
#define CMCL_INPUT_SURFACE_CONTEXT_SNAPSHOT_H
#include "cmcl_input_event.h"

#ifdef __cplusplus
extern "C" {
#endif
// 仅libcmcl_input_runtime内部跨C/C++调用，版本脚本不导出；frontend必须走下面owner委派入口。
int cmcl_input_owner_read_surface_context(CmclInputSurfaceContextPayload* outContext);
// 私有追加能力：读当前owner的元数据基线，不扩大公开104B snapshot或host函数表。
// 返回1才有current context，其余情况清出参；consumer已有有序cache时只合并同identity的Hz。
#if defined(__GNUC__)
__attribute__((visibility("default")))
#endif
int inputBridge_readSurfaceContextV1(CmclInputSurfaceContextPayload* outContext);
#ifdef __cplusplus
}
#endif
#endif
