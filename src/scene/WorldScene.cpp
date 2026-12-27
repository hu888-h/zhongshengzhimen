#include "scene/WorldScene.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "app/Game.h"
#include "core/Assets.h"
#include "core/Config.h"
#include "core/Fonts.h"
#include "core/Input.h"
#include "core/Settings.h"
#include "scene/DeathScene.h"
#include "scene/EndingScene.h"
#include "scene/PauseScene.h"
#include "system/SaveSystem.h"
#include "world/Collision.h"
#include "world/Tileset.h"

namespace zszm {

namespace {

// 调色板（与标题画面一致：墨绿夜色 + 灵力青绿 #7CF5C4）
constexpr Color kIvory = {244, 240, 223, 255};
constexpr Color kAccent = {124, 245, 196, 255};
constexpr Color kCrit = {255, 214, 110, 255};
constexpr Color kHurt = {255, 118, 104, 255};

Color Alpha(Color c, float a) { return Fade(c, std::clamp(a, 0.0f, 1.0f)); }

constexpr const char* kSfxIds[] = {
    "attack1", "attack2", "attack3", "hit", "crit", "hurt", "dodge", "enemy_attack", "enemy_die", "player_die",
    // M4：传送 / 领域 / 治愈 / 队友普攻 / 队友技能
    "teleport", "domain", "heal", "ally_attack", "skill",
};

}  // namespace

// ---------------------------------------------------------------------------
// 生命周期
// ---------------------------------------------------------------------------

void WorldScene::OnEnter(Game& game) {
    Assets& assets = Assets::Instance();
    // M6-4：优先使用美术图集（assets/art/tileset.png），缺失时回退程序化占位瓦片
    if (assets.FindTexture("art.tileset").id == 0) assets.LoadTexture("art.tileset", "art/tileset.png");
    tileset_ = assets.FindTexture("art.tileset");
    if (tileset_.id == 0) tileset_ = assets.FindTexture("tileset.placeholder");
    if (assets.FindTexture("art.icons").id == 0) assets.LoadTexture("art.icons", "art/icons.png");
    icons_ = assets.FindTexture("art.icons");
    LoadSounds();
    // M5：按 --map / 死亡继承 / 新游戏 初始化整局会话（地图、玩家、队友、任务、字体）
    StartSession(game);
}

void WorldScene::OnExit(Game& game) {
    (void)game;
}

void WorldScene::LoadSounds() {
    Assets& assets = Assets::Instance();
    for (const char* id : kSfxIds) {
        assets.LoadSound(std::string("sfx.") + id, std::string("sfx/") + id + ".wav");
    }
}

void WorldScene::SpawnEnemies() {
    enemies_.clear();
    packs_.clear();
    std::unordered_map<std::string, std::shared_ptr<WolfPackPool>> packMap;
    unsigned idx = 0;
    for (const MapEnemy& me : map_.enemies()) {
        EnemyKind kind = EnemyKind::Imp;
        if (!EnemyKindFromId(me.kind, kind)) {
            std::fprintf(stderr, "[world] unknown enemy kind '%s' (%s)\n", me.kind.c_str(), me.id.c_str());
            continue;
        }
        // M5：本局已被击败的敌人不再刷新（死亡继承 / 重进地图）
        if (defeated_.count(mapId_ + ":" + me.id) > 0) continue;
        Enemy e;
        const Vector2 spawn = FindFreeSpotNear(map_, Vector2{me.x, me.y}, 12.0f);
        e.Init(kind, me.id, spawn, me.patrol_radius, 4100u + idx * 7919u);
        // M3-7 狼群共享血池：同一 pack id 的狼共享 pool = 60 × 成员数
        if (!me.pack.empty() && e.is_wolf()) {
            std::shared_ptr<WolfPackPool>& pool = packMap[me.pack];
            if (!pool) {
                pool = std::make_shared<WolfPackPool>();
                pool->id = me.pack;
            }
            pool->maxHp += e.per_wolf_hp();
            pool->hp = pool->maxHp;
            pool->memberCount += 1;
            e.SetPack(pool);
        }
        enemies_.push_back(std::move(e));
        ++idx;
    }
    for (auto& kv : packMap) packs_.push_back(kv.second);
    totalEnemies_ = static_cast<int>(enemies_.size());
}

Enemy* WorldScene::FindEnemyById(const std::string& id) {
    if (id.empty()) return nullptr;
    for (Enemy& e : enemies_) {
        if (e.id() == id) return &e;
    }
    return nullptr;
}

void WorldScene::ShowToast(std::string text, float duration) {
    toastText_ = std::move(text);
    toastTimer_ = duration;
}

// ---------------------------------------------------------------------------
// 更新
// ---------------------------------------------------------------------------

void WorldScene::Update(Game& game, float dt) {
    ++frame_;
    t_ += dt;
    // M8：在 Update 阶段（非任何 RenderTexture 渲染批次内）惰性烘焙地图层与小地图缓存
    EnsureRenderCaches();
    InputMap& input = InputMap::Instance();
    const bool log = game.options().combatLog;

    // M5：对话 / 商店覆盖层结束后的回调结算（本帧不再推进世界）
    if (PollPendingOverlays(game, log)) return;

    if (input.Pressed(Action::Pause)) {
        game.PushScene(std::make_unique<PauseScene>());
        return;
    }

    // M6：游玩时长累计 + 新手引导（移动步数）+ 小地图开关（Tab，持久化到 settings.json）
    playSecondTimer_ += dt;
    while (playSecondTimer_ >= 1.0f) {
        playSecondTimer_ -= 1.0f;
        ++playSeconds_;
    }
    if (tutorialActive_ && tutorialStep_ == 0 && Dist(player_.pos(), tutorialStartPos_) > 56.0f) {
        AdvanceTutorial(0, log);
    }
    if (tutorialActive_) tutorialTimer_ += dt;
    if (input.Pressed(Action::QuestPanel)) {
        const bool on = !Settings::Instance().minimap();
        Settings::Instance().SetMinimap(on);
        ShowToast(std::string(on ? world_text::kToastMinimapOn : world_text::kToastMinimapOff), 1.2f);
        if (log) std::printf("[combat] f=%d minimap=%d\n", frame_, on ? 1 : 0);
    }

    if (input.Pressed(Action::DebugOverlay)) debug_ = !debug_;
    if (debug_) {
        if (input.Pressed(Action::DebugTeleport) && !map_.spawns().empty()) {
            spawnIndex_ = (spawnIndex_ + 1) % map_.spawns().size();
            TeleportToSpawn(spawnIndex_);
        }
        if (input.Pressed(Action::DebugShake)) {
            cam_.Shake(10.0f, 0.45f);
        }
        if (input.Pressed(Action::DebugDeath)) {
            EnterDeathScene(game, true);
            return;
        }
        if (input.Pressed(Action::DebugEnding)) {
            game.PushScene(std::make_unique<EndingScene>());
            return;
        }
        if (input.Pressed(Action::DebugHurt)) {
            const Vector2 back = NormalizeOr(Vector2{-player_.facing().x, -player_.facing().y}, Vector2{1.0f, 0.0f});
            if (player_.TakeHit(30, back, 20.0f)) {
                damageFlash_ = 0.35f;
                cam_.Shake(3.0f, 0.14f);
                effects_.AddDamageNumber(Vector2{player_.pos().x, player_.pos().y - 30.0f}, 30, false, true);
                effects_.AddHitBurst(player_.pos(), back, kHurt, 8);
                Assets::Instance().PlaySfx("sfx.hurt", 0.85f);
                if (log) {
                    std::printf("[combat] f=%d player-hurt-by-debug dmg=30 hp=%.0f/%.0f\n", frame_, player_.hp(),
                                player_.max_hp());
                }
            }
        }
        // M3 调试：F7 经验+100 / F8 切换种族 / F9 红名；M4 调试：F10 队友倒地测试
        if (input.Pressed(Action::DebugXp)) DebugGrantXp(log);
        if (input.Pressed(Action::DebugRace)) DebugCycleRace(log);
        if (input.Pressed(Action::DebugRed)) DebugToggleRedName(log);
        if (input.Pressed(Action::DebugAlly)) DebugDownAllies(log);
        // M5 调试：F12 切换地图 / P 推进主线
        if (input.Pressed(Action::DebugMap) && !legacyMode_) DebugCycleMap(log);
        if (input.Pressed(Action::DebugStory) && !legacyMode_) DebugAdvanceStory(log);
    }

    // 顿帧：冻结世界模拟（震屏仍衰减，让画面有定格冲击感）
    if (hitStop_ > 0.0f) {
        hitStop_ -= dt;
        cam_.Update(dt);
        return;
    }

    // ---- 玩家 ----
    player_.Update(map_, input, dt);
    {
        const bool evDodge = player_.ConsumeEvent(PlayerEvent::Dodge);
        const bool evBlocked = player_.ConsumeEvent(PlayerEvent::DodgeBlocked);
        const bool evAtk = player_.ConsumeEvent(PlayerEvent::AttackStart);
        const bool evRedEnd = player_.ConsumeEvent(PlayerEvent::RedNameEnd);
        if (log) {
            if (evDodge) std::printf("[combat] f=%d player-dodge\n", frame_);
            if (evBlocked) std::printf("[combat] f=%d player-dodge-blocked\n", frame_);
            if (evAtk) {
                std::printf("[combat] f=%d player-attack-start stage=%d pos=(%.1f, %.1f)\n", frame_,
                            player_.attack_stage(), player_.pos().x, player_.pos().y);
            }
            if (evRedEnd) std::printf("[combat] f=%d redname-end\n", frame_);
        }
        if (evRedEnd) ShowToast(std::string(world_text::kToastRedEnd), 1.6f);
        // M6 新手引导：攻击 / 闪避
        if (evAtk) AdvanceTutorial(2, log);
        if (evDodge) AdvanceTutorial(3, log);
    }

    // M4-1/2：传送 / 领域事件（日志 + 特效 + 提示）
    HandleSkillEvents(log);

    // M5：交互（E 对话 / 商店 / 宝箱 / 传送阵 / 存档点 / 祭坛 …）、门切换地图；R 回春丹 / T 聚灵丹
    if (!legacyMode_) {
        UpdateInteractions(game, dt, log);
        if (input.Pressed(Action::UseHeal)) UseConsumableItem(true, log);
        if (input.Pressed(Action::UseMp)) UseConsumableItem(false, log);
    }

    // M4-5：Q 循环队友指令（跟随 → 进攻 → 待命）
    if (input.Pressed(Action::TeamCommand)) {
        teamCommand_ = NextTeamCommand(teamCommand_);
        ShowToast(std::string(world_text::kToastTeamPrefix) + std::string(TeamCommandName(teamCommand_)), 1.6f);
        if (log) {
            std::printf("[combat] f=%d team-command %s\n", frame_, std::string(TeamCommandId(teamCommand_)).c_str());
        }
    }

    if (player_.ConsumeAttackHit()) ResolvePlayerAttack(game);

    // M4-2：领域（范围内敌人减速 + 周期伤害）
    UpdateDomain(dt, log);

    // ---- 外部目标同步 + 玩家 NPC 选目标（每 0.4s） ----
    SyncExternalTargets();
    npcScanTimer_ -= dt;
    if (npcScanTimer_ <= 0.0f) {
        npcScanTimer_ = 0.4f;
        RunNpcScan();
        SyncExternalTargets();
    }

    // ---- 敌人 ----
    for (Enemy& e : enemies_) {
        e.Update(map_, player_, dt);
        const bool aggro = e.ConsumeEvent(EnemyEvent::Aggro);
        const bool leash = e.ConsumeEvent(EnemyEvent::Leash);
        const bool atk = e.ConsumeEvent(EnemyEvent::AttackStart);
        if (log) {
            if (aggro) std::printf("[combat] f=%d enemy-aggro %s\n", frame_, e.id().c_str());
            if (leash) std::printf("[combat] f=%d enemy-leash %s\n", frame_, e.id().c_str());
            if (atk) std::printf("[combat] f=%d enemy-attack-start %s\n", frame_, e.id().c_str());
        }
    }
    for (Enemy& e : enemies_) {
        if (e.ConsumeAttackHit()) ResolveEnemyAttack(e, game);
    }

    // M4-4/5：队友跟随 / 进攻 / 待命、普攻与技能、倒地与起身
    UpdateCompanions(dt, log);

    // ---- 狼群共享池：落单脱群判定 ----
    UpdateWolfPacks(log);

    SeparateBodies();

    enemies_.erase(std::remove_if(enemies_.begin(), enemies_.end(),
                                  [](const Enemy& e) { return e.Removable(); }),
                   enemies_.end());

    UpdateDrops(dt, log);

    // M5：剧情区域 / 任务 / 门槛试炼 / 终局 Boss / 演出 / 结局倒计时
    if (!legacyMode_) UpdateM5(game, dt, log);

    effects_.Update(dt);
    if (damageFlash_ > 0.0f) damageFlash_ = std::max(0.0f, damageFlash_ - dt);
    if (toastTimer_ > 0.0f) toastTimer_ -= dt;

    cam_.SetTarget(player_.pos());
    cam_.Update(dt);

    // 死亡流程：死亡动画（1.0s）播完后切入死亡结算场景（M3-3 展示死亡归零前后数据）
    if (player_.DeathFinished() && !deathTriggered_) {
        deathTriggered_ = true;
        if (log) std::printf("[combat] f=%d player-dead -> DeathScene\n", frame_);
        EnterDeathScene(game, false);
        return;
    }

    // M6：BGM 随场景状态切换（镇子 / 野外探索 / 终局 Boss）
    UpdateBgm();
}

void WorldScene::UpdateBgm() {
    if (legacyMode_) {
        Assets::Instance().PlayBgm("explore", "bgm/explore.ogg");
    } else if (bossActive_ && bossFight_) {
        Assets::Instance().PlayBgm("boss", "bgm/boss.ogg");
    } else if (mapId_ == "town") {
        Assets::Instance().PlayBgm("town", "bgm/town.ogg");
    } else {
        Assets::Instance().PlayBgm("explore", "bgm/explore.ogg");
    }
}

// ---- M6：新手引导（新游戏云栖镇 6 步：移动 → 对话 → 攻击 → 闪避 → 传送 → 领域） ----

void WorldScene::StartTutorial(bool enabled) {
    tutorialActive_ = enabled;
    tutorialStep_ = enabled ? 0 : 6;
    tutorialTimer_ = 0.0f;
    tutorialStartPos_ = tutorialActive_ ? player_.pos() : Vector2{0.0f, 0.0f};
}

void WorldScene::AdvanceTutorial(int step, bool log) {
    if (!tutorialActive_ || tutorialStep_ != step) return;
    ++tutorialStep_;
    tutorialTimer_ = 0.0f;
    Assets::Instance().PlaySfx("sfx.heal", 0.3f);
    if (log) std::printf("[combat] f=%d tutorial step=%d/%d\n", frame_, tutorialStep_, 6);
    if (tutorialStep_ >= 6) {
        tutorialActive_ = false;  // 引导完成：气泡隐藏，提示一次 toast
        ShowToast(std::string(world_text::kTutorialDone), 2.4f);
    }
}

void WorldScene::EnterDeathScene(Game& game, bool fromDebug) {
    const bool log = game.options().combatLog;
    // M5：死亡前保存会话状态——回到标题后重新进入世界时继承任务进度与关键道具（等级/经验/灵石/装备归零）
    if (!legacyMode_) {
        WorldPersist p = CapturePersist();
        // M6-1：已绑定存档槽位时，把「归零后」的状态写入该槽位（dead=true）
        if (activeSlot_ >= 0 && activeSlot_ < kSaveSlots) {
            WorldPersist deadP = p;
            deadP.level = 1;
            deadP.xpPool = 0;
            deadP.spirit = 0;
            deadP.inventory.ClearOnDeath();
            deadP.fromLoad = false;
            deadP.activeSlot = activeSlot_;
            deadP.posX = -1.0f;
            deadP.posY = -1.0f;
            SaveMeta meta;
            meta.slot = activeSlot_;
            meta.dead = true;
            meta.savedAt = NowTimestamp();
            meta.mapId = "town";
            meta.mapName = "云栖镇";
            meta.race = p.race;
            meta.mainQuest = quests_.CurrentMain() != nullptr ? quests_.CurrentMain()->id : std::string("done");
            meta.level = 1;
            meta.xpPool = 0;
            meta.spirit = 0;
            meta.playSeconds = playSeconds_;
            meta.sideDone = quests_.side_completed();
            std::string path;
            const bool ok = WriteSlot(activeSlot_, deadP, meta, &path);
            if (log) {
                std::printf("[combat] f=%d death-save ok=%d slot=%d path=%s\n", frame_, ok ? 1 : 0, activeSlot_ + 1,
                            path.c_str());
            }
        }
        p.activeSlot = activeSlot_;
        p.fromLoad = false;
        world_respawn::Store(p);
    }
    DeathSummary s;
    s.level = player_.level();
    s.xpPool = player_.xp_pool();
    s.spirit = spirit_;
    s.kills = kills_;
    s.savedSlot = (!legacyMode_ && activeSlot_ >= 0) ? activeSlot_ : -1;
    if (log) {
        std::printf("[combat] f=%d %sdeath-reset from-level=%d xp=%d spirit=%d kills=%d -> level=1 xp=0 saved-slot=%d\n",
                    frame_, fromDebug ? "debug-" : "", s.level, s.xpPool, s.spirit, s.kills, s.savedSlot);
    }
    game.PushScene(std::make_unique<DeathScene>(s));
}

// ---- 调试：成长 / 种族 / 红名 ----

void WorldScene::DebugGrantXp(bool log) {
    const int oldLv = player_.level();
    const int ups = player_.AddXp(100);
    ShowToast(std::string(world_text::kToastXpGain), 1.4f);
    if (log) {
        std::printf("[combat] f=%d debug-xp +100 total=%d level=%d\n", frame_, player_.xp_pool(), player_.level());
    }
    if (ups > 0) {
        ShowToast(std::string(world_text::kToastLevelUpPrefix) + std::to_string(player_.level()), 1.8f);
        if (log) {
            std::printf("[combat] f=%d level-up from=%d to=%d hp=%.0f atk=%.1f def=%.0f spd=%.0f mp=%.0f\n", frame_,
                        oldLv, player_.level(), player_.max_hp(), player_.stats().atk, player_.stats().def,
                        player_.stats().speed, player_.max_mp());
        }
    }
}

void WorldScene::DebugCycleRace(bool log) {
    const Race next = NextRace(player_.race());
    player_.SetRace(next);
    ShowToast(std::string(world_text::kToastRacePrefix) + std::string(RaceName(next)), 1.6f);
    if (log) {
        std::printf("[combat] f=%d debug-race race=%s lv=%d hp=%.0f atk=%.1f def=%.0f spd=%.0f mp=%.0f\n", frame_,
                    std::string(RaceId(next)).c_str(), player_.level(), player_.max_hp(), player_.stats().atk,
                    player_.stats().def, player_.stats().speed, player_.max_mp());
    }
}

void WorldScene::DebugToggleRedName(bool log) {
    if (!player_.race_def().canRedName) {
        ShowToast(std::string(world_text::kToastRedOnlyHuman), 1.6f);
        if (log) {
            std::printf("[combat] f=%d debug-red denied race=%s\n", frame_,
                        std::string(RaceId(player_.race())).c_str());
        }
        return;
    }
    if (player_.red_name()) {
        player_.ClearRedName();
        ShowToast(std::string(world_text::kToastRedCleared), 1.4f);
        if (log) std::printf("[combat] f=%d debug-red off\n", frame_);
    } else if (player_.BecomeRedName()) {
        ShowToast(std::string(world_text::kToastRedActive), 1.6f);
        if (log) std::printf("[combat] f=%d debug-red on 300s\n", frame_);
    }
}

// M4 调试：F10 让全部存活队友直接倒地（验证 5s 自动起身 / 玩家靠近扶起）
void WorldScene::DebugDownAllies(bool log) {
    std::string names;
    for (Companion& a : allies_) {
        if (!a.IsAlive()) continue;
        a.ForceDown();
        if (!names.empty()) names += ",";
        names += a.def().id;
        ShowToast(std::string(world_text::kToastAllyDownPrefix) + std::string(a.def().name), 1.8f);
    }
    if (log) std::printf("[combat] f=%d debug-ally-down %s\n", frame_, names.empty() ? "none" : names.c_str());
}

// ---- M4-1/2：传送 / 领域事件 ----

void WorldScene::HandleSkillEvents(bool log) {
    if (player_.ConsumeEvent(PlayerEvent::Teleport)) {
        const Vector2 from = player_.last_teleport_from();
        const Vector2 to = player_.last_teleport_to();
        effects_.AddBolt(from, to, kAccent, 3.0f, 0.24f);
        effects_.AddRing(from, 20.0f, kAccent, 0.34f);
        effects_.AddRing(to, 28.0f, kAccent, 0.34f);
        Assets::Instance().PlaySfx("sfx.teleport", 0.8f);
        AdvanceTutorial(4, log);  // M6 新手引导：传送
        if (log) {
            std::printf("[combat] f=%d skill-teleport from=(%.1f, %.1f) to=(%.1f, %.1f) dist=%.0f backtrack=%d "
                        "cost=%.1f cd=%.1f mp=%.1f\n",
                        frame_, from.x, from.y, to.x, to.y, Dist(from, to), player_.teleport_backtrack_px(),
                        player_.teleport_cost(), TeleportCooldownFor(player_.level()), player_.mp());
        }
    }
    if (player_.ConsumeEvent(PlayerEvent::TeleportBlocked)) {
        ShowToast(std::string(world_text::kToastTeleportBlocked), 1.6f);
        if (log) {
            std::printf("[combat] f=%d skill-teleport-blocked pos=(%.1f, %.1f) facing=(%.2f, %.2f)\n", frame_,
                        player_.pos().x, player_.pos().y, player_.facing().x, player_.facing().y);
        }
    }
    if (player_.ConsumeEvent(PlayerEvent::TeleportNoMp)) {
        ShowToast(std::string(world_text::kToastNoMp), 1.4f);
        if (log) {
            std::printf("[combat] f=%d skill-teleport-nomp cost=%.1f mp=%.1f\n", frame_, player_.teleport_cost(),
                        player_.mp());
        }
    }
    if (player_.ConsumeEvent(PlayerEvent::DomainStart)) {
        effects_.AddRing(player_.pos(), player_.domain_radius(), kAccent, 0.5f);
        Assets::Instance().PlaySfx("sfx.domain", 0.8f);
        cam_.Shake(2.0f, 0.16f);
        ShowToast(std::string(world_text::kToastDomain), 1.6f);
        AdvanceTutorial(5, log);  // M6 新手引导：领域
        if (log) {
            std::printf("[combat] f=%d skill-domain cost=%.1f radius=%.0f dur=%.1f cd=%.1f mp=%.1f\n", frame_,
                        player_.domain_cost(), player_.domain_radius(), DomainDurationFor(player_.level()),
                        kDomainCooldown, player_.mp());
        }
    }
    if (player_.ConsumeEvent(PlayerEvent::DomainNoMp)) {
        ShowToast(std::string(world_text::kToastNoMp), 1.4f);
        if (log) {
            std::printf("[combat] f=%d skill-domain-nomp cost=%.1f mp=%.1f\n", frame_, player_.domain_cost(),
                        player_.mp());
        }
    }
    if (player_.ConsumeEvent(PlayerEvent::DomainEnd)) {
        if (log) std::printf("[combat] f=%d domain-end\n", frame_);
    }
}

// 领域只作用于「敌对」目标：Always 敌人，或已起仇恨的中立 / 守卫（红名时）；演出中被定住的敌人不受伤害
static bool DomainTargetable(const Enemy& e) {
    return e.IsAlive() && !e.frozen() && (e.def().hostility == Hostility::Always || e.aggro());
}

void WorldScene::UpdateDomain(float dt, bool log) {
    if (!player_.domain_active()) {
        domainWasActive_ = false;
        domainTickTimer_ = 0.0f;
        return;
    }
    const Vector2 c = player_.pos();
    const float R = player_.domain_radius();
    // 领域内敌人移速 ×0.6（−40%），离开后 0.25s 衰减失效
    for (Enemy& e : enemies_) {
        if (!DomainTargetable(e)) continue;
        if (Dist(c, e.pos()) <= R + e.radius()) e.ApplySlow(kDomainSlow, 0.25f);
    }
    if (!domainWasActive_) {
        // 展开瞬间立即结算一跳（之后每 0.5s 一跳；5s 共 10 跳）
        domainWasActive_ = true;
        domainTickTimer_ = 0.0f;
        DomainTick(log);
        return;
    }
    domainTickTimer_ += dt;
    while (domainTickTimer_ >= kDomainTickInterval) {
        domainTickTimer_ -= kDomainTickInterval;
        DomainTick(log);
    }
}

void WorldScene::DomainTick(bool log) {
    const Vector2 c = player_.pos();
    const float R = player_.domain_radius();
    bool anyHit = false;
    for (Enemy& e : enemies_) {
        if (!DomainTargetable(e)) continue;
        if (Dist(c, e.pos()) > R + e.radius()) continue;
        const int dmg = ComputeDamage(player_.stats().atk, kDomainTickMult, 0.0f, player_.stats().critMult,
                                      e.stats().def, rng_, nullptr);
        effects_.AddDamageNumber(Vector2{e.pos().x, e.pos().y - 30.0f}, dmg, false, false);
        anyHit = true;
        if (e.pack_linked()) {
            const std::shared_ptr<WolfPackPool>& pool = e.pack();
            pool->hp = std::max(0.0f, pool->hp - static_cast<float>(dmg));
            if (log) {
                std::printf("[combat] f=%d domain-tick target=%s dmg=%d pool=%.0f/%.0f\n", frame_, e.id().c_str(),
                            dmg, pool->hp, pool->maxHp);
            }
            if (pool->hp > 0.0f) {
                for (Enemy& m : enemies_) {
                    if (m.IsAlive() && m.pack_linked() && m.pack() == pool) m.ForceAggro();
                }
            } else {
                if (log) std::printf("[combat] f=%d domain-kill target=%s\n", frame_, e.id().c_str());
                KillWolfPack(pool, log, true, nullptr);
            }
            continue;
        }
        e.TakeDot(dmg);
        if (log) {
            std::printf("[combat] f=%d domain-tick target=%s dmg=%d hp=%.0f/%.0f%s\n", frame_, e.id().c_str(), dmg,
                        e.hp(), e.max_hp(), e.IsAlive() ? "" : " KILL");
        }
        if (!e.IsAlive()) {
            ++kills_;
            effects_.AddDeathBurst(e.pos(), Color{255, 150, 130, 255});
            effects_.AddDeathBurst(e.pos(), Color{190, 255, 228, 255});
            Assets::Instance().PlaySfx("sfx.enemy_die", 0.8f);
            HandleEnemyDeath(e, true, log, nullptr);
        }
    }
    if (anyHit) player_.NotifyCombatAction();
}

// 狼群共享池清零：同池联群成员同时死亡（玩家 / 领域击杀计击杀数并发经验；队友击杀不计）
void WorldScene::KillWolfPack(const std::shared_ptr<WolfPackPool>& pool, bool log, bool creditPlayer,
                              const char* reason) {
    std::vector<Enemy*> members;
    for (Enemy& m : enemies_) {
        if (m.IsAlive() && m.pack_linked() && m.pack() == pool) {
            m.ForceDead();
            members.push_back(&m);
        }
    }
    if (members.empty()) return;
    if (log) {
        if (reason != nullptr) {
            std::printf("[combat] f=%d wolf-pack-down pack=%s members=%zu reason=%s\n", frame_, pool->id.c_str(),
                        members.size(), reason);
        } else {
            std::printf("[combat] f=%d wolf-pack-down pack=%s members=%zu%s\n", frame_, pool->id.c_str(),
                        members.size(), creditPlayer ? "" : " by=ally");
        }
    }
    hitStop_ = std::max(hitStop_, kHitStopKill);
    cam_.Shake(kShakeKill, 0.16f);
    Assets::Instance().PlaySfx("sfx.enemy_die", 0.9f);
    for (Enemy* m : members) {
        if (creditPlayer) ++kills_;
        effects_.AddDeathBurst(m->pos(), Color{255, 130, 130, 255});
        effects_.AddDeathBurst(m->pos(), Color{190, 255, 228, 255});
        HandleEnemyDeath(*m, creditPlayer, log, nullptr);
    }
}

// ---- 外部目标：玩家 NPC 打怪 / 怪物反击 / NPC 互殴（M3-6） ----

void WorldScene::SyncExternalTargets() {
    for (Enemy& e : enemies_) {
        if (e.ai_target_id().empty()) {
            if (e.external_target()) e.ClearExternalTarget();
            continue;
        }
        Enemy* t = FindEnemyById(e.ai_target_id());
        if (t == nullptr || !t->IsAlive()) {
            e.ClearAiTarget();
            e.ClearExternalTarget();
            continue;
        }
        AiTarget at;
        at.pos = t->pos();
        at.radius = t->radius();
        at.alive = true;
        e.SetExternalTarget(at);
    }
}

void WorldScene::RunNpcScan() {
    for (Enemy& e : enemies_) {
        if (!e.IsAlive() || !e.def().playerLike) continue;
        // 红名玩家进入视野：清掉 NPC 目标，交给常规索敌（守卫 / 踏青玩家对红名敌对）
        if (player_.IsAlive() && player_.red_name() && Dist(e.pos(), player_.pos()) <= e.aggro_range() &&
            HasLineOfSight(map_, e.pos(), player_.pos())) {
            if (!e.ai_target_id().empty()) {
                e.ClearAiTarget();
                e.ClearExternalTarget();
            }
            continue;
        }
        if (!e.ai_target_id().empty()) continue;  // 已有外部目标
        const EnemyState st = e.state();
        if (st == EnemyState::Chase || st == EnemyState::Attack || st == EnemyState::Hurt || st == EnemyState::Return) {
            continue;
        }
        Enemy* best = nullptr;
        float bestDist = 1.0e9f;
        if (e.kind() == EnemyKind::Wanderer) {
            // 踏青玩家：150px 内的小妖 / 抢怪玩家，或 170px 内的红名 NPC
            for (Enemy& o : enemies_) {
                if (&o == &e || !o.IsAlive()) continue;
                float radius = 0.0f;
                if (o.kind() == EnemyKind::Imp || o.kind() == EnemyKind::Bandit) radius = 150.0f;
                else if (o.red_name_npc()) radius = 170.0f;
                else continue;
                const float d = Dist(e.pos(), o.pos());
                if (d <= radius && d < bestDist && HasLineOfSight(map_, e.pos(), o.pos())) {
                    best = &o;
                    bestDist = d;
                }
            }
        } else if (e.red_name_npc()) {
            // 红名 NPC：220px 内的踏青玩家
            for (Enemy& o : enemies_) {
                if (&o == &e || !o.IsAlive() || o.kind() != EnemyKind::Wanderer) continue;
                const float d = Dist(e.pos(), o.pos());
                if (d <= 220.0f && d < bestDist && HasLineOfSight(map_, e.pos(), o.pos())) {
                    best = &o;
                    bestDist = d;
                }
            }
        }
        if (best != nullptr) e.SetAiTarget(best->id());
    }
}

// ---- 狼群共享池：落单脱群（M3-7） ----

void WorldScene::UpdateWolfPacks(bool log) {
    for (const std::shared_ptr<WolfPackPool>& pool : packs_) {
        if (!pool || pool->hp <= 0.0f) continue;
        std::vector<Enemy*> linked;
        for (Enemy& e : enemies_) {
            if (e.IsAlive() && e.pack_linked() && e.pack() == pool) linked.push_back(&e);
        }
        if (linked.empty()) continue;
        // 若某只联群狼与同池其余联群成员都相距 > 160px → 落单脱群
        Enemy* lone = nullptr;
        for (Enemy* e : linked) {
            bool hasMate = false;
            for (Enemy* o : linked) {
                if (o != e && Dist(o->pos(), e->pos()) <= 160.0f) {
                    hasMate = true;
                    break;
                }
            }
            if (!hasMate) {
                lone = e;
                break;
            }
        }
        if (lone == nullptr) continue;
        const float per = std::max(1.0f, lone->per_wolf_hp());
        const float carry = std::clamp(pool->hp, 1.0f, per);
        lone->DetachPack(carry);
        pool->hp = std::max(0.0f, pool->hp - carry);
        pool->memberCount = std::max(0, pool->memberCount - 1);
        if (log) {
            std::printf("[combat] f=%d wolf-detach id=%s carry=%.0f pool=%.0f/%.0f\n", frame_, lone->id().c_str(),
                        carry, pool->hp, pool->maxHp);
        }
        if (pool->hp <= 0.0f) {
            std::vector<Enemy*> rest;
            for (Enemy& o : enemies_) {
                if (o.IsAlive() && o.pack_linked() && o.pack() == pool) {
                    o.ForceDead();
                    rest.push_back(&o);
                }
            }
            if (!rest.empty()) {
                if (log) {
                    std::printf("[combat] f=%d wolf-pack-down pack=%s members=%zu reason=detach\n", frame_,
                                pool->id.c_str(), rest.size());
                }
                for (Enemy* m : rest) HandleEnemyDeath(*m, false, log, nullptr);
            }
        }
    }
}

// ---- 掉落：灵石（M3-5） ----

void WorldScene::UpdateDrops(float dt, bool log) {
    const float magnetR = 70.0f;   // 吸附半径
    const float pickR = 16.0f;     // 拾取半径
    for (std::size_t i = 0; i < drops_.size();) {
        Drop& d = drops_[i];
        d.age += dt;
        if (player_.IsAlive()) {
            const Vector2 to{player_.pos().x - d.pos.x, player_.pos().y - d.pos.y};
            const float dist = std::sqrt(to.x * to.x + to.y * to.y);
            if (dist <= magnetR && dist > 0.001f) {
                const float pull = std::min(dist, 420.0f * dt);
                d.pos.x += to.x / dist * pull;
                d.pos.y += to.y / dist * pull;
            }
            if (dist <= pickR) {
                spirit_ += d.amount;
                if (log) {
                    std::printf("[combat] f=%d drop-collect item=spirit +%d total=%d\n", frame_, d.amount, spirit_);
                }
                drops_.erase(drops_.begin() + static_cast<std::ptrdiff_t>(i));
                continue;
            }
        }
        ++i;
    }
}

// ---- 击杀结算：掉落 / 红名 / 30% 经验（M3-2 / M3-4） ----

void WorldScene::HandleEnemyDeath(Enemy& victim, bool byPlayer, bool log, Enemy* killerNpc) {
    // 1) 掉落灵石（守卫不掉落）
    if (victim.def().spiritMax > 0) {
        std::uniform_int_distribution<int> dist(victim.def().spiritMin, victim.def().spiritMax);
        const int amount = dist(rng_);
        if (amount > 0) {
            Drop d;
            d.pos = victim.pos();
            d.amount = amount;
            d.age = 0.0f;
            drops_.push_back(d);
            if (log) {
                std::printf("[combat] f=%d drop-spawn from=%s amount=%d\n", frame_, victim.id().c_str(), amount);
            }
        }
    }

    if (byPlayer) {
        // 2) 红名规则（M3-4）：仅人族玩家击杀同为人族的「玩家」单位 → 红名 300 秒
        if (player_.race_def().canRedName && victim.def().playerLike && victim.race() == Race::Human &&
            !player_.red_name()) {
            if (player_.BecomeRedName()) {
                ShowToast(std::string(world_text::kToastRedGained), 2.2f);
                if (log) {
                    std::printf("[combat] f=%d redname-start %.0fs by=%s\n", frame_, kRedNameDuration,
                                victim.id().c_str());
                }
            }
        }
        // 3) 击杀经验（M3-2）：目标经验池 × 30%（人族 ×1.10）
        int base = 0;
        const int gain = XpForKill(victim.xp_pool(), player_.race(), &base);
        if (gain > 0) {
            const int oldLv = player_.level();
            const int ups = player_.AddXp(gain);
            if (log) {
                std::printf("[combat] f=%d xp-gain target=%s base=%d +%d total=%d level=%d\n", frame_,
                            victim.id().c_str(), base, gain, player_.xp_pool(), player_.level());
            }
            if (ups > 0) {
                ShowToast(std::string(world_text::kToastLevelUpPrefix) + std::to_string(player_.level()), 1.8f);
                if (log) {
                    std::printf("[combat] f=%d level-up from=%d to=%d hp=%.0f atk=%.1f def=%.0f spd=%.0f mp=%.0f\n",
                                frame_, oldLv, player_.level(), player_.max_hp(), player_.stats().atk,
                                player_.stats().def, player_.stats().speed, player_.max_mp());
                }
            }
        }
        // 4) 击杀回复灵力（M4-3）：+10
        const float mpGot = player_.RestoreMp(kMpKillRestore);
        if (mpGot > 0.0f && log) {
            std::printf("[combat] f=%d mp-kill-restore +%.0f mp=%.1f/%.0f\n", frame_, mpGot, player_.mp(),
                        player_.max_mp());
        }
    } else if (killerNpc != nullptr && killerNpc->def().playerLike && victim.xp_pool() > 0) {
        // 4) 玩家 NPC 击杀（M3-6）：同样按目标经验池 30% 获得经验并可能升级
        int base = 0;
        int oldLv = killerNpc->level();
        int newLv = oldLv;
        const int gain = XpForKill(victim.xp_pool(), killerNpc->race(), &base);
        killerNpc->AddNpcXp(gain, &oldLv, &newLv);
        if (log) {
            std::printf("[combat] f=%d npc-kill killer=%s victim=%s base=%d +%d lv=%d\n", frame_,
                        killerNpc->id().c_str(), victim.id().c_str(), base, gain, newLv);
        }
        if (newLv > oldLv && log) {
            std::printf("[combat] f=%d npc-levelup id=%s from=%d to=%d hp=%.0f atk=%.1f def=%.0f spd=%.0f\n", frame_,
                        killerNpc->id().c_str(), oldLv, newLv, killerNpc->stats().maxHp, killerNpc->stats().atk,
                        killerNpc->stats().def, killerNpc->stats().speed);
        }
    }

    // M5：任务击杀 / 狼群击退 / Boss 击杀记录（旧测试场不参与）
    if (!legacyMode_) OnEnemyKilledM5(victim, byPlayer, log, killerNpc);
}

void WorldScene::ResolvePlayerAttack(Game& game) {
    const int stage = player_.attack_stage();
    if (stage < 1 || stage > 3) return;
    const ClawStage& def = kClawStages[stage - 1];
    const bool log = game.options().combatLog;

    effects_.AddSlash(player_.pos(), player_.facing(), def.range, def.arcDeg, stage, false);
    Assets::Instance().PlaySfx(stage == 1 ? "sfx.attack1" : (stage == 2 ? "sfx.attack2" : "sfx.attack3"), 0.6f);
    if (log) {
        std::printf("[combat] f=%d player-attack stage=%d pos=(%.1f, %.1f) facing=(%.2f, %.2f)\n", frame_, stage,
                    player_.pos().x, player_.pos().y, player_.facing().x, player_.facing().y);
    }

    bool anyHit = false;
    for (Enemy& e : enemies_) {
        if (!e.IsAlive() || e.frozen()) continue;  // 演出中被定住的敌人不可被攻击
        if (!InAttackArc(player_.pos(), player_.facing(), e.pos(), e.radius(), def.range, def.arcDeg)) continue;

        bool crit = false;
        const int dmg = ComputeDamage(player_.stats().atk, def.mult, player_.stats().critChance,
                                      player_.stats().critMult, e.stats().def, rng_, &crit);
        const Vector2 dir = NormalizeOr(Vector2{e.pos().x - player_.pos().x, e.pos().y - player_.pos().y},
                                        player_.facing());
        anyHit = true;

        if (e.pack_linked()) {
            // ---- 狼群共享血池（M3-7）：伤害只扣共享池，不扣个体 HP ----
            const std::shared_ptr<WolfPackPool>& pool = e.pack();
            pool->hp = std::max(0.0f, pool->hp - static_cast<float>(dmg));
            effects_.AddDamageNumber(Vector2{e.pos().x, e.pos().y - 30.0f}, dmg, crit, false);
            effects_.AddHitBurst(e.pos(), dir, crit ? kCrit : Color{200, 255, 230, 255}, crit ? 12 : 8);
            if (log) {
                std::printf("[combat] f=%d player-attack-hit stage=%d target=%s dmg=%d crit=%d pool=%.0f/%.0f\n",
                            frame_, stage, e.id().c_str(), dmg, crit ? 1 : 0, pool->hp, pool->maxHp);
                std::printf("[combat] f=%d wolf-pack-hit pool=%.0f/%.0f\n", frame_, pool->hp, pool->maxHp);
            }
            if (pool->hp > 0.0f) {
                hitStop_ = std::max(hitStop_, kHitStopHit);
                cam_.Shake(crit ? 3.0f : kShakeHit, 0.10f);
                Assets::Instance().PlaySfx(crit ? "sfx.crit" : "sfx.hit", 0.85f);
                // 被命中的那只硬直 + 击退；同池全体联群成员获得仇恨
                for (Enemy& m : enemies_) {
                    if (!m.IsAlive() || !m.pack_linked() || m.pack() != pool) continue;
                    if (&m == &e) m.PackBindHit(dir, def.knockback);
                    m.ForceAggro();
                }
            } else {
                // 血池清零：全队同时死亡，逐只结算击杀数 / 30% 经验 / 掉落
                KillWolfPack(pool, log, true, nullptr);
            }
            continue;
        }

        // ---- 普通敌人 / 已脱群的狼 / 玩家 NPC ----
        e.TakeHit(dmg, dir, def.knockback);
        effects_.AddDamageNumber(Vector2{e.pos().x, e.pos().y - 30.0f}, dmg, crit, false);
        effects_.AddHitBurst(e.pos(), dir, crit ? kCrit : Color{200, 255, 230, 255}, crit ? 12 : 8);

        if (e.IsAlive()) {
            hitStop_ = std::max(hitStop_, kHitStopHit);
            cam_.Shake(crit ? 3.0f : kShakeHit, 0.10f);
            Assets::Instance().PlaySfx(crit ? "sfx.crit" : "sfx.hit", 0.85f);
        } else {
            ++kills_;
            hitStop_ = std::max(hitStop_, kHitStopKill);
            cam_.Shake(kShakeKill, 0.16f);
            effects_.AddDeathBurst(e.pos(), Color{255, 150, 130, 255});
            effects_.AddDeathBurst(e.pos(), Color{190, 255, 228, 255});
            Assets::Instance().PlaySfx("sfx.enemy_die", 0.9f);
        }
        if (log) {
            std::printf("[combat] f=%d player-attack-hit stage=%d target=%s dmg=%d crit=%d hp=%.0f/%.0f%s\n",
                        frame_, stage, e.id().c_str(), dmg, crit ? 1 : 0, e.hp(), e.max_hp(),
                        e.IsAlive() ? "" : " KILL");
        }
        if (!e.IsAlive()) HandleEnemyDeath(e, true, log, nullptr);
    }
    if (anyHit) player_.NotifyCombatAction();  // M4-3：造成伤害 → 重置脱战计时
    if (!anyHit && log) {
        std::printf("[combat] f=%d player-attack-miss stage=%d\n", frame_, stage);
    }
}

// ---- M4-4/5：队友（小白 / 阿根 / 山新） ----

Vector2 WorldScene::AllySlot(int index) const {
    // 跟随：玩家身后 48px（按队友错开：小白左后、阿根右后、山新正后稍远）
    const Vector2 f = NormalizeOr(player_.facing(), Vector2{1.0f, 0.0f});
    const Vector2 r{-f.y, f.x};
    float back = kAllyFollowBack;
    float side = 0.0f;
    switch (index) {
        case 0: back = kAllyFollowBack; side = -26.0f; break;
        case 1: back = kAllyFollowBack; side = 26.0f; break;
        default: back = kAllyFollowBack + 16.0f; side = 0.0f; break;
    }
    const Vector2 p{player_.pos().x - f.x * back + r.x * side, player_.pos().y - f.y * back + r.y * side};
    return FindFreeSpotNear(map_, p, 10.0f);
}

void WorldScene::AllyStrike(Companion& a, Enemy& t, int dmg, bool crit, const char* tag, bool log) {
    const Color col = crit ? kCrit : Color{200, 255, 230, 255};
    const Vector2 dir = NormalizeOr(Vector2{t.pos().x - a.pos().x, t.pos().y - a.pos().y}, a.facing());
    effects_.AddDamageNumber(Vector2{t.pos().x, t.pos().y - 30.0f}, dmg, crit, false);
    effects_.AddHitBurst(t.pos(), dir, col, crit ? 12 : 7);

    if (t.pack_linked()) {
        // 狼群共享血池：只扣共享池；清零时同池全灭（不计玩家击杀 / 经验，掉落照常）
        const std::shared_ptr<WolfPackPool>& pool = t.pack();
        pool->hp = std::max(0.0f, pool->hp - static_cast<float>(dmg));
        if (log) {
            std::printf("[combat] f=%d ally-hit ally=%s tag=%s target=%s dmg=%d crit=%d pool=%.0f/%.0f\n", frame_,
                        a.def().id, tag, t.id().c_str(), dmg, crit ? 1 : 0, pool->hp, pool->maxHp);
        }
        if (pool->hp > 0.0f) {
            for (Enemy& m : enemies_) {
                if (m.IsAlive() && m.pack_linked() && m.pack() == pool) m.ForceAggro();
            }
        } else {
            KillWolfPack(pool, log, false, nullptr);
        }
        return;
    }

    t.TakeHit(dmg, dir, 0.0f);  // 队友攻击不击退
    if (log) {
        std::printf("[combat] f=%d ally-hit ally=%s tag=%s target=%s dmg=%d crit=%d hp=%.0f/%.0f%s\n", frame_,
                    a.def().id, tag, t.id().c_str(), dmg, crit ? 1 : 0, t.hp(), t.max_hp(), t.IsAlive() ? "" : " KILL");
    }
    if (!t.IsAlive()) {
        effects_.AddDeathBurst(t.pos(), Color{255, 150, 130, 255});
        effects_.AddDeathBurst(t.pos(), Color{190, 255, 228, 255});
        Assets::Instance().PlaySfx("sfx.enemy_die", 0.8f);
        if (log) std::printf("[combat] f=%d ally-kill ally=%s victim=%s\n", frame_, a.def().id, t.id().c_str());
        HandleEnemyDeath(t, false, log, nullptr);  // 队友击杀：掉落照常，不给玩家经验、不计玩家击杀数
    }
}

void WorldScene::UpdateCompanions(float dt, bool log) {
    // M5：终局 Boss 战期间，队友被钧天的领域压制（强制倒地，不参与战斗直到战斗结束）
    if (bossFight_) {
        for (Companion& a : allies_) {
            if (a.IsAlive()) a.ForceDown();
        }
        return;
    }
    const bool attacking = teamCommand_ == TeamCommand::Attack;
    for (int i = 0; i < static_cast<int>(allies_.size()); ++i) {
        Companion& a = allies_[i];
        a.SyncLevel(player_.level());  // 队友等级跟随玩家等级

        // ---- 目标选择：仅「进攻」指令索敌（320px 内最近；不打未仇恨的中立 / 守卫 NPC） ----
        Enemy* target = nullptr;
        if (attacking && a.IsAlive() && player_.IsAlive()) {
            float best = 1.0e9f;
            for (Enemy& e : enemies_) {
                if (!e.IsAlive() || e.frozen()) continue;
                if (e.def().hostility != Hostility::Always && !e.aggro()) continue;
                const float d = Dist(a.pos(), e.pos());
                if (d > kAllySeekRange || d >= best) continue;
                if (!HasLineOfSight(map_, a.pos(), e.pos())) continue;
                best = d;
                target = &e;
            }
            if (target != nullptr && Dist(player_.pos(), a.pos()) > kAllyLeashFromPlayer) target = nullptr;
        }

        // ---- 移动目标 ----
        Vector2 moveTarget{};
        bool hasMove = false;
        if (a.IsAlive()) {
            if (attacking && target != nullptr) {
                const float stopAt = std::max(8.0f, a.def().attackRange * 0.82f - target->radius());
                if (Dist(a.pos(), target->pos()) > stopAt) {
                    moveTarget = target->pos();
                    hasMove = true;
                }
                a.FaceToward(target->pos());
            } else if (teamCommand_ != TeamCommand::Hold) {
                moveTarget = AllySlot(i);
                hasMove = Dist(a.pos(), moveTarget) > 6.0f;
            }
        }

        bool byPlayer = false;
        const bool revived = a.Update(map_, player_, moveTarget, hasMove, dt, &byPlayer);
        if (revived) {
            ShowToast(std::string(world_text::kToastAllyRevivePrefix) + std::string(a.def().name), 1.6f);
            if (log) {
                std::printf("[combat] f=%d ally-revive ally=%s hp=%.0f/%.0f by=%s\n", frame_, a.def().id, a.hp(),
                            a.max_hp(), byPlayer ? "player" : "auto");
            }
        }
        if (!a.IsAlive()) continue;

        // ---- 小白：治愈（跟随 / 进攻 / 待命均可触发；240px 内血量比例最低的队友 < 100% → 回复 15% 最大 HP） ----
        if (a.kind() == CompanionKind::Xiaobai && a.SkillReady() && player_.IsAlive()) {
            int bestSlot = -1;  // -1 无；0 玩家；j+1 队友下标 j
            float bestRatio = 0.999f;
            float bestMax = 1.0f;
            if (Dist(a.pos(), player_.pos()) <= a.def().skillRange) {
                const float r = player_.hp_ratio();
                if (r < bestRatio) {
                    bestRatio = r;
                    bestSlot = 0;
                    bestMax = player_.max_hp();
                }
            }
            for (int j = 0; j < static_cast<int>(allies_.size()); ++j) {
                const Companion& o = allies_[j];
                if (!o.IsAlive() || Dist(a.pos(), o.pos()) > a.def().skillRange) continue;
                const float r = o.hp_ratio();
                if (r < bestRatio) {
                    bestRatio = r;
                    bestSlot = j + 1;
                    bestMax = o.max_hp();
                }
            }
            if (bestSlot >= 0) {
                const float amount = std::max(1.0f, std::floor(bestMax * a.def().skillHealRatio));
                a.StartSkillCooldown();
                Vector2 tpos = player_.pos();
                std::string tname = "player";
                float afterHp = player_.hp();
                float got = 0.0f;
                if (bestSlot == 0) {
                    a.FaceToward(player_.pos());
                    got = player_.Heal(amount);
                    afterHp = player_.hp();
                    tpos = player_.pos();
                    effects_.AddRing(tpos, 46.0f, Color{150, 255, 190, 255}, 0.5f);
                } else {
                    Companion& o = allies_[bestSlot - 1];
                    a.FaceToward(o.pos());
                    const float before = o.hp();
                    o.Heal(amount);
                    got = o.hp() - before;
                    afterHp = o.hp();
                    tpos = o.pos();
                    tname = o.def().id;
                    effects_.AddRing(tpos, 36.0f, Color{150, 255, 190, 255}, 0.5f);
                }
                effects_.AddTextPopup(Vector2{tpos.x, tpos.y - 34.0f}, "+" + std::to_string(static_cast<int>(got)),
                                      Color{150, 255, 190, 255});
                effects_.AddBolt(a.pos(), tpos, Color{150, 255, 190, 255}, 2.4f, 0.22f);
                effects_.AddTextPopup(Vector2{a.pos().x, a.pos().y - 52.0f}, std::string(world_text::kToastHeal),
                                      Color{150, 255, 190, 255});
                Assets::Instance().PlaySfx("sfx.heal", 0.7f);
                if (log) {
                    std::printf("[combat] f=%d ally-heal healer=xiaobai target=%s +%.0f hp=%.0f/%.0f cd=%.0f\n",
                                frame_, tname.c_str(), amount, afterHp, bestSlot == 0 ? player_.max_hp() : bestMax,
                                a.def().skillCooldown);
                }
            }
        }

        if (!attacking || target == nullptr || !target->IsAlive()) continue;
        const float td = Dist(a.pos(), target->pos());

        // ---- 技能（进攻 + 目标在技能范围内 + 冷却好） ----
        if (a.SkillReady() && td <= a.def().skillRange + target->radius()) {
            if (a.kind() == CompanionKind::Agen) {
                // 缚藤：定身 1.5s + 1.5×ATK 伤害
                bool crit = false;
                const int dmg = ComputeDamage(a.stats().atk, a.def().skillMult, a.stats().critChance,
                                              a.stats().critMult, target->stats().def, rng_, &crit);
                a.StartSkillCooldown();
                a.FaceToward(target->pos());
                target->ApplyStun(a.def().skillStun);
                effects_.AddRing(target->pos(), 34.0f, Color{140, 235, 150, 255}, 0.5f);
                effects_.AddBolt(a.pos(), target->pos(), Color{120, 220, 130, 255}, 4.0f, 0.28f);
                Assets::Instance().PlaySfx("sfx.skill", 0.7f);
                if (log) {
                    std::printf("[combat] f=%d ally-skill ally=agen type=bind target=%s stun=%.1f cd=%.0f\n", frame_,
                                target->id().c_str(), a.def().skillStun, a.def().skillCooldown);
                }
                AllyStrike(a, *target, dmg, crit, "bind", log);
            } else if (a.kind() == CompanionKind::Shanxin) {
                // 道具投掷：120px 范围爆炸，1.8×ATK
                const Vector2 center = target->pos();
                const std::string centerId = target->id();
                a.StartSkillCooldown();
                a.FaceToward(center);
                std::vector<Enemy*> victims;
                for (Enemy& e : enemies_) {
                    if (!e.IsAlive()) continue;
                    if (e.def().hostility != Hostility::Always && !e.aggro()) continue;  // 只波及敌对 / 已起仇恨目标
                    if (Dist(e.pos(), center) <= a.def().skillArea + e.radius()) victims.push_back(&e);
                }
                effects_.AddRing(center, a.def().skillArea, Color{255, 176, 90, 255}, 0.45f);
                effects_.AddHitBurst(center, Vector2{0.0f, -1.0f}, kCrit, 14);
                Assets::Instance().PlaySfx("sfx.skill", 0.75f);
                cam_.Shake(3.0f, 0.12f);
                if (log) {
                    std::printf("[combat] f=%d ally-skill ally=shanxin type=bomb center=%s hits=%zu cd=%.0f\n", frame_,
                                centerId.c_str(), victims.size(), a.def().skillCooldown);
                }
                for (Enemy* e : victims) {
                    if (!e->IsAlive()) continue;
                    bool crit = false;
                    const int dmg = ComputeDamage(a.stats().atk, a.def().skillMult, a.stats().critChance,
                                                  a.stats().critMult, e->stats().def, rng_, &crit);
                    AllyStrike(a, *e, dmg, crit, "bomb", log);
                }
            }
        }

        // ---- 普攻（目标进入射程 / 近战范围 + 冷却好） ----
        if (a.BasicReady() && target->IsAlive() &&
            Dist(a.pos(), target->pos()) <= a.def().attackRange + target->radius()) {
            bool crit = false;
            const int dmg = ComputeDamage(a.stats().atk, 1.0f, a.stats().critChance, a.stats().critMult,
                                          target->stats().def, rng_, &crit);
            a.StartBasicCooldown();
            a.FaceToward(target->pos());
            Color col = Color{255, 220, 150, 255};
            float width = 2.6f;
            float life = 0.14f;
            if (a.kind() == CompanionKind::Xiaobai) {
                col = Color{255, 170, 110, 255};  // 小火球
            } else if (a.kind() == CompanionKind::Agen) {
                col = Color{120, 220, 130, 255};  // 藤鞭：附加 20% 减速 1s
                width = 3.8f;
                life = 0.2f;
                target->ApplySlow(0.8f, 1.0f);
            } else if (a.kind() == CompanionKind::Shanxin) {
                col = Color{255, 214, 110, 255};  // 飞镖
            }
            effects_.AddBolt(a.pos(), target->pos(), col, width, life);
            effects_.AddRing(target->pos(), 14.0f, col, 0.22f);
            Assets::Instance().PlaySfx("sfx.ally_attack", 0.55f);
            AllyStrike(a, *target, dmg, crit, "basic", log);
        }
    }
}

void WorldScene::ResolveEnemyAttack(Enemy& e, Game& game) {
    const bool log = game.options().combatLog;
    effects_.AddSlash(e.pos(), e.facing(), e.attack_radius(), e.attack_arc(), 1, true);
    Assets::Instance().PlaySfx("sfx.enemy_attack", 0.5f);

    // ---- M3-6 交叉战斗：攻击者有外部目标（玩家 NPC / 反击的怪）→ 结算到对应敌人 ----
    if (!e.ai_target_id().empty()) {
        Enemy* t = FindEnemyById(e.ai_target_id());
        if (t == nullptr || !t->IsAlive()) {
            if (log) std::printf("[combat] f=%d npc-attack %s miss\n", frame_, e.id().c_str());
            return;
        }
        if (!InAttackArc(e.pos(), e.facing(), t->pos(), t->radius(), e.attack_radius(), e.attack_arc())) {
            if (log) {
                std::printf("[combat] f=%d npc-attack %s->%s miss\n", frame_, e.id().c_str(), t->id().c_str());
            }
            return;
        }
        bool crit = false;
        const int dmg = ComputeDamage(e.stats().atk, e.attack_mult(), e.stats().critChance, e.stats().critMult,
                                      t->stats().def, rng_, &crit);
        const Vector2 dir = NormalizeOr(Vector2{t->pos().x - e.pos().x, t->pos().y - e.pos().y}, e.facing());
        t->TakeHit(dmg, dir, e.attack_knockback());
        effects_.AddDamageNumber(Vector2{t->pos().x, t->pos().y - 30.0f}, dmg, crit, false);
        effects_.AddHitBurst(t->pos(), dir, kCrit, 8);
        hitStop_ = std::max(hitStop_, 0.02f);
        Assets::Instance().PlaySfx("sfx.hit", 0.7f);
        if (log) {
            std::printf("[combat] f=%d npc-attack attacker=%s target=%s dmg=%d crit=%d hp=%.0f/%.0f%s\n", frame_,
                        e.id().c_str(), t->id().c_str(), dmg, crit ? 1 : 0, t->hp(), t->max_hp(),
                        t->IsAlive() ? "" : " KILL");
        }
        if (!t->IsAlive()) {
            HandleEnemyDeath(*t, false, log, &e);
        } else {
            t->SetAiTarget(e.id());  // 被 NPC 打过：反击攻击者
        }
        return;
    }

    // ---- 对玩家：扇形判定 + 领域内减伤 30%（M4-2） ----
    ResolveEnemyAttackOnPlayer(e, log);

    // ---- M4：挥击扇形同时波及范围内的队友（命中则受伤，HP 归零倒地） ----
    for (Companion& a : allies_) {
        if (!a.IsAlive()) continue;
        if (!InAttackArc(e.pos(), e.facing(), a.pos(), a.radius(), e.attack_radius(), e.attack_arc())) continue;
        bool crit = false;
        const int dmg = ComputeDamage(e.stats().atk, e.attack_mult(), e.stats().critChance, e.stats().critMult,
                                      a.stats().def, rng_, &crit);
        const Vector2 dir = NormalizeOr(Vector2{a.pos().x - e.pos().x, a.pos().y - e.pos().y}, e.facing());
        if (!a.TakeHit(dmg, dir, e.attack_knockback() * 0.5f)) continue;
        effects_.AddDamageNumber(Vector2{a.pos().x, a.pos().y - 30.0f}, dmg, crit, false);
        effects_.AddHitBurst(a.pos(), dir, kHurt, 6);
        if (log) {
            std::printf("[combat] f=%d ally-hurt ally=%s attacker=%s dmg=%d crit=%d hp=%.0f/%.0f%s\n", frame_,
                        a.def().id, e.id().c_str(), dmg, crit ? 1 : 0, a.hp(), a.max_hp(), a.IsAlive() ? "" : " DOWN");
        }
        if (!a.IsAlive()) {
            ShowToast(std::string(world_text::kToastAllyDownPrefix) + std::string(a.def().name), 1.8f);
            if (log) std::printf("[combat] f=%d ally-down ally=%s\n", frame_, a.def().id);
        }
    }
}

void WorldScene::ResolveEnemyAttackOnPlayer(Enemy& e, bool log) {
    if (!player_.IsAlive()) return;
    if (!InAttackArc(e.pos(), e.facing(), player_.pos(), player_.radius(), e.attack_radius(), e.attack_arc())) {
        if (log) std::printf("[combat] f=%d enemy-attack %s miss\n", frame_, e.id().c_str());
        return;
    }
    if (player_.IsInvulnerable()) {
        effects_.AddTextPopup(Vector2{player_.pos().x, player_.pos().y - 30.0f}, std::string(world_text::kDodgeText),
                              kAccent);
        if (log) {
            std::printf("[combat] f=%d enemy-attack %s dodged (invuln=%.2f)\n", frame_, e.id().c_str(),
                        player_.invuln_left());
        }
        return;
    }

    bool crit = false;
    int dmg = ComputeDamage(e.stats().atk, e.attack_mult(), e.stats().critChance, e.stats().critMult,
                            player_.stats().def, rng_, &crit);
    bool reduced = false;
    if (player_.domain_active()) {
        // M4-2 领域内小黑减伤 30%
        const int after = std::max(1, static_cast<int>(std::floor(static_cast<float>(dmg) * (1.0f - kDomainSelfReduce))));
        reduced = after != dmg;
        dmg = after;
    }
    const Vector2 dir = NormalizeOr(Vector2{player_.pos().x - e.pos().x, player_.pos().y - e.pos().y}, e.facing());
    player_.TakeHit(dmg, dir, e.attack_knockback());
    damageFlash_ = 0.4f;
    effects_.AddDamageNumber(Vector2{player_.pos().x, player_.pos().y - 30.0f}, dmg, crit, true);
    effects_.AddHitBurst(player_.pos(), dir, kHurt, 8);
    hitStop_ = std::max(hitStop_, 0.03f);
    cam_.Shake(3.0f, 0.12f);
    Assets::Instance().PlaySfx(player_.IsAlive() ? "sfx.hurt" : "sfx.player_die", 0.9f);
    if (log) {
        std::printf("[combat] f=%d enemy-attack %s hit-player dmg=%d crit=%d hp=%.0f/%.0f%s", frame_, e.id().c_str(),
                    dmg, crit ? 1 : 0, player_.hp(), player_.max_hp(), player_.IsAlive() ? "" : " KILL");
        if (reduced) std::printf(" domain=1");
        std::printf("\n");
    }
}

void WorldScene::SeparateBodies() {
    if (player_.IsAlive()) {
        for (Enemy& e : enemies_) {
            if (!e.IsAlive()) continue;
            const Vector2 d{player_.pos().x - e.pos().x, player_.pos().y - e.pos().y};
            const float dist = std::sqrt(d.x * d.x + d.y * d.y);
            const float minDist = player_.radius() + e.radius() - 2.0f;
            if (dist >= minDist) continue;
            Vector2 n = NormalizeOr(d, Vector2{0.0f, 0.0f});
            if (n.x == 0.0f && n.y == 0.0f) n = Vector2{-e.facing().x, -e.facing().y};
            const float push = (minDist - dist) * 0.5f;
            player_.Nudge(map_, Vector2{n.x * push, n.y * push});
            e.Nudge(map_, Vector2{-n.x * push, -n.y * push});
        }
    }
    // M4：队友与敌人之间同样软推挤，避免重叠
    for (Companion& a : allies_) {
        if (!a.IsAlive()) continue;
        for (Enemy& e : enemies_) {
            if (!e.IsAlive()) continue;
            const Vector2 d{a.pos().x - e.pos().x, a.pos().y - e.pos().y};
            const float dist = std::sqrt(d.x * d.x + d.y * d.y);
            const float minDist = a.radius() + e.radius() - 2.0f;
            if (dist >= minDist) continue;
            Vector2 n = NormalizeOr(d, Vector2{0.0f, 0.0f});
            if (n.x == 0.0f && n.y == 0.0f) n = Vector2{-e.facing().x, -e.facing().y};
            const float push = (minDist - dist) * 0.5f;
            a.Nudge(map_, Vector2{n.x * push, n.y * push});
            e.Nudge(map_, Vector2{-n.x * push, -n.y * push});
        }
    }
}

void WorldScene::TeleportToSpawn(std::size_t index) {
    if (map_.spawns().empty()) return;
    spawnIndex_ = index % map_.spawns().size();
    const MapSpawn& sp = map_.spawns()[spawnIndex_];
    const Vector2 dest = FindFreeSpotNear(map_, Vector2{sp.x, sp.y}, player_.radius());
    player_.TeleportTo(dest);
    // 队伍随行：队友一并挪到玩家身后，避免被岩石 / 树木隔在地图另一头
    for (int i = 0; i < static_cast<int>(allies_.size()); ++i) {
        allies_[i].WarpTo(AllySlot(i));
    }
    cam_.SnapTo(player_.pos());
    doorCooldown_ = 0.5f;  // 避免落点紧贴门时立刻被传走
    ShowToast(std::string(world_text::kToastTeleportPrefix) + sp.name, 2.0f);
}

// ---------------------------------------------------------------------------
// 绘制
// ---------------------------------------------------------------------------

void WorldScene::Draw(const Game& game) {
    const Vector2 viewSize{static_cast<float>(kScreenWidth), static_cast<float>(kScreenHeight)};
    const Camera2D cam = cam_.Camera();

    BeginMode2D(cam);
    map_.Draw(tileset_, cam, viewSize);
    if (debug_) map_.DrawCollisionOverlay(cam, viewSize);
    DrawObjects();
    DrawDomainFx();
    DrawEntities();
    effects_.Draw();
    if (debug_) DrawDebugWorld();
    EndMode2D();

    DrawHud(game);
    if (debug_) DrawDebugPanel(game);
    DrawDamageVignette();
    DrawToast();
}

void WorldScene::DrawObjects() const {
    for (const MapObject& ob : map_.objects()) {
        if (ob.type != "sign") continue;
        const float x = ob.x;
        const float y = ob.y;
        // 影子 + 立柱 + 牌面
        DrawEllipse(x, y + 8.0f, 11.0f, 4.0f, Color{0, 0, 0, 90});
        DrawRectangle(static_cast<int>(x) - 3, static_cast<int>(y) - 14, 6, 24, Color{104, 78, 52, 255});
        DrawRectangle(static_cast<int>(x) - 3, static_cast<int>(y) - 14, 2, 24, Color{138, 106, 74, 255});
        const Rectangle board{x - 16.0f, y - 32.0f, 32.0f, 16.0f};
        DrawRectangleRounded(board, 0.2f, 4, Color{148, 114, 78, 255});
        DrawRectangleRoundedLinesEx(board, 0.2f, 4, 1.5f, Color{84, 60, 40, 255});
        DrawRectangle(static_cast<int>(x) - 10, static_cast<int>(y) - 27, 20, 2, Color{98, 72, 48, 255});
        DrawRectangle(static_cast<int>(x) - 10, static_cast<int>(y) - 23, 13, 2, Color{98, 72, 48, 255});
    }

    // M5：NPC / 商店 / 告示牌 / 存档点 / 传送阵 / 门 / 宝箱 / 拾取物 / 祭坛 / 试炼石门 / 灵鹿 / Boss 弹幕与落剑圈
    DrawObjectsM5();

    // 灵石掉落（M3-5）：金色菱形宝石 + 光晕 + 浮动
    for (const Drop& d : drops_) {
        const float bob = std::sin(t_ * 4.0f + d.age * 3.0f) * 2.0f;
        const Vector2 c{d.pos.x, d.pos.y - 6.0f + bob};
        DrawEllipse(d.pos.x, d.pos.y + 6.0f, 6.0f, 2.4f, Color{0, 0, 0, 80});
        DrawCircleV(c, 9.5f, Alpha(kCrit, 0.16f));
        DrawPoly(c, 4, 5.8f, 45.0f, kCrit);
        DrawPoly(c, 4, 2.8f, 45.0f, Color{255, 248, 220, 255});
    }
}

void WorldScene::DrawDomainFx() const {
    // M4-2 领域：半径 180（Lv15 216）的半透明灵质领域 + 外环 + 旋转刻度
    if (!player_.domain_active()) return;
    const Vector2 c = player_.pos();
    const float R = player_.domain_radius();
    const float pulse = 0.5f + 0.5f * std::sin(t_ * 5.0f);
    DrawCircleV(c, R, Alpha(kAccent, 0.055f + 0.02f * pulse));
    DrawCircleLinesV(c, R, Alpha(kAccent, 0.62f));
    DrawCircleLinesV(c, R - 5.0f, Alpha(kAccent, 0.22f));
    DrawCircleLinesV(c, R * 0.55f, Alpha(kAccent, 0.12f));
    for (int i = 0; i < 16; ++i) {
        const float a = t_ * 0.9f + static_cast<float>(i) * (2.0f * 3.14159265358979323846f / 16.0f);
        const Vector2 in{c.x + std::cos(a) * (R - 16.0f), c.y + std::sin(a) * (R - 16.0f)};
        const Vector2 out{c.x + std::cos(a) * R, c.y + std::sin(a) * R};
        DrawLineEx(in, out, 2.0f, Alpha(kAccent, 0.5f));
    }
}

void WorldScene::DrawEntities() const {
    struct Item {
        float y;
        const Enemy* enemy;
        const Companion* ally;
    };
    std::vector<Item> items;
    items.reserve(enemies_.size() + allies_.size());
    for (const Enemy& e : enemies_) items.push_back(Item{e.pos().y, &e, nullptr});
    for (const Companion& a : allies_) items.push_back(Item{a.pos().y, nullptr, &a});
    std::sort(items.begin(), items.end(), [](const Item& a, const Item& b) { return a.y < b.y; });

    bool playerDrawn = false;
    for (const Item& it : items) {
        if (!playerDrawn && player_.pos().y < it.y) {
            player_.Draw();
            playerDrawn = true;
        }
        if (it.enemy != nullptr) it.enemy->Draw(inv_.has_eye());
        else if (it.ally != nullptr) it.ally->Draw();
    }
    if (!playerDrawn) player_.Draw();
}

void WorldScene::DrawDebugWorld() const {
    const Font ui = Fonts::Instance().ui();

    player_.DrawDebug();
    for (const Enemy& e : enemies_) e.DrawDebug();
    for (const Companion& a : allies_) a.DrawDebug();

    // 传送点标记
    for (std::size_t i = 0; i < map_.spawns().size(); ++i) {
        const MapSpawn& sp = map_.spawns()[i];
        const bool cur = i == spawnIndex_;
        const Color c = cur ? kCrit : kAccent;
        const Vector2 pos{sp.x, sp.y};
        DrawCircleV(pos, 6.0f, Alpha(c, 0.26f));
        DrawCircleLinesV(pos, 6.0f, Alpha(c, 0.95f));
        DrawLine(static_cast<int>(sp.x) - 10, static_cast<int>(sp.y), static_cast<int>(sp.x) + 10,
                 static_cast<int>(sp.y), Alpha(c, 0.85f));
        DrawLine(static_cast<int>(sp.x), static_cast<int>(sp.y) - 10, static_cast<int>(sp.x),
                 static_cast<int>(sp.y) + 10, Alpha(c, 0.85f));
        const std::string label = std::string(TextFormat("%d ", static_cast<int>(i))) + sp.name;
        DrawTextF(ui, label, sp.x + 9.0f, sp.y - 24.0f, 15.0f, 0.5f, Alpha(kIvory, 0.92f));
    }

    // 路牌标签
    for (const MapObject& ob : map_.objects()) {
        if (ob.label.empty()) continue;
        DrawTextF(ui, ob.label, ob.x + 18.0f, ob.y - 34.0f, 15.0f, 0.5f, Alpha(kIvory, 0.85f));
    }
}

void WorldScene::PrintDiagnostics() const {
    const float ts = static_cast<float>(map_.tile_size());
    const Vector2 p = player_.pos();
    const int tx = static_cast<int>(std::floor(p.x / ts));
    const int ty = static_cast<int>(std::floor(p.y / ts));
    const Vector2 c = cam_.target();
    const Vector2 o = cam_.offset();
    int alive = 0;
    for (const Enemy& e : enemies_) {
        if (e.IsAlive()) ++alive;
    }
    float wolfCur = 0.0f;
    float wolfMax = 0.0f;
    for (const std::shared_ptr<WolfPackPool>& pool : packs_) {
        if (!pool || pool->hp <= 0.0f) continue;
        bool anyLinked = false;
        for (const Enemy& e : enemies_) {
            if (e.IsAlive() && e.pack_linked() && e.pack() == pool) {
                anyLinked = true;
                break;
            }
        }
        if (anyLinked) {
            wolfCur = pool->hp;
            wolfMax = pool->maxHp;
            break;
        }
    }
    // M4 诊断：队友状态
    std::string allyHp;
    int alliesAlive = 0;
    float allyRevive = 0.0f;
    for (const Companion& a : allies_) {
        if (!allyHp.empty()) allyHp += ",";
        allyHp += TextFormat("%.0f/%.0f", a.hp(), a.max_hp());
        if (a.IsAlive()) {
            ++alliesAlive;
        } else if (allyRevive <= 0.0f) {
            allyRevive = a.down_timer();
        }
    }
    std::string allyPos;
    for (const Companion& a : allies_) {
        if (!allyPos.empty()) allyPos += ",";
        allyPos += TextFormat("(%.0f,%.0f)", a.pos().x, a.pos().y);
    }
    // M5 诊断：地图 / 任务 / 信物 / 队伍 / 传送阵 / 试炼 / Boss / 演出 / 当前交互物
    const QuestDef* mainQuest = quests_.CurrentMain();
    // M6 诊断：小地图 / 新手引导 / 存档槽位 / 游玩时长 / BGM
    std::printf("[smoke] scene=World map=%s player=(%.1f, %.1f) tile=(%d, %d) camera=(%.1f, %.1f) "
                "shake=(%.1f, %.1f) blocked=%d debug=%d state=%s hp=%.0f/%.0f combo=%d kills=%d enemies=%d/%d "
                "lv=%d race=%s xp=%d/%d pool=%d mp=%.1f/%.0f spirit=%d equip=%.0f/%.0f/%.0f red=%.0f wolf_pool=%.0f/%.0f "
                "tp_cd=%.2f domain_cd=%.2f domain=%.1f out=%.1f team=%s allies=%d/%d ally_hp=%s ally_revive=%.1f "
                "ally_pos=%s map_id=%s main=%s side_active=%d side_done=%d keys=%d team=%d portals=%zu trial=%d "
                "trial_wave=%d boss_phase=%d cut=%d interact=%s minimap=%d tutorial=%d slot=%d play=%d bgm=%s\n",
                map_.name().c_str(), p.x, p.y, tx, ty, c.x, c.y, o.x, o.y, player_.move_blocked() ? 1 : 0,
                debug_ ? 1 : 0, std::string(PlayerStateId(player_.state())).c_str(), player_.hp(), player_.max_hp(),
                player_.combo_stage(), kills_, alive, totalEnemies_, player_.level(),
                std::string(RaceId(player_.race())).c_str(), player_.xp_into_level(), player_.xp_need(),
                player_.xp_pool(), player_.mp(), player_.max_mp(), spirit_, player_.equip_atk(), player_.equip_def(),
                player_.equip_speed(), player_.red_name_left(), wolfCur,
                wolfMax, player_.teleport_cooldown(), player_.domain_cooldown(), player_.domain_time_left(),
                player_.out_of_combat(), std::string(TeamCommandId(teamCommand_)).c_str(), alliesAlive,
                static_cast<int>(allies_.size()), allyHp.c_str(), allyRevive, allyPos.c_str(), mapId_.c_str(),
                mainQuest != nullptr ? mainQuest->id.c_str() : "none", quests_.side_in_progress(),
                quests_.side_completed(), inv_.key_item_count(), teamFormed_ ? 1 : 0, unlockedPortals_.size(),
                trialActive_ ? 1 : 0, trialWave_, bossPhase_, cutscene_ != Cutscene::None ? 1 : 0,
                interactTarget_ != nullptr ? interactTarget_->id.c_str() : "-", Settings::Instance().minimap() ? 1 : 0,
                tutorialActive_ ? tutorialStep_ : 6, activeSlot_ >= 0 ? activeSlot_ + 1 : 0, playSeconds_,
                Assets::Instance().bgm_id().empty() ? "-" : Assets::Instance().bgm_id().c_str());
}

}  // namespace zszm