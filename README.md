# DS3 Session Expansion

**黑暗之魂3 · 无封号开关 + 7 人联机扩容实验 / Dark Souls III: No-Ban switch + 7-player session expansion**

A research project on the *Dark Souls III* (v1.15.2) session layer: the
existing No-Ban switch changes, plus an experimental expansion of the
remote-player limit from 5 to 6 (7 players total including the host),
delivered two ways — a runtime DLL and an offline EXE patcher.

基于《黑暗之魂3》1.15.2 会话层的逆向研究：在原有 No-Ban 开关改动之上，
实验性地把远程玩家上限从 5 扩到 6（连房主共 7 人），提供 DLL 运行时
注入与 EXE 离线 patch 两种交付方式。

> ⚠️ **Status / 状态：experimental, NOT verified in game.**
> 实验阶段，**尚未实机验证**。第 7 人能否进房、生成幻影、同步动作与
> 伤害、正常退出，全部待测。Private sessions only — do not use on
> official servers. 仅限私人会话，**不要在官方服务器使用**，有封号与
> 存档损坏风险，使用前务必备份存档与原版 EXE。

## What was found / 逆向结论

- Remote players are hard-coded as 5 `PlayerGameData` slots
  (`exe+5950F4` allocates `0x2EA0` bytes; `exe+597100` returns 5).
  远程玩家写死 5 槽：分配大小、构造次数、查找/清理循环、上限判断
  共 15 个立即数位点，全部逐字节核实。
- New-peer index allocation (`exe+78CA30`) has no full-room check in the
  Frpg layer; a full session would write index `-1` into the peer list.
  新 peer 分配路径无满员检查，扩容必须自加 `-1` 检查（DLL hook）。
- The character container is dynamically counted and does not block a
  7th player. 角色容器动态计数，不拦第 7 人。
- A 6-slot phantom object (`[GameMan+C60]`, inline `6 × 0x1C`) cannot
  simply be patched to 7 — it would overflow adjacent fields. It needs
  a shadow-array hook (DLL). 6 槽幻影对象内嵌数组，改计数会溢出，
  需 DLL 影子数组方案。
- Still unknown: Sprj peer-vector writer, matchmaking-layer limits,
  player-number / phantom-type allocation, packet routing.
  未知项：Sprj peer 表写入者、匹配层上限、player number 分配、包路由。

Full analysis: [`reports/peer-index-alloc.md`](reports/peer-index-alloc.md).

## Deliverable 1 — DLL (runtime) / DLL 运行时版

Source in [`dll/`](dll/). Applies the 12 patch groups in memory with
per-site original-value verification (mismatch = skip, never blind-write),
plus hooks for the `-1` check and the 6-slot shadow array (both currently
stubs, disabled until verified). Must be injected early, before the
`PlayerGameData` array is constructed.

源码在 `dll/`。内存中逐条校验原值后 patch（对不上跳过，绝不盲写）；
两个 hook 目前是桩、未启用。必须在游戏构造玩家数组前早期注入。

Build / 构建（MSVC x64，未实际编译验证）：

```bat
cmake -S dll -B dll/build -A x64
cmake --build dll/build --config Release
```

## Deliverable 2 — EXE patcher (offline) / EXE 离线 patch 版

[`patch_exe.py`](patch_exe.py) reads your exe, verifies all 15 sites,
and writes a **new** file — it refuses to overwrite the input or an
existing output. Back up the original first.

读取 EXE、校验全部 15 个位点、写出**新文件**；拒绝覆盖原文件与已有
输出。先备份原版。

```bash
python patch_exe.py DarkSoulsIII.exe DarkSoulsIII_7p.exe --dry-run  # verify only
python patch_exe.py DarkSoulsIII.exe DarkSoulsIII_7p.exe
```

Note: the EXE patch covers the 12 immediate-value groups only. The
6th-byte initialization (P12), the `-1` check, and the 6-slot shadow
array are DLL-only, so the patched EXE alone is **not** a complete
7-player build yet.

注意：EXE patch 只覆盖 12 组立即数。第 6 字节清零（P12）、满员
`-1` 检查、6 槽影子数组都在 DLL 里，单靠改好的 EXE 还不是完整的
7 人版本。

## Roadmap / 路线

1. Verify hook sites in x64dbg (`78CAAF..78CD45`, 19 `mov/cmp 6` sites).
2. Build the DLL on Windows; test 7th player join/spawn/sync/exit in a
   private session.
3. Trace the Sprj peer-vector writer and matchmaking limits.
4. Only then consider larger sessions (10/16/32) — "unlimited" is bounded
   by bandwidth, CPU, and sync volume, not by a single constant.

## Disclaimer / 免责声明

Unofficial fan research, not affiliated with FromSoftware or Bandai
Namco. Use at your own risk; back up your save and executable first.

非官方粉丝研究，与 FromSoftware / Bandai Namco 无关。风险自负，
使用前备份存档与 EXE。
