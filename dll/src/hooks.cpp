#include "hooks.h"
#include "config.h"
#include <windows.h>
#include <cstring>

// ============================================================
// Hook 1: findFreeSlot -1 检查
// 事实（peer-index-alloc.md §2/§6）：
//   78CA30 分配路径 78CAAF call 596E50(findFreeSlot)，
//   返回值没查 -1 就传给 markUsed 并写进节点。满员时下标 -1 入链表。
//   事件分发 78DD11 分支前也无人数检查，Frpg 层无满员拦截。
// 方案：在 78CAAF 的 call 之后插入 cave：
//     call findFreeSlot
//     cmp eax,-1
//     je  abort        ; 跳已有失败/收尾路径
//     ; 原后续指令 (78CAB8 call markUsed ...)
//   abort 候选 = 78CD45（已有/查到下标时的跳出点）。
// ★启用前必须核实：
//   1) 78CAAF..78CAB8 原字节与指令边界（cave 要搬走几字节）；
//   2) 到 78CD45 时栈/寄存器期望状态（rbx=下标? rsi=this? 是否已构造 value）；
//      若状态对不上，改走自写收尾：恢复保存寄存器后 ret 0。
//   3) ebx 在 78CAE6 写 value+40，确认 -1 检查点 ebx 是否已 = eax。
// ============================================================
namespace ds3x {
bool InstallFindFreeSlotCheck(uintptr_t /*base*/) {
    // TODO: 核实上述 3 点后，用 5 字节 jmp 到 cave 实现。
    // 骨架阶段返回 false，绝不盲跳。
    OutputDebugStringA("[ds3x] FindFreeSlotCheck 未启用: 待核实 78CAAF 字节与 78CD45 状态\n");
    return false;
}

// ============================================================
// Hook 2: [GameMan+C60] 6 槽对象（obj+20, 6 x 0x1C, 后紧贴 obj+C8 数组）
// 事实（§5）：改 6->7 直接溢出覆盖 C8 字段，单纯 patch 不可行；
//   对象构造/分配不在切片，大小未知。
// 方案（shadow 数组，不动原对象布局）：
//   - 自有数组 g_shadow[kTotalPlayers]，元素同原槽 0x1C 布局
//     （+0 id, +4 type, +8 状态, +C/+10 = -1，偏移以插入点 684E25 为准★待逐字段核实）。
//   - hook 插入函数 684D80：前 6 人照原逻辑写原数组并镜像 shadow；
//     第 7 人只写 shadow，返回成功，绕过 obj+18 < [Frpg+C] 与 6 槽找空。
//   - hook 查找/遍历点（mov/cmp 6 全表 683D16..687113 共 19 处）：
//     先查原数组，查不到再查 shadow 第 7 槽；遍历类改为合并迭代。
//   ★每个点属于哪个函数、是查找还是遍历，必须逐个反汇编定性后才能挂。
// 备选方案（不推荐先做）：分配大对象、把 C8 起字段整体后移 0x1C、
//   改全部字段偏移引用——引用点未知全集，漏一处就崩。
// ============================================================
struct ShadowSlot {
    int32_t id = -1;      // +0x00
    int32_t type = 0;     // +0x04
    int32_t state = 0;    // +0x08 (type1 时 =3)
    int32_t unkC = -1;    // +0x0C
    int32_t unk10 = -1;   // +0x10
    int32_t unk14 = 0;    // +0x14 ★待核实
    int32_t unk18 = 0;    // +0x18 ★待核实
};
static_assert(sizeof(ShadowSlot) == 0x1C, "slot stride must be 0x1C");
static ShadowSlot g_shadow[kTotalPlayers];

bool InstallSixSlotShadow(uintptr_t /*base*/) {
    memset(g_shadow, 0, sizeof(g_shadow));
    for (auto& s : g_shadow) s.id = -1;
    OutputDebugStringA("[ds3x] SixSlotShadow 未启用: 待逐个定性 19 处 mov/cmp 6\n");
    return false;
}

// P12：占用数组 [GameDataMan+28] 与状态位 GameDataMan+D5 的第 6 字节。
// P02 已把占用数组分配大小改到 6，但分配器是否清零 ★未证实；
// D5+6 是否撞别的字段 ★未核实。核实前不写。
void InitExtraSlotBytes() {
    OutputDebugStringA("[ds3x] InitExtraSlotBytes 未启用: 待核实清零与 D5+6 字段\n");
}
} // namespace ds3x
