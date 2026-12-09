#ifndef CMCL_INPUT_HOST_DESCRIPTOR_H
#define CMCL_INPUT_HOST_DESCRIPTOR_H

#include "cmcl_input_api.h"

#ifdef __cplusplus
extern "C" {
#endif

// Windows transport key. OHOS/POSIX stores descriptor text in the single
// PID-scoped flock file because libc environment mutation has no portable
// cross-DSO snapshot primitive.
#define CMCL_INPUT_HOST_DESCRIPTOR_ENV "CMCL_INPUT_HOST_DESCRIPTOR"
#define CMCL_INPUT_HOST_DESCRIPTOR_VERSION 1u

#define CMCL_INPUT_HOST_REQUIRED_CAPABILITIES_V1 \
    (CMCL_INPUT_CAP_TYPED_EVENTS | CMCL_INPUT_CAP_MULTI_CONSUMER | \
     CMCL_INPUT_CAP_OVERFLOW_RESET | CMCL_INPUT_CAP_OWNED_TEXT_PACKETS | \
     CMCL_INPUT_CAP_SESSION_EPOCHS | CMCL_INPUT_CAP_HOST_GENERATION | \
     CMCL_INPUT_CAP_EXPECTED_EPOCHS | CMCL_INPUT_CAP_ATOMIC_TEXT_PACKETS | \
     CMCL_INPUT_CAP_CONSUMER_BASELINE | \
     CMCL_INPUT_CAP_SURFACE_FIELD_VALIDITY | \
     CMCL_INPUT_CAP_DIAGNOSTIC_DROP)

typedef enum CmclInputHostDescriptorResult {
    CMCL_INPUT_HOST_DESCRIPTOR_OK = 0,
    CMCL_INPUT_HOST_DESCRIPTOR_ERROR_INVALID_ARGUMENT = -1,
    CMCL_INPUT_HOST_DESCRIPTOR_ERROR_ENVIRONMENT = -2,
    CMCL_INPUT_HOST_DESCRIPTOR_ERROR_MISSING = -3,
    CMCL_INPUT_HOST_DESCRIPTOR_ERROR_MALFORMED = -4,
    CMCL_INPUT_HOST_DESCRIPTOR_ERROR_ABI_MISMATCH = -5,
    CMCL_INPUT_HOST_DESCRIPTOR_ERROR_CAPABILITIES = -6,
    CMCL_INPUT_HOST_DESCRIPTOR_ERROR_GENERATION = -7,
    CMCL_INPUT_HOST_DESCRIPTOR_ERROR_INCOMPLETE = -8,
    CMCL_INPUT_HOST_DESCRIPTOR_ERROR_UNSAFE_POINTER = -9,
    CMCL_INPUT_HOST_DESCRIPTOR_ERROR_OWNER_CONFLICT = -10,
    CMCL_INPUT_HOST_DESCRIPTOR_ERROR_SYNCHRONIZATION = -11
} CmclInputHostDescriptorResult;

/* Publishes exactly one table address; no individual callback address is
 * exposed. Publication is serialized across linker namespaces: the first
 * valid process-lifetime owner wins and a different table receives
 * OWNER_CONFLICT. The pointed table is immutable and both it and its DSO must
 * remain alive for the process; synchronization cannot make an unloaded table
 * safe to call. */
CMCL_INPUT_PUBLIC int32_t cmclInputHostDescriptorPublishV1(
    const CmclInputHostApiV1* api);

/* Resolves afresh on every call under the same cross-DSO lock used by publish
 * and clear. A missing/invalid descriptor is recoverable. Generation identifies
 * only the function-table ABI; session epochs, opaque consumer handles and
 * descriptor table-address identity fence runtime state rollover. The returned
 * borrowed pointer remains valid only under the immutable/process-pinned owner
 * contract above. */
CMCL_INPUT_PUBLIC int32_t cmclInputHostDescriptorResolveV1(
    const CmclInputHostApiV1** outApi);

/* Test/quiescent-teardown hook only. It is serialized with publish/resolve but
 * does not revoke pointers already borrowed by consumers and must never be used
 * to justify unloading a live owner DSO. */
CMCL_INPUT_PUBLIC int32_t cmclInputHostDescriptorClearV1(void);

#ifdef CMCL_INPUT_HOST_TESTING
/* Injects unvalidated descriptor text through the platform transport. Host
 * tests use this to cover malformed input without bypassing synchronization. */
CMCL_INPUT_PUBLIC int32_t cmclInputHostDescriptorTestSetRawV1(
    const char* value);
#endif

#ifdef __cplusplus
}  // extern "C"
#endif

#endif
