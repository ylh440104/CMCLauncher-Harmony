#ifndef CMCL_INPUT_API_H
#define CMCL_INPUT_API_H

#include "cmcl_input_event.h"

#ifdef __cplusplus
extern "C" {
#endif

#define CMCL_INPUT_HOST_API_MAGIC 0x414D434Cu
#define CMCL_INPUT_HOST_API_VERSION 1u
// generation 标识稳定前缀 ABI；追加尾表必须另有能力位和长度检查。会话与句柄隔离
// 生命周期，描述符地址识别 owner 更换。不得仅凭 generation 猜测尾部存在。
#define CMCL_INPUT_HOST_API_GENERATION 1ull
#define CMCL_INPUT_CAP_TYPED_EVENTS (1u << 0)
#define CMCL_INPUT_CAP_MULTI_CONSUMER (1u << 1)
#define CMCL_INPUT_CAP_OVERFLOW_RESET (1u << 2)
#define CMCL_INPUT_CAP_OWNED_TEXT_PACKETS (1u << 3)
#define CMCL_INPUT_CAP_SESSION_EPOCHS (1u << 4)
#define CMCL_INPUT_CAP_HOST_GENERATION (1u << 5)
#define CMCL_INPUT_CAP_EXPECTED_EPOCHS (1u << 6)
#define CMCL_INPUT_CAP_ATOMIC_TEXT_PACKETS (1u << 7)
#define CMCL_INPUT_CAP_CONSUMER_BASELINE (1u << 8)
#define CMCL_INPUT_CAP_SURFACE_FIELD_VALIDITY (1u << 9)
// Transitional Phase 3 source-plane selection. The XComponent-owning host
// latches the startup request once into its table, so platform producers and a
// GLFW consumer in another linker namespace read one immutable decision.
#define CMCL_INPUT_CAP_GLFW_TYPED_PHYSICAL_ROUTE (1u << 10)
// The host replaces ownerless/duplicate physical edges with
// CMCL_INPUT_EVENT_DIAGNOSTIC_DROP. A new consumer must require this bit:
// EVENT_ABI_VERSION alone cannot distinguish an older core that silently
// accepted and discarded the same edge before it ever reached a consumer.
#define CMCL_INPUT_CAP_DIAGNOSTIC_DROP (1u << 11)
// The host gates startup-latched typed physical packets on an explicitly
// baselined backend consumer and supports READY/RETIRE/ABANDON through the
// submit-only BACKEND_CONSUMER_STATE control event.
#define CMCL_INPUT_CAP_BACKEND_CONSUMER_READY (1u << 12)
// Build-time evidence gate for usable pointer-relative movement.  This bit does
// NOT assert hardware-raw semantics: API 22-25 rawDelta values are still scaled
// by the system display-size ratio.  The old public name is retained as an ABI
// source alias, but new code must use VERIFIED_POINTER_RELATIVE.
#define CMCL_INPUT_CAP_VERIFIED_POINTER_RELATIVE (1u << 13)
#define CMCL_INPUT_CAP_VERIFIED_RAW_RELATIVE \
    CMCL_INPUT_CAP_VERIFIED_POINTER_RELATIVE
// Build-time evidence gate for native XComponent absolute coordinates bound to
// one retained NativeWindow publication and one core surface epoch.  The bit is
// published only when the typed physical route is selected and the verified
// absolute consumer is compiled in.  Its absence must leave key/button/wheel
// support unchanged while POINTER_ABSOLUTE remains fail-closed.
#define CMCL_INPUT_CAP_GLFW_TYPED_PHYSICAL_ABSOLUTE_ROUTE (1u << 14)
// Independent API 26 declaration for complete hardware rawDelta semantics and
// the GLFW_RAW_MOUSE_MOTION public contract.  It is valid only together with
// the typed route and VERIFIED_POINTER_RELATIVE; consumers must check all three.
#define CMCL_INPUT_CAP_GLFW_API26_RAW_MOUSE_MOTION (1u << 15)
// Optional additive V1 field semantics: CmclInputEventHeader.deviceClass uses
// the former reserved1 slot. This bit is intentionally not part of
// CMCL_INPUT_HOST_REQUIRED_CAPABILITIES_V1; a new producer can degrade to
// UNKNOWN against an older host without rejecting the entire V1 table.
#define CMCL_INPUT_CAP_DEVICE_CLASS (1u << 16)
// Optional additive V1 event semantics for
// CMCL_INPUT_EVENT_SURFACE_CONTEXT_CHANGED.  It is intentionally not required
// by CMCL_INPUT_HOST_REQUIRED_CAPABILITIES_V1 so older V1 hosts remain usable.
#define CMCL_INPUT_CAP_SURFACE_CONTEXT (1u << 17)
// Optional additive V1 typed text-session ownership.  Text payloads reuse their
// former reserved tails for textSessionId and eventType 19 carries begin/end/
// abort without growing the frozen function table.
#define CMCL_INPUT_CAP_TEXT_INPUT_SESSION (1u << 18)
// 消费者局部退休及背压隔离：存在其它 READY 消费者时，RETIRE/ABANDON 和
// 落后投递恢复只改变目标消费者，不清兄弟消费者仍使用的 held/capture/text。
// 这是追加能力语义，不改变V1函数表/事件布局；最后active及真实生命周期仍全局收口。
#define CMCL_INPUT_CAP_CONSUMER_ISOLATION (1u << 19)
// 可选有序尾表：只有同时满足能力位、structSize 和非空指针才允许调用。
#define CMCL_INPUT_CAP_INTERACTION_ORDER (1u << 20)
// RESET 使用原有 payload 空间携带局部范围及权威代次，事件总长和已有字段偏移不变。
#define CMCL_INPUT_CAP_RESET_AUTHORITY_EPOCH (1u << 21)

#define CMCL_INPUT_OK 0
#define CMCL_INPUT_EMPTY 1
#define CMCL_INPUT_OVERFLOW_RESET 2
#define CMCL_INPUT_DRAIN_REQUIRED 3
#define CMCL_INPUT_ERROR_INVALID_ARGUMENT (-1)
#define CMCL_INPUT_ERROR_ABI_MISMATCH (-2)
#define CMCL_INPUT_ERROR_NOT_FOUND (-3)
#define CMCL_INPUT_ERROR_SESSION (-4)
#define CMCL_INPUT_ERROR_STALE (-5)
#define CMCL_INPUT_ERROR_BUFFER_TOO_SMALL (-6)
#define CMCL_INPUT_ERROR_UNFOCUSED (-7)
#define CMCL_INPUT_ERROR_RESOURCE_EXHAUSTED (-8)
#define CMCL_INPUT_ERROR_BACKEND_NOT_READY (-9)

typedef uint64_t CmclInputConsumerHandle;

typedef struct CmclInputSnapshotV1 {
    uint16_t abiVersion;
    uint16_t structSize;
    // Reuses the V1 reserved prefix without changing the 104-byte ABI.  A late
    // backend consumer needs the complete capture tuple, not only active, or an
    // already-granted capture can remain invisible forever after baseline.
    uint32_t captureRequested;
    uint64_t sessionEpoch;
    uint64_t focusEpoch;
    uint64_t surfaceEpoch;
    uint64_t heldControlCount;
    uint64_t consumerCount;
    uint64_t queuedEventCount;
    uint64_t queueCapacity;
    uint64_t overflowResetCount;
    uint64_t blobBytes;
    uint64_t blobCapacity;
    uint32_t focused;
    uint32_t captureActive;
    uint32_t sessionActive;
    uint32_t captureReason;
} CmclInputSnapshotV1;
typedef struct CmclInputHostApiV1 {
    uint32_t magic;
    uint32_t abiVersion;
    uint32_t structSize;
    uint32_t capabilityBits;
    uint64_t generation;

    int32_t (*beginSession)(uint64_t* outSessionEpoch);
    int32_t (*endSession)(uint64_t sessionEpoch);
    int32_t (*submitEvent)(const CmclInputEvent* event);
    int32_t (*submitBatch)(const CmclInputEvent* events, uint32_t count);
    int32_t (*submitTextPacket)(const CmclInputEvent* event,
                                const uint8_t* bytes, uint32_t byteCount);
    int32_t (*publishSurface)(const CmclInputSurfacePayload* surface);
    int32_t (*publishFocus)(uint32_t focused);
    int32_t (*publishDeviceChange)(uint64_t deviceId, uint32_t change,
                                   uint32_t capabilities);
    int32_t (*requestReset)(uint32_t reason);
    int32_t (*openConsumer)(CmclInputConsumerHandle* outConsumer);
    int32_t (*nextEvent)(CmclInputConsumerHandle consumer,
                         CmclInputEvent* outEvent);
    int32_t (*readPacketBlob)(CmclInputConsumerHandle consumer,
                              const CmclInputBlobRef* blob,
                              uint8_t* outBytes, uint32_t outCapacity,
                              uint32_t* outByteCount);
    int32_t (*releasePacket)(CmclInputConsumerHandle consumer,
                             uint64_t packetId);
    int32_t (*closeConsumer)(CmclInputConsumerHandle consumer);
    int32_t (*getSnapshot)(CmclInputSnapshotV1* outSnapshot);
    // V1 原有 144 字节前缀保持不变；尾部为显式能力协商的扩展。maxOrder 是本轮
    // 允许消费的最后一个交互序号；更新的记录留在 host，含 blob 所有权，不做先取后退。
    int32_t (*nextOrderedEvent)(CmclInputConsumerHandle consumer,
                               CmclInputEvent* outEvent, uint64_t maxOrder,
                               uint64_t* outOrder);
    int32_t (*peekEventOrder)(CmclInputConsumerHandle consumer, uint64_t* outOrder);
    uint64_t (*interactionFence)(void);
} CmclInputHostApiV1;
#define CMCL_INPUT_HOST_API_V1_PREFIX_SIZE offsetof(CmclInputHostApiV1, nextOrderedEvent)
// 本函数只读前缀后才读尾部，兼容仍仅提供原 V1 表的外部消费者/宿主。
static inline int cmclInputHasInteractionOrder(const CmclInputHostApiV1* api) {
    return api && (api->capabilityBits & CMCL_INPUT_CAP_INTERACTION_ORDER) != 0u &&
        api->structSize >= sizeof(CmclInputHostApiV1) && api->nextOrderedEvent &&
        api->peekEventOrder && api->interactionFence;
}

#if defined(_WIN32)
#  if defined(CMCL_INPUT_HOST_EXPORTS)
#    define CMCL_INPUT_PUBLIC __declspec(dllexport)
#  else
#    define CMCL_INPUT_PUBLIC
#  endif
#elif defined(__GNUC__)
#  define CMCL_INPUT_PUBLIC __attribute__((visibility("default")))
#else
#  define CMCL_INPUT_PUBLIC
#endif

CMCL_INPUT_PUBLIC const CmclInputHostApiV1* cmclInputGetHostApiV1(void);
// 返回本映像编译能力和授权证据标记；只读、静态存储，不读取设备能力或环境覆盖。
CMCL_INPUT_PUBLIC const char* cmclInputRuntimeBuildIdentityV1(void);

#ifdef __cplusplus
}  // extern "C"
#define CMCL_INPUT_STATIC_ASSERT(c, m) static_assert((c), m)
#else
#define CMCL_INPUT_JOIN_INNER(a, b) a##b
#define CMCL_INPUT_JOIN(a, b) CMCL_INPUT_JOIN_INNER(a, b)
#define CMCL_INPUT_STATIC_ASSERT(c, m) \
    typedef char CMCL_INPUT_JOIN(cmcl_input_static_assert_, __LINE__)[(c) ? 1 : -1]
#endif

CMCL_INPUT_STATIC_ASSERT(offsetof(CmclInputSnapshotV1, sessionEpoch) == 8, "snapshot prefix changed");
CMCL_INPUT_STATIC_ASSERT(offsetof(CmclInputSnapshotV1, captureRequested) == 4,
                         "snapshot capture request offset changed");
CMCL_INPUT_STATIC_ASSERT(offsetof(CmclInputSnapshotV1, captureReason) == 100,
                         "snapshot capture reason offset changed");
CMCL_INPUT_STATIC_ASSERT(sizeof(CmclInputSnapshotV1) == 104, "snapshot ABI changed");
CMCL_INPUT_STATIC_ASSERT(offsetof(CmclInputHostApiV1, generation) == 16, "generation offset changed");
CMCL_INPUT_STATIC_ASSERT(offsetof(CmclInputHostApiV1, beginSession) == 24, "function table prefix changed");
#if UINTPTR_MAX == UINT64_MAX
CMCL_INPUT_STATIC_ASSERT(CMCL_INPUT_HOST_API_V1_PREFIX_SIZE == 144, "64-bit API table ABI changed");
CMCL_INPUT_STATIC_ASSERT(offsetof(CmclInputHostApiV1, submitTextPacket) == 56, "text API offset changed");
CMCL_INPUT_STATIC_ASSERT(offsetof(CmclInputHostApiV1, readPacketBlob) == 112, "blob API offset changed");
#endif
#undef CMCL_INPUT_STATIC_ASSERT
#ifndef __cplusplus
#undef CMCL_INPUT_JOIN
#undef CMCL_INPUT_JOIN_INNER
#endif

#endif
