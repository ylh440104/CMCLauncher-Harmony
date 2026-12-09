#ifndef CMCL_GRAPHICS_OBSERVATION_ABI_H
#define CMCL_GRAPHICS_OBSERVATION_ABI_H
#include <stdint.h>
#include "graphics_runtime_export.h"
#define CMCL_GRAPHICS_OBSERVER_ENV "CMCL_GRAPHICS_OBSERVER_V1"
#if defined(_WIN32)
#define CMCL_GRAPHICS_OBSERVATION_PUBLIC __declspec(dllexport)
#else
#define CMCL_GRAPHICS_OBSERVATION_PUBLIC __attribute__((visibility("default")))
#endif
#ifdef __cplusplus
extern "C" {
#endif
// 输入订阅者只推进对应窗口的呈现屏障，不得递归报告呈现。回调必须在进程期保持有效，
// 由实际输入 owner 注册；window/generation 是本次呈现的身份，0 表示旧兼容入口未提供。
typedef void (*CmclGraphicsPresentSinkV1)(uint64_t window, uint64_t generation);
/** 进程期只读观测与呈现分发描述符。跨 linker namespace 与 SDL 使用同一 owner；
 * PID 不匹配先拒绝解引用，调用者不得释放表。图形事实先记录，再通知输入订阅者。
 */
typedef struct CmclGraphicsObserverV1 {
    uint32_t structSize, abiVersion;
    uint64_t processId;
    void (*presented)(const char* provider);
    void (*swapped)(const char* provider, uint64_t elapsedNs, int success, uint32_t error);
    void (*fatal)(const char* stage, uint32_t error, uint64_t generation);
    void (*foreground)(int visible);
    // 返回调用线程借用的字符串，仅有效到该线程下一次snapshot；跨调用比较/保留必须复制。
    const char* (*snapshot)(int failuresOnly);
    // 兼容追加的只读能力尾部；旧SDL只使用上面的前缀，新消费者可在关闭观测时跳过计时。
    int (*samplesEnabled)();
    // 追加尾部：纯观测 presented 前缀保持不变；完整呈现边界调用这里，避免依赖输入 active。
    void (*dispatchPresent)(const char* provider, uint64_t window, uint64_t generation);
    int (*registerPresentSink)(const char* provider, CmclGraphicsPresentSinkV1 sink);
} CmclGraphicsObserverV1;
CMCL_GRAPHICS_OBSERVATION_PUBLIC int cmclGraphicsPublishObserverV1(void);
CMCL_GRAPHICS_OBSERVATION_PUBLIC void cmclGraphicsPresentedV1(const char* provider);
// 返回0表示尚无公共owner；输入兼容入口此时只推进自己的屏障，不能伪造观测已就绪。
CMCL_GRAPHICS_OBSERVATION_PUBLIC int cmclGraphicsDispatchPresentV1(const char* provider, uint64_t window, uint64_t generation);
CMCL_GRAPHICS_OBSERVATION_PUBLIC int cmclGraphicsRegisterPresentSinkV1(const char* provider, CmclGraphicsPresentSinkV1 sink);
CMCL_GRAPHICS_OBSERVATION_PUBLIC void cmclGraphicsSwapV1(const char* provider, uint64_t elapsedNs, int success, uint32_t error);
CMCL_GRAPHICS_OBSERVATION_PUBLIC void cmclGraphicsFatalV1(const char* stage, uint32_t error, uint64_t generation);
CMCL_GRAPHICS_OBSERVATION_PUBLIC void cmclGraphicsForegroundV1(int visible);
CMCL_GRAPHICS_OBSERVATION_PUBLIC const char* cmclGraphicsRuntimeJsonV1(void);
CMCL_GRAPHICS_OBSERVATION_PUBLIC const char* cmclGraphicsFailureJsonV1(void);
CMCL_GRAPHICS_OBSERVATION_PUBLIC int cmclGraphicsObservationEnabledV1(void);
// 正常关闭前查询本进程实际 owner 的呈现与致命故障事实；无需 JSON、图形锁或 current context。
CMCL_GRAPHICS_OBSERVATION_PUBLIC int cmclGraphicsHasUsablePresentationV1(void);
CMCL_GRAPHICS_OBSERVATION_PUBLIC const char* cmclGraphicsBoundProfileV1(void);
CMCL_GRAPHICS_OBSERVATION_PUBLIC const char* cmclGraphicsBoundApiV1(void);
#ifdef __cplusplus
}
#endif
#endif
