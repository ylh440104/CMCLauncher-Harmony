// 实际backend pull bridge集成测试：只替换跨DSO发现为本测试的真实core地址，
// core/adapter/channel/编码均用生产实现，防止只验证encode而遗漏sink接线。
#include "../../input/cmcl_input_host_descriptor.h"
#include "../../input/input_state_core.h"
#include "../../input/input_interaction_order.h"
#include "../../input/adapters/backend_input_bridge.h"
#include "../../platform/source_look_processor.h"
#include "../../platform/input_source.h"
#include <cstdlib>
#include <iostream>
#include <vector>

namespace {
[[noreturn]] void Fail(const char* expression, int line) {
    std::cerr << "LIVE BACKEND FAIL line " << line << ": " << expression << '\n';
    std::exit(1);
}
#define CHECK(e) do { if (!(e)) Fail(#e, __LINE__); } while (0)

// 第二个函数地址仅用于证明进程内注册不能被另一个写者静默替换。
bool OtherProcessor(int32_t, double, double, int64_t, double*, double*) { return false; }
unsigned resetCalls = 0u;
void ResetProcessor(int32_t source) {
    CHECK(source == CMCL_INPUT_SOURCE_PHYSICAL_KBM);
    ++resetCalls;
    cmcl_reset_source_look_delta(source);
}
void OtherReset(int32_t) {}

std::vector<CmclBackendInputEvent> Drain(uint32_t backend = CMCL_BACKEND_INPUT_SDL3) {
    std::vector<CmclBackendInputEvent> events;
    CmclBackendInputEvent event{};
    int status = 0;
    while ((status = cmclBackendInputNext(backend, &event)) ==
           CMCL_BACKEND_INPUT_EVENT) events.push_back(event);
    CHECK(status == CMCL_BACKEND_INPUT_EMPTY);
    return events;
}

CmclInputEvent Relative(uint64_t epoch) {
    CmclInputEvent event{};
    event.header.abiVersion = CMCL_INPUT_EVENT_ABI_VERSION;
    event.header.structSize = static_cast<uint16_t>(sizeof(event));
    event.header.eventType = CMCL_INPUT_EVENT_POINTER_RELATIVE;
    event.header.sessionEpoch = epoch;
    event.header.source = CMCL_INPUT_SOURCE_MOUSE;
    event.header.deviceId = 8u;
    event.header.deviceClass = CMCL_INPUT_DEVICE_CLASS_MOUSE;
    event.payload.pointerRelative.rawDx = 10.0;
    event.payload.pointerRelative.rawDy = 20.0;
    return event;
}

// 自动重开期间鼠标仍在动：代理表的 getSnapshot（启动 drain 读空后、READY 前）先代生产者
// 写一条运动再转发。旧 core 会因这条记录拒绝 READY，重开失败、Next 返回 NOT_READY。
CmclInputHostApiV1 gReopenProxy{};
uint64_t gReopenEpoch = 0u;
bool gReopenMotionPending = false;
int32_t ReopenProxySnapshot(CmclInputSnapshotV1* output) {
    if (gReopenMotionPending) {
        gReopenMotionPending = false;
        const auto motion = Relative(gReopenEpoch);
        CHECK(cmclInputGetHostApiV1()->submitEvent(&motion) == CMCL_INPUT_OK);
    }
    return cmclInputGetHostApiV1()->getSnapshot(output);
}
void ArmReopenMotion(uint64_t epoch) {
    gReopenEpoch = epoch;
    gReopenMotionPending = true;
    // 本单线程夹具切换真实 descriptor，只给重开时解析的新 consumer 注入快照边缘。
    CHECK(cmclInputHostDescriptorClearV1() == CMCL_INPUT_HOST_DESCRIPTOR_OK);
    CHECK(cmclInputHostDescriptorPublishV1(&gReopenProxy) == CMCL_INPUT_HOST_DESCRIPTOR_OK);
}

// 状态基线不是历史输入重放。SDL在core中因积压退休后，只继续原来的Next轮询，
// 不再次SetActive/Hide/Show，也不重建全局text token；新incarnation须恢复focus/capture
// 和当前文本会话，接收新键/同token commit，但不得伪造仍按住的旧W的第二次DOWN。
// motionDuringReopen：重开握手期间再注入一条运动，重开仍须一次成功且该运动在 READY 后送达。
void TestAutomaticPressureReopen(const CmclInputHostApiV1* api,
                                  uint64_t epoch, bool withText,
                                  bool motionDuringReopen) {
    cmclBackendInputSetActive(CMCL_BACKEND_INPUT_LWJGL2, 1);
    Drain(CMCL_BACKEND_INPUT_LWJGL2);
    auto capture = Relative(epoch);
    capture.header.eventType = CMCL_INPUT_EVENT_CAPTURE_CHANGED;
    capture.payload = {};
    capture.payload.capture.requested = 1u;
    capture.payload.capture.active = 1u;
    capture.payload.capture.reason = CMCL_INPUT_CAPTURE_REASON_GRANTED;
    CHECK(api->submitEvent(&capture) == CMCL_INPUT_OK);
    if (withText) {
        auto text = Relative(epoch);
        text.header.eventType = CMCL_INPUT_EVENT_TEXT_SESSION_CHANGED;
        text.header.source = CMCL_INPUT_SOURCE_IME;
        text.header.deviceId = 0u;
        text.header.deviceClass = CMCL_INPUT_DEVICE_CLASS_UNKNOWN;
        text.payload = {};
        text.payload.textSession.textSessionId = 77u;
        text.payload.textSession.change = CMCL_INPUT_TEXT_SESSION_STARTED;
        text.payload.textSession.reason = CMCL_INPUT_TEXT_SESSION_REASON_EXPLICIT;
        CHECK(api->submitEvent(&text) == CMCL_INPUT_OK);
    }
    Drain(); Drain(CMCL_BACKEND_INPUT_LWJGL2);
    auto key = Relative(epoch);
    key.header.eventType = CMCL_INPUT_EVENT_PHYSICAL_KEY;
    key.header.source = CMCL_INPUT_SOURCE_KEYBOARD;
    key.header.deviceClass = CMCL_INPUT_DEVICE_CLASS_UNKNOWN;
    key.payload = {};
    key.payload.physicalKey.physicalKey = 2039u; // W保持在全局core里，不能被兄弟压力清掉。
    key.payload.physicalKey.action = CMCL_INPUT_ACTION_DOWN;
    CHECK(api->submitEvent(&key) == CMCL_INPUT_OK);
    Drain(); Drain(CMCL_BACKEND_INPUT_LWJGL2);
    for (unsigned i = 0u; i < 600u; ++i) {
        auto motion = Relative(epoch);
        CHECK(api->submitEvent(&motion) == CMCL_INPUT_OK);
        Drain(CMCL_BACKEND_INPUT_LWJGL2); // 活跃兄弟逐条消费，只有SDL停止拉取。
    }
    if (motionDuringReopen) ArmReopenMotion(epoch);
    const auto recovered = Drain(); // 内部遇STALE→Close→下次Next重新Open，真实生产链。
    if (motionDuringReopen) {
        CHECK(cmclInputHostDescriptorClearV1() == CMCL_INPUT_HOST_DESCRIPTOR_OK);
        CHECK(cmclInputHostDescriptorPublishV1(api) == CMCL_INPUT_HOST_DESCRIPTOR_OK);
    }
    CHECK(!gReopenMotionPending); // 注入确实发生在重开握手之中。
    unsigned resets = 0u, focused = 0u, captured = 0u, currentText = 0u, relative = 0u;
    for (const auto& event : recovered) {
        resets += event.eventType == CMCL_BACKEND_INPUT_EVENT_RESET;
        focused += event.eventType == CMCL_BACKEND_INPUT_EVENT_FOCUS && event.action == 1u;
        captured += event.eventType == CMCL_BACKEND_INPUT_EVENT_CAPTURE && event.action == 1u;
        currentText += event.eventType == CMCL_BACKEND_INPUT_EVENT_TEXT_SESSION &&
            event.deviceId == 77u && event.code == CMCL_INPUT_TEXT_SESSION_STARTED;
        relative += event.eventType == CMCL_BACKEND_INPUT_EVENT_RELATIVE;
        CHECK(event.eventType != CMCL_BACKEND_INPUT_EVENT_KEY ||
              event.action == CMCL_BACKEND_INPUT_ACTION_UP);
    }
    CHECK(resets == 1u && focused == 1u && captured == 1u);
    CHECK(currentText == (withText ? 1u : 0u));
    CHECK(relative == (motionDuringReopen ? 1u : 0u));
    CmclInputSnapshotV1 snapshot{};
    snapshot.abiVersion = CMCL_INPUT_HOST_API_VERSION;
    snapshot.structSize = static_cast<uint16_t>(sizeof(snapshot));
    CHECK(api->getSnapshot(&snapshot) == CMCL_INPUT_OK);
    CHECK(snapshot.heldControlCount == 1u && snapshot.captureActive == 1u);
    key.payload.physicalKey.physicalKey = 2017u;
    CHECK(api->submitEvent(&key) == CMCL_INPUT_OK);
    const auto freshKey = Drain();
    CHECK(freshKey.size() == 1u && freshKey[0].eventType == CMCL_BACKEND_INPUT_EVENT_KEY &&
          freshKey[0].action == CMCL_BACKEND_INPUT_ACTION_DOWN && freshKey[0].code == 4);
    Drain(CMCL_BACKEND_INPUT_LWJGL2);
    if (withText) {
        auto commit = Relative(epoch);
        commit.header.eventType = CMCL_INPUT_EVENT_TEXT_COMMIT;
        commit.header.source = CMCL_INPUT_SOURCE_IME;
        commit.header.deviceId = 0u;
        commit.header.deviceClass = CMCL_INPUT_DEVICE_CLASS_UNKNOWN;
        commit.payload = {};
        commit.payload.textCommit.textSessionId = 77u;
        const uint8_t input[] = {'o', 'k'};
        CHECK(api->submitTextPacket(&commit, input, sizeof(input)) == CMCL_INPUT_OK);
        for (uint32_t backend : {CMCL_BACKEND_INPUT_SDL3, CMCL_BACKEND_INPUT_LWJGL2}) {
            const auto delivered = Drain(backend);
            CHECK(delivered.size() == 1u && delivered[0].eventType == CMCL_BACKEND_INPUT_EVENT_TEXT_COMMIT);
            uint8_t bytes[8]{};
            uint32_t count = 0u;
            CHECK(cmclBackendInputReadText(backend, delivered[0].deviceId,
                                          bytes, sizeof(bytes), &count) == CMCL_BACKEND_INPUT_EVENT);
            CHECK(count == 2u && bytes[0] == 'o' && bytes[1] == 'k');
            CHECK(cmclBackendInputReleaseText(backend, delivered[0].deviceId) == CMCL_BACKEND_INPUT_EVENT);
        }
    }
    CHECK(api->requestReset(CMCL_INPUT_RESET_EXPLICIT) == CMCL_INPUT_OK);
    Drain(); Drain(CMCL_BACKEND_INPUT_LWJGL2);
    cmclBackendInputSetActive(CMCL_BACKEND_INPUT_LWJGL2, 0);
    Drain();
    std::cout << "automatic reopen withText=" << withText
              << " motionDuringReopen=" << motionDuringReopen
              << ": focus/capture restored, no historical DOWN, new key"
              << (withText ? "/same-token commit delivered" : " delivered") << '\n';
}
} // namespace

int main() {
#ifdef _WIN32
    CHECK(_putenv_s("CMCL_GLFW_INPUT_BACKEND", "typed") == 0);
#else
    CHECK(setenv("CMCL_GLFW_INPUT_BACKEND", "typed", 1) == 0);
#endif
    const auto* api = cmclInputGetHostApiV1();
    gReopenProxy = *api;
    gReopenProxy.getSnapshot = ReopenProxySnapshot;
    CHECK(cmclInputHostDescriptorPublishV1(api) == CMCL_INPUT_HOST_DESCRIPTOR_OK);
    uint64_t epoch = 0u;
    CHECK(api->beginSession(&epoch) == CMCL_INPUT_OK);
    CHECK(api->publishFocus(1u) == CMCL_INPUT_OK);
    // 内部基线的IME来源恢复不能扩展外部写入权限：伪造synthetic来源仍拒绝，
    // 即使来源正确，SYNTHETIC标志也不能绕过尚无READY后端的文本准入。
    auto forged = Relative(epoch);
    forged.header.eventType = CMCL_INPUT_EVENT_TEXT_SESSION_CHANGED;
    forged.header.source = CMCL_INPUT_SOURCE_SYNTHETIC;
    forged.header.deviceId = 0u;
    forged.header.deviceClass = CMCL_INPUT_DEVICE_CLASS_UNKNOWN;
    forged.header.flags = CMCL_INPUT_EVENT_FLAG_SYNTHETIC;
    forged.payload = {};
    forged.payload.textSession.textSessionId = 99u;
    forged.payload.textSession.change = CMCL_INPUT_TEXT_SESSION_STARTED;
    forged.payload.textSession.reason = CMCL_INPUT_TEXT_SESSION_REASON_EXPLICIT;
    CHECK(api->submitEvent(&forged) == CMCL_INPUT_ERROR_INVALID_ARGUMENT);
    forged.header.source = CMCL_INPUT_SOURCE_IME;
    CHECK(api->submitEvent(&forged) == CMCL_INPUT_ERROR_INVALID_ARGUMENT);
    forged.header.flags = 0u;
    CHECK(api->submitEvent(&forged) == CMCL_INPUT_ERROR_BACKEND_NOT_READY);
    cmclBackendInputSetActive(CMCL_BACKEND_INPUT_SDL3, 1);
    Drain(); // 实际baseline/READY握手，之后生产者准入才成立。
    auto event = Relative(epoch);
    CHECK(api->submitEvent(&event) == CMCL_INPUT_OK);
    // 未注册时必须明确丢弃而不是原量透传。
    for (const auto& missing : Drain()) {
        CHECK(missing.eventType != CMCL_BACKEND_INPUT_EVENT_RELATIVE);
    }
    CHECK(cmclBackendInputSetLookProcessorV1(nullptr) == 0);
    CHECK(cmclBackendInputSetLookProcessorV1(cmcl_process_source_look_delta) == 1);
    CHECK(cmclBackendInputSetLookProcessorV1(cmcl_process_source_look_delta) == 1);
    CHECK(cmclBackendInputSetLookProcessorV1(OtherProcessor) == 0);
    CHECK(cmclBackendInputSetLookResetV1(nullptr) == 0);
    CHECK(cmclBackendInputSetLookResetV1(ResetProcessor) == 1);
    CHECK(cmclBackendInputSetLookResetV1(ResetProcessor) == 1);
    CHECK(cmclBackendInputSetLookResetV1(OtherReset) == 0);
    CHECK(cmcl_set_source_look_sensitivity(CMCL_INPUT_SOURCE_PHYSICAL_KBM, 2.0));
    CHECK(cmcl_set_source_look_invert_y(CMCL_INPUT_SOURCE_PHYSICAL_KBM, true));
    CHECK(api->submitEvent(&event) == CMCL_INPUT_OK);
    const auto output = Drain();
    CHECK(output.size() == 1u);
    CHECK(output[0].eventType == CMCL_BACKEND_INPUT_EVENT_RELATIVE);
    CHECK(output[0].wheelX == 20.0f && output[0].wheelY == -40.0f);
    CHECK(output[0].deviceId == 8u);
    CHECK(output[0].resetReason == CMCL_INPUT_DEVICE_CLASS_MOUSE);
    CHECK(output[0].monotonicTimeNs != 0u);
    // SDL最终聚合需要保留每个物理identity：两只鼠标同键必须各出DOWN/UP，
    // 不能在本层只出A的DOWN和B的末UP，导致SDL source找不到配对持有。
    CmclInputEvent button{};
    button.header = event.header;
    button.header.eventType = CMCL_INPUT_EVENT_POINTER_BUTTON;
    button.payload.pointerButton.nativeButton = 1u;
    button.payload.pointerButton.action = CMCL_INPUT_ACTION_DOWN;
    button.header.deviceId = 41u;
    CHECK(api->submitEvent(&button) == CMCL_INPUT_OK);
    button.header.deviceId = 42u;
    CHECK(api->submitEvent(&button) == CMCL_INPUT_OK);
    const auto downs = Drain();
    CHECK(downs.size() == 2u);
    CHECK(downs[0].eventType == CMCL_BACKEND_INPUT_EVENT_BUTTON);
    CHECK(downs[0].deviceId == 41u && downs[1].deviceId == 42u);
    CHECK(downs[0].action == CMCL_BACKEND_INPUT_ACTION_DOWN &&
          downs[1].action == CMCL_BACKEND_INPUT_ACTION_DOWN);
    button.payload.pointerButton.action = CMCL_INPUT_ACTION_UP;
    button.header.deviceId = 41u;
    CHECK(api->submitEvent(&button) == CMCL_INPUT_OK);
    const auto firstUp = Drain();
    CHECK(firstUp.size() == 1u && firstUp[0].deviceId == 41u &&
          firstUp[0].action == CMCL_BACKEND_INPUT_ACTION_UP);
    button.header.deviceId = 42u;
    CHECK(api->submitEvent(&button) == CMCL_INPUT_OK);
    const auto lastUp = Drain();
    CHECK(lastUp.size() == 1u && lastUp[0].deviceId == 42u &&
          lastUp[0].action == CMCL_BACKEND_INPUT_ACTION_UP);
    // L2只负责离散事件，它自己的baseline/局部退出不得清GLFW/SDL的physical时钟。
    const unsigned beforeL2 = resetCalls;
    cmclBackendInputSetActive(CMCL_BACKEND_INPUT_LWJGL2, 1);
    Drain(CMCL_BACKEND_INPUT_LWJGL2);
    cmclBackendInputSetActive(CMCL_BACKEND_INPUT_LWJGL2, 0);
    Drain();
    CHECK(resetCalls == beforeL2);
    double dx = 0.0, dy = 0.0;
    CHECK(!cmcl_process_source_look_delta(CMCL_INPUT_SOURCE_PHYSICAL_KBM,
                                         1.0, 1.0, 1, &dx, &dy));
    CHECK(cmcl_process_source_look_delta(CMCL_INPUT_SOURCE_TOUCH_CONTROLS,
                                        10.0, 0.0, 1000000000, &dx, &dy));
    CHECK(api->requestReset(CMCL_INPUT_RESET_EXPLICIT) == CMCL_INPUT_OK);
    Drain();
    CHECK(resetCalls > beforeL2);
    CHECK(cmcl_process_source_look_delta(CMCL_INPUT_SOURCE_PHYSICAL_KBM,
                                        1.0, 1.0, 1, &dx, &dy));
    CHECK(cmcl_flush_source_look_delta(CMCL_INPUT_SOURCE_TOUCH_CONTROLS,
                                      true, &dx, &dy));
    CHECK(dx > 0.0); // SDL的physical reset没有连坐触控平滑尾量。
    // AR3：core尚未溢出的最大合法积压，pull桥必须逐条取走，不能因自己的128槽整批复位。
    for (unsigned count : {128u, 129u, 130u, 200u, 256u}) {
        for (unsigned i = 0; i < count; ++i) {
            const auto queued = Relative(epoch);
            CHECK(api->submitEvent(&queued) == CMCL_INPUT_OK);
        }
        const auto batch = Drain();
        CHECK(batch.size() == count);
        for (const auto& item : batch) CHECK(item.eventType == CMCL_BACKEND_INPUT_EVENT_RELATIVE);
    }
    TestAutomaticPressureReopen(api, epoch, false, false);
    // V1旧消费者仍取得core序号；只有新有序入口返回共同顺序，并严格保留fence外记录。
    for (unsigned i = 0; i < 10u; ++i) (void)cmclInputNextInteractionOrder();
    const auto orderedMotion = Relative(epoch);
    CHECK(api->submitEvent(&orderedMotion) == CMCL_INPUT_OK);
    cmcl::input::CoreObservabilityV1 observation{};
    CHECK(cmcl::input::HostInputStateCore().GetObservability(&observation) == CMCL_INPUT_OK);
    CmclBackendInputEvent wire{};
    CHECK(cmclBackendInputNext(CMCL_BACKEND_INPUT_SDL3, &wire) == CMCL_BACKEND_INPUT_EVENT);
    CHECK(wire.sequence == observation.lastSequence);
    CHECK(api->submitEvent(&orderedMotion) == CMCL_INPUT_OK);
    const uint64_t order = api->interactionFence();
    CHECK(cmclBackendInputNextThrough(CMCL_BACKEND_INPUT_SDL3, &wire, order - 1u) == CMCL_BACKEND_INPUT_EMPTY);
    CHECK(cmclBackendInputNextThrough(CMCL_BACKEND_INPUT_SDL3, &wire, order) == CMCL_BACKEND_INPUT_EVENT);
    CHECK(wire.sequence == order);
    TestAutomaticPressureReopen(api, epoch, true, false);
    TestAutomaticPressureReopen(api, epoch, false, true);
    TestAutomaticPressureReopen(api, epoch, true, true);
    cmclBackendInputSetActive(CMCL_BACKEND_INPUT_SDL3, 0);
    CmclBackendInputEvent inactive{};
    CHECK(cmclBackendInputNext(CMCL_BACKEND_INPUT_SDL3, &inactive) ==
          CMCL_BACKEND_INPUT_ERROR_NOT_READY);
    CHECK(api->endSession(epoch) == CMCL_INPUT_OK);
    std::cout << "backend_input_live_bridge_test: PASS\n";
}
