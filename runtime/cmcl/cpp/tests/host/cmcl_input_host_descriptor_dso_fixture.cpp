#include "cmcl_input_host_descriptor.h"

#include <cstdint>

#ifdef _WIN32
#define CMCL_DSO_TEST_EXPORT extern "C" __declspec(dllexport)
#else
#define CMCL_DSO_TEST_EXPORT extern "C" __attribute__((visibility("default")))
#endif

namespace {
int32_t Begin(uint64_t*) { return CMCL_INPUT_OK; }
int32_t End(uint64_t) { return CMCL_INPUT_OK; }
int32_t Submit(const CmclInputEvent*) { return CMCL_INPUT_OK; }
int32_t SubmitBatch(const CmclInputEvent*, uint32_t) { return CMCL_INPUT_OK; }
int32_t SubmitText(const CmclInputEvent*, const uint8_t*, uint32_t) { return CMCL_INPUT_OK; }
int32_t Surface(const CmclInputSurfacePayload*) { return CMCL_INPUT_OK; }
int32_t Focus(uint32_t) { return CMCL_INPUT_OK; }
int32_t Device(uint64_t, uint32_t, uint32_t) { return CMCL_INPUT_OK; }
int32_t Reset(uint32_t) { return CMCL_INPUT_OK; }
int32_t Open(CmclInputConsumerHandle*) { return CMCL_INPUT_OK; }
int32_t Next(CmclInputConsumerHandle, CmclInputEvent*) { return CMCL_INPUT_OK; }
int32_t Read(CmclInputConsumerHandle, const CmclInputBlobRef*, uint8_t*, uint32_t, uint32_t*) { return CMCL_INPUT_OK; }
int32_t Release(CmclInputConsumerHandle, uint64_t) { return CMCL_INPUT_OK; }
int32_t Close(CmclInputConsumerHandle) { return CMCL_INPUT_OK; }
int32_t Snapshot(CmclInputSnapshotV1*) { return CMCL_INPUT_OK; }

const CmclInputHostApiV1 kApi = {
    CMCL_INPUT_HOST_API_MAGIC, CMCL_INPUT_HOST_API_VERSION,
    sizeof(CmclInputHostApiV1), CMCL_INPUT_HOST_REQUIRED_CAPABILITIES_V1,
    CMCL_INPUT_HOST_API_GENERATION, Begin, End, Submit, SubmitBatch,
    SubmitText, Surface, Focus, Device, Reset, Open, Next, Read, Release,
    Close, Snapshot};
}  // namespace

CMCL_DSO_TEST_EXPORT int32_t cmclDescriptorFixturePublish() {
    return cmclInputHostDescriptorPublishV1(&kApi);
}
CMCL_DSO_TEST_EXPORT int32_t cmclDescriptorFixtureClear() {
    return cmclInputHostDescriptorClearV1();
}
CMCL_DSO_TEST_EXPORT uintptr_t cmclDescriptorFixtureApiAddress() {
    return reinterpret_cast<uintptr_t>(&kApi);
}
CMCL_DSO_TEST_EXPORT int32_t cmclDescriptorFixtureResolve(
        uintptr_t* outAddress) {
    if (!outAddress) return CMCL_INPUT_HOST_DESCRIPTOR_ERROR_INVALID_ARGUMENT;
    const CmclInputHostApiV1* api = nullptr;
    const int32_t result = cmclInputHostDescriptorResolveV1(&api);
    *outAddress = reinterpret_cast<uintptr_t>(api);
    return result;
}
