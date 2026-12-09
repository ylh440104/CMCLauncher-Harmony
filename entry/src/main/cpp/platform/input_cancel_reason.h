#ifndef CMCL_INPUT_CANCEL_REASON_H
#define CMCL_INPUT_CANCEL_REASON_H

// 各原因都释放已有输入。几何暂停保留尚存的 surface 身份及组件焦点。
typedef enum {
    CMCL_INPUT_CANCEL_PAUSE = 1,
    CMCL_INPUT_CANCEL_BACKGROUND = 2,
    CMCL_INPUT_CANCEL_SURFACE_LOST = 3,
    CMCL_INPUT_CANCEL_PAGE_DISPOSE = 4,
    CMCL_INPUT_CANCEL_WINDOW_RECREATE = 5,
    CMCL_INPUT_CANCEL_FOCUS_LOST = 6,
    CMCL_INPUT_CANCEL_GEOMETRY_CHANGED = 7
} CmclInputCancelReason;

#ifdef __cplusplus
namespace cmcl::input {
// 仅实际 surface 退休或页面销毁撤销原捕获表面的生命周期资格。
constexpr bool InputCancelRetiresCaptureSurface(int reason) {
    return reason == CMCL_INPUT_CANCEL_SURFACE_LOST || reason == CMCL_INPUT_CANCEL_PAGE_DISPOSE;
}
}
#endif

#endif
