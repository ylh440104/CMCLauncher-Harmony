#include "backend_input_bridge_host_stub.h"
#include "../../input/text_utf8_codec.h"
#include "../../input/cmcl_input_api.h"
#include "../../input/input_interaction_order.h"

#include <cstring>
#include <deque>
#include <map>
#include <utility>
#include <vector>

namespace {

std::deque<CmclBackendInputEvent> g_queue;
bool g_unavailable = false;
unsigned long long g_activeCalls = 0;
std::map<uint64_t, std::vector<uint8_t>> g_textPackets;

}  // namespace

// 测试替身只提供快照需要的不可变路由位，真实队列仍由下方既有stub显式控制。
#ifndef CMCL_CONTROL_DELIVERY_HOST_TESTING
extern "C" const CmclInputHostApiV1* cmclInputGetHostApiV1(void) {
    static CmclInputHostApiV1 api{};
    api.capabilityBits = g_unavailable ? 0u : CMCL_INPUT_CAP_GLFW_TYPED_PHYSICAL_ROUTE;
    return &api;
}
#endif
// 链接真实Core时只替代可编程typed transport的资格，绝不再伪造Core owner表。
extern "C" int cmclBackendInputHostStubTypedRouteActive(void) { return g_unavailable ? 0 : 1; }

extern "C" void cmclBackendInputHostStubReset(void) {
    g_queue.clear();
    g_unavailable = false;
    g_activeCalls = 0;
    g_textPackets.clear();
}

extern "C" void cmclBackendInputHostStubSetUnavailable(int unavailable) {
    g_unavailable = unavailable != 0;
}

extern "C" void cmclBackendInputHostStubPush(const CmclBackendInputEvent* event) {
    if (!event) return;
    // 与真实 core 同样在生产时盖交互顺序，支持 typed/ring 交错轨迹的消费断言。
    CmclBackendInputEvent ordered = *event;
    ordered.sequence = cmclInputNextInteractionOrder();
    g_queue.push_back(ordered);
}

extern "C" void cmclBackendInputHostStubSetTextPacket(
        uint64_t packetId, const uint8_t* bytes, uint32_t byteCount) {
    if (packetId == 0u || (!bytes && byteCount != 0u)) return;
    std::vector<uint8_t> value;
    if (byteCount != 0u) value.assign(bytes, bytes + byteCount);
    g_textPackets[packetId] = std::move(value);
}

extern "C" unsigned long long cmclBackendInputHostStubActiveCalls(void) {
    return g_activeCalls;
}

extern "C" int cmclBackendInputNext(uint32_t backend, CmclBackendInputEvent* out) {
    return cmclBackendInputNextThrough(backend, out, UINT64_MAX);
}

extern "C" int cmclBackendInputNextThrough(uint32_t backend, CmclBackendInputEvent* out,
                                          uint64_t maxOrder) {
    if (!out) return CMCL_BACKEND_INPUT_ERROR_ARGUMENT;
    if (backend != CMCL_BACKEND_INPUT_LWJGL2 &&
        backend != CMCL_BACKEND_INPUT_SDL3) {
        return CMCL_BACKEND_INPUT_ERROR_ARGUMENT;
    }
    if (g_unavailable) return CMCL_BACKEND_INPUT_ERROR_UNAVAILABLE;
    if (g_queue.empty()) return CMCL_BACKEND_INPUT_EMPTY;
    if (g_queue.front().sequence > maxOrder) return CMCL_BACKEND_INPUT_EMPTY;
    *out = g_queue.front();
    g_queue.pop_front();
    out->abiVersion = static_cast<uint16_t>(CMCL_BACKEND_INPUT_ABI_VERSION);
    out->structSize = static_cast<uint16_t>(sizeof(*out));
    return CMCL_BACKEND_INPUT_EVENT;
}

extern "C" void cmclBackendInputSetActive(uint32_t backend, int active) {
    (void)backend;
    (void)active;
    ++g_activeCalls;
}

extern "C" int cmclBackendInputReadText(
        uint32_t backend, uint64_t packetId, uint8_t* outBytes,
        uint32_t capacity, uint32_t* outByteCount) {
    if ((backend != CMCL_BACKEND_INPUT_LWJGL2 &&
         backend != CMCL_BACKEND_INPUT_SDL3) || !outByteCount ||
        (!outBytes && capacity != 0u)) {
        return CMCL_BACKEND_INPUT_ERROR_ARGUMENT;
    }
    const auto found = g_textPackets.find(packetId);
    if (found == g_textPackets.end()) return CMCL_BACKEND_INPUT_ERROR_NOT_FOUND;
    *outByteCount = static_cast<uint32_t>(found->second.size());
    if (capacity < found->second.size() ||
        (!outBytes && !found->second.empty())) {
        return CMCL_BACKEND_INPUT_ERROR_BUFFER_TOO_SMALL;
    }
    if (!found->second.empty()) {
        std::memcpy(outBytes, found->second.data(), found->second.size());
    }
    return CMCL_BACKEND_INPUT_EVENT;
}

extern "C" int cmclBackendInputReadTextScalars(
        uint32_t backend, uint64_t packetId, uint32_t* outScalars,
        uint32_t capacity, uint32_t* outScalarCount) {
    if ((backend != CMCL_BACKEND_INPUT_LWJGL2 &&
         backend != CMCL_BACKEND_INPUT_SDL3) || !outScalarCount ||
        (!outScalars && capacity != 0u)) {
        return CMCL_BACKEND_INPUT_ERROR_ARGUMENT;
    }
    const auto found = g_textPackets.find(packetId);
    if (found == g_textPackets.end()) return CMCL_BACKEND_INPUT_ERROR_NOT_FOUND;
    size_t count = 0u;
    const auto status = cmcl::input::DecodeTextUtf8Scalars(
        found->second.data(), found->second.size(), outScalars, capacity,
        &count);
    *outScalarCount = static_cast<uint32_t>(count);
    if (status == cmcl::input::TextUtf8CodecStatus::kOutputTooSmall) {
        return CMCL_BACKEND_INPUT_ERROR_BUFFER_TOO_SMALL;
    }
    return status == cmcl::input::TextUtf8CodecStatus::kOk
        ? CMCL_BACKEND_INPUT_EVENT : CMCL_BACKEND_INPUT_ERROR_MALFORMED;
}

extern "C" int cmclBackendInputReleaseText(
        uint32_t backend, uint64_t packetId) {
    if (backend != CMCL_BACKEND_INPUT_LWJGL2 &&
        backend != CMCL_BACKEND_INPUT_SDL3) {
        return CMCL_BACKEND_INPUT_ERROR_ARGUMENT;
    }
    return g_textPackets.erase(packetId) == 1u
        ? CMCL_BACKEND_INPUT_EVENT : CMCL_BACKEND_INPUT_ERROR_NOT_FOUND;
}

extern "C" void cmclBackendInputPublishAddress(void) {}
/** Source/GLFW组合的typed平台边界没有L2记录；仅读旁带明确缺席，不补当前scope。
 * 真L2组合链接生产backend_input_bridge.cpp，不消费本fixture替身。 */
extern "C" int cmclBackendInputL2ReadKeyScopeV1(uint64_t,uint64_t* scope){if(scope)*scope=0;return 0;}
