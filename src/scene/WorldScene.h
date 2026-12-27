#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <random>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "app/Scene.h"
#include "combat/Effects.h"
#include "entity/Companion.h"
#include "entity/Enemy.h"
#include "entity/Entity.h"
#include "entity/Player.h"
#include "raylib.h"
#include "scene/DialogueScene.h"
#include "scene/ShopScene.h"
#include "system/Inventory.h"
#include "system/Progression.h"
#include "system/Quest.h"
#include "system/WorldPersist.h"
#include "world/CameraController.h"
#include "world/TileMap.h"

namespace zszm {

// 世界场景用到的全部文本（同时供字体加载扫描码点）
namespace world_text {

inline constexpr std::string_view kPlayerName = "小黑";
// M6：右上操作提示拆成动态片段（键名由 InputMap 当前绑定经 KeyDisplayName 生成，支持重绑定）
inline constexpr std::string_view kHintMove = " 移动 · ";
inline constexpr std::string_view kHintAttack = " 攻击 · ";
inline constexpr std::string_view kHintTeleport = " 传送 · ";
inline constexpr std::string_view kHintDomain = " 领域 · ";
inline constexpr std::string_view kHintCommand = " 指令 · ";
inline constexpr std::string_view kHintInteract = " 互动 · ";
inline constexpr std::string_view kHintHeal = " 回春丹 · ";
inline constexpr std::string_view kHintMp = " 聚灵丹 · ";
inline constexpr std::string_view kHintDodge = " 闪避 · ";
inline constexpr std::string_view kHintMinimap = " 地图 · ";
inline constexpr std::string_view kHintPause = " 暂停 · ";
inline constexpr std::string_view kHintDebug = " 调试";
inline constexpr std::string_view kStage = "v0.9.0 · M8 优化与扩展";
inline constexpr std::string_view kToastTeleportPrefix = "传送 → ";
inline constexpr std::string_view kHudHpPrefix = "HP ";
inline constexpr std::string_view kHudMpPrefix = "灵力 ";
inline constexpr std::string_view kHudXpPrefix = "经验 ";
inline constexpr std::string_view kHudKillsPrefix = "击杀 ";
inline constexpr std::string_view kHudKillsMid = " · ";
inline constexpr std::string_view kHudSpiritPrefix = "灵石 ";
inline constexpr std::string_view kHudRedPrefix = "红名 ";
inline constexpr std::string_view kHudLvPrefix = "Lv";
inline constexpr std::string_view kHudNameMid = " ";
inline constexpr std::string_view kHudRaceMid = " · ";
inline constexpr std::string_view kWolfPoolLabel = "狼群 血池 ";
inline constexpr std::string_view kComboPrefix = "连段 x";
inline constexpr std::string_view kDodgeText = "闪避";
inline constexpr std::string_view kTimeSuffix = "s";

// 种族名（与 Progression.h 的 RaceName 对应；在此列出以便字体扫描码点）
inline constexpr std::string_view kRaceHuman = "人族";
inline constexpr std::string_view kRaceDemon = "妖族";
inline constexpr std::string_view kRaceBeast = "兽族";

// 提示 toast
inline constexpr std::string_view kToastRedOnlyHuman = "仅人族可成红名";
inline constexpr std::string_view kToastRedGained = "击杀同族 · 红名 300 秒";
inline constexpr std::string_view kToastRedCleared = "红名解除";
inline constexpr std::string_view kToastRedActive = "红名 300 秒";
inline constexpr std::string_view kToastRedEnd = "红名结束";
inline constexpr std::string_view kToastLevelUpPrefix = "升级！Lv";
inline constexpr std::string_view kToastXpGain = "经验 +100";
inline constexpr std::string_view kToastRacePrefix = "种族 → ";

// ---- M4 技能（K 传送 / L 领域） ----
inline constexpr std::string_view kSkillTeleport = "传送";
inline constexpr std::string_view kSkillDomain = "领域";
inline constexpr std::string_view kSkillReady = "就绪";
inline constexpr std::string_view kSkillCooldownPrefix = "冷却 ";
inline constexpr std::string_view kSkillActivePrefix = "生效 ";
inline constexpr std::string_view kToastNoMp = "灵力不足";
inline constexpr std::string_view kToastTeleportBlocked = "传送失败：落点被阻挡";
inline constexpr std::string_view kToastDomain = "灵质领域展开";
inline constexpr std::string_view kToastDomainEnd = "领域结束";

// ---- M4 队友（小白 / 阿根 / 山新）与指令 ----
inline constexpr std::string_view kToastTeamPrefix = "队友指令：";
inline constexpr std::string_view kToastAllyDownPrefix = "队友倒地：";
inline constexpr std::string_view kToastAllyRevivePrefix = "队友起身：";
inline constexpr std::string_view kToastHeal = "治愈";
inline constexpr std::string_view kTeamFollow = "跟随";
inline constexpr std::string_view kTeamAttack = "进攻";
inline constexpr std::string_view kTeamHold = "待命";
inline constexpr std::string_view kAllyNameXiaobai = "小白";
inline constexpr std::string_view kAllyNameAgen = "阿根";
inline constexpr std::string_view kAllyNameShanxin = "山新";
inline constexpr std::string_view kAllyRoleXiaobai = "治疗";
inline constexpr std::string_view kAllyRoleAgen = "控场";
inline constexpr std::string_view kAllyRoleShanxin = "远程";
inline constexpr std::string_view kAllyDownTag = "倒地 ";
inline constexpr std::string_view kAllyAliveTag = "存活";
inline constexpr std::string_view kTeamPanelPrefix = "队伍 · 指令：";
inline constexpr std::string_view kTeamPanelHint = "（Q 切换）";

inline constexpr std::string_view kDebugSkillsPrefix = "技能：传送 ";
inline constexpr std::string_view kDebugDomainMid = " · 领域 ";
inline constexpr std::string_view kDebugOutCombatMid = " · 脱战 ";
inline constexpr std::string_view kDebugTeamPrefix = "队友：";
inline constexpr std::string_view kDebugTeamMid = " · 指令 ";
inline constexpr std::string_view kDebugAllySep = " · ";
inline constexpr std::string_view kDebugAllyDown = "倒地";
inline constexpr std::string_view kDebugKeys3 = "F10 队友倒地测试 · K 传送 · L 领域 · Q 队友指令";
inline constexpr std::string_view kDebugStun = "定身";
inline constexpr std::string_view kDebugSlow = "减速";

inline constexpr std::string_view kDebugHeader = "调试模式";
inline constexpr std::string_view kDebugClose = "F1 关闭";
inline constexpr std::string_view kDebugFps = "FPS ";
inline constexpr std::string_view kDebugFrameMs = " · 帧时间 ";
inline constexpr std::string_view kDebugMs = " ms";
inline constexpr std::string_view kDebugMapPrefix = "地图：";
inline constexpr std::string_view kDebugGridMiddle = " · ";
inline constexpr std::string_view kDebugGridSuffix = " 格 · 瓦片 32px";
inline constexpr std::string_view kDebugPlayerPrefix = "玩家：";
inline constexpr std::string_view kDebugTilePrefix = "  格：";
inline constexpr std::string_view kDebugStatusPrefix = "  状态：";
inline constexpr std::string_view kDebugHpPrefix = "  HP：";
inline constexpr std::string_view kStatusIdle = "待机";
inline constexpr std::string_view kStatusMove = "移动";
inline constexpr std::string_view kStatusBlocked = "受阻（贴墙）";
inline constexpr std::string_view kDebugCameraPrefix = "镜头：";
inline constexpr std::string_view kDebugShakePrefix = "  震屏：";
inline constexpr std::string_view kDebugEnemiesPrefix = "敌人：存活 ";
inline constexpr std::string_view kDebugEnemiesMid = " / ";
inline constexpr std::string_view kDebugAggroMid = " · 仇恨 ";
inline constexpr std::string_view kDebugKillsMid = " · 击杀 ";
inline constexpr std::string_view kDebugGrowthPrefix = "成长：Lv";
inline constexpr std::string_view kDebugRaceMid = " ";
inline constexpr std::string_view kDebugXpMid = " 经验 ";
inline constexpr std::string_view kDebugPoolPrefix = " 池 ";
inline constexpr std::string_view kDebugMpMid = " 灵力 ";
inline constexpr std::string_view kDebugSpiritMid = " 灵石 ";
inline constexpr std::string_view kDebugRedMid = " 红名 ";
inline constexpr std::string_view kDebugRedNone = "无";
inline constexpr std::string_view kDebugCachePrefix = "缓存：贴图 ";
inline constexpr std::string_view kDebugCacheJson = " · 数据表 ";
inline constexpr std::string_view kDebugCacheSound = " · 音效 ";
inline constexpr std::string_view kDebugKeys1 = "F2 传送 · F3 震屏 · F4 死亡界面 · F5 结局界面";
inline constexpr std::string_view kDebugKeys2 = "F6 受伤 · F7 经验+100 · F8 切换种族 · F9 红名";
inline constexpr std::string_view kDebugSpawnPrefix = "当前传送点：";

// ---- M5 世界内容与主线 ----
inline constexpr std::string_view kQuestPanelMain = "主线 · 执行者考核·第三项";
inline constexpr std::string_view kQuestPanelMainDone = "主线已全部完成";
inline constexpr std::string_view kQuestPanelRelics = "信物：";
inline constexpr std::string_view kRelicEye = "等级之眼";
inline constexpr std::string_view kRelicKey = "门槛钥匙";
inline constexpr std::string_view kRelicToken = "妖王令";
inline constexpr std::string_view kRelicYes = "有";
inline constexpr std::string_view kRelicNo = "无";
inline constexpr std::string_view kRelicSep = " · ";
inline constexpr std::string_view kQuestPanelSide = "支线：";
inline constexpr std::string_view kQuestPanelSideNone = "暂无进行中的委托";
inline constexpr std::string_view kQuestPanelItems = "丹药：";
inline constexpr std::string_view kQuestTagReady = "（可交付）";
inline constexpr std::string_view kQuestTagActive = "（进行中）";
inline constexpr std::string_view kQuestMidDot = " · ";

// 交互提示（键名由当前 Interact 绑定动态拼接，不再写死 E）
inline constexpr std::string_view kInteractTalk = "对话 · ";
inline constexpr std::string_view kInteractShop = "进入商店 · 杂货商人";
inline constexpr std::string_view kInteractBoard = "调查告示牌";
inline constexpr std::string_view kInteractSave = "存档点 · 恢复状态并记录";
inline constexpr std::string_view kInteractPortal = "传送阵";
inline constexpr std::string_view kInteractChest = "打开宝箱";
inline constexpr std::string_view kInteractPickup = "拾取 · ";
inline constexpr std::string_view kInteractDeer = "唤回灵鹿";
inline constexpr std::string_view kInteractTrial = "门槛试炼";
inline constexpr std::string_view kInteractAltar = "妖王祭坛";

// ---- M6：小地图 / 新手引导 / 存档反馈 ----
inline constexpr std::string_view kMinimapTitle = "小地图";
inline constexpr std::string_view kMinimapHint = "Tab";
inline constexpr std::string_view kTutorialTitle = "新手引导 %d/%d";
inline constexpr std::string_view kTutorialMove = "用 %s 移动，先熟悉一下脚步";
inline constexpr std::string_view kTutorialTalk = "走到山新身边，按 %s 与她对话";
inline constexpr std::string_view kTutorialAttack = "按 %s 对面前的敌人挥爪";
inline constexpr std::string_view kTutorialDodge = "按 %s 闪避，躲开攻击";
inline constexpr std::string_view kTutorialTeleport = "按 %s 朝面向瞬间传送";
inline constexpr std::string_view kTutorialDomain = "按 %s 展开灵质领域";
inline constexpr std::string_view kTutorialDone = "新手引导完成 · 开始你的众生之门之旅";
inline constexpr std::string_view kToastSaveSlot = "存档完成 · 槽位 %d · 状态已恢复";
inline constexpr std::string_view kToastMinimapOn = "小地图：显示";
inline constexpr std::string_view kToastMinimapOff = "小地图：隐藏";
inline constexpr std::string_view kKeysMove = "移动";

// toast / 事件
inline constexpr std::string_view kToastItemPrefix = "获得：";
inline constexpr std::string_view kToastGainMid = " ×";
inline constexpr std::string_view kToastSaveOk = "存档完成 · 状态已恢复";
inline constexpr std::string_view kToastPortalUnlocked = "传送阵已激活：";
inline constexpr std::string_view kToastNeedKey = "需要「门槛钥匙」";
inline constexpr std::string_view kToastTrialCleared = "门槛试炼已通关";
inline constexpr std::string_view kToastTrialRunning = "试炼进行中";
inline constexpr std::string_view kToastChestEmpty = "宝箱已空";
inline constexpr std::string_view kToastNoHeal = "没有回春丹";
inline constexpr std::string_view kToastNoMpPill = "没有聚灵丹";
inline constexpr std::string_view kToastHpFull = "生命已满";
inline constexpr std::string_view kToastMpFull = "灵力已满";
inline constexpr std::string_view kToastUseHeal = "使用回春丹";
inline constexpr std::string_view kToastUseMp = "使用聚灵丹";
inline constexpr std::string_view kToastTeamFormed = "小白、阿根、山新加入队伍！";
inline constexpr std::string_view kToastAcceptPrefix = "接受委托：";
inline constexpr std::string_view kToastReadyPrefix = "可交付：";
inline constexpr std::string_view kToastCompletePrefix = "委托完成：";
inline constexpr std::string_view kToastSideBusy = "委托还在进行中";
inline constexpr std::string_view kToastBadgeTip = "获得山新的徽章 · 回灵森林林间小径交给山新";
inline constexpr std::string_view kToastBossPhase2 = "钧天进入第二阶段！";
inline constexpr std::string_view kToastBossPhase3 = "钧天狂暴：攻速提升 30%！";
inline constexpr std::string_view kToastDomainFull = "领域，全开！";
inline constexpr std::string_view kToastDeerFound = "灵鹿跟了上来 · 送往灵森林南出口";
inline constexpr std::string_view kToastDeerDelivered = "灵鹿已护送回南出口";
inline constexpr std::string_view kToastTurnInBoard = "回云栖镇告示牌交付";
inline constexpr std::string_view kToastTurnInShanxin = "回灵森林「林间小径」交付";
inline constexpr std::string_view kToastMapLoadFail = "地图加载失败";

// Boss
inline constexpr std::string_view kBossName = "钧天 Lv15";
inline constexpr std::string_view kBossPhase1 = "第一阶段";
inline constexpr std::string_view kBossPhase2 = "第二阶段";
inline constexpr std::string_view kBossPhase3 = "第三阶段 · 狂暴";

// 调试
inline constexpr std::string_view kDebugStoryPrefix = "剧情：";
inline constexpr std::string_view kDebugKeys4 = "F12 切换地图 · P 推进主线（调试）";
inline constexpr std::string_view kDebugStoryNone = "无";

inline constexpr std::string_view kUiTexts[] = {
    kPlayerName, kStage, kToastTeleportPrefix, kHudHpPrefix, kHudMpPrefix, kHudXpPrefix, kHudKillsPrefix,
    kHudKillsMid, kHudSpiritPrefix, kHudRedPrefix, kHudLvPrefix, kHudNameMid, kHudRaceMid, kWolfPoolLabel,
    kComboPrefix, kDodgeText, kTimeSuffix,
    kHintMove, kHintAttack, kHintTeleport, kHintDomain, kHintCommand, kHintInteract, kHintHeal, kHintMp, kHintDodge,
    kHintMinimap, kHintPause, kHintDebug, kKeysMove,
    kRaceHuman, kRaceDemon, kRaceBeast,
    kToastRedOnlyHuman, kToastRedGained, kToastRedCleared, kToastRedActive, kToastRedEnd, kToastLevelUpPrefix,
    kToastXpGain, kToastRacePrefix,
    kSkillTeleport, kSkillDomain, kSkillReady, kSkillCooldownPrefix, kSkillActivePrefix,
    kMinimapTitle, kMinimapHint, kTutorialTitle, kTutorialMove, kTutorialTalk, kTutorialAttack, kTutorialDodge,
    kTutorialTeleport, kTutorialDomain, kTutorialDone, kToastSaveSlot, kToastMinimapOn, kToastMinimapOff,
    kToastNoMp, kToastTeleportBlocked, kToastDomain, kToastDomainEnd,
    kToastTeamPrefix, kToastAllyDownPrefix, kToastAllyRevivePrefix, kToastHeal,
    kTeamFollow, kTeamAttack, kTeamHold, kAllyNameXiaobai, kAllyNameAgen, kAllyNameShanxin,
    kAllyRoleXiaobai, kAllyRoleAgen, kAllyRoleShanxin, kAllyDownTag,
    kAllyAliveTag, kTeamPanelPrefix, kTeamPanelHint,
    kDebugSkillsPrefix, kDebugDomainMid, kDebugOutCombatMid, kDebugTeamPrefix, kDebugTeamMid, kDebugAllySep,
    kDebugAllyDown, kDebugKeys3, kDebugStun, kDebugSlow,
    kDebugHeader, kDebugClose, kDebugFps, kDebugFrameMs, kDebugMs,
    kDebugMapPrefix, kDebugGridMiddle, kDebugGridSuffix,
    kDebugPlayerPrefix, kDebugTilePrefix, kDebugStatusPrefix, kDebugHpPrefix,
    kStatusIdle, kStatusMove, kStatusBlocked,
    kDebugCameraPrefix, kDebugShakePrefix,
    kDebugEnemiesPrefix, kDebugEnemiesMid, kDebugAggroMid, kDebugKillsMid,
    kDebugGrowthPrefix, kDebugRaceMid, kDebugXpMid, kDebugPoolPrefix, kDebugMpMid, kDebugSpiritMid, kDebugRedMid,
    kDebugRedNone,
    kDebugCachePrefix, kDebugCacheJson, kDebugCacheSound,
    kDebugKeys1, kDebugKeys2, kDebugSpawnPrefix,
    // M5 文本
    kQuestPanelMain, kQuestPanelMainDone, kQuestPanelRelics, kRelicEye, kRelicKey, kRelicToken, kRelicYes, kRelicNo,
    kRelicSep, kQuestPanelSide, kQuestPanelSideNone, kQuestPanelItems, kQuestTagReady, kQuestTagActive, kQuestMidDot,
    kInteractTalk, kInteractShop, kInteractBoard, kInteractSave, kInteractPortal, kInteractChest, kInteractPickup,
    kInteractDeer, kInteractTrial, kInteractAltar,
    kToastItemPrefix, kToastGainMid, kToastSaveOk, kToastPortalUnlocked, kToastNeedKey, kToastTrialCleared,
    kToastTrialRunning, kToastChestEmpty, kToastNoHeal, kToastNoMpPill, kToastHpFull, kToastMpFull, kToastUseHeal,
    kToastUseMp, kToastTeamFormed, kToastAcceptPrefix, kToastReadyPrefix, kToastCompletePrefix, kToastSideBusy,
    kToastBadgeTip, kToastBossPhase2, kToastBossPhase3, kToastDomainFull, kToastDeerFound, kToastDeerDelivered,
    kToastTurnInBoard, kToastTurnInShanxin, kToastMapLoadFail,
    kBossName, kBossPhase1, kBossPhase2, kBossPhase3,
    kDebugStoryPrefix, kDebugKeys4, kDebugStoryNone,
    // 实体状态名 / 敌人名（调试面板与敌人名牌使用）
    actor_text::kStateIdle, actor_text::kStateRun, actor_text::kStateAttack, actor_text::kStateDodge,
    actor_text::kStateHurt, actor_text::kStateDead, actor_text::kStatePatrol, actor_text::kStateChase,
    actor_text::kStateReturn, actor_text::kEnemyImp, actor_text::kEnemyBandit, actor_text::kEnemyWolf,
    actor_text::kEnemyGuard, actor_text::kEnemyWanderer, actor_text::kEnemyChilian, actor_text::kEnemyGuizhen,
    actor_text::kRedNameTag,
    actor_text::kEnemyRabbit, actor_text::kEnemyDeer, actor_text::kEnemyBoar, actor_text::kEnemyRuinGuard,
    actor_text::kEnemyChixiao, actor_text::kEnemyMobai, actor_text::kEnemyQinglan, actor_text::kEnemyJuntian,
    actor_text::kEnemyRiftPatrol,
};

}  // namespace world_text

// 世界场景：瓦片地图 + 角色成长/种族/红名 + 敌人 AI（含玩家 NPC 交叉战斗）+ 狼群共享血池 + 掉落
//           + 传送 / 领域 / 灵力回复 + 队友 AI 与指令（M4）
//           + 5 张世界地图 / 交互物 / 装备 / 对话 / 任务 / 主线 / 支线 / 终局 Boss / 结局（M5）
class WorldScene final : public Scene {
public:
    ~WorldScene() override;
    void OnEnter(Game& game) override;
    void OnExit(Game& game) override;
    void Update(Game& game, float dt) override;
    void Draw(const Game& game) override;
    void PrintDiagnostics() const override;

private:
    struct Drop {
        Vector2 pos{};
        int amount = 0;
        float age = 0.0f;
    };

    // ---- M5 数据结构 ----
    enum class Cutscene { None, Ambush, BossStart };
    struct PendingDialogue {
        std::shared_ptr<DialogueResult> out;
        std::function<void(int)> onDone;
    };
    struct BossBolt {
        Vector2 pos{};
        Vector2 vel{};
        float radius = 18.0f;
        float life = 0.0f;
        float atk = 0.0f;
        float mult = 0.8f;
    };
    struct SwordDrop {
        Vector2 pos{};
        float radius = 64.0f;
        float timer = 0.0f;
        float delay = 0.75f;
        bool resolved = false;
        float fade = 0.25f;
        float atk = 0.0f;
        float mult = 1.1f;
    };

    void LoadSounds();
    void SpawnEnemies();
    Enemy* FindEnemyById(const std::string& id);
    void SyncExternalTargets();
    void RunNpcScan();
    void UpdateWolfPacks(bool log);
    void UpdateDrops(float dt, bool log);
    void ResolvePlayerAttack(Game& game);
    void ResolveEnemyAttack(Enemy& enemy, Game& game);
    void ResolveEnemyAttackOnPlayer(Enemy& enemy, bool log);  // 敌方挥击对玩家分支（领域内减伤 30%）
    // 敌人 / 玩家 NPC 死亡统一结算：掉落灵石、红名（人族玩家击杀同族）、30% 经验（玩家或 NPC 击杀者）、击杀回灵
    void HandleEnemyDeath(Enemy& victim, bool byPlayer, bool log, Enemy* killerNpc = nullptr);
    // 狼群共享池清零：同池联群成员同时死亡；creditPlayer=false 时不计玩家击杀、不给玩家经验（队友击杀）
    void KillWolfPack(const std::shared_ptr<WolfPackPool>& pool, bool log, bool creditPlayer, const char* reason);
    void SeparateBodies();
    void TeleportToSpawn(std::size_t index);
    void ShowToast(std::string text, float duration = 2.0f);
    void DebugGrantXp(bool log);
    void DebugCycleRace(bool log);
    void DebugToggleRedName(bool log);
    void DebugDownAllies(bool log);
    void EnterDeathScene(Game& game, bool fromDebug);

    // ---- M4 技能 ----
    void HandleSkillEvents(bool log);  // 消费传送 / 领域事件：日志 + 特效 + 音效 + toast
    void UpdateDomain(float dt, bool log);  // 领域：范围内敌人减速 + 每 0.5s 结算一跳
    void DomainTick(bool log);
    // ---- M4 队友 ----
    Vector2 AllySlot(int index) const;  // 跟随位（玩家身后 48px，按队友错开）
    void UpdateCompanions(float dt, bool log);
    void AllyStrike(Companion& ally, Enemy& target, int dmg, bool crit, const char* tag, bool log);

    // ---- M5 世界内容与主线（WorldSceneM5.cpp） ----
    void StartSession(Game& game);                                  // 新游戏 / 死亡继承后的会话初始化
    bool LoadMapOnly(const std::string& mapId);                     // 仅加载地图 + 刷新敌人（不移动玩家）
    void EnterMap(const std::string& mapId, const std::string& spawnId, bool log);
    void SpawnAlliesNear(Vector2 center);
    bool PollPendingOverlays(Game& game, bool log);                 // 对话 / 商店覆盖层结束后的回调处理
    void StartDialogue(Game& game, DialogueScript script, std::function<void(int)> onDone);
    void OpenShop(Game& game, bool log);
    void UpdateInteractions(Game& game, float dt, bool log);
    void HandleInteract(Game& game, const MapObject& ob, bool log);
    void HandleBoard(Game& game, bool log);
    void UpdateQuests(bool log);
    void HandleQuestEvents(bool log);
    void GrantItem(ItemId id, int n, bool log);
    void SyncEquipment();
    void UseConsumableItem(bool heal, bool log);
    void UpdateStory(Game& game, float dt, bool log);
    void UpdateTrial(Game& game, float dt, bool log);
    void StartTrial(Game& game, bool log);
    void SpawnTrialWave(int wave, bool log);
    bool AnyTrialEnemyAlive() const;
    void UpdateBoss(float dt, bool log);
    void ApplyBossRawHit(float atk, float mult, Vector2 srcPos, const char* tag, bool log);
    void UpdateCutscene(Game& game, float dt, bool log);
    void BeginAmbushCutscene(bool log);
    void BeginDomainBurst(bool log);
    Enemy* SpawnSpecialEnemy(EnemyKind kind, const std::string& id, Vector2 pos, float patrol, unsigned seed,
                             bool frozen);
    void UpdateM5(Game& game, float dt, bool log);
    void OnEnemyKilledM5(const Enemy& victim, bool byPlayer, bool log, Enemy* killerNpc);
    void DebugCycleMap(bool log);
    void DebugAdvanceStory(bool log);
    WorldPersist CapturePersist() const;
    const MapObject* FindObjectById(const std::string& id) const;
    void DrawObjectsM5() const;
    void DrawHudM5(const Game& game) const;

    void StartTutorial(bool enabled);
    void AdvanceTutorial(int step, bool log);
    void UpdateBgm();

    void DrawObjects() const;   // 路牌 + M5 交互物 + 灵石掉落（世界坐标）
    void DrawDomainFx() const;  // 领域圆环（地面层）
    void DrawEntities() const;
    void DrawDebugWorld() const;
    void DrawHud(const Game& game) const;
    void DrawPlayerStatus() const;
    void DrawAllyPanel() const;
    // M8：小地图 / 地图层渲染缓存（在 Update 开头、BeginTextureMode 之外烘焙）
    void EnsureRenderCaches();
    void EnsureMinimapCache();
    void DrawMinimap() const;   // M6：左下小地图（Tab 开关；M8 底图缓存 1 次贴图）
    void DrawTutorial() const;  // M6：新手引导气泡
    void DrawSkillBar() const;
    void DrawWolfPoolHud() const;
    void DrawDebugPanel(const Game& game) const;
    void DrawDamageVignette() const;
    void DrawToast() const;

    TileMap map_;
    Texture2D tileset_{};
    CameraController cam_;
    Player player_;
    std::vector<Enemy> enemies_;
    std::vector<Companion> allies_;  // M4-4：小白 / 阿根 / 山新
    std::vector<std::shared_ptr<WolfPackPool>> packs_;
    std::vector<Drop> drops_;
    CombatEffects effects_;
    std::mt19937 rng_{20261217u};

    float hitStop_ = 0.0f;       // 顿帧剩余（命中 0.04s / 击杀 0.08s）
    float damageFlash_ = 0.0f;   // 玩家受击屏幕边缘红闪
    int kills_ = 0;
    int totalEnemies_ = 0;
    int spirit_ = 0;             // 灵石（M3-5 掉落拾取；死亡归零）
    int frame_ = 0;
    float t_ = 0.0f;
    bool debug_ = false;
    bool deathTriggered_ = false;
    std::size_t spawnIndex_ = 0;
    float npcScanTimer_ = 0.0f;  // NPC 每 0.4s 选一次外部目标
    TeamCommand teamCommand_ = TeamCommand::Follow;  // M4-5 队友指令
    float domainTickTimer_ = 0.0f;                   // M4-2 领域伤害累计
    bool domainWasActive_ = false;                   // 领域展开帧标记（展开瞬间先跳一次）

    std::string toastText_;
    float toastTimer_ = 0.0f;

    // ---- M5 世界内容与主线状态 ----
    Inventory inv_;
    QuestSystem quests_;
    std::set<std::string> defeated_;        // "<mapId>:<enemyId>"
    std::set<std::string> openedChests_;    // "<mapId>:<chestId>"
    std::set<std::string> claimedPickups_;  // "<mapId>:<pickupId>"
    std::set<std::string> unlockedPortals_; // portal 对象 id
    std::set<std::string> flags_;           // 一次性剧情标记
    std::set<std::string> notifiedPacks_;   // 已计入任务进度的狼群 "<mapId>:<packId>"
    std::string mapId_ = "town";
    bool legacyMode_ = false;    // 旧 m1_test_field（M4 行为：立即组队、无剧情）
    bool teamFormed_ = false;    // 山新三人已入队（npc_shanxin 等隐藏）
    bool bossActive_ = false;    // HUD 显示 Boss 血条
    bool bossDefeated_ = false;
    bool bossFight_ = false;     // 终局 Boss 战（队友强制倒地、禁止存档复活）
    int bossPhase_ = 1;
    float bossSpecialTimer_ = 0.0f;
    float bossDashTimer_ = 0.0f;   // > 0 表示正在冲锋斩
    float bossSwordTimer_ = 0.0f;
    bool bossDashHit_ = false;
    Vector2 bossDashDir_{};
    Vector2 arenaCenter_{};
    std::vector<BossBolt> bossBolts_;
    std::vector<SwordDrop> swordDrops_;
    bool trialActive_ = false;
    int trialWave_ = 0;
    float trialWaveDelay_ = 0.0f;
    Cutscene cutscene_ = Cutscene::None;
    float cutsceneTimer_ = 0.0f;
    float endingTimer_ = 0.0f;  // > 0：结局切入倒计时
    const MapObject* interactTarget_ = nullptr;
    std::string interactPrompt_;
    PendingDialogue pendingDialogue_{};
    std::shared_ptr<ShopResult> pendingShop_;
    bool escortActive_ = false;  // 灵鹿护送中
    Vector2 escortPos_{};
    float doorCooldown_ = 0.0f;
    float tauntCooldown_ = 0.0f;

    // ---- M6：存档 / 游玩时长 / 新手引导 ----
    int activeSlot_ = -1;          // 绑定的存档槽位（0..2；-1 = 尚未绑定）
    int playSeconds_ = 0;          // 累计游玩秒数（写入存档）
    float playSecondTimer_ = 0.0f;
    int tutorialStep_ = 6;         // 0 移动 / 1 对话 / 2 攻击 / 3 闪避 / 4 传送 / 5 领域 / 6 完成（隐藏）
    bool tutorialActive_ = false;
    float tutorialTimer_ = 0.0f;
    Vector2 tutorialStartPos_{};
    Texture2D icons_{};            // M6：道具 / 技能图标图集（art.icons；未加载时为空）

    // ---- M8：小地图底图缓存（RenderTexture，本地图专用） ----
    mutable RenderTexture2D minimapTex_{};
    mutable std::string minimapTexKey_;
    mutable int minimapTexW_ = 0;
    mutable int minimapTexH_ = 0;
};

}  // namespace zszm