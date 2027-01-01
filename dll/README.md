# DS3 联机人数扩容 DLL 骨架

目标：先攻第 7 人（本地 1 + 远程 6，原版远程 5）。依据
`../reports/peer-index-alloc.md`。**骨架阶段：未编译、未注入、不可用。**
所有未核实处都设计成跳过/不启用，不会盲改内存。

## 文件
- `src/config.h` — 目标人数参数 `kRemoteSlots=6`，其余新值全部派生。
- `src/patches.h/.cpp` — 12 组 patch 表 + 校验式写入（原值对不上就跳过）。
- `src/hooks.h/.cpp` — findFreeSlot -1 检查、6 槽对象 shadow 数组、P12 补清零。
- `src/dllmain.cpp` — 入口，注入后跑 patch + hook 桩。
- `CMakeLists.txt` — MSVC x64 构建（`cmake -A x64`），尚未实际编译验证。

## 12 组 patch（地址 / 原值 / 新值）
立即数偏移 `immOffset` 已从 v2/v3 报告 contextHex 逐条提取原字节核实
（15 点全证实，见报告 §7）。P10 cmp 在 597379/597A49/598999，
P11c cmp 在 8FDB9E（报告 RVA 为函数内位置，已修正）。
ApplyPatches 仍逐条校验原值，对不上跳过。

| 组 | RVA | 原 | 新 | 说明 |
|---|---|---|---|---|
| P01 | 5950F4 | 0x2EA0 | 0x37F0 | PlayerGameData 分配大小 |
| P02 | 595105 | 5 | 6 | 构造次数/头count/占用数组大小 |
| P03 | 595156 | 5 | 6 | 构造循环 cmp |
| P04 | 597100 | 5 | 6 | getMaxRemotePlayers |
| P05 | 596A64 | 4 | 5 | resetNetPlayer |
| P06 | 596E6C | 5 | 6 | findFreeSlot |
| P07 | 5989C0 | 4 | 5 | markUsed |
| P08 | 597140 | 4 | 5 | getPlayerGameData(index) |
| P09 | 597312 | 4 | 5 | getPlayerGameDataByPeer |
| P10 | 597379/597A49/598999 | 5 | 6 | 按 id 查找三处 |
| P11 | 78C90C/78CF39/8FDB9E | 5 | 6 | 全清槽位三处 |
| P12 | 595182 起 | — | — | 占用/D5 第 6 字节清零，hook 补，待核实 |

## 两个 hook
1. **findFreeSlot -1 检查**：78CA30 没查 -1，满员下标 -1 入链表。
   方案在 78CAAF call 后插 cave，-1 跳收尾（候选 78CD45）。
   待核实：原字节/指令边界、78CD45 期望的栈与寄存器状态、ebx 赋值点。
2. **6 槽对象** `[GameMan+C60]` obj+20 起 6×0x1C 后紧贴 C8 数组，
   改计数溢出。方案 shadow 数组：第 7 人只写自有数组，
   查找/遍历 hook 合并两边。19 处已定性（报告 §7）：18 处遍历边界，686908 是类型 switch 不要改。

## 还没解决（报告 §4/§6）
- Sprj vector +140 写入者未找到；匹配层上限未追。
- WorldChrMan 玩家 slot 视图（CT +40 步长 0x38）分配未找到；
  角色本体容器是动态计数，不拦第 7 人。
- player number / 幻影类型分配、包路由未追。
- 注入时机：P01/P02 在构造期，必须启动早期注入，方式待定。

## 下一步核实清单
1. ~~15 个 patch 点 immOffset~~ 已填（contextHex 核实）。
2. 看 78CAAF..78CD45 全段，定 -1 检查 cave 与收尾。
3. ~~19 处 mov/cmp 6 定性~~ 已完成（报告 §7）。
4. 核 D5+6 字段、占用数组是否清零。
