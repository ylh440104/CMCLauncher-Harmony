#ifndef CMCL_INPUT_EVENT_H
#define CMCL_INPUT_EVENT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CMCL_INPUT_EVENT_ABI_VERSION 1u
#define CMCL_INPUT_EVENT_FLAG_SYNTHETIC (1u << 0)
#define CMCL_INPUT_EVENT_FLAG_PRECISE (1u << 1)
// A physical button edge carrying this flag is position-bound: its producer
// submitted the edge immediately after a POINTER_ABSOLUTE event in the same
// atomic batch. Consumers must authorize it with that exact preceding sample.
// Button-only routes (notably grabbed-mode input) deliberately leave it clear;
// the process-wide absolute capability is not evidence that every button edge
// belongs to an absolute transaction.
#define CMCL_INPUT_EVENT_FLAG_ABSOLUTE_POSITION_BOUND (1u << 2)
// POINTER_RELATIVE carries complete hardware movement counts as defined by the
// API 26 rawDelta contract.  Absence means only "relative movement": API 22-25
// values are display-size scaled and must never be advertised as GLFW Raw Input.
#define CMCL_INPUT_EVENT_FLAG_HARDWARE_RAW (1u << 3)
// The producer supplied a platform event timestamp in the same monotonic
// nanosecond domain documented by ArkUI BaseEvent/UIInputEvent.  Core preserves
// it while enforcing non-decreasing delivery order.  When absent, core stamps
// the transaction time as before.  Synthetic recovery records always clear this
// flag because they do not correspond to the original hardware sample.
#define CMCL_INPUT_EVENT_FLAG_PLATFORM_TIMESTAMP (1u << 4)

#define CMCL_INPUT_SURFACE_FIELD_DIMENSIONS (1u << 0)
#define CMCL_INPUT_SURFACE_FIELD_TRANSFORM (1u << 1)
#define CMCL_INPUT_SURFACE_FIELD_DENSITY (1u << 2)
#define CMCL_INPUT_SURFACE_FIELD_PUBLICATION_GENERATION (1u << 3)
#define CMCL_INPUT_SURFACE_FIELD_ALL \
    (CMCL_INPUT_SURFACE_FIELD_DIMENSIONS | \
     CMCL_INPUT_SURFACE_FIELD_TRANSFORM | \
     CMCL_INPUT_SURFACE_FIELD_DENSITY | \
     CMCL_INPUT_SURFACE_FIELD_PUBLICATION_GENERATION)

#define CMCL_INPUT_SOURCE_UNKNOWN 0u
#define CMCL_INPUT_SOURCE_KEYBOARD 1u
#define CMCL_INPUT_SOURCE_MOUSE 2u
#define CMCL_INPUT_SOURCE_TOUCHPAD 3u
#define CMCL_INPUT_SOURCE_TOUCH 4u
#define CMCL_INPUT_SOURCE_PEN 5u
#define CMCL_INPUT_SOURCE_IME 6u
#define CMCL_INPUT_SOURCE_VIRTUAL 7u
#define CMCL_INPUT_SOURCE_SYNTHETIC 8u

// Physical pointer device class. This is deliberately independent from
// `source`: source says which neutral event source produced a packet, while
// deviceClass says whether a physical pointer is a mouse or touchpad. Values are
// append-only wire ABI. Unknown is the safe value for older producers and for
// XComponent's legacy mouse callback, whose public structure exposes no device
// identity or tool class.
#define CMCL_INPUT_DEVICE_CLASS_UNKNOWN 0u
#define CMCL_INPUT_DEVICE_CLASS_MOUSE 1u
#define CMCL_INPUT_DEVICE_CLASS_TOUCHPAD 2u
#define CMCL_INPUT_DEVICE_CLASS_COUNT 3u

#define CMCL_INPUT_EVENT_PHYSICAL_KEY 1u
#define CMCL_INPUT_EVENT_POINTER_ABSOLUTE 2u
#define CMCL_INPUT_EVENT_POINTER_RELATIVE 3u
#define CMCL_INPUT_EVENT_POINTER_BUTTON 4u
#define CMCL_INPUT_EVENT_POINTER_WHEEL 5u
#define CMCL_INPUT_EVENT_FOCUS_CHANGED 6u
#define CMCL_INPUT_EVENT_DEVICE_CHANGED 7u
#define CMCL_INPUT_EVENT_CAPTURE_CHANGED 8u
#define CMCL_INPUT_EVENT_SURFACE_CHANGED 9u
#define CMCL_INPUT_EVENT_RESET 10u
#define CMCL_INPUT_EVENT_POINTER_ENTER 11u
#define CMCL_INPUT_EVENT_TEXT_COMMIT 12u
#define CMCL_INPUT_EVENT_TEXT_EDITING 13u
#define CMCL_INPUT_EVENT_TEXT_CANDIDATES 14u
#define CMCL_INPUT_EVENT_TEXT_SELECTION 15u
// Core-generated observability for a physical edge that is intentionally not
// applied. This is an additive V1 event: older consumers safely ignore its
// unknown eventType, while the fixed 120-byte event layout remains unchanged.
#define CMCL_INPUT_EVENT_DIAGNOSTIC_DROP 16u
// Submit-only control packet.  It is consumed by the host core and is never
// assigned a sequence or delivered to ordinary consumers.  Keeping lifecycle
// control in the fixed event envelope avoids growing the V1 function table.
#define CMCL_INPUT_EVENT_BACKEND_CONSUMER_STATE 17u
// Current game-window facts published independently from the native render
// surface.  This is an additive V1 event: the fixed event envelope remains
// 120 bytes and older consumers safely ignore eventType 18.
#define CMCL_INPUT_EVENT_SURFACE_CONTEXT_CHANGED 18u
// Additive V1 lifecycle for the single process-wide typed text owner.  The
// fixed 120-byte event envelope is unchanged; older consumers safely ignore
// eventType 19 and the capability bit advertises the new semantics.
#define CMCL_INPUT_EVENT_TEXT_SESSION_CHANGED 19u

#define CMCL_INPUT_TEXT_SESSION_STARTED 1u
#define CMCL_INPUT_TEXT_SESSION_ENDED 2u
#define CMCL_INPUT_TEXT_SESSION_ABORTED 3u

#define CMCL_INPUT_TEXT_SESSION_REASON_NONE 0u
#define CMCL_INPUT_TEXT_SESSION_REASON_EXPLICIT 1u
#define CMCL_INPUT_TEXT_SESSION_REASON_FOCUS_LOST 2u
#define CMCL_INPUT_TEXT_SESSION_REASON_SURFACE_LOST 3u
#define CMCL_INPUT_TEXT_SESSION_REASON_RESET 4u
#define CMCL_INPUT_TEXT_SESSION_REASON_INPUT_SESSION_ENDED 5u

// CmclInputSurfaceContextPayload.validFields.  These bits mirror
// gamecontrol/InputSurfaceContext.ets and are append-only wire ABI.
#define CMCL_INPUT_SURFACE_CONTEXT_FIELD_WINDOW (1u << 0)
#define CMCL_INPUT_SURFACE_CONTEXT_FIELD_DISPLAY (1u << 1)
#define CMCL_INPUT_SURFACE_CONTEXT_FIELD_RECT (1u << 2)
#define CMCL_INPUT_SURFACE_CONTEXT_FIELD_DENSITY (1u << 3)
#define CMCL_INPUT_SURFACE_CONTEXT_FIELD_TRANSFORM (1u << 4)
#define CMCL_INPUT_SURFACE_CONTEXT_FIELD_REFRESH_RATE (1u << 5)
#define CMCL_INPUT_SURFACE_CONTEXT_FIELD_ALL                            \
    (CMCL_INPUT_SURFACE_CONTEXT_FIELD_WINDOW |                         \
     CMCL_INPUT_SURFACE_CONTEXT_FIELD_DISPLAY |                        \
     CMCL_INPUT_SURFACE_CONTEXT_FIELD_RECT |                           \
     CMCL_INPUT_SURFACE_CONTEXT_FIELD_DENSITY |                        \
     CMCL_INPUT_SURFACE_CONTEXT_FIELD_TRANSFORM |                      \
     CMCL_INPUT_SURFACE_CONTEXT_FIELD_REFRESH_RATE)

#define CMCL_INPUT_ACTION_DOWN 1u
#define CMCL_INPUT_ACTION_REPEAT 2u
#define CMCL_INPUT_ACTION_UP 3u

#define CMCL_INPUT_DIAGNOSTIC_DROP_OWNERLESS_KEY_REPEAT 1u
#define CMCL_INPUT_DIAGNOSTIC_DROP_OWNERLESS_KEY_UP 2u
#define CMCL_INPUT_DIAGNOSTIC_DROP_OWNERLESS_BUTTON_UP 3u
#define CMCL_INPUT_DIAGNOSTIC_DROP_DUPLICATE_BUTTON_DOWN 4u

// Platform lock-latch snapshot carried by CmclInputPhysicalKeyPayload.lockState.
//
// Why an explicit VALID bit: a plain zero cannot distinguish "platform reported
// all three latches off" from "this SDK/build did not report latch state at
// all". Without that distinction a consumer would have to guess, and the only
// available guess is "is the lock key currently held" — which the architecture
// forbids (Caps/Num/Scroll are latches, not momentary modifiers; see the
// refactor plan §5.2 and §10.1). Producers therefore set VALID only when the
// platform actually answered, and consumers that see VALID==0 must treat latch
// state as unknown instead of inferring it.
//
// Why VALID lives at bit 16 instead of bit 0: `modifiersSnapshot` and
// `lockState` are adjacent uint32 parameters of the same NAPI/ingress
// signature, so a future argument-order mistake is a realistic failure mode.
// GLFW modifier bits only occupy bits 0..5 (SHIFT 0x01 … NUM_LOCK 0x20), so
// placing VALID above them means a misplaced modifier value can never assert
// "the platform answered". Ingress additionally rejects any bit outside
// CMCL_INPUT_LOCK_STATE_MASK, which catches the CAPS_LOCK/NUM_LOCK modifier
// values. Core never repairs lockState: it stores whatever survived the gate.
//
// ABI: these are stable wire bits. The ArkTS mirror lives in
// gamecontrol/src/main/ets/KeyMap.ets (CMCL_LOCK_STATE_*) and the two must be
// changed together; adding a latch means appending a new bit inside the mask,
// never renumbering an existing one.
#define CMCL_INPUT_LOCK_STATE_CAPS (1u << 0)
#define CMCL_INPUT_LOCK_STATE_NUM (1u << 1)
#define CMCL_INPUT_LOCK_STATE_SCROLL (1u << 2)
#define CMCL_INPUT_LOCK_STATE_VALID (1u << 16)
#define CMCL_INPUT_LOCK_STATE_MASK                                       \
    (CMCL_INPUT_LOCK_STATE_VALID | CMCL_INPUT_LOCK_STATE_CAPS |          \
     CMCL_INPUT_LOCK_STATE_NUM | CMCL_INPUT_LOCK_STATE_SCROLL)

#define CMCL_INPUT_DEVICE_ADDED 1u
#define CMCL_INPUT_DEVICE_REMOVED 2u

#define CMCL_INPUT_DEVICE_CAP_KEYBOARD (1u << 0)
#define CMCL_INPUT_DEVICE_CAP_POINTER_ABSOLUTE (1u << 1)
#define CMCL_INPUT_DEVICE_CAP_POINTER_RELATIVE (1u << 2)
#define CMCL_INPUT_DEVICE_CAP_POINTER_BUTTONS (1u << 3)
#define CMCL_INPUT_DEVICE_CAP_WHEEL (1u << 4)
#define CMCL_INPUT_DEVICE_CAP_TEXT (1u << 5)
#define CMCL_INPUT_DEVICE_CAP_HOVER (1u << 6)
#define CMCL_INPUT_DEVICE_CAP_CAPTURE (1u << 7)
// Every currently defined capability bit. Ingress rejects anything outside this
// mask so an out-of-date producer cannot advertise a capability this ABI has no
// meaning for. The ArkTS mirror lives in
// gamecontrol/src/main/ets/InputDeviceAbi.ets (CMCL_DEVICE_CAP_*).
#define CMCL_INPUT_DEVICE_CAP_MASK                                       \
    (CMCL_INPUT_DEVICE_CAP_KEYBOARD | CMCL_INPUT_DEVICE_CAP_POINTER_ABSOLUTE | \
     CMCL_INPUT_DEVICE_CAP_POINTER_RELATIVE |                            \
     CMCL_INPUT_DEVICE_CAP_POINTER_BUTTONS | CMCL_INPUT_DEVICE_CAP_WHEEL | \
     CMCL_INPUT_DEVICE_CAP_TEXT | CMCL_INPUT_DEVICE_CAP_HOVER |          \
     CMCL_INPUT_DEVICE_CAP_CAPTURE)

#define CMCL_INPUT_WHEEL_UNIT_PIXEL 1u
#define CMCL_INPUT_WHEEL_UNIT_LINE 2u
#define CMCL_INPUT_WHEEL_UNIT_PAGE 3u
#define CMCL_INPUT_WHEEL_UNIT_DEGREE 4u

#define CMCL_INPUT_CAPTURE_REASON_NONE 0u
#define CMCL_INPUT_CAPTURE_REASON_GRANTED 1u
#define CMCL_INPUT_CAPTURE_REASON_PLATFORM_LOST 2u
#define CMCL_INPUT_CAPTURE_REASON_FOCUS_LOST 3u
#define CMCL_INPUT_CAPTURE_REASON_SURFACE_LOST 4u
#define CMCL_INPUT_CAPTURE_REASON_UNSUPPORTED 5u
#define CMCL_INPUT_CAPTURE_REASON_PERMISSION_DENIED 6u
#define CMCL_INPUT_CAPTURE_REASON_INVALID_ARGUMENT 7u
#define CMCL_INPUT_CAPTURE_REASON_PLATFORM_ERROR 8u
// One past the highest defined capture reason. This is a diagnostics array bound
// (§11 requires capture losses to be reported per reason), not a wire value, so
// it must never be transmitted in a payload. Adding a reason means appending it
// above and bumping this by one; the per-reason counters are then sized from
// this constant and a stale bound becomes a bucketing bug rather than an OOB
// write, because the recorder range-checks the reason against it.
#define CMCL_INPUT_CAPTURE_REASON_COUNT 9u

#define CMCL_INPUT_RESET_EXPLICIT 1u
#define CMCL_INPUT_RESET_FOCUS_LOST 2u
#define CMCL_INPUT_RESET_CAPTURE_LOST 3u
#define CMCL_INPUT_RESET_SURFACE_CHANGED 4u
#define CMCL_INPUT_RESET_SESSION_CHANGED 5u
#define CMCL_INPUT_RESET_QUEUE_OVERFLOW 6u
#define CMCL_INPUT_RESET_DEVICE_REMOVED 7u
#define CMCL_INPUT_RESET_BLOB_POOL_EXHAUSTED 8u
#define CMCL_INPUT_RESET_CONSUMER_BASELINE 9u
#define CMCL_INPUT_RESET_APPLICATION_BACKGROUND 10u
#define CMCL_INPUT_RESET_BACKEND_RETIRED 11u
#define CMCL_INPUT_RESET_BACKEND_ABANDONED 12u

#define CMCL_INPUT_BACKEND_CONSUMER_READY 1u
#define CMCL_INPUT_BACKEND_CONSUMER_RETIRE 2u
#define CMCL_INPUT_BACKEND_CONSUMER_ABANDON 3u
// Backend identities. Each MC era binds a different窗口/输入 ABI, so these are
// not implementation choices: LWJGL2 (<=1.12) polls DirectInput scan codes,
// GLFW3 (1.13-26.2) uses callbacks + GLFW key codes, SDL3 (26.3+) wants USB HID
// scancodes. Every one of them translates the SAME raw OHOS identity exactly
// once; the neutral core never learns any of their encodings.
//
// ⚠️ Values are wire-stable and must only be appended. The READY/RETIRE slots in
// the host core are keyed by `backend - 1`, so renumbering silently reassigns a
// live backend's retire barrier to a different consumer.
#define CMCL_INPUT_BACKEND_GLFW_PHYSICAL 1u
#define CMCL_INPUT_BACKEND_LWJGL2_PHYSICAL 2u
#define CMCL_INPUT_BACKEND_SDL3_PHYSICAL 3u
// One past the highest defined backend. This is a slot-array bound, not a wire
// value, so it must never be transmitted. Adding a backend means appending above
// and bumping this by one; a stale bound then becomes a rejected control packet
// rather than an out-of-bounds slot write, because the core range-checks first.
#define CMCL_INPUT_BACKEND_COUNT 4u

typedef struct CmclInputBlobRef {
    uint64_t packetId;
    uint32_t offset;
    uint32_t length;
} CmclInputBlobRef;
typedef struct CmclInputEventHeader {
    uint16_t abiVersion;
    uint16_t structSize;
    uint32_t eventType;
    uint32_t flags;
    uint32_t reserved0;
    uint64_t sequence;
    uint64_t monotonicTimeNs;
    uint64_t deviceId;
    uint32_t source;
    // Additive V1 reuse of the former `reserved1` slot. The offset and the
    // 72-byte header layout are unchanged: old consumers ignore it and new
    // consumers read zero/UNKNOWN from old zero-initialized producers.
    uint32_t deviceClass;
    uint64_t sessionEpoch;
    uint64_t focusEpoch;
    uint64_t surfaceEpoch;
} CmclInputEventHeader;

typedef struct CmclInputPhysicalKeyPayload {
    uint32_t physicalKey;
    uint32_t hardwareScanCode;
    uint32_t hidUsage;
    uint32_t action;
    uint32_t modifiersSnapshot;
    uint32_t lockState;
    // 原预留尾部。仅桌面SDL的owned IME编辑键携带文本需求，普通实体键恒为0。
    uint64_t textDemandIdentity;
} CmclInputPhysicalKeyPayload;

typedef struct CmclInputPointerAbsolutePayload { double localPxX; double localPxY; } CmclInputPointerAbsolutePayload;
// Field names are frozen by event ABI V1.  `rawDx/rawDy` contain relative
// movement in both compatibility and API 26 products; only
// CMCL_INPUT_EVENT_FLAG_HARDWARE_RAW asserts hardware-raw semantics.
typedef struct CmclInputPointerRelativePayload { double rawDx; double rawDy; } CmclInputPointerRelativePayload;
typedef struct CmclInputPointerButtonPayload {
    uint32_t nativeButton;
    uint32_t action;
    uint32_t modifiersSnapshot;
    uint32_t reserved;
} CmclInputPointerButtonPayload;
typedef struct CmclInputPointerWheelPayload { float x; float y; uint32_t unit; uint32_t precise; } CmclInputPointerWheelPayload;
typedef struct CmclInputFocusPayload { uint32_t focused; uint32_t reserved[3]; } CmclInputFocusPayload;
typedef struct CmclInputPointerEnterPayload { uint32_t entered; uint32_t reserved[3]; } CmclInputPointerEnterPayload;
typedef struct CmclInputDevicePayload { uint32_t change; uint32_t capabilities; uint32_t reserved[2]; } CmclInputDevicePayload;
typedef struct CmclInputCapturePayload { uint32_t requested; uint32_t active; uint32_t reason; uint32_t reserved; } CmclInputCapturePayload;
typedef struct CmclInputSurfacePayload {
    uint32_t widthPx;
    uint32_t heightPx;
    uint32_t transform;
    uint32_t active;
    float density;
    uint32_t validFields;
    // Process-local generation of the retained OHNativeWindow publication.
    // This is meaningful only when PUBLICATION_GENERATION is set. It is not a
    // core surfaceEpoch and the two values must never be compared or relabelled:
    // the producer binds them when it publishes this surface, while a backend
    // checks the generation against the native window it will actually target.
    // Reusing the former reserved tail keeps the fixed V1 payload layout.
    uint64_t publicationGeneration;
} CmclInputSurfacePayload;
// RESET 的权威范围：局部消费者恢复不撤销全局来源持有。authorityEpoch 只在真正的
// core 全局复位时递增，基线重放当前值；即使维护消费者漏过事件，也能判断是否发生过复位。
#define CMCL_INPUT_RESET_SCOPE_CONSUMER_LOCAL (1u << 31)
typedef struct CmclInputResetPayload {
    uint32_t reason;
    uint32_t scope;
    uint64_t closingEpoch;
    uint64_t authorityEpoch;
} CmclInputResetPayload;
// A drop reports the original backend-neutral identity. No mapped backend
// control is present by design, so observing this packet cannot acquire held
// state or manufacture a GLFW/SDL/LWJGL callback.
typedef struct CmclInputDiagnosticDropPayload {
    uint32_t reason;
    uint32_t originalEventType;
    uint32_t rawControl;
    uint32_t action;
    uint32_t hardwareScanCode;
    uint32_t hidUsage;
    uint32_t reserved[6];
} CmclInputDiagnosticDropPayload;

// READY proves that the named consumer has consumed the exact baseline issued
// by this host and has snapshotted the epochs carried in the common header.
// RETIRE and ABANDON use the same identity fields; baselineSequence is zero for
// those operations.  generation is the function-table ABI generation, while
// the opaque handle also embeds that generation and is validated separately.
typedef struct CmclInputBackendConsumerStatePayload {
    uint32_t state;
    uint32_t backend;
    uint64_t consumer;
    uint64_t generation;
    uint64_t baselineSequence;
    uint64_t reserved[2];
} CmclInputBackendConsumerStatePayload;

// Current Window/display context.  `generation` is owned by the ArkTS
// InputSurfaceContext publisher lease and advances only when those semantics
// change.  It is distinct from both core surfaceEpoch and the retained
// OHNativeWindow publicationGeneration carried by CmclInputSurfacePayload.
typedef struct CmclInputSurfaceContextPayload {
    int32_t windowId;
    int32_t displayId;
    int32_t leftPx;
    int32_t topPx;
    uint32_t widthPx;
    uint32_t heightPx;
    float density;
    float refreshRateHz;
    uint32_t transform;
    uint32_t validFields;
    uint64_t generation;
} CmclInputSurfaceContextPayload;

typedef struct CmclInputTextCommitPayload {
    CmclInputBlobRef utf8Blob;
    // Reuses the leading bytes of the old zeroed tail.  Zero means an old V1
    // producer and is rejected when TEXT_INPUT_SESSION is advertised.
    uint64_t textSessionId;
    uint64_t textDemandIdentity; // 私有桌面SDL文本需求；0保留旧路由。
    uint8_t reserved[16];
} CmclInputTextCommitPayload;
typedef struct CmclInputTextEditingPayload {
    CmclInputBlobRef utf8Blob;
    uint32_t selectionStart;
    uint32_t selectionLength;
    uint64_t textSessionId;
    uint64_t textDemandIdentity;
    uint8_t reserved[8];
} CmclInputTextEditingPayload;
typedef struct CmclInputTextCandidatesPayload {
    CmclInputBlobRef itemsBlob;
    uint32_t selected;
    uint32_t pageStart;
    uint32_t pageSize;
    uint32_t itemCount;
    uint64_t textSessionId;
    uint8_t reserved[8];
} CmclInputTextCandidatesPayload;
typedef struct CmclInputTextSelectionPayload {
    uint32_t selectionStart;
    uint32_t selectionLength;
    uint64_t textSessionId;
    uint8_t reserved[32];
} CmclInputTextSelectionPayload;
typedef struct CmclInputTextSessionPayload {
    uint64_t textSessionId;
    uint32_t change;
    uint32_t reason;
    uint64_t textDemandIdentity;
    uint64_t reserved[3];
} CmclInputTextSessionPayload;

typedef union CmclInputEventPayload {
    CmclInputPhysicalKeyPayload physicalKey;
    CmclInputPointerAbsolutePayload pointerAbsolute;
    CmclInputPointerRelativePayload pointerRelative;
    CmclInputPointerButtonPayload pointerButton;
    CmclInputPointerWheelPayload pointerWheel;
    CmclInputFocusPayload focus;
    CmclInputPointerEnterPayload pointerEnter;
    CmclInputDevicePayload device;
    CmclInputCapturePayload capture;
    CmclInputSurfacePayload surface;
    CmclInputResetPayload reset;
    CmclInputTextCommitPayload textCommit;
    CmclInputTextEditingPayload textEditing;
    CmclInputTextCandidatesPayload textCandidates;
    CmclInputTextSelectionPayload textSelection;
    CmclInputDiagnosticDropPayload diagnosticDrop;
    CmclInputBackendConsumerStatePayload backendConsumerState;
    CmclInputSurfaceContextPayload surfaceContext;
    CmclInputTextSessionPayload textSession;
    uint8_t reserved[48];
} CmclInputEventPayload;

typedef struct CmclInputEvent { CmclInputEventHeader header; CmclInputEventPayload payload; } CmclInputEvent;

#ifdef __cplusplus
}  // extern "C"
#define CMCL_INPUT_STATIC_ASSERT(c, m) static_assert((c), m)
#else
#define CMCL_INPUT_JOIN_INNER(a, b) a##b
#define CMCL_INPUT_JOIN(a, b) CMCL_INPUT_JOIN_INNER(a, b)
#define CMCL_INPUT_STATIC_ASSERT(c, m) \
    typedef char CMCL_INPUT_JOIN(cmcl_input_static_assert_, __LINE__)[(c) ? 1 : -1]
#endif

CMCL_INPUT_STATIC_ASSERT(sizeof(CmclInputBlobRef) == 16, "blob ref ABI changed");
CMCL_INPUT_STATIC_ASSERT(offsetof(CmclInputBlobRef, offset) == 8, "blob ref offset changed");
CMCL_INPUT_STATIC_ASSERT(offsetof(CmclInputBlobRef, length) == 12, "blob length offset changed");
CMCL_INPUT_STATIC_ASSERT(sizeof(CmclInputEventHeader) == 72, "event header ABI changed");
CMCL_INPUT_STATIC_ASSERT(offsetof(CmclInputEventHeader, deviceClass) == 44,
                         "device class offset changed");
CMCL_INPUT_STATIC_ASSERT(sizeof(CmclInputSurfacePayload) == 32, "surface payload ABI changed");
CMCL_INPUT_STATIC_ASSERT(sizeof(CmclInputDiagnosticDropPayload) == 48,
                         "diagnostic drop payload ABI changed");
CMCL_INPUT_STATIC_ASSERT(sizeof(CmclInputBackendConsumerStatePayload) == 48,
                         "backend consumer state payload ABI changed");
CMCL_INPUT_STATIC_ASSERT(sizeof(CmclInputSurfaceContextPayload) == 48,
                         "surface context payload ABI changed");
CMCL_INPUT_STATIC_ASSERT(
    offsetof(CmclInputSurfaceContextPayload, widthPx) == 16,
    "surface context dimensions offset changed");
CMCL_INPUT_STATIC_ASSERT(
    offsetof(CmclInputSurfaceContextPayload, density) == 24,
    "surface context density offset changed");
CMCL_INPUT_STATIC_ASSERT(
    offsetof(CmclInputSurfaceContextPayload, transform) == 32,
    "surface context transform offset changed");
CMCL_INPUT_STATIC_ASSERT(
    offsetof(CmclInputSurfaceContextPayload, generation) == 40,
    "surface context generation offset changed");
CMCL_INPUT_STATIC_ASSERT(
    offsetof(CmclInputBackendConsumerStatePayload, consumer) == 8,
    "backend consumer handle offset changed");
CMCL_INPUT_STATIC_ASSERT(
    offsetof(CmclInputBackendConsumerStatePayload, baselineSequence) == 24,
    "backend baseline sequence offset changed");
CMCL_INPUT_STATIC_ASSERT(offsetof(CmclInputDiagnosticDropPayload, rawControl) == 8,
                         "diagnostic raw-control offset changed");
CMCL_INPUT_STATIC_ASSERT(offsetof(CmclInputDiagnosticDropPayload, hardwareScanCode) == 16,
                         "diagnostic scan-code offset changed");
CMCL_INPUT_STATIC_ASSERT(offsetof(CmclInputSurfacePayload, validFields) == 20,
                         "surface validity offset changed");
CMCL_INPUT_STATIC_ASSERT(
    offsetof(CmclInputSurfacePayload, publicationGeneration) == 24,
    "surface publication generation offset changed");
CMCL_INPUT_STATIC_ASSERT(offsetof(CmclInputTextCommitPayload, utf8Blob) == 0, "text blob offset changed");
CMCL_INPUT_STATIC_ASSERT(offsetof(CmclInputTextCommitPayload, textSessionId) == 16,
                         "text session offset changed");
CMCL_INPUT_STATIC_ASSERT(offsetof(CmclInputTextCandidatesPayload, itemsBlob) == 0, "candidate blob offset changed");
CMCL_INPUT_STATIC_ASSERT(offsetof(CmclInputTextCandidatesPayload, textSessionId) == 32,
                         "candidate session offset changed");
CMCL_INPUT_STATIC_ASSERT(sizeof(CmclInputTextSessionPayload) == 48,
                         "text session payload ABI changed");
CMCL_INPUT_STATIC_ASSERT(offsetof(CmclInputEventHeader, sequence) == 16, "sequence offset changed");
CMCL_INPUT_STATIC_ASSERT(offsetof(CmclInputEventHeader, sessionEpoch) == 48, "epoch offset changed");
CMCL_INPUT_STATIC_ASSERT(sizeof(CmclInputEventPayload) == 48, "payload ABI changed");
CMCL_INPUT_STATIC_ASSERT(offsetof(CmclInputEvent, payload) == 72, "payload offset changed");
CMCL_INPUT_STATIC_ASSERT(sizeof(CmclInputEvent) == 120, "event ABI changed");
#undef CMCL_INPUT_STATIC_ASSERT
#ifndef __cplusplus
#undef CMCL_INPUT_JOIN
#undef CMCL_INPUT_JOIN_INNER
#endif

#endif
