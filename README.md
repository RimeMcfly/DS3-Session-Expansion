# DS3 Session Expansion

黑暗之魂3，破解封号 + 联机扩容。

原版一个房间最多 6 个人。我想看看能不能塞进第 7 个，往后更多。

封号那部分已经破解了，就是之前「无封魂三」那套开关改动。扩容还在测试，没实机跑通，别当成品下。只在私人联机里测，别上官服。动手之前先备份游戏文件。

## 现在做到哪了

我把 1.15.2 的 EXE 逆了一遍。远程玩家在游戏里只有 5 个位置（加上房主正好 6 人），分配大小、循环次数、上限判断全是写死的，一共 15 处，已经逐个对过字节。

麻烦的地方有两个：

- 房间满了之后游戏不检查，新进来的人会拿到一个 -1 的编号直接写进名单。所以扩容的同时得自己加一道满员检查。
- 还有个幻影列表只有 6 格，后面紧贴着别的字段，硬改成 7 格会把后面的数据冲掉。这个得靠 DLL 在旁边另开一块地方接住第 7 个人。

好消息是角色本身没有人数上限，卡人的就是上面这些写死的数字。

还没摸清的：Sprj 那张 peer 表到底是谁在写、匹配层有没有别的上限、幻影编号怎么分配。详细记录在 [`reports/peer-index-alloc.md`](reports/peer-index-alloc.md)。

## 两种改法

**DLL 版**（源码在 [`dll/`](dll/)）：注入游戏内存里改，改之前逐处校验原值，对不上就跳过，不盲写。满员检查和第 7 格幻影也走 DLL。得赶在游戏建好玩家名单之前注入，也就是启动早期。两个 hook 还没启用，等核实完再开。

构建（MSVC x64，我还没实际编译过）：

```bat
cmake -S dll -B dll/build -A x64
cmake --build dll/build --config Release
```

**EXE 版**（[`patch_exe.py`](patch_exe.py)）：直接改 EXE 文件，15 处全部校验通过才写，写出来是新文件，不动你原来的。

```bash
python patch_exe.py DarkSoulsIII.exe DarkSoulsIII_7p.exe --dry-run
python patch_exe.py DarkSoulsIII.exe DarkSoulsIII_7p.exe
```

注意 EXE 版只改了那 15 处数字。满员检查、第 7 格幻影这些都在 DLL 里，所以光改 EXE 还凑不齐一个能用的 7 人版。

## 后面打算

先在 x64dbg 里把 hook 的位置核实完，编译 DLL，私人房间里测第 7 个人能不能进、能不能生成、动作伤害同步正不正常、退出来会不会崩。这一步过了，再往 10 人、16 人、32 人压。所谓「无数人」不存在，最后卡住的一定是带宽和同步量，不是某个数字。

---

Dark Souls III ban bypass + session expansion. The game caps a room at 6 players; I'm trying to fit a 7th, and more after that. The ban bypass part works (the old "No ban DS3" switch changes). The expansion is still untested in game — don't treat it as finished. Private sessions only, stay off the official servers, back up your game files first.

Reverse engineering notes (v1.15.2): remote players get exactly 5 hard-coded slots, 15 immediate-value sites verified byte by byte. Two problems: the game never checks for a full room (a 7th peer would get index -1 written into the list), and the 6-slot phantom array sits flush against other fields, so it can't just be patched to 7. Both need the DLL. The EXE patcher alone isn't a complete 7-player build yet.

Unofficial fan project, not affiliated with FromSoftware or Bandai Namco. Use at your own risk.
