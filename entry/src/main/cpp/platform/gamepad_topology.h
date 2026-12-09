#pragma once
#include "desktop_host_api.h"

// 在既有 reader 上保留一个负槽供 GLFW 查询热插拔。旧 reader 在启用时返回 0、停用时
// 返回 -1；新 reader 在停用时也返回有效空拓扑，故可区分“旧实现”与“已断开”。
enum { CMCL_PAD_TOPOLOGY_QUERY = -2, CMCL_PAD_TOPOLOGY_CHANGED = 1,
       CMCL_PAD_TOPOLOGY_UNCHANGED = 2, CMCL_PAD_SLOT_COUNT = 16 };
#ifdef __cplusplus
namespace cmcl::desktop {
constexpr int GamepadTopologyQuery = CMCL_PAD_TOPOLOGY_QUERY;
constexpr int GamepadTopologyChanged = CMCL_PAD_TOPOLOGY_CHANGED;
constexpr int GamepadTopologyUnchanged = CMCL_PAD_TOPOLOGY_UNCHANGED;
constexpr int GamepadSlotCount = CMCL_PAD_SLOT_COUNT;
using GamepadGenerations = uint64_t[GamepadSlotCount];
// 请求仅用 generation 传上次 revision；变化时 connected 返回位图，id 的原始字节容纳
// 各槽 64 位代次。读写两端均 memcpy，不把 char 数组转换成需要对齐的整数指针。
static_assert(sizeof(CmclDesktopGamepad::id) == sizeof(GamepadGenerations));
}
#endif
