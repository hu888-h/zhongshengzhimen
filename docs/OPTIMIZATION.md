# 《众生之门》联网调研：相关代码仓库对照与优化建议

> 调研日期：2026-12-27 · 针对版本：v0.8.0（M7 完成）
> 仓库：<https://github.com/hu888-h/zhongshengzhimen>
> 方法：在 GitHub 检索并阅读了 raylib 官方模板、raylib-extras 示例、若干开源 raylib 2D RPG / 引擎仓库，以及 raylib 官方 cheatsheet、CMake / fonttools 官方文档与社区实践文章；再对照本仓库源码、资源与构建配置，逐条给出可落地的优化点。所有外部资料链接见文末「参考来源」。

## 0. 落地状态（M8，v0.9.0，2026-12-27）

> 本节记录调研建议在 M8 的落地情况；下方第 1–4 节保留 v0.8.0 调研原文（含当时实测数字）作为对照。

| 条目 | 状态 | 落地内容 / 备注 |
|---|---|---|
| P0-4 小地图 / 地图层缓存 | ✅ 已落地 | `TileMap::EnsureLayerCache` + `WorldScene::EnsureMinimapCache`（Update 开头烘焙，Draw 每帧 1 次贴图，失败回退逐格），见 DESIGN §9.15 |
| P1-1 BGM 流式 `Music` + OGG | ✅ 已落地 | `tools/convert_bgm_ogg.py`；`assets/bgm/*.ogg` 合计 269KB（原 WAV 2.9MB）；`Assets` 改 `LoadMusicStreamFromMemory` + 每帧 `UpdateMusicStream` |
| P1-2 CMakePresets + LTO + strip | ✅ 已落地 | `CMakePresets.json`（release / debug / debug-asan / ci）；Release LTO + `-ffunction-sections -fdata-sections` + `-Wl,--gc-sections -s`；exe 3.66MB |
| P2-1 拆分 WorldScene | ✅ 已落地 | 拆为 `WorldScene.cpp` / `WorldSceneHud.cpp` / `WorldSceneM5.cpp` / `WorldSceneM5Draw.cpp` |
| P2-2 数据驱动数值表 | ✅ 已落地 | `assets/data/enemies.json`（16 条）+ 校验 + 内置回退；`tools/balance_report.py` 改读 JSON；单测 `TestEnemyDefsJson` |
| P2-3 渲染与体验细节 | 🟨 部分落地 | 已做 Xbox 手柄支持（`Input.cpp` 默认映射 + 摇杆模拟量 + 启动日志）与标题小黑立绘（`assets/art/title_xiaohei.png`）；UI 图集化 / 音频热插拔未做 |
| 设定功能新增 | ✅ 已落地 | 「等级之眼」：`Enemy::Draw(showLevel)` 仅在 `Inventory::has_eye()` 时名牌显示等级 |
| P0-1 字体子集化 | ⬜ 未做 | 原建议保留（需 `fonttools`，当前 WSL 环境未安装） |
| P0-2 精简 `raylib/examples` | ⬜ 未做 | 原建议保留 |
| P0-3 GitHub Actions CI | ⬜ 未做 | `ci` 预设已备好，workflow 待写 |
| P1-3 冒烟纳入 CTest / P1-4 静态分析 / P1-5 存档 `.bak` / P1-6 LICENSE·图标·Release | ⬜ 未做 | 原建议保留 |

---

## 1. 结论速览（按性价比排序）

| 优先级 | 优化点 | 现状（实测） | 预期收益 | 风险 / 改动面 |
|---|---|---|---|---|
| **P0-1** | 中文字体子集化 | `LXGWWenKai-Regular.ttf` 24.7MB + `MaShanZheng-Regular.ttf` 5.6MB = **30.6MB**，占原始发布包 39.5MB 的 77%；zip 20.67MB | 只保留游戏实际用到的约 1–2 千字形，字体可降到约 1MB 上下；**zip 预计降到 3MB 以内**，启动读字体更快 | 低；需新增 `tools/subset_fonts.py`，且以后新增文案要重跑（可在 CI 检查缺字） |
| **P0-2** | 精简 `third_party/raylib` | 内置 raylib 全量源码 **73.2MB / 1032 文件**，其中 `examples/` 占 **56MB / 601 文件**且不参与构建；仓库首次推送 123MB | 删除/忽略 `examples/` 后仓库约减半；或改 `FetchContent` 固定 tag 检出 | 极低；不影响构建产物 |
| **P0-3** | 接入 GitHub Actions CI | 目前构建、单元测试、打包全在本机 `build.bat` 手动跑 | 每次 push 自动构建 + `ctest` + 打包 artifact；打 tag 自动建 Release 附 zip | 低；需写 `.github/workflows/ci.yml` |
| **P0-4** | 小地图与地图层缓存 | 小地图每帧重画整张地图：`WorldScene.cpp:1745-1754` 对 60×36 地图逐格 `DrawRectangleRec`（最多 2160 次/帧）；`TileMap::Draw` 每帧对可见范围逐格 `DrawTextureRec` + 程序化 `decor` | 小地图底图烘焙成一张 `RenderTexture2D` 后每帧 1 次 `DrawTexturePro`；地表 + 装饰预渲染到地图级 RenderTexture，每帧 1 次贴图 | 低–中；需处理地图切换释放、装饰程序化绘制的烘焙 |
| **P1-1** | BGM 改流式 `Music` + OGG | `Assets::PlayBgm` 用 `LoadSound` 把整首 WAV 载入内存、`UpdateBgm` 逐帧轮询 `!IsSoundPlaying` 重播（`Assets.cpp:168-204`）；三首 WAV 共 2.9MB | 官方约定 >10s 的音频应流式播放；streaming 省内存、免去逐帧轮询的循环接缝；转 OGG 后 2.9MB → 预计 <0.6MB | 低；需 `LoadMusicStream / PlayMusicStream / UpdateMusicStream / SetMusicLooping` |
| **P1-2** | 构建优化：Presets + LTO + strip | 只有手写命令行；静态链接 exe 6.3MB | `CMakePresets.json` 统一 debug/release/test 配置；`INTERPROCEDURAL_OPTIMIZATION`（Release）做跨 TU 内联；strip 去符号；debug 预设可加 sanitizer | 中；需回归全部冒烟与单元测试 |
| **P1-3** | 把冒烟回归纳入 CTest | 12+ 条冒烟脚本只在 README 文档里人工执行；CTest 仅 1 个 `zsm_tests` | 用 `add_test` + `PASS_REGULAR_EXPRESSION` 封装 title/town/存读档/损坏档/Boss 链为 CTest 用例，CI 自动回归 | 低–中；冒烟需要 GL 窗口，CI 上需虚拟显示或容忍软件渲染 |
| **P1-4** | 测试与静态分析扩展 | 316 checks 只覆盖纯逻辑；未跑 sanitizer / clang-tidy；无覆盖率 | 补 Settings / Quest / BFS 寻路 / Story 脚本校验 / 存档随机字节模糊测试；Debug + ASan/UBSan 预设；CI 跑 clang-tidy | 中 |
| **P1-5** | 存档再加固 | 已做 `.tmp` + 原子 rename；`version` 字段已写但读取时不校验版本、不迁移 | 覆盖前保留 `slotN.json.bak`；按 `version` 分支迁移旧档；可选 CRC | 低 |
| **P1-6** | 工程与发布卫生 | 仓库无根 `LICENSE` / 第三方声明；exe 无图标与版本资源；GitHub 无 tag / Release | 加 `LICENSE`（代码）+ `NOTICE`（同人非商业、raylib zlib、字体 OFL）；`windres` 生成 `.rc` 版本信息与图标；打 `v0.8.0` tag 并在 Release 附 zip | 低 |
| **P2-1** | 拆分 `WorldScene` | `WorldScene.cpp` 2143 行 + `WorldSceneM5.cpp` 1840 行 + `WorldScene.h` 505 行 = **4488 行**，单文件职责过重 | 按 战斗 / 交互与剧情 / HUD 与绘制 / 地图运行时 拆成 3–4 个实现文件或子对象，降低增量编译与耦合 | 中–高；纯重构，需冒烟回归 |
| **P2-2** | 数据驱动数值表 | 16 种敌人 `kDefs` 写在 `Enemy.cpp`（1042 行），`tools/balance_report.py` 靠正则解析 C++ 源码 | 数值外置 JSON（启动校验 schema），改数值不用重编译，平衡脚本直接读表；代价是失去编译期检查 | 中 |
| **P2-3** | 渲染与体验细节 | tileset 已设 `TEXTURE_FILTER_POINT`（`Tileset.cpp:299`）；血条、小地图点位等仍逐帧多批次绘制 | 合并同纹理绘制、UI 图集化；手柄支持（raylib `GetGamepadState`）；音频设备热插拔检测 | 低–中 |

> 说明：P0-1 的「zip 3MB 以内」与 P1-1 的「OGG <0.6MB」为基于当前资源体积的**估算**，尚未实施；其余数字均为仓库实测。

---

## 2. 调研到的相关仓库与可借鉴点

| 仓库 / 资料 | 类型 | 与《众生之门》的关系 | 可借鉴点 |
|---|---|---|---|
| [raylib-extras/RPGExample](https://github.com/raylib-extras/RPGExample)（138★，C++） | 官方 extras 的完整 2D RPG 示例 | 功能集与我们有大量交集：描述列出 Game State、Menus、Pause/Resume、Tile Map with object layers、2D Camera、Simple Effects、Basic AI、BGM、SFX、Resource Loading（见 [README](https://raw.githubusercontent.com/raylib-extras/RPGExample/main/README.md)） | 作为「同规模 raylib RPG 应具备什么」的基准：我们的 M5–M6 已覆盖其全部条目，并额外有任务、队友 AI、三阶段 Boss、3 槽位存档、设置重绑键位、小地图、单元测试；其 premake + 多平台工程文件组织可参考，用于以后加 Linux 构建 |
| [raysan5/raylib-game-template](https://github.com/raysan5/raylib-game-template)（725★，官方模板） | 官方最小游戏模板 | 模板化 README 结构、按平台分目录的工程文件、CMake 入口（见 [README](https://raw.githubusercontent.com/raysan5/raylib-game-template/main/README.md)） | 其 README 的「Features / Controls / Screenshots / Developers / Links / License」结构可直接补强我们 README 首页的展示性（加截图/GIF、操作表、下载区） |
| [SasLuca/raylib-cmake-template](https://github.com/SasLuca/raylib-cmake-template)（222★，CMake） | raylib CMake 模板 | 用 `FetchContent` 拉取 raylib 源码编译而不是把 73MB 源码提交进仓库（见 [README](https://raw.githubusercontent.com/SasLuca/raylib-cmake-template/master/README.md)）；强调发布时资源路径用相对路径 | 对应 P0-2：我们已把 `assets/` 复制到 exe 同级并相对定位（这点已做对）；可把 `third_party/raylib` 改为 `FetchContent_Declare(raylib GIT_TAG 5.5 ...)` 或至少剔除 `examples/` |
| [tupini07/raylib-cpp-cmake-template](https://github.com/tupini07/raylib-cpp-cmake-template)（91★，C++） | CMake + C++ 模板 | 现代 CMake 目标化组织、依赖隔离 | 对应 P1-2：可参考其 target-based 组织补 `CMakePresets.json` 与可选依赖开关（测试默认 ON、打包默认 OFF） |
| [stevegwh/raylib-arpg](https://github.com/stevegwh/raylib-arpg)（C++，动作 RPG 引擎） | 开源 ARPG 引擎/示例 | 把引擎层拆成独立子模块、游戏逻辑与引擎分离；功能含对话标记语言 + 任务、A*/BFS 寻路、JSON/Binary 序列化、光照等（见 [README](https://raw.githubusercontent.com/stevegwh/raylib-arpg/main/README.md)） | 对应 P2-1：我们已有的 BFS 绕障、任务、JSON 存档方向一致；它把引擎（SAGE）拆成子模块的做法，可作为 `WorldScene` 拆子系统的参照 |
| [0xFA99/IvyRPG](https://github.com/0xFA99/IvyRPG)（C11，性能导向 2D RPG 引擎） | 性能导向的 raylib RPG | GitHub 描述明确写有：模块化子系统、自定义 arena 分配器、动态瓦片地图与 autotiling、**Unity Builds & Full LTO for release mode** | 对应 P1-2：Release 开启 LTO 在同类 raylib 项目已有先例；其「按子系统拆分 + 发布构建激进优化」的思路可借用 |
| [raylib 官方 cheatsheet](https://www.raylib.com/cheatsheet/cheatsheet.html) | 官方 API 速查 | 写明 `Music` 为「audio stream, anything longer than ~10 seconds should be streamed」；提供 `BeginTextureMode / EndTextureMode`、`LoadRenderTexture`、`SetTextureFilter`、`UpdateMusicStream`、`SetSoundAlias` 等接口 | 对应 P0-4（RenderTexture 缓存）与 P1-1（Music 流式）的直接依据 |
| [raylib `textures_bunnymark.c` 示例](http://raw.githubusercontent.com/raysan5/raylib/master/examples/textures/textures_bunnymark.c) | 官方性能示例 | 注释指出 raylib 内部批处理缓冲达到 `MAX_BATCH_ELEMENTS` 会触发一次 draw call 并回传顶点数据，次数过多会掉帧 | 对理解「每帧上千次 Draw 调用」的成本边界有参考价值（我们的地图 + 小地图合计约 3000+ 次 quad/帧） |
| [VisualGMQ：Raylib 的 Batch Rendering](https://visualgmq.github.io/posts/raylib%E7%9A%84batchrendering/) | 社区技术文章 | 说明 raylib 批渲染在**切换纹理或切换绘制类型**时会产生新 draw call；图集化、同类型集中绘制才能合批 | 对应 P0-4：`TileMap::Draw` 先画贴图瓦片、再画程序化 decor（`DrawCircle/DrawRectangle`），会打断瓦片批处理 |
| [Cotorano：raylib LoadSound 与 LoadMusicStream 的区别](https://bgm.cotorano.com/blog/raylib-loadsound-loadmusicstream-update/) | 社区技术文章 | `Sound` 整段解码在内存、适合短音效；`Music` 流式解码、适合长曲目，需要每帧 `UpdateMusicStream`，可循环 | 对应 P1-1 |
| [raylib 作者 gist：raylib vs SDL](https://gist.githubusercontent.com/raysan5/17392498d40e2cb281f5d09c0a4bf798) | 官方对比文档 | 同样区分 `LoadSound`（全量进内存）与 `LoadMusicStream`（流式，仅保留一段数据） | 对应 P1-1 |
| [CMake：INTERPROCEDURAL_OPTIMIZATION](https://cmake.org/cmake/help/latest/prop_tgt/INTERPROCEDURAL_OPTIMIZATION.html) | 官方文档 | 目标属性开启跨过程优化（LTO），支持按配置分别设置 | 对应 P1-2 |
| [CMake：FetchContent](https://cmake.org/cmake/help/latest/module/FetchContent.html) | 官方文档 | `FetchContent_Declare` 可用 `GIT_TAG` / `URL_HASH` 固定第三方依赖版本，configure 时拉取并 `add_subdirectory` | 对应 P0-2（替代把 raylib 源码全量入库） |
| [fonttools subset 文档](https://fonttools.readthedocs.io/en/latest/subset/index.html) | 官方文档 | OpenType 字体子集化与瘦身工具，支持 `--text-file / --unicodes / --ignore-missing-unicodes` 等选项 | 对应 P0-1：可用游戏内全部 UI / 剧情／任务 / 物品文案生成字形清单后裁剪字体 |
| [MSYS2：Using CMake in MSYS2](https://www.msys2.org/docs/cmake/) | 官方文档 | Windows 上 MinGW + CMake + Ninja 的标准命令；MSYS2 推荐 `-G Ninja` | 对应 P0-3：CI 可用 MSYS2 环境安装 `mingw-w64-x86_64-gcc cmake ninja` 复现本机构建 |
| [StudyPlan：CMake + GitHub Actions 自动发布 Release](https://www.studyplan.dev/cmake/deployment-with-github-releases) | 教程 | 用 `softprops/action-gh-release@v2` 在 tag 构建时把 artifact 附到 GitHub Release | 对应 P0-3：打 `v0.8.0` tag 时自动发布 `zhongshengzhimen-v0.8.0-win64.zip` |
| [kenji.blog：C++ GitHub Actions CI/CD 流水线](https://kenji.blog/p/github-actions-cpp-cicd-pipeline/) | 社区文章 | 多编译器矩阵 + clang-tidy 静态分析步骤 | 对应 P1-4 |

> 没有找到与《众生之门》玩法完全对应的开源项目（《罗小黑战记》IP 同人基本无公开 C++ 实现）；以上仓库均按**工程做法**而非玩法复刻来对照。

---

## 3. 逐项分析与落地建议

### 3.1 P0-1 字体子集化（收益最大）

**现状（实测）**

```
assets/fonts/LXGWWenKai-Regular.ttf    24.7 MB   # 正文，全量 CJK
assets/fonts/MaShanZheng-Regular.ttf    5.6 MB   # 标题
assets/ 合计 33.5 MB（其中 fonts 31 MB）
dist/zhongshengzhimen-v0.8.0-win64.zip  20.67 MB（原始 39.53 MB）
```

**对照**：fonttools 的 `subset` 工具支持按文本 / Unicode 列表裁剪 TTF，并做默认安全瘦身；`--ignore-missing-unicodes` 可在字形清单含字体没有的字符时不失败。它的用途正是「只保留用到的字形」。
**建议**

1. 写 `tools/subset_fonts.py`（或 shell 脚本）：扫描 `src/` 字符串字面量 + `assets/maps/*.json` 中文本 → 生成字符集文件 → 调 `fonttools subset` 输出到 `assets/fonts/`（保留 OFL 授权与原名或按 OFL 要求重命名）。
2. `Fonts.cpp` 目前把整个 TTF 读进内存再用 `LoadFontData` 光栅化指定码点；字体裁剪后内存与包体同步下降。
3. 在 `build.bat` 或 CI 里加一步「字形覆盖检查」：若 `src/` 出现新字符而字体子集缺字，立即报错（目前 `DrawTextF` 缺字只会在画面上显示 `?`）。

### 3.2 P0-2 精简 `third_party/raylib`

**现状（实测）**：`third_party/` 73.2MB / 1032 文件，其中 `third_party/raylib/examples/` 56MB / 601 文件；`examples/` 在 `CMakeLists.txt` 里被 `EXCLUDE_FROM_ALL`，不参与构建。第一次 git 提交 1193 文件 / 123MB。
**对照**：SasLuca 的模板用 `FetchContent` 在 configure 阶段拉 raylib 源码并固定版本；CMake 官方文档建议用 `GIT_TAG` 提交哈希或 `URL_HASH` 保证可重复。
**建议（二选一，按需）**

- **最省事**：删除或 `.gitignore` 掉 `third_party/raylib/examples/`（raylib 的 CMake 仍可正常配置，前提是 `BUILD_EXAMPLES=OFF` 已设）；仓库体积约减半。
- **更规范**：保留 `third_party/raylib/src` + `CMakeLists.txt`，或改为 `FetchContent_Declare(raylib GIT_REPOSITORY https://github.com/raysan5/raylib.git GIT_TAG <5.5 的 commit> EXCLUDE_FROM_ALL)`；离线构建时再回退本地包。注意首次 configure 需要联网。

### 3.3 P0-3 接入 GitHub Actions CI

**现状**：无 `.github/`；全部验证靠本机 `build.bat`。
**对照**：MSYS2 官方文档给出 Windows 下 MinGW + CMake + Ninja 的标准命令；StudyPlan 教程给出 tag 触发 `softprops/action-gh-release@v2` 将 artifact 附到 Release 的写法；kenji 的文章给出多编译器 + clang-tidy 流水线。
**建议**

- `windows-latest` runner 上用 MSYS2（`msys2/setup-msys2@v2`，装 `mingw-w64-x86_64-gcc cmake ninja python`），执行 `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build && ctest --test-dir build --output-on-failure && python tools/package.py --check`，`actions/upload-artifact` 上传 zip。
- tag `v*` 时加一步附到 GitHub Release。
- 另加 `ubuntu-latest` 纯逻辑测试 job：`g++` + ASan/UBSan 只编译 `zsm_game` + `zsm_tests` 跑单元测试（无窗口，秒级）。

### 3.4 P0-4 小地图与地图层缓存

**现状（源码位置）**

- `src/scene/WorldScene.cpp:1745-1754`：`DrawMinimap()` 每帧对整张地图（最大 60×36 = 2160 格）做 `DecorAt/GroundAt + DrawRectangleRec`；再加点位、队友、玩家圆点。
- `src/world/TileMap.cpp:258-272`：`Draw()` 每帧对可见范围（约 42×25 = 1050 格）`DrawTextureRec`，再逐格调程序化 `DrawDecor`（`DrawCircle/DrawRectangle`，见 `TileMap.cpp:52-59`）。

**对照**：raylib cheatsheet 提供 `LoadRenderTexture / BeginTextureMode / EndTextureMode / DrawTexturePro`；社区文章指出批处理在**切换纹理或绘制类型**时会被打断；bunnymark 官方示例注释提醒 `MAX_BATCH_ELEMENTS` 分批回传的成本。
**建议**

- **小地图**：`OnEnter` / 地图切换时把底图烘焙到 `RenderTexture2D`（最大 60×36，按 4–8px/格 约 480×288 以内），每帧只画 1 张底图 + 动态点位；`Tab` 隐藏时无需绘制。
- **地图层**：若想更彻底，把 ground + decor 烘焙到地图尺寸 `RenderTexture2D`（60×36×32px = 1920×1152 ≈ 8.8MB 显存），每帧只画可见区域一次。地图切换时释放。收益在低端核显上更明显；如果当前帧率已稳定 60，可按需延后。
- 同时确认血条/文字层与地图层的绘制顺序不变，避免 1px 接缝（可加 0.5px 采样余量或 `TEXTURE_FILTER_POINT`）。

### 3.5 P1-1 BGM 改用 `Music` 流式 + OGG

**现状（源码位置）**：`src/core/Assets.cpp:168-218` 用 `LoadSound("bgm."+id, relPath)` 整段加载 WAV；`UpdateBgm()` 每帧查 `!IsSoundPlaying` 再 `PlaySound` 重播；切歌时 `StopBgm` 但旧 `Sound` 留在 `sounds_` 缓存。三首 WAV 合计 2.9MB（`town` 985K / `explore` 1.1M / `boss` 899K，22050Hz 16bit 单声道，22.9s / 25.0s / 20.9s）。
**对照**：raylib cheatsheet 与作者 gist 均写明超过约 10 秒的音频应使用流式 `Music`；Cotorano 文章明确 `LoadMusicStream + PlayMusicStream + UpdateMusicStream` 的分工，以及 `Music` 默认循环。
**建议**

- 用 `LoadMusicStream`（ogg/wav 均可）+ `PlayMusicStream` + `SetMusicLooping`（或 `music.looping = true`）+ 每帧 `UpdateMusicStream` + `SetMusicVolume(master)`；切歌 `StopMusicStream + UnloadMusicStream`。
- `tools/gen_music.py` 增加 OGG 输出（或额外用 ffmpeg/oggenc 离线转码），可把 2.9MB 压到约 0.3–0.6MB。
- `Assets` 的内存 `sounds_` 只保留 15 个短音效；`LoadSounds()` 已在进世界时一次性预加载，避免战斗首次命中时加载卡顿（这点已做对）。

### 3.6 P1-2 构建优化：CMakePresets + LTO + strip

**现状**：`build.bat` 手写三条命令；MinGW Release 静态链接后 exe 6.3MB；未开 LTO，无 `strip`。
**对照**：CMake 官方 `INTERPROCEDURAL_OPTIMIZATION` 属性支持按配置启用 LTO；IvyRPG 在描述里把「Unity Builds & Full LTO for release mode」作为卖点；MSYS2 文档推荐显式 `-G Ninja`。
**建议**

- 新增 `CMakePresets.json`：`release`（Ninja，Release）、`debug-asan`（Ninja，Debug + `-fsanitize=address,undefined -fno-omit-frame-pointer`，用于 WSL/CI 跑 `zsm_tests`）、`ci`（Ninja，Release）。
- `include(CheckIPOSupported)` + `set_property(TARGET zhongshengzhimen zsm_game PROPERTY INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE)`；MinGW 加 `-Wl,--gc-sections`（配合 `-ffunction-sections -fdata-sections`）。
- 发布打包（`tools/package.py`）前对 exe 执行 `strip`（MinGW `strip.exe`），演示/调试符号不随发布包分发。
- 需要实测的数据：开启前后 exe 体积、`zsm_tests` 时间、冒烟 3600 帧耗时，再决定是否保留。

### 3.7 P1-3 把冒烟回归纳入 CTest

**现状**：`add_test(NAME zsm_tests ...)` 只有纯逻辑测试；12+ 条冒烟脚本在 README/文档里人工执行。
**建议**

- 在 `CMakeLists.txt` 里为 `zhongshengzhimen` 增加一组 `add_test(NAME smoke_title COMMAND zhongshengzhimen --smoke-test --start title --frames 40)` + `set_tests_properties(... PROPERTIES PASS_REGULAR_EXPRESSION "scene=Title" PASS_REGULAR_EXPRESSION ...)`；覆盖：title、世界启动、引导对话、存读档（临时槽位 3，含清理）、损坏档回退、Boss 链、结局。
- 用 `set_tests_properties(... PROPERTIES LABELS "smoke")` 区分，CI 里 `ctest -L smoke`，本地开发可 `ctest -LE smoke` 只跑秒级逻辑测试。
- 需要窗口/GL 的环境（无头 CI）可用 Windows runner 默认桌面会话；Linux job 只跑逻辑测试。

### 3.8 P1-4 测试与静态分析

- 单元测试补：`Settings`（默认值 / 损坏回退 / 键位冲突）、`Quest` 状态机全转移、`Story` 脚本（每段非空、选项值唯一）、`Collision` BFS / `ClearPathCircle` / `FindTeleportLanding` 边界、`SaveSystem` 随机截断字节不崩溃。
- 引入 `doctest` 或 `Catch2` 单头文件（可选）：断言信息、测试分组、参数化测试更规范；当前自写宏 316 checks 已够用，不强制替换。
- `ubuntu-latest` CI 加 sanitizer + `clang-tidy`（对照 kenji 文章）。

### 3.9 P1-5 存档再加固

- `WriteSlot` 在 rename 前先把现有 `slotN.json` 复制为 `slotN.json.bak`（已有原子写保证不会写坏；`.bak` 用于防误删 / 逻辑回退）。
- `ReadSlot` 检查 `version`：已知 `0.7.0` 旧档按兼容分支读取；未知未来版本给出明确提示而不是静默接受。
- 可选：加 `sha256`（或轻量 CRC32）字段校验内容完整性。

### 3.10 P1-6 工程与发布卫生

- 根目录目前没有 `LICENSE`。建议：代码部分选 MIT 或 zlib；另写 `NOTICE.md` 说明「同人非商业作品，设定与角色归原作方；不使用原片素材；raylib 为 zlib 许可；字体为 OFL 许可（见 `assets/fonts/` 内授权文件）」。
- exe 版本资源 / 图标：用 `windres` 编译 `.rc`（`VERSIONINFO` + `ICON`），链接进 `zhongshengzhimen.exe`。
- GitHub 仓库：补充 About 的 topics（`raylib`, `cpp20`, `game`, `2d-action-rpg`, `luoxiaohei`）；打 tag `v0.8.0`，Release 附 `zhongshengzhimen-v0.8.0-win64.zip`；README 首页加 2–3 张实机截图 / GIF（参照 raylib-game-template README 的 Features / Controls / Screenshots 结构）。

### 3.11 P2-1 拆分 `WorldScene`

**现状（实测行数）**：`WorldScene.cpp` 2143 + `WorldSceneM5.cpp` 1840 + `WorldScene.h` 505 = **4488 行**；`Enemy.cpp` 1042 行；`src/` 总计 15596 行。`WorldScene` 同时承担输入、移动、战斗、交互、剧情、任务、试炼、Boss、HUD、小地图、引导、音频切换、存档写入。
**对照**：raylib-arpg 把引擎层拆成独立仓库/子模块，游戏逻辑单独放置；IvyRPG 强调模块化子系统。
**建议**（纯重构，不改变行为）

- 拆出 `WorldCombat`（伤害 / 技能事件 / 敌人更新与死亡结算）、`WorldInteraction`（交互物 / 对话回调 / 商店 / 传送阵 / 存档点 / 试炼 / 祭坛）、`WorldHud`（各项 HUD、小地图、引导气泡）、`WorldRuntime`（地图加载、切图、Boss 战状态）。
- 先用 `docs/TASKS.md` 里的冒烟回归清单建基线（见 3.7），再逐块迁移，每次迁移跑 `ctest` + 核心冒烟。

### 3.12 P2-2 数据驱动的数值表

- 敌人 `kDefs`（16 种，`Enemy.cpp`）可迁到 `assets/data/enemies.json`，启动加载并校验字段；好处是改数值不必重编译，`tools/balance_report.py` 不用正则解析 C++。
- 权衡：失去编译期检查、启动多一次 JSON 解析；建议只在需要频繁调数值时做，并给 JSON 加 schema 校验与缺省值。

### 3.13 P2-3 渲染 / 体验细节

- UI 图集化：如果统计绘制批次发现文字/面板频繁切换纹理，可把九宫格面板与图标打到同一图集（参考 batch rendering 文章原则）。
- 手柄：raylib 自带 `IsGamepadAvailable / GetGamepadState`，可在 `InputMap` 增加手柄绑定槽（二期规划已列）。
- 无音频设备 / 设备切换：目前 `IsAudioDeviceReady()` 失败时静默；可加 `IsAudioDeviceProcessed` 或重启设备逻辑。
- 窗口图标：`SetWindowIcon(LoadImage("assets/art/icon.png"))`，与 exe 图标统一。

---

## 4. 与参考仓库的功能对照（RPGExample vs 《众生之门》v0.8.0）

| RPGExample 功能项 | 《众生之门》 | 备注 |
|---|---|---|
| Game State（游戏状态） | `SceneStack`（Title / World / Pause / Dialogue / Shop / Load / Settings / Death / Ending） | 更完整 |
| Menus / Quit from menus | Title 4 项、Pause 4 项、Settings 键位重绑定 | 额外有设置覆盖层 |
| Pause / Resume | `PauseScene` | 一致 |
| Tile Map with object layers | 5 张地图 JSON，对象类型 15+（奖励、传送、存档、试炼、祭坛…） | 更丰富 |
| Click to Move | 无（WASD / 方向键 8 向移动） | 可扩展，非必需 |
| 2D Camera keeps player in view | `CameraController`（平滑 + 边界钳制 + 震屏） | 一致 |
| Simple Effects / Basic AI | `Effects`、16 种 `EnemyKind` 状态机 | 更丰富 |
| Background Music / Sound Effects / Resource Loading | 3 首 BGM + 15 个 SFX + `Assets` 缓存 | 建议按 3.5 改为流式 `Music` |
| —（示例未含） | 任务系统、队友 AI（寻路 / 倒地扶起）、Boss 三阶段、3 槽位存读档、小地图、新手引导、单元测试、发布打包 | 本项目已有优势项 |

---

## 5. 建议的落地顺序（若后续开一个新里程碑）

1. **发布瘦身包**：P0-1 字体子集化 + P0-2 删除 `raylib/examples` + P1-1 BGM 转 OGG → 重新打包，预期 zip 从 20.67MB 降到个位数 MB。
2. **自动化**：P0-3 GitHub Actions（构建 + ctest + 打包 artifact + tag Release）、P1-3 冒烟纳入 CTest。
3. **运行时性能**：P0-4 小地图 RenderTexture 缓存 → 实测帧时间变化 → 再决定是否烘焙地图层。
4. **构建与存档**：P1-2 Presets/LTO/strip、P1-5 存档 `.bak` + 版本迁移、P1-6 LICENSE/NOTICE/图标/tag。
5. **结构重构（可选）**：P2-1 拆分 WorldScene、P2-2 数值 JSON 化；每一步都先建立自动化回归保护。

---

## 6. 参考来源

- raylib-extras/RPGExample：<https://github.com/raylib-extras/RPGExample> · README：<https://raw.githubusercontent.com/raylib-extras/RPGExample/main/README.md>
- raysan5/raylib-game-template：<https://github.com/raysan5/raylib-game-template> · README：<https://raw.githubusercontent.com/raysan5/raylib-game-template/main/README.md>
- SasLuca/raylib-cmake-template：<https://github.com/SasLuca/raylib-cmake-template> · README：<https://raw.githubusercontent.com/SasLuca/raylib-cmake-template/master/README.md>
- tupini07/raylib-cpp-cmake-template：<https://github.com/tupini07/raylib-cpp-cmake-template>
- stevegwh/raylib-arpg：<https://github.com/stevegwh/raylib-arpg> · README：<https://raw.githubusercontent.com/stevegwh/raylib-arpg/main/README.md>
- 0xFA99/IvyRPG：<https://github.com/0xFA99/IvyRPG>
- raylib cheatsheet：<https://www.raylib.com/cheatsheet/cheatsheet.html>
- raylib textures_bunnymark.c 示例：<http://raw.githubusercontent.com/raysan5/raylib/master/examples/textures/textures_bunnymark.c>
- VisualGMQ：Raylib 的 Batch Rendering：<https://visualgmq.github.io/posts/raylib%E7%9A%84batchrendering/>
- Cotorano：raylib Audio: Call UpdateMusicStream Every Frame or Music Stops：<https://bgm.cotorano.com/blog/raylib-loadsound-loadmusicstream-update/>
- raylib vs SDL gist：<https://gist.githubusercontent.com/raysan5/17392498d40e2cb281f5d09c0a4bf798>
- CMake INTERPROCEDURAL_OPTIMIZATION：<https://cmake.org/cmake/help/latest/prop_tgt/INTERPROCEDURAL_OPTIMIZATION.html>
- CMake FetchContent：<https://cmake.org/cmake/help/latest/module/FetchContent.html>
- fonttools subset：<https://fonttools.readthedocs.io/en/latest/subset/index.html>
- MSYS2 Using CMake：<https://www.msys2.org/docs/cmake/>
- Automating C++ Deployment: CMake and GitHub Actions for Releases：<https://www.studyplan.dev/cmake/deployment-with-github-releases>
- GitHub Actions C++ CI/CD 流水线：<https://kenji.blog/p/github-actions-cpp-cicd-pipeline/>
- 本项目仓库：<https://github.com/hu888-h/zhongshengzhimen>