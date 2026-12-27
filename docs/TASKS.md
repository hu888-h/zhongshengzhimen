# 《众生之门》开发任务清单

> 同人游戏，设定取自 TV 动画《罗小黑战记·众生之门篇》（第 29–40 集）。
> 技术栈：C++20 · CMake · Ninja · raylib 5.5 · nlohmann/json · Windows（MinGW-w64 g++ 16.1）
> 状态图例：⬜ 未开始 · 🟨 进行中 · ✅ 完成
> 当前进度：**M0 ✅ · M1 ✅ · M2 ✅ · M3 ✅ · M4 ✅ · M5 ✅ · M6 ✅ · M7 ✅ 完成**（2026-12-26，v0.8.0）· 全部里程碑完成，已发布 GitHub 仓库 `hu888-h/zhongshengzhimen`

## 一、设计概要

| 项 | 内容 |
|---|---|
| 类型 | 2D 俯视角动作冒险（单机） |
| 画面 | 1280×720 窗口，60 FPS，可缩放 |
| 操作 | WASD 移动 / J 攻击 / K 传送 / L 领域 / Q 队友指令 / Shift 闪避 / E 交互 / Tab 任务 / Esc 暂停 |
| 单局时长 | 主线 30–60 分钟 |
| 核心循环 | 探索 → 接任务 → 战斗击杀 → 按 30% 规则拿经验升级 → 推进主线 → 高危区 → 终局战 |

### 原作设定 → 游戏机制

| 原作设定 | 游戏机制 |
|---|---|
| 所有有意识的生物由玩家扮演 | 世界里的 NPC 都是「玩家」：有名字、等级、种族、自己的行为 |
| 击杀玩家获得对方 30% 经验 | 击杀任意玩家单位 → 获得其经验池 30% 的经验 |
| 死亡归零 | 玩家死亡 → 等级、经验清零，回出生点复活 |
| 红名 | 人类玩家杀同族 → 红名，守卫与玩家主动敌对 |
| 妖精不受限、能力自由 | 妖族：无红名惩罚，灵力与技能优势 |
| 种族随机 / 限量版可选 | 开局可选 人族 / 妖族 / 兽族 |
| 狼群 10 米共享血条 | 10 米内狼群共享一条总血条，清空共享池才全体死亡 |
| 小黑的领域与传送 | 技能「传送」瞬移；「领域」范围减速 + 持续伤害 + 自身减伤 |
| 执行者第三项考验 | 主线任务，与小白、阿根、山新组队进入游戏 |
| 高等级玩家围剿 | 终局 Boss 战 |

### 目录结构（M7 现状）

```
罗小黑战记/
├─ CMakeLists.txt   （VERSION 0.8.0；zsm_game 静态库 + zhongshengzhimen + zsm_tests + CTest）
├─ build.bat        （一键：configure → build → ctest → tools\package.py）
├─ README.md
├─ .gitignore
├─ docs/            TASKS.md · DESIGN.md · BALANCE.md · OPTIMIZATION.md · screenshots/（m0–m7）
├─ dist/            zhongshengzhimen-v0.8.0-win64.zip（打包产物，不入库）
├─ tools/           gen_m1_map.py · gen_m5_maps.py（五张地图生成器）· gen_sfx.py · gen_art.py · gen_music.py · balance_report.py（M7 平衡报告）· package.py（M7 打包）
├─ tests/           test_main.cpp（M7 单元测试，316 checks）
├─ third_party/     raylib/（5.5 源码）  nlohmann/json.hpp
├─ assets/          fonts/  art/  maps/  sfx/  bgm/
├─ src/
│  ├─ main.cpp
│  ├─ app/          Game / SceneStack / Scene
│  ├─ core/         Config / Input / Assets / Fonts / Paths / Utf8 / Settings
│  ├─ world/        Tileset / TileMap / CameraController / Collision
│  ├─ scene/        Title / World / Pause / Death / Ending / SceneTexts / DialogueScene / ShopScene / LoadScene / SettingsScene / WorldSceneM5.cpp
│  ├─ entity/       Animator / Entity / Player / Enemy / Companion
│  ├─ combat/       Combat / Effects
│  └─ system/       Progression · Inventory · Quest · Story · SaveSystem · WorldPersist
└─ build/           构建产物（build/bin：zhongshengzhimen.exe · zsm_tests.exe · assets/）
```

## 二、里程碑与任务

### M0 设计定稿与工程脚手架
- ✅ **M0-1 详细设计文档**：数值表（玩家/敌人属性、升级曲线、经验公式、技能参数）、主线脚本、地图草图 → `docs/DESIGN.md`
- ✅ **M0-2 工程骨架**：`CMakeLists.txt`、`third_party/raylib`（5.5 源码，静态链接）、`build.bat`（json 单头文件按设计在 M1 引入）
- ✅ **M0-3 最小可运行程序**：窗口 1280×720 + 主循环 + 中文字体（马善政楷书 / 霞鹜文楷）+ 标题画面
- **验收**：✅ 通过 —— `build.bat` 一条命令构建出 `build/bin/zhongshengzhimen.exe`；`--smoke-test` 截图见 `docs/screenshots/m0_title.png`；正常模式可启动运行

### M1 引擎基础
- ✅ **M1-1 场景栈**：`SceneStack`（Push / Pop / Replace / Reset，帧末统一生效；覆盖层挂起下层更新、逐层绘制）。Title ↔ World ↔ Pause（覆盖层）↔ Death（M1 占位，Confirm 重置 World）/ Ending（M1 占位，Confirm 返回 Title）
- ✅ **M1-2 资源管理**：`core/Assets` 单例统一加载并缓存贴图 / JSON 数据表 / 音效（`Adopt*` / `Load*` / `Find*`）；`core/Fonts` 按「全部场景文本码点」建图集，新增文本经 `EnsureUiTexts` 增量重建；`Tileset` 程序化生成 16 格占位图集
- ✅ **M1-3 输入映射**：`core/Input` 的 `InputMap`：19 个动作（移动 4 + 战斗/技能/交互 7 + 菜单 2 + 调试 5），每动作主/副两个绑定槽，支持 `Bind/Unbind`（重绑定接口已就绪，界面在 M6）；`SimulateHold/SimulatePulse` + `ParseInputScript` 支持冒烟脚本模拟输入
- ✅ **M1-4 瓦片地图**：`world/TileMap` 经 Assets 加载 JSON（`ground / decor / collision` 三层，支持行数组或一维数组）；圆 vs 阻挡格 + 实心对象盒碰撞（`IsCircleBlocked`）；只绘镜头可见范围，装饰层叠加；测试地图 `assets/maps/m1_test_field.json`（试炼原野，64×44 格 / 32px，5 个传送点 [M3 增第 6 个 `wolf_meadow`]、3 个路牌、幽林 + 静水湖 + 木桥 + 古遗迹）
- ✅ **M1-5 摄像机**：`world/CameraController` 指数平滑跟随（follow=8）、地图边界钳制、线性衰减随机震屏（`Shake(amp, duration)`）、`SnapTo` 传送立即定位；示例参数：世界 2048×1408，视口 1280×720
- ✅ **M1-6 调试模式**：`F1` 开关调试面板（FPS / 帧时间 / 地图 / 玩家坐标与所在格 / 状态 / 镜头与震屏 / 缓存统计 / 当前传送点）+ 阻挡格红色高亮与网格 + 实心对象盒 + 传送点标记；`F2` 循环传送 5 个出生点（M3 起 6 个）、`F3` 震屏、`F4` 死亡界面、`F5` 结局界面
- **验收**：✅ 通过 —— 冒烟脚本让小黑从西北林口出发：向东撞岩石停在 `(598, 400)`、斜向贴岩石滑到 `(860.5, 685.2)`、向南在湖岸停在 `(860.5, 1014.6)`、再沿湖岸向西走到 `(486.5, 1014.6)`，全程镜头平滑跟随并在边界钳制（三次重跑结果一致）；`Pause / 继续 / 返回标题 / Death / Ending / 传送 / 震屏 / Title→World` 均经脚本验证；截图见 `docs/screenshots/m1_*.png`

### M2 角色与战斗
- ✅ **M2-1 实体基础**：`entity/Entity` 基类（位置/半径/HP/无敌/受击闪白/击退速度，击退指数衰减 τ=0.08s，`Nudge` 推挤）+ `entity/Animator`（clip / 时长 / 帧数 / 循环 / 进度）+ `world/Collision`（圆形轴向扫掠 `SweepCircleAxis` / `MoveCircle` / `FindFreeSpotNear` / 16px 采样视线 `HasLineOfSight`）；占位程序化剪影绘制（无贴图）
- ✅ **M2-2 角色状态机**：`PlayerState { Idle, Run, Attack, Dodge, Hurt, Dead }`，带事件位（AttackStart / Dodge / DodgeBlocked）供日志；玩家等级 Lv1、HP 110、攻击 14、防御 2、暴击 5%×1.5
- ✅ **M2-3 普攻**：三段爪击 `kClawStages[3]`：倍率 1.0 / 1.0 / 1.5、范围 64px、扇形 110°、命中帧 0.06 / 0.06 / 0.08s、时长 0.30 / 0.28 / 0.45s、击退 18 / 24 / 90px；连段窗口 1.0s，攻击中移速 ×0.3，连按缓存 `attackBuffered_`；受击硬直 0.18s + 受击后无敌 0.30s（仅玩家），敌人无受击无敌；伤害公式 `max(1, floor(atk×mult×crit×(1-def/(def+50))))`，暴击固定种子 rng（20261217）
- ✅ **M2-4 闪避**：0.22s / 520px/s，无敌 0.25s（含起手），冷却 0.9s，撞障碍即停，可取消攻击前摇；闪避中敌攻击命中飘字「闪避」
- ✅ **M2-5 敌人 AI**：`EnemyKind { Imp 小妖学徒 Lv2, Bandit 抢怪的玩家 Lv3 }`，状态机 `Patrol → Chase → Attack → Hurt → Return → Dead`：确定性 rng 巡逻（seed=4100+idx×7919）、索敌需视线、攻击触发距离 46 / 50px、脱战半径 260 / 360px（或玩家距离 ×1.4）、`Return` 回出生点并回满血、被击必激起仇恨；地图 `enemies` 字段 3 个敌人（imp_1 / imp_2 / bandit_1），死亡 0.9s 后移除
- ✅ **M2-6 战斗反馈**：`combat/Effects` 伤害数字（暴击金色、受击红色）、命中粒子、爪痕弧光（玩家青绿 / 敌人红）、死亡爆散、尘土；顿帧（命中 0.04s / 击杀 0.08s / 玩家受击 0.03s，冻结世界仅推震屏）；震屏（命中 2px / 暴击 3px / 击杀 5px / 受击 3px）；受击红边 vignette + 角色红闪；`tools/gen_sfx.py` 合成 10 个占位 WAV（attack1/2/3、hit、crit、hurt、dodge、enemy_attack、enemy_die、player_die），`Assets::PlaySfx` 设备不可用时静默；新 HUD：Lv1 小黑、HP 条（190×11）与数值、连段提示、击杀数；调试面板新增敌人 存活/总数、仇恨数、击杀数一行与 `F6 受伤`，调试世界层画敌人碰撞圈 / 巡逻圈 / 脱战圈 / 索敌圈 / 攻击触发圈与「状态 HP」标签；新增 `--combat-log` 输出 `[combat] f=..` 事件
- **验收**：✅ 通过 —— `teleport road_east → Attack` 三连段命中 `imp_1`（13 / 13 / 20 → hp 55→42→29→9），再一段 13 击杀（`KILL`，击杀数 1，敌人 2/3）；原地不动被 `imp_1` 连续命中 7 伤并被击退（110→103→96）；第 51 帧闪避 → 第 54 帧 `enemy-attack imp_1 dodged (invuln=0.20)`，冷却中连按无效、0.9s 后恢复；`F6 受伤`×4（80→50→20→0）后 1.0s 死亡动画播完切入 `DeathScene`；`ruin_gate` 同时拉起 `imp_1` 与 `bandit_1`，传送离开触发 `enemy-leash` 并 `Return`；M1 行走脚本终点仍为 `(486.5, 1014.6)`；截图见 `docs/screenshots/m2_*.png`

### M3 众生之门核心规则
- ✅ **M3-1 属性与成长**：新模块 `system/Progression`（三族共用成长）：`NeedXp(L) = 10L²+30`、`CumulativeXp(L) = Σ need(k)`、`LevelForXp` / `XpIntoLevel`，Lv1–20；每级 **HP+15 / 灵力+8 / 攻击+2.5 / 防御+1 / 移速+2（上限 260）**，Lv12 暴击 5%→10%；`StatsForLevel / MaxMpFor / CritChanceFor`；里程碑函数 `TeleportCooldownFor(Lv5→3.2s) / DomainDurationFor(Lv8→6s) / DomainRadiusFor(Lv15→216px)`（M4 接入）。`Player::AddXp` 按累计经验池推等级、更新属性并回复新增上限部分的 HP/灵力；HUD 新增 灵力条（190×6 蓝青）、经验条（190×4 金）、`灵力 x / y`、`经验 into / need`、`灵石 N · 击杀 N`；调试面板新增「成长」行
- ✅ **M3-2 击杀结算**：`XpForKill(目标经验池, 击杀者种族)` = 经验池 ×30%（整数 `pool×3/10`），人族「学习力」再 ×1.10 向下取整（`outBase` 返回未加成基础值）；经验池固定：小妖学徒 110→+33（人族 +36）、抢怪的玩家 230→+69（+75）、踏青玩家 / 狼 420→+126（+138）、赤练 1090→+327（+359）、鬼针 2280→+684（+752）、守卫 0；日志 `xp-gain target=.. base=.. +N total=.. level=..`、升级 `level-up from=.. to=.. hp=.. atk=.. def=.. spd=.. mp=..`（升级时 toast「升级！LvN」）
- ✅ **M3-3 死亡归零**：`DeathScene(DeathSummary{level,xpPool,spirit,kills})` 结算界面显示「死亡归零：Lv3 · 经验 133 · 灵石 8 → 等级 1 · 经验 0 · 灵石 0」+「任务进度与关键道具保留 · 已在出生点重新登录」；死亡日志 `death-reset from-level=.. xp=.. spirit=.. kills=.. -> level=1 xp=0`；Enter 重新登录 → `ResetScene(WorldScene)` 全新世界（Lv1 / 0 经验 / 0 灵石 / 0 击杀 / 出生点 / 敌人与掉落复原），Esc 返回标题；F4 调试死亡走同一结算界面
- ✅ **M3-4 红名系统**：仅人族（`canRedName`）击杀 `playerLike && race==Human` 的玩家单位（bandit_1 / guard_1 / wanderer_1 / 赤练 / 鬼针）→ `BecomeRedName()` 红名 300s、`redname-start 300s by=<id>`、toast「击杀同族 · 红名 300 秒」；妖 / 兽族击杀同族不触发。红名表现：HUD 标题变红并显示 `红名 Ns`（向上取整）、世界内角色名字变红、名字下方 `红名 Ns`；到期触发 `PlayerEvent::RedNameEnd` → `redname-end` + toast「红名结束」；红名期间 `guard`（OnlyRed）与 `wanderer`（Neutral）主动敌对、远离后解除；F9 调试切换（非人族 toast「仅人族可成红名」、日志 `debug-red denied`）。已知限制：商店 / 传送点禁用在 M5 实现
- ✅ **M3-5 种族身份**：人族 `{HP100 灵力60 攻击12 防御3 移速210}` 被动「学习力」经验 ×1.10、可红名；妖族 `{110/70/14/2/220}` 被动「灵力亲和」灵力消耗 ×0.85（`Player::MpCost`，M4 技能接入）、不可红名；兽族 `{130/45/13/4/235}` 被动「兽躯」受击硬直 ×0.70（0.18s→0.126s）、不可红名；主线默认妖族 小黑；`--race demon|human|beast` 指定起始种族，`SetRace` 重置 Lv1 满状态并打断当前动作，F8 循环切换 妖族→人族→兽族
- ✅ **M3-6 玩家 NPC**：`EnemyKind` 扩为 7 种：`Imp / Bandit / Wolf / Guard(出生镇守卫，人 Lv5 180/16/6/170，仅对红名敌对，不掉落无经验) / Wanderer(踏青玩家，人 Lv4 95/13/3/165，中立游荡，受击反击) / RedChilian(红名「赤练」人 Lv7 220/20/6/180) / RedGuizhen(红名「鬼针」人 Lv9 290/26/8/190，飞针占位为近战)`；`Hostility { Always, Neutral, OnlyRed }` + `provoked_`（受击记仇）。交叉战斗：`aiTargetId_` 外部目标（每 0.4s 扫描 + 每帧同步，`Enemy::Update` 走外部目标分支，攻击命中经 `npc-attack` 结算到另一敌人，被打者 `SetAiTarget` 反击）；踏青玩家 150px 内小妖 / 抢怪玩家或 170px 内红名 NPC 主动开打，红名 NPC 220px 内追打踏青玩家；NPC 击杀按 30% 经验 `npc-kill`，`AddNpcXp` 升级 `npc-levelup`（HP+15/攻+2.5/防+1/速+2）；击杀掉落灵石（`drops_`，70px 内吸附、16px 内拾取，`drop-spawn` / `drop-collect`，HUD 灵石计数，死亡重开清零）
- ✅ **M3-7 狼群**：`WolfPackPool{id,hp,maxHp,memberCount}` 共享血池，`m1_test_field.json` 新增 `wolf_1..4`（`pack: wolfpack_1`，4×60=240）；玩家命中联群狼只扣共享池、不扣个体 HP（`wolf-pack-hit pool=..`），同池所有狼血条 `hp_bar_ratio/value/max` 显示同一池、HUD 顶部中央显示「狼群 血池 cur/max」；池扣到 0 → 全队 `ForceDead()` 同时死亡 `wolf-pack-down members=4`，逐只 `kills_++` + 30% 经验（4×126=504）+ 各自掉落；非致命命中 → 被命中那只 `PackBindHit` 硬直/击退 + 全队 `ForceAggro`；落单判定：某联群狼与同池其余成员均相距 >160px → `DetachPack(min(60, 池剩余))` 带个体血量脱群（`wolf-detach`），池被扣到 0 则余下联群成员死亡；脱群后按普通敌人（个体 60 HP）结算
- ✅ **地图与数据**：`tools/gen_m1_map.py` 新增出生点 `wolf_meadow`（狼群草甸，第 6 个，F2 顺序 start → road_east → lake_bridge → ruin_gate → ruin_hall → wolf_meadow）与 11 项 enemies（guard_1 / imp_1 / imp_2 / bandit_1 / wanderer_1 / chilian / guizhen / wolf_1..4）；`TileMap` 的 `MapEnemy` 增 `pack` 字段；subtitle 改为「M3 众生之门 · 幽林与静水湖」；生成器 3×3 可走 / 不压实心对象 / 不落 M1 演示走廊 / 距出生点 ≥48px 校验通过
- ✅ **调试、CLI 与诊断**：F7 经验 +100（`DebugXp`，可连按升级）、F8 切换种族（`DebugRace`）、F9 切换红名（`DebugRed`）；`--race human|demon|beast`；诊断行追加 `lv= race= xp=into/need pool= mp= spirit= red= wolf_pool=`；`--combat-log` 新增 `xp-gain / level-up / redname-start / redname-end / death-reset / wolf-pack-hit / wolf-pack-down / wolf-detach / drop-spawn / drop-collect / npc-attack / npc-kill / npc-levelup / debug-xp / debug-race / debug-red`
- **验收**：✅ 通过 —— 四条核心规则均经冒烟验证：① **30% 经验**：妖族击杀 imp_1 → `xp-gain base=33 +33 total=33`；F7 加 100 → 池 133 升 Lv3（`level-up 1→3 hp=140 atk=19.0 def=4 spd=224 mp=86`）；人族击杀 wanderer_1 → `base=126 +138`（×1.1）升 Lv3（hp 130 atk 17.0 def 5 spd 214 mp 76）；狼群 4 只 → `+126`×4 = 504（池 200→704 连升 Lv4 / Lv5 / Lv6）。② **死亡归零**：Lv3 / 经验 133 / 灵石 8 / 击杀 1 时死亡 → `DeathScene` 显示归零前后数据（截图 `m3_death.png`），Enter 重登后诊断 `lv=1 xp=0/40 pool=0 spirit=0 kills=0 hp=110/110 enemies=11/11`。③ **红名**：人族 F9 → 湖桥 `wanderer_1`、出生点 `guard_1`（`dmg=15` 命中）立即敌对；自然触发（击杀踏青玩家）→ `redname-start 300s`、诊断 `red=297`、HUD「Lv3 小黑 · 人族 · 红名 300s」（`m3_redname.png`）；300 秒长测（18150 帧 / 302s）：第 11 帧 F9 红名 → 第 18014 帧 `redname-end` 且 `wanderer_1` 随即 `enemy-leash`，终态诊断 `red=0`；非人族 F9 → `debug-red denied race=demon`。④ **共享血条**：`wolf-meadow` 4 狼围攻，三连段每段同时命中 4 只（17/17/26×4）只扣池 `240→…→0`，`wolf-pack-down members=4`、`kills=4`、`wolf_pool=0/0`、4 枚灵石入包（+53），经验 200→704；长测中落单狼触发 `wolf-detach id=wolf_2 carry=60 pool=180/240`。⑤ **NPC 交叉战斗**：把 imp_2 引到踏青玩家附近 → `wanderer_1` 主动开打 `npc-attack attacker=wanderer_1 target=imp_2 dmg=12 hp=43/55`，`imp_2` 反击 `npc-attack attacker=imp_2 target=wanderer_1 dmg=7`，最终 `npc-kill killer=wanderer_1 victim=imp_2 base=33 +36 lv=4` + `drop-spawn`。⑥ **回归**：M1 行走脚本终点仍为 `(486.5, 1014.6)`；三连段 / 闪避 `dodged` / 脱战 `enemy-leash` / Title→World / Pause→继续 均通过；截图见 `docs/screenshots/m3_*.png`（title / growth / wolf_pack / wolf_down / npc_fight / redname / death）

### M4 小黑技能与队友
- ✅ **M4-1 传送**：`K` 朝面向瞬移 160px，可穿岩石 / 树木；落点受阻时从 152px 起沿反方向以 8px 步长回退到 24px 找最近可站立点（`FindTeleportLanding`，日志带 `dist/backtrack`）；全受阻 → `skill-teleport-blocked`（不扣灵力不进冷却、toast「传送失败：落点被阻挡」）；灵力不足 → `skill-teleport-nomp`（toast「灵力不足」）；消耗 18（妖族 ×0.85 = 15.3）、冷却 4s（Lv5 起 3.2s）、落地无敌 0.2s、清空连段并回 Idle；仅在 Idle / Run 可放；特效传送光束 + 扩散光环（`Effects::AddBolt / AddRing`）+ 音效 `teleport` + toast「传送 → 落点」；调试模式画 160px 落点圈
- ✅ **M4-2 领域**：`L` 展开灵质领域（任意存活态、未激活、冷却完成；灵力 40 / 妖族 34，不足 → `skill-domain-nomp`；冷却 18s）；半径 180px（Lv15 起 216）跟随玩家，持续 5s（Lv8 起 6s）；展开首帧立即一跳，之后每 0.5s 一跳：范围内「敌对 Always 或已起仇恨」的存活敌人受 `0.3×ATK` 伤害（`Enemy::TakeDot` 不硬直不打断，死亡 `domain-kill` 照常走玩家击杀结算）、狼群直接扣共享池（`domain-tick … pool=..`，池清零 `domain-kill` + `KillWolfPack`）；领域内敌人 `ApplySlow(0.6, 0.25)` 移速 −40%（青脚底椭圆）；玩家在领域内所受敌人伤害 ×0.7（向下取整 ≥1，日志 ` domain=1`）；领域命中保持脱战计时；结束 `domain-end` + toast「领域结束」；绘制地面层青色半透明圆 + 外环 + 16 旋转刻度（`DrawDomainFx`）、音效 `domain`、toast「灵质领域展开」、调试画领域半径圈；`Enemy` 新增 `ApplySlow / ApplyStun / TakeDot` 与减速 / 定身表现（定身：冻结 AI 与动作计时、头顶 3 个旋转黄点）
- ✅ **M4-3 灵力系统**：`Player` 灵力 `mp_/maxMp_` 每帧回复（脱战计时 `outOfCombat_` >0 → 4/s，≤0 → 8/s）；受击（`TakeHit`）与造成伤害（`NotifyCombatAction`：爪击命中 / 领域命中）把脱战计时重置为 3s；技能消耗走 `MpCost`（妖族 ×0.85）；玩家击杀 `RestoreMp(10)` → `mp-kill-restore +N mp=../..`（封顶、返回实际回复量）；队友击杀不回灵；事件 `Teleport / TeleportBlocked / TeleportNoMp / DomainStart / DomainEnd / DomainNoMp`；`WorldScene::HandleSkillEvents` 消费事件：日志 + 特效 + 音效 + toast
- ✅ **M4-4 队友 AI（小白 / 阿根 / 山新）**：新增 `entity/Companion`（`CompanionKind / TeamCommand / CompanionState / CompanionDef kDefs`）：小白 治疗（HP 70+10×Lv、ATK 9+1.5×Lv、DEF 3+1×、移速 212、远程 260px / 0.8s，治愈 12s：240px 内血比例最低的存活队友 / 玩家（含自己）+15% 最大 HP，橙光束 + 光环 + `+N` 飘字 + 音效 `heal`）；阿根 控场（100+14×Lv / 11+2×Lv / DEF 4 / 202 / 近战 70px / 1.4s，普攻附减速 20% 1s；缚藤 10s：320px 目标 `ApplyStun(1.5)` + 1.5×ATK）；山新 远程（75+10×Lv / 10+1.8×Lv / DEF 3 / 218 / 300px / 0.7s；道具投掷 8s：以 260px 内目标为中心 120px 范围 1.8×ATK 爆炸，仅波及敌对 / 已仇恨目标）；暴击 5%×1.5；`OnEnter` 在玩家身后两侧 3 槽位生成并 `SyncLevel`；`UpdateCompanions` 选目标（进攻时 320px 内最近、有视线、距玩家 >560px 放弃）→ 追至 0.82×射程处开打；命中走 `AllyStrike`（狼群扣共享池 `ally-hit … pool=..`，池清零 `wolf-pack-down … by=ally`；普通敌人 `TakeHit` + `ally-hit`，死亡 `ally-kill` + `HandleEnemyDeath(creditPlayer=false)`：不计玩家击杀 / 不回灵 / 不给 30% 经验 / 不触发红名，掉落照常）
- ✅ **M4-5 队友指令 + 倒地扶起**：`Q` 循环 跟随 → 进攻 → 待命（`team-command follow|attack|hold` + toast「队友指令：X」）；跟随：玩家身后 48px 错开槽位（后 48~64px、侧 ±26px），距目标 >150px 移速 ×1.35；待命：原地不动；队友受敌人挥击扇形波及（伤害不折减、击退 ×0.5，`ally-hurt … hp=../..[/ DOWN]`），HP ≤0 → 倒地（压扁 + X 眼 + 眩晕点，头顶「名字 倒地 Ns」，toast「队友倒地：X」`ally-down`）；倒地 5s 自动起身（`ally-revive … hp=.. by=auto`，HP = floor(30% 上限)、1s 无敌），玩家在 56px 内计时 ×4（1.25s，`by=player`），toast「队友起身：X」；`F10` 调试队友倒地（`DebugAlly`，`debug-ally-down`）；HUD 新增队伍面板（左上，214×96）与技能条（右下两块 158×42：`K 传送` / `L 领域`，就绪 / 冷却 x.xs / 生效 x.xs + 3px 进度条）；调试面板 13 行（新增技能行、队友行、快捷键第三行）；`SeparateBodies` 加队友-敌人软推挤
- ✅ **寻路与随行修复**：`Collision` 新增 `ClearPathCircle`（带半径 8px 采样直线检测）与 `NextPathWaypoint`（瓦片网格 4 邻域 BFS，返回下一格格心或原目标）；`Companion::Update` 直线被岩石 / 树木挡住时绕行（实测穿岩 K 后队友从岩石西侧自动绕到东侧槽位）；`TeleportToSpawn`（F2）时队友 `WarpTo(AllySlot)` 随行；`Enemy::Return` 途中不再因看见玩家立即重新仇恨（消除脱战边界 Chase↔Leash↔Return↔Aggro 逐帧抖动）；`world_text::kUiTexts` 增补 小白 / 阿根 / 山新 三组字形（修复队友面板与名牌缺字 `?`）
- ✅ **版本与资源**：`CMakeLists.txt` 0.5.0 + `Companion.cpp`；`Config.h` `0.5.0` / `M4 小黑技能与队友`；标题页底部、暂停副标题、HUD 右下版本标记同步；`tools/gen_sfx.py` 新增 teleport / domain / heal / ally_attack / skill 5 个 WAV（共 15 个，已重跑）；地图 subtitle 改为「M4 众生之门 · 幽林与静水湖」（已重跑，enemies=11 不变）
- **验收**：✅ 通过 —— ① 传送：起点朝右 K 前方 160px 落岩石 → 回退 32px 落 `(592,400)`（`dist=128 backtrack=32`）；走到 `588.7` 再 K 穿岩 `to=(748.7,400) dist=160 backtrack=0`；冷却中 K 无效；落地 0.2s 无敌挡掉 F6，无敌后 F6 `hp=80/110` 并触发小白 `ally-heal +16 hp=96/110`；贴左边界 `(74,400)` 面朝左 K → `skill-teleport-blocked`（不扣灵力不进冷却）；兽族 `Teleport→DomainNoMp cost=40.0 mp=27.4`、`Domain→TeleportNoMp cost=18.0 mp=5.4`。② 领域：`skill-domain cost=34.0 radius=180 dur=5.0 cd=18.0 mp=36.0`，首帧 `domain-tick target=imp_1 dmg=4 hp=51/55`，共 10 跳至 `15/55`；领域内 `imp_1` 移速 60%、命中玩家 `dmg=4 … domain=1`，结束后 `dmg=7` 无 `domain=1`；第 317 帧 `domain-end`。③ 灵力：脱战 8/s（54.7→57.9/3.6s），领域命中保持脱战计时（4/s），玩家击杀（兽族 L + 爪击 + 领域跳伤）→ `mp-kill-restore +10 mp=22.3/45`。④ 队友：默认 `allies=3/3 ally_hp=80/80,114/114,85/85 team=follow`；Q 循环 `attack→hold→follow`，待命原地不动；进攻 `team-command attack` 当帧三人齐击：小白 `ally-hit basic 10`、阿根 `ally-skill bind stun=1.5` + `ally-hit bind 19`、山新 `ally-skill bomb hits=1` + `ally-hit bomb 20` + `basic 11 KILL` → `ally-kill ally=shanxin victim=imp_1`、`enemies=10/11 kills=0 xp=0`；狼群草甸进攻 `ally-hit … pool=240→111/240` → `f=193 ally-kill agen victim=imp_2` → `f=279 wolf-pack-down pack=wolfpack_1 members=4 by=ally`、`kills=0`、`xp=0`（掉落灵石玩家可拾取，终态 `spirit=27`）。⑤ 倒地扶起：F10 → `debug-ally-down xiaobai,agen,shanxin`；小白 / 阿根 1.25s `ally-revive … hp=24/80 / 34/114 by=player`，山新 5s `hp=25/85 by=auto`；玩家走近山新后 1.25s `by=player` 起身（第 86 帧）。⑥ 寻路：穿岩后队友绕行并到位（第 100 帧 `(682,432),(705,426),(686,413)`，终态 `(724,363),(705,426),(692,404)`）；F2 队友随行；无 leash/aggro 抖动。⑦ 回归：M1 行走终点仍为 `(486.5, 1014.6)`（队友跟随）；Title / Pause 冒烟正常；编译 0 告警；截图见 `docs/screenshots/m4_*.png`（title / teleport / domain / team / heal / ally_down / debug）

### M5 世界内容与主线（v0.6.0，2026-12-26）
- ✅ **M5-1 地图 5 张**：`tools/gen_m5_maps.py` 确定性生成并做连通性（BFS）校验，`assets/maps/` 新增：
  - `town.json` 云栖镇 40×24（安全区 Lv0–1，4 出生点 / 0 敌人：6 个 NPC「山新 / 小白 / 阿根 / 云栖镇长 / 守卫·阿青 / 守卫·阿石」、杂货铺、告示牌、存档点、传送阵、通往灵森林 / 狼原的门、3 块路牌）
  - `forest.json` 灵森林 60×36（新手区 Lv1–4，6 出生点 / 14 敌人：小妖、野猪、强盗；走失的灵鹿 + 南出口 `deer_exit`、山新徽章事件点 `shanxin_spot`、传送阵、通往云栖镇 / 狼原的门）
  - `wolfplain.json` 狼原 60×36（Lv4–8，8 出生点 / 21 敌人：3 个狼群 `wolfpack_a/b/c` 4+5+6 只、4 只野猪、2 名玩家；高台徽章拾取物 `badge_shanxin`、`wolf_alert` 提示区、传送阵、通往灵森林 / 古遗迹的门）
  - `ruins.json` 古遗迹 56×32（Lv8–10，7 出生点 / 4 敌人：红名「赤练」「鬼针」+ 遗迹守卫 ×2；3 个宝箱 `chest_key / chest_gold / chest_pill`、门槛试炼石门 `trial_gate` + 试炼场地 `trial_arena`、传送阵、通往狼原 / 裂隙台地的门）
  - `rift.json` 裂隙台地 48×28（Lv10–15，5 出生点 / 2 敌人：巡游玩家；妖王祭坛 `altar`、存档点、传送阵、通往古遗迹的门）
  - 地图对象类型扩展：`npc / shop / noticeboard / savepoint / portal / door / chest / pickup / area / deer / trialgate / altar / sign`；`TileMap` 支持 `label / solid / target / spirit` 字段
- ✅ **M5-2 交互物**：走近 66px 内提示「E …」；`E` 交互：宝箱（一次性，发放物品 + 灵石 + 特效；`chest-open`）、传送阵（首次调查解锁 → 再次调查弹传送菜单，已解锁的传送阵可互相传送：云栖镇 / 灵森林 / 狼原 / 古遗迹 / 裂隙台地 5 座；`portal-unlock / portal-use`）、存档点（回满玩家与队友 + 写 `build/bin/saves/quick.json`，boss 战期间不复活队友；`save-point ok=1 path=..`）、商店（云栖杂货铺 → `ShopScene`）、告示牌（支线接取 / 交付菜单）、门（22px 内自动切图，0.5s 冷却防抖；`door-enter`）
- ✅ **M5-3 掉落与装备**：`system/Inventory`（9 件物品：回春丹 50 / 聚灵丹 40 / 铁爪 200 / 轻羽靴 300 / 护心镜 250，关键道具 等级之眼 / 门槛钥匙 / 妖王令，任务道具 山新的徽章）；消耗品 `R` 回春丹（+40% 最大 HP）、`T` 聚灵丹（+50 灵力）；装备即时生效（铁爪 攻击 +4、轻羽靴 移速 +15、护心镜 防御 +3，`Player::SetEquipBonus` 后 `ApplyStats` 保留当前等级）；死亡时消耗品与装备清空，关键 / 任务道具保留（`Inventory::ClearOnDeath`）
- ✅ **M5-4 对话系统**：`scene/DialogueScene`（打字机 42 字/秒，`Enter` 补全 / 逐行推进；选项菜单 `W/S` 选择 `Enter` 确认；按说话人色调的程序化头像与名牌；标题、逐行换行、选项、底部提示；无选项结束 `choice=-1`）；`system/Story` 集中定义全部剧情脚本（序章、灵鹿、徽章、狼群提示、红名嘲讽、试炼、祭坛提交、围剿、BOSS、结局台词）
- ✅ **M5-5 任务系统**：`system/Quest` 状态机 `NotStarted → InProgress → ReadyToTurnIn → Completed`；主线 9 段（`main_s0`–`main_s8`，`autoComplete` 链式推进）+ 支线 3 个；目标类型 `TalkTo / ReachLevel / KillTarget / KillPack / CollectItem / ReachArea`；事件通知 `NotifyTalk / NotifyKill / NotifyPack / NotifyArea / NotifyItem`；HUD 右上任务面板（主线步骤 / 目标进度 / 三件信物 / 支线 / 消耗品数量）+ 接取 / 进度 / 完成 toast；`quest-start / quest-ready / quest-complete` 日志
- ✅ **M5-6 主线「执行者考核·第三项」**：新游戏在云栖镇开启（`main_s0` 与山新对话 → 小白 / 阿根 / 山新入队 + 等级之眼 → `main_s1` 升 3 级 → `main_s2` 击退任意一群狼 → `main_s3` 升 8 级 → `main_s4` 讨伐赤练、鬼针 → `main_s5` 通关门槛试炼 → `main_s6` 获得妖王令 → `main_s7` 在妖王祭坛提交三件信物 → `main_s8` 击败钧天 → 结局）；`main_s0` 对话完成 `team-formed allies=3`；`P` 调试键可逐段推进主线（s1 → Lv3、s3 → Lv8、s6 补发妖王令、s7 补发门槛钥匙并传送裂隙台地触发围剿、s8 每按一次打掉 Boss 30% 最大 HP）
- ✅ **M5-7 支线 3 个**：`side_deer` 走失的灵鹿（灵森林找到并护送到南出口 → 回告示牌交付，奖励 回春丹 ×3）；`side_chilian` 悬赏：赤练（击败赤练 → 告示牌交付，奖励 灵石 300）；`side_badge` 山新的徽章（灵森林 `shanxin_spot` 自动触发接取 → 狼原高台拾取徽章 → 回 `shanxin_spot` 交付，奖励 轻羽靴）；告示牌菜单按任务状态生成「接取 / 交付（领取奖励）/ 进行中」，选项值修正为 10/11/12、20/21/22
- ✅ **M5-8 终局战**：`rift` 妖王祭坛触发围剿演出（赤霄 Lv12 / 墨白 Lv12 / 青岚 Lv13 / 钧天 Lv15 冻结登场 → 对话「小白：小黑……快走……！」→ 领域全开击倒三人 → 队友强制倒地、`bossFight_` 期间队友不复活）→ Boss 钧天 Lv15 HP900 ATK42 DEF16 SPD185，头顶血条「钧天 Lv15 · 第一阶段/第二阶段/第三阶段」带 70% / 35% 刻度；阶段 2 起追加「冲锋斩（0.42s 520px/s，1.3×）」与「剑气弹（1 发；阶段 3 三连扇形，0.8×，360px/s）」，阶段 3 攻速 ×1.30（冷却 ×0.77）+ 每 4.2s 在玩家脚下布 3 个落剑圈（半径 64，0.75s 后结算 1.1×）；领域内受伤仍 ×0.7，闪避可免；击杀 → 经验 +3171、`boss-dead`、`boss-defeated ending-in=2.2` → `EndingScene`
- ✅ **M5-9 结局画面与字幕**：`scene/EndingScene` 三阶段：4 段台词（无限登场：任务失败了 → 你真正想要的是什么 → 小黑「我想和小白一起读书」→「那就回去吧」）→ 制作 / 角色 / 原作字幕滚动 → 尾声标题与「感谢游玩」；`Enter` 推进 / `Esc` 跳过；结束 `Enter` 清空死亡继承并返回标题（`--start ending` 可直接进入）
- ✅ **存档与持久化**：`system/SaveSystem` 写 `quick.json`（`version 0.6.0`、quests 各状态与计数、inventory、flags、defeated、openedChests、claimedPickups、unlockedPortals、notifiedPacks、spirit、kills、teamFormed、race）；`system/WorldPersist` 死亡继承：死亡前捕获会话 → 在标题 / 结局清空；死亡后 `Enter` 重新登录回云栖镇传送阵旁，保留任务进度、关键道具、击败记录、已开宝箱、传送阵 / 拾取物 / 旗标，等级 / 经验 / 灵石 / 消耗品 / 装备归零，队友按已组队状态重新生成
- ✅ **调试、CLI 与诊断**：`F12` 循环切换 5 张地图（town → forest → wolfplain → ruins → rift，回满并保留会话；冒烟动作名 `DebugMap`）、`P` 推进主线（`DebugStory`）；`--start title|world|ending`、`--map ID`（town / forest / wolfplain / ruins / rift / m1_test_field）、`--spawn ID`；诊断行追加 `spirit= equip=atk/def/spd red= … map_id= main= side_active= side_done= keys= team= portals= trial= trial_wave= boss_phase= cut= interact=`；`--combat-log` 新增 M5 事件（`session-start / map-enter / door-enter / interact type=.. id=.. / talk npc=../ dialogue-done / quest-start / quest-ready / quest-complete / item-gain / item-use / chest-open / pickup / save-point / portal-unlock / portal-use / board-accept / board-turnin / side-accept / side-turnin / story … / escort deer-found|deer-delivered / trial-start|denied|wave|wave-clear|clear / altar-submit|missing / ambush-start|burst / domain-full-open / boss-phase|dash-start|dash-end|bolt-spawn|swords|hit|sword-miss / boss-dead / boss-defeated / ending-start / pack-cleared / debug-map / debug-story`）
- ✅ **HUD / 文本**：地图名 + 副标题条、任务面板、信物行、队友面板、Boss 血条、交互提示气泡、toast、Boss 战期间隐藏右上操作提示避免与 Boss 标题重叠；`SceneTexts` 统一注册 物品 / 任务 / 剧情 / 对话固定文本字形；标题底部 `v0.6.0 · M5 世界内容与主线`、暂停副标题、HUD 版本标记同步；`CMakeLists.txt` VERSION 0.6.0 + 7 个新源文件
- **验收**：✅ 通过 —— 见 README「M5 冒烟验证记录」与 `docs/screenshots/m5_*.png`（14 张）：新游戏云栖镇序章 → 组队 → 主线 9 段全链路（`quest-start/complete` 逐段核对）→ 围剿演出 → 三阶段 Boss → 结局演出 → 返回标题；门槛试炼四波通关得妖王令；遗迹宝箱 + 云栖镇商店买入 / 余额不足 / 购买成功 / 装备加成（`equip=4/0/0`）/ 关闭返回世界；走失的灵鹿 接取 → 护送 → 交付 全闭环（`side_done=1`、回春丹 ×3）；山新徽章接取；红名嘲讽；狼原徽章拾取；死亡 → 死亡界面 → 重登继承（`respawn=1 quest=main_s2 team=1 lv=1`）；`m1_test_field` legacy 回归（`legacy=1 team=3 wolf_pool=240/240`）。已知未覆盖：`side_chilian` 完整击杀闭环与「实机从 1 级纯手打到通关 30–60 分钟」的真人时长未在冒烟中验证（依调试键逐段推进核对）。

### M6 UI、存档与打磨（v0.7.0，2026-12-26）
- ✅ **M6-1 HUD**：在 M3–M5 已有的血条 / 灵力 / 经验 / 等级 / 任务追踪之上新增**左下小地图**（`WorldScene::DrawMinimap`：地图缩略图按瓦片主色调绘制 + 存档点 / 传送阵 / 宝箱 / NPC / 敌对红点 / 队友 / 玩家点位，`Tab` 开关并写入 `settings.json`、toast「小地图：显示 / 隐藏」、日志 `minimap=0|1`）与**新手引导气泡**（`DrawTutorial`：新游戏云栖镇 6 步——移动 → 与山新对话 → 攻击 → 闪避 → 传送 → 领域，逐步解锁，日志 `tutorial step=N/6`，完成后 toast「新手引导完成」；读档 / 死亡继承 / 中途地图 / legacy 关闭）。右下技能条与右上键位提示改为**动态键名**（`KeyDisplayName(InputMap::Key(..))`），交互提示同理（不再写死 `E / K / L`）；技能块加入图标（传送 / 领域，`art.icons`）。
- ✅ **M6-2 菜单与设置**：`TitleScene` 主菜单 4 项（开始游戏 / 读取存档 / 设置 / 退出游戏，W/S 选择，Enter 确认，Esc 退出，界面音效）；`PauseScene` 4 项（继续游戏 / 设置 / 返回标题 / 退出游戏）；`SettingsScene` 设置覆盖层（主音量 / 音效音量 / 音乐音量 / 显示模式 窗口 1280×720·全屏 / 小地图 显示·隐藏 / 键位设置… / 返回；键位页 12 个可重绑定动作 + 恢复默认键位 + 返回；Enter 捕获新按键、Esc 取消、冲突键自动清除、R 恢复默认；`core/Settings` 单例持久化 `<exe>/settings.json`，启动时 `Load → LoadDefaults → ApplyBindings → ApplyAudio → ApplyDisplay`）。`Game` 渲染改为固定 1280×720 `RenderTexture2D` + 窗口等比 letterbox（`FLAG_WINDOW_RESIZABLE`，全屏不拉伸）；新增 CLI `--load N` / `--new-slot N` / `--rebind Action=Key` / `--start load|settings`。
- ✅ **M6-3 存档读档**：`system/SaveSystem` 重写为 **3 槽位** `saves/slot1.json ~ slot3.json`（`version 0.7.0`：`dead / saved_at / play_seconds / map / map_name / pos / race / spirit / kills / team_formed / level / xp_pool / main_quest / side_done / inventory / quests / world`；`PeekSlot / WriteSlot / ReadSlot / DeleteSlot / FirstEmptySlot`）；`LoadScene` 读档菜单（3 槽位卡片：地图名、Lv、灵石、主线、支线数、时长、存档时间、死亡归零标记 / 损坏提示；W/S 选择、Enter 读档、R 两次确认删除、Esc 返回；置 `persist.fromLoad=true; activeSlot` → `world_respawn::Store` → `WorldScene` 恢复等级 / 经验池 / 灵石 / 击杀 / 位置 / 时长 / 背包装备 / 任务进度 / 世界标记）；存档点写入绑定槽位（未绑定取第一个空槽，全满覆盖最旧槽位），toast「存档完成 · 槽位 N」；**死亡归零写入当前槽位**（`dead=true`、Lv1 / 0 经验 / 0 灵石、回云栖镇传送阵，`DeathScene` 显示「归零已写入存档 · 槽位 N」）；`WorldPersist` 新增 `level / xpPool / mapId / posX / posY / fromLoad / activeSlot / playSeconds`。
- ✅ **M6-4 新手引导**：见 M6-1（气泡 + 6 步触发 + 存档 / 读档跳过）。
- ✅ **M6-5 美术替换**：`tools/gen_art.py`（PIL）生成 `assets/art/tileset.png`（256×64，16 瓦片按 `TileId` 顺序：草地 / 深草 / 土路 / 石板 / 水面 / 树 / 岩石 / 灌木 / 栅栏 / 石墙 / 花地 / 木桥 / 沙地 / 遗迹砖 / 石阶 / 密林）、`hero_xiaohei/xiaobai/agen/shanxin.png`（432×192：4 行朝向 × 9 列 = 待机 0-1 / 行走 2-5 / 攻击 6-8）、`icons.png`（192×64：9 道具 + 传送 / 领域 / 爪击）。`WorldScene::OnEnter` 优先加载 `art.tileset`（缺失回退占位图集）；`Player::Draw` / `Companion::Draw` 优先按状态取帧（受击闪白、受击抖动、闪避残影、死亡旋转淡出、倒地眩晕保留），缺失回退程序化绘制；`ShopScene` 货架与 `DrawSkillBar` 使用 `art.icons`。
- ✅ **M6-6 音频**：`tools/gen_music.py`（纯标准库）合成 3 首可循环 BGM（22050Hz 16bit 单声道）：`assets/bgm/town.wav`（云栖镇 22.9s）/ `explore.wav`（野外 25.0s）/ `boss.wav`（终战 20.9s）；`Assets` 新增 `PlayBgm(id, relPath)`（内存 WAV 播放、同曲不重头、`[bgm] play <id>`）/ `StopBgm` / `UpdateBgm`（每帧检查播完重播）/ `SetSfxMaster / SetBgmMaster`；切歌：标题 / 云栖镇 / 结局 → `town`，灵森林 / 狼原 / 古遗迹 / 裂隙（非 Boss 战）/ legacy → `explore`，Boss 战激活 → `boss`；设置里主音量 × 音效 / 音乐分别缩放；标题 / 菜单 / 读档 / 设置 / 商店复用 `heal / dodge / teleport` 界面音效。
- ✅ **版本与脚手架**：`Config.h kVersion 0.7.0 / kStageTag M6 UI、存档与打磨`；`CMakeLists.txt` VERSION 0.7.0 + 新增 `core/Settings.cpp`、`scene/LoadScene.cpp`、`scene/SettingsScene.cpp`；`SceneTexts::AllUiTexts` 注册设置 / 读档 / 引导 / 动态键名文案；标题页脚 `v0.7.0 · M6 UI、存档与打磨`、暂停副标题、HUD 版本标记同步。
- **验收**：✅ 通过 —— 见 README「M6 冒烟验证记录」与 `docs/screenshots/m6_*.png`（9 张：title / town_start / load / settings / settings_keys / pause / rebind / shop / forest）：标题 4 项主菜单与 BGM；新游戏云栖镇（美术瓦片 + 精灵帧 + 小地图 + 引导气泡 1/6）；移动 → 对话山新 → 攻击 → 闪避 → 传送 → 领域 六步 `tutorial step=1/6..6/6` 全通（同时 `quest-complete main_s0` / `team-formed allies=3` 回归通过）；存档点写 `saves/slot1.json`（`save-point ok=1 slot=1`）→ `--load 1` 恢复位置 / 槽位 / 引导关闭；死亡写档（`death-save ok=1 slot=1`、`dead=true`、`level=1`）→ 读档回云栖镇传送阵；标题 → 读取存档 → 选中槽位 1 → 读档进入世界（`load=1 slot=1`）；暂停 4 项 + 暂停 → 设置 → 返回 → 恢复；`--rebind Attack=K` 写入 `settings.json`（`Attack:75`、`Teleport` 冲突清空）且 HUD 提示 / 技能条变为「K 攻击 / 未绑定 传送 / 未绑定 传送」；商店图标与灵森林 `explore` BGM 截图。

### M7 测试与发布（v0.8.0，2026-12-26）
- ✅ **M7-1 单元测试**：`CMakeLists.txt` 拆出 `zsm_game` 静态库（35 个源文件，除 `main.cpp`），`zhongshengzhimen` 与 `zsm_tests`（`tests/test_main.cpp`）共用；`include(CTest)` + `add_test(NAME zsm_tests)`；`ctest --test-dir build --output-on-failure` **316 checks 全部通过**（约 0.3s）。7 组测试：Progression（种族被动 / 升级曲线 / 30% 经验表含人族 ×1.10 / Lv1·Lv3 属性 / 移速上限 / 暴击 Lv12 / 里程碑）、Combat（减伤 / 暴击 / 最低 1 点 / 扇形命中包含贴身必中）、DeathReset（`Inventory::ClearOnDeath` 保留关键·任务道具、`Player::Reset`、`RestoreProgress(1610)→Lv8` 满状态、`world_respawn` Store/Take/Clear）、RedName（仅人族 / 300s / 2s 后剩余 298s / 到期 `RedNameEnd` / 切非人族清除）、OutOfCombatRegen（脱战每秒回 1.5% 最大生命）、WolfPackPool（4 狼共享 240 血池 / 扣血同步 / `PackBindHit` 不掉池 / 池清零全死 / `DetachPack` 夹在 [1,60] / 非狼不挂池）、SaveSystem（空槽 / 写·预览·读全字段含 `notifiedPacks` / 死亡档 / 损坏非 JSON→`corrupted` / 截断 JSON / `{}` 缺省 / `DeleteSlot` 幂等 / `FirstEmptySlot` / `FormatPlayTime`·`NowTimestamp`；测试使用 `slot3` 并备份还原，不破坏玩家存档）。期间修复：首次运行失败的 2 项中牵出 M6 遗留 bug——`SaveSystem` 未序列化 `world.notified_packs`（已补写 / 读，旧档缺省空集）。
- ✅ **M7-2 数值平衡与手感调优**：`combat/Combat.h` 新增 `kHpRegenOutOfCombatPct = 0.015f`，`Player::Update` 脱战（`outOfCombat_ <= 0`）且存活时每秒回复最大生命 1.5%（不修改任何已有经验 / 攻防 / 价格 / Boss 数值）；新增 `tools/balance_report.py`（纯标准库，解析 `Enemy.cpp` 与五图 JSON）生成 `docs/BALANCE.md`：经验曲线、16 种敌人数值与 30% 经验表、五图经验总量（forest 345 / wolfplain 2418 / ruins 1977 / rift 2700，累计 7440 → Lv13）、主线门槛测算（Lv8 需清狼原约 52%）与 M7-2 调整记录。
- ✅ **M7-3 稳定性检查**：① `SaveSystem::WriteSlot` 改为先写 `slotN.json.tmp` 再原子 `rename` 替换（失败清理 tmp），存档 / 设置版本号统一取 `kVersion`；② 冒烟模式不启用 VSync 且 `SetTargetFPS(0)`，长时测试由分钟级降到秒级；③ 长时冒烟全部 exit=0：title 7200 帧 9.4s、town 10800 帧 17.3s（`tutorial=6`）、forest 7200 帧 16.5s、wolfplain 7200 帧 15.0s（AFK 被打死 → `scene=Death saved-slot=-1` 无崩溃）；④ 损坏数据恢复：`slot3.json` 写入非法 JSON / 截断 JSON → `scene=Load ... s2=corrupt`，`--load 3` 回退标题（`ok=0`）；`{}` → `s2=valid` 按默认值读档；缺失槽位 `--load 3` 回退标题；损坏 `settings.json` → `[settings] bad settings.json ... (using defaults)`，标题 / 设置正常启动（默认 master=80 sfx=85 music=60）；⑤ 冒烟回归 A–L 全部 exit=0：title、新手引导 6 步（`tutorial step=4/6..6/6`、`main=main_s1`）、存档点 slot1、`--load 1`、死亡写档、标题→读档、暂停→设置、`--rebind Attack=K`（code=75）、forest BGM、legacy 测试场、Boss 调试链（`ambush-burst` → `boss-phase 2→3` → `boss-dead` → `boss-defeated ending-in=2.2` → `ending-start`，持续 Confirm 直到结局）、`--start ending`。
- ✅ **M7-4 一键构建与发布包**：`build.bat` 扩展为 configure → build → `ctest --output-on-failure` → `python tools\package.py --check`（支持 `--no-test` / `--no-package`）；新增 `tools/package.py`（纯标准库：从 `CMakeLists.txt` 读版本号，打包 `build/bin/zhongshengzhimen.exe` + `assets/` + `README.md`，拒绝 `saves/`、`settings.json`、`quick.json`、`zsm_tests.exe`、`*.tmp`，`--check` 校验条目 / 必要文件 / CRC）；`CMakeLists.txt` 对 MinGW 可执行文件加 `-static -static-libgcc -static-libstdc++` 静态链接运行时，`objdump` 确认不再依赖 `libstdc++-6.dll` / `libgcc_s_seh-1.dll`；产物 `dist/zhongshengzhimen-v0.8.0-win64.zip`（36 个条目，原始 39.53MB → zip 20.67MB）；解压到临时目录、在仅含系统目录的 `PATH` 下运行标题 / 云栖镇冒烟均 exit=0，且运行后不生成多余文件。
- ✅ **截图**：`docs/screenshots/m7_title.png`（标题页脚 v0.8.0）、`m7_load_corrupt.png`（读档菜单 `s2=corrupt` 损坏槽提示）。
- **验收**：✅ 通过 —— `build.bat` 一键完成构建 + 单元测试（316 checks）+ 打包校验；`ctest` 0.29s 全通过；长时运行 / 损坏存档 / 损坏设置 / 全流程冒烟回归通过；双击 / 解压 `dist/zhongshengzhimen-v0.8.0-win64.zip` 内 exe 即可游玩（静态链接，不依赖 MinGW DLL）。
- ✅ **仓库发布与联网优化调研（2026-12-27）**：GitHub 创建公开仓库 `hu888-h/zhongshengzhimen` 并推送 v0.8.0（`main`，提交 `0860292`，含 `.gitignore`：忽略 `build/`、`dist/`、`saves/`、`settings.json` 等）；联网检索 raylib 官方模板 / raylib-extras RPGExample / raylib-arpg / IvyRPG / CMake 与 fonttools 文档等资料，对照本仓库产出 `docs/OPTIMIZATION.md`（P0：字体子集化 30.6MB、剔除 `raylib/examples` 56MB、GitHub Actions CI、小地图/地图层 RenderTexture 缓存；P1：BGM 改 Music 流式 + OGG、CMakePresets/LTO/strip、冒烟纳入 CTest、sanitizer/clang-tidy、存档 `.bak` 与版本迁移、LICENSE/NOTICE/图标/Release；P2：拆分 WorldScene、数值 JSON 化、渲染细节）。调研结论仅形成建议，尚未改代码。

## 三、二期可选

- 局域网联机
- 更多种族与技能树
- Boss 玩家系统（申请扮演 Boss）
- 手柄支持
- 地图编辑器 / Mod
- 按 `docs/OPTIMIZATION.md` 落地优化：字体子集化、CI、BGM 流式、小地图缓存、WorldScene 拆分等