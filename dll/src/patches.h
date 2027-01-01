#pragma once
#include <cstdint>
#include <cstddef>
#include "config.h"

// 12 组 patch（依据 reports/peer-index-alloc.md §4）。
// immOffset 已从 v2/v3 报告 contextHex 逐条提取原字节核实（2027-01-01）。
// P10/P11c 报告 RVA 是函数内位置，cmp 实际在 +0x11/+7，表内已改 cmp 起始。
// P12 仍 hook-only。ApplyPatches 仍逐条校验原值，对不上跳过。
namespace ds3x {

struct Patch {
    const char* id;
    uintptr_t rva;        // 指令起始 RVA (exe+)
    int immOffset;        // 立即数距指令起始的字节偏移，-1 = 待核实
    int immSize;          // 立即数字节数 (1/4)
    int32_t expectedOld;  // 原立即数值（已证实）
    int32_t newValue;     // 由 kRemoteSlots 派生
    const char* note;
};

inline constexpr int32_t N = kRemoteSlots; // 6

inline const Patch kPatches[] = {
    // P01 PlayerGameData 数组分配大小 5*0x950+0x10=0x2EA0 -> 0x37F0
    {"P01", 0x5950F4, 1, 4, 0x2EA0, kAllocSize, "mov edx,allocSize"},
    // P02 构造次数/头count/占用数组大小 一处全改
    {"P02", 0x595105, 2, 4, 5, N, "mov r14d,N"},
    // P03 构造循环
    {"P03", 0x595156, 3, 1, 5, N, "cmp rbx,N"},
    // P04 getMaxRemotePlayers
    {"P04", 0x597100, 1, 4, 5, N, "mov eax,N; ret"},
    // P05 resetNetPlayer 上限 (下标 0..N-1)
    {"P05", 0x596A64, 2, 1, 4, N - 1, "cmp ecx,N-1"},
    // P06 findFreeSlot 上限
    {"P06", 0x596E6C, 3, 1, 5, N, "cmp rax,N"},
    // P07 markUsed 上限
    {"P07", 0x5989C0, 2, 1, 4, N - 1, "cmp ecx,N-1"},
    // P08 getPlayerGameData(index)
    {"P08", 0x597140, 2, 1, 4, N - 1, "cmp ecx,N-1"},
    // P09 getPlayerGameDataByPeer
    {"P09", 0x597312, 2, 1, 4, N - 1, "cmp eax,N-1"},
    // P10 按 id 查找三处循环
    {"P10a", 0x597379, 2, 1, 5, N, "lookup loop cmp N"},
    {"P10b", 0x597A49, 2, 1, 5, N, "lookup loop cmp N"},
    {"P10c", 0x598999, 2, 1, 5, N, "lookup loop cmp N"},
    // P11 全清槽位三处循环
    {"P11a", 0x78C90C, 2, 1, 5, N, "cleanup loop cmp N"},
    {"P11b", 0x78CF39, 2, 1, 5, N, "cleanup loop cmp N"},
    {"P11c", 0x8FDB9E, 2, 1, 5, N, "cleanup loop cmp N"},
    // P12 占位：占用数组第 6 字节清零 + GameDataMan+D5 状态位第 6 字节。
    // 不是立即数 patch，靠 hooks.cpp 的 InitExtraSlotBytes() 在分配后补。
    // D5+6 处是否有别的字段 ★未核实，核实前不要启用。
    {"P12", 0x595182, -1, 0, 0, 0, "hook-only, see hooks.cpp TODO"},
};

bool ApplyPatches(uintptr_t moduleBase);
} // namespace ds3x
