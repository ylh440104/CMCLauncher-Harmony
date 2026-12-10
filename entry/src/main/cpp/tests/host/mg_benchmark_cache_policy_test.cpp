#include "mg_benchmark_cache_policy.h"
#include "ohos_frame_rate_hint.h"

#include <iostream>

using cmcl::mgbench::CacheDecision;
using cmcl::mgbench::CacheProbeState;
using cmcl::mgbench::GateDecision;

static_assert(cmcl::mgbench::DecideGate(false, false, true) ==
                  GateDecision::Disabled,
              "benchmark must be disabled by default");
static_assert(cmcl::mgbench::DecideGate(true, false, true) ==
                  GateDecision::Rejected,
              "a disposable context acknowledgement is mandatory");
static_assert(cmcl::mgbench::DecideCache(CacheProbeState::Malformed, false) ==
                  CacheDecision::Run,
              "bad cache data must never be treated as a hit");
static_assert(
    cmcl::mgbench::DecideCache(CacheProbeState::IdentityMismatch, false) ==
        CacheDecision::Run,
    "identity mismatch must invalidate and re-measure after explicit opt-in");
static_assert(
    cmcl::mgbench::DecideCache(CacheProbeState::ValidIdentity, true) ==
        CacheDecision::Run,
    "force must re-run even with a valid cache entry");
static_assert(
    cmcl::mgbench::DecideCache(CacheProbeState::ValidIdentity, false) ==
        CacheDecision::Hit,
    "a matching cache may satisfy an explicit non-force request");

constexpr cmcl::ohos::FrameRateLifecycleState kActiveLifecycle = {
    1U, true, true};
constexpr cmcl::ohos::FrameRateSurfaceTransition kDestroyedFirst =
    cmcl::ohos::TransitionFrameRateSurface(kActiveLifecycle, false);
static_assert(kDestroyedFirst.applyInactiveBeforeDetach,
              "surface destroy must request inactive policy before detach");
static_assert(!cmcl::ohos::IsFrameRateLifecycleActive(kDestroyedFirst.next),
              "destroyed surface cannot remain lifecycle-active");
constexpr cmcl::ohos::FrameRateSurfaceTransition kRecreated =
    cmcl::ohos::TransitionFrameRateSurface(kDestroyedFirst.next, true);
static_assert(!kRecreated.applyInactiveBeforeDetach &&
                  cmcl::ohos::IsFrameRateLifecycleActive(kRecreated.next),
              "surface recreation must restore current foreground/focus state");

constexpr cmcl::ohos::FrameRateLifecycleState kBlurThenBackground =
    cmcl::ohos::WithFrameRateForegroundSource(
        cmcl::ohos::WithFrameRateFocus(kActiveLifecycle, false), 1U, false);
constexpr cmcl::ohos::FrameRateLifecycleState kBackgroundThenBlur =
    cmcl::ohos::WithFrameRateFocus(
        cmcl::ohos::WithFrameRateForegroundSource(kActiveLifecycle, 1U, false),
        false);
static_assert(kBlurThenBackground.foregroundSources ==
                      kBackgroundThenBlur.foregroundSources &&
                  kBlurThenBackground.focused == kBackgroundThenBlur.focused &&
                  !cmcl::ohos::IsFrameRateLifecycleActive(kBlurThenBackground) &&
                  !cmcl::ohos::IsFrameRateLifecycleActive(kBackgroundThenBlur),
              "focus/background callback order must converge to inactive");

constexpr cmcl::ohos::FrameRateLifecycleState kForegroundWhileBlurred =
    cmcl::ohos::WithFrameRateForegroundSource(
        cmcl::ohos::WithFrameRateFocus(kDestroyedFirst.next, false), 1U, true);
static_assert(!cmcl::ohos::IsFrameRateLifecycleActive(kForegroundWhileBlurred),
              "foreground before focus must stay inactive");
constexpr cmcl::ohos::FrameRateLifecycleState kFocusAfterForeground =
    cmcl::ohos::WithFrameRateFocus(
        cmcl::ohos::TransitionFrameRateSurface(kForegroundWhileBlurred, true)
            .next,
        true);
static_assert(cmcl::ohos::IsFrameRateLifecycleActive(kFocusAfterForeground),
              "focus after foreground and recreation must reactivate");

constexpr cmcl::ohos::FrameRatePolicy kAuto120 =
    cmcl::ohos::MakeFrameRatePolicy(120, 0, 0, 0, 0, true);
static_assert(kAuto120.min == 30 && kAuto120.max == 120 &&
                  kAuto120.expected == 120,
              "Auto must track the current display refresh rate");
constexpr cmcl::ohos::FrameRatePolicy kCapped60 =
    cmcl::ohos::MakeFrameRatePolicy(120, 0, 0, 0, 60, true);
// 旧档位只限制调度上限；固定面板投票在 controller 的独立入口中验证。
static_assert(kCapped60.min == 30 && kCapped60.max == 60 && kCapped60.expected == 60,
              "legacy caps must leave the lower bound adaptive");
constexpr cmcl::ohos::FrameRatePolicy kCapAboveDisplay =
    cmcl::ohos::MakeFrameRatePolicy(90, 0, 0, 0, 120, true);
static_assert(kCapAboveDisplay.min == 30 && kCapAboveDisplay.max == 90 && kCapAboveDisplay.expected == 90,
              "a ceiling above the display rate must not raise the panel request");
constexpr cmcl::ohos::FrameRatePolicy kInactiveCapped =
    cmcl::ohos::MakeFrameRatePolicy(120, 0, 0, 0, 60, false);
static_assert(kInactiveCapped.min == 30 && kInactiveCapped.max == 30 &&
                  kInactiveCapped.expected == 30,
              "background/focus loss must override a foreground cap");

constexpr cmcl::ohos::FrameRateLifecycleState kTwoForegroundSources =
    cmcl::ohos::WithFrameRateForegroundSource(kActiveLifecycle, 2U, true);
constexpr cmcl::ohos::FrameRateLifecycleState kOneForegroundSourceRemains =
    cmcl::ohos::WithFrameRateForegroundSource(kTwoForegroundSources, 1U,
                                               false);
static_assert(kOneForegroundSourceRemains.foregroundSources == 2U &&
                  cmcl::ohos::IsFrameRateLifecycleActive(
                      kOneForegroundSourceRemains),
              "out-of-order Ability background must preserve another owner");

int main() {
    cmcl::mgbench::IdentityFields first;
    first.cacheSchema = 1;
    first.benchmarkReportVersion = 3;
    first.renderer = "fixture-renderer";
    first.driver = "fixture-driver";
    first.frontendVersion = "fixture-frontend";
    first.mobileGluesVersion = "2.0.0.0:type=10:suffix=";
    first.mobileGluesCommit =
        "1111111111111111111111111111111111111111";
    first.mobileGluesBuildIdentity =
        "schema=1:source=1111111111111111111111111111111111111111:"
        "worktree=aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa:"
        "state=dirty:options=bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb";
    first.hostBuildIdentity =
        "source=aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa:state=clean:compiler=fixture";
    first.hostAbi = "glfw-cmcl-mg-benchmark-v3";

    cmcl::mgbench::IdentityFields second = first;
    second.mobileGluesCommit =
        "2222222222222222222222222222222222222222";

    const std::string firstKey = cmcl::mgbench::IdentityCacheKey(first);
    const std::string secondKey = cmcl::mgbench::IdentityCacheKey(second);
    if (firstKey.size() != 16 || secondKey.size() != 16 ||
        firstKey == secondKey) {
        std::cerr << "identity key did not invalidate across MG commits\n";
        return 1;
    }

    second = first;
    second.mobileGluesBuildIdentity =
        "schema=1:source=1111111111111111111111111111111111111111:"
        "worktree=cccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccc:"
        "state=dirty:options=bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb";
    if (firstKey == cmcl::mgbench::IdentityCacheKey(second)) {
        std::cerr << "identity key did not invalidate across dirty MG content\n";
        return 1;
    }

    second = first;
    second.hostBuildIdentity =
        "source=bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb:state=clean:compiler=fixture";
    if (firstKey == cmcl::mgbench::IdentityCacheKey(second)) {
        std::cerr << "identity key did not invalidate across host builds\n";
        return 1;
    }

    second = first;
    second.hostAbi = "glfw-cmcl-mg-benchmark-v4";
    if (firstKey == cmcl::mgbench::IdentityCacheKey(second)) {
        std::cerr << "identity key did not invalidate across host ABI\n";
        return 1;
    }

    std::cout << "mg_benchmark_cache_policy_test: PASS\n";
    return 0;
}
