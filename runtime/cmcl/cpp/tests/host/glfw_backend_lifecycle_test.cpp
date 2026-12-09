#include "../../input/adapters/glfw_backend_lifecycle.h"
#include "../../input/adapters/glfw_input_mode.h"

#include <cstdlib>
#include <iostream>

namespace {

[[noreturn]] void Fail(const char* expression, int line) {
    std::cerr << "GLFW BACKEND LIFECYCLE FAIL line " << line << ": "
              << expression << '\n';
    std::exit(1);
}

#define CHECK(e) do { if (!(e)) Fail(#e, __LINE__); } while (0)

}  // namespace

int main() {
    cmcl::input::GlfwBackendCaptureState capture{};
    cmcl::input::GlfwApplyCaptureState(&capture, true, false);
    CHECK(capture.requested);
    CHECK(!capture.active);
    CHECK(!cmcl::input::GlfwShouldDispatchRelative(capture, true, false));

    cmcl::input::GlfwApplyCaptureState(&capture, true, true);
    CHECK(cmcl::input::GlfwShouldDispatchRelative(capture, true, false));
    CHECK(!cmcl::input::GlfwShouldDispatchRelative(capture, false, false));
    cmcl::input::GlfwApplyCaptureState(&capture, true, false);
    CHECK(!cmcl::input::GlfwShouldDispatchRelative(capture, true, false));

    int32_t focused = 1;
    CHECK(!cmcl::input::GlfwApplyFocusState(&focused, false, true));
    CHECK(focused == 0);
    CHECK(cmcl::input::GlfwApplyFocusState(&focused, true, false));
    CHECK(focused == 1);
    CHECK(!cmcl::input::GlfwApplyFocusState(&focused, true, false));

    CHECK(!cmcl::input::GlfwSetRawMouseMotion(&capture, true, false));
    CHECK(!capture.rawMouseMotion);
    CHECK(cmcl::input::GlfwSetRawMouseMotion(&capture, true, true));
    CHECK(capture.rawMouseMotion);
    cmcl::input::GlfwApplyCaptureState(&capture, true, true);
    CHECK(!cmcl::input::GlfwShouldDispatchRelative(capture, true, false));
    CHECK(cmcl::input::GlfwShouldDispatchRelative(capture, true, true));
    CHECK(cmcl::input::GlfwSetRawMouseMotion(&capture, false, false));
    CHECK(!capture.rawMouseMotion);

    CmclInputHostApiV1 api{};
    api.capabilityBits = CMCL_INPUT_CAP_GLFW_API26_RAW_MOUSE_MOTION;
    CHECK(!cmcl::input::GlfwApi26RawMouseMotionSupported(&api));
    api.capabilityBits |= CMCL_INPUT_CAP_GLFW_TYPED_PHYSICAL_ROUTE;
    CHECK(!cmcl::input::GlfwApi26RawMouseMotionSupported(&api));
    api.capabilityBits |= CMCL_INPUT_CAP_VERIFIED_POINTER_RELATIVE;
    CHECK(cmcl::input::GlfwApi26RawMouseMotionSupported(&api));

    std::cout << "glfw_backend_lifecycle_test: PASS\n";
    return 0;
}
