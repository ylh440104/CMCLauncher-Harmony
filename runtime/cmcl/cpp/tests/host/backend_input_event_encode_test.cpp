#include "../../input/adapters/backend_input_event_encode.h"

#include <cstdlib>
#include <cstddef>
#include <iostream>
#include <limits>

namespace {

[[noreturn]] void Fail(const char* expression, int line) {
    std::cerr << "BACKEND INPUT ENCODE FAIL line " << line << ": "
              << expression << '\n';
    std::exit(1);
}

#define CHECK(e) do { if (!(e)) Fail(#e, __LINE__); } while (0)

}  // namespace

int main() {
    const cmcl::input::GlfwFocusSinkEvent focus{
        false, 4u, 9u, 101u, true};
    const CmclBackendInputEvent focusOut =
        cmcl::input::EncodeBackendFocus(focus);
    CHECK(focusOut.eventType == CMCL_BACKEND_INPUT_EVENT_FOCUS);
    CHECK(focusOut.action == 0u);
    CHECK(focusOut.sequence == 9u);
    CHECK(focusOut.monotonicTimeNs == 101u);

    const cmcl::input::GlfwCaptureSinkEvent pending{
        true, false, CMCL_INPUT_CAPTURE_REASON_NONE, 10u, 102u, false};
    const CmclBackendInputEvent pendingOut =
        cmcl::input::EncodeBackendCapture(pending);
    CHECK(pendingOut.eventType == CMCL_BACKEND_INPUT_EVENT_CAPTURE);
    CHECK(pendingOut.code == 1);
    CHECK(pendingOut.action == 0u);
    CHECK(pendingOut.resetReason == CMCL_INPUT_CAPTURE_REASON_NONE);

    const cmcl::input::GlfwCaptureSinkEvent lost{
        true, false, CMCL_INPUT_CAPTURE_REASON_FOCUS_LOST, 11u, 103u, false};
    const CmclBackendInputEvent lostOut =
        cmcl::input::EncodeBackendCapture(lost);
    CHECK(lostOut.code == 1);
    CHECK(lostOut.action == 0u);
    CHECK(lostOut.resetReason == CMCL_INPUT_CAPTURE_REASON_FOCUS_LOST);

    const cmcl::input::GlfwRelativeSinkEvent relative{
        1.25, -2.5, 88u, 12u, 104u, true,
        CMCL_INPUT_DEVICE_CLASS_TOUCHPAD};
    CmclBackendInputEvent relativeOut{};
    CHECK(cmcl::input::EncodeBackendRelative(relative, &relativeOut));
    CHECK(relativeOut.eventType == CMCL_BACKEND_INPUT_EVENT_RELATIVE);
    CHECK(relativeOut.wheelX == 1.25f && relativeOut.wheelY == -2.5f);
    CHECK(relativeOut.modifiers ==
          CMCL_BACKEND_INPUT_RELATIVE_FLAG_HARDWARE_RAW);
    CHECK(relativeOut.deviceId == 88u);
    CHECK(relativeOut.resetReason ==
          CMCL_BACKEND_INPUT_DEVICE_CLASS_TOUCHPAD);
    CHECK(relativeOut.sequence == 12u);
    CHECK(relativeOut.monotonicTimeNs == 104u);

    cmcl::input::GlfwRelativeSinkEvent tooLarge = relative;
    volatile double huge = std::numeric_limits<double>::max();
    tooLarge.dx = huge;
    CHECK(!cmcl::input::EncodeBackendRelative(tooLarge, &relativeOut));
    CHECK(!cmcl::input::EncodeBackendRelative(relative, nullptr));

    const cmcl::input::GlfwDeviceSinkEvent removed{
        88u, CMCL_INPUT_DEVICE_CLASS_TOUCHPAD, CMCL_INPUT_DEVICE_REMOVED,
        CMCL_INPUT_DEVICE_CAP_POINTER_BUTTONS |
            CMCL_INPUT_DEVICE_CAP_WHEEL,
        13u, 105u};
    const CmclBackendInputEvent deviceOut =
        cmcl::input::EncodeBackendDevice(removed);
    CHECK(deviceOut.eventType == CMCL_BACKEND_INPUT_EVENT_DEVICE);
    CHECK(deviceOut.code == CMCL_BACKEND_INPUT_DEVICE_REMOVED);
    CHECK(deviceOut.modifiers ==
          (CMCL_INPUT_DEVICE_CAP_POINTER_BUTTONS |
           CMCL_INPUT_DEVICE_CAP_WHEEL));
    CHECK(deviceOut.resetReason ==
          CMCL_BACKEND_INPUT_DEVICE_CLASS_TOUCHPAD);
    CHECK(deviceOut.deviceId == 88u);
    CHECK(deviceOut.sequence == 13u);
    CHECK(deviceOut.monotonicTimeNs == 105u);

    cmcl::input::GlfwSurfaceContextSinkEvent surfaceContext{};
    surfaceContext.surfaceContext.windowId = 12;
    surfaceContext.surfaceContext.displayId = 3;
    surfaceContext.surfaceContext.leftPx = -120;
    surfaceContext.surfaceContext.topPx = 44;
    surfaceContext.surfaceContext.widthPx = 1600u;
    surfaceContext.surfaceContext.heightPx = 900u;
    surfaceContext.surfaceContext.density = 2.25f;
    surfaceContext.surfaceContext.refreshRateHz = 144.0f;
    surfaceContext.surfaceContext.transform = 2u;
    surfaceContext.surfaceContext.validFields =
        CMCL_INPUT_SURFACE_CONTEXT_FIELD_ALL;
    surfaceContext.surfaceContext.generation = 41u;
    surfaceContext.surfaceEpoch = 7u;
    surfaceContext.sequence = 14u;
    const CmclBackendInputEvent contextOut =
        cmcl::input::EncodeBackendSurfaceContext(surfaceContext);
    CHECK(contextOut.eventType ==
          CMCL_BACKEND_INPUT_EVENT_SURFACE_CONTEXT);
    CHECK(contextOut.code == 12 && contextOut.rawCode == 3);
    CHECK(static_cast<int32_t>(contextOut.action) == -120);
    CHECK(static_cast<int32_t>(contextOut.modifiers) == 44);
    CHECK(contextOut.lockState == 1600u && contextOut.resetReason == 900u);
    CHECK(contextOut.wheelX == 2.25f && contextOut.wheelY == 144.0f);
    CHECK(contextOut.deviceId == 41u && contextOut.sequence == 14u);
    CHECK(static_cast<uint32_t>(contextOut.monotonicTimeNs) ==
          CMCL_INPUT_SURFACE_CONTEXT_FIELD_ALL);
    CHECK(static_cast<uint32_t>(contextOut.monotonicTimeNs >> 32u) == 2u);

    CHECK(sizeof(CmclBackendInputEvent) == 64u);
    CHECK(offsetof(CmclBackendInputEvent, resetReason) == 28u);
    std::cout << "backend_input_event_encode_test: PASS\n";
    return 0;
}
