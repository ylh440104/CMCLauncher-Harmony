#include "cmcl_input_api.h"
// 生产 bridge 使用 C11，Windows 的完整 bridge fixture 使用 C++17；私有共同归约器
// 也在此真实 C 编译单元解析，防止宿主通过而 SDK 首次发现 C++ 专属语法。
#include "delivery/pointer_transaction.h"

int cmcl_input_c_abi_smoke(void) {
    return sizeof(CmclInputBlobRef) == 16u &&
                   sizeof(CmclInputEventHeader) == 72u &&
                   offsetof(CmclInputEventHeader, deviceClass) == 44u &&
                   sizeof(CmclInputSurfacePayload) == 32u &&
                   offsetof(CmclInputSurfacePayload, validFields) == 20u &&
                   offsetof(CmclInputSurfacePayload,
                            publicationGeneration) == 24u &&
                   sizeof(CmclInputDiagnosticDropPayload) == 48u &&
                   offsetof(CmclInputDiagnosticDropPayload, rawControl) == 8u &&
                   offsetof(CmclInputDiagnosticDropPayload,
                            hardwareScanCode) == 16u &&
                   sizeof(CmclInputEvent) == 120u &&
                   sizeof(CmclInputBackendConsumerStatePayload) == 48u &&
                   sizeof(CmclInputSurfaceContextPayload) == 48u &&
                   offsetof(CmclInputSurfaceContextPayload, widthPx) == 16u &&
                   offsetof(CmclInputSurfaceContextPayload, density) == 24u &&
                   offsetof(CmclInputSurfaceContextPayload, transform) == 32u &&
                   offsetof(CmclInputSurfaceContextPayload, generation) == 40u &&
                   sizeof(CmclInputSnapshotV1) == 104u &&
                   offsetof(CmclInputHostApiV1, generation) == 16u &&
                   offsetof(CmclInputHostApiV1, beginSession) == 24u &&
                   offsetof(CmclInputHostApiV1, readPacketBlob) == 112u &&
                   CMCL_INPUT_EVENT_POINTER_ENTER == 11u &&
                   CMCL_INPUT_EVENT_TEXT_COMMIT == 12u &&
                   CMCL_INPUT_EVENT_TEXT_EDITING == 13u &&
                   CMCL_INPUT_EVENT_TEXT_CANDIDATES == 14u &&
                   CMCL_INPUT_EVENT_DIAGNOSTIC_DROP == 16u &&
                   CMCL_INPUT_EVENT_SURFACE_CONTEXT_CHANGED == 18u &&
                   CMCL_INPUT_EVENT_TEXT_SESSION_CHANGED == 19u &&
                   CMCL_INPUT_SOURCE_IME != CMCL_INPUT_SOURCE_UNKNOWN &&
                   CMCL_INPUT_WHEEL_UNIT_PIXEL != CMCL_INPUT_WHEEL_UNIT_LINE &&
                   CMCL_INPUT_DEVICE_CAP_KEYBOARD != 0u &&
                   CMCL_INPUT_SURFACE_FIELD_DIMENSIONS != 0u &&
                   CMCL_INPUT_SURFACE_FIELD_TRANSFORM != 0u &&
                   CMCL_INPUT_SURFACE_FIELD_DENSITY != 0u &&
                    CMCL_INPUT_SURFACE_FIELD_PUBLICATION_GENERATION == (1u << 3) &&
                    CMCL_INPUT_EVENT_FLAG_ABSOLUTE_POSITION_BOUND == (1u << 2) &&
                    CMCL_INPUT_EVENT_FLAG_PLATFORM_TIMESTAMP == (1u << 4) &&
                   CMCL_INPUT_DEVICE_CLASS_UNKNOWN == 0u &&
                   CMCL_INPUT_DEVICE_CLASS_MOUSE == 1u &&
                   CMCL_INPUT_DEVICE_CLASS_TOUCHPAD == 2u &&
                   CMCL_INPUT_CAP_SURFACE_FIELD_VALIDITY != 0u &&
                    CMCL_INPUT_CAP_DIAGNOSTIC_DROP != 0u &&
                    CMCL_INPUT_CAP_BACKEND_CONSUMER_READY != 0u &&
                    CMCL_INPUT_CAP_DEVICE_CLASS == (1u << 16) &&
                    CMCL_INPUT_CAP_SURFACE_CONTEXT == (1u << 17) &&
                    CMCL_INPUT_CAP_TEXT_INPUT_SESSION == (1u << 18) &&
                     CMCL_INPUT_CAP_VERIFIED_RAW_RELATIVE != 0u &&
                      CMCL_INPUT_CAP_GLFW_TYPED_PHYSICAL_ABSOLUTE_ROUTE == (1ull << 14) &&
                    CMCL_INPUT_HOST_API_GENERATION != 0u
               ? 0
               : 1;
}
