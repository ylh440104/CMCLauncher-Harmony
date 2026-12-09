#ifndef CMCL_GRAPHICS_CONTEXT_ABI_H
#define CMCL_GRAPHICS_CONTEXT_ABI_H
#include <stdint.h>
#ifdef __cplusplus
#define CMCL_CONTEXT_DEFAULT(value) = value
#else
#define CMCL_CONTEXT_DEFAULT(value)
#endif

/** 窗口前端与进程owner交换的C资源记录。只包含固定宽度数值、驱动句柄和进程期
 * 字符串指针，不包含std::string、智能指针、互斥或虚函数。调用期间由context owner
 * 线程独占；所有权仍留在窗口会话中，结构本身不取得NativeWindow引用。
 */
typedef struct CmclEglFailureV1 {
    const char* stage CMCL_CONTEXT_DEFAULT("");
    int32_t error CMCL_CONTEXT_DEFAULT(0x3000);
    uint32_t driverFailure CMCL_CONTEXT_DEFAULT(0);
} CmclEglFailureV1;
typedef struct CmclGraphicsContextStateV1 {
    int32_t width CMCL_CONTEXT_DEFAULT(0), height CMCL_CONTEXT_DEFAULT(0), shouldClose CMCL_CONTEXT_DEFAULT(0);
    int32_t swapInterval CMCL_CONTEXT_DEFAULT(0);
    uint32_t swapIntervalSet CMCL_CONTEXT_DEFAULT(0);
    void* display CMCL_CONTEXT_DEFAULT(0);
    void* surface CMCL_CONTEXT_DEFAULT(0);
    void* parkingSurface CMCL_CONTEXT_DEFAULT(0);
    void* context CMCL_CONTEXT_DEFAULT(0);
    void* shareContext CMCL_CONTEXT_DEFAULT(0);
    void* config CMCL_CONTEXT_DEFAULT(0);
    int32_t actualContextMajor CMCL_CONTEXT_DEFAULT(0), actualContextMinor CMCL_CONTEXT_DEFAULT(0);
    int32_t actualContextProfile CMCL_CONTEXT_DEFAULT(0), actualContextFlags CMCL_CONTEXT_DEFAULT(0);
    void* nativeWindow CMCL_CONTEXT_DEFAULT(0);
    int32_t contextOwnerTid CMCL_CONTEXT_DEFAULT(0);
    uint32_t eglSurfaceDetachPending CMCL_CONTEXT_DEFAULT(0), eglTeardownPending CMCL_CONTEXT_DEFAULT(0);
    uint32_t contextLostFatal CMCL_CONTEXT_DEFAULT(0), auxiliary CMCL_CONTEXT_DEFAULT(0);
    uint64_t shareGroup CMCL_CONTEXT_DEFAULT(0), contextPermit CMCL_CONTEXT_DEFAULT(0);
    CmclEglFailureV1 lastFailure;
} CmclGraphicsContextStateV1;

// 请求参数与资源状态分开；create只用context请求，attach只用新窗口及其权威几何。
typedef struct CmclGraphicsContextRequestV1 {
    int32_t major, minor, profile;
    uint32_t forward;
    void* nativeWindow;
    int32_t width, height;
} CmclGraphicsContextRequestV1;
#define CMCL_CONTEXT_CREATE 1u
#define CMCL_CONTEXT_SUSPEND 2u
#define CMCL_CONTEXT_ATTACH 3u
#define CMCL_CONTEXT_DESTROY 4u
// 只读 owner display 快照：无请求、tid 可为0，只写临时 state.display，不创建图形资源。
// 使用既有函数表和结构布局；旧 owner 不认识此 opcode 时必须失败关闭，不借本地缓存。
#define CMCL_CONTEXT_QUERY_DISPLAY 5u
#undef CMCL_CONTEXT_DEFAULT
#endif
