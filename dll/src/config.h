#pragma once
#include <cstdint>

// 目标参数：先攻第 7 人 = 本地 1 + 远程 6。
// 改这里即可派生全部 patch 新值；不要在别处写死 6。
// 注意：远程数 >6 时，6 槽对象 shadow 数组、player number、
// 幻影类型、包路由都还没验证，参数化只是为后续留口。
namespace ds3x {
inline constexpr int32_t kRemoteSlots = 6;          // 原版 5
inline constexpr int32_t kTotalPlayers = kRemoteSlots + 1;
inline constexpr int32_t kPlayerGameDataSize = 0x950;
inline constexpr int32_t kAllocHeader = 0x10;
inline constexpr int32_t kAllocSize = kRemoteSlots * kPlayerGameDataSize + kAllocHeader; // 6 -> 0x37F0
static_assert(kAllocSize == 0x37F0, "6 remote slots must give 0x37F0");
} // namespace ds3x
