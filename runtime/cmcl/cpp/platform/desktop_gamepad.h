#pragma once
#include "desktop_host_api.h"
#include <optional>
namespace cmcl::desktop {
extern "C" __attribute__((visibility("default"))) int32_t cmclGamepadRead(int32_t slot, CmclDesktopGamepad* output);
bool SetNativeGamepadMode(bool enabled);
void SetGamepadFocus(bool focused, std::optional<bool> routed);
int ReadGamepad(int slot, CmclDesktopGamepad* output);
}
