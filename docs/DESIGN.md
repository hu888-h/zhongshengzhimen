# 《众生之门》详细设计文档

> 版本：0.8（对应里程碑 M0 – M7）
> 同人非商业作品，设定取自 TV 动画《罗小黑战记 · 众生之门篇》（第 29–40 集）

## 1. 概述

| 项 | 内容 |
|---|---|
| 游戏名 | 《众生之门》 / GATE OF ALL BEINGS |
| 类型 | 2D 俯视角动作冒险（单机） |
| 平台 | Windows 10/11 x64 |
| 画面 | 窗口 1280×720，60 FPS |
| 单局时长 | 主线 30–60 分钟 |
| 技术栈 | C++20 · raylib 5.5 · CMake · Ninja · MinGW-w64 (WinLibs g++ 16.1) |
| 构建产物 | `build/bin/zhongshengzhimen.exe`（同级 `assets/`） |

**设计支柱**

1. **众生皆玩家**：世界里所有有意识的生物都是「玩家」——有名字、等级、种族与自己的行为逻辑。
2. **30% 经验 · 死亡归零**：击杀玩家获得其经验池的 30%；自己死亡则等级、经验、装备清零。
3. **小黑的两种空间系能力**：「传送」与「领域」，围绕它们组织战斗操作。
4. **原作名场面再现**：狼群共享血条、红名规则、高等级玩家围剿。

## 2. 世界观与主线

### 2.1 原作设定（依据）

- 《众生之门》是妖精开发的一款虚拟现实游戏，所有有意识的生物均由玩家扮演；创建角色时种族随机（限量版可选种族）。
- 游戏无明确规则限制，唯一的升级方式是击杀其他玩家：获得对方 **30% 的经验**。
- 死亡即归零：等级、装备清零，回到原点。
- **红名**：人类玩家杀死同领域/同族玩家会被标记为红名；其他种族无此限制。
- 妖精在游戏中不受能力限制，具有先天优势。
- **狼群**：狼族不能自相残杀，10 米范围内狼群共享一条血条，不一次性清空就杀不死任何一只狼。
- 小黑为了完成执行者考核的第三项任务「**妖王佛岚的赞赏**」，与小白、阿根、山新组队进入众生之门；任务推进中被高等级玩家围剿、队友团灭；最终任务失败，小黑在无限的引导下想清楚了自己真正想要的生活。

### 2.2 本作改编

把原作「妖王佛岚的赞赏」的四项超高难度条款压缩为 30–60 分钟可通关的改编目标：

| 主线目标 | 内容 |
|---|---|
| 目标一 | 在不触发红名的前提下达到 8 级（主角为妖族，天然不红名） |
| 目标二 | 讨伐红名玩家「赤练」（Lv7）与「鬼针」（Lv9） |
| 目标三 | 通关高级副本「古遗迹 · 门槛试炼」 |
| 目标四 | 集齐 3 件专属道具：等级之眼、门槛钥匙、妖王令 |

在裂隙台地的「妖王祭坛」提交三件道具即视为任务达成，随即触发高等级玩家围剿与 Boss 战。

### 2.3 主线流程

| 幕 | 地图 | 建议等级 | 内容 | 完成条件 |
|---|---|---|---|---|
| 序章 | 出生镇（云栖镇） | 1 | 四人登录游戏；操作教学；与山新对话接主线；获得「等级之眼」 | 与山新对话结束 |
| 第一幕 | 灵森林 | 1–4 | 击杀野兔/林鹿/小妖学徒；遭遇「抢怪的玩家」小队（首次 PVP 教学） | 达到 3 级 |
| 第二幕 | 狼原 | 4–8 | 狼群战（共享血条）；NPC 提示狼群机制；找到古遗迹入口 | 击退狼群 + 达到 8 级 |
| 第三幕 | 古遗迹 | 8–10 | 门槛试炼（3 波敌人 + 遗迹守卫）；讨伐赤练、鬼针；开箱拿门槛钥匙与妖王令 | 目标二、三、四全部完成 |
| 第四幕 | 裂隙台地 | 10–15 | 祭坛提交 → 围剿小队（赤霄、墨白、青岚、钧天）包围 → 队友倒下 → 小黑爆发「领域全开」 → Boss 钧天 | 击败钧天 |
| 尾声 | — | — | 无限登场，宣告任务失败；结局对话与字幕 | 结局播放完 |

### 2.4 关键台词（初稿）

| 角色 | 台词 |
|---|---|
| 系统公告 | 「众生之门」所有有意识的生物，均由玩家扮演。 |
| 山新（开场） | 这就是《众生之门》？全是真人扮演的……那咱们可别随便死啊！ |
| 小白 | 小黑，我们一起走！ |
| 山新（狼原） | 等等！十米之内狼群共享一条血条，不一口气清空的话，一只狼都杀不死！ |
| 阿根 | 那就别让它们把我们围住。 |
| 赤练（红名） | 又是来送经验的？ |
| 钧天（Boss） | 四个新手，也想拿妖王令？ |
| 无限（尾声） | 任务失败了。不过……你想过没有，你真正想要的是什么？ |
| 小黑（尾声） | ……我想和小白一起读书。 |

### 2.5 支线

| 支线 | 接取地点 | 目标 | 奖励 |
|---|---|---|---|
| 走失的灵鹿 | 出生镇 · 告示牌 | 在灵森林找到灵鹿并护送回南出口 | 回春丹 ×3 |
| 悬赏：赤练 | 出生镇 · 告示牌 | 击败红名玩家「赤练」 | 灵石 ×300 |
| 山新的徽章 | 山新（灵森林 → 狼原过渡处） | 在狼原拾取徽章并交还 | 轻羽靴 |

## 3. 操作

| 操作 | 按键 | 说明 | 实现状态 |
|---|---|---|---|
| 移动 | W A S D / 方向键 | 八方向移动（斜向归一化，速度 220px/s） | ✅ M1 已实现 |
| 普攻 | J / 鼠标左键 | 三段爪击连段，朝面向方向 | ✅ M2 已实现（连段窗口 1.0s，连按缓存） |
| 传送 | K | 朝面向方向瞬移 160px | ✅ M4 已实现（可穿障；落点受阻沿反方向回退找空位；落地无敌 0.2s；灵力 18 / 妖族 15.3；冷却 4s） |
| 领域 | L | 展开灵质领域 | ✅ M4 已实现（半径 180 跟随自身 5s；敌人减速 40% + 0.3×ATK/0.5s；自身减伤 30%；灵力 40 / 妖族 34；冷却 18s） |
| 闪避 | Left Shift / 空格 | 短距离冲刺，带无敌帧 | ✅ M2 已实现（0.25s 无敌 / 0.9s 冷却 / 可取消攻击） |
| 交互 | E | 对话 / 拾取 / 开箱 / 传送点 | 已绑定，M5 实现 |
| 队友指令 | Q | 跟随 → 进攻 → 待命 循环 | ✅ M4 已实现（toast「队友指令：X」+ 日志 `team-command`） |
| 任务面板 | Tab | 任务列表与小地图 | 已绑定，M6 实现 |
| 确认 | Enter / 空格 / 鼠标左键 | 菜单确认、标题进入游戏 | ✅ 已实现（菜单专用 `Confirm`，与闪避的「空格」互不干扰） |
| 暂停 | Esc | 暂停菜单（覆盖层） | ✅ M1 已实现 |
| 全屏 | F11 | 窗口 / 全屏切换 | 已绑定，行为 M6 接入 |
| 调试总开关 | F1 | 调试面板 + 碰撞高亮 + 对象盒 + 传送点标记 + 敌人范围圈 | ✅ M1 已实现（M2 扩展敌人调试层） |
| 调试传送 | F2 | 循环切换地图出生点（6 个：start → road_east → lake_bridge → ruin_gate → ruin_hall → wolf_meadow） | ✅ M1 已实现（M3 增至 6 个；M4 起队友随行） |
| 调试震屏 | F3 | 触发一次震屏（0.45s） | ✅ M1 已实现 |
| 调试死亡 / 结局 | F4 / F5 | 直接进入 DeathScene（M3 起带归零结算数据）/ EndingScene（占位界面） | ✅ M1 已实现（M3 更新死亡结算） |
| 调试受伤 | F6 | 对玩家造成 30 伤害（击退 20px，红闪 / 震屏 / 飘字 / 日志） | ✅ M2 已实现（`DebugHurt`） |
| 调试经验 | F7 | 经验 +100（进经验池，可触发升级） | ✅ M3 已实现（`DebugXp`） |
| 调试种族 | F8 | 切换种族：妖族 → 人族 → 兽族（`SetRace` 重置 Lv1 满状态） | ✅ M3 已实现（`DebugRace`） |
| 调试红名 | F9 | 仅人族可切换红名（300s）；非人族提示「仅人族可成红名」 | ✅ M3 已实现（`DebugRed`） |
| 调试队友倒地 | F10 | 三名队友立即倒地（之后 5s 自动起身；玩家靠近 56px 内 4 倍速扶起） | ✅ M4 已实现（`DebugAlly`） |

键位由 `InputMap` 统一管理：每个动作主 / 副两个绑定槽，`Bind/Unbind` 支持重绑定（设置界面在 M6）；鼠标键编码为 `-1000 - button` 避免与 `KEY_*` 冲突。

## 4. 数值设计

### 4.1 属性与公式

| 属性 | 说明 |
|---|---|
| 等级 Lv | 1–20，上限 20 |
| 经验池 XP | 累计经验总量，决定等级；死亡清零 |
| 生命 HP | 归零则死亡 |
| 灵力 MP | 释放技能消耗 |
| 攻击 ATK | 伤害基准（内部浮点，显示向下取整） |
| 防御 DEF | 减伤：`减伤率 = DEF / (DEF + 50)` |
| 移速 SPD | px/s |
| 暴击 CRT | 初始 5%，暴击伤害 150% |

- 伤害公式：`最终伤害 = max(1, floor(基础伤害 × 倍率 × 暴击倍率 × (1 − DEF / (DEF + 50))))`
- 受击硬直 0.18s（兽族 ×0.7），受击后 0.3s 无敌（防连击秒杀）
- 顿帧：玩家命中 0.04s，击杀 0.08s；震屏：命中 2px / 击杀 5px
- 灵力：上限 `70 + 8×(Lv−1)`；平时 4/s，脱战（3s 未受击/未造成伤害）8/s；击杀回复 10；聚灵丹 +50
- **M4 实现**：灵力初值 = 上限；存活时每帧回复（脱战计时 `outOfCombat_` ≤0 用 8/s，否则 4/s）；受击（`TakeHit`）与造成伤害（爪击命中 `NotifyCombatAction`、领域命中）把脱战计时重置为 3s；技能消耗按 `MpCost`（妖族 ×0.85）；玩家击杀敌人 +10（`RestoreMp`，封顶、返回实际回复量，日志 `mp-kill-restore`）；队友击杀不回灵；F6 受伤同样进入战斗

### 4.2 玩家成长（小黑 · 妖族 · 猫妖）

初始（Lv1）：HP 110，灵力 70，攻击 14，防御 2，移速 220，暴击 5%
每级成长：HP +15，灵力 +8，攻击 +2.5，防御 +1，移速 +2（上限 260）

- 移速上限 260；M3 说明：上表为妖族（小黑）数值；三族共用同一成长曲线（`system/Progression::StatsForLevel`），仅初始值与被动不同（见 §4.6）。暴击在 Lv12 由 5% 提到 10%（`CritChanceFor`）。
- Lv5 传送冷却 −20%、Lv8 领域持续 +1s、Lv15 领域半径 +20% 已实现为查询函数（`TeleportCooldownFor / DomainDurationFor / DomainRadiusFor`），M4 已接入 K / L 技能生效。

| 等级 | HP | 灵力 | 攻击 | 防御 | 移速 |
|---|---|---|---|---|---|
| 1 | 110 | 70 | 14 | 2 | 220 |
| 5 | 170 | 102 | 24 | 6 | 228 |
| 10 | 245 | 142 | 36.5 | 11 | 238 |
| 15 | 320 | 182 | 49 | 16 | 248 |
| 20 | 395 | 222 | 61.5 | 21 | 260 |

**等级里程碑**

| 等级 | 解锁 |
|---|---|
| 1 | 爪击、闪避、传送、领域 |
| 5 | 传送冷却 −20%（4.0s → 3.2s） |
| 8 | 领域持续 +1s（5s → 6s） |
| 12 | 暴击率 +5%（→ 10%） |
| 15 | 领域半径 +20%（180px → 216px） |

### 4.3 经验与升级

- 升到下一级所需经验：`need(L) = 10·L² + 30`
- 累计到达等级 L 所需经验池：`C(L) = Σ need(k) = 10·(L−1)·L·(2L−1)/6 + 30·(L−1)`
- **击杀结算**：`获得经验 = floor(目标经验池 × 0.30)`；人族「学习力」再 ×1.1（向下取整）
- 目标经验池：怪物 / NPC 直接取 §4.9 表中「经验池」列（固定常量）；玩家角色经验池 = `C(等级) + 当前等级内已积累经验`
- **M3 实现**：`XpForKill(pool, race)` 用整数运算 `pool×3/10`（人族 `base×11/10`）；经验池达到 `C(L)` 即升到 L；升级时属性按 §4.2 重算并回复「新增上限」部分的 HP / 灵力；经验池上限 `C(20)=25270`
- 击杀后目标经验清零；玩家死亡时自身经验池清零

| Lv | need(L) | C(L) | Lv | need(L) | C(L) |
|---|---|---|---|---|---|
| 1 | 40 | 0 | 11 | 1240 | 4150 |
| 2 | 70 | 40 | 12 | 1470 | 5390 |
| 3 | 120 | 110 | 13 | 1720 | 6860 |
| 4 | 190 | 230 | 14 | 1990 | 8580 |
| 5 | 280 | 420 | 15 | 2280 | 10570 |
| 6 | 390 | 700 | 16 | 2590 | 12850 |
| 7 | 520 | 1090 | 17 | 2920 | 15440 |
| 8 | 670 | 1610 | 18 | 3270 | 18360 |
| 9 | 840 | 2280 | 19 | 3640 | 21630 |
| 10 | 1030 | 3120 | 20 | 4030 | 25270 |

示例：击杀 Lv5 的狼（经验池 420）→ +126；击杀 Lv7 红名（1090）→ +327；击杀 Lv15 的钧天（10570）→ +3171。

### 4.4 死亡归零

- HP ≤ 0 → 死亡结算界面（显示「死亡归零：等级、经验、装备清零」）
- 选择「重新登录」：等级回到 1、经验清零、装备与消耗品清空，在出生镇复活；**任务进度与关键道具保留**
- 队友倒地：普通战斗 5s 后以 30% HP 起身；主线第四幕围剿为剧情演出，不复活
- **M3 实现**：`DeathScene(DeathSummary{level, xpPool, spirit, kills})` 显示「死亡归零：Lv3 · 经验 133 · 灵石 8 → 等级 1 · 经验 0 · 灵石 0」；Enter 重新登录 → `ResetScene(WorldScene)` 重建整个世界（玩家 Lv1、经验 0、灵石 0、击杀 0、红名清除、敌我掉落复原），Esc 返回标题；`F4` 调试死亡也走同一结算界面

### 4.5 技能表（小黑）

| 技能 | 输入 | 灵力 | 冷却 | 数值 |
|---|---|---|---|---|
| 爪击 · 一段 | J | 0 | 0.30s | 倍率 1.0，范围 64px / 110° 扇形 |
| 爪击 · 二段 | J（连按） | 0 | 0.28s | 倍率 1.0 |
| 爪击 · 三段 | J（连按） | 0 | 0.45s | 倍率 1.5，击退 90px |
| 闪避 | Shift / 空格 | 0 | 0.9s | 冲刺 0.22s，520px/s，无敌 0.25s；撞障碍即停 |
| 传送 | K | 18（妖族 15） | 4s | 朝面向瞬移 160px，可穿障碍；落点无效时沿反方向回退找最近可站立点（找不到则失败、不扣灵力不进冷却）；落地无敌 0.2s |
| 领域 | L | 40（妖族 34） | 18s | 半径 180px（以小黑为圆心并跟随），持续 5s；领域内敌人移速 −40%，每 0.5s 受到 0.3×ATK 伤害（0.6×ATK/s）；小黑减伤 30% |

- 连段窗口：两段之间 1.0s 内按 J 续接，否则重置回一段
- 攻击动作期间移速 ×0.3
- M2 实现补充：命中帧（起手 → 判定）一段 0.06s / 二段 0.06s / 三段 0.08s，整段时长 0.30 / 0.28 / 0.45s，击退 18 / 24 / 90px；命中判定为扇形（半径 64px + 目标半径，夹角 110°）；受击硬直 0.18s，玩家受击后无敌 0.30s（敌人无受击无敌，保证三段连段 0.46s 内可逐段命中）；攻击中连按缓存 `attackBuffered_`（剩余时长 ≥ 30% 才缓存）；闪避 0.22s / 520px/s、无敌 0.25s、冷却 0.9s、撞障碍即停、可取消攻击；三段连段逐段命中 imp 伤害 13 / 13 / 20（暴击 ×1.5 金色数字）
- **M4 实现**：常量见 `Combat.h` —— 传送 `kTeleportMpCost=18 / kTeleportCooldown=4 / kTeleportRange=160 / kTeleportInvuln=0.20 / kTeleportBackStep=8 / kTeleportMinBackstep=24`；领域 `kDomainMpCost=40 / kDomainCooldown=18 / kDomainRadius=180 / kDomainDuration=5 / kDomainTickInterval=0.5 / kDomainTickMult=0.3 / kDomainSlow=0.6 / kDomainSelfReduce=0.30`。
  - **传送 K**：仅 `Idle / Run` 且冷却完成时可放；从面前 160px 起以 8px 步长向后回退（152 → 24px，`FindTeleportLanding`）找首个可站立点并落位（记录回退量 `backtrack`）；全受阻 → `TeleportBlocked`（不扣灵力不进冷却，toast「传送失败：落点被阻挡」）；灵力不足 → `TeleportNoMp`（toast「灵力不足」）；成功则改位置、清击退 / 连段并回 Idle、扣灵力（`MpCost`）、冷却 4s（Lv5 起 3.2s）、落地无敌 0.2s、事件 `Teleport`（特效光束 + 光环、音效、toast「传送 → 落点」）。
  - **领域 L**：任意存活状态、未激活且冷却完成时可放（灵力不足 → `DomainNoMp`），消耗灵力、冷却 18s、`domainActive_/domainTime_/domainRadius_` 记录状态；领域圆心跟随玩家（半径 180，Lv15 起 216），持续 5s（Lv8 起 6s）；开启首帧立即结算一跳，之后每 0.5s 一跳 `DomainTick`：范围内「敌对 Always 或已起仇恨」的存活敌人受 `0.3×ATK` 伤害（`Enemy::TakeDot` 不硬直不打断，死亡照常结算）、狼群直接扣共享池（池清零 `domain-kill` → `KillWolfPack`，不计玩家击杀 / 红名，仅 `NotifyCombatAction` 保持脱战计时）、同时 `ApplySlow(0.6, 0.25)` 持续刷新（敌人移速 ×0.6，青脚底椭圆）；玩家在领域内受敌人伤害 ×0.7（向下取整 ≥1，日志 `domain=1`）；领域期间 `NotifyCombatAction()` 维持脱战计时。结束 → `DomainEnd`（toast「领域结束」）。绘制：`DrawDomainFx` 地面层青色半透明圆 + 外环 + 16 个旋转刻度；调试模式画 160px 传送落点圈与领域半径圈

### 4.6 种族

| 种族 | HP | 灵力 | 攻击 | 防御 | 移速 | 被动 |
|---|---|---|---|---|---|---|
| 人族 | 100 | 60 | 12 | 3 | 210 | 学习力：经验获取 +10%；杀同族 → 红名 |
| 妖族 | 110 | 70 | 14 | 2 | 220 | 灵力亲和：灵力消耗 −15%；无红名 |
| 兽族 | 130 | 45 | 13 | 4 | 235 | 兽躯：受击硬直 −30%；无红名 |

- 主线固定为 **妖族 · 猫妖（小黑）**
- 自由模式（通关后解锁）可从三种族中选开局
- **M3 实现**：`Race { Human, Demon, Beast }` + `RaceDef` 表（`system/Progression`）；被动落地：人族经验 ×1.10（`XpForKill`）、妖族灵力消耗 ×0.85（`Player::MpCost`，M4 技能接入）、兽族受击硬直 ×0.70（`Player::TakeHit`，0.18s→0.126s）；`--race demon|human|beast`（默认 demon）与 F8 调试切换，`SetRace` 重置 Lv1 并回满 HP / 灵力

### 4.7 红名规则

- 触发：人族角色击杀同为人族的玩家（含 NPC 玩家）→ 红名 300 秒
- 效果：头顶名字变红；出生镇守卫与所有非红名玩家主动敌对；无法使用商店/传送点
- 妖族、兽族击杀同族不触发
- NPC 世界中存在「红名玩家」（赤练、鬼针），击杀可完成悬赏
- **M3 实现**：`kRedNameDuration = 300s`；触发条件 `player.race==Human && victim.playerLike && victim.race==Human`（bandit / guard / wanderer / 赤练 / 鬼针）；HUD 标题与角色名变红并显示「红名 Ns」；到期事件 `RedNameEnd` 清红名；红名时 `guard`（OnlyRed）与 `wanderer`（Neutral）主动敌对，`provoked_`（被打过）的中立 / 守卫单位也会反击；`F9` 调试切换（仅人族）。**已知限制**：商店 / 传送点禁用在 M5 实现

### 4.8 队友（主线队伍）

| 队友 | 定位 | HP | 攻击 | 普攻 | 技能（冷却） |
|---|---|---|---|---|---|
| 小白 | 治疗 | 70 + 10×Lv | 9 + 1.5×Lv | 小火球，260px 远程，0.8s | 治愈：为 240px 内血量最低队友回复 15% 最大 HP（12s） |
| 阿根 | 控场 | 100 + 14×Lv | 11 + 2×Lv | 藤鞭，70px 近战，1.4s，减速 20% / 1s | 缚藤：320px 内最近敌人定身 1.5s 并受 1.5×ATK 伤害（10s） |
| 山新 | 远程 | 75 + 10×Lv | 10 + 1.8×Lv | 飞镖，300px 远程，0.7s | 道具投掷：120px 范围爆炸，1.8×ATK（8s） |

- 队友等级跟随玩家等级；AI 状态：跟随（玩家身后 48px）/ 进攻（索敌 320px）/ 待命，按 Q 循环切换
- 队友经验获取独立结算，玩家击杀队友不获得经验（队伍保护）
- **M4 实现**：新增 `entity/Companion`（`CompanionKind { Xiaobai, Agen, Shanxin }`、`TeamCommand { Follow, Attack, Hold }`、`CompanionState { Alive, Downed }`；`TeamCommandName / Id / NextTeamCommand` Follow→Attack→Hold→Follow）。数值表 `CompanionDef kDefs`：小白 治疗（HP 70+10×Lv、ATK 9+1.5×Lv、DEF 3+1×(Lv−1)、移速 212、远程 260px / 0.8s、治愈冷却 12s / 范围 240px / +15% 最大 HP，含自身与其它队友，选血量比例最低且 <99.9% 者）；阿根 控场（100+14×Lv / 11+2×Lv / DEF 4 / 202 / 近战 70px / 1.4s，普攻附减速 20% 1s；缚藤冷却 10s / 320px / 1.5×ATK / 定身 1.5s）；山新 远程（75+10×Lv / 10+1.8×Lv / DEF 3 / 218 / 300px / 0.7s；道具投掷冷却 8s / 260px 内选目标为中心 120px 范围 1.8×ATK，仅波及敌对 / 已仇恨目标）。暴击 5%×1.5。常量 `kAllyFollowBack=48 / kAllySeekRange=320 / kAllyLeashFromPlayer=560 / kAllyDownReviveTime=5 / kAllyReviveHpRatio=0.30 / kAllyReviveAssistRange=56 / kAllyReviveAssistSpeed=4`。
  - **生成与跟随**：`OnEnter` 清空后在玩家身后两侧 3 个槽位（`AllySlot`：后 48~64px、侧 ±26px，`FindFreeSpotNear`）生成并 `SyncLevel`；默认指令「跟随」：目标位 = `AllySlot(i)`（`Dist > 6` 才移动），距目标 >150px 时移速 ×1.35；`Q` 循环指令 → toast「队友指令：X」+ 日志 `team-command follow|attack|hold`；「待命」原地不动；「进攻」：在 320px 内找最近「敌对 Always 或已起仇恨」且有视线（`HasLineOfSight`）的存活敌人，追至 0.82×射程 − 目标半径处停下开打（距离玩家 >560px 放弃），小白 / 山新用 `Effects::AddBolt` 光束表现远程攻击；队友击杀走 `HandleEnemyDeath(..., creditPlayer=false)`（不触发玩家 30% 经验、掉落、红名；狼群共享池清零 `wolf-pack-down … by=ally`）。
  - **受击与倒地**：敌人挥击扇形同样波及队友（`ResolveEnemyAttackOnPlayer` 后遍历 `allies_` 扇形，伤害不折减、击退 ×0.5，日志 `ally-hurt … hp=..[/ DOWN]`）；HP ≤0 → `EnterDowned()`（`CompanionState::Downed`：压扁 + X 眼 + 眩晕点，头顶「名字 倒地 Ns」，toast「队友倒地：X」，`ally-down`）；倒地 5s 后自动起身（HP = floor(30% 最大 HP)、1s 无敌、日志 `ally-revive … by=auto`），玩家与其距离 ≤56px 时计时 ×4（1.25s，`by=player`），起身 toast「队友起身：X」；队友击杀 / 倒地不触发玩家红名与死亡。
  - **寻路与队伍随行（M4 修复）**：`Collision::ClearPathCircle`（带半径 8px 采样直线检测）+ `NextPathWaypoint`（瓦片网格 4 邻域 BFS，返回从起点格出发的下一格格心）——队友跟随 / 追击直线被岩石、树木挡住时自动绕行；`TeleportToSpawn`（F2 调试传送）时 `Companion::WarpTo(AllySlot(i))` 让整队随行，避免队友被隔在地图另一头

### 4.9 敌人 / 玩家 NPC 一览

| 名称 | 种族 | Lv | HP | 攻击 | 防御 | 移速 | 经验池 | 击杀经验(30%) | 行为 |
|---|---|---|---|---|---|---|---|---|---|
| 野兔 | 兽 | 1 | 26 | 5 | 0 | 170 | 40 | 12 | 逃跑 |
| 林鹿 | 兽 | 1 | 38 | 6 | 0 | 180 | 40 | 12 | 逃跑 |
| 小妖学徒 | 妖 | 2 | 55 | 8 | 1 | 150 | 110 | 33 | 巡逻，挑衅后攻击 |
| 抢怪的玩家 | 人 | 3 | 70 | 10 | 2 | 160 | 230 | 69 | 抢怪，主动攻击 |
| 野猪 | 兽 | 3 | 95 | 12 | 3 | 165 | 230 | 69 | 冲撞 |
| 踏青玩家 | 人 | 4 | 95 | 13 | 3 | 165 | 420 | 126 | 中立游荡，受击反击 |
| 狼（狼群成员） | 兽 | 5 | 共享池 60/只 | 14 | 3 | 190 | 420 | 126 | 群体追击，10 米共享血条 |
| 遗迹守卫 | 妖 | 8 | 260 | 24 | 8 | 170 | 1610 | 483 | 守门精英，重击 |
| 红名「赤练」 | 人 | 7 | 220 | 20 | 6 | 180 | 1090 | 327 | 主动攻击，红名 |
| 红名「鬼针」 | 人 | 9 | 290 | 26 | 8 | 190 | 2280 | 684 | 主动攻击，红名，远程飞针 |
| 围剿 · 赤霄 | 人 | 12 | 420 | 30 | 12 | 180 | 5390 | 1617 | 斧，近战冲锋 |
| 围剿 · 墨白 | 人 | 12 | 340 | 34 | 10 | 175 | 5390 | 1617 | 法，范围技 |
| 围剿 · 青岚 | 人 | 13 | 400 | 36 | 11 | 190 | 6860 | 2058 | 弓，远程风筝 |
| 围剿 · 钧天（Boss） | 人 | 15 | 900 | 42 | 16 | 185 | 10570 | 3171 | 大剑，三阶段 |
| 出生镇守卫 | 人 | 5 | 180 | 16 | 6 | 170 | — | — | 仅对红名敌对 |

**M3 已实现敌人 / 玩家 NPC（`enum EnemyKind` + `EnemyDef` 表 `kDefs`，共 7 种）**

| kind | 名称（`EnemyKind`） | 种族 | 敌对策略 | Lv | HP | 攻 / 防 | 速 | 经验池 → 30% | 灵石掉落 | 说明 |
|---|---|---|---|---|---|---|---|---|---|---|
| `imp` | 小妖学徒（`Imp`） | 妖 | Always | 2 | 55 | 8 / 1 | 150 | 110 → 33 | 5–8 | 巡逻，视野内索敌 |
| `bandit` | 抢怪的玩家（`Bandit`） | 人 | Always | 3 | 70 | 10 / 2 | 160 | 230 → 69 | 8–12 | 主动攻击，`playerLike` |
| `wolf` | 狼（`Wolf`） | 兽 | Always | 5 | 共享池 60/只 | 14 / 3 | 190 | 420 → 126 | 10–15 | 狼群共享血池（§4.9 狼群机制） |
| `guard` | 出生镇守卫（`Guard`） | 人 | OnlyRed | 5 | 180 | 16 / 6 | 170 | 0（无经验） | 不掉落 | `playerLike`；仅红名或受击后敌对 |
| `wanderer` | 踏青玩家（`Wanderer`） | 人 | Neutral | 4 | 95 | 13 / 3 | 165 | 420 → 126 | 8–14 | `playerLike`；中立游荡，受击反击；主动打视野内怪 / 红名 NPC |
| `chilian` | 红名「赤练」（`RedChilian`） | 人 | Always | 7 | 220 | 20 / 6 | 180 | 1090 → 327 | 15–22 | `playerLike` + `redName`；主动攻击；220px 内追打踏青玩家 |
| `guizhen` | 红名「鬼针」（`RedGuizhen`） | 人 | Always | 9 | 290 | 26 / 8 | 190 | 2280 → 684 | 18–26 | `playerLike` + `redName`；主动攻击（远程飞针 M5 接入，现为近战占位） |

| kind | 索敌 / 脱战 | 攻击触发 / 范围 / 扇形 | 命中帧 / 整段 / 冷却 | 击退 | 巡逻移速 | 半径 |
|---|---|---|---|---|---|---|
| `imp` | 150 / 260px | 46 / 52px / 100° | 0.36 / 0.62 / 1.15s | 26px | ×0.55 | 12 |
| `bandit` | 220 / 360px | 50 / 56px / 100° | 0.30 / 0.58 / 1.0s | 34px | ×0.50 | 12 |
| `wolf` | 200 / 420px | 48 / 54px / 100° | 0.34 / 0.60 / 1.05s | 22px | ×0.55 | 11 |
| `guard` | 170 / 220px | 52 / 58px / 100° | 0.32 / 0.60 / 1.10s | 30px | ×0.40 | 13 |
| `wanderer` | 200 / 240px | 50 / 56px / 100° | 0.32 / 0.58 / 1.0s | 28px | ×0.50 | 12 |
| `chilian` | 260 / 420px | 54 / 62px / 110° | 0.34 / 0.62 / 1.05s | 34px | ×0.45 | 13 |
| `guizhen` | 280 / 460px | 56 / 68px / 100° | 0.30 / 0.58 / 0.95s | 36px | ×0.45 | 13 |

状态机 `Patrol → Chase → Attack → Hurt → Return → Dead`：巡逻目标由确定性 rng（`seed = 4100 + idx × 7919`，按地图 `enemies` 顺序）在出生点巡逻半径内选取；索敌需 16px 采样的 `HasLineOfSight`；`Chase` 中若 `distToSpawn > leash` 或 `distToPlayer > leash × 1.4` 或玩家死亡 → `Return`；`Return` 途中再次看见玩家会重新 `Chase`，回到出生点 8px 内回满血并转回 `Patrol`（联群狼不回满，由共享池管理）；被击必激起仇恨（`aggro_ = true`、`provoked_ = true`）；`Dead` 后 0.9s 移除。

**M3 敌意策略（`Hostility`）**：`Always` 视野内索敌；`Neutral` / `OnlyRed` 仅当玩家红名或自身 `provoked_`（被玩家打过）时才可索敌 / 持续追击，否则 `Chase` 中一旦玩家不再可敌对立即 `Leash → Return`。

**M3 交叉战斗（外部目标 `aiTargetId_`）**：玩家 NPC（踏青玩家 / 赤练 / 鬼针）与受击反击的怪可把「另一个敌人」当作目标。`WorldScene` 每 0.4s 扫描：踏青玩家找 150px 内的小妖 / 抢怪玩家或 170px 内的红名 NPC（需视线）；红名 NPC 找 220px 内的踏青玩家；红名玩家进入守卫 / 踏青玩家视野时清掉 NPC 目标优先打玩家。`SyncExternalTargets` 每帧把目标位置写入 `Enemy::SetExternalTarget`，`Enemy::Update` 在 `Patrol / Chase / Hurt / Return` 中优先走外部目标分支（追击 → 攻击触发 → 脱战返回）；NPC 命中帧 `ResolveEnemyAttack` 走 `npc-attack` 结算到对应敌人，未死则被攻击者 `SetAiTarget(攻击者 id)` 反击；被玩家打的 NPC `TakeHit` 会清空外部目标转而打玩家。NPC 击杀按 30% 经验 `AddNpcXp` 升级（`npc-kill` / `npc-levelup`，HP+15 / 攻+2.5 / 防+1 / 速+2，升级回复新增 HP）。

**狼群机制**：一个狼群 4–6 只狼引用同一「共享血池」（每只 60 HP，6 只 = 360）。共享池 > 0 时任何狼都不会死；共享池 ≤ 0 的瞬间全群同时死亡并按只数结算 30% 经验。狼群成员之间 10 米（=160px）内共享血条，被拉出 10 米的个体脱离共享。
**M3 实现**：`WolfPackPool{id, hp, maxHp, memberCount}` 由 `WorldScene::packs_` 持有、狼以 `shared_ptr` 引用；玩家命中联群狼只扣池（`wolf-pack-hit`，同一次爪击扇形内的每只狼各扣一次），被命中的那只 `PackBindHit`（硬直 + 击退）且同池全体 `ForceAggro`；池 ≤ 0 → 所有联群成员 `ForceDead()`、`wolf-pack-down pack=.. members=4`、逐只计击杀 + 30% 经验 + 各自掉落；联群狼血条 `hp_bar_ratio/value/max` 读共享池，HUD 顶部中央显示「狼群 血池 cur/max」。落单判定每帧检查：某联群狼与同池其余联群成员都相距 > 160px → `DetachPack(min(60, 池剩余))` 携带个体血量脱群（池同步扣减，日志 `wolf-detach`），若池被扣到 0 余下联群成员死亡；脱群后的狼按个体 60 HP 的普通敌人结算。

**Boss 钧天三阶段**：100%–70% 大剑挥砍；70%–35% 加入冲锋斩与剑气；35% 以下狂暴（攻速 +30%，追加范围落剑）。

### 4.10 道具与装备

| 名称 | 类型 | 效果 | 来源 / 价格 |
|---|---|---|---|
| 回春丹 | 消耗品 | 回复 40% 最大 HP | 商店 50 灵石 |
| 聚灵丹 | 消耗品 | 回复 50 灵力 | 商店 40 灵石 |
| 铁爪 | 武器 | 攻击 +4 | 商店 200 灵石 |
| 轻羽靴 | 饰品 | 移速 +15 | 支线「山新的徽章」/ 商店 300 灵石 |
| 护心镜 | 饰品 | 防御 +3 | 商店 250 灵石 |
| 等级之眼 | 关键道具 | 显示所有玩家的等级 | 主线序章获得 |
| 门槛钥匙 | 关键道具 | 开启「门槛试炼」 | 古遗迹宝箱 |
| 妖王令 | 关键道具 | 主线提交物 | 门槛试炼通关奖励 |

货币：灵石（击杀 +5~20，宝箱，任务奖励）。死亡归零：装备与消耗品清空，关键道具保留。

## 5. 地图设计

### 5.1 世界结构

```
                         ┌──────────────┐
                         │   裂隙台地    │  Lv10–15 · 终局 / Boss
                         └──────┬───────┘
                                │
                         ┌──────┴───────┐
                         │    古遗迹     │  Lv8–10 · 门槛试炼副本
                         └──────┬───────┘
                                │
       ┌──────────┐      ┌──────┴───────┐
       │  出生镇   │──────│     狼原      │  Lv4–8 · 狼群
       └────┬─────┘      └──────┬───────┘
            │                   │
            └─────────┬─────────┘
                      │
               ┌──────┴──────┐
               │   灵森林     │  Lv1–4 · 教学
               └─────────────┘
```

- 瓦片 32×32 px；**1 米 = 16 px**（狼群共享半径 10 米 = 160 px）
- 地图数据为 JSON（M1 引入）：`ground` / `decor` / `collision` / `objects` / `spawns` 五个图层
- 实体使用圆形碰撞体（半径 10–14 px），碰撞层按格子查询

### 5.2 区域要点

| 区域 | 尺寸（格） | 主要内容 |
|---|---|---|
| 出生镇 · 云栖镇 | 40×24 | 安全区；出生点、传送阵、商店、告示牌、存档点；镇长、商人、守卫 ×2；无敌人 |
| 灵森林 | 60×36 | 野兔 6、林鹿 3、小妖学徒 3、抢怪的玩家 2；山新/小白/阿根初始位置；教学提示牌 |
| 狼原 | 60×36 | 狼群 ×3（4 / 5 / 6 只）、野猪 4、踏青玩家 2；高台窄道；徽章拾取点 |
| 古遗迹 | 56×32 | 门槛试炼副本入口（需门槛钥匙）；遗迹守卫 ×2；赤练、鬼针；宝箱 ×3（含门槛钥匙） |
| 裂隙台地 | 48×28 | 高等级玩家巡逻；妖王祭坛；600×400 圆形 Boss 战场；回出生镇传送点 |

- 交互：范围 48px，按 E；传送阵需已激活
- 出入口：区域边缘的「门」对象，触发后切换地图并落位到目标出生点

## 6. 任务与对话

### 6.1 任务系统

- 状态机：`未接取 → 进行中 → 可交付 → 已完成`
- 目标类型：`TalkTo` / `ReachLevel` / `KillTarget` / `KillPack` / `CollectItem` / `ReachArea`
- HUD 右侧常驻当前主线目标与进度

### 6.2 主线任务表（「妖王佛岚的赞赏」改编版）

| 步骤 | 目标 | 类型 | 完成条件 |
|---|---|---|---|
| S0 | 与山新对话 | TalkTo | 对话结束，获得等级之眼 |
| S1 | 升到 3 级 | ReachLevel 3 | 经验池 ≥ 110 |
| S2 | 击退狼群 | KillPack | 任意一个完整狼群共享池清零 |
| S3 | 升到 8 级 | ReachLevel 8 | 经验池 ≥ 1610 |
| S4 | 讨伐红名玩家 赤练、鬼针 | KillTarget ×2 | 两人均被击杀 |
| S5 | 通关门槛试炼 | KillTarget | 遗迹守卫被击败（副本内 3 波） |
| S6 | 获得妖王令 | CollectItem | 试炼结算发放 |
| S7 | 在妖王祭坛提交三件道具 | ReachArea + CollectItem | 持有等级之眼/门槛钥匙/妖王令并交互 → 进入围剿演出 |
| S8 | 击败钧天 | KillTarget | 进入结局 |

### 6.3 结局

击败钧天后播放：无限登场 → 「任务失败」宣告 → 无限与小黑对话 → 小黑回答「我想和小白一起读书」→ 结局字幕 → 回到标题画面。

## 7. 界面设计

### 7.1 场景流程

```
Title ──▶ World ──▶ Ending ──▶ Title
              │
              ├─▶ Pause（Esc）
              ├─▶ Dialogue（覆盖层）
              ├─▶ Shop / Panel（覆盖层）
              └─▶ Death → 重新登录（出生镇）
```

### 7.2 HUD 布局（世界场景）

| 位置 | 内容 |
|---|---|
| 左上 (24, 20) | 头像 48×48；等级徽章；HP 条 220×16；灵力条 220×10；经验条 220×4 |
| 右上 | 小地图 160×90；区域名 |
| 左下 | 队友 3 行：头像 28×28、HP 条 100×8、队友指令状态 |
| 右侧（距右 24，y=120 起） | 任务追踪面板 260 宽：主线名 + 当前目标进度 |
| 底部中央 | 交互提示「E 对话 / 拾取」 |
| 顶部中央（Boss 战） | Boss 名 + 血条 600×14 + 阶段刻度 |

### 7.3 标题画面（M0 实现，M1 更新，M4 更新版本标记）

- 布局：左侧为文字区（标签、主标题、英文副标题、两句引言、操作提示），右侧为发光的「门」与坐在前景山脊上的小黑剪影（程序绘制）
- 元素：渐变夜空 + 远中近三层山脊剪影 + 光门（嵌套拱形、流光、环绕光点）+ 飘动的灵力光点（56 个）+ 逐步淡入的标题文字
- 输入：`Enter` / `空格` / 鼠标左键 → `ReplaceScene(WorldScene)` 进入世界场景；`Esc` → 退出
- 字体：主标题用马善政楷书（Ma Shan Zheng），其余用霞鹜文楷（LXGW WenKai）
- 右下角版本标记：`v0.5.0 · M4 小黑技能与队友`

### 7.4 世界场景与界面（M1 → M2 → M3 → M4）

| 界面 | 内容 |
|---|---|
| HUD（M3 → M4） | 左上：青色竖条 + 地图名「试炼原野」+ 副标题「M4 众生之门 · 幽林与静水湖」；玩家状态块：`Lv{n} 小黑 · {种族}`（红名时整行变红并追加 `· 红名 Ns`）；HP 条 190×11（<30% 变红）+ `HP x / y`，连段窗口激活时右侧 `连段 xN`；灵力条 190×6 蓝青 + `灵力 x / y`；经验条 190×4 金 + `经验 into / need`（满级显示总池）；`灵石 N · 击杀 N`；**队伍面板（左上 y=196，214×96）：指令行「队伍 · 指令：跟随（Q 切换）」+ 三行队友（`小白 · 治疗 Lv1` / `阿根 · 控场 Lv1` / `山新 · 远程 Lv1` + 120×5 血条 + `80 / 80`，倒地时显示 `倒地 4.2s`）**；**技能条（右下版本号上方两块 158×42）：`K 传送` / `L 领域`，状态 `就绪 / 冷却 x.xs / 生效 x.xs` + 底部 3px 冷却或生效进度条**；顶部中央：有联群狼存活时显示「狼群 血池 cur / max」+ 240×8 红条（离开狼群视野 / 全灭后消失）；右上操作提示（`WASD 移动 · J 攻击 · K 传送 · L 领域 · Q 指令 · Shift 闪避 · Esc 暂停 · F1 调试`）；右下 `v0.5.0 · M4 小黑技能与队友`；底部中央 toast（传送 / 传送失败：落点被阻挡 / 灵力不足 / 灵质领域展开 / 领域结束 / 队友指令：X / 队友倒地：X / 队友起身：X / 治愈 / 升级！LvN / 击杀同族·红名 300 秒 / 红名解除 / 经验 +100 / 种族 → 人族 / 红名结束 / 仅人族可成红名）；受击红边 vignette |
| 世界渲染（M3 → M4） | 瓦片地图地面层 + 装饰层；路牌；灵石掉落（金色菱形宝石浮动 + 光晕，靠近自动吸附拾取）；玩家「小黑」、7 种敌人 / 玩家 NPC（与 M3 相同）与 **3 名队友（程序化人形：小白 白粉双马尾发带 / 阿根 绿衣头顶叶 / 山新 橙色双丸子头；倒地压扁 + X 眼 + 眩晕点）**；名字/等级标签（红名 NPC 红字；队友「小白 Lv1」或「小白 倒地 3.2s」）、头顶 HP 条（队友 34×4；联群狼显示共享池比例）、仇恨「!」、攻击前摇预警扇形；**领域：地面层青色半透明圆 + 外环 + 16 个旋转刻度（跟随玩家）；传送光束 / 扩散光环（`Effects::AddBolt / AddRing`）；远程普攻光束（小白橙 / 山新黄）；敌人减速青色脚底椭圆、定身头顶 3 个旋转黄点**；按 y 排序；爪痕 / 粒子 / 伤害数字 / 死亡爆散 / 「闪避」「治愈 +N」飘字 |
| 调试（F1，M4 扩展） | 左下角 620×421 半透明面板，13 行：FPS·帧时间 / 地图 / 玩家坐标·格·状态·HP / 镜头·震屏 / 敌人（存活 / 总数 · 仇恨 · 击杀）/ 成长（`Lv 种族 经验 into/need 池 灵力 灵石 [红名 Ns]`）/ **技能（`技能：传送 就绪 · 领域 生效 4.2s · 脱战 3.0s`）** / **队友（`队友：小白 80/80 · 阿根 114/114 · 山新 85/85 · 指令 跟随`，倒地显示 `倒地`）** / 缓存 / 快捷键三行（`F2 传送 · F3 震屏 · F4 死亡界面 · F5 结局界面` / `F6 受伤 · F7 经验+100 · F8 切换种族 · F9 红名` / `F10 队友倒地测试 · K 传送 · L 领域 · Q 队友指令`）/ 当前传送点；世界层：阻挡格高亮 + 网格、实心对象盒、传送点十字 + 名称、玩家与敌人碰撞圈 / 朝向线、敌人巡逻 / 脱战 / 索敌 / 触发圈与「状态 显示HP/显示HP [定身/减速]」标签、**队友碰撞圈与「存活 / 倒地 hp/max」标签、160px 传送落点圈、领域半径圈** |
| 暂停（Esc） | 覆盖层：「暂停 / 众生之门 · M4 小黑技能与队友 / 继续游戏 / 返回标题 / 退出游戏 / W/S 选择 · Enter 确认 · Esc 继续」 |
| 死亡（M3 结算界面） | 全屏深红渐变：「死亡归零 / 等级、经验、装备清零 —— 在出生镇重新登录 / `死亡归零：Lv{n} · 经验 {xp} · 灵石 {spirit} → 等级 1 · 经验 0 · 灵石 0` / 任务进度与关键道具保留 · 已在出生点重新登录 / Enter 重新登录 · Esc 返回标题」；玩家 HP 归零后播放 1.0s 死亡动画再 `PushScene(DeathScene(DeathSummary))`；Enter → `ResetScene(WorldScene)`，Esc → `ResetScene(TitleScene)` |
| 结局（M1 占位） | 全屏墨绿渐变：「结局 / 尾声 · 无限登场 / 「……我想和小白一起读书。」/ 结局画面将在 M5 接入，当前为占位场景」；Enter / Esc → `ResetScene(TitleScene)` |

### 7.5 其他界面（M5–M6）

- M5：任务面板、商店（M6 加图标）、对话框（打字机 + 头像 + 选项）、完整死亡结算、完整结局字幕。
- M6：主菜单（4 项）、暂停（4 项）、设置（主 / 音效 / 音乐音量、窗口·全屏、小地图开关、键位重绑定）、读取存档（3 槽位卡片 + 删除确认）、左下小地图（`Tab` 开关）、新手引导气泡（6 步）、动态键名操作提示与技能条图标；见 §9.13。

## 8. 美术与音频

### 8.1 风格

- 罗小黑动画风：粗描边、大色块、低饱和墨绿/黛青为主，灵力与「门」用荧光青绿 `#7CF5C4` 点缀
- 标题使用毛笔楷书，正文使用霞鹜文楷

### 8.2 资源清单（M6 用生成素材替换占位）

- 角色：小黑（待机 / 行走 / 攻击 / 闪避 / 传送 / 领域 / 受击 / 倒地）、小白、阿根、山新、NPC 玩家 ×4、野兔、林鹿、野猪、狼、遗迹守卫、红名 ×2、围剿小队 ×4、守卫
- 场景瓦片：草地 / 森林 / 岩地 / 遗迹 / 裂隙 5 套 tileset 与装饰物
- UI 图标：HP、灵力、经验、等级之眼、道具、技能图标
- 字体（已部署）：`assets/fonts/MaShanZheng-Regular.ttf`（OFL）、`assets/fonts/LXGWWenKai-Regular.ttf`（OFL）

### 8.3 占位方案

- M0–M5：全部使用 raylib 基础图形程序绘制（圆形、矩形、胶囊、多边形）；标题画面为程序化绘制
- M6：`tools/gen_art.py` 生成 `assets/art/`（瓦片、4 名可操作角色 4 向 9 列精灵帧、12 个图标），程序优先加载精灵 / 瓦片 / 图标，缺失时回退 M5 程序化绘制；敌人 / Boss 仍为程序化图形
- 真字体已接入，不出现方块字或问号

### 8.4 音频清单（M6）

- BGM 3 首（`tools/gen_music.py` 合成，`assets/bgm/`）：`town.wav`（标题 / 云栖镇 / 结局，22.86s）、`explore.wav`（野外四图 / legacy，25.00s）、`boss.wav`（Boss 战，20.87s）；自动循环，切歌由 `WorldScene::UpdateBgm` 完成
- 音效 15 个（`tools/gen_sfx.py`，`assets/sfx/`）：挥爪 ×3、命中、暴击、受击、闪避、敌方挥击、敌方死亡、玩家死亡、传送、领域、治疗、队友攻击、队友技能 + 界面复用（标题 / 菜单 / 读档 / 设置 / 商店）

## 9. 技术设计

### 9.1 技术选型

| 项 | 选择 | 说明 |
|---|---|---|
| 语言 | C++20 | 无异常式错误处理，RAII |
| 图形 / 窗口 / 输入 / 音频 | raylib 5.5 | 源码内置于 `third_party/raylib`，静态链接 |
| 数据 / 存档 | nlohmann/json | 单头文件 `third_party/nlohmann/json.hpp`（v3.11.3，M1 已引入，作为 SYSTEM 头避免警告） |
| 构建 | CMake ≥ 3.24 + Ninja + MinGW-w64 g++ 16.1 | 本机已有 WinLibs 工具链 |
| 目标 | `zhongshengzhimen.exe` | 构建后自动复制 `assets/` 到 exe 同级目录 |

### 9.2 目录结构（M7 现状）

```
罗小黑战记/
├─ CMakeLists.txt       VERSION 0.8.0：zsm_game 静态库 + zhongshengzhimen + zsm_tests（CTest）；MinGW 可执行文件静态链接
├─ build.bat            一键：configure → build → ctest → tools\package.py --check（--no-test / --no-package 可跳过）
├─ README.md
├─ .gitignore           build/ · dist/ · *.zip · settings.json · saves/ · *.tmp
├─ docs/                DESIGN.md · TASKS.md · BALANCE.md（M7-2）· OPTIMIZATION.md（M7 联网优化调研）· screenshots/（m0–m7）
├─ dist/                zhongshengzhimen-v0.8.0-win64.zip（打包产物，不入库）
├─ tests/               test_main.cpp（M7-1 单元测试，7 组 316 checks）
├─ tools/               gen_m1_map.py（测试地图确定性生成器）· gen_m5_maps.py（M5 五张地图生成器，含 BFS 连通校验）· gen_sfx.py（音效合成器，纯标准库）
│                       gen_art.py（M6 瓦片/角色/图标生成，PIL）· gen_music.py（M6 三首 BGM 生成，纯标准库）
│                       balance_report.py（M7-2 数值平衡报告生成）· package.py（M7-4 Release 打包与校验）
├─ third_party/         raylib/（5.5 源码）· nlohmann/json.hpp（v3.11.3）
├─ assets/
│  ├─ art/              tileset.png（256×64）· hero_xiaohei/xiaobai/agen/shanxin.png（432×192）· icons.png（192×64）（M6）
│  ├─ bgm/              town.wav（22.9s）· explore.wav（25.0s）· boss.wav（20.9s）（M6，22050Hz 16bit 单声道）
│  ├─ fonts/            MaShanZheng-Regular.ttf · LXGWWenKai-Regular.ttf · OFL 授权文件
│  ├─ maps/             m1_test_field.json（legacy 试炼原野 64×44）· town.json · forest.json · wolfplain.json · ruins.json · rift.json（M5 五图）
│  └─ sfx/              15 个 WAV（attack1/2/3 · hit · crit · hurt · dodge · enemy_attack · enemy_die · player_die · teleport · domain · heal · ally_attack · skill）
├─ src/
│  ├─ main.cpp          参数解析（--start title|world|ending|load|settings / --map / --spawn / --race / --load N / --new-slot N / --rebind Action=Key / --combat-log / --script）→ Game::Run
│  ├─ app/              Game（主循环/脚本输入/场景栈/LaunchOptions/1280×720 RenderTexture 等比 letterbox）· SceneStack · Scene（接口）
│  ├─ core/             Config（常量/版本 0.8.0）· Paths（资源定位/UTF-8 控制台）· Utf8（码点）· Fonts（中文字体）
│  │                    Assets（资源缓存：贴图/JSON/音效 + PlaySfx + PlayBgm/StopBgm/UpdateBgm + 音量主控）· Input（InputMap 键位映射 + 动作名/键名 + 输入脚本）· Settings（settings.json 持久化：音量/全屏/小地图/键位）
│  ├─ world/            Tileset（占位图集 + art 瓦片加载）· TileMap（JSON 地图/碰撞/分层绘制/objects 交互物/enemies 含 pack）· CameraController
│  │                    Collision（扫掠移动 / 找空位 / 视线采样 / 带半径直线检测 / 网格 BFS 寻路）
│  ├─ entity/           Animator（动画轨道）· Entity（实体基类 + actor_text）· Player（状态机 + 成长/种族/红名/灵力/传送/领域/装备加成/脱战回血；M6 精灵帧绘制优先、缺失回退程序化）
│  │                    Enemy（M5 扩至 RuinGuard / Chixiao / Mobai / Qinglan / Juntian 等，含玩家 NPC：敌意策略 / 外部目标 / 狼群共享池 / NPC 经验 / 减速 / 定身 / 持续伤害 / 冻结 / 冷却缩放）
│  │                    Companion（M4 队友：小白 / 阿根 / 山新；指令 / 索敌 / 技能 / 倒地与扶起；M6 精灵帧绘制优先）
│  ├─ combat/           Combat（属性 Stats / 爪击段表 / 伤害公式 / 扇形判定 / M4 技能常量 / M7 脱战回血常量）· Effects（伤害数字·飘字·爪痕·粒子·光束·光环）
│  ├─ system/           Progression（种族表 / 经验曲线 / 30% 结算 / 属性成长 / 里程碑 / 红名时长）
│  │                    Inventory（M5 物品/装备）· Quest（M5 任务状态机）· Story（M5 剧情脚本）· SaveSystem（M6 三槽位 slot1~3.json：Peek/Write/Read/Delete/FirstEmptySlot；M7 临时文件原子写 + notified_packs）· WorldPersist（M5 死亡继承 + M6 完整会话快照）
│  └─ scene/            TitleScene（M6 主菜单）· WorldScene（+ WorldSceneM5.cpp M5 全部世界逻辑；M6 小地图/引导/动态键名/BGM 切换/死亡写档）· PauseScene（M6 4 项）· DeathScene（M6 槽位提示）· EndingScene · SceneTexts
│                       DialogueScene（M5 对话）· ShopScene（M5 商店，M6 图标）· LoadScene（M6 读档菜单）· SettingsScene（M6 设置 / 键位）
└─ build/               构建产物（build/bin：zhongshengzhimen.exe · zsm_tests.exe · assets/；不入库）
```

### 9.3 模块职责

| 模块 | 职责 | 里程碑 |
|---|---|---|
| `app/Game` | 初始化窗口、资源、输入；主循环（固定步长 + 帧时间钳制）；场景栈包装 `PushScene/PopScene/ReplaceScene/ResetScene`；`ApplyScriptEvents` 注入脚本输入；冒烟测试与诊断输出；`LaunchOptions::combatLog` | M0–M2 |
| `app/Scene` | 场景接口：`OnEnter / OnExit / Update / Draw / IsOverlay / PrintDiagnostics` | M0–M1 |
| `app/SceneStack` | 场景栈：挂起操作帧末 `ApplyPending`；只更新栈顶；绘制从最上层连续覆盖层之下第一个场景开始逐层画 | M1 |
| `core/Config` | 分辨率、版本号（kVersion 0.5.0 / kStageTag `M4 小黑技能与队友`）、窗口标题等常量 | M0–M4 |
| `core/Paths` | exe 目录、资源定位（exe/assets → 上级/assets → cwd/assets）、整文件读取（宽字符 `_wfopen`）、`EnableUtf8Console` | M0–M1 |
| `core/Utf8` | UTF-8 解码为 Unicode 码点 | M0 |
| `core/Fonts` | 标题/正文字体加载与 shelf 图集；`EnsureUiTexts / EnsureTitleTexts` 增量重建；`DrawTextF / MeasureTextF` | M0–M1 |
| `core/Assets` | 资源缓存单例：`AdoptTexture/LoadTexture/FindTexture`、`LoadJson/FindJson`、`AdoptSound/LoadSound/FindSound`、`PlaySfx`、`Shutdown`；音频设备首次加载音效时初始化，失败仅告警一次并静默 | M1–M2 |
| `core/Input` | `InputMap`：24 个动作的键位表（主/副槽，M2 增 `DebugHurt` = F6，M3 增 `DebugXp / DebugRace / DebugRed` = F7 / F8 / F9，M4 增 `DebugAlly` = F10）、`Down/Pressed/Released/MoveAxis`、模拟输入 `SimulateHold/SimulatePulse/EndFrame`、`ParseInputScript` | M1–M4 |
| `world/Tileset` | `TileId` 枚举（0–15）与 `BuildPlaceholderTileset()`（程序化 256×64 图集） | M1 |
| `world/TileMap` | JSON 加载、`GroundAt/DecorAt/IsBlockedTile/IsBlockedPoint/IsCircleBlocked`、spawns/objects/enemies（`MapEnemy{id,kind,x,y,patrol_radius,pack}`，M3 增 `pack`）、可见范围分层绘制、`DrawCollisionOverlay` | M1–M3 |
| `world/CameraController` | 指数平滑跟随、地图边界钳制、震屏（线性衰减随机偏移）、`SnapTo`、`SetTarget`、`Camera()`（取整防抖） | M1 |
| `world/Collision` | `SweepCircleAxis`（单轴二分逼近）、`MoveCircle`（分轴贴墙）、`FindFreeSpotNear`（16px 环搜，最多 16 环）、`HasLineOfSight`（16px 采样阻挡格）；**M4**：`ClearPathCircle`（带半径圆 8px 采样直线通行检测）、`NextPathWaypoint`（瓦片网格 4 邻域 BFS 寻路，直线可走直返目标，否则返回下一格格心；终点格不可走时就近 3 环找可走格） | M2 · M4 |
| `entity/Animator` | 动画轨道：`Play(clip, duration, frames, loop)`、`Update`、`Is/clip/time/Normalized/Frame/Finished` | M2 |
| `entity/Entity` | 实体基类：位置/半径/HP/无敌计时/受击闪白/击退速度（τ=0.08s 指数衰减）、`Nudge`、`UpdateKnockback`；`namespace actor_text` 状态名与敌人名 | M2 |
| `entity/Player` | 玩家状态机 `Idle/Run/Attack/Dodge/Hurt/Dead`、三段爪击、连段窗口与输入缓存、闪避无敌与冷却、受击硬直+无敌（兽族 ×0.7）、死亡动画、`TeleportTo`、事件位；**M3**：`AddXp` 成长、`SetRace` 切换种族、`BecomeRedName/ClearRedName` + 红名倒计时事件 `RedNameEnd`、灵力 `mp_/maxMp_`、`MpCost`；**M4**：`PlayerEvent` 扩为 `Teleport / TeleportBlocked / TeleportNoMp / DomainStart / DomainEnd / DomainNoMp`、`Heal / RestoreMp / NotifyCombatAction`、传送（`FindTeleportLanding` 160px 前方 + 8px 步长回退 152→24px，`kTeleportMpCost / kTeleportCooldown / kTeleportRange / kTeleportInvuln`）、领域（`domainActive_/domainTime_/domainRadius_`，`kDomain*` 常量，圆心跟随玩家）、脱战计时（`outOfCombat_` 3s）与灵力回复（4/s 或脱战 8/s）；getters `teleport_cost / domain_cost / teleport_cooldown / domain_cooldown / domain_active / domain_time_left / domain_radius / out_of_combat / last_teleport_from / last_teleport_to / teleport_backtrack_px`；绘制红名变色与「红名 Ns」 | M2–M4 |
| `entity/Enemy` | 7 种敌人与玩家 NPC：`EnemyDef` 表 `kDefs`（Imp/Bandit/Wolf/Guard/Wanderer/RedChilian/RedGuizhen）、状态机 `Patrol/Chase/Attack/Hurt/Return/Dead`、敌意策略 `Hostility` + `provoked_`、外部目标 `SetExternalTarget/ClearExternalTarget/SetAiTarget`、狼群 `WolfPackPool`（`SetPack/PackBindHit/ForceDead/DetachPack/ForceAggro/hp_bar_*`）、NPC 经验 `AddNpcXp`、事件位与 7 种绘制 / 调试绘制；**M4**：`ApplySlow(factor, duration)`（不叠加取更强、0.25s 续时）、`ApplyStun(duration)`（冻结 AI 与动作计时、不可移动 / 攻击）、`TakeDot(damage)`（不硬直不打断，Patrol/Return → Chase，死亡进 Dead）、getters `stunned / slowed / slow_factor / stun_left`、减速青椭圆与定身黄点绘制、`Return` 途中不再因看见玩家重新仇恨（消除脱战边界抖动） | M2–M4 |
| `entity/Companion` | **M4 新增**：`CompanionKind { Xiaobai, Agen, Shanxin }`、`TeamCommand { Follow, Attack, Hold }`、`CompanionState { Alive, Downed }`、`CompanionDef kDefs` 数值表、`TeamCommandName / Id / NextTeamCommand`；`Init / SyncLevel / Update(map, player, moveTarget, hasMoveTarget, dt, &byPlayer) / TakeHit / ForceDown / WarpTo / Heal / FaceToward / StartBasicCooldown / StartSkillCooldown / BasicReady / SkillReady`；跟随移动（`NextPathWaypoint` 绕障、距离 >150px ×1.35 加速）、倒地计时（自动 5s / 玩家 56px 内 ×4）、程序化人形绘制与名字 / 血条 / 倒地标签、调试绘制 | M4 |
| `system/Progression` | `Race` / `RaceDefOf` / `RaceName` / `RaceId` / `RaceFromId` / `NextRace`；`NeedXp / CumulativeXp / LevelForXp / XpIntoLevel / XpForKill`；`StatsForLevel / MaxMpFor / CritChanceFor`；里程碑 `TeleportCooldownFor / DomainDurationFor / DomainRadiusFor`；`kMaxLevel=20`、`kKillXpFraction=0.30`、`kHumanXpBonus=1.10`、`kRedNameDuration=300s` | M3 |
| `combat/Combat` | `Stats`、受击/顿帧/震屏/闪避等常量、`kClawStages[3]`、`ComputeDamage`、`InAttackArc`、`NormalizeOr`、`Dist`；**M4**：灵力回复常量（`kMpRegenIdle=4 / kMpRegenOutOfCombat=8 / kOutOfCombatDelay=3 / kMpKillRestore=10`）、传送常量（`kTeleport*`）、领域常量（`kDomain*`） | M2 · M4 |
| `combat/Effects` | `CombatEffects`：伤害数字、飘字、爪痕弧光、命中粒子、死亡爆散、尘土；**M4**：`AddBolt(from, to, color, width, life)` 光束、`AddRing(pos, radius, color, life)` 扩散光环（`bolts_/rings_`，光环先画、光束次之）；`Update/Draw/Clear` | M2 · M4 |
| `scene/TitleScene` | 标题画面绘制与输入（进入世界 / 退出） | M0–M1 |
| `scene/WorldScene` | 世界场景：地图与敌人 / 狼群池生成、玩家更新、外部目标同步与 NPC 扫描、敌人更新、`ResolvePlayerAttack`（普通 / 狼群共享池）、`ResolveEnemyAttack`（外部目标 `npc-attack` / 玩家）、`HandleEnemyDeath`（掉落 / 红名 / 30% 经验 / NPC 经验）、`UpdateWolfPacks`（落单脱群）、`UpdateDrops`（吸附拾取）、身体推挤、顿帧、特效、镜头、HUD（含灵力 / 经验 / 灵石 / 狼群血池）、toast、调试模式（F1–F9）与死亡结算、`--combat-log` 输出；**M4**：队友生成与 `UpdateCompanions`（索敌 / 追击 / 技能 / 普攻）/ `AllySlot` / `AllyStrike` / `KillWolfPack(creditPlayer)`、`HandleSkillEvents`、`UpdateDomain` / `DomainTick` / `DomainTargetable`、`ResolveEnemyAttackOnPlayer`（领域减伤）与队友扇形波及、`DrawDomainFx`、`DrawAllyPanel` / `DrawSkillBar`、调试 `F10` 队友倒地、`ally_pos` 诊断 | M1–M4 |
| `scene/PauseScene` | 暂停覆盖层（继续 / 返回标题 / 退出） | M1 |
| `scene/DeathScene` | 死亡归零结算界面（M3）：`DeathSummary{level, xpPool, spirit, kills}` 展示归零前后数据；Enter 重登 / Esc 返回标题 | M1（占位）· M3（结算） |
| `scene/EndingScene` | 结局占位界面（M5 替换） | M1 |
| `scene/SceneTexts` | `AllUiTexts() / TitleTexts()` 汇总各场景文本，供字体加载扫描码点 | M1 |
| `entity/Projectile` | 投射物（鬼针飞针、队友远程等，M5 接入） | M5 |
| `system/Quest · Dialogue · Inventory · Save` | 任务、对话、背包、存档（M3 已落地 `system/Progression`） | M4–M6 |

### 9.4 主循环与时间

- `Game::Run`：`InitWindow` → `InputMap::LoadDefaults()` → `Assets::Init(全部场景文本码点)` → 按 `--start` 进入 `TitleScene` 或 `WorldScene` → 循环 `Tick(dt)`（`ApplyScriptEvents` → 栈顶 `Update` → `InputMap::EndFrame` → 帧末 `SceneStack::ApplyPending`）/ `BeginDrawing / Draw / EndDrawing`
- `dt = min(GetFrameTime(), 0.05f)`；目标 60 FPS（`FLAG_VSYNC_HINT` + `SetTargetFPS(60)`）
- 场景切换由场景调用 `Game::PushScene/PopScene/ReplaceScene/ResetScene` 登记，帧末由 `SceneStack::ApplyPending` 生效
- 冒烟测试：`--smoke-test [--screenshot 路径] [--frames N] [--start title|world] [--race demon|human|beast] [--script "帧:动作:down|up|press;..."] [--combat-log]`：以固定步长 1/60 跑 N 帧（默认 120）后退出并调用栈顶场景 `PrintDiagnostics()`；截图用 `rlReadScreenPixels` 按渲染分辨率（1280×720）直接读回像素后用 `ExportImage` 保存（raylib 自带的 `TakeScreenshot` 在高 DPI 缩放下会按 1.5× 读错尺寸，产生黑边）；`--screenshot` 需 ASCII 路径（`ExportImage` 走 `fopen`）；`--combat-log` 在每帧事件发生时向 stdout 打印 `[combat] f=..` 行（M2 起，M3 / M4 扩充：M4 新增 `skill-teleport / skill-teleport-blocked / skill-teleport-nomp / skill-domain / skill-domain-nomp / domain-tick / domain-kill / domain-end / mp-kill-restore / team-command / ally-hit / ally-skill / ally-heal / ally-hurt / ally-down / ally-revive / ally-kill`，以及 `wolf-pack-down … by=ally` 与敌方命中行的 ` domain=1` 后缀）；`--race` 指定起始种族（`LaunchOptions::startRace`，默认 `demon`）；M4 起脚本动作新增 `Teleport / Domain / TeamCommand / DebugAlly`，诊断行在 `wolf_pool=` 后追加 ` tp_cd=.. domain_cd=.. domain=.. out=.. team=.. allies=.. ally_hp=.. ally_revive=.. ally_pos=(x,y),..` 且 `mp` 改为一位小数

### 9.5 中文与资源路径处理

- **中文字形**：`LoadFontData` + 只加载用到的码点集合（ASCII + 中文标点 + 场景文本扫描）；标题字体（base 160px）与正文字体（base 40px）分开加载，避免图集浪费
- **自建字体图集**：raylib 5.5 的 `GenImageFontAtlas` 对少量大字按面积估算会低估图集高度（512×256 放不下 4 个 160px 字），放不下的字模被静默丢弃（表现为缺字或一条杂线）→ `Fonts.cpp` 自建 shelf 打包（图集 512² 起步，放不下就翻倍），最后把灰度位图转成 `GRAY_ALPHA`（RGB=255、A=覆盖率）供 `LoadTextureFromImage` 使用
- **中文路径**：工程路径含中文，raylib 的 `fopen` 在 Windows 下按 ANSI 处理路径会失败 → 统一用 `_wfopen`（`std::filesystem::path` 宽字符）读入内存后再交给 raylib
- **资源定位**：`ResolveAsset("fonts/xxx.ttf")` 依次查找 `<exe>/assets`、`<exe>/../assets`、`<cwd>/assets`
- **构建后复制**：`POST_BUILD` 将 `assets/` 复制到 `build/bin/assets/`，exe 目录自包含

### 9.6 代码规范

- 命名空间 `zszm`；源文件 UTF-8 无 BOM（g++ 默认按 UTF-8 编译）
- 类型/函数 `PascalCase`；成员变量 `snake_case_`；常量 `kPascalCase`
- 头文件 `#pragma once`；include 顺序：本文件头 → C++ 标准库 → raylib/第三方 → 项目头
- 中文字符串直接用 UTF-8 字面量；对外接口以 `std::string_view` 为主

### 9.7 验收标准（M0 / M1 / M2 / M3 / M4）

M0：
1. `build.bat`（或三条 cmake/ninja 命令）可从零构建出 `build/bin/zhongshengzhimen.exe`
2. 启动后显示 1280×720 标题画面：中文标题「众生之门」、中文副标题与提示均正确渲染
3. `--smoke-test --screenshot title.png` 能自动渲染并输出截图（用于回归检查）
4. `Esc` 可退出窗口

M1（✅ 已通过，截图 `docs/screenshots/m1_*.png`）：
1. 标题按 `Enter` 进入世界场景；世界内 `Esc` 弹出暂停覆盖层（继续 / 返回标题 / 退出）
2. 小黑在「试炼原野」行走：东撞岩石停在 `(598, 400)`，沿岩石底边斜向滑至 `(860.5, 685.2)`，南撞湖岸停在 `(860.5, 1014.6)`，沿湖岸西行至 `(486.5, 1014.6)`（同一脚本三次重跑结果一致）
3. 镜头全程平滑跟随并在世界边界钳制（起点 `camera=(640, 400)`，湖岸 `y≈1014.6` 贴底）
4. `F1` 调试面板显示 FPS / 帧时间 / 地图 / 坐标 / 镜头 / 缓存统计 / 传送点，阻挡格红色高亮；`F2` 传送（`(1296, 400)` + toast）、`F3` 震屏（offset 非零）、`F4` 死亡占位、`F5` 结局占位均可触发
5. 所有中文文本（标题、HUD、调试面板、暂停、死亡、结局、路牌标签、传送点名称）渲染无缺字

M2（✅ 已通过，截图 `docs/screenshots/m2_*.png`）：
1. 世界起始 `player=(464.0, 400.0) state=Idle hp=110/110 enemies=3/3`；标题画面右下角 `v0.3.0 · M2 角色与战斗`
2. 传送 `road_east (1296, 400)` 后面朝右三连段命中 `imp_1`：`stage=1/2/3 dmg=13/13/20`（hp 55→42→29→9），再按一段 `dmg=13 KILL`（`kills=1 enemies=2/3`）；`--combat-log` 逐条打印起手 / 命中帧 / 命中 / 击杀
3. 原地不动被 `imp_1` 攻击命中：`dmg=7` 两次（hp 110→103→96），受击红边 vignette、击退位移（x 1296→1238.6）
4. 第 51 帧闪避 → 第 54 帧 `enemy-attack imp_1 dodged (invuln=0.20)`；冷却期间连按无效；0.9s 后（第 111 帧）可再次闪避
5. `F6 受伤` ×4（hp 80→50→20→0）后在 1.0s 死亡动画结束时（第 161 帧）`player-dead -> DeathScene`，`scene=Death`
6. 传送 `ruin_gate` 同时拉起 `imp_1` 与 `bandit_1`，离开后打印 `enemy-leash` 并进入 `Return`
7. M1 回归：行走脚本终点仍为 `player=(486.5, 1014.6)`；Title→World / Pause / F3 震屏 / F4 Death / F5 Ending / 正常启动存活均通过

M3（✅ 已通过，截图 `docs/screenshots/m3_*.png`）：
1. 30% 经验：妖族 `teleport road_east` 四段击杀 `imp_1` → `xp-gain target=imp_1 base=33 +33 total=33 level=1`、`drop-spawn amount=8` → `drop-collect +8`；F7 +100 → `debug-xp +100 total=133 level=3`、`level-up 1→3 hp=140 atk=19.0 def=4 spd=224 mp=86`；人族击杀 `wanderer_1` → `xp-gain base=126 +138 total=138 level=3`、`level-up 1→3 hp=130 atk=17.0 def=5 spd=214 mp=76`
2. 死亡归零：Lv3 / 经验 133 / 灵石 8 / 击杀 1 时 F6 至死亡 → `player-dead -> DeathScene`、`death-reset from-level=3 xp=133 spirit=8 kills=1 -> level=1 xp=0`、`scene=Death from-level=3 from-xp=133 from-spirit=8 kills=1`；Enter 重登后 `scene=World lv=1 xp=0/40 pool=0 spirit=0 kills=0 hp=110/110 enemies=11/11`
3. 红名：非人族 F9 → `debug-red denied race=demon`；人族 F9 → 湖桥 `wanderer_1` 立即 `enemy-aggro` 并命中 `dmg=12`，出生点 `guard_1` 立即 `enemy-aggro` 并命中 `dmg=15`；自然触发（人族击杀踏青玩家）→ `redname-start 300s by=wanderer_1`、终态 `red=297`；长测第 11 帧红名 → 第 18014 帧 `redname-end`、`enemy-leash wanderer_1`、`red=0`
4. 狼群共享血条：`teleport wolf_meadow` 4 狼围攻，`Attack ×3` 每段同时命中 4 只（17 / 17 / 26×4，暴击一只 26）池 `240→…→0`，`wolf-pack-down pack=wolfpack_1 members=4`，`kills=4`、`enemies=7/11`、`wolf_pool=0/0`，4 条 `xp-gain base=126 +126`（池 200→704，Lv3→Lv4→Lv5→Lv6，终态 `hp=185 atk=26.5 def=7 spd=230 mp=110`），4 次 `drop-collect` 灵石 53；`m3_wolf_pack.png` 可见顶部「狼群 血池 95 / 240」
5. 落单脱群：把 `imp_2` 引向踏青玩家途中狼群追击、`wolf_2` 掉队 → `wolf-detach id=wolf_2 carry=60 pool=180/240`，顶部血池变 `180 / 240`，脱群狼独立显示 `60/60`
6. 玩家 NPC 交叉战斗：`wanderer_1` 主动攻击 `imp_2`（`npc-attack ... dmg=12 hp=43/55`），`imp_2` 反击（`npc-attack attacker=imp_2 target=wanderer_1 dmg=7 hp=88/95`），`wanderer_1` 击杀 → `npc-kill killer=wanderer_1 victim=imp_2 base=33 +36 lv=4`、`drop-spawn from=imp_2 amount=5`
7. 回归：M1 行走终点 `(486.5, 1014.6)`；Title→World→Pause→继续（`scene=World`）；闪避 `dodged (invuln=0.22)`、脱战 `enemy-leash` 均正常

M4（✅ 已通过，截图 `docs/screenshots/m4_*.png`）：
1. 传送：起点 `(464,400)` 朝右 K（前 160px 落岩石）→ `skill-teleport from=(464,400) to=(592,400) dist=128 backtrack=32 cost=15.3 cd=4.0 mp=54.7`（回退 32px）；走到 `x≈588.7` 再 K → 穿岩 `to=(748.7,400) dist=160 backtrack=0`；冷却中（第 40 帧）再按 K 无日志；落地 0.2s 无敌内 F6 被挡（无 `player-hurt-by-debug`），无敌结束后 F6 命中 `dmg=30 hp=80/110` 并触发小白 `ally-heal healer=xiaobai target=player +16 hp=96/110 cd=12`；贴着左边界 `(74,400)` 面朝左 K → `skill-teleport-blocked pos=(74.0,400) facing=(-1.00,0.00)`，不扣灵力不进冷却；兽族（灵力 45）先 K（−18 → 27.4）再 L → `skill-domain-nomp cost=40.0 mp=27.4`；先 L（−40 → 5.4）再 K → `skill-teleport-nomp cost=18.0 mp=5.4`
2. 领域：`teleport road_east` 后 L → `skill-domain cost=34.0 radius=180 dur=5.0 cd=18.0 mp=36.0`，开启同帧 `domain-tick target=imp_1 dmg=4 hp=51/55`，此后每 0.5s 一跳共 10 跳（第 11/41/73/…/287 帧）hp 55→15；`imp_1` 减速 40%（领域外为 `追击 速度 100%`）；领域内 `enemy-attack imp_1 hit-player dmg=4`（×0.7 后）日志带 ` domain=1`，第 317 帧 `domain-end`，第 388 帧命中 `dmg=7` 无 `domain=1`；领域命中保持脱战计时（`out` 持续刷新）、结束后 `out` 衰减到 0 时灵力 8/s 回复
3. 灵力：脱战 8/s 回复（受阻传送后 mp 54.7 → 3.6s 后 57.9 验证）；领域期间 `out>0` 4/s；玩家击杀（兽族：先 L 再爪击 + 领域跳伤击杀 `imp_1`）→ `player-attack-hit stage=3 dmg=19 hp=0/55 KILL`、`mp-kill-restore +10 mp=22.3/45`；队友击杀不回灵、不给玩家经验（`kills=0 xp=0`）
4. 队友 AI 与指令：默认 3 人 `allies=3/3 ally_hp=80/80,114/114,85/85 team=follow ally_pos=(1248,374),(1251,425),(1232,400)`；按 Q 循环 `team-command attack → hold → follow`；待命时玩家走开后队友停在原地（`ally_pos` 不变）；进攻时 `team-command attack` 当帧（第 9 帧）三人齐击 `imp_1`：小白 `ally-hit ally=xiaobai tag=basic dmg=10 hp=45/55`；阿根 `ally-skill ally=agen type=bind target=imp_1 stun=1.5 cd=10` + `ally-hit ally=agen tag=bind dmg=19 hp=26/55`；山新 `ally-skill ally=shanxin type=bomb center=imp_1 hits=1 cd=8` + `ally-hit ally=shanxin tag=bomb dmg=20 hp=6/55` + `ally-hit ally=shanxin tag=basic dmg=11 hp=0/55 KILL` → `ally-kill ally=shanxin victim=imp_1`、`drop-spawn from=imp_1 amount=8`、`enemies=10/11`、`kills=0`、`xp=0`（队友击杀不给玩家经验 / 回灵）；狼群草甸进攻：`f=15` 三人齐开技能（`ally-skill ally=agen type=bind target=wolf_4`、`ally-skill ally=shanxin type=bomb center=wolf_1 hits=5`）`ally-hit … pool=240→111/240`，`f=193 ally-kill ally=agen victim=imp_2`，`f=279 wolf-pack-down pack=wolfpack_1 members=4 by=ally`，4 只狼全灭、池 `0/0`、`kills=0`、`xp=0`（不给玩家经验 / 回灵 / 红名；队友击杀掉落的灵石仍落地，可被附近玩家吸附拾取，实测终态 `spirit=27`）；F10 队友倒地 → `debug-ally-down xiaobai,agen,shanxin`（敌人挥击打空队友 HP 时另打 `ally-hurt … DOWN` + `ally-down ally=..`），玩家在 56px 内的小白 / 阿根 1.25s 后 `ally-revive ally=xiaobai hp=24/80 by=player`、`ally-revive ally=agen hp=34/114 by=player`（floor 30% 上限），距离 64px 的山新 5s 后 `ally-revive ally=shanxin hp=25/85 by=auto`；玩家走向山新进入 56px 后 1.25s `by=player` 起身（第 86 帧）；`倒地 x.xs` 队友面板、倒地标签可见
5. 队友寻路与随行：玩家走到岩石西侧 `(598,400)` 按 K 穿岩落到 `(758,400)`，队友留在岩石西侧后自动绕行（第 100 帧 `ally_pos=(682,432),(705,426),(686,413)`，绕过岩石东/南侧）并到位 `(724,363),(705,426),(692,404)`（槽位 `(710,374),(710,426),(694,400)`）；F2 调试传送时队友一并挪到玩家身后槽位；`Return` 途中不重新仇恨（无 leash/aggro 抖动）
6. 回归：M1 行走脚本终点仍为 `(486.5, 1014.6)`（队友全程跟随绕障到 `(538,1041),(537,989),(555,1015)`）；Title / Pause 冒烟正常；`enemies=11/11` 初始状态不变；截图见 `docs/screenshots/m4_*.png`（title / teleport / domain / team / heal / ally_down / debug）

### 9.8 M1 技术备注

**地图 JSON 格式**（`assets/maps/*.json`，由 `TileMap::Load(assetId, relPath)` 经 Assets 缓存加载）

```json
{
  "name": "试炼原野",
  "subtitle": "M1 测试地图 · 幽林与静水湖",
  "width": 64, "height": 44, "tile_size": 32,
  "layers": {
    "ground":    [[...64 个瓦片 ID...], ... 44 行],
    "decor":     [[...]],            // 可省略，默认 0
    "collision": [[...]]             // 可省略，默认 0；非 0 即阻挡
  },
  "objects": [{ "id": "sign_start", "type": "sign", "label": "路牌：西 · 云栖镇（M5 开放）",
                "x": 528, "y": 472, "w": 22, "h": 12, "solid": true }],
  "spawns":  [{ "id": "start", "name": "出生点 · 西北林口", "x": 464, "y": 400 }]
}
```
- 网格既支持行数组 `[[...], ...]` 也支持一维数组（长度 = width×height）；`objects` 的 `(x, y)` 为碰撞盒 / 视觉锚点中心，单位像素；`solid=true` 的盒子参与 `IsCircleBlocked`；`spawns` 第一项或 `id="start"` 为默认出生点（`player_start`）
- 越界地面返回 -1 且视为阻挡；`collision` 层非 0 直接阻挡（与瓦片 ID 联动时由生成器同步写入）

**瓦片 ID**（`world/Tileset.h` 的 `TileId`，与 `tools/gen_m1_map.py` 一致；图集 8 列 × 2 行，每格 32×32，共 256×64）

| ID | 名称 | 说明 | 阻挡 | ID | 名称 | 说明 | 阻挡 |
|---|---|---|---|---|---|---|---|
| 0 | Grass | 草地（浅） | – | 8 | Fence | 木栅栏 | ✅ |
| 1 | GrassDark | 草地（深） | – | 9 | Wall | 石墙 | ✅ |
| 2 | Dirt | 土路 | – | 10 | Flowers | 花草地 | – |
| 3 | Cobble | 石板路 | – | 11 | Bridge | 木桥 | – |
| 4 | Water | 水面 | ✅ | 12 | Sand | 沙地 | – |
| 5 | Tree | 树木 | ✅ | 13 | RuinFloor | 遗迹石砖 | – |
| 6 | Rock | 岩石 | ✅ | 14 | StoneStep | 石阶 | – |
| 7 | Bush | 灌木 | ✅ | 15 | DeepForest | 密林 | ✅ |

装饰层（`decor`）：0 无 / 1 草丛 / 2 碎石 / 3 小白花 / 4 蘑菇（程序绘制）。M6 用生成素材替换 `BuildPlaceholderTileset()`，地图 JSON 格式不变。

**测试地图「试炼原野」**：64×44 格（世界 2048×1408 px）。区域：西北林口（出生点 `start` `(464,400)`）→ 向东沿土路经农田与岩石走廊 → 东侧大路（`road_east` `(1296,400)`）与古遗迹（`ruin_gate` `(1424,464)`、`ruin_hall` `(1584,496)`）；中部向南为静水湖，湖畔木桥（`lake_bridge` `(1072,944)`）横跨湖面。路牌 3 个（`sign_start` 西·云栖镇（M5 开放）、`sign_lake` 南·静水湖、`sign_ruin` 东·古遗迹），`solid=true`。

**碰撞与移动**：玩家半径 10px、移速 220px/s、八方向归一化；`WorldScene::SweepAxis` 分轴处理（先 X 后 Y），每轴对目标位移做 8 次二分逼近，返回不撞障碍的最大位移；受阻时 `moveBlocked_=true`（调试面板显示「受阻（贴墙）」）。`FindFreeSpot` 在出生点被占时以 16px 为步长按环向外搜索最近空位（最多 16 环）。

**摄像机参数**：`Configure(地图像素尺寸, 1280×720)`；`follow=8`，`target += (rawTarget - target) * (1 - exp(-follow*dt))`；镜头中心钳制到 `[view/2, map - view/2]`（本图 x∈[640,1408]、y∈[360,1048]）；震屏 `Shake(amp, 0.45s)` 振幅线性衰减 + 随机偏移（`std::mt19937` 固定种子 20261217，保证冒烟可复现）；`Camera()` 取整避免亚像素抖动。`SnapTo` 用于切图 / 传送。

**输入脚本**（`--script`）：`"帧:动作:down|up|press;..."`，帧号从 0 起，事件在对应帧 `Update` 前注入，帧末 `InputMap::EndFrame()` 推进边沿状态；`down/up` 模拟持续按住/松开，`press` 模拟单帧按下；动作名区分大小写（`MoveUp MoveDown MoveLeft MoveRight Attack Teleport Domain Dodge Interact TeamCommand QuestPanel Confirm Pause ToggleFullscreen DebugOverlay DebugTeleport DebugShake DebugDeath DebugEnding DebugHurt`，M2 增 `DebugHurt`）。只有 `--smoke-test` 模式解析脚本。

**字体图集增量更新**：各场景在头文件用 `constexpr std::string_view kUiTexts[]` 声明全部文本，`SceneTexts::AllUiTexts() / TitleTexts()` 汇总；`Assets::Init` 时用这些码点建图集；若运行期出现新文本（如本场景之后 Loading 的新地图名/副标题/路牌 label/spawn name），`WorldScene::EnsureUiTexts` 调 `Fonts::EnsureUiTexts` 发现新码点后重建字体图集。**新增任何中文字符串都必须加入对应场景的 kUiTexts 或经 Ensure 注入，否则会渲染成 `?`**。

**主要调试入口**：`F1` 面板开关；`F2` 循环 5 个传送点（`TeleportToSpawn` + `cam_.SnapTo` + toast「传送 → 名称」）；`F3` `cam_.Shake(10.0, 0.45)`；`F4` `PushScene(DeathScene)`；`F5` `PushScene(EndingScene)`。

**M1 烟测命令**（PowerShell，截图与诊断输出）

```powershell
$exe = "D:\ai\罗小黑战记\build\bin\zhongshengzhimen.exe"
# 标题
& $exe --smoke-test --frames 120 --screenshot C:\temp\m1_title.png
# 世界起始
& $exe --smoke-test --start world --frames 30 --screenshot C:\temp\m1_world_start.png
# 调试模式
& $exe --smoke-test --start world --frames 60 --script "0:DebugOverlay:press" --screenshot C:\temp\m1_debug.png
# 完整行走：东撞岩石 → 贴岩石下滑 → 南撞湖岸 → 沿湖岸向西
& $exe --smoke-test --start world --frames 436 --script "0:MoveRight:down;110:MoveDown:down;220:MoveRight:up;334:MoveDown:up;334:MoveLeft:down;436:MoveLeft:up" --screenshot C:\temp\m1_walk_lake.png
# 暂停 / 死亡 / 结局 / 传送
& $exe --smoke-test --start world --frames 40 --script "20:Pause:press" --screenshot C:\temp\m1_pause.png
& $exe --smoke-test --start world --frames 60 --script "20:DebugOverlay:press;30:DebugDeath:press" --screenshot C:\temp\m1_death.png
& $exe --smoke-test --start world --frames 60 --script "20:DebugOverlay:press;30:DebugEnding:press" --screenshot C:\temp\m1_ending.png
& $exe --smoke-test --start world --frames 30 --script "0:DebugOverlay:press;10:DebugTeleport:press" --screenshot C:\temp\m1_teleport.png
```

**M1 已知限制**：F11 全屏仅绑定未实现行为；Death / Ending 为场景栈占位；Tileset / 角色 / 路牌为程序化占位美术；音效接口已就绪但无素材（`AudioDevice` 首次加载音效时才初始化）。

### 9.9 M2 技术备注

**实体与移动**：`Player` / `Enemy` 继承 `entity/Entity`（`pos_ / radius_ / hp_ / max_hp_ / invuln_ / hitFlash_ / knockVel_ / alive_`）；击退速度按 `knockVel *= exp(-dt/0.08)` 衰减并在 `UpdateKnockback` 中经 `MoveCircle` 移动（分轴贴墙滑动，可被障碍挡下）。`world/Collision`：`SweepCircleAxis(map,pos,delta,horizontal,radius,bool&blocked)` 单轴二分逼近 8 次；`FindFreeSpotNear(map,pos,radius)` 16px 步长环搜（最多 16 环）；`HasLineOfSight(map,a,b)` 每 16px 采样一次 `IsBlockedPoint`；`MoveCircle` 先 X 后 Y 分轴扫掠。世界内玩家与敌人身体重叠时 `SeparateBodies` 按各半推开（最少保留 2px 重叠余量）。

**玩家状态机**（`PlayerState`）：`Idle` ⇄ `Run`；`Attack`（三段 `kClawStages`：`mult/range/arcDeg/hitTime/duration/knockback` = `1.0/64/110/0.06/0.30/18`、`1.0/64/110/0.06/0.28/24`、`1.5/64/110/0.08/0.45/90`；攻击中移速 ×0.3；连段窗口 `kComboWindow=1.0s`；动作剩余 ≥30% 时按 J 记入 `attackBuffered_`，动作结束自动进入下一段；命中帧由 `ConsumeAttackHit()` 单次上报）；`Dodge`（0.22s / 520px/s，无敌 0.25s，冷却 0.9s，撞障碍 `blocked` 立即结束并事件 `DodgeBlocked`，可取消攻击前摇；无移动输入时沿面向方向闪避）；`Hurt`（硬直 0.18s，期间无敌 0.30s）；`Dead`（1.0s 动画，`DeathFinished()` 上报）。事件位 `PlayerEvent { AttackStart, Dodge, DodgeBlocked }`。

**伤害与判定**（`combat/Combat`）：`ComputeDamage(atk, mult, critChance, critMult, def, rng, &crit)` = `max(1, floor(atk × mult × critMul × (1 − def / (def + 50))))`，暴击率 5%、暴击倍率 1.5；`InAttackArc(origin, facing, target, targetRadius, range, arcDeg)` 需 `dist ≤ range + targetRadius` 且夹角 ≤ `arcDeg / 2`；世界结算 rng 固定种子 `20261217`。玩家 Lv1 `Stats{hp 110, atk 14, def 2, speed 220, crit 0.05, critMul 1.5}`，半径 10；对 imp（def 1）伤害 13 / 13 / 20，暴击 ×1.5；imp atk 8 对玩家 def 2 造成 7，bandit atk 10 造成 9。

**战斗结算顺序**（`WorldScene::Update`）：暂停 / 调试键（F1–F6）→ 若 `hitStop_ > 0` 只衰减顿帧并 `cam_.Update` 后返回 → `player_.Update` → `ConsumeAttackHit` → `ResolvePlayerAttack`（爪痕弧光 + 攻击音效 + 对每个存活且在扇形内的敌人结算：伤害数字、命中爆点、`hitStop_ = max(hitStop_, 0.04)`、震屏 2px / 暴击 3px、击杀时 `kills_++`、`hitStop_ = max(..., 0.08)`、震屏 5px、死亡爆散 + `enemy_die`）→ 各敌 `Update` → 敌人命中帧 `ResolveEnemyAttack`（玩家在扇形内且无敌 → 飘字「闪避」+ 日志 `dodged`；否则 `TakeHit`、`damageFlash_=0.4`、顿帧 0.03、震屏 3px、`hurt`/`player_die` 音效）→ `SeparateBodies` → 移除 `Removable()` 敌人（死亡 0.9s 后）→ 特效 / vignette / toast → 镜头目标跟随 → `DeathFinished()` 时 `PushScene(DeathScene)`（`deathTriggered_` 防重入）。

**战斗反馈常量**（`combat/Combat.h`）：受击硬直 0.18s、玩家受击无敌 0.30s、顿帧（命中 0.04 / 击杀 0.08 / 玩家受击 0.03）、震屏（命中 2 / 击杀 5 / 暴击 3 / 受击 3 px）、防御常数 50、连段窗口 1.0s、攻击移速系数 0.3、闪避时长 0.22s / 速度 520 / 无敌 0.25s / 冷却 0.9s、受击 vignette 0.4s。`Effects`：伤害数字上飘渐隐（普通白 / 暴击金色加 `!` 并放大弹出 / 玩家受伤红），爪痕弧光（`AddSlash`，120° 扇形渐隐）；命中粒子（`AddHitBurst`）；死亡爆散（`AddDeathBurst`）；尘土（`AddDust`）；飘字（`AddTextPopup`）。

**音效**：`tools/gen_sfx.py` 纯标准库（`wave` / `math` / `random`）合成 10 个 22050Hz 16bit 单声道 WAV 至 `assets/sfx/`（合计约 112KB）：`attack1 / attack2 / attack3 / hit / crit / hurt / dodge / enemy_attack / enemy_die / player_die`。`WorldScene::LoadSounds` 以 `assets.LoadSound("sfx."+id, "sfx/"+id+".wav")` 加载；`Assets::PlaySfx(id, vol)` 在音频设备不可用或音效未加载时静默；`Assets::LoadSound` 首次音频初始化失败仅打印一行 `[assets] audio device unavailable`。实测冒烟 / 正常启动环境音频设备初始化成功、无告警。

**地图 `enemies` 字段**（`TileMap::Load` 解析为 `MapEnemy{id, kind, x, y, patrol_radius=48}`；`kind` 取值 `imp` / `bandit`，未知 kind 打印警告并跳过）：`m1_test_field.json` 中 3 个：`imp_1 imp (1392, 400) r40`（东侧大路）、`imp_2 imp (1200, 784) r56`（湖东南原野）、`bandit_1 bandit (1616, 560) r36`（遗迹大厅）。生成器校验：3×3 可走、不压实心对象（16px 余量）、不落 M1 演示走廊、距出生点 ≥48px；地图 `subtitle` 更新为「M2 战斗试炼场 · 幽林与静水湖」。

**敌人 AI 参数表**：见 §4.9「M2 已实现敌人 AI」。巡逻目标 `PickPatrolTarget` 在巡逻半径平方根采样内选点（未阻挡才采用，5 次尝试）；`Attack` 在 `stateTime_ ≥ attackHitTime` 置命中帧标记，`stateTime_ ≥ attackDuration` 后进入冷却 `attackCooldown` 并回到 `Chase`；`Chase` 中距玩家 ≤ `attackTrigger × 0.85` 且冷却中原地等待；`Hurt` 结束后回 `Chase`（若仍有仇恨）；`Return` 回到出生点 8px 内 `hp_ = maxHp` 转 `Patrol`。事件位 `EnemyEvent { Aggro, Leash, AttackStart }` 由 `ConsumeEvent` 读取。

**HUD / 调试新增**：左上玩家状态块（`Lv1 小黑` + HP 条 190×11 + `HP 110 / 110` + 连段窗口激活时 `连段 xN` + `击杀 N`）；受击红边 vignette（48px 渐变带，`damageFlash_/0.4` 衰减）；实体按 `y` 排序绘制；`DrawDebugWorld` 在原有阻挡格 / 实心盒 / 传送点标记外，叠加玩家与敌人碰撞圈与朝向线、敌人巡逻圈（出生点 `patrolRadius_`）/ 脱战圈（`leashRange`）/ 索敌圈（`aggroRange`，仅非 Chase）/ 攻击触发圈（`attackTrigger`，仅 Chase），敌人头顶「状态 HP/HP」标签。调试面板移到左下 `(20, 406)`、620×296、8 行，新增「敌人：存活 a / 总数 t · 仇恨 n · 击杀 k」行，快捷键行加 `F6 受伤`；右上提示 `WASD 移动 · J 攻击 · Shift 闪避 · Esc 暂停 · F1 调试`；右下版本 `v0.3.0 · M2 角色与战斗`。`F6`：`player_.TakeHit(30, -facing, 20)`，仅 `applied` 时红闪 / 震屏 3px / 红字 30 / 粒子 / `hurt` 音效 / 日志 `player-hurt-by-debug`。

**`--combat-log` 事件格式**（`[combat] f=<帧>`）：`player-attack-start stage=<1..3> pos=(x, y)`、`player-attack stage=<n> pos=(x, y) facing=(fx, fy)`、`player-attack-hit stage=<n> target=<id> dmg=<n> crit=<0|1> hp=<hp>/<max>[ KILL]`、`player-attack-miss stage=<n>`、`player-dodge`、`player-dodge-blocked`、`enemy-aggro <id>`、`enemy-leash <id>`、`enemy-attack-start <id>`、`enemy-attack <id> miss` / `enemy-attack <id> dodged (invuln=<s>)` / `enemy-attack <id> hit-player dmg=<n> crit=<0|1> hp=<hp>/<max>[ KILL]`、`player-hurt-by-debug dmg=30 hp=<hp>/<max>`、`player-dead -> DeathScene`。诊断行在 M1 字段后追加 `state=<PlayerStateId> hp=%.0f/%.0f combo=%d kills=%d enemies=<alive>/<total>`（`enemies` 总数取初始生成数）。

**字体**：所有 M2 新中文字符串已加入 `world_text::kUiTexts`（含 `actor_text` 的 6 个玩家状态名、敌人状态名与 2 个敌人名，`"闪避"` 飘字等）；伤害数字为纯 ASCII。缺字会在冒烟截图中显示为 `?` 或空白。

**M2 冒烟命令**（PowerShell；截图存 ASCII 临时目录再复制到 `docs/screenshots/`）

```powershell
$exe = "D:\ai\罗小黑战记\build\bin\zhongshengzhimen.exe"
# 标题（v0.3.0）
& $exe --smoke-test --frames 40 --screenshot C:\temp\m2_title.png
# 三连段命中（第 25 帧命中：dmg=13 hp=42/55）
& $exe --smoke-test --start world --combat-log --frames 28 --screenshot C:\temp\m2_combat_hit.png --script "0:DebugOverlay:press;10:DebugTeleport:press;12:DebugOverlay:press;20:Attack:press"
# 击杀 imp_1（第 145 帧 KILL，kills=1 enemies=2/3）
& $exe --smoke-test --start world --combat-log --frames 150 --screenshot C:\temp\m2_combat_kill.png --script "0:DebugOverlay:press;10:DebugTeleport:press;12:DebugOverlay:press;20:Attack:press;50:Attack:press;80:Attack:press;110:Attack:press;140:Attack:press"
# 闪避无敌帧（第 54 帧 dodged）
& $exe --smoke-test --start world --combat-log --frames 57 --screenshot C:\temp\m2_dodge.png --script "0:DebugOverlay:press;10:DebugTeleport:press;12:DebugOverlay:press;50:Dodge:press"
# F6 受伤（hp 80/110，红边 vignette）
& $exe --smoke-test --start world --combat-log --frames 14 --screenshot C:\temp\m2_hurt.png --script "0:DebugOverlay:press;10:DebugHurt:press;12:DebugOverlay:press"
# F6 ×4 → 死亡动画 1.0s → DeathScene（第 161 帧）
& $exe --smoke-test --start world --combat-log --frames 175 --screenshot C:\temp\m2_death.png --script "0:DebugOverlay:press;10:DebugHurt:press;40:DebugHurt:press;70:DebugHurt:press;100:DebugHurt:press"
# 调试模式（敌人范围圈 + 面板）
& $exe --smoke-test --start world --frames 16 --screenshot C:\temp\m2_debug_enemies.png --script "0:DebugOverlay:press;10:DebugTeleport:press"
```

**M2 已知限制**：死亡 / 结局仍为占位场景（M3 / M5 替换）；角色、敌人、特效、音效均为程序化占位素材（M6 替换）；敌人攻击前摇期间被玩家命中会被受击硬直打断（无霸体）；敌人之间不做相互推挤与互相攻击；`enemies=<alive>/<total>` 中 `total` 为初始生成数。

### 9.10 M3 技术备注

**新模块 `system/Progression`**（`Progression.h/.cpp`，已加入 CMake 源列表，版本升至 0.4.0）：

```cpp
enum class Race { Human, Demon, Beast };
struct RaceDef { Race race; const char* id; std::string_view name, passive;
                 float baseHp, baseMp, baseAtk, baseDef, baseSpeed,
                       xpMult, mpCostMult, hurtStunMult; bool canRedName; };
// 人族 {100,60,12,3,210, xp×1.10, mp×1.0, stun×1.0, canRedName=true}
// 妖族 {110,70,14,2,220, xp×1.0,  mp×0.85, stun×1.0, false}
// 兽族 {130,45,13,4,235, xp×1.0,  mp×1.0,  stun×0.70, false}
NeedXp(L) = 10·L² + 30                         // L1..20
CumulativeXp(L) = Σ_{k=1..L−1} NeedXp(k)        // C(1)=0, C(2)=40, C(3)=110, C(4)=230, C(5)=420, C(20)=25270
LevelForXp(pool): 最大 L 满足 C(L) ≤ pool（上限 20）
XpForKill(pool, race, &base): base = pool × 3 / 10；人族再 base × 11 / 10（均整数向下取整）
StatsForLevel(race, L, &maxMp): hp = baseHp + 15(L−1)；atk = baseAtk + 2.5(L−1)；
                                def = baseDef + (L−1)；speed = min(260, baseSpeed + 2(L−1))
                                maxMp = baseMp + 8(L−1)；critChance = CritChanceFor(race, L)（Lv12 起 0.10）
TeleportCooldownFor(L): Lv5 起 3.2s；DomainDurationFor(L): Lv8 起 6.0s；DomainRadiusFor(L): Lv15 起 216px
```

**Player（M3 改动）**：删除旧 `kPlayerLv1` 常量，出生属性由 `StatsForLevel(race_, 1, &maxMp_)` 决定；新增 `race_ / xpPool_ / mp_ / maxMp_ / redName_` 与 `AddXp / SetRace / BecomeRedName / ClearRedName / MpCost / xp_pool / xp_into_level / xp_need / mp / max_mp / red_name / red_name_left / race / race_def`。`Reset(map, pos, race)`：Lv1、经验 0、红名清空、满状态、`facing=(1,0)`、Animator 重置。`AddXp`：`xpPool_ = min(C(20), xpPool_+amount)` → `LevelForXp` → 若升级则重算 `stats_` 与 `maxMp_`，活着的玩家回复新增上限部分（`hp_ += max(0, newMaxHp−oldMaxHp)` 并钳制，`mp_` 同理）；返回升级次数。`SetRace`：换族、回 Lv1、清零经验、重算并回满 HP/灵力（死人只改属性）、非人族清红名、打断动作回 `Idle`。`BecomeRedName`：仅 `canRedName` 生效，`redName_ = 300`。`Update` 中红名倒计时归零 → 清零并触发 `PlayerEvent::RedNameEnd`。玩家受伤受击硬直 = 0.18s × `hurtStunMult`（兽族 0.126s）；`MpCost(base) = base × mpCostMult`（M4 技能使用）。`Draw`：红名时名字用红色并在下方显示 `红名 Ns`。

**Enemy（M3 重写）**：`EnemyKind { Imp, Bandit, Wolf, Guard, Wanderer, RedChilian, RedGuizhen }`、`Hostility { Always, Neutral, OnlyRed }`、`WolfPackPool{id,hp,maxHp,memberCount}`、`AiTarget{pos,radius,alive}`、`EnemyDef`（含 `race / hostility / redName / playerLike / xpPool / spiritMin / spiritMax / perWolfHp`）。`kDefs` 7 条数值见 §4.9 表（`EnemyKindFromId` 解析地图 `kind`，`IsPlayerNpcKind` = Wanderer / RedChilian / RedGuizhen）。`Init` 初始化 `baseStats_ / baseLevel_ / npcXpInLevel_ / provoked_ / pack_ / aiTargetId_ / extActive_` 等。`PlayerHostileNow(player)`：Always 恒真；Neutral / OnlyRed 仅 `player.red_name() || provoked_`。`CanSeePlayer` = 存活 + `PlayerHostileNow` + 距离 ≤ `aggroRange` + `HasLineOfSight`。`Update` 各状态：
- `Patrol`：有外部目标且存活 → 直接 `Chase`；否则 `CanSeePlayer` → `Aggro` 事件 + `Chase`；否则按 `waitTimer_` 停顿 / 走向巡逻点（撞墙停 0.25s 重选）。
- `Chase`：**外部目标分支**：目标失效或离出生点 > `leashRange` → `Leash` + `Return`；距离 ≤ `attackTrigger` 且冷却好 → 面向目标进入 `Attack`；否则朝目标移动（≤ 0.85×触发距离原地等）。**玩家分支**：`!PlayerHostileNow` 或玩家死 / 离出生点 > leash / 距玩家 > leash×1.4 → `Leash` + `Return`；否则追击 / 进入 `Attack`。
- `Attack`：`stateTime_ ≥ attackHitTime` 置 `attackHitPending_`（由 `ConsumeAttackHit()` 单次上报）；`≥ attackDuration` 后进入冷却并回 `Chase`（无仇恨回 `Patrol`）。
- `Hurt`：`stateTime_ ≥ hurtTimer_` 后优先回外部目标 `Chase`，否则按 `aggro_` 回 `Chase / Patrol`。
- `Return`：有外部目标且存活 → `Chase`；否则 `CanSeePlayer` → `Chase`；回到出生点 8px 内非联群狼回满血 → `Patrol`。
- `TakeHit(dmg, dir, knock)`：`ApplyRawDamage` → `aggro_ = true; provoked_ = true;` 清 `aiTargetId_ / extActive_ / extAlive_`、打断命中帧 → 存活则硬直 + 击退，死亡则 `Dead`。
- 狼群方法：`SetPack(pack)`（`hp_ = perWolfHp`）、`pack_linked()`（wolf && pack && alive）、`PackBindHit(dir, knock)`（`aggro_=true`、受击闪白、打断、硬直 + 击退）、`ForceDead()`、`DetachPack(hpCarry)`（`pack_.reset(); hp_ = clamp(hpCarry, 1, perWolfHp)`）、`ForceAggro()`（Patrol/Return → Chase）、`hp_bar_ratio/value/max`（联群读池）。
- `AddNpcXp(amount, &oldLv, &newLv)`：`npcXpInLevel_ += amount`，按 `NeedXp(level_)` 循环升级（上限 20），`stats_ = GrowFromBase(baseStats_, level_−baseLevel_)`（HP+15 / 攻+2.5 / 防+1 / 速+2 上限 260），升级回复新增 HP。
- 绘制：7 种占位造型（`DrawHumanoid` 通用人形：披风 / 兜帽 / 腰带 / 眼睛 / 武器 0 木杖 · 1 长剑 · 2 长柄大刀 · 3 双针，草帽仅踏青玩家；狼为四足 + 尾 + 耳 + 吻 + 咬合闪光；小妖为原 M2 造型）；红名 NPC 名字红色；血条用 `hp_bar_ratio()`（联群狼 = 共享池比例）。`DrawDebug` 标签显示 `状态 hp_bar_value()/hp_bar_max()`。

**WorldScene（M3 重写）新增成员**：`packs_`（`vector<shared_ptr<WolfPackPool>>`）、`drops_`（`Drop{pos, amount, age}`）、`spirit_`、`npcScanTimer_`。`OnEnter`：重置新成员、按 `--race` 调 `player_.Reset(map_, start, startRace)`；`SpawnEnemies` 按 `map_.enemies()[i].pack` 分组建池（`maxHp += perWolfHp`，`SetPack`）。`Update` 顺序（M2 基础之上）：
1. 调试键（F1–F9）：`DebugGrantXp`（`AddXp(100)` + toast「经验 +100」/ 升级 toast + `debug-xp` / `level-up` 日志）、`DebugCycleRace`（`NextRace` → `SetRace` + toast「种族 → X」+ `debug-race`）、`DebugToggleRedName`（非 `canRedName` → toast「仅人族可成红名」+ `debug-red denied`；否则开 / 关 + `debug-red on 300s` / `off`）。
2. `player_.Update` → 消费 `Dodge / DodgeBlocked / AttackStart / RedNameEnd`（`RedNameEnd` 打 `redname-end` + toast「红名结束」）→ `ConsumeAttackHit` → `ResolvePlayerAttack`。
3. `SyncExternalTargets()`（按 `aiTargetId_` 找存活目标 → `SetExternalTarget`，找不到 / 已死则清）；每 0.4s `RunNpcScan()` 再同步一次。
4. 敌人 `Update` + 事件日志 → 命中帧 `ResolveEnemyAttack`。
5. `UpdateWolfPacks()` → `SeparateBodies()` → 移除 `Removable()` → `UpdateDrops()` → 特效 / 计时 / 镜头 → `DeathFinished()` → `EnterDeathScene`。
- `RunNpcScan`：只扫 `playerLike` 且不在 Chase/Attack/Hurt/Return、且当前无外部目标的单位；红名玩家在其视野 + 视线内时清空其 NPC 目标（优先打玩家）；`Wanderer` 找 150px 内的 Imp/Bandit 或 170px 内的 `red_name_npc()`；`red_name_npc()`（赤练 / 鬼针）找 220px 内的 `Wanderer`；均需 `HasLineOfSight`，取最近者 `SetAiTarget`。
- `ResolvePlayerAttack`：`e.pack_linked()` → `pool->hp = max(0, hp − dmg)`，日志 `player-attack-hit ... pool=cur/max` + `wolf-pack-hit pool=cur/max`；池 > 0 → 命中的那只 `PackBindHit`、同池全体 `ForceAggro`、常规顿帧 / 震屏 / 音效；池 = 0 → 同池所有联群成员 `ForceDead()`、`wolf-pack-down pack=<id> members=4`、击杀顿帧 + `enemy_die`、逐只 `kills_++` + 死亡爆散 + `HandleEnemyDeath(*m, true, log)`。普通敌人：`TakeHit` → 存活 / 击杀反馈 → `HandleEnemyDeath(e, true, log)`。
- `HandleEnemyDeath(victim, byPlayer, log, killerNpc)`：① 掉落：`spiritMax > 0` 时 `uniform[spiritMin, spiritMax]` 生成 `Drop`（`drop-spawn from=<id> amount=N`）；② 红名（仅 `byPlayer`）：`player_.race_def().canRedName && victim.def().playerLike && victim.race()==Race::Human && !player_.red_name()` → `BecomeRedName()` + toast「击杀同族 · 红名 300 秒」+ `redname-start 300s by=<id>`；③ 玩家经验：`XpForKill(victim.xp_pool(), player_.race(), &base)` → `AddXp` → `xp-gain target=<id> base=<b> +<g> total=<pool> level=<L>`，升级时 `level-up from=.. to=.. hp=.. atk=.. def=.. spd=.. mp=..` + toast「升级！LvN」；④ NPC 击杀（`killerNpc->def().playerLike`）：`XpForKill(..., killerNpc->race(), &base)` → `AddNpcXp` → `npc-kill killer=.. victim=.. base=.. +.. lv=..`，升级 `npc-levelup id=.. from=.. to=.. hp=.. atk=.. def=.. spd=..`。
- `ResolveEnemyAttack`：若攻击者 `ai_target_id_` 非空 → 结算到对应敌人（`InAttackArc` 判定，伤害用 `e.attack_mult()` 与目标 `stats().def`，`TakeHit`，`npc-attack attacker=.. target=.. dmg=.. crit=.. hp=../..[ KILL]`，目标死亡 → `HandleEnemyDeath(*t, false, log, &e)`，否则 `t->SetAiTarget(e.id())` 反击）；否则走玩家分支（伤害改用 `e.attack_mult()`）。
- `UpdateWolfPacks`：遍历 `packs_`（`hp > 0`），收集同池存活联群狼；若某只与其余所有联群成员距离都 > 160px → `carry = clamp(pool->hp, 1, perWolfHp)` → `DetachPack(carry)`、`pool->hp -= carry`、`memberCount--`、`wolf-detach id=.. carry=.. pool=../..`；若池被扣到 0 → 余下联群成员 `ForceDead()` + `wolf-pack-down ... reason=detach` + `HandleEnemyDeath(*m, false, log)`（不算玩家击杀、不给玩家经验）。每帧至多处理每池 1 只。
- `UpdateDrops`：`age += dt`；存活且距离 ≤ 70px 时以 420px/s 朝玩家吸附；距离 ≤ 16px 拾取：`spirit_ += amount`、`drop-collect item=spirit +N total=T`、移除。
- `EnterDeathScene(game, fromDebug)`：取 `DeathSummary{level, xp_pool, spirit_, kills_}`，`death-reset from-level=.. xp=.. spirit=.. kills=.. -> level=1 xp=0`，`PushScene(DeathScene(summary))`。

**HUD / 调试 / 诊断（M3）**：见 §7.4。`DrawWolfPoolHud` 顶部中央 `(640±138, 12)` 面板：标题「狼群 血池 cur / max」+ 240×8 红条，只在有「存活且 `pack_linked()` 的狼」所属池时显示。`PrintDiagnostics` 行在 M2 字段后追加：` lv=<L> race=<human|demon|beast> xp=<into>/<need> pool=<xpPool> mp=<cur>/<max> spirit=<N> red=<剩余秒> wolf_pool=<cur>/<max>`（无联群狼时 `wolf_pool=0/0`）。`world_text::kUiTexts` 新增：HUD 前缀、种族名（人族 / 妖族 / 兽族）、toast 文案、调试成长行与两行快捷键、`actor_text` 新敌人名与 `kRedNameTag`。

**地图更新（`gen_m1_map.py` → `m1_test_field.json`）**：`subtitle` = 「M3 众生之门 · 幽林与静水湖」；第 6 个出生点 `wolf_meadow`（狼群草甸 `(1392, 816)`）；`enemies` 11 项（x, y 为出生中心）：
`guard_1 guard (368,400) r20` · `imp_1 imp (1392,400) r40` · `imp_2 imp (1200,784) r56` · `bandit_1 bandit (1616,560) r36` · `wanderer_1 wanderer (944,976) r40` · `chilian chilian (1776,432) r30` · `guizhen guizhen (1776,592) r30` · `wolf_1..4 wolf (1296/1328, 816/848) r36 pack=wolfpack_1`。生成器原校验（3×3 可走、不压实心对象、不落演示走廊、距出生点 ≥ 48px）全部通过。

**M3 冒烟命令**（PowerShell；截图存 ASCII 临时目录再复制到 `docs/screenshots/`）

```powershell
$exe = "D:\ai\罗小黑战记\build\bin\zhongshengzhimen.exe"
# 标题（v0.4.0）
& $exe --smoke-test --frames 40 --screenshot C:\temp\m3_title.png
# 击杀 imp_1（+33 经验 / 掉 8 灵石）→ F7 经验+100 升 Lv3（池 133）
& $exe --smoke-test --start world --combat-log --frames 180 --screenshot C:\temp\m3_growth.png --script "2:DebugOverlay:press;4:DebugTeleport:press;14:Attack:press;34:Attack:press;54:Attack:press;74:Attack:press;94:Attack:press;114:Attack:press;160:DebugXp:press"
# F7 ×2 升 Lv3 → 传送狼群草甸 → 两次爪击（池 240→95/240，m3_wolf_pack.png）；再一段清空共享池全队同死（m3_wolf_down.png）
& $exe --smoke-test --start world --combat-log --frames 66 --screenshot C:\temp\m3_wolf_pack.png --script "2:DebugOverlay:press;4:DebugXp:press;6:DebugXp:press;8:DebugTeleport:press;10:DebugTeleport:press;12:DebugTeleport:press;14:DebugTeleport:press;16:DebugTeleport:press;18:MoveLeft:down;26:MoveLeft:up;28:Attack:press;48:Attack:press"
& $exe --smoke-test --start world --combat-log --frames 82 --screenshot C:\temp\m3_wolf_down.png --script "2:DebugOverlay:press;4:DebugXp:press;6:DebugXp:press;8:DebugTeleport:press;10:DebugTeleport:press;12:DebugTeleport:press;14:DebugTeleport:press;16:DebugTeleport:press;18:MoveLeft:down;26:MoveLeft:up;28:Attack:press;48:Attack:press;68:Attack:press"
# 人族：湖桥击杀踏青玩家 → 红名 300s（base=126 +138，升 Lv3）
& $exe --smoke-test --start world --race human --combat-log --frames 300 --screenshot C:\temp\m3_redname.png --script "2:DebugOverlay:press;4:DebugTeleport:press;6:DebugTeleport:press;10:MoveDown:down;20:MoveDown:up;22:MoveLeft:down;48:MoveLeft:up;55:Attack:press;75:Attack:press;95:Attack:press;115:Attack:press;135:Attack:press;155:Attack:press;175:Attack:press;195:Attack:press;215:Attack:press;235:Attack:press;255:Attack:press;275:Attack:press;295:Attack:press"
# 红名敌视：人族 F9 红名 → 湖桥 wanderer_1 索敌；F2×4 回出生点 → guard_1 索敌并命中 15
& $exe --smoke-test --start world --race human --combat-log --frames 220 --script "2:DebugOverlay:press;4:DebugTeleport:press;6:DebugTeleport:press;30:DebugRed:press;120:DebugTeleport:press;122:DebugTeleport:press;124:DebugTeleport:press;126:DebugTeleport:press"
# 交叉战斗：把 imp_2 引向踏青玩家 → wanderer_1 主动开打并击杀（npc-attack / npc-kill）
& $exe --smoke-test --start world --combat-log --frames 208 --screenshot C:\temp\m3_npc_fight.png --script "2:DebugOverlay:press;4:DebugTeleport:press;6:DebugTeleport:press;10:MoveUp:down;10:MoveRight:down;34:MoveUp:up;34:MoveRight:up;36:MoveLeft:down;82:MoveLeft:up"
# 死亡归零：击杀 imp → F7 升 Lv3 → F6×5 → 死亡结算（m3_death.png，期望 Lv3 / 133 / 8 / 1）
& $exe --smoke-test --start world --combat-log --frames 360 --screenshot C:\temp\m3_death.png --script "2:DebugOverlay:press;4:DebugTeleport:press;14:Attack:press;34:Attack:press;54:Attack:press;74:Attack:press;94:Attack:press;114:Attack:press;160:DebugXp:press;190:DebugHurt:press;214:DebugHurt:press;238:DebugHurt:press;262:DebugHurt:press;286:DebugHurt:press"
# 红名 300 秒到期长测（约 5 分钟，第 18014 帧 redname-end）
& $exe --smoke-test --start world --race human --combat-log --frames 18150 --script "2:DebugOverlay:press;4:DebugTeleport:press;6:DebugTeleport:press;10:DebugRed:press;12:MoveDown:down;34:MoveDown:up;36:MoveLeft:down;136:MoveLeft:up"
```

**M3 已知限制**：① 红名的商店 / 传送点禁用、击杀提示与悬赏结算留 M5；② 鬼针的远程飞针为近战占位（Projectile 留 M5）；③ 玩家 NPC 的「主动打怪升级」链路（`npc-kill` / `AddNpcXp`）已验证，但 `npc-levelup` 升级日志在现有地图 / 时限内较难自然触发（踏青玩家 Lv4 需 190 经验 ≈ 击杀 6 只小妖），逻辑与玩家升级共用同一公式；④ NPC 只做主动攻击、反击与互殴，不会拾取掉落、不会脱战回血基于 `provoked_` 保留记仇；⑤ 狼群共享池下每只狼被同一爪击扇形命中都会各扣一次池（4 狼同时被打时一次一段扣 4 份），属当前设计；⑥ 落单判定每帧每池最多脱 1 只，脱群狼恢复个体血量（≤60）且不再回到原狼群；⑦ 红名到期 / 进入 `Return` 的敌对单位按常规回城回血；⑧ HUD 顶部「狼群 血池」为全图级提示（联群狼存活即显示，不论距离镜头远近）。

### 9.11 M4 技术备注

**版本与工程**：`CMakeLists.txt` VERSION 0.5.0 并加入 `src/entity/Companion.cpp`；`Config.h` kVersion `0.5.0` / kStageTag `M4 小黑技能与队友`；`TitleScene` 底部 `v0.5.0 · M4 小黑技能与队友`；`PauseScene` 副标题 `众生之门 · M4 小黑技能与队友`；`Input` 新增 `Action::DebugAlly`（KEY_F10）；`tools/gen_sfx.py` 新增 5 个占位 WAV（teleport / domain / heal / ally_attack / skill，合成后 assets/sfx 共 15 个）；`tools/gen_m1_map.py` subtitle 改为「M4 众生之门 · 幽林与静水湖」（重跑生成 `m1_test_field.json`）。

**combat/Combat.h（M4 常量）**：`kMpRegenIdle=4 / kMpRegenOutOfCombat=8 / kOutOfCombatDelay=3 / kMpKillRestore=10`；`kTeleportMpCost=18 / kTeleportCooldown=4 / kTeleportRange=160 / kTeleportInvuln=0.20 / kTeleportBackStep=8 / kTeleportMinBackstep=24`；`kDomainMpCost=40 / kDomainCooldown=18 / kDomainRadius=180 / kDomainDuration=5 / kDomainTickInterval=0.5 / kDomainTickMult=0.3 / kDomainSlow=0.6 / kDomainSelfReduce=0.30`。

**combat/Effects**：新增 `AddBolt(from, to, color, width=3, life=0.16)` 光束（传送轨迹、小白 / 山新远程普攻、治愈光链）与 `AddRing(pos, radius, color, life=0.38)` 扩散光环（传送落地、领域展开 / 结束、治愈、缚藤、爆炸、起身）；成员 `bolts_ / rings_`，`Clear / Update / Draw` 同步维护，Draw 顺序：爪痕 → 光环 → 光束 → 粒子 → 数字。

**entity/Enemy（M4）**：新增 `ApplySlow(factor, duration)`（不叠加，取更强；重复施加只把剩余计时续到 ≥ 0.25s）、`ApplyStun(duration)`（`Update` 顶部递减 `stun_`，期间 `stateTime_ -= dt` 冻结 AI 与攻击动作计时，仅 `UpdateKnockback` 后提前 return，不移动不攻击）、`TakeDot(damage)`（不触发硬直 / 不打断状态，直接扣血，`Patrol / Return` 被打转 `Chase`，HP ≤0 进入 `Dead` 并触发 `EnemyEvent::Dead`）；getters `stunned / slowed / slow_factor / stun_left`；`Init` 重置 `slowFactor_ / slowTimer_ / stun_`；Patrol / Chase（含外部目标）/ Return 移动速度乘 `slow_factor()`（定身时直接不动）；`Draw` 加入减速青色脚底椭圆与定身头顶 3 个旋转黄点；`DrawDebug` 文案追加 ` 定身%.1fs` / ` 减速%.0f%%`。**修复**：`Return` 状态移除「`CanSeePlayer` → 重新仇恨」分支——原逻辑在「距出生点 > 脱战半径 260 但玩家仍在索敌半径内」时会陷入 Chase→Leash→Return→Aggro→Chase 的逐帧抖动；现在 `Return` 只走回出生点（`extOn` 外部目标除外），到达后进 `Patrol` 按常规索敌重新判定。

**entity/Player（M4）**：`PlayerEvent` 追加 `Teleport / TeleportBlocked / TeleportNoMp / DomainStart / DomainEnd / DomainNoMp`；新增 `Heal(amount) / RestoreMp(amount)（返回实际回复量）/ NotifyCombatAction()` 与 getters `teleport_cost / domain_cost / teleport_cooldown / domain_cooldown / domain_active / domain_time_left / domain_radius / out_of_combat / last_teleport_from / last_teleport_to / teleport_backtrack_px`。`Update` 开头：冷却 / 领域倒计时 / 脱战计时递减，灵力按 `outOfCombat_ > 0 ? 4 : 8` /s 回复（非 Dead）；领域倒计时归零 → 事件 `DomainEnd`、`domainActive_=false`。领域 L（任意存活态、未激活、冷却 ≤0）：`mp_ < domain_cost()` → `DomainNoMp`；否则扣灵力、`domainActive_=true`、`domainTime_=DomainDurationFor(lv)`、`domainRadius_=DomainRadiusFor(lv)`、`domainCooldown_=kDomainCooldown`、`DomainStart`。传送 K（仅 Idle / Run、冷却 ≤0）：`mp_ < teleport_cost()` → `TeleportNoMp`；否则匿名命名空间 `FindTeleportLanding(map, pos, facing, radius, land, backtrack)`：先试 160px，阻挡则沿 −facing 以 8px 步长从 152 回退到 24px 找首个未阻挡点（`land` = 落点，`backtrack` = 回退量），仍无 → 事件 `TeleportBlocked`（不改位置、不扣灵力、不进冷却）；成功 → 落位、清击退、扣灵力、冷却 `TeleportCooldownFor(lv)`、`GrantInvuln(0.2)`、清连段与攻击状态回 Idle、`MarkEvent(Teleport)`。`TakeHit` 把 `outOfCombat_` 置 3.0；死亡时清领域。`Reset / SetRace` 清空 M4 新状态。`DrawDebug` 增加 160px 传送落点圈与领域半径圈。

**entity/Companion（M4 新增）**：`CompanionKind { Xiaobai, Agen, Shanxin }`、`TeamCommand { Follow, Attack, Hold }`、`CompanionState { Alive, Downed }`；`CompanionDef kDefs` 见 §4.8；`Init(kind, map, pos, level)`、`SyncLevel(level)`（跟随玩家等级重算 HP / 攻 / 防并回满）、`Update(map, player, moveTarget, hasMoveTarget, dt, &byPlayer) -> bool`（返回本帧是否刚起身）、`TakeHit(dmg, dir, knock)`（Alive 且无敌 ≤0 才生效，扣血 + 击退 + 红闪，HP ≤0 → `EnterDowned()`）、`ForceDown()`（F10 调试：无视 HP 直接倒地）、`WarpTo(pos)`（F2 随玩家传送）、`Heal(amount)`、`StartBasicCooldown / StartSkillCooldown / BasicReady / SkillReady / basic_cooldown / skill_cooldown / down_timer`。`Update`：冷却递减；`Downed`：`assist = player.IsAlive() && Dist(pos, player.pos) <= 56`，`downTimer -= dt * (assist ? 4 : 1)`，归零 → `alive_=true`、`hp_=floor(maxHp×0.30)`、`GrantInvuln(1.0)`、`hitFlash_=0.12`、返回 true；`Alive` 且有移动目标：`aim = NextPathWaypoint(map, pos_, moveTarget, radius_)`（直线被挡时走网格 BFS 下一格绕行），朝 `aim` 走，距最终目标 >150px 时速度 ×1.35，`MoveCircle` 分轴滑动 + `UpdateKnockback`。`Draw`：程序化人形（小白 白粉双马尾发带 / 阿根 绿衣头顶叶 / 山新 橙色双丸子头），倒地压扁 + X 眼 + 眩晕点 + 旋转黄点，名字标签 `小白 Lv1` 或 `小白 倒地 3.2s`，血条 34×4；`DrawDebug` 画碰撞圈 + `存活/倒地 hp/max`。

**scene/WorldScene（M4 集成）**：新成员 `allies_ / teamCommand_ / domainTickTimer_ / domainWasActive_`。`OnEnter`：`SpawnEnemies` 后清空并按槽位（后 48~64px、侧 ±26px，`FindFreeSpotNear`）生成 3 名队友（默认 Lv1），`teamCommand_=Follow`、领域状态清零。`Update` 调试块新增 F10 `DebugDownAllies`；玩家事件后调 `HandleSkillEvents(log)`（消费 `Teleport / TeleportBlocked / TeleportNoMp / DomainStart / DomainEnd / DomainNoMp`：日志 `skill-teleport … / skill-teleport-blocked … / skill-teleport-nomp … / skill-domain … / skill-domain-nomp … / domain-end` + 特效 + 音效 + toast）；`Q` 循环指令 → toast + `team-command follow|attack|hold`；`ResolvePlayerAttack` 后 `UpdateDomain(dt, log)`（领域激活时对范围内 `DomainTargetable(e)` = 存活且 `hostility==Always || aggro` 的敌人 `ApplySlow(0.6, 0.25)`；展开首帧立即 `DomainTick`，之后累计 ≥0.5s 一跳：普通敌人 `TakeDot(ComputeDamage(atk, 0.3, 0, 1.5, def, rng, nullptr))` 日志 `domain-tick target=.. dmg=.. hp=../..[ KILL]`，死亡 `domain-kill` + `HandleEnemyDeath(e, true, log, nullptr)`（玩家击杀：计击杀 / 30% 经验 / 掉落 / 红名判定 / 回灵）；狼群直接 `pool->hp -= dmg` 日志 `domain-tick … pool=..`、`ForceAggro`，池 ≤0 → `domain-kill` + `KillWolfPack(pool, log, true, nullptr)`）；`KillWolfPack(pool, log, creditPlayer, reason)` 统一狼群全灭（非玩家击杀日志 `wolf-pack-down pack=.. members=N by=ally`，不计玩家击杀 / 经验）；`ResolvePlayerAttack` 命中后 `player_.NotifyCombatAction()`；`HandleEnemyDeath` 玩家击杀分支末尾 `RestoreMp(10)` → `mp-kill-restore +N mp=../..`；敌人攻击拆为 `ResolveEnemyAttackOnPlayer(e, log)`（领域内玩家受伤 ×0.7 向下取整 ≥1，日志末尾 ` domain=1`）与 `ResolveEnemyAttack`（玩家分支后遍历 `allies_` 扇形波及：`a.TakeHit(dmg, dir, knock×0.5)` → `ally-hurt ally=.. attacker=.. dmg=.. crit=.. hp=../..[/ DOWN]`，倒地 toast「队友倒地：X」+ `ally-down ally=..`）；`UpdateCompanions(dt, log)`：对每名队友选目标（进攻时：320px 内、有视线、最近的可攻击敌人；距玩家 >560px 放弃）→ `moveTarget = attackRange*0.82 内停 / 追敌 / 跟随槽位` → `a.Update(...)`，若返回起身 → toast「队友起身：X」+ `ally-revive ally=.. hp=../.. by=player|auto`；小白治愈（`SkillReady` 且玩家存活：240px 内血比例最低 <0.999 的存活队友或玩家，含小白自己，回 `floor(maxHp×0.15)`，`StartSkillCooldown(12)`，日志 `ally-heal healer=xiaobai target=.. +N hp=../.. cd=12`）；阿根缚藤（目标 ≤320px + 目标半径、`SkillReady`：`ApplyStun(1.5)`、`ComputeDamage(atk, 1.5, 0, 1.5, def, rng, nullptr)`、`AllyStrike(..., tag="bind")`，日志 `ally-skill ally=agen type=bind target=.. stun=1.5 cd=10`）；山新投掷（目标 ≤260px + 半径、`SkillReady`：以目标为中心收集 120px 内「Always 或已仇恨」存活敌人，逐一 `AllyStrike(..., 1.8×, tag="bomb")`，日志 `ally-skill ally=shanxin type=bomb center=.. hits=N cd=8`）；普攻（`BasicReady`、目标距离 ≤ 射程 + 目标半径：`AllyStrike(1.0×, tag="basic")`，阿根附 `ApplySlow(0.8, 1.0)`，小白 / 山新加光束特效）；`AllyStrike(a, target, dmg, crit, tag, log)`：狼群 `pool->hp -= dmg` 日志 `ally-hit ally=.. tag=.. target=.. dmg=.. crit=.. pool=../..`，>0 `ForceAggro`，否则 `KillWolfPack(pool, log, false, nullptr)`；普通 `t.TakeHit(dmg, dir, 0)` 日志 `ally-hit … hp=../..[ KILL]`，死 → 爆散 + 音效 + `ally-kill ally=.. victim=..` + `HandleEnemyDeath(t, false, log, nullptr)`（不给玩家 30% 经验 / 击杀 / 回灵 / 红名，掉落照常生成）；`SeparateBodies` 加入队友-敌人软推挤；`TeleportToSpawn`（F2）把队友 `WarpTo(AllySlot(i))` 随行。绘制：`DrawDomainFx()` 在 `DrawObjects` 之后（地面层青色半透明圆 + 外环 + 16 旋转刻度）；`DrawEntities` 把队友纳入 y 排序；`DrawDebugWorld` 画队友调试圈；`DrawAllyPanel()` 左上 214×96 队伍面板；`DrawSkillBar()` 右下两块 158×42 技能块（就绪 / 冷却 x.xs / 生效 x.xs + 3px 进度条）；`DrawDebugPanel` 13 行（新增技能行、队友行、快捷键第三行）；`PrintDiagnostics` 在 `wolf_pool=` 后追加 ` tp_cd=.. domain_cd=.. domain=.. out=.. team=.. allies=../.. ally_hp=hp,hp,hp ally_revive=.. ally_pos=(x,y),(x,y),(x,y)`，`mp` 改为 `%.1f/%.0f`。**字形**：`world_text::kUiTexts` 增补 `kAllyNameXiaobai / kAllyNameAgen / kAllyNameShanxin`（小白 / 阿根 / 山新）——队友名字由 `CompanionDef` 动态绘制，若不在 `kUiTexts` 中会显示为 `?`（冒烟截图 `m4_*.png` 已核对 7 张无缺字）。

**M4 冒烟命令**（PowerShell；截图存 ASCII 临时目录再复制到 `docs/screenshots/`）

```powershell
$exe = "D:\ai\罗小黑战记\build\bin\zhongshengzhimen.exe"
# 标题（v0.5.0）
& $exe --smoke-test --frames 60 --screenshot C:\temp\m4_title.png
# 传送回退：起点朝右 K，前方 160px 落岩石 → 回退 32px 落到 (592,400)
& $exe --smoke-test --start world --combat-log --frames 30 --script "5:Teleport:press"
# 穿岩传送 + 冷却 + 落地无敌 + 小白治愈
& $exe --smoke-test --start world --combat-log --frames 90 --script "0:MoveRight:down;34:MoveRight:up;36:Teleport:press;40:Teleport:press;46:DebugOverlay:press;48:DebugHurt:press;62:DebugHurt:press"
# 领域：teleport road_east → L（10 跳 / 减速 40% / 领域内减伤 domain=1 / 第 317 帧 domain-end）
& $exe --smoke-test --start world --combat-log --frames 420 --script "2:DebugOverlay:press;4:DebugTeleport:press;10:Domain:press"
# 进攻指令：三人同帧开技能击杀 imp_1（ally-hit / ally-skill / ally-kill，kills=0 xp=0）
& $exe --smoke-test --start world --combat-log --frames 30 --script "2:DebugOverlay:press;4:DebugTeleport:press;8:TeamCommand:press"
# 狼群草甸（F2×5）+ 进攻：ally-hit pool=.. → 第 279 帧 wolf-pack-down … by=ally
& $exe --smoke-test --start world --combat-log --frames 400 --script "2:DebugOverlay:press;4:DebugTeleport:press;6:DebugTeleport:press;8:DebugTeleport:press;10:DebugTeleport:press;12:DebugTeleport:press;14:TeamCommand:press"
# 队友倒地：玩家向左靠近山新 → 第 86 帧山新 by=player 起身（小白 / 阿根第 81 帧 by=player 起身）
& $exe --smoke-test --start world --combat-log --frames 130 --script "2:DebugOverlay:press;5:DebugAlly:press;10:MoveLeft:down;30:MoveLeft:up"
# 队友倒地自动起身：小白 / 阿根 1.25s（玩家在 56px 内），山新 5s（距 64px，第 305 帧 by=auto）
& $exe --smoke-test --start world --combat-log --frames 330 --script "2:DebugOverlay:press;5:DebugAlly:press"
# 穿岩后队友 BFS 绕行：走到 (598,400) K 穿岩到 (758,400)，队友绕过岩石到位
& $exe --smoke-test --start world --combat-log --frames 420 --script "0:MoveRight:down;45:MoveRight:up;50:Teleport:press"
# 兽族灵力不足：先 K 再 L → skill-domain-nomp；先 L 再 K → skill-teleport-nomp
& $exe --smoke-test --start world --race beast --frames 20 --combat-log --script "5:Teleport:press;8:Domain:press"
& $exe --smoke-test --start world --race beast --frames 20 --combat-log --script "5:Domain:press;8:Teleport:press"
# 贴左边界（74,400）面朝左 K → skill-teleport-blocked
& $exe --smoke-test --start world --frames 590 --combat-log --script "0:MoveLeft:down;300:MoveLeft:up;305:Teleport:press;560:Teleport:press"
# 玩家击杀回灵：兽族 L（−40 → 5.4）+ 爪击 + 领域跳伤击杀 imp_1 → mp-kill-restore +10 mp=22.3/45
& $exe --smoke-test --start world --race beast --frames 170 --combat-log --script "2:DebugOverlay:press;4:DebugTeleport:press;8:Domain:press;12:Attack:press;26:Attack:press;40:Attack:press;54:Attack:press"
# M1 行走回归：期望终点 (486.5, 1014.6)，队友一路跟随到玩家身后槽位
& $exe --smoke-test --start world --frames 460 --script "0:MoveRight:down;110:MoveDown:down;220:MoveRight:up;334:MoveDown:up;334:MoveLeft:down;436:MoveLeft:up"
```

**M4 已知限制**：① 队友普攻 / 技能只做即时判定 + 光束表现，没有独立弹道实体（Projectile 留 M5）；② 队友击杀不计玩家击杀、不给 30% 经验、不触发红名，也不回灵，但掉落的灵石照常落地并可被玩家吸附拾取；③ 队友不随玩家 K 传送位移，只随 F2 调试传送点切换（`WarpTo`）——平时靠 `NextPathWaypoint` 网格 BFS 绕障跟随；④ 小白「治愈」的候选含小白自己（按血量比例最低者选中），刚倒地起身后会先给自己回 15%；⑤ 领域减速 / 山新爆炸只作用于 `Hostility::Always` 或已起仇恨（`aggro_`）的敌人，不误伤中立 / 守卫；⑥ 队友与玩家之间不做身体推挤（只做队友-敌人软推挤），不会挡玩家路；⑦ 队友仅跟随玩家等级，不单独累计经验（`SyncLevel`）；⑧ 队友不参与 NPC 交叉战斗索敌，也不会主动攻击未仇恨的中立 / 守卫；⑨ 领域圆心跟随玩家、伤害结算按跳计时（切换领域不会保留剩余跳数）；⑩ 存档 / 小地图 / 队友面板按键提示留 M6。

### 9.12 M5 技术备注（v0.6.0 · 世界内容与主线）

**版本与工程**：`CMakeLists.txt` VERSION 0.6.0，新增源文件 `scene/DialogueScene.cpp`、`scene/ShopScene.cpp`、`scene/WorldSceneM5.cpp`、`system/Inventory.cpp`、`system/Quest.cpp`、`system/SaveSystem.cpp`、`system/Story.cpp`；`Config.h` kVersion `0.6.0` / kStageTag `M5 世界内容与主线`；`TitleScene.h` kFooter → `v0.6.0 · M5 世界内容与主线`（`OnEnter` 调 `world_respawn::Clear()`）；`PauseScene.h` kSubtitle → `众生之门 · M5 世界内容与主线`；`SceneTexts.cpp` `AllUiTexts` 追加 `ItemUiTexts() / QuestUiTexts() / story::StoryUiTexts()` 与对话固定文本；`Input` 新增 `Action::DebugMap`（KEY_F12）与 `Action::DebugStory`（KEY_P）；`Game.h LaunchOptions` 增 `startMap / startSpawn`，`--start ending` 直达 `EndingScene`；`main.cpp` 增 `--map ID`、`--spawn ID`。

**地图与对象（M5-1）**：`tools/gen_m5_maps.py` 生成 5 张 JSON（结构同 `m1_test_field`：`name / subtitle / width / height / tile_size(32) / layers{ground,decor,collision} / objects[] / spawns[] / enemies[]`，`collision 1=阻挡 0=可走`；生成时做 3×3 可走 + BFS 连通校验）：

| 地图 id | 名称 | 尺寸 | 出生点 | 敌人 | 对象 |
|---|---|---|---|---|---|
| `town` | 云栖镇 | 40×24 | 4（start / from_forest / from_wolfplain / portal） | 0 | 6 NPC（山新 / 小白 / 阿根 / 云栖镇长 / 守卫·阿青 / 守卫·阿石）、shop、noticeboard、savepoint、portal、2 door、3 sign |
| `forest` | 灵森林 | 60×36 | 6 | 14 | lost_deer、area(deer_exit / shanxin_spot)、portal、2 door、3 sign |
| `wolfplain` | 狼原 | 60×36 | 8 | 21（狼群 a/b/c = 4+5+6、野猪 ×4、玩家 ×2） | pickup(badge_shanxin)、area(wolf_alert)、portal、3 door、3 sign |
| `ruins` | 古遗迹 | 56×32 | 7 | 4（赤练 / 鬼针 / 遗迹守卫 ×2） | chest ×3（chest_key / chest_gold / chest_pill）、trialgate、portal、2 door、sign |
| `rift` | 裂隙台地 | 48×28 | 5 | 2 | altar、savepoint、portal、door、sign |

`kMapAssets` 表（`WorldSceneM5.cpp` 匿名命名空间）：`town / forest / wolfplain / ruins / rift / m1_test_field` → `assets/maps/<id>.json`；`m1_test_field` 以 `legacyMode_` 走 M4 旧行为（不启任务 / M5 剧情 / 调试 F12·P 忽略）。`kPortals` 表：`portal_town / portal_forest / portal_wolfplain / portal_ruins / portal_rift` → `map:portal`。`MapObject` 字段：`id / type / label / x / y（像素）/ w / h / solid / target / spirit`。

**system/Inventory（M5-3）**：`ItemId { RevivePill, SpiritPill, IronClaw, FeatherBoots, HeartMirror, EyeOfLevel, ThresholdKey, DemonKingToken, ShanxinBadge, Count }`；`ItemDef { id, idStr, name, type, desc, price, color }`：

| 物品 | idStr | 类型 | 价格（灵石） | 效果 |
|---|---|---|---|---|
| 回春丹 | revivepill | 消耗品 | 50 | `R` 回复 40% 最大生命 |
| 聚灵丹 | spiritpill | 消耗品 | 40 | `T` 回复 50 点灵力 |
| 铁爪 | ironclaw | 武器 | 200 | 攻击 +4（购入即装备） |
| 轻羽靴 | featherboots | 饰品 | 300 | 移动速度 +15（购入即装备） |
| 护心镜 | heartmirror | 饰品 | 250 | 防御 +3（购入即装备） |
| 等级之眼 | eyeoflevel | 关键道具 | — | 主线信物（`main_s0` 奖励） |
| 门槛钥匙 | thresholdkey | 关键道具 | — | 开启门槛试炼（`chest_key` 宝箱） |
| 妖王令 | demonkingtoken | 关键道具 | — | 主线信物（试炼通关发放） |
| 山新的徽章 | shanxinbadge | 任务道具 | — | `side_badge` 收集物（狼原高台） |

`Inventory`：`Clear / ClearOnDeath`（清消耗品 / 武器 / 饰品，保留 Key 与 Quest 类）/ `count / Has / Add / Remove / Acquire`（Acquire 自动装备最新武器或饰品）/ `bonusAttack / bonusDefense / bonusSpeed / equipped / total_items`；`WorldScene::SyncEquipment` → `player_.SetEquipBonus(atk, def, spd)`（`ApplyStats` 重新叠加，`equip=` 诊断可见）。

**system/Quest（M5-5）**：`QuestStatus { NotStarted, InProgress, ReadyToTurnIn, Completed }`（`autoComplete` 主线完成后直接进入下一段，支线需手动交付 → `ReadyToTurnIn`）；`ObjectiveType { TalkTo, ReachLevel, KillTarget, KillPack, CollectItem, ReachArea }`；`QuestDef { id, title, step, isMain, autoComplete, next, objectives[], rewardItem, rewardItemCount, rewardSpirit, turnIn }`；`QuestSystem` 接口 `Reset / Status / StartQuest / CompleteQuest / CurrentMain / side_in_progress / side_completed / ObjectiveProgress / NotifyTalk / NotifyKill / NotifyPack / NotifyArea / NotifyItem / TakeEvents / Serialize / Deserialize`。主线定义：

| 段 | 步骤文案 | 目标 | 备注 |
|---|---|---|---|
| `main_s0` | 与山新对话 | TalkTo `shanxin` ×1 | 完成奖励 等级之眼 ×1 + 三人入队（`team-formed allies=3`） |
| `main_s1` | 升到 3 级 | ReachLevel 3 | — |
| `main_s2` | 击退狼群（任意一群） | KillPack ×1 | 狼群共享血池清零时 `NotifyPack` + `pack-cleared` 日志 |
| `main_s3` | 升到 8 级 | ReachLevel 8 | — |
| `main_s4` | 讨伐红名玩家：赤练、鬼针 | KillTarget `chilian`、`guizhen` | 队友击杀同样计入（`OnEnemyKilledM5` credit 规则） |
| `main_s5` | 通关古遗迹「门槛试炼」 | KillTarget `ruinguard` ×1 | 试炼第 4 波遗迹守卫 |
| `main_s6` | 获得妖王令 | CollectItem `demonkingtoken` ×1 | `trial-clear` 发放（或 `P` 调试补发） |
| `main_s7` | 在妖王祭坛提交三件信物 | 等级之眼 + 门槛钥匙 + 妖王令 + ReachArea `altar_submit` | 祭坛 `E` 调查 → 对话 → `altar-submit`（缺口时 `altar-missing missing=..`）；提交后再调查祭坛触发围剿 |
| `main_s8` | 击败钧天 | KillTarget `juntian` ×1 | 死亡后祭坛可重开（`world_respawn` 清 `ambush_done`） |

支线：`side_deer` 走失的灵鹿（TalkTo `lost_deer` + ReachArea `deer_exit` → 告示牌交付，奖励 回春丹 ×3）；`side_chilian` 悬赏：赤练（KillTarget `chilian` → 告示牌交付，奖励 灵石 300）；`side_badge` 山新的徽章（CollectItem `shanxinbadge` → 回 `shanxin_spot` 交付，奖励 轻羽靴）。告示牌 `HandleBoard` 选项值：`side_deer` 10 / 11 / 12，`side_chilian` 20 / 21 / 22（未接=base 接取、可交付=base+1 交付、进行中=base+2 提示），`0` 离开。

**system/Story（M5-4）**：`DialogueLine { speaker, text, tone }`、`DialogueOption { text, value }`、`DialogueScript { title, lines, options }`、`DialogueResult { done, choice }`；`dialogue_tone { kSystem=0, kXiaohei=1, kXiaobai=2, kAgen=3, kShanxin=4, kNpc=5, kRed=6, kBoss=7, kWuxian=8 }`；`namespace story` 脚本工厂：`MakeShanxinIntro()`（序章 6 行）、`MakeXiaobaiShort() / MakeAgenShort() / MakeMayor() / MakeGuard(int which)`（镇内 NPC 对话）、`MakeWolfAlert()`、`MakeChilianTaunt() / MakeGuizhenTaunt()`、`MakeTrialStart()`、`MakeDeer() / MakeDeerExit()`、`MakeBadgeOffer() / MakeBadgeReturn()`、`MakeAltarMissing(missing) / MakeAltarIdle() / MakeAltarSubmit()`、`MakeAmbushDown()`、`MakeBossStart()`、`MakeRest() / MakePortalTitle()`、`StoryUiTexts()`（启动时注册全部静态剧情字形）。告示牌菜单、传送菜单等动态脚本在 `WorldSceneM5.cpp` 的 `HandleBoard / HandleInteract` 内以 `DialogueScript` 直接拼装。`DialogueScene`：`kCharsPerSec=42`、每行需两次 `Confirm/Interact`（先补全再推进）、选项 `MoveUp/MoveDown` + `Confirm/Interact`、对话结束回调 `onDone(choice)`；绘制 1000×202 底部面板、说话人色边名牌、92px 程序化头像（系统 / 小黑 / 人形，红名与 Boss 带斜眉）、选项高亮条；`PrintDiagnostics` → `scene=Dialogue line=i/n choosing=0/1 revealed=x/y options=n`。

**system/SaveSystem / WorldPersist**：`WorldPersist { spirit, kills, teamFormed, race, inventory, quests, defeated, openedChests, claimedPickups, unlockedPortals, flags, notifiedPacks }`（`defeated` 键 `map:id`）；`WriteQuickSave(persist, &path)` → `{exe 目录}/saves/quick.json`，结构：`version "0.6.0"`、`saved_at "quick"`、`race`、`spirit`、`kills`、`team_formed`、`inventory{ items{idStr:count}, weapon, accessory }`、`quests{ states[{id,status}], packs_cleared, talks, kills, areas }`、`world{ defeated, opened_chests, claimed_pickups, unlocked_portals, flags }`（集合以逗号拼接，计数以 `k=v` 逗号拼接；目前只写不读）；`world_respawn::Store / Take / Has / Clear`（`std::optional<WorldPersist>`）为进程内死亡继承。死亡流程：`EnterDeathScene` → `world_respawn::Store(CapturePersist())` → `DeathScene` → `Enter`（`ResetScene(WorldScene)`）→ `StartSession` 取 `world_respawn::Take` → 继承（`inv_.ClearOnDeath()` 清消耗品与装备；等级 / 经验 / 灵石归零；`flags_` 去 `ambush_done`；回 `town` 的 `portal` 出生点，`quests_.TakeEvents()` 丢弃历史事件；已组队则 `SpawnAlliesNear`；`session-start respawn=1`）。标题 `OnEnter` 与 `EndingScene` 返回标题时 `world_respawn::Clear()`。

**scene/ShopScene（M5-2）**：`ShopScene(Inventory&, int* spirit, shared_ptr<ShopResult>)`，货架 `RevivePill / SpiritPill / IronClaw / FeatherBoots / HeartMirror`；`W/S` 选择、`Confirm` 购买、`Pause / Interact` 离开；`TryBuy`：已装备 →「已装备该物品」、灵石不足 →「灵石不足」、否则扣灵石 + `inv_.Acquire` + `spent / purchases / lastItem / lastName` 累计 +「购买成功：X」；行内显示价格、类型、描述、`已装备 / 已拥有` 标签；`PrintDiagnostics` → `scene=Shop selected=n spirit=n spent=n purchases=n`；世界侧 `PollPendingOverlays` 收尾 `SyncEquipment()` + `shop-close spent=.. purchases=..` + toast。

**scene/EndingScene（M5-9）**：`stage_ = Beats → Credits → Done`；`ending_text::kBeats` 4 段（每段 2.9s 自动切段，`Confirm/Interact` 手动推进，`Pause` 跳过到 Done）；星空 + 光门 + 无限剪影（风衣 / 宽檐帽 / 手中绿光）；字幕 `kCredits` 18 行（标题 / 制作 / 登场角色 / 原作·同人声明 / 感谢游玩）以 62px/s 上滚，`endY < 120` 自动结束；Done 显示「众生之门 · 尾声 / 感谢游玩 / 结局字幕已播放完毕 · 主线「执行者考核·第三项」完成 / Enter 返回标题」，`Confirm / Pause / Interact` → `world_respawn::Clear()` + `ReplaceScene(TitleScene)`；`PrintDiagnostics` → `scene=Ending stage=Beats|Credits|Done beat=i/4 beat_t=.. t=..`。

**WorldScene M5 集成（scene/WorldSceneM5.cpp，约 1750 行）**：
- `StartSession`：清 M5 瞬时状态 → 选起始图（`--map` 或 `town`，未知回退 `town`；`m1_test_field` → legacy）→ 死亡继承（见上）→ 生成玩家 / 队友 / 载入字体兜底（`StoryUiTexts / QuestUiTexts / ItemUiTexts / world_text::kUiTexts / kPortals.label`）→ 新游戏在 `town` 时 `StartQuest("main_s0")` → `HandleQuestEvents` → `session-start` 日志。
- `LoadMapOnly / EnterMap(map, spawn, log)`：切换地图 JSON（不重置会话状态）、按 `spawn` 定位（空 = `player_start`）、`FindFreeSpotNear`、队友 `WarpTo(AllySlot)`、镜头 `SnapTo`、toast 地图名、`map-enter from=.. map=.. spawn=.. enemies=N`；`EnterMap` 在 `UpdateInteractions` 门触发（22px、0.5s 冷却）与传送阵回调中调用；`DebugCycleMap`（F12）按 `town→forest→wolfplain→ruins→rift→town` 循环。
- `UpdateInteractions`（每帧，`Update` 内在技能事件之后调用）：① 门（22px 自动）；② 取 66px 内最近可交互物（`npc / chest / pickup / deer / altar / shop / noticeboard / savepoint / portal / trialgate`，已开启 / 已拾取 / 已交付 / Boss 存活时祭坛等自动过滤）→ `interactTarget_` + `interactPrompt_`（「E 交互 …」气泡）→ `Interact` 按下 → `HandleInteract`。`HandleInteract` 分支：NPC（山新 序章对话 → `quests_.NotifyTalk("shanxin")`；镇长 / 守卫 / 村民 → `MakeNpcIdle` 对话）、shop → `OpenShop`、noticeboard → `HandleBoard`、savepoint → 回满 + 写 quick.json、portal → 未解锁则解锁，已解锁弹传送菜单、chest → 一次性物品 / 灵石、pickup → `badge_shanxin` 发 山新的徽章、deer → 开始护送（`deer_found` + `NotifyTalk("lost_deer")` + `MakeDeer` 对话）、trialgate → 无钥匙 `trial-denied reason=nokey`、有钥匙 `StartTrial`、altar → 提交 / 缺口提示 / 再次调查进入围剿、其他 → 通用对话。
- `UpdateStory`：区域触发（58px）：`shanxin_spot`（`side_badge` 未接且未提示 → `story shanxin-offer` + `MakeBadgeOffer` 接取；可交付 → `MakeBadgeReturn` 交付奖励）、`wolf_alert`（首次 `story wolf-alert` + `MakeWolfAlert`）、`deer_exit`（护送中 → `escort deer-delivered` + `NotifyArea("deer_exit")` + toast「灵鹿跟了上来 · 送往灵森林南出口」类提示 + `MakeDeerExit`）；`ruins` 红名嘲讽（赤练 / 鬼针 距玩家 ≤170px 且有视线、一次性 `taunt_chilian / taunt_guizhen`，冷却 3s，`story taunt npc=..`）；灵鹿跟随（后方 46/32px 槽位，210px/s，距离 >140px 直接跟随）。
- `UpdateQuests / HandleQuestEvents`：消费 `QuestSystem` 事件：`quest-start / quest-ready / quest-complete` 日志、toast（接取 / 可交付 / 完成）、发奖励（`item-gain` + `spirit-gain`、升级）、`main_s0` 完成时 `SpawnAlliesNear` + `team-formed allies=3`；`main_s7` 提交后提示；`main_s1 / s3` 达成等级由 `NotifyLevel` 推进（`Player` 升级后 `quests_.NotifyLevel(player_.level())`）；`main_s8` 完成由 Boss 死亡 `NotifyKill("juntian")` 驱动。
- 门槛试炼 `StartTrial / SpawnTrialWave / UpdateTrial`：`StartTrial` → `MakeTrialStart` 对话 → 波次延迟 0.45s：4 波 {小妖×3} / {野猪×2 + 强盗×1} / {小妖×2 + 强盗×2} / {遗迹守卫×1}（`trial_wave_id`，围绕 `trial_arena` 半径 64 / 100 环形出生，`ForceAggro`）；全灭 → 0.85s 后下一波（`trial-wave-clear` → `trial-wave`）；第 4 波清空 → `trial-clear` + `GrantItem(DemonKingToken)` + toast，`flags_["trial_cleared"]`（再交互提示已通关）；试炼期间敌人 id 以 `trial_` 开头不计入 `defeated_`。
- 终局 `BeginAmbushCutscene / BeginDomainBurst / UpdateCutscene / UpdateBoss / ApplyBossRawHit / OnEnemyKilledM5`：围剿：清场并冻结生成 `chixiao / mobai / qinglan / juntian`（rift 时把玩家与队友传送到 `arena` 中心 (784,464)）→ `Cutscene::Ambush` 1.3s → 对话 `MakeAmbushDown`（小白：小黑……快走……！）→ `BeginDomainBurst`：`bossFight_=true`、存活队友 `ForceDown`（强制倒地，`UpdateCompanions` 在 `bossFight_` 时直接 return，存档点也不复活队友）、领域全开特效 + toast、`ambush-burst killed=chixiao,mobai,qinglan` + `domain-full-open`、三人 `ForceDead`、钧天解冻 `ForceAggro` → `bossActive_=true, bossPhase_=1`、`bossSpecialTimer_=3.2, bossSwordTimer_=2.4`、`flags_["ambush_done"]` → `Cutscene::BossStart` 1.0s → 对话 `MakeBossStart`。Boss（`EnemyKind::Juntian` 人 Lv15 HP900 ATK42 DEF16 SPD185，经验池 10570）：阶段按 HP 比例 70% / 35% 切 1/2/3（`boss-phase phase=.. hp=..`；阶段 2 toast「钧天 · 第二阶段」+ 红环；阶段 3 toast + 金环 + `SetCooldownScale(0.77)` 攻速 ×1.30）；阶段 ≥2 每 4.8s（阶段 3 3.4s）随机（55%）冲锋斩（0.42s 朝玩家 520px/s，`boss-dash-start/end`，命中 1.3×）或剑气弹（阶段 2 1 发；阶段 3 三连 ±0.32rad，360px/s，0.8×，`boss-bolt-spawn n=..`）；阶段 3 每 4.2s 在玩家脚下布 3 个落剑圈（半径 64，0.75s 预警后 1.1× 结算，`boss-swords n=3`，未命中 `boss-sword-miss`）；`ApplyBossRawHit`：无敌 / 闪避 → 飘字「闪避」+ `boss-hit tag=.. dodged`，否则 `ComputeDamage(atk, mult, 0, 1.5, 玩家防御)`、领域内再 ×0.7、`player_.TakeHit(dmg, dir, 34)`，日志 `boss-hit tag=dash|bolt|sword dmg=.. crit=.. hp=../..[ domain=1][ KILL]`；Boss 死亡 → `OnEnemyKilledM5`：`bossDefeated_=true / bossActive_=false`、`boss-dead`、`quests_.NotifyKill("juntian")` → `main_s8` 完成 → `boss-defeated ending-in=2.2` 设 `endingTimer_=2.2` → 归零后 `ending-start` + `game.ReplaceScene(EndingScene)`。HUD：Boss 战 `DrawBossBar`（顶部 660×16 血条 + 70% / 35% 刻度 +「钧天 Lv15 · 第一阶段/第二阶段/第三阶段」+ `cur / max`），`bossActive_` 时隐藏右上操作提示行；`DrawHudM5` 追加地图名条 / 任务面板 / 交互提示 / toast / 信物与丹药行 / 受击方向红弧等；`DrawObjectsM5` 追加各交互物、灵鹿、传送阵光环、试炼石门、祭坛、落剑圈、剑气弹、Boss 领域圈等绘制。
- `HandleEnemyDeath` 末尾追加 `OnEnemyKilledM5`：`defeated_` 标记（`map:id`，`trial_` 除外）、`quests_.NotifyKill(kindId)`（玩家或队友击杀都计；NPC 互杀 `killerNpc != nullptr` 不计）、狼群清池 `NotifyPack` + `pack-cleared`、钧天特殊收尾。
- `WorldScene.cpp` 钩子：`OnEnter` → `LoadSounds()` + `StartSession(game)`；`SpawnEnemies` 跳过 `defeated_` 中 `map:id`；`Update` 顶部 `PollPendingOverlays` 命中即 `return`；调试块增 `F12 DebugMap / P DebugStory`（仅 `debug_` 且非 legacy）；`HandleSkillEvents` 后 `UpdateInteractions` + `R/T UseConsumableItem`（toast 满血 / 满灵 / 没有丹药 / 使用成功，日志 `item-use item=.. +N hp=.. left=..`）；`UpdateDrops` 后 `UpdateM5`；`ResolvePlayerAttack / DomainTargetable / UpdateCompanions` 目标选择跳过 `e.frozen()`（围剿演出冻结敌人）；`EnterDeathScene` 前 `world_respawn::Store(CapturePersist())`；`TeleportToSpawn` 设 `doorCooldown_=0.5f`；`DrawObjects` 末尾 `DrawObjectsM5()`；`DrawHud` 末尾 `DrawHudM5(game)`；`DrawDebugPanel` 15 行（新增 F12 / P 提示与「剧情」行）；`PrintDiagnostics` 追加 `spirit=.. equip=atk/def/spd red=.. … map_id= main= side_active= side_done= keys= team= portals= trial= trial_wave= boss_phase= cut= interact=`（`cut=1` 演出中、`interact=` 当前可交互物 id 或 `-`）。

**M5-1/8 实体扩展（entity/Enemy）**：`EnemyKind` 新增 `Rabbit`（灵森林小兔，中立）、`Deer`（灵鹿）、`Boar`（野猪）、`RuinGuard`（妖 Lv8 HP260 ATK24 DEF8 SPD170，经验池 1610 → 30% = 483，第 4 波试炼 Boss）、`Chixiao`（人 Lv12 420/30/12/180）、`Mobai`（人 Lv12 340/34/10/175）、`Qinglan`（人 Lv13 400/36/11/190）、`Juntian`（人 Lv15 900/42/16/185）、`RiftPatrol`（裂隙台地巡游玩家）；新增 `SetFrozen(bool) / frozen()`（冻结 AI 与动作计时，供围剿演出）、`SetCooldownScale(float) / cooldown_scale()`（攻击冷却缩放，阶段 3 用 0.77）、`ForceDead()`（演出秒杀 / 狼群全灭）、`ForceAggro()`；`Enemy::Init` 重置 `frozen_ / cooldownScale_`。

**死亡 / 继承与旗标**：`flags_` 使用的键：`deer_found / deer_delivered / shanxin_offer / wolf_alert_done / taunt_chilian / taunt_guizhen / trial_cleared / altar_submit 无需（任务事件）/ ambush_done`；`defeated_` 键 `map:id`（如 `ruins:chilian`、`rift:juntian`）；`openedChests_ / claimedPickups_` 键 `map:id`；`notifiedPacks_` 键 `map:packId`；`unlockedPortals_` 为传送阵 object id 集合。

**M5 冒烟命令**（PowerShell；截图先存 ASCII 临时目录再复制到 `docs/screenshots/`；注意 `press` 脉冲事件需隔 ≥3–4 帧，按住类用 `down/up` 成对）

```powershell
$exe = "D:\ai\罗小黑战记\build\bin\zhongshengzhimen.exe"
# 标题（v0.6.0）
& $exe --smoke-test --start title --frames 90 --screenshot C:\temp\m5_title.png
# 新游戏云栖镇（session-start quest=main_s0 + quest-start）
& $exe --smoke-test --start world --frames 90 --combat-log --screenshot C:\temp\m5_town_start.png
# 序章：走到山新 (22,10) 对话 → 6 行 → quest-complete main_s0 → team-formed allies=3 → main_s1
& $exe --smoke-test --start world --frames 240 --combat-log --script "5:MoveUp:down;23:MoveUp:up;26:MoveRight:down;44:MoveRight:up;46:Interact:press;50:Confirm:press;70:Confirm:press;90:Confirm:press;110:Confirm:press;130:Confirm:press;150:Confirm:press;170:Confirm:press;190:Confirm:press;210:Confirm:press;230:Confirm:press"
# 主线调试链 + 围剿 + Boss（F1 + P×8 → 对话 Confirm → 领域全开 → 钧天登场；再 P×4：phase2 → phase3 → boss-dead → ending-in=2.2）
& $exe --smoke-test --start world --frames 760 --combat-log --script "10:DebugOverlay:press;20:DebugStory:press;50:DebugStory:press;80:DebugStory:press;110:DebugStory:press;140:DebugStory:press;170:DebugStory:press;200:DebugStory:press;230:DebugStory:press;250:Confirm:press;300:Confirm:press;350:Confirm:press;400:Confirm:press;450:Confirm:press;520:DebugStory:press;560:DebugStory:press;600:DebugStory:press;640:DebugStory:press"
# 存档点（town (17,14)）：Interact → save-point ok=1 path=..\saves\quick.json
& $exe --smoke-test --start world --frames 90 --combat-log --script "5:MoveLeft:down;30:MoveLeft:up;33:MoveDown:down;50:MoveDown:up;55:Interact:press"
# 告示牌接支线：走到 (15,9) → E → Confirm ×3 → dialogue-done choice=10 → board-accept id=side_deer
& $exe --smoke-test --start world --frames 150 --combat-log --script "5:MoveLeft:down;49:MoveLeft:up;52:MoveUp:down;78:MoveUp:up;85:Interact:press;105:Confirm:press;110:Confirm:press;115:Confirm:press"
# 灵森林灵鹿护送（from_town → 鹿 → 南出口）：escort deer-found → deer-delivered（side_deer 进行中时 → quest-ready）
& $exe --smoke-test --start world --map forest --spawn from_town --frames 520 --combat-log --script "5:MoveRight:down;92:MoveRight:up;95:MoveDown:down;182:MoveDown:up;185:MoveLeft:down;194:MoveLeft:up;200:Interact:press;215:Confirm:press;220:Confirm:press;225:Confirm:press;230:Confirm:press;245:MoveRight:down;377:MoveRight:up;380:MoveDown:down;415:MoveDown:up;430:Confirm:press;435:Confirm:press;440:Confirm:press;445:Confirm:press"
# 遗迹宝箱 → 回城商店购买（chest_key +30 → chest_gold +120 → F12×2 回城 → 杂货铺买 回春丹×2 / 余额不足 / 聚灵丹 → spirit=10 spent=140 purchases=3）
& $exe --smoke-test --start world --map ruins --spawn chest_view --frames 262 --combat-log --screenshot C:\temp\m5_shop_buy.png --script "5:MoveLeft:down;14:MoveLeft:up;20:Interact:press;25:MoveRight:down;86:MoveRight:up;95:Interact:press;105:DebugOverlay:press;112:DebugMap:press;120:DebugMap:press;124:DebugOverlay:press;130:MoveRight:down;164:MoveRight:up;167:MoveDown:down;175:MoveDown:up;182:Interact:press;190:Confirm:press;196:MoveDown:press;202:Confirm:press;208:MoveDown:press;214:Confirm:press;220:MoveDown:press;226:Confirm:press;232:MoveDown:press;238:Confirm:press;244:MoveDown:press;250:Confirm:press"
# 门槛试炼 → 买铁爪验证装备加成（trial-clear + demonkingtoken → 铁爪 200 → equip=4/0/0）
& $exe --smoke-test --start world --map ruins --spawn chest_view --frames 1790 --combat-log --script "…（密钥/金币箱 → trial_gate → 四波连打 → F12×2 回城 → 商店第 3 项购入 → Pause 离开）"
# 结局画面；Confirm×4 → Credits → Confirm → Done → Confirm → 返回标题
& $exe --smoke-test --start ending --frames 120 --screenshot C:\temp\m5_ending.png
& $exe --smoke-test --start ending --frames 130 --script "10:Confirm:press;20:Confirm:press;30:Confirm:press;40:Confirm:press;60:Confirm:press;80:Confirm:press"
# 死亡归零 → 重登继承（DebugXp×2 → DebugStory → DebugDeath → Confirm：session-start respawn=1 quest=main_s2 team=1 lv=1）
& $exe --smoke-test --start world --frames 140 --combat-log --script "10:DebugOverlay:press;20:DebugXp:press;30:DebugXp:press;40:DebugStory:press;60:DebugDeath:press;80:Confirm:press"
# 狼原高台徽章拾取（badge_view → 右 18 帧 → 上 18 帧 → E）：pickup id=badge_shanxin → item-gain shanxinbadge
& $exe --smoke-test --start world --map wolfplain --spawn badge_view --frames 100 --combat-log --script "5:MoveRight:down;23:MoveRight:up;26:MoveUp:down;44:MoveUp:up;52:Interact:press"
# 灵森林山新徽章接取（shanxin_view 右移触发 shanxin_spot）：story shanxin-offer → side-accept id=side_badge
& $exe --smoke-test --start world --map forest --spawn shanxin_view --frames 60 --combat-log --script "5:MoveRight:down;7:MoveRight:up;15:Confirm:press;20:Confirm:press;25:Confirm:press;30:Confirm:press;35:Confirm:press"
# 古遗迹红名嘲讽（reds_view 右移）：story taunt npc=chilian
& $exe --smoke-test --start world --map ruins --spawn reds_view --frames 75 --combat-log --script "5:MoveRight:down;22:MoveRight:up;40:Confirm:press;45:Confirm:press;50:Confirm:press"
# legacy 回归：m1_test_field（session-start legacy=1 team=1 wolf_pool=240/240）
& $exe --smoke-test --start world --map m1_test_field --frames 60 --combat-log
```

**M5 已知限制**：① 存档仅「存档点写 quick.json」，尚无读档 / 3 槽位 UI（M6）；② 装备为单武器 + 单饰品槽，新购装备直接替换旧装备且不返还旧装备；③ 红名状态下商店 / 传送阵禁用未实现（留 M6/M7 调优），鬼针仍为近战占位；④ 对话无跳过已读 / 历史记录，无语音；⑤ 灵鹿护送离远会被拉回玩家身后（防卡死），护送期间灵鹿不参与战斗且不会被攻击；⑥ `side_chilian` 与「实机从头打到通关」的真人时长未在自动化冒烟中覆盖；⑦ 普通小怪（imp / bandit / boar）在 5 张新图中的敌人分布由 `gen_m5_maps.py` 固定，`RiftPatrol` 等新敌人与 Boss 技能数值为 M5 初版，待 M7 统一调参。

### 9.13 M6 技术备注（v0.7.0 · UI、存档与打磨）

**版本与工程**：`CMakeLists.txt` VERSION 0.7.0，新增源文件 `core/Settings.cpp`、`scene/LoadScene.cpp`、`scene/SettingsScene.cpp`；`Config.h` kVersion `0.7.0` / kStageTag `M6 UI、存档与打磨`；`TitleScene.h` kFooter → `v0.7.0 · M6 UI、存档与打磨`；`PauseScene.h` kSubtitle → `众生之门 · M6 UI、存档与打磨`；`WorldScene.h` kStage 同步；`SceneTexts::AllUiTexts` 追加 `settings_text::kUiTexts`、`load_text::kUiTexts`（保留 M5 四组）；`Input.cpp` 因 raylib 5.5 无 `KEY_0..KEY_9` 改用 `KEY_ZERO..KEY_NINE`；`SettingsScene.h` 补 `#include "core/Input.h"`。

**core/Settings（settings.json）**：单例 `Settings`，字段 `masterVolume / sfxVolume / musicVolume`（0–100，默认 80 / 85 / 60）、`fullscreen`（false）、`showMinimap`（true）、`bindings[Action]`（主 / 副两槽键码，`-1` / `-1000` = 未绑定）；`Load()` 读 `<exe>/settings.json`（缺失 / 损坏回退默认），`Save()` 写回；`SetMaster / SetSfx / SetMusic / SetFullscreen / SetMinimap / Rebind(action, code)`（重绑前清掉其它占用同一键码的槽位，实现冲突自动解除）；`InputMap::LoadDefaults / ApplyBindings / Key(action) / KeyLabel(action) / KeyDisplayName(code) / KeyFromName(name) / ActionFromName(name)`。`KeyLabel` 键码 → `W A S D / J K L Q E R T / Tab / Esc / Shift / 空格 / 方向键 / F1–F12 / 鼠标左键` 等中文显示名，未绑定 → 「未绑定」。`Game::Init` 顺序：`InitWindow(FLAG_WINDOW_RESIZABLE)` → `Settings::Load()` → `InputMap::LoadDefaults()` → `ApplyBindings()` → 逐个应用 `--rebind Action=Key`（`[settings] cli-rebind action=.. key=.. code=..`）→ `Assets::Init()` → `AdoptTexture(placeholder)` → `ApplyAudio()`（按主音量 × 音效 / 音乐设置 `SetSfxMaster / SetBgmMaster`）→ 非 smoke 时 `ApplyDisplay()`（全屏 / 窗口 1280×720）→ 预加载 `sfx.heal / dodge / teleport`。`Game::Tick`：`BeginTextureMode(1280×720 target_)` 画场景 → `BeginDrawing` 清黑边 → 按窗口大小等比 `DrawTexturePro` letterbox（`FLAG_WINDOW_RESIZABLE` 下不拉伸；截图仍按 1280×720 读回）。

**菜单与设置界面**：
- `TitleScene`：标题 + 4 项主菜单（开始游戏 / 读取存档 / 设置 / 退出游戏；基 y=494，步长 46；选中横条 + 光标；`W/S` 切换播 `sfx.dodge 0.2`，`Enter/Confirm` 播 `sfx.heal 0.4`），`OnEnter` 调 `PlayBgm("town", "bgm/town.wav")`；开始游戏 → `WorldScene`，读取存档 → `LoadScene` 覆盖层（回调选中的槽位后 `StartNewGame(slot)`），设置 → `SettingsScene` 覆盖层；诊断 `[smoke] scene=Title selected=%d`。
- `PauseScene`：4 项（继续游戏 / 设置 / 返回标题 / 退出游戏；面板 460×448），选设置 → `PushScene(SettingsScene)`；`Esc` 继续。
- `SettingsScene`（覆盖层）：主页面 7 行（主音量 / 音效音量 / 音乐音量 / 显示模式：窗口 1280×720 · 全屏 / 小地图：显示 · 隐藏 / 键位设置… / 返回）；`A/D` 或 `W/S` 调数值（音量步长 5，即时 `ApplyAudio` 并 `Save`），`Enter` 进入键位页；键位页列出 12 个动作（移动 4 + 攻击 / 传送 / 领域 / 闪避 / 交互 / 队友指令 / 暂停）的主副绑定与当前键名，`Enter` 进入捕获（「请按下新按键… Esc 取消」），按下的键经 `Settings::Rebind` 写入并清冲突，`R` 恢复默认键位，`Esc` 返回 / 关闭；诊断 `scene=Settings page=main|keys row=n master=.. sfx=.. music=.. fullscreen=.. minimap=.. capturing=.. keys=..`；关闭后 `Game` 再 `ApplyAudio / ApplyDisplay`。
- `LoadScene`（覆盖层）：3 张槽位卡片（y 从 200 起，高 118，间距 24），显示槽位号 / 地图名（`map_name`）/ Lv / 灵石 / 主线（id 或「暂无主线」/「主线已通关」）/ 支线数 / 游玩时长 / 存档时间 / 状态（正常 · 存档时间 · 时长 或 死亡归零后）；选中槽位绿框 + 跳动三角；`W/S` 选择、`Enter` 读档（`ReadSlot` → `persist.fromLoad=true; persist.activeSlot=selected_` → `world_respawn::Store` → `game.ResetScene(WorldScene)`，日志 `[load] slot=N ok=1 map=.. lv=..`）、`R` 两次确认删除（`[load] delete slot=N`）、`Esc` 返回；空槽提示「空槽位」；诊断 `scene=Load selected=n s0=normal|dead|empty|c... s1=.. s2=..`。

**存档系统（system/SaveSystem，3 槽位）**：`<exe>/saves/slot1.json ~ slot3.json`；结构：`version "0.7.0"`、`dead`、`saved_at`（`YYYY-MM-DD HH:MM:SS`）、`play_seconds`、`race`、`spirit`、`kills`、`team_formed`、`level`、`xp_pool`、`map{ id, name }`、`pos{ x, y }`（`-1` 表示无有效坐标 → 读死亡档时在 `portal` 出生）、`main_quest`、`side_done`、`inventory{ items, weapon, accessory }`、`quests{...}`、`world{...}`（M5 quick 结构沿用，仅 `quests/world` 字段序列化方式不变；M7 起 `version` 统一写 `kVersion` 0.8.0，并补入 `world.notified_packs`，写入改为临时文件 + 原子 `rename`，见 §9.14）；`SaveMeta { exists, dead, version, savedAt, mapId, mapName, level, spirit, playSeconds, mainQuestId, mainDone, sideDone }`。接口：`PeekSlot(i, &meta)`（只读 `dead / saved_at / map / ...`，损坏 / 缺失 `exists=false`）、`WriteSlot(i, persist, meta, &path)`（自动建 `saves/`）、`ReadSlot(i, &persist, &meta)`（还原 `playSeconds` 等全部字段）、`DeleteSlot(i)`、`FirstEmptySlot()`（-1 = 全满）。`WorldPersist` 新增 `level / xpPool / mapId / posX / posY / activeSlot / fromLoad / playSeconds`；`world_respawn::Store / Take / Has / Clear` 语义不变。
- 写档时机：① 存档点 `E`（回满玩家与队友；若 `activeSlot_ < 0` 取 `FirstEmptySlot()`，全满则选 `saved_at` 最旧的槽位；写 `CapturePersist()` 并 toast「存档完成 · 槽位 N」，日志 `save-point ok=1 slot=N path=..`）；② 死亡 `EnterDeathScene`（若 `activeSlot_ >= 0` 写 `dead=true` 的归零档：`level=1 / xpPool=0 / spirit=0 / inventory.ClearOnDeath() / pos=-1 / map=town 云栖镇`，日志 `death-save ok=.. slot=.. path=..`；`world_respawn::Store(p)` 供死亡后 `Enter` 重登继承）；`--new-slot N` 可预绑定槽位；未绑定槽位时死亡只走进程内继承、不落盘。
- 读档：`--load N`（CLI，`ReadSlot(N-1)` → `fromLoad=true / activeSlot` → `world_respawn::Store` → 起始 `world`，日志 `[load] slot=N ok=1 source=cli map=.. lv=..`）或标题 / 暂停 → 读取存档 → `LoadScene`。`StartSession` 中 `fromLoad`：恢复 `spirit_ / kills_ / playSeconds_ / startMap=p.mapId / 位置(p.posX,p.posY) / player_.RestoreProgress(p.xpPool)`（等级 / 经验池 / 属性 / HP / 灵力回满），无有效坐标（死亡档）走 `"portal"` 出生点；不启用新手引导（`tutorialStep_=6`）。`CapturePersist` 写全 `level / xpPool / mapId / posX / posY / activeSlot / playSeconds / fromLoad=false`。
- `DeathScene`：`DeathSummary` 加 `int savedSlot=-1`；底部文案 `savedSlot>=0` → 「归零已写入存档 · 槽位 N」，否则「尚未绑定存档槽位 · 本次归零不会落盘」；诊断追加 `saved-slot=%d`（0 = 未写档）。

**HUD：小地图与动态提示（WorldScene）**：
- 小地图（左下 x=16, y=300, 222×122 面板）：地图瓦片按 `MinimapTileColor(TileId)` 缩略（cell = `clamp(min(198/mw, 104/mh), 1.2, 8)`，中心对齐），叠加存档点 / 传送阵 / 宝箱 / 商店 / NPC 点位、仇恨敌人红点、队友青点、玩家白点 + 朝向；标题行「小地图」+ 右 `Tab`；`Tab`（`Action::QuestPanel`）切换 `Settings::SetMinimap`（写 `settings.json`），toast「小地图：显示 / 隐藏」，日志 `minimap=0|1`。小地图隐藏时本面板不画，新手引导气泡改在 y=300 处显示。
- 新手引导（左下 x=16, y=460, 222×88 面板，标题「新手引导 N/6」+ 气泡文本 `WrapTextLocal` 折行）：严格顺序 6 步——① 移动（距起点 > 56px 且移动键触发）② 与山新对话（`TalkTo shanxin`）③ 攻击（攻击键按下）④ 闪避（闪避事件）⑤ 传送（传送技能事件）⑥ 领域（领域开始事件）；每步推进日志 `[combat] f=.. tutorial step=N/6`，第 6 步完成 toast「新手引导完成 · 开始你的众生之门之旅」并关闭；`StartTutorial` 仅在 `!legacy && !respawned && startMap=="town" && 无 --spawn 指定 && 非读档` 时启用；读档 / 死亡继承 / 其它地图 `tutorialStep_=6`（`tutorial=6`）。
- 动态键名：`WorldScene.h` 原 `kHint / kSkillKeyK / kSkillKeyL` 删除，改为 `kHintMove / kHintAttack / kHintTeleport / kHintDomain / kHintCommand / kHintInteract / kHintHeal / kHintMp / kHintDodge / kHintMinimap / kHintPause / kHintDebug` 模板（`%s` 填 `KeyLabel`）；`DrawHud` 右上操作提示由 4 个移动键 + 攻击 / 传送 / 领域 / 闪避 / 队友指令 / 交互 / 任务面板 / 暂停 +「F1 调试」动态拼接（不含丹药，丹药在任务面板右侧常驻）；技能条 `DrawSkillBar` 键名用 `KeyLabel(action)`，图标优先 `art.icons`（30×30，idx=9 传送 / 10 领域）文本右移；交互气泡前缀改 `KeyDisplayName(InputMap::Key(Interact)) + " "`，`WorldScene.h` 交互常量去掉前导「E 」。
- `PrintDiagnostics` 末尾追加 `minimap=%d tutorial=%d slot=%d play=%d bgm=%s`：`minimap` 0/1（设置），`tutorial` 当前步骤 0–6（完成 = 6），`slot` 绑定槽位 1–3（无则 0），`play` 本局游玩秒数，`bgm` 当前曲目 id（`town / explore / boss / -`）。`playSeconds_` 每帧累计（非暂停 / 非覆盖层时累加 dt，整秒写日志用）。

**音频（core/Assets + 切歌）**：`tools/gen_music.py`（纯标准库，22050Hz 16bit 单声道 WAV，方波 / 三角 / 噪声 + ADSR + 简易和弦进行，首尾做 30ms 淡入淡出以利循环）：`town.wav`（C 大调五声音阶民谣 22.86s）、`explore.wav`（D 小调行进 25.00s）、`boss.wav`（E 小调紧张鼓点 20.87s）。`Assets`：`PlayBgm(id, relPath)` 首次按需 `LoadWave → LoadSound`，同 `id` 正在播放不重启，否则 `StopSound` 上一切再 `PlaySound` 并标 `bgmLoop=true`，日志 `[bgm] play <id>`；`UpdateBgm()` 每帧检查 `IsSoundPlaying`，播完自动 `Seek(0) + Play`；`ApplyAudio()` 设置 `SetSoundVolume`（按 `sfxMaster` / `bgmMaster` 乘到每个已加载 Sound 的 `kSfxBaseVolume` / `kBgmBaseVolume`）；`StopBgm()` 停并清 id。切歌 `WorldScene::UpdateBgm`：`bossActive_ && bossFight_` → `boss`；`mapId_=="town"` → `town`；其它（`forest / wolfplain / ruins / rift / m1_test_field`）→ `explore`；`StartSession` 末尾与 `Update` 末尾调用（切图 / 进入 Boss 战当帧生效）。`TitleScene::OnEnter` 与 `EndingScene::OnEnter` 播 `town`。界面音效：标题 / 暂停 / 读档 / 设置光标移动 `dodge 0.2`、确认 `heal 0.4`、返回 / 删除 / 取消 `teleport 0.3`。

**美术（tools/gen_art.py，PIL）**：
- `tileset.png` 256×64（16 个 16×16 瓦片放大 4× → 64×64 单元，按 `TileId` 顺序 0–15：草地 / 深草 / 土路 / 石板 / 水面 / 树 / 岩石 / 灌木 / 栅栏 / 石墙 / 花地 / 木桥 / 沙地 / 遗迹砖 / 石阶 / 密林）；`WorldScene::OnEnter` 优先 `LoadTexture("art.tileset", "art/tileset.png")` 传入 `TileMap` / `Tileset` 替换 `tileset.placeholder`，失败回退占位图集。
- `hero_xiaohei.png / hero_xiaobai.png / hero_agen.png / hero_shanxin.png`：432×192（9 列 × 4 行，每格 48×48）：行 = 朝向（0 下 / 1 左 / 2 右 / 3 上），列 = 待机 0–1、行走 2–5、攻击 6–8（小黑前爪挥击；其余角色也生成攻击列供通用取帧）。`Player::Draw` 取帧：列 = 待机 `stateTime*2%2` / 奔跑 `2+int(anim_.Normalized()*4)%4` / 攻击 `6+clamp(attackStage-1,0,2)` / 闪避 3 / 受击·死亡 1；缩放 1.15、脚底对齐 `dp.y+9-42*scale`、死亡旋转 75°；受击闪白、受击抖动、闪避残影、红名名字等逻辑保留；`art.hero_xiaohei` 缺失时回退原程序化绘制。`Companion::Draw` 按角色用 `art.hero_xiaobai / agen / shanxin`（倒地列 1 旋转 75° alpha 0.78；移动 `2+int(animTime_*7)%4`、待机 `int(animTime_*1.6)%2`，scale 1.08），名字 / 血条 / 眩晕圈 / 治疗与技能特效保留。
- `icons.png` 192×64（12 个 32×32 图标放大：0–8 物品按 `ItemId` 顺序回春丹 / 聚灵丹 / 铁爪 / 轻羽靴 / 护心镜 / 等级之眼 / 门槛钥匙 / 妖王令 / 山新的徽章；9 传送、10 领域、11 爪击）；`ShopScene` 货架圆点替换为 `art.icons` 对应 40×40 图标；`DrawSkillBar` 用 9 / 10。

**M6 冒烟命令**（PowerShell；截图先存 ASCII 临时目录再复制到 `docs/screenshots/`）：
```powershell
$exe = "D:\ai\罗小黑战记\build\bin\zhongshengzhimen.exe"
# 标题主菜单（4 项 + 页脚 v0.7.0 + [bgm] play town）
& $exe --smoke-test --start title --frames 90 --screenshot C:\temp\m6_title.png
# 新游戏云栖镇（瓦片 / 精灵 / 小地图 / 引导 1/6）
& $exe --smoke-test --start world --frames 30 --screenshot C:\temp\m6_town_start.png
# 新手引导 6 步：右 20 帧、上 18 帧 → E 对话 → Confirm×N → Attack / Dodge / Teleport / Domain
& $exe --smoke-test --start world --frames 280 --combat-log --script "5:MoveRight:down;25:MoveRight:up;28:MoveUp:down;46:MoveUp:up;50:Interact:press;52:Confirm:press;55:Confirm:press;58:Confirm:press;61:Confirm:press;64:Confirm:press;67:Confirm:press;70:Confirm:press;73:Confirm:press;76:Confirm:press;79:Confirm:press;82:Confirm:press;85:Confirm:press;88:Confirm:press;91:Confirm:press;94:Confirm:press;97:Confirm:press;100:Confirm:press;103:Confirm:press;106:Confirm:press;109:Confirm:press;112:Confirm:press;115:Confirm:press;118:Confirm:press;121:Confirm:press;160:Attack:press;180:Dodge:press;200:Teleport:press;230:Domain:press"
# 存档点写档 slot1 + --load 1 读档
& $exe --smoke-test --start world --new-slot 1 --frames 70 --combat-log --script "5:MoveLeft:down;34:MoveLeft:up;36:MoveDown:down;55:MoveDown:up;62:Interact:press"
& $exe --smoke-test --start world --load 1 --frames 30 --combat-log
# F1 + F4 调试死亡 → death-save slot=1 / scene=Death saved-slot=0
& $exe --smoke-test --start world --new-slot 1 --frames 60 --combat-log --script "10:Interact:press;15:DebugOverlay:press;25:DebugDeath:press"
# 标题 → 读取存档 → 选槽位 1 → 进入世界
& $exe --smoke-test --start title --frames 80 --combat-log --script "10:MoveDown:press;16:Confirm:press;30:Confirm:press"
# 设置 / 键位页 / 暂停 → 设置 → 返回
& $exe --smoke-test --start settings --frames 40 --screenshot C:\temp\m6_settings.png
& $exe --smoke-test --start settings --frames 50 --script "10:MoveDown:press;12:MoveDown:press;14:MoveDown:press;16:MoveDown:press;18:MoveDown:press;20:Confirm:press"
& $exe --smoke-test --start world --frames 60 --combat-log --script "10:Pause:press;20:MoveDown:press;26:Confirm:press;34:Pause:press"
# CLI 重绑定 + 灵森林 explore BGM
& $exe --smoke-test --start world --frames 30 --rebind Attack=K --screenshot C:\temp\m6_rebind.png
& $exe --smoke-test --start world --map forest --frames 30 --combat-log --screenshot C:\temp\m6_forest.png
```

**M6 已知限制**：① 精灵帧只有 4 行 × 9 列的基础动作（无独立受击 / 闪避 / 死亡列，复用待机列加程序化旋转 / 闪烁 / 残影）；敌人（小妖 / 野猪 / 狼 / 各 Boss 等）仍为程序化图形未替换；`tileset.png` 为 16 种基础瓦片，地图 `decor` 层的程序化点缀仍按原样叠加；② BGM 为纯代码合成的简单旋律循环（无独立音乐文件替换接口暴露给玩家）；③ 新游戏若从未在存档点存档且未指定 `--new-slot`，死亡归零只做进程内继承、不写盘；④ `quick.json` 为 M5 遗留文件，M6 不读取也不迁移；⑤ 设置里全屏切换在冒烟模式跳过（`ApplyDisplay` 仅非 smoke）；⑥ 键位重绑定只支持键盘按键（不含鼠标左键 / 手柄）；⑦ 音频设备缺失时 raylib 静默失败，`[bgm] play` 日志仍会打印。

### 9.14 M7 技术备注（v0.8.0 · 测试与发布）

**版本**：`CMakeLists.txt` VERSION 0.8.0（`Config.h` kVersion `0.8.0` / kStageTag `M7 测试与发布`），`TitleScene` 页脚 / `PauseScene` 副标题 / `WorldScene` 版本标记、Settings 与 SaveSystem 写盘版本统一取 `kVersion`。

**构建与测试（M7-1）**：`CMakeLists.txt` 拆出 `zsm_game` 静态库（除 `src/main.cpp` 外的 35 个源文件，PUBLIC 包含 `src`、SYSTEM 包含 `third_party`，PUBLIC 链接 `raylib`，MinGW 下 `-Wall -Wextra -Wpedantic`）；`zhongshengzhimen` 与 `zsm_tests`（`tests/test_main.cpp`）都只包含 `main` / 链接 `zsm_game`；`include(CTest)` + `add_test(NAME zsm_tests COMMAND $<TARGET_FILE:zsm_tests>)`。`tests/test_main.cpp` 不引入第三方测试框架，自带 `CHECK / CHECK_EQ / CHECK_NEAR` 轻量宏，结尾输出 `=== N checks, M failed ===`；7 组：Progression / Combat / DeathReset / RedName / OutOfCombatRegen / WolfPackPool / SaveSystem（SaveSystem 组用 `slot3` 作草稿槽，测试前备份原文、结束时原样还原；覆盖空槽、写入 / 预览 / 读取全字段（含 `world.notified_packs`）、死亡档、损坏非 JSON / 截断 JSON / `{}` / `DeleteSlot` 幂等 / `FirstEmptySlot` / `FormatPlayTime` / `NowTimestamp`）。运行：`ctest --test-dir build --output-on-failure`（约 0.3s，当前 **316 checks 通过**）。

**平衡调优（M7-2）**：`src/combat/Combat.h` 新增 `kHpRegenOutOfCombatPct = 0.015f`；`Player::Update` 在 `outOfCombat_ <= 0` 且存活时每秒回复 `maxHp × 1.5%`（`Heal`，不越过上限）。其余经验 / 攻防 / 价格 / Boss 数值未改动。`tools/balance_report.py` 解析 `Enemy.cpp` 的 `kDefs` 与 `assets/maps/*.json`，生成 `docs/BALANCE.md`（经验曲线、16 种敌人数值与 30% 经验表、五图经验总量 7440 → Lv13、主线门槛测算、调整记录）。

**稳定性（M7-3）**：① `SaveSystem::WriteSlot` 先写 `slotN.json.tmp` 再 `fs::rename` 原子替换（失败清理 tmp）；`ReadSlot` 兼容旧档缺失的 `world.notified_packs`（缺省空集）——该字段为 M6 遗留未序列化 bug，由 M7 单元测试发现并修复。② `SaveSystem` / `Settings` 写入的 `version` 统一取 `kVersion`（0.8.0）。③ `Game::Init/Tick` 冒烟模式不启用 `FLAG_VSYNC_HINT` 并 `SetTargetFPS(0)`，长时冒烟 3600 帧约 6s（此前启用 VSync 约 1 分钟）。④ 已验证：title 7200 帧、town 行走脚本 10800 帧、forest 7200 帧、wolfplain 7200 帧（玩家 AFK 被击杀 → DeathScene，无崩溃）；`slot3.json` 写入非法 / 截断 JSON 时读档菜单显示 `s2=corrupt`、`--load 3` 回退标题（`ok=0`）；`{}` 按默认值读档；`settings.json` 损坏时打印 `[settings] bad settings.json ... (using defaults)` 并使用默认值 80 / 85 / 60。⑤ 冒烟回归 A–L 全过（title、引导 6 步、存档点 slot1、`--load 1`、死亡写档、标题→读档、暂停→设置、`--rebind Attack=K`、forest BGM、legacy 测试场、Boss 调试链到 `ending-start`、`--start ending`）。

**发布包（M7-4）**：`build.bat` 串起 configure → build → `ctest --output-on-failure` → `python tools\package.py --check`（参数 `--no-test` / `--no-package` 可跳过测试 / 打包）；`tools/package.py`（纯标准库）从 `CMakeLists.txt` 读取版本，生成 `dist/zhongshengzhimen-v{ver}-win64.zip`，顶层目录 `zhongshengzhimen-v{ver}-win64/` 含 `zhongshengzhimen.exe`、`assets/`（fonts / art / bgm / sfx / maps）与 `README.md`，拒绝 `saves/`、`settings.json`、`quick.json`、`zsm_tests.exe`、`*.tmp`，`--check` 校验必要文件 / 禁止项 / CRC。`CMakeLists.txt` 对 MinGW 可执行文件加 `-static -static-libgcc -static-libstdc++`，`objdump` 确认只依赖系统 DLL（无 `libstdc++-6.dll` / `libgcc_s_seh-1.dll`）；v0.8.0 包 36 个条目，原始 39.53MB，zip 20.67MB；解压到临时目录并在仅含系统目录的 `PATH` 下跑 title / town 冒烟 exit=0。截图：`docs/screenshots/m7_title.png`、`m7_load_corrupt.png`。

**M7 已知限制**：① 单元测试只覆盖纯逻辑模块（Progression / Combat / Inventory / Enemy 狼群 / SaveSystem），不覆盖渲染、音频、输入与 WorldScene 完整流程（由冒烟脚本回归覆盖）；② 实机 30–60 分钟从头手打到通关仍未由真人完整计时验证，`side_chilian` 完整击杀交付闭环仍只走部分自动化路径；③ 冒烟模式禁用 VSync，不代表正常窗口帧率表现；④ `build.bat` 打包步骤依赖 PATH 中有 `python`（缺失时跳过打包并提示，不失败）；⑤ 仍无 GitHub Actions CI，构建与测试需本地执行。

### 9.15 M8 技术备注（v0.9.0 · 优化与扩展）

**版本**：`CMakeLists.txt` VERSION 0.9.0；`Config.h` kVersion `0.9.0` / kStageTag `M8 优化与扩展`；标题页脚 / 暂停副标题 / HUD 版本标记同步。存档与设置仍写 `kVersion`，旧档（`0.8.0` 及更早）读取逻辑不变。

**资源与音频（M8-2）**：`tools/convert_bgm_ogg.py` 读取 `assets/bgm/*.wav`，用 `soundfile` 以 Vorbis 子类型写出 `.ogg`（默认删除 WAV，`--keep-wav` 保留）；仓库内 `town.ogg` 71KB / `explore.ogg` 89KB / `boss.ogg` 109KB。`Assets::PlayBgm(id, relPath)` 首次调用时 `ReadFileBytes` 进内存缓冲 `bgmBytes_`，`LoadMusicStreamFromMemory(".ogg", ...)` → `SetMusicLooping(true)` → `PlayMusicStream`；`Assets::UpdateBgm()` 每帧 `UpdateMusicStream`（已停止则重播）、`SetMusicVolume` 按主音量 × 音乐音量缩放；`Shutdown` 先 `StopBgm`（`UnloadMusicStream` + 清缓冲）。使用内存流而非路径流，是为了继续兼容中文路径（raylib 内部 `fopen` 不支持宽字符路径）。

**渲染缓存（M8-3）**：`TileMap::EnsureLayerCache(Texture2D)` 在 `LoadRenderTexture(width*tile_size, height*tile_size)` 中一次性画完全图 ground（`DrawTextureRec` 逐格）+ decor（程序化 `DrawDecor`），`SetTextureFilter(TEXTURE_FILTER_POINT)`；`TileMap::Draw` 在缓存与当前 tileset id / 尺寸匹配时直接 `DrawTextureRec` 整图一次（GPU 裁剪），否则走原逐格回退；`Load` 开头与析构函数调用 `ReleaseLayerCache`（`UnloadRenderTexture`），`TileMap` 禁止拷贝。`WorldScene::EnsureMinimapCache` 以 `mapId_` + 尺寸为 key 烘焙小地图底图（颜色表 `MinimapTileColor` 与原实现一致），`DrawMinimap` 命中缓存时 1 次 `DrawTextureRec` + 动态点位（物件 / 仇恨敌人 / 队友 / 玩家），未命中时回退逐格。**关键约束**：缓存烘焙统一在 `WorldScene::Update` 开头 `EnsureRenderCaches()` 执行；`Game::Tick` 在 `scenes_.Draw` 外层已 `BeginTextureMode(target_)`，raylib 的 `EndTextureMode` 会绑定回默认 FBO，若在 Draw 内嵌套烘焙会破坏主 RenderTarget，因此禁止在 Draw 路径创建 RenderTexture，只保留纯绘制回退。

**WorldScene 拆分（M8-4）**：`WorldScene.cpp`（~1600 行）负责 OnEnter/OnExit、Update、输入、BGM、教程、死亡、技能事件、领域、队友与世界绘制（Draw/Objects/DomainFx/Entities/DebugWorld/PrintDiagnostics）；`WorldSceneHud.cpp` 负责渲染缓存生命周期 + HUD（狼群血池、Hud、玩家状态、队友面板、小地图、教程气泡、技能条、调试面板、受伤暗角、toast）；`WorldSceneM5.cpp`（~1480 行）保留 M5 逻辑；`WorldSceneM5Draw.cpp` 负责 `DrawObjectsM5`（NPC / 商店 / 存档点 / 传送阵 / 宝箱 / 祭坛 / 试炼门 / 灵鹿 / Boss 落剑与剑气）与 `DrawHudM5`（任务追踪、交互提示、Boss 血条、演出黑边）。各 cpp 匿名命名空间内保留各自需要的调色板与辅助函数（`Alpha` / `DrawPanel` / `KeyLabel` / `WrapTextLines` / `DrawDeerAt` 等），不新增头文件依赖。

**敌人数值表 JSON（M8-6）**：`assets/data/enemies.json` 结构 `{version, enemies:[{id,name,race,hostility,red_name,player_like,level,stats{hp,atk,def,speed,crit,crit_mult},radius,aggro,leash,trigger,range,arc,mult,hit_time,duration,cooldown,knock,patrol_scale,xp_pool,spirit_min,spirit_max,per_wolf_hp,skittish}]}`。`Enemy.cpp` 的 `Defs()` 单例首次调用时先复制内置 `kDefs` 作为回退，再 `Assets::LoadJson("data/enemies", "data/enemies.json")`；`BuildFromJson` 逐字段严格校验（缺失 / 类型不符抛异常；`race` 取 demon/human/beast，`hostility` 取 always/neutral/only_red；必须恰好覆盖 16 种 `EnemyKind` 位图 `0xFFFF`），成功则替换 `active` 并打印 `[enemies] loaded 16 defs from data/enemies.json`，失败打印 `[enemies] ... using builtin table`。`EnemyDef.kindId` 指向 `unique_ptr<std::string>` 的 `c_str()`、`name` 为指向同批稳定堆字符串的 `string_view`。`EnemyDefsFromJson()` 暴露加载结果；`EnemyDefByKind / EnemyKindFromId` 遍历 `Defs().active`。`tools/balance_report.py` 直接读取该 JSON，无需再解析 C++ 源码。修改数值流程：编辑 `assets/data/enemies.json` → 运行 `python tools/balance_report.py` 更新 `docs/BALANCE.md`；不要求重新编译（资源由 POST_BUILD 复制）。

**等级之眼（M8-1）**：`Enemy::Draw(bool showLevel = false)` 名牌 `label = showLevel ? name + " Lv" + level : name`；`WorldScene::DrawEntities()` 传入 `inv_.has_eye()`；名牌使用字体图集已注册的「Lv」与数字字形。未持有等级之眼时所有敌人（含 Boss）只显示名字。

**手柄（M8-7）**：`core/Input.cpp` 内 `kPadButtons[]` 定义 Xbox 布局按钮映射（十字键与 A/X/B/Y/RB/LB/RT/LT/Select/Start），左摇杆在 `PadDown`（移动）与 `MoveAxis`（模拟量，叠加键盘后归一化，死区 0.28）中读取；`RealDown / RealPressed / RealReleased` 同时检查键盘 / 鼠标绑定与当前第一个已连接手柄（`ActivePad()` 0–3）；`ConnectedGamepads()` 与 `GamepadDisplayName(0)` 在 `Game::Init` 打印 `[input] gamepad=N name=...` 或 `[input] gamepad=0 (keyboard+mouse)`。手柄不写入 `settings.json` 键位（键位页仍只管理 12 个键盘动作）。

**构建优化（M8-8）**：`CMakePresets.json` v6：`base`（Ninja + BUILD_TESTING ON）派生 `release`（binaryDir 复用 `build/`，CMAKE_BUILD_TYPE=Release，ZSM_ENABLE_LTO=ON）、`debug`（build/debug，无 LTO）、`debug-asan`（Linux/WSL gcc/clang 的 ASan+UBSan 标志，MinGW 不适用）、`ci`（build/ci，Release + LTO + CTest）。`CMakeLists.txt`：`option(ZSM_ENABLE_LTO ... ON)`，当 Release 且非 MSVC 时 `CheckIPOSupported` → 若支持则对 `zsm_game` 与 `zhongshengzhimen` 设 `INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE`；MinGW 下 `zsm_game` 编译加 `$<$<CONFIG:Release>:-ffunction-sections -fdata-sections>`，`zhongshengzhimen` 链接加 `$<$<CONFIG:Release>:-Wl,--gc-sections -s>`（与既有 `-static -static-libgcc -static-libstdc++` 并用）。实测 Release：`ZSM: LTO enabled for Release`，链接阶段 `lto-wrapper` 4 / 13 LTRANS jobs，`zhongshengzhimen.exe` 3.66MB、`zsm_tests.exe` 2.68MB，`objdump -h` 无 debug / symtab 段。

**标题立绘（M8-5）**：`assets/art/title_xiaohei.png` 640×640 RGBA 透明底（源图 1536×1536 经 LANCZOS 缩放 + optimize，281KB）。`TitleScene::DrawXiaoheiArt(tex, cx=766, groundY=650, t, alpha)`：`DrawTexturePro` 以 `(0.5s, 0.9s)` 为原点放置 400×400，使脚底对齐地面；`bob = sin(t*1.55)*3.2` 呼吸轻浮；先画落地椭圆阴影与 200px 青绿柔光；开场 0.9s 淡入复用 `eased`。`Assets::LoadTexture` 返回空（缺文件）时回退 `DrawCat` 程序化剪影，测试与旧资源仍可运行。

**测试与发布（M8-9）**：`tests/test_main.cpp` 增第 8 组 `TestEnemyDefsJson`（`EnemyDefsFromJson`、按 id 查找、野猪 / 狼 / 守卫 / 野兔 / 赤练 / 钧天字段），共 340 checks；M8 冒烟：title 70 帧截图、town 60 帧截图、forest 240 帧移动攻击闪避、town 360 帧 F12 连切五图、损坏 `slot3.json` 读档菜单与 `--load 3` 回退、`--start ending`；发布包由 `build.bat` / `python tools/package.py --check` 重新生成 `dist/zhongshengzhimen-v0.9.0-win64.zip`。截图：`docs/screenshots/m8_title.png`（小黑立绘 + v0.9.0 页脚）、`m8_world_town.png`（缓存后 HUD 与小地图）、`m8_load_corrupt.png`（`s2=corrupt`）。

**M8 已知限制**：① 手柄仅默认 Xbox 布局且只取第一个已连接手柄，不支持自定义 / 热切换重映射；`GamepadDisplayName` 依赖 raylib 映射表，Linux/WSL 下可能需要 `gamecontrollerdb`；② 小地图缓存 key 只含 `mapId_` 与尺寸，运行期动态改地图装饰不会刷新（当前地图为静态 JSON，无影响）；③ 敌人数值 JSON 非法时整体回退内置表（不做逐条合并）；④ 字体子集化、剔除 `raylib/examples`、GitHub Actions CI、LICENSE/NOTICE 仍未落地（见 `docs/OPTIMIZATION.md`）。

## 10. 风险与待定

| 风险 | 应对 |
|---|---|
| 中文路径导致资源读取失败 | 已用宽字符 `_wfopen` 规避；M1 的资源加载统一走内存 |
| 字体图集过大 / 缺字 | 按需加载码点；文本统一走 `DrawTextF`，缺字在冒烟截图里可见 |
| 无音频设备或没有 BGM 素材 | 音频接口留好，M6 前只做静音兼容 |
| 动作手感与数值平衡 | M2/M4 结束后各做一轮试玩调参（M7 收尾） |
| 美术素材风格不统一 | M6 集中生成 + 人工校对；占位图形一直可用 |
| 版权 | 同人非商业，不使用原片素材；字体均为 OFL 授权 |