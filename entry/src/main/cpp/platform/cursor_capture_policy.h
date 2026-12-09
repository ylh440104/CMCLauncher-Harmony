#ifndef CMCL_CURSOR_CAPTURE_POLICY_H
#define CMCL_CURSOR_CAPTURE_POLICY_H

#include "cursor_lock.h"
#include "../input/cmcl_input_event.h"

#include <cstdint>

namespace cmcl::input {

struct CursorCapturePublication {
    bool requested = false;
    bool active = false;
    uint32_t reason = CMCL_INPUT_CAPTURE_REASON_NONE;
};

// Converts the synchronous WindowManager outcome into the backend-neutral
// capture tuple.  Request intent and platform activation stay distinct: only a
// successful lock (or a proven unchanged locked state) may publish active=true.
inline CursorCapturePublication CursorCapturePublicationForResult(
        bool requested, CmclCursorLockResult result) {
    CursorCapturePublication publication{};
    publication.requested = requested;
    // Releasing intent makes application-side capture inactive immediately.
    // Unlock errors remain in the cursor-lock result/log; publishing them as a
    // capture loss would count "unsupported" four times a second on API < 22
    // even though capture was never requested.
    if (!requested) return publication;
    switch (result) {
        case CMCL_CURSOR_LOCK_OK:
        case CMCL_CURSOR_LOCK_UNCHANGED:
            publication.active = true;
            publication.reason = CMCL_INPUT_CAPTURE_REASON_GRANTED;
            break;
        case CMCL_CURSOR_LOCK_UNSUPPORTED:
            publication.reason = CMCL_INPUT_CAPTURE_REASON_UNSUPPORTED;
            break;
        case CMCL_CURSOR_LOCK_PERMISSION_DENIED:
            publication.reason =
                CMCL_INPUT_CAPTURE_REASON_PERMISSION_DENIED;
            break;
        case CMCL_CURSOR_LOCK_INVALID_ARGUMENT:
            publication.reason =
                CMCL_INPUT_CAPTURE_REASON_INVALID_ARGUMENT;
            break;
        case CMCL_CURSOR_LOCK_CONTEXT_INACTIVE:
            publication.reason = CMCL_INPUT_CAPTURE_REASON_PLATFORM_LOST;
            break;
        case CMCL_CURSOR_LOCK_PLATFORM_ERROR:
        default:
            publication.reason = CMCL_INPUT_CAPTURE_REASON_PLATFORM_ERROR;
            break;
    }
    return publication;
}

}  // namespace cmcl::input

#endif  // CMCL_CURSOR_CAPTURE_POLICY_H
