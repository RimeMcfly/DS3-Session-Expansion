#pragma once
#include <cstdint>
namespace ds3x {
// 两个 hook 的安装入口。骨架阶段只声明+桩，未核实的跳转目标不启用。
bool InstallFindFreeSlotCheck(uintptr_t base); // findFreeSlot 返回 -1 时中止分配
bool InstallSixSlotShadow(uintptr_t base);     // [GameMan+C60] 6槽对象 shadow 数组
void InitExtraSlotBytes();                     // P12: 补第 6 字节清零（待核实）
} // namespace ds3x
