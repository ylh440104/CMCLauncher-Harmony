#include "adapters/glfw_input_mode.h"
#include "cmcl_input_api.h"
#include "platform_input_ingress.h"

#include <cstdlib>
#include <iostream>

namespace {

[[noreturn]] void Fail(const char* expression, int line) {
    std::cerr << "NATIVE ABSOLUTE TIMESTAMP EVIDENCE FAIL line " << line
              << ": " << expression << '\n';
    std::exit(1);
}

#define CHECK(e) do { if (!(e)) Fail(#e, __LINE__); } while (0)

void SelectTypedBeforeHostConstruction() {
#ifdef _WIN32
    CHECK(_putenv_s("CMCL_INPUT_SHADOW", "0") == 0);
    CHECK(_putenv_s("CMCL_GLFW_INPUT_BACKEND", "typed") == 0);
#else
    CHECK(setenv("CMCL_INPUT_SHADOW", "0", 1) == 0);
    CHECK(setenv("CMCL_GLFW_INPUT_BACKEND", "typed", 1) == 0);
#endif
}

}  // namespace

int main() {
    static_assert(CMCL_GLFW_NATIVE_ABSOLUTE_VERIFIED != 0,
                  "this target must assert coordinate provenance");
    static_assert(CMCL_GLFW_NATIVE_MOUSE_MONOTONIC_NS_VERIFIED == 0,
                  "this target must omit timestamp provenance");
    static_assert(!cmcl::input::kGlfwNativeAbsoluteVerifiedByBuild,
                  "coordinate-only evidence must not authorize bit14");

    SelectTypedBeforeHostConstruction();
    const CmclInputHostApiV1* api = cmclInputGetHostApiV1();
    CHECK(api != nullptr);
    CHECK((api->capabilityBits &
           CMCL_INPUT_CAP_GLFW_TYPED_PHYSICAL_ROUTE) != 0u);
    CHECK((api->capabilityBits &
           CMCL_INPUT_CAP_GLFW_TYPED_PHYSICAL_ABSOLUTE_ROUTE) == 0u);
    CHECK(!cmcl::input::PlatformInputNativeAbsoluteRouteUsesTyped());
    CHECK(cmcl::input::PlatformInputNativeSurfaceMouseTransaction(
              1u, 1.0, 1.0, 0u, 0u, 0u, true) ==
          cmcl::input::PlatformInputNativeMouseResult::RouteInactive);

    std::cout << "native absolute timestamp evidence gate passed\n";
    return 0;
}
