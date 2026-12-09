#ifndef CMCL_LEGACY_PHYSICAL_OUTCOME_H
#define CMCL_LEGACY_PHYSICAL_OUTCOME_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Internal compatibility-plane result. This is deliberately separate from the
// fixed CmclInputEvent ABI and from GLFW's public API: callers need to know
// whether a physical transition was actually delivered, merely aggregated, or
// rejected without manufacturing an owner/edge.
typedef enum CmclLegacyPhysicalOutcome {
    CMCL_LEGACY_PHYSICAL_EMITTED = 0,
    CMCL_LEGACY_PHYSICAL_HANDLED_NO_FINAL_EDGE = 1,
    CMCL_LEGACY_PHYSICAL_BRIDGE_UNAVAILABLE = 2,
    CMCL_LEGACY_PHYSICAL_ENQUEUE_FAILED = 3,
    CMCL_LEGACY_PHYSICAL_OWNERLESS_REPEAT = 4,
    CMCL_LEGACY_PHYSICAL_OWNERLESS_UP = 5,
    CMCL_LEGACY_PHYSICAL_DUPLICATE_DOWN = 6,
    CMCL_LEGACY_PHYSICAL_INVALID_ACTION = 7,
    CMCL_LEGACY_PHYSICAL_INVALID_VALUE = 8,
    CMCL_LEGACY_PHYSICAL_UNKNOWN_CONTROL = 9,
    CMCL_LEGACY_PHYSICAL_GATE_REJECTED = 10,
    CMCL_LEGACY_PHYSICAL_TYPED_ROUTE_HANDLED = 11,
    CMCL_LEGACY_PHYSICAL_RESET_IN_PROGRESS = 12,
    // The selected source plane lacks a separately certified platform
    // capability. No typed mutation and no legacy fallback occurred.
    CMCL_LEGACY_PHYSICAL_CAPABILITY_REJECTED = 13
} CmclLegacyPhysicalOutcome;

#ifdef __cplusplus
}
#endif

#endif
