# 众生之门（罗小黑战记 · 同人游戏）

把《罗小黑战记 · 众生之门篇》里的虚拟游戏《众生之门》做成 2D 俯视角动作冒险（Windows / C++20 / raylib 5.5）。

当前阶段：**M8 优化与扩展**（v0.9.0）—— 在 M7（v0.8.0，全部里程碑）之上落地一轮功能与工程优化：BGM 改为流式 `Music` + OGG（体积 2.9MB → 269KB）、小地图与地图层 RenderTexture 缓存、拆分 4488 行 `WorldScene` 为四文件、敌人数值表 `assets/data/enemies.json`、新功能「等级之眼」显示敌人等级、Xbox 手柄支持、启动界面小黑立绘重做（`assets/art/title_xiaohei.png`）、`CMakePresets.json` + Release LTO / gc-sections / strip（exe 3.66MB）、单元测试 8 组 340 checks、发布包 `dist/zhongshengzhimen-v0.9.0-win64.zip`。仓库：`https://github.com/hu888-h/zhongshengzhimen`。

## 构建

依赖（本机已装）：WinLibs MinGW-w64 g++ 16.1、CMake ≥ 3.24、Ninja；打包需要 PATH 中有 Python 3（仅标准库）。

```bat
build.bat
```

一键执行：configure → build → `ctest` 单元测试 → `python tools\package.py --check` 生成 `dist\zhongshengzhimen-v0.9.0-win64.zip`；加 `--no-test` 或 `--no-package` 可跳过对应步骤。

或手动（M8 起推荐 CMakePresets，release 预设与 `build.bat` 使用同一个 `build/` 目录，便于 `tools/package.py` 直接打包）：

```bat
cmake --preset release
cmake --build --preset release
ctest --preset release
python tools\package.py --check
:: 其它预设：debug（build/debug，无 LTO）、debug-asan（WSL gcc/clang）、ci（build/ci）
cmake --preset debug && cmake --build --preset debug && ctest --preset debug
```

等价的手动命令：`cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release`（默认 `ZSM_ENABLE_LTO=ON`，Release 下启用 LTO + `-Wl,--gc-sections -s`）。

产物：`build\bin\zhongshengzhimen.exe`（同级 `assets\` 已自动复制，含美术、BGM、地图、字体与音效；首次存档 / 改设置后在 exe 同级生成 `saves\` 与 `settings.json`）、单元测试 `build\bin\zsm_tests.exe`、发布包 `dist\zhongshengzhimen-v0.9.0-win64.zip`（解压后 `zhongshengzhimen.exe` + `assets\` + `README.md`，MinGW 运行时已静态链接，不依赖 `libstdc++-6.dll` / `libgcc_s_seh-1.dll`，也不含 `saves\` / `settings.json` / 测试程序）。

## 运行

```bat
build\bin\zhongshengzhimen.exe
:: 指定起始种族（默认 demon 妖族 小黑）
build\bin\zhongshengzhimen.exe --race human
:: 指定起始地图 / 出生点（M5）
build\bin\zhongshengzhimen.exe --map forest --spawn from_town
:: 直接看结局画面
build\bin\zhongshengzhimen.exe --start ending
:: 直接读取 1 号槽位 / 新游戏绑定 1 号槽位 / 临时改键（M6）
build\bin\zhongshengzhimen.exe --load 1
build\bin\zhongshengzhimen.exe --new-slot 1
build\bin\zhongshengzhimen.exe --rebind Attack=K
```

| 场景 | 操作 |
|---|---|
| 标题（M6） | `W` / `S`（或 ↑↓）选择 4 项主菜单：开始游戏 / 读取存档 / 设置 / 退出游戏；`Enter` / 空格 / 鼠标左键确认；`Esc` 退出 |
| 读取存档（M6） | `W` / `S` 选择 3 个槽位；`Enter` 读取；`R` 两次确认删除；`Esc` 返回标题。卡片显示地图名、Lv、灵石、主线、支线数、游玩时长、存档时间与「死亡归零后」标记 |
| 设置（M6） | 主页 7 行：`W` / `S` 选行，`A` / `D`（或 ←→）调音量（步长 5）/ 切显示模式（窗口 1280×720 · 全屏）/ 切小地图（显示 · 隐藏），`Enter` 进入「键位设置…」或「返回」，`Esc` 关闭；键位页：`W` / `S` 选 12 个动作之一，`Enter` 后按新键完成重绑定（`Esc` 取消；与其它动作冲突会自动解绑对方），`R` 恢复默认键位，`Esc` 返回。改动即时写入 `settings.json` 并生效 |
| 世界 · 移动 | `W A S D` / 方向键：八方向移动（圆形碰撞半径 10px，可贴墙滑动；移速由种族与等级决定：妖 220 / 人 210 / 兽 235） |
| 世界 · 战斗 | `J` / 鼠标左键：三段爪击（1.0 / 1.0 / 1.5 倍，第三段击退 90px；连段窗口 1.0s）；`Left Shift` / `空格`：闪避（0.22s 冲刺、0.25s 无敌、0.9s 冷却，可取消攻击前摇） |
| 世界 · 技能 | `K`：传送（朝面向瞬移 160px，可穿障碍；落点受阻沿反方向回退找空位；灵力 18 / 妖族 15.3；冷却 4s；落地无敌 0.2s）；`L`：灵质领域（半径 180 跟随自身 5s，敌人移速 −40% + 每 0.5s 0.3×ATK 伤害，自身减伤 30%；灵力 40 / 妖族 34；冷却 18s） |
| 世界 · 队友 | `Q`：队友指令循环 跟随 → 进攻 → 待命（默认跟随；进攻时三人索敌 320px 自动打怪放技能） |
| 世界 · 交互（M5） | `E`：与 66px 内最近的 NPC / 商店 / 告示牌 / 宝箱 / 拾取物 / 灵鹿 / 存档点 / 传送阵 / 试炼石门 / 祭坛交互（头顶会显示「E 交互 …」提示；门口 22px 自动切换地图）；`R`：吃回春丹（+40% 最大生命）；`T`：吃聚灵丹（+50 灵力） |
| 对话 / 商店（M5） | 对话：`E` / `Enter` / 空格 补全当前行 → 再按推进下一行；出现选项时 `W` / `S` 选择、`E` / `Enter` 确认。商店：`W` / `S` 选择货架、`Enter` 购买、`Esc` 离开。传送阵菜单：`W` / `S` 选目的地、`Enter` 传送、`Esc` 取消 |
| 世界 · 其它 | `Esc`：暂停；`Tab`：显示 / 隐藏左下小地图（M6，写入 `settings.json`）；`F1`：调试模式（开启后可用 F2–F10 / F12 / P）；右上角操作提示与右下技能条会按当前键位设置动态显示键名（M6） |
| 手柄（M8，Xbox 布局） | 左摇杆 / 十字键：移动（摇杆模拟量，死区 0.28）；`X`：攻击；`B`：闪避；`Y`：传送；`A`：确认 / 交互；`RB`：灵质领域；`LB`：队友指令；`RT` / `LT`：回春丹 / 聚灵丹；`Select`（Back）：显示 / 隐藏小地图；`Start`：暂停。最多 4 个手柄，取第一个已连接的手柄生效；启动日志 `[input] gamepad=N name=...`；手柄按键不参与键位重绑定（始终使用默认布局），菜单与对话同样可用十字键 + A 操作 |
| 调试模式（F1） | `F2` 循环当前图出生点 · `F3` 震屏 · `F4` 当前图死亡结算 · `F5` 结局画面（EndingScene）· `F6` 受伤 30 · `F7` 经验 +100 · `F8` 切换种族（妖族 → 人族 → 兽族）· `F9` 切换红名（仅人族）· `F10` 队友倒地测试（三名队友立即倒地）· **`F12` 循环切换五张地图（town → forest → wolfplain → ruins → rift）** · **`P` 主干线剧情一段（DebugStory：逐段完成主线并触发围剿 / Boss）**（legacy `m1_test_field` 中 F12 / P 无效） |
| 暂停（M6） | `W` / `S` 选择 4 项：继续游戏 / 设置 / 返回标题 / 退出游戏，`Enter` / 空格确认，`Esc` 继续；选「设置」在当前世界上叠加 `SettingsScene`，关闭后回到暂停菜单 |
| 死亡结算（M3 / M5 / M6） | 显示「死亡归零」归零前后 Lv / 经验 / 灵石；已绑定槽位时底部提示「归零已写入存档 · 槽位 N」（未绑定则「尚未绑定存档槽位 · 本次归零不会落盘」）；`Enter` 重新登录：等级 1 / 0 经验 / 0 灵石，清空消耗品与装备，**保留任务进度与关键 / 任务道具**，回到云栖镇传送阵旁（已组队则队友随行）；`Esc` 返回标题 |
| 结局（M5） | 4 段独白（`E` / `Enter` 推进，`Esc` 跳过）→ 字幕上滚（`E` / `Enter` 跳过）→ `Enter` 返回标题；播放 `town` BGM（M6） |

`Tab` 已改为小地图开关（M6）；`F11` 全屏改为在设置里切换显示模式。

### 核心规则（M3 已实现）

| 规则 | 实现 |
|---|---|
| 30% 经验 | 击杀任何「玩家」单位获得其经验池 30%：小妖学徒 110→+33、抢怪的玩家 230→+69、踏青玩家 / 狼 420→+126、赤练 1090→+327、鬼针 2280→+684；人族被动「学习力」再 ×1.10 |
| 成长 | 经验池累计推等级（Lv1–20，`need(L)=10L²+30`）；每级 HP+15 / 灵力+8 / 攻击+2.5 / 防御+1 / 移速+2（上限 260），Lv12 暴击 10% |
| 死亡归零 | 死亡 → 结算界面展示归零前后等级 / 经验 / 灵石 → 重新登录后回到 Lv1、0 经验、0 灵石 |
| 红名 | 仅人族击杀同族的「玩家」单位（踏青玩家 / 抢怪的玩家 / 守卫 / 赤练 / 鬼针）→ 红名 300 秒：名字与 HUD 变红并倒计时；守卫与踏青玩家主动敌对；到期自动解除 |
| 种族 | 人族：经验 ×1.10、可红名；妖族（小黑，默认）：灵力消耗 ×0.85、无红名；兽族：受击硬直 ×0.70。初始 HP / 灵力 / 攻 / 防 / 速 各异 |
| 玩家 NPC | 踏青玩家（中立，受击反击，会主动打附近的小妖 / 抢怪玩家 / 红名 NPC）、红名「赤练」「鬼针」（主动攻击，会追打踏青玩家）、出生镇守卫（仅对红名敌对）；NPC 打怪 / 互殴走外部目标，击杀按 30% 经验升级；所有敌人掉落灵石（靠近自动吸附拾取） |
| 狼群共享血条 | 狼群草甸 4 只狼共享 240 血池：命中任意一只只扣共享池，池清零前一只都不会死；清零瞬间全队同死并逐只结算 126 经验 + 掉落；顶部中央显示「狼群 血池 cur / max」；与同群其余成员拉开 >160px 的落单狼会携带至多 60 HP 脱离共享池 |

### 技能与队友（M4 已实现）

| 项 | 实现 |
|---|---|
| 传送 `K` | 朝面向瞬移 160px，可穿岩石 / 树木；前方落点受阻时沿反方向以 8px 步长回退（152 → 24px）找最近可站立点，全部受阻则失败（不扣灵力不进冷却，toast「传送失败：落点被阻挡」）；灵力不足 toast「灵力不足」；消耗 18（妖族 ×0.85 = 15.3）、冷却 4s（Lv5 起 3.2s）、落地无敌 0.2s、清空连段；仅待机 / 移动时可放 |
| 领域 `L` | 半径 180px（Lv15 起 216）跟随小黑，持续 5s（Lv8 起 6s）；展开首帧立即一跳，之后每 0.5s 一跳：范围内「敌对或已起仇恨」的敌人受 0.3×ATK 伤害（不硬直不打断，死亡照常结算；狼群直接扣共享池）并减速 40%；小黑在领域内所受伤害 ×0.7（日志 `domain=1`）；消耗 40（妖族 34）、冷却 18s；地面层青色圆环 + 16 旋转刻度 |
| 灵力 | 灵力条蓝青 190×6；每帧回复：战斗 / 受击后 3s 内 4/s，脱战 8/s；受击（含 F6）与造成伤害（爪击命中 / 领域命中）重置脱战计时 3s；玩家击杀 +10（`mp-kill-restore`，封顶），队友击杀不回灵 |
| 队友 | 小白（治疗 · 远程 260px）：普攻 0.8s，治愈 12s 为 240px 内血比例最低的存活队友 / 玩家回复 15% 最大 HP（含自己）；阿根（控场 · 近战 70px）：普攻 1.4s 附减速 20% 1s，缚藤 10s 使 320px 内目标定身 1.5s 并受 1.5×ATK；山新（远程 300px）：普攻 0.7s，道具投掷 8s 以目标为中心 120px 范围 1.8×ATK 爆炸（只波及敌对 / 已仇恨目标）。等级跟随玩家；数值 = 基础上限 + 成长×Lv（小白 70+10/9+1.5/防3+1、阿根 100+14/11+2/防4、山新 75+10/10+1.8/防3），暴击 5%×1.5 |
| `Q` 指令 | 跟随（默认，玩家身后 48px 错开槽位，距目标 >150px 时 ×1.35 追赶）→ 进攻（索敌 320px 内最近、有视线、距玩家 560px 内的敌对 / 已仇恨目标，追至 0.82×射程处开打并释放技能）→ 待命（原地不动）→ 跟随；每次切换 toast「队友指令：X」+ 日志 `team-command` |
| 倒地扶起 | 队友会被敌人挥击扇形波及（击退减半）：HP 归零倒地，头顶显示「倒地 Ns」；5s 后自动起身（`by=auto`，HP = 30% 上限、1s 无敌），玩家在 56px 内扶起速度 ×4（1.25s，`by=player`）；倒地期间不攻击不移动、不可再被击中。队友击杀不计玩家击杀、不给玩家 30% 经验、不触发红名、不回灵（掉落的灵石仍可被玩家拾取） |
| 寻路 | 队友直线被岩石 / 树木挡住时走瓦片网格 BFS 绕行；`F2` 调试传送时队友随行到玩家身后 |

### 世界内容与主线（M5 已实现）

**五张地图**（`assets/maps/*.json`，均由 `tools/gen_m5_maps.py` 确定性生成并做连通性 BFS 校验）：

| 地图 | 名称 | 尺寸（格） | 主要内容 |
|---|---|---|---|
| `town` | 云栖镇 | 40×24 | 新游戏起点。6 名 NPC（山新 / 小白 / 阿根 / 云栖镇长 / 守卫·阿青 / 守卫·阿石）、杂货铺、告示牌（支线接取 / 交付）、存档点、传送阵、通往灵森林 / 狼原的镇门；无敌人 |
| `forest` | 灵森林 | 60×36 | 14 只怪（小妖 / 野猪 / 强盗 / 狼等）。走失的灵鹿、灵鹿南出口（`deer_exit`）、山新徽章交付点（`shanxin_spot`）、传送阵、镇门、通往狼原的门 |
| `wolfplain` | 狼原 | 60×36 | 21 只怪，含 3 群共享血池狼群（4 / 5 / 6 只）与野猪、游荡玩家。高台上有「山新的徽章」拾取物；狼群警戒区触发提示；三处门户 + 传送阵 |
| `ruins` | 古遗迹 | 56×32 | 4 名玩家 NPC（赤练 / 鬼针 / 遗迹守卫 ×2）、3 个宝箱（门槛钥匙 / 灵石 ×120 / 回春丹）、门槛试炼石门、红名嘲讽触发区、通往裂隙台地与灵森林的门 |
| `rift` | 裂隙台地 | 48×28 | 终局地图。妖王祭坛（提交三件信物 → 触发围剿 → Boss 钧天）、存档点、传送阵、回古遗迹的门；场地中央为围剿演出与 Boss 战场 |

旧测试场 `m1_test_field` 保留为 legacy（`--map m1_test_field`，不启 M5 任务 / 剧情 / F12 / P）。

**交互物（`E`）**：NPC 对话、杂货铺、告示牌、宝箱（一次性：物品或灵石）、拾取物（山新的徽章）、灵鹿（开始护送）、存档点（回满 + 写 `saves/quick.json`）、传送阵（首次靠近解锁，之后弹菜单传送至已解锁的任意传送阵）、试炼石门（需门槛钥匙）、妖王祭坛（提交信物 / 缺口提示 / 再次调查开启围剿）。镇门 / 地图出口为 22px 自动切换。

**物品与装备**：

| 物品 | 类型 | 价格 | 效果 |
|---|---|---|---|
| 回春丹 | 消耗品 | 50 灵石 | `R` 回复 40% 最大生命 |
| 聚灵丹 | 消耗品 | 40 灵石 | `T` 回复 50 点灵力 |
| 铁爪 | 武器 | 200 灵石 | 攻击 +4（购买即装备） |
| 轻羽靴 | 饰品 | 300 灵石 | 移速 +15（购买即装备） |
| 护心镜 | 饰品 | 250 灵石 | 防御 +3（购买即装备） |
| 等级之眼 / 门槛钥匙 / 妖王令 / 山新的徽章 | 关键 / 任务道具 | — | 主线信物（山新赠予 / 遗迹宝箱 / 试炼通关）与徽章支线道具 |

杂货铺（云栖镇）：`W` / `S` 选择，`Enter` 购买（灵石不足或已装备时给出提示），`Esc` 离开。死亡重登时清空消耗品、武器与饰品，保留关键道具与任务道具。

**对话**：底部面板 + 说话人配色名牌与程序化头像（小黑 / 小白 / 阿根 / 山新 / 普通 NPC / 红名 / Boss / 无限 / 系统），打字机逐字显示（42 字/秒），每行按两次 `E` / `Enter`；可分叉选项（告示牌、传送菜单）。

**任务**：

| 主线「执行者考核·第三项」 | 目标 | 说明 |
|---|---|---|
| `main_s0` 与山新对话 | 与山新对话 | 完成得「等级之眼」，小白 / 阿根 / 山新入队 |
| `main_s1` 升到 3 级 | Lv3 | — |
| `main_s2` 击退狼群（任意一群） | 清空任意一群狼的共享血池 | — |
| `main_s3` 升到 8 级 | Lv8 | — |
| `main_s4` 讨伐红名玩家：赤练、鬼针 | 击败赤练与鬼针（队友击杀同样计入） | — |
| `main_s5` 通关古遗迹「门槛试炼」 | 击败第 4 波遗迹守卫 | — |
| `main_s6` 获得妖王令 | 持有妖王令 | 试炼通关发放 |
| `main_s7` 在妖王祭坛提交三件信物 | 等级之眼 + 门槛钥匙 + 妖王令，并在祭坛提交 | 提交后再调查祭坛触发围剿 |
| `main_s8` 击败钧天 | 击败 Boss 钧天 | 完成后进入结局 |

| 支线 | 接取 / 交付 | 目标 | 奖励 |
|---|---|---|---|
| 走失的灵鹿 `side_deer` | 告示牌接取与交付 | 在灵森林找到灵鹿并护送到南出口（离远会被拉回，不参与战斗） | 回春丹 ×3 |
| 悬赏：赤练 `side_chilian` | 告示牌接取与交付 | 击败红名「赤练」 | 灵石 300 |
| 山新的徽章 `side_badge` | 灵森林 `shanxin_spot` 山新处接取与交付 | 在狼原高台拾取山新的徽章 | 轻羽靴 ×1 |

**门槛试炼（古遗迹）**：需持门槛钥匙。四波连战：小妖 ×3 → 野猪 ×2 + 强盗 ×1 → 小妖 ×2 + 强盗 ×2 → 遗迹守卫（Lv8 HP260 ATK24 DEF8）；清完发放妖王令。

**终局围剿与 Boss 钧天**：祭坛提交信物后再次调查 → 清场并冻结赤霄 / 墨白 / 青岚 / 钧天 → 1.3s 演出 → 小白对话 → 领域全开，三名队友强制倒地 → 钧天登场。钧天 Lv15（HP900 / ATK42 / DEF16 / SPD185），顶部 Boss 血条带 70% / 35% 阶段刻度：

- 第一阶段：近战。
- 第二阶段（HP ≤ 70%）：随机冲锋斩（0.42s 520px/s，1.3×）或单发剑气弹（360px/s，0.8×）。
- 第三阶段（HP ≤ 35%）：攻速 ×1.30；三连剑气弹；每 4.2s 在玩家脚下布 3 个落剑圈（半径 64，0.75s 预警后 1.1× 结算）；领域内承伤 ×0.7。

击败钧天后 2.2s 进入结局场景：4 段独白 + 18 行字幕，`Enter` 返回标题。

### 界面、存档与打磨（M6 已实现，v0.7.0）

| 项 | 实现 |
|---|---|
| 3 槽位存档 | `<exe>/saves/slot1.json ~ slot3.json`（`version 0.7.0`）：死亡标记、存档时间、游玩秒数、种族、灵石、击杀、组队、等级、经验池、地图与坐标、主线 / 支线进度、背包、任务与世界标记。**存档点** `E`：回满 + 写入绑定槽位（未绑定取第一个空槽；全满覆盖 `saved_at` 最旧的槽）；**死亡归零**：若已绑定槽位则写 `dead=true` 的归零档（Lv1 / 0 经验 / 0 灵石 / 清空装备与消耗品 / 云栖镇传送阵），`DeathScene` 显示写入的槽位号 |
| 读档 | 标题 / 暂停 → 读取存档 → `LoadScene`（3 张卡片 + 删除确认）；或 CLI `--load N`。恢复等级 / 经验池 / 灵石 / 击杀 / 地图与坐标 / 游玩时长 / 背包装备 / 任务与世界进度；读到死亡档时在云栖镇传送阵出生；读档进入不启用新手引导 |
| 小地图 | 左下角 222×122 面板：按瓦片主色调缩略整张地图，叠加存档点 / 传送阵 / 宝箱 / 商店 / NPC、仇恨敌人红点、队友、玩家（带朝向）；`Tab` 开关并持久化，toast「小地图：显示 / 隐藏」 |
| 新手引导 | 新游戏在云栖镇启用 6 步气泡：移动 → 与山新对话 → 攻击 → 闪避 → 传送 → 展开灵质领域；严格按顺序推进，完成 toast「新手引导完成 · 开始你的众生之门之旅」；读档 / 死亡继承 / 其它地图 / legacy 不启用；小地图隐藏时气泡占用其位置 |
| 动态键名 | 右上操作提示、右下技能条、交互气泡全部读取当前键位设置（重绑定后立即变化，未绑定的动作显示「未绑定」）；技能条增加传送 / 领域图标 |
| 渲染与窗口 | 固定 1280×720 `RenderTexture2D` 渲染后按窗口大小等比 letterbox 输出（`FLAG_WINDOW_RESIZABLE`，窗口缩放 / 全屏不拉伸、不裁切）；`F11` 不再直接切全屏 |
| 音频 | 3 首循环 BGM：`town`（标题 / 云栖镇 / 结局）、`explore`（灵森林 / 狼原 / 古遗迹 / 裂隙 / legacy）、`boss`（Boss 战激活期间）；标题 / 菜单 / 读档 / 设置 / 商店复用 `heal / dodge / teleport` 界面音效；设置里主音量 × 音效 / 音乐音量即时生效 |
| 美术 | `assets/art/tileset.png`（16 种 64px 瓦片）替换程序化地面；小黑 / 小白 / 阿根 / 山新使用 4 向 × 9 列精灵帧（待机 / 行走 / 攻击，受击闪白、闪避残影、倒地旋转、死亡淡出保留）；`assets/art/icons.png` 用于商店货架与技能条。素材缺失时自动回退 M5 程序化图形 |

### 默认地图里的敌人 / 玩家 NPC（legacy `m1_test_field`，11 个）

| 名称（id） | 种族 | 位置 | Lv | HP | 攻 / 防 | 经验池 → 30% | 敌对方式 |
|---|---|---|---|---|---|---|---|
| 出生镇守卫 `guard_1` | 人 | 出生点西侧路面 (368, 400) | 5 | 180 | 16 / 6 | 0（不掉落） | 仅红名 / 受击 |
| 小妖学徒 `imp_1` | 妖 | 东侧大路 (1392, 400) | 2 | 55 | 8 / 1 | 110 → 33 | 视野内主动 |
| 小妖学徒 `imp_2` | 妖 | 湖东南原野 (1200, 784) | 2 | 55 | 8 / 1 | 110 → 33 | 视野内主动 |
| 抢怪的玩家 `bandit_1` | 人 | 古遗迹大厅 (1616, 560) | 3 | 70 | 10 / 2 | 230 → 69 | 主动 |
| 踏青玩家 `wanderer_1` | 人 | 湖西草地 (944, 976) | 4 | 95 | 13 / 3 | 420 → 126 | 中立，受击 / 红名才敌对 |
| 红名「赤练」`chilian` | 人 | 古遗迹东北 (1776, 432) | 7 | 220 | 20 / 6 | 1090 → 327 | 主动，红名 |
| 红名「鬼针」`guizhen` | 人 | 古遗迹东南 (1776, 592) | 9 | 290 | 26 / 8 | 2280 → 684 | 主动，红名（飞针 M5 接入） |
| 狼 `wolf_1..4` | 兽 | 狼群草甸 2×2 (1296/1328, 816/848) | 5 | 共享池 240（60/只） | 14 / 3 | 420 → 126 / 只 | 主动，共享血条 |

出生点（F2 循环顺序）：0 `start` 西北林口 → 1 `road_east` 东侧大路 → 2 `lake_bridge` 湖畔木桥 → 3 `ruin_gate` 古遗迹门前 → 4 `ruin_hall` 遗迹大厅 → 5 `wolf_meadow` 狼群草甸。

## 命令行参数

| 参数 | 说明 |
|---|---|
| `--smoke-test` | 冒烟测试：固定步长 1/60 渲染若干帧后退出，并打印栈顶场景诊断行 |
| `--frames N` | 冒烟测试帧数（默认 120） |
| `--screenshot PATH` | 冒烟测试结束时的截图保存路径（**需 ASCII 路径**，按 1280×720 渲染分辨率读回） |
| `--start title\|world\|ending\|load\|settings` | 起始场景（默认 `title`；`ending` 直接进入结局画面；`load` 在标题上叠加读档菜单；`settings` 直接打开设置覆盖层；M6） |
| `--map ID` | 起始地图（M5）：`town`（默认）/ `forest` / `wolfplain` / `ruins` / `rift` / `m1_test_field`（legacy 旧测试场） |
| `--spawn ID` | 起始出生点 id（M5 冒烟测试用；空 = 默认 `start` / `player_start`） |
| `--race demon\|human\|beast` | 起始种族（默认 `demon` 妖族 小黑；`human` 人族；`beast` 兽族） |
| `--load N` | 启动时读取 `saves/slotN.json` 并直接进入 `world`（1–3；M6；缺失 / 损坏则报错回退标题） |
| `--new-slot N` | 新游戏把本局绑定到槽位 N（1–3；存档点 / 死亡归零写入该槽；M6） |
| `--rebind Action=Key` | 临时把某动作重绑定到指定键（如 `--rebind Attack=K`；写入本次运行的键位设置并在结束后保存，与其它动作冲突会解绑对方；M6） |
| `--script "帧:动作:down\|up\|press;..."` | 冒烟测试输入脚本，事件在对应帧 `Update` 前注入（帧号从 0 起，仅 `--smoke-test` 生效；`press` 脉冲事件间隔需 ≥3–4 帧，按住类用 `down/up` 成对） |
| `--combat-log` | 向 stdout 打印 `[combat] f=..` 事件：攻击 / 闪避 / 仇恨·脱战 / `xp-gain` / `level-up` / `redname-start` / `redname-end` / `death-reset` / `wolf-pack-hit` / `wolf-pack-down`（队友击杀带 `by=ally`）/ `wolf-detach` / `drop-spawn` / `drop-collect` / `npc-attack` / `npc-kill` / `npc-levelup` / `debug-xp` / `debug-race` / `debug-red`；M4：`skill-teleport` / `skill-teleport-blocked` / `skill-teleport-nomp` / `skill-domain` / `skill-domain-nomp` / `domain-tick` / `domain-kill` / `domain-end` / `mp-kill-restore` / `team-command` / `ally-hit` / `ally-skill` / `ally-heal` / `ally-hurt` / `ally-down` / `ally-revive` / `ally-kill` / `debug-ally-down`，敌方命中玩家行末尾在领域内带 ` domain=1`；**M5 新增**：`session-start` / `map-enter` / `door-enter` / `interact type=.. id=..` / `talk npc=..` / `dialogue-done choice=..` / `story <名>` / `side-accept id=..` / `side-turnin id=..` / `board-accept id=..` / `board-turnin id=..` / `quest-start|quest-ready|quest-complete id=.. [main=1]` / `item-gain item=.. xN total=..` / `item-use item=..` / `spirit-gain +N total=..` / `team-formed allies=3` / `shop-open spirit=..` / `shop-close spent=.. purchases=..` / `save-point ok=.. path=..` / `portal-unlock id=..` / `portal-use to=map:spawn` / `pickup id=..` / `escort deer-found|deer-delivered` / `trial-denied reason=nokey` / `trial-start` / `trial-wave wave=.. count=..` / `trial-wave-clear wave=..` / `trial-clear` / `altar-missing missing=..` / `altar-submit` / `ambush-start map=.. center=(..)` / `ambush-burst killed=..` / `domain-full-open` / `boss-phase phase=.. hp=..` / `boss-dash-start|boss-dash-end` / `boss-bolt-spawn n=..` / `boss-swords n=3` / `boss-sword-miss` / `boss-hit tag=dash|bolt|sword dmg=.. crit=.. hp=../..[ domain=1][ KILL]`（闪避时 `boss-hit tag=.. dodged`）/ `boss-dead` / `boss-defeated ending-in=2.2` / `ending-start` / `pack-cleared pack=..` / `debug-death-reset` / `debug-map from=.. to=..` / `debug-story stage=..` |
| `--help` | 显示帮助 |

动作名（区分大小写）：`MoveUp MoveDown MoveLeft MoveRight Attack Teleport Domain Dodge Interact TeamCommand QuestPanel Confirm Pause ToggleFullscreen DebugOverlay DebugTeleport DebugShake DebugDeath DebugEnding DebugHurt DebugXp DebugRace DebugRed DebugAlly UseHeal UseMp DebugMap DebugStory`（M5 新增 `UseHeal` R / `UseMp` T / `DebugMap` F12 / `DebugStory` P）。

诊断行字段：基础 `map= player= tile= camera= shake= blocked= debug= state= hp= combo= kills= enemies= lv= race= xp= pool= mp= spirit= red= wolf_pool=`；M4 追加 `tp_cd= domain_cd= domain= out= team= allies= ally_hp= ally_revive= ally_pos=`；M5 追加 `equip=<武器攻/饰品防/饰品速加成>`、`map_id=<地图 id>`、`main=<当前主线 id|none>`、`side_active=<进行中或可交付支线数>`、`side_done=<已完成支线数>`、`keys=<关键+任务道具数>`、`portals=<已解锁传送阵数>`、`trial=<试炼中 0/1>`、`trial_wave=<当前波次>`、`boss_phase=<0–3>`、`cut=<演出中 0/1>`、`interact=<当前可交互物 id|->`（`mp` 显示一位小数）；**M6 追加** `minimap=<0/1>`、`tutorial=<0–6，6=完成或未启用>`、`slot=<绑定槽位 1–3|0>`、`play=<游玩秒数>`、`bgm=<town|explore|boss|->`。其它场景诊断：`scene=Title selected=n`、`scene=Pause selected=n`、`scene=Load selected=n s0=normal|dead|empty|c... s1=.. s2=..`、`scene=Settings page=main|keys row=n master=.. sfx=.. music=.. fullscreen=.. minimap=.. capturing=.. keys=..`、`scene=Death saved-slot=n`（0 = 未写档）。

### M8 优化与扩展（v0.9.0）

| 项 | 实现 |
|---|---|
| 联网调研 + 新功能「等级之眼」 | 检索 GitHub / Gitee / 设定文（`ewanqian/portal-of-all-beings` 为 JS 文本游戏，无 C++ 可复用；话本 / 搜狐 / B站 众生之门规则文：死亡归零、红名、30% 经验、狼族十米共享血条、Lv10「等级之眼」可见他人等级等）。落地：`Enemy::Draw(bool showLevel)` 名牌默认只显示名字，持有「等级之眼」（`Inventory::has_eye()`）时才追加 ` Lv%d`；`WorldScene::DrawEntities` 传入该标志，Boss 名牌同步遵循 |
| BGM 流式 Music + OGG | `tools/convert_bgm_ogg.py` 用 `soundfile` 把 3 首 BGM 压成 Vorbis OGG（`assets/bgm/{town,explore,boss}.ogg`，71K / 89K / 109K；原 WAV 2.9MB 已删除），`Assets` 改为 `LoadMusicStreamFromMemory` + `loop` + 每帧 `UpdateMusicStream` + `SetMusicVolume`（内存缓冲避开中文路径 `fopen`），`PlayBgm` 调用方改用 `.ogg` |
| 小地图 / 地图层缓存 | `TileMap::EnsureLayerCache` 预渲染整图 ground + decor 到 RenderTexture，`Draw` 每帧 1 次 `DrawTextureRec`（失败回退逐格）；`WorldScene::EnsureMinimapCache` 按地图 id 烘焙小地图底图，`DrawMinimap` 只贴 1 次图 + 画动态点位；统一在 `WorldScene::Update` 开头 `EnsureRenderCaches()` 烘焙（非 `BeginTextureMode` 嵌套） |
| 拆分 WorldScene | `WorldScene.cpp` 1600 行（生命周期 / 更新 / 世界绘制）· `WorldSceneHud.cpp`（HUD / 小地图 / 调试面板 / 缓存）· `WorldSceneM5.cpp` 1480 行（M5 逻辑）· `WorldSceneM5Draw.cpp`（M5 物件绘制 + 任务 / Boss / 演出 HUD）；编译零警告 |
| 启动界面小黑立绘 | `assets/art/title_xiaohei.png`（透明底 640×640，含灵力光球），`TitleScene::DrawXiaoheiArt`：落地投影 + 背光柔光 + 呼吸轻浮 + 开场淡入，纹理缺失自动回退程序化 `DrawCat`；截图 `docs/screenshots/m8_title.png` |
| 敌人数值表 JSON 化 | `assets/data/enemies.json`（16 条完整定义）；`Enemy.cpp` 首次访问通过 `Assets::LoadJson` 加载，字段缺失 / 非法时打印警告并回退内置 `kDefs`；`EnemyDefsFromJson()` 供单测；`tools/balance_report.py` 改为读 JSON 重生 `docs/BALANCE.md` |
| 手柄支持 | `Input` 增加 Xbox 布局默认映射（摇杆 / 十字键移动 + A/X/B/Y + RB/LB + RT/LT + Select/Start），`MoveAxis` 支持摇杆模拟量并归一化；启动打印 `[input] gamepad=N name=...` |
| CMakePresets + LTO + strip | `CMakePresets.json`（release / debug / debug-asan / ci）；Release 下 `CheckIPOSupported` 启用 LTO，MinGW 加 `-ffunction-sections -fdata-sections` 与 `-Wl,--gc-sections -s`；`zhongshengzhimen.exe` 3.66MB、`zsm_tests.exe` 2.68MB（无调试段 / 符号表） |
| 测试与发布包 | 单元测试新增 `TestEnemyDefsJson`，共 **8 组 340 checks** 全通过；`dist/zhongshengzhimen-v0.9.0-win64.zip`（`build.bat` 一键构建 + 测试 + 打包校验）；截图 `docs/screenshots/m8_title.png`、`m8_world_town.png`、`m8_load_corrupt.png` |

以下为 M8 冒烟验证示例（`v0.9.0`）：

```powershell
$exe = "D:\ai\罗小黑战记\build\bin\zhongshengzhimen.exe"
# 标题：小黑立绘 + 页脚 v0.9.0 · M8 优化与扩展 + [bgm] play town
& $exe --smoke-test --start title --frames 70 --screenshot C:\temp\m8_title.png
# 云栖镇：地图层缓存 + 小地图缓存 + [enemies] loaded 16 defs from data/enemies.json
& $exe --smoke-test --start world --map town --frames 60 --screenshot C:\temp\m8_world_town.png
# F12 连续切换五图（town → forest → wolfplain → ruins → rift），逐图重建地图层 / 小地图缓存
& $exe --smoke-test --start world --map town --frames 360 --combat-log --script "15:DebugOverlay:press;60:DebugMap:press;120:DebugMap:press;180:DebugMap:press;240:DebugMap:press"
# 灵森林移动 + 攻击 + 闪避（enemies.json 数值 + OGG BGM）
& $exe --smoke-test --start world --map forest --frames 240 --combat-log --script "20:MoveRight:down;90:MoveRight:up;100:Attack:press;130:Attack:press;160:Attack:press;190:Dodge:press"
# 单元测试（8 组 340 checks）
& "D:\ai\罗小黑战记\build\bin\zsm_tests.exe"
```

### 测试与发布（M7 已实现，v0.8.0）

| 项 | 实现 |
|---|---|
| 单元测试 | `tests/test_main.cpp` 链接 `zsm_game` 静态库（除 `main.cpp` 外的 35 个源文件），CTest 目标 `zsm_tests`，**7 组 316 checks** 约 0.3s 全通过：Progression（种族被动 / need·Cumulative·LevelForXp / 30% 经验表含人族 ×1.10 / 属性 / 移速上限 260 / 暴击 Lv12 / 里程碑）、Combat（减伤 / 暴击 / 最低 1 点 / 扇形命中含贴身必中）、DeathReset（`ClearOnDeath` 保留关键·任务道具清消耗品装备 / `Reset` 归零 / `RestoreProgress(1610)` → Lv8 / `world_respawn`）、RedName（仅人族 / 300s / 到期事件 / 切非人族清除）、OutOfCombatRegen、WolfPackPool（共享血池 240 / `PackBindHit` 不掉池 / 池清零全死 / `DetachPack` 夹在 [1,60] / 非狼不挂池）、SaveSystem（使用 `slot3` 草稿槽并备份还原：空槽 / 写·预览·读全字段含 `notifiedPacks` / 死亡档 / 损坏与截断 JSON → `corrupted` / `{}` 缺省 / 删除幂等 / 首空槽 / 时间格式） |
| 平衡调优 | 新增脱战回血：`kHpRegenOutOfCombatPct = 0.015`，脱战 3s 后每秒回复最大生命 1.5%（不修改既有经验 / 攻防 / 价格 / Boss 数值）；`tools/balance_report.py` 解析 `Enemy.cpp` 与五图 JSON 生成 `docs/BALANCE.md`（经验曲线、16 种敌人数值 + 30% 经验表、五图经验总量累计 7440 → Lv13、Lv8 主线门槛需清狼原约 52%） |
| 稳定性 | 存档先写 `slotN.json.tmp` 再原子 `rename`；修复 `SaveSystem` 未序列化 `world.notified_packs` 的 M6 遗留 bug；`Settings` / `SaveSystem` 写入版本统一 `kVersion`；冒烟模式去 VSync（`SetTargetFPS(0)`）；长时冒烟 7200–10800 帧（title / town / forest / wolfplain AFK 死亡）全部 exit=0；`slot3.json` 非法 JSON / 截断 → 读档菜单 `s2=corrupt`、`--load 3` 回退标题；`{}` 按默认值读档；损坏 `settings.json` 回退默认设置（80 / 85 / 60） |
| 一键构建与发布包 | `build.bat`：configure → build → `ctest --output-on-failure` → `python tools\package.py --check`。`tools/package.py` 生成 `dist\zhongshengzhimen-v0.8.0-win64.zip`（36 条目，39.53MB → 20.67MB），内含 `zhongshengzhimen.exe` + `assets\` + `README.md`，排除 `saves\`、`settings.json`、`quick.json`、`zsm_tests.exe`；MinGW 可执行文件 `-static -static-libgcc -static-libstdc++`，解压后在仅系统 PATH 下 title / town 冒烟 exit=0 |

以下为 M7 冒烟与打包验证示例（`v0.8.0`；截图 `docs/screenshots/m7_title.png`、`m7_load_corrupt.png`）：

```powershell
$exe = "D:\ai\罗小黑战记\build\bin\zhongshengzhimen.exe"
# 标题页脚 v0.8.0 · M7 测试与发布
& $exe --smoke-test --start title --frames 90 --screenshot C:\temp\m7_title.png
# 单元测试（也可直接 ctest --test-dir build --output-on-failure）
& "D:\ai\罗小黑战记\build\bin\zsm_tests.exe"
# 长时稳定：town 10800 帧（约 17s，无 VSync）
& $exe --smoke-test --start world --frames 10800 --combat-log --script "5:MoveRight:down;25:MoveRight:up;28:MoveUp:down;46:MoveUp:up;50:Interact:press;52:Confirm:press"
# 损坏存档：slot3 写 "{ broken json !!" 后打开读档菜单 → scene=Load selected=0 s0=empty s1=empty s2=corrupt；--load 3 → ok=0 回退标题
& $exe --smoke-test --start load --frames 40 --combat-log
# Boss 调试链到结局（F1 + P×8 → 持续 Confirm 至对话结束 → P×4 → ending-start）
& $exe --smoke-test --start world --frames 900 --combat-log --script "10:DebugOverlay:press;20:DebugStory:press;50:DebugStory:press;80:DebugStory:press;110:DebugStory:press;140:DebugStory:press;170:DebugStory:press;200:DebugStory:press;230:DebugStory:press;470:Confirm:press;500:DebugStory:press;540:DebugStory:press;580:DebugStory:press;620:DebugStory:press;660:DebugStory:press;700:DebugStory:press;740:DebugStory:press;780:DebugStory:press;820:DebugStory:press;860:DebugStory:press;480:Confirm:press;500:Confirm:press;520:Confirm:press;540:Confirm:press;560:Confirm:press;580:Confirm:press;600:Confirm:press;620:Confirm:press;640:Confirm:press;660:Confirm:press;680:Confirm:press;700:Confirm:press;720:Confirm:press;740:Confirm:press;760:Confirm:press;780:Confirm:press;800:Confirm:press;820:Confirm:press;840:Confirm:press;860:Confirm:press;880:Confirm:press"
# 一键构建 + 测试 + 打包
cmd /c build.bat
```

以下为 M6 回归示例（`v0.7.0`；截图先存 ASCII 临时目录再复制到 `docs/screenshots/`）：

```powershell
$exe = "D:\ai\罗小黑战记\build\bin\zhongshengzhimen.exe"
# 标题主菜单（4 项 + 页脚 v0.7.0 + [bgm] play town）
& $exe --smoke-test --start title --frames 90 --screenshot C:\temp\m6_title.png
# 新游戏云栖镇（瓦片 / 精灵 / 小地图 / 新手引导 1/6）
& $exe --smoke-test --start world --frames 30 --screenshot C:\temp\m6_town_start.png
# 新手引导 6 步：移动 → 与山新对话（E + Confirm×N）→ 攻击 → 闪避 → 传送 → 领域
& $exe --smoke-test --start world --frames 280 --combat-log --script "5:MoveRight:down;25:MoveRight:up;28:MoveUp:down;46:MoveUp:up;50:Interact:press;52:Confirm:press;55:Confirm:press;58:Confirm:press;61:Confirm:press;64:Confirm:press;67:Confirm:press;70:Confirm:press;73:Confirm:press;76:Confirm:press;79:Confirm:press;82:Confirm:press;85:Confirm:press;88:Confirm:press;91:Confirm:press;94:Confirm:press;97:Confirm:press;100:Confirm:press;103:Confirm:press;106:Confirm:press;109:Confirm:press;112:Confirm:press;115:Confirm:press;118:Confirm:press;121:Confirm:press;160:Attack:press;180:Dodge:press;200:Teleport:press;230:Domain:press"
# 存档点写档（--new-slot 1 → slot1.json）与读档（--load 1）
& $exe --smoke-test --start world --new-slot 1 --frames 70 --combat-log --script "5:MoveLeft:down;34:MoveLeft:up;36:MoveDown:down;55:MoveDown:up;62:Interact:press"
& $exe --smoke-test --start world --load 1 --frames 30 --combat-log
# 死亡归零写档：先存档，再 F1 + F4 → death-save slot=1、scene=Death saved-slot=0；再 --load 1 回云栖镇传送阵
& $exe --smoke-test --start world --new-slot 1 --frames 90 --combat-log --script "5:MoveLeft:down;34:MoveLeft:up;36:MoveDown:down;55:MoveDown:up;62:Interact:press;70:DebugOverlay:press;80:DebugDeath:press"
& $exe --smoke-test --start world --load 1 --frames 30 --combat-log
# 标题 → 读取存档 → 选择 1 号槽 → 读档进入世界（[load] slot=1 ok=1 map=town lv=1）
& $exe --smoke-test --start title --frames 80 --combat-log --script "10:MoveDown:press;16:Confirm:press;30:Confirm:press"
# 设置主页 / 键位页；暂停 → 设置 → 返回
& $exe --smoke-test --start settings --frames 40 --screenshot C:\temp\m6_settings.png
& $exe --smoke-test --start settings --frames 50 --script "10:MoveDown:press;12:MoveDown:press;14:MoveDown:press;16:MoveDown:press;18:MoveDown:press;20:Confirm:press"
& $exe --smoke-test --start world --frames 60 --combat-log --script "10:Pause:press;20:MoveDown:press;26:Confirm:press;34:Pause:press"
# CLI 临时改键：Attack=K → settings.json Attack[75,-1000]、Teleport[0,0]；HUD 显示「K 攻击 · 未绑定 传送」
& $exe --smoke-test --start world --frames 30 --rebind Attack=K --screenshot C:\temp\m6_rebind.png
# 灵森林：explore BGM + 瓦片 / 小地图
& $exe --smoke-test --start world --map forest --frames 30 --combat-log --screenshot C:\temp\m6_forest.png
```

**M6 冒烟验证记录**（2026-12-26，全部通过）：

1. 标题：`[bgm] play town`，主菜单 4 项与页脚 `v0.7.0 · M6 UI、存档与打磨` 正确（`m6_title.png`）。
2. 新游戏云栖镇 30 帧：瓦片 / 角色精灵 / 小地图 / 引导 1/6 / 技能条图标正常，`session-start ... load=0 slot=0 lv=1`、`tutorial=0`、`bgm=town`（`m6_town_start.png`）。
3. 引导全链：`tutorial step=1/6..6/6` 依次触发，完成后 toast；期间 `talk shanxin → team-formed allies=3 → quest-complete main_s0 → quest-start main_s1` 回归正常。
4. 存档点：`save-point ok=1 slot=1 path=...\saves\slot1.json`；`--load 1` → `[load] slot=1 ok=1 source=cli`、`session-start ... respawn=1 load=1 slot=1`、位置与时长恢复、`tutorial=6`。
5. 死亡写档：`F1 + F4` → `death-save ok=1 slot=1`、`scene=Death saved-slot=0`，`slot1.json` 为 `dead:true, level:1, xp_pool:0`；`--load 1` 后在云栖镇 `portal` 出生、`tutorial=6`。
6. 标题 → 读取存档（`scene=Load selected=0 s0=dead ...`）→ `Enter` → 读死亡档进入世界（`m6_load.png`）。
7. 设置 / 键位页切换、暂停 → 设置 → `Esc` 返回均正常（`m6_settings.png`、`m6_settings_keys.png`、`m6_pause.png`）。
8. `--rebind Attack=K` → `[settings] cli-rebind action=Attack key=K code=75`，HUD 变为「K 攻击 · 未绑定 传送」、技能条「未绑定 传送」（`m6_rebind.png`）。
9. 云栖杂货铺显示 `icons.png` 图标（`m6_shop.png`）；`--map forest` 输出 `[bgm] play explore`（`m6_forest.png`）。

以下为 M5 冒烟回归示例（v0.6.0 写入，命令仍可用于回归；`--start title` 已变为 4 项主菜单，标题确认改为先选「开始游戏」）：

```powershell
$exe = "D:\ai\罗小黑战记\build\bin\zhongshengzhimen.exe"
# 标题截图（v0.6.0 · M5 世界内容与主线）
& $exe --smoke-test --start title --frames 90 --screenshot C:\temp\m5_title.png
# 新游戏云栖镇：session-start quest=main_s0 + quest-start
& $exe --smoke-test --start world --frames 90 --combat-log --screenshot C:\temp\m5_town_start.png
# 序章：走到山新对话 → quest-complete main_s0 → team-formed allies=3 → quest-start main_s1
& $exe --smoke-test --start world --frames 240 --combat-log --script "5:MoveUp:down;23:MoveUp:up;26:MoveRight:down;44:MoveRight:up;46:Interact:press;50:Confirm:press;70:Confirm:press;90:Confirm:press;110:Confirm:press;130:Confirm:press;150:Confirm:press;170:Confirm:press;190:Confirm:press;210:Confirm:press;230:Confirm:press"
# 主线调试链 + 围剿 + Boss：F1 + P×8 → 对话 Confirm → ambush-burst / domain-full-open → 钧天激活；再 P×4：phase2 → phase3 → boss-dead → ending-in=2.2
& $exe --smoke-test --start world --frames 760 --combat-log --script "10:DebugOverlay:press;20:DebugStory:press;50:DebugStory:press;80:DebugStory:press;110:DebugStory:press;140:DebugStory:press;170:DebugStory:press;200:DebugStory:press;230:DebugStory:press;250:Confirm:press;300:Confirm:press;350:Confirm:press;400:Confirm:press;450:Confirm:press;520:DebugStory:press;560:DebugStory:press;600:DebugStory:press;640:DebugStory:press"
# 告示牌接支线（town：左 44 帧、上 26 帧 → E → Confirm ×3）：board-accept id=side_deer → quest-start id=side_deer
& $exe --smoke-test --start world --frames 150 --combat-log --script "5:MoveLeft:down;49:MoveLeft:up;52:MoveUp:down;78:MoveUp:up;85:Interact:press;105:Confirm:press;110:Confirm:press;115:Confirm:press"
# 灵森林灵鹿护送（from_town → 鹿 → 南出口）：escort deer-found → deer-delivered
& $exe --smoke-test --start world --map forest --spawn from_town --frames 520 --combat-log --script "5:MoveRight:down;92:MoveRight:up;95:MoveDown:down;182:MoveDown:up;185:MoveLeft:down;194:MoveLeft:up;200:Interact:press;215:Confirm:press;220:Confirm:press;225:Confirm:press;230:Confirm:press;245:MoveRight:down;377:MoveRight:up;380:MoveDown:down;415:MoveDown:up;430:Confirm:press;435:Confirm:press;440:Confirm:press;445:Confirm:press"
# 遗迹宝箱 → 回城商店购买：chest_key +30 → chest_gold +120 → F12×2 回 town → 杂货铺买 回春丹×2 / 余额不足 / 聚灵丹 → spirit=10 spent=140 purchases=3
& $exe --smoke-test --start world --map ruins --spawn chest_view --frames 262 --combat-log --screenshot C:\temp\m5_shop_buy.png --script "5:MoveLeft:down;14:MoveLeft:up;20:Interact:press;25:MoveRight:down;86:MoveRight:up;95:Interact:press;105:DebugOverlay:press;112:DebugMap:press;120:DebugMap:press;124:DebugOverlay:press;130:MoveRight:down;164:MoveRight:up;167:MoveDown:down;175:MoveDown:up;182:Interact:press;190:Confirm:press;196:MoveDown:press;202:Confirm:press;208:MoveDown:press;214:Confirm:press;220:MoveDown:press;226:Confirm:press;232:MoveDown:press;238:Confirm:press;244:MoveDown:press;250:Confirm:press"
# 狼原徽章拾取（badge_view → 右 18 帧 → 上 18 帧 → E）：pickup id=badge_shanxin → item-gain shanxinbadge
& $exe --smoke-test --start world --map wolfplain --spawn badge_view --frames 100 --combat-log --script "5:MoveRight:down;23:MoveRight:up;26:MoveUp:down;44:MoveUp:up;52:Interact:press"
# 灵森林山新徽章接取（shanxin_view 右移）：story shanxin-offer → side-accept id=side_badge
& $exe --smoke-test --start world --map forest --spawn shanxin_view --frames 60 --combat-log --script "5:MoveRight:down;7:MoveRight:up;15:Confirm:press;20:Confirm:press;25:Confirm:press;30:Confirm:press;35:Confirm:press"
# 结局画面（120 帧停在独白第 1 段）；Confirm×4 → 字幕 → 跳过 → 返回标题
& $exe --smoke-test --start ending --frames 120 --screenshot C:\temp\m5_ending.png
& $exe --smoke-test --start ending --frames 130 --script "10:Confirm:press;20:Confirm:press;30:Confirm:press;40:Confirm:press;60:Confirm:press;80:Confirm:press"
# 死亡归零 → 重新登录继承（town，F1 + F7×2 升 Lv3 + P 完成 main_s0..s2 + F4 + Confirm）：session-start respawn=1 quest=main_s2 team=1 lv=1
& $exe --smoke-test --start world --frames 140 --combat-log --script "10:DebugOverlay:press;20:DebugXp:press;30:DebugXp:press;40:DebugStory:press;60:DebugDeath:press;80:Confirm:press"
# legacy 回归：m1_test_field
& $exe --smoke-test --start world --map m1_test_field --frames 60 --combat-log
```

以下为 M1–M4 回归示例（原基于旧测试场；现在运行请统一追加 `--map m1_test_field`）：

```powershell
$exe = "D:\ai\罗小黑战记\build\bin\zhongshengzhimen.exe"
# M4 传送回退：起点朝右 K，前方 160px 落岩石 → 回退 32px 落到 (592,400)
& $exe --smoke-test --start world --combat-log --frames 30 --script "5:Teleport:press"
# M4 穿岩传送 + 冷却 + 落地无敌 + 小白治愈：走到 588.7 → K 穿岩到 748.7；第 48 帧 F6 被无敌挡掉，第 62 帧 F6 命中并触发 ally-heal +16
& $exe --smoke-test --start world --combat-log --frames 90 --script "0:MoveRight:down;34:MoveRight:up;36:Teleport:press;40:Teleport:press;46:DebugOverlay:press;48:DebugHurt:press;62:DebugHurt:press"
# M4 领域：road_east 后 L，10 跳每跳 4 伤、减速 40%、领域内受伤 ×0.7（domain=1）、第 317 帧 domain-end
& $exe --smoke-test --start world --combat-log --frames 420 --script "2:DebugOverlay:press;4:DebugTeleport:press;10:Domain:press"
# M4 进攻指令：Q → attack 当帧三人齐击击杀 imp_1（ally-hit / ally-skill / ally-kill，kills=0 xp=0）
& $exe --smoke-test --start world --combat-log --frames 30 --script "2:DebugOverlay:press;4:DebugTeleport:press;8:TeamCommand:press"
# M4 进攻狼群草甸：F2×5 → Q → 队友清空 240 血池（wolf-pack-down … by=ally，kills=0）
& $exe --smoke-test --start world --combat-log --frames 400 --script "2:DebugOverlay:press;4:DebugTeleport:press;6:DebugTeleport:press;8:DebugTeleport:press;10:DebugTeleport:press;12:DebugTeleport:press;14:TeamCommand:press"
# M4 队友倒地 / 扶起：F10 → 小白 / 阿根 1.25s、山新 5s 自动起身；玩家左移靠近山新后 1.25s 扶起（by=player）
& $exe --smoke-test --start world --combat-log --frames 130 --script "2:DebugOverlay:press;5:DebugAlly:press;10:MoveLeft:down;30:MoveLeft:up"
# M4 灵力不足（兽族灵力 45）：Teleport → DomainNoMp；Domain → TeleportNoMp
& $exe --smoke-test --start world --race beast --frames 20 --combat-log --script "5:Teleport:press;8:Domain:press"
& $exe --smoke-test --start world --race beast --frames 20 --combat-log --script "5:Domain:press;8:Teleport:press"
# M4 玩家击杀回灵（兽族 L + 爪击 + 领域跳伤击杀 imp_1）→ mp-kill-restore +10
& $exe --smoke-test --start world --race beast --frames 170 --combat-log --script "2:DebugOverlay:press;4:DebugTeleport:press;8:Domain:press;12:Attack:press;26:Attack:press;40:Attack:press;54:Attack:press"
# M4 寻路：走到岩石西侧 (598,400) K 穿岩到 (758,400)，队友自动绕过岩石
& $exe --smoke-test --start world --combat-log --frames 420 --script "0:MoveRight:down;45:MoveRight:up;50:Teleport:press"
# 击杀 imp_1（+33 经验 / 掉 8 灵石）→ F7 经验 +100 升 Lv3（池 133，hp140 atk19 def4 spd224 mp86）
& $exe --smoke-test --start world --combat-log --frames 180 --script "2:DebugOverlay:press;4:DebugTeleport:press;14:Attack:press;34:Attack:press;54:Attack:press;74:Attack:press;94:Attack:press;114:Attack:press;160:DebugXp:press"
# 死亡归零：接上 F6 打到死 → DeathScene 显示 Lv3 / 经验 133 / 灵石 8 → 等级 1 / 经验 0 / 灵石 0
& $exe --smoke-test --start world --combat-log --frames 360 --screenshot C:\temp\m3_death.png --script "2:DebugOverlay:press;4:DebugTeleport:press;14:Attack:press;34:Attack:press;54:Attack:press;74:Attack:press;94:Attack:press;114:Attack:press;160:DebugXp:press;190:DebugHurt:press;214:DebugHurt:press;238:DebugHurt:press;262:DebugHurt:press;286:DebugHurt:press"
# 人族击杀踏青玩家 → redname-start 300s（xp-gain base=126 +138，升 Lv3）
& $exe --smoke-test --start world --race human --combat-log --frames 300 --script "2:DebugOverlay:press;4:DebugTeleport:press;6:DebugTeleport:press;10:MoveDown:down;20:MoveDown:up;22:MoveLeft:down;48:MoveLeft:up;55:Attack:press;75:Attack:press;95:Attack:press;115:Attack:press;135:Attack:press;155:Attack:press;175:Attack:press;195:Attack:press;215:Attack:press;235:Attack:press;255:Attack:press;275:Attack:press;295:Attack:press"
# 红名敌视：人族 F9 红名 → 湖桥 wanderer 索敌，F2×4 回出生点 → 守卫索敌并命中 15
& $exe --smoke-test --start world --race human --combat-log --frames 220 --script "2:DebugOverlay:press;4:DebugTeleport:press;6:DebugTeleport:press;30:DebugRed:press;120:DebugTeleport:press;122:DebugTeleport:press;124:DebugTeleport:press;126:DebugTeleport:press"
# 狼群共享血池：F7×2 升 Lv3 → 传送狼群草甸 → 三段爪击清空 240 血池（wolf-pack-down members=4，+504 经验，kills=4）
& $exe --smoke-test --start world --combat-log --frames 82 --script "2:DebugOverlay:press;4:DebugXp:press;6:DebugXp:press;8:DebugTeleport:press;10:DebugTeleport:press;12:DebugTeleport:press;14:DebugTeleport:press;16:DebugTeleport:press;18:MoveLeft:down;26:MoveLeft:up;28:Attack:press;48:Attack:press;68:Attack:press"
# 玩家 NPC 交叉战斗：把 imp_2 引向踏青玩家 → wanderer_1 主动开打并击杀（npc-attack / npc-kill）
& $exe --smoke-test --start world --combat-log --frames 208 --script "2:DebugOverlay:press;4:DebugTeleport:press;6:DebugTeleport:press;10:MoveUp:down;10:MoveRight:down;34:MoveUp:up;34:MoveRight:up;36:MoveLeft:down;82:MoveLeft:up"
# M1 回归：完整行走（期望终点 player=(486.5, 1014.6)）
& $exe --smoke-test --start world --frames 436 --script "0:MoveRight:down;110:MoveDown:down;220:MoveRight:up;334:MoveDown:up;334:MoveLeft:down;436:MoveLeft:up"
```

## 地图与音效资源

- 地图为 `assets/maps/*.json`，由 `TileMap::Load` 经资源缓存加载；完整字段、瓦片 ID 表、镜头与碰撞参数见 `docs/DESIGN.md` §9.8，M2 战斗参数见 §9.9，M3 规则 / 敌人表 / 技术备注见 §4.9 与 §9.10，M4 技能 / 队友 / 技术备注见 §4.5、§4.8 与 §9.11，M5 五图 / 交互物 / 任务 / Boss 见 §9.12 及 §6，**M6 存档 / 设置 / 小地图 / 引导 / 音频 / 美术见 §9.13 与 §8**。`assets/maps/` 下共 6 个地图：`town` / `forest` / `wolfplain` / `ruins` / `rift`（M5，由 `tools/gen_m5_maps.py` 确定性生成并做连通性 BFS 校验，`python tools/gen_m5_maps.py` 重跑）与 legacy `m1_test_field.json`（`tools/gen_m1_map.py`，64×44，6 个出生点，11 个敌人 / 玩家 NPC）。
- 美术（M6）：`assets/art/tileset.png`（256×64，16 个 64px 瓦片）、`hero_xiaohei/xiaobai/agen/shanxin.png`（432×192，4 向 × 9 列：待机 / 行走 / 攻击）、`icons.png`（192×64，9 物品 + 传送 / 领域 / 爪击）；由 `tools/gen_art.py`（Pillow）生成，`python tools/gen_art.py` 重跑。
- 音效 `assets/sfx/*.wav`（15 个，22050Hz 16bit 单声道）与 BGM `assets/bgm/{town,explore,boss}.wav`（M6 三首：22.86s / 25.00s / 20.87s）均为纯标准库合成：`python tools/gen_sfx.py`、`python tools/gen_music.py`。
- 存档（M6）：`<exe>/saves/slot1.json ~ slot3.json` 3 槽位（云栖镇 / 裂隙台地存档点写入绑定槽位或第一个空槽；死亡归零写入当前槽位；标题 / 暂停「读取存档」或 `--load N` 读取；结构见 `docs/DESIGN.md` §9.13）；设置存 `<exe>/settings.json`（音量 / 全屏 / 小地图 / 键位）。M5 遗留的 `saves/quick.json` 不再读取。

## 目录

| 路径 | 内容 |
|---|---|
| `docs/DESIGN.md` | 详细设计文档（世界观、数值、技能、敌人、地图、任务、技术方案；§9.8 M1 备注、§9.9 M2 备注、§9.10 M3 备注、§9.11 M4 备注、§9.12 M5 备注、§9.13 M6 备注、§9.14 M7 备注） |
| `docs/TASKS.md` | 里程碑任务清单与验收标准（M0 ✅ · M1 ✅ · M2 ✅ · M3 ✅ · M4 ✅ · M5 ✅ · M6 ✅ · M7 ✅） |
| `docs/BALANCE.md` | 数值平衡报告（M7-2，`tools/balance_report.py` 生成：经验曲线、敌人数值、经验总量、门槛测算） |
| `docs/OPTIMIZATION.md` | 联网调研的相关开源仓库对照与优化建议（M7） |
| `docs/screenshots/` | 验收截图（`m0_title.png`、`m1_*.png`、`m2_*.png`、`m3_*.png`、`m4_*.png`、`m5_*.png` ×14、`m6_*.png` ×9、`m7_title.png`、`m7_load_corrupt.png`） |
| `tests/test_main.cpp` | 单元测试（M7-1：7 组 316 checks，CTest 目标 `zsm_tests`，链接 `zsm_game`） |
| `src/app/` | 应用外壳：`Game` 主循环 / 脚本输入 / 场景栈 / 1280×720 RenderTexture 等比 letterbox、`Scene` 接口、`SceneStack` |
| `src/core/` | 常量与版本（`Config.h` 0.9.0）、路径解析、UTF-8 工具、中文字体、`Assets` 资源缓存（贴图 / JSON / 音效 / BGM 循环与音量主控）、`Input` 键位映射（动作名 / 键名 / 输入脚本）、`Settings`（M6 `settings.json`：音量 / 全屏 / 小地图 / 键位；M7 版本统一 `kVersion`） |
| `src/world/` | `Tileset` 占位图集与 art 瓦片加载、`TileMap` 瓦片地图与碰撞（`MapObject` 交互物、`pack` 狼群、`area` 触发区）、`CameraController` 摄像机、`Collision` 移动 / 视线 / 找空位 / 带半径直线检测 / 网格 BFS 寻路 |
| `src/entity/` | `Animator` 动画轨道、`Entity` 实体基类、`Player` 玩家（成长 / 种族 / 红名 / 灵力 / 传送 / 领域 / 装备加成 / 丹药 / M7 脱战回血；M6 精灵帧优先绘制）、`Enemy`（16 种 `EnemyKind`）、`Companion` 队友（小白 / 阿根 / 山新；M6 精灵帧优先绘制） |
| `src/combat/` | `Combat` 数值与判定（爪击段表 / 伤害公式 / 扇形命中 / M4 技能常量 / M7 `kHpRegenOutOfCombatPct`）、`Effects` 伤害数字·粒子·爪痕·光束·光环 |
| `src/system/` | `Progression` 成长规则、`Inventory`（物品表 / 装备加成 / 死亡清装）、`Quest`（主线九段 + 三条支线）、`Story`（对话脚本工厂与剧情字形）、`SaveSystem`（M6 3 槽位存档 / 读档 / 删除 / 首空槽 / 元信息；M7 临时文件原子写 + `notified_packs`）、`WorldPersist.h`（`world_respawn` 会话快照与死亡继承） |
| `src/scene/` | 场景：`TitleScene`（M6 4 项主菜单）、`WorldScene` + `WorldSceneM5.cpp`（五图 / 交互 / 剧情 / 任务 / 试炼 / 围剿 / Boss / M5 HUD；M6 小地图 / 新手引导 / 动态键名 / BGM 切换 / 死亡写档）、`DialogueScene`、`ShopScene`（M6 图标）、`LoadScene`（M6 读档菜单）、`SettingsScene`（M6 设置 / 键位）、`PauseScene`、`DeathScene`、`EndingScene`、`SceneTexts` |
| `assets/fonts/` | 马善政楷书（标题）、霞鹜文楷（正文），均为 OFL 授权 |
| `assets/maps/` | `town` / `forest` / `wolfplain` / `ruins` / `rift`（M5 五图）+ legacy `m1_test_field.json` |
| `assets/art/` | M6 美术：`tileset.png`、`hero_xiaohei.png`、`hero_xiaobai.png`、`hero_agen.png`、`hero_shanxin.png`、`icons.png` |
| `assets/sfx/` · `assets/bgm/` | 15 个 WAV 音效 · 3 首 WAV BGM（M6） |
| `tools/` | `gen_m5_maps.py`（M5 五图生成器 + BFS 校验）、`gen_m1_map.py`（legacy 测试场）、`gen_sfx.py`（音效合成器）、`gen_art.py`（M6 美术生成器，Pillow）、`gen_music.py`（M6 BGM 合成器，纯标准库）、`balance_report.py`（M7-2 平衡报告）、`package.py`（M7-4 发布打包 + `--check` 校验，纯标准库） |
| `third_party/raylib/` | raylib 5.5 源码（静态编译） |
| `third_party/nlohmann/json.hpp` | nlohmann/json v3.11.3（单头文件） |

## 已知限制（M7）

- 精灵帧只覆盖小黑 / 小白 / 阿根 / 山新 4 个可操作角色的基础动作（待机 / 行走 / 攻击列；受击 / 闪避 / 死亡复用待机列 + 程序化旋转 / 闪烁 / 残影）；所有敌人与 Boss 仍为程序化图形，`tileset.png` 只有 16 种基础瓦片，地图 `decor` 点缀仍为程序化叠加。
- BGM 为 3 首代码合成的简单循环（无标题 / 结局独立曲目），暂无音乐文件替换入口；未提供单独的「领域结束 / 升级」等音效，UI 复用 `heal / dodge / teleport`。
- 新游戏若从未使用存档点且未带 `--new-slot`，死亡归零只做进程内继承、不写盘（`DeathScene` 会提示「尚未绑定存档槽位」）；M5 遗留 `saves/quick.json` 不读取也不迁移。
- `--rebind` 会写入本次运行的 `settings.json`（与手动改键一样持久化）；键位重绑定只支持键盘按键，不含鼠标左键 / 手柄。
- 设置里的全屏切换在冒烟模式跳过（`ApplyDisplay` 仅正常启动生效）；无音频设备时 BGM 静默失败但日志仍打印 `[bgm] play`。
- 装备为单武器 + 单饰品槽，新购装备直接替换旧装备且不返还旧装备；红名状态下商店 / 传送阵禁用尚未实现；鬼针的远程飞针仍为近战占位。
- 对话没有已读跳过、历史记录与配音；灵鹿护送期间不参与战斗、不会被攻击，离玩家过远会被拉回身后（防卡死）。
- `side_chilian` 完整闭环与真人从头打到通关的 30–60 分钟实机时长尚未在自动化冒烟中覆盖（主线链路已用 `P` 调试键逐段验证到结局）；队友击杀不计玩家击杀、不给玩家 30% 经验、不触发红名、不回灵（掉落的灵石仍可被玩家拾取）；队友不随玩家 `K` 传送位移，也不参与 NPC 交叉战斗索敌。
- 单元测试只覆盖纯逻辑模块（Progression / Combat / Inventory / Enemy 狼群 / SaveSystem），渲染 / 音频 / 输入 / WorldScene 全流程由冒烟脚本回归覆盖；仓库暂无 GitHub Actions CI；打包步骤依赖本机 PATH 中有 `python`（缺失时 `build.bat` 跳过打包并提示）。
- 冒烟模式禁用 VSync（`SetTargetFPS(0)`）以加速长时测试，不代表正常窗口模式的帧率表现。

## 文档

- 详细设计：`docs/DESIGN.md`
- 任务清单：`docs/TASKS.md`
- 数值平衡：`docs/BALANCE.md`
- 优化调研：`docs/OPTIMIZATION.md`