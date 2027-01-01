# DS3 peer 下标分配 + 扩到第 7 人清单（2027-01-01）

方法：合并 v2 报告全部 contextHex（1,385,280 字节），objdump 锚定反汇编 13 个 exe+78BAB0 调用点及相关函数。地址均为 RVA（exe+）。目标：第 7 人 = 远程槽 5→6（下标 0..5）。

## 1) 13 个调用点逐个判断

| 调用点 | 形态 | 判断 |
|---|---|---|
| 465336 | WorldChrMan 查 ChrIns→8BC900 取 key→78BAB0→597140 取 PlayerGameData | 查询 |
| 59730D | 5972E0 内，cmp eax,4 ja 返回空，imul 950 | 按 peer 查 PlayerGameData |
| 77A6CA | 78B9D0 取 peer 列表遍历，-1 跳过，78E700 发包 type 0x1C | 广播查询 |
| 77A88A | 同上遍历，type 0xD | 广播查询 |
| 77ABAA | 同上遍历，type 0x1F | 广播查询 |
| 77AFFA | 同上遍历，type 0xC | 广播查询 |
| 77CCEA | 同上遍历，type 0xB | 广播查询 |
| 77D04A | 同上遍历，type 8 收包后 783D80 校验 | 收包查询 |
| 77D0DC | 78F1A0 后查下标→597140→写 [entry+10/+14/+110] | 收包填数据 |
| **78CA96** | **查不到（-1）才往下分配** | **分配路径，见 §2** |
| 8FF4C9 | 查下标→597140→5A6840 | 查询 |
| DE6F14 | 查不到跳 DE7051 返回空 | 查询 |
| DE70AE | cmp -1 setne | 存在性查询 |

12 个是查询/广播，只有 78CA96 是新 peer 分配。

## 2) 分配函数 exe+78CA30（onPeerJoin）

```
78CA6B call 78B990            ; 构造 key
78CA77 call 195A530           ; 已存在检查，存在跳 78CD45
78CA96 call 78BAB0            ; 查下标，已有跳 78CD45
78CAAA call 78E190            ; 未知（不在切片），疑似准入/上限检查 ★未证实
78CAAF call 596E50            ; findFreeSlot，见下
78CAB8 call 5989C0            ; markUsed(index)
78CAC1 call 195A340           ; 构造节点 value（栈上 0x40+）
78CAE1 call 195A4C0           ; value+0 = peer key
78CAE6 mov [value+40],ebx     ; value+0x40 = 下标
78CAF2 call 9F94A0            ; lea rcx,[this+18] 取值存 value+44
78CAFE mov r14,[this+C0]      ; 链表头
78CB10 lea rcx,[this+C0]; call 788160  ; 分配链表节点并拷贝 value（节点头 0x10，value 在 node+10，故下标在 node+50，与 78BAB0 返回 [node+50] 对上）
78CB49 inc [this+C8]          ; 链表 size++
78CB50..58 链接节点
78CB61 call 7892D0; 78CB70 call DE80A0  ; 后续通知
78CB7F SprjSessionManager 检查→DF83D0→780A20  ; Sprj 侧登记（写入者可能在此链，未展开）
```

### findFreeSlot exe+596E50
```
mov rcx,[GameDataMan]; mov r8,[rcx+28]   ; 占用位 byte 数组
loop i=0..: cmp byte [r8+i],0; je 返回 i
596E6C cmp rax,5; jl loop                  ; ★上限 5
满返回 -1
```
注意：78CA30 没检查 596E50 返回 -1 就传给 5989C0 和写入节点。满员时靠 78E190 提前拦截的可能性大，★未证实，必须追 78E190。

### markUsed exe+5989C0
```
5989C0 cmp ecx,4; ja ret        ; ★上限 4
or byte [[GameDataMan+28]+idx],1
mov byte [GameDataMan+D5+idx],0
```

### 插节点 / 写 node+50
- 写下标：78CAE6 写栈上 value+40，788160 拷贝进节点 node+50。没有直接 `mov [node+50]`。
- 插链表：78CB17 call 788160，78CB46-58 链接，size [this+C8]++。链表本身动态，无上限。

## 3) WorldChrMan slot / GameMan 6 槽数组

- WorldChrMan 上下文（1560 refs）内：imul 0x38、mov edx,0x150/0x118、[reg+40] 读写均为 0 处。CT 的 +40→slot 步长 0x38 分配点不在切片内，★未找到。
- 找到另一组 6 槽：对象 = [GameMan+C60]（627F20 返回），数组在 obj+20，元素 0x1C，6 个，内嵌在对象里（非单独分配）：
  - 6841D9/6844BC/6847CF/685EFB `mov r14d,6` 遍历计数
  - 684DFA/684E13 `cmp rcx,6` 查找/找空槽，684E25 插入：[slot+20]=id、[slot+24]=type、[slot+28]=3、[slot+2C/+30]=-1
  - 686191 `mov r8d,5` 另一组 5 槽（obj+? byte/dword 数组，6861A6 inc [rcx+DC] 计数）
  - 这组是幻影/玩家槽的可能性大。数组内嵌，改 6→7 会溢出到后续字段，对象分配大小未知，★扩容阻碍，需找 [GameMan+C60] 对象构造/分配。

## 4) 扩到第 7 人（远程 5→6）改动清单

### 已证实可改（地址 / 原值 / 新值 / 证据）
| 地址 | 原 | 新 | 证据 |
|---|---|---|---|
| 5950F4 `mov edx,0x2EA0` | 0x2EA0 | 0x37F0 | 6×0x950+0x10 头 |
| 595105 `mov r14d,5` | 5 | 6 | 构造次数 + 头 count + [GameDataMan+28] 占用数组分配大小（595178 mov rdx,r14）一处全改 |
| 595156 `cmp rbx,5` | 5 | 6 | 构造循环 |
| 595182-5951A1 | 初始化占用数组 5 字节 | 需补第 6 字节清零 | 分配器不清零的可能性；★未证实是否已清零 |
| 597100 `mov eax,5` | 5 | 6 | getMaxRemotePlayers |
| 596A64 `cmp ecx,4` | 4 | 5 | resetNetPlayer |
| 596E6C `cmp rax,5` | 5 | 6 | findFreeSlot |
| 5989C0 `cmp ecx,4` | 4 | 5 | markUsed |
| 597140 `cmp ecx,4` | 4 | 5 | getPlayerGameData(index) |
| 597312 `cmp eax,4` | 4 | 5 | getPlayerGameDataByPeer |
| 597368/597A38/598988 循环 cmp 5 | 5 | 6 | 按 id 查找三处（v2-analysis） |
| 78C90C/78CF39/8FDB97 清理循环 cmp 5 | 5 | 6 | 全清槽位 |
| GameDataMan+D5 状态位数组 | 5 字节 | 6 字节 | 与后续字段间距未知，★需核 D5+6 处字段 |

### 未证实 / 阻碍
1. **78E190**（78CA30 分配前调用）：不在切片。疑似人数准入检查，满员拦截靠它。必须追。
2. **Sprj vector +140 写入者**：414 refs 仍无写。78CB7F 后 DF83D0/780A20 链疑似登记，未展开。
3. **[GameMan+C60] 对象 6 槽数组**（obj+20，步长 0x1C）：内嵌数组，对象大小/分配未知，改计数溢出。
4. **WorldChrMan slot 分配**：CT +40 步长 0x38，分配点不在切片。
5. **player number / 幻影类型分配、匹配层上限、包路由**：未追。
6. 占用数组第 6 字节初始化、GameDataMan+D5 后字段间距。

## 下一步
1. 追 78E190（扩切片以它为中心，或 x64dbg 跳看）。
2. 追 [GameMan+C60] 对象构造，确认 6 槽数组后字段与对象大小。
3. 追 780A20 Sprj 登记链。

## 5) 追加：6槽对象 / 登记链 / WorldChrMan（2027-01-01 20:37）

### [GameMan+C60] 6槽对象
- getter 627F20: rax=[GameMan]; rax=[rax+C60]; ret。切片内无写 [reg+C60]，构造/分配不在切片，对象大小未知。
- 布局推断：obj+18 当前人数（684DC5 与 [FrpgSessionManager+C] 比较，>= 跳出）；obj+20 起 6 槽×0x1C = 0xA8，正好到 obj+C8；obj+C8 起 5 个 dword 数组（684263 lea rax,[rdi+C8], edx=5 循环）；obj+DC 计数；obj+E0/E4 亦有字段（683D67）。即 6 槽后紧贴其他字段，改 6→7 直接溢出覆盖 C8 数组，不能只改计数。
- mov/cmp 6 全表（683000-688000）：683D16 cmp ebp,6；6841D9/6844BC/6845BC/6847CF/685EFB mov r14d,6；68437E/684396/684AE7/685447/6857B2/685A21/685C85/6865AF/686908 cmp eax/ebx/esi,6；684DFA/684E13 cmp rcx,6（查找+找空槽）；685C6D cmp ecx,6；687113 cmp edi,6。
- 插入 684D80: 先查 obj+18 < [Frpg+C]，遍历 6 槽查重 id（[slot]=-1 空），找空槽写 [slot+20]=id,[+24]=type；type1 写 [+28]=3,[+2C/+30]=-1 并 WorldChrMan 8D9BB0 查 ChrIns；type2 分支 684EE9。
- 扩容路线：DLL 换大对象/搬移 C8 后字段，或 hook 684D80 等函数改走自有数组；单纯 patch 6→7 不可行。★对象分配大小仍需扩切片找 GameMan 构造。

### 780A20 / DF83D0 登记链纠正
- DF83D0: rcx=SprjSessionManager，返回 bool，78CBB1 调用后 je 跳过。切片内 34 个调用点，多为 Sprj 状态门检查，非登记。
- 780A20 不是登记：send 包装，r8d 入参存栈，rcx=FrpgSessionManager, r8d=7 包类型, size=4, payload=&index, call 78EB90。即通知对方新 peer 下标（type7）。
- 故 Sprj vector +140 写入者仍未找到；78CA30 后链是发 type7 包，不是 Sprj 登记。

### WorldChrMan slot
- 切片内 imul 0x38 仅 12 处（55E813/68FEC6/8A0541/8A0690/8A07B1/62C35E/89FE3E/89FF54/89FF68/7EA20D/DED3BC/1C62561），无一在 WorldChrMan 上下文证实为 slot 数组；CT +40 步长0x38 分配仍不在切片。
- 相关入口：8D9BB0 按 id 查 ChrIns，8DBFD0 id→下标，8D9CC0 下标→ChrIns（683DC2/DD9）。追 WorldChrMan 构造需扩切片以 8D9BB0/8DBFD0 为中心。

## 6) v3 报告分析（2027-01-01 20:48）

- allocPeerIndex 78CA30 只有 1 个调用者 78DE5A，在事件分发函数 78DD11 的 switch 里（195FFA0 取事件类型，-2 后 cmp 0x20 跳表）。该分支直接 195FFC0 取 peer key 后调 78CA30，前面没有任何人数/满员检查。结合 78E190 已证实是链表插入（rcx+A8），满员拦截不在 Frpg 这一层：要么在 Sprj/匹配层，要么根本没有——findFreeSlot 返回 -1 后 markUsed 因 cmp ecx,4 直接返回，下标 -1 会写进节点。扩容后必须自己加 -1 检查。
- chrById 8D9BB0 有 184 个调用者，是通用按 id 查 ChrIns：内部走 [this+8] 子对象、61EBC0 映射、[this+20] 计数、[this+28] 数组步长 0x138、元素 +80 子数组经 89FF60 取。不是 6 槽玩家数组，计数是运行时字段 [this+20]，无写死 6。
- chrIdToIndex 8DBFD0 9 个调用者，chrByIndex 8D9CC0 31 个。8DBFD0 遍历 [this+C0] 计数、[this+C8] 指针数组，再遍历 [this+38] 计数数组比对 vtable+470 的 id。8D9CC0 同样 [this+20]/[this+28] 步长 0x138。WorldChrMan 角色容器是动态计数，无 5/6 写死上限；CT 的 +40 步长 0x38 是另一层（玩家 slot 视图），分配仍未找到，但角色本体容器不拦第 7 人。
- Sprj vector +140/+148 写操作 v3 切片仍 0 处；[reg+C60] 写 0 处。6 槽对象构造、Sprj 写入者仍不在切片。
- 下一步：x64dbg 跳 78DD11 确认事件类型值；扩切片中心换 Sprj 构造/DF8520、GameMan 构造；DLL 方案可先按 12 处 patch + 6 槽对象 hook 设计。

## 7) patch 字节核实 + 19 处 mov/cmp 6 定性（2027-01-01）
- 15 个 patch 点原字节全部从 v2/v3 contextHex 提取证实，immOffset 已填入 dll/src/patches.h。P10 cmp 实际在报告 RVA+0x11（597379/597A49/598999），P11c 在 +7（8FDB9E），表内已修正。
- 19 处定性：18 处是 6 槽遍历边界（mov r14d,6 循环计数初值 5 处；cmp 计数器,6 循环出口 13 处，步长 0x1C）；唯一例外 686908 是 switch：[slot+28]-1 cmp 6 ja 跳表，是类型枚举范围，不是槽数，扩容不要改。
- 插入路径 684DFA 查重遍历、684E13 找空槽遍历，均属遍历边界。shadow 数组方案需 hook 这些遍历/插入函数合并第 7 槽，不能只改 cmp（溢出 C8 字段）。
