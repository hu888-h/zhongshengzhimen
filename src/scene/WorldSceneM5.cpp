// M5 世界内容与主线：5 张地图 / 交互物 / 对话 / 商店 / 任务 / 支线 / 门槛试炼 / 终局围剿与 Boss / 结局
#include "scene/WorldScene.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "app/Game.h"
#include "core/Assets.h"
#include "core/Config.h"
#include "core/Fonts.h"
#include "core/Input.h"
#include "scene/EndingScene.h"
#include "scene/ShopScene.h"
#include "system/SaveSystem.h"
#include "system/Story.h"
#include "world/Collision.h"

namespace zszm {

namespace {

constexpr Color kIvory = {244, 240, 223, 255};
constexpr Color kAccent = {124, 245, 196, 255};
constexpr Color kCrit = {255, 214, 110, 255};
constexpr Color kHurt = {255, 118, 104, 255};

Color Alpha(Color c, float a) { return Fade(c, std::clamp(a, 0.0f, 1.0f)); }

void DrawPanel(Rectangle r, float roundness, Color fill, Color border, float borderWidth) {
    DrawRectangleRounded(r, roundness, 8, fill);
    DrawRectangleRoundedLinesEx(r, roundness, 8, borderWidth, border);
}

struct MapAssetInfo {
    const char* id;
    const char* assetId;
    const char* relPath;
};

constexpr MapAssetInfo kMapAssets[] = {
    {"town", "maps/town", "maps/town.json"},
    {"forest", "maps/forest", "maps/forest.json"},
    {"wolfplain", "maps/wolfplain", "maps/wolfplain.json"},
    {"ruins", "maps/ruins", "maps/ruins.json"},
    {"rift", "maps/rift", "maps/rift.json"},
    {"m1_test_field", "maps/m1_test_field", "maps/m1_test_field.json"},
};

const MapAssetInfo* FindMapAsset(const std::string& id) {
    for (const MapAssetInfo& m : kMapAssets) {
        if (id == m.id) return &m;
    }
    return nullptr;
}

struct PortalInfo {
    const char* id;      // 对应地图 JSON 中 portal 物件的 id
    const char* label;   // 目的地名
    const char* target;  // "map:spawn"
};

constexpr PortalInfo kPortals[] = {
    {"portal_town", "云栖镇", "town:portal"},
    {"portal_forest", "灵森林", "forest:portal"},
    {"portal_wolfplain", "狼原", "wolfplain:portal"},
    {"portal_ruins", "古遗迹", "ruins:portal"},
    {"portal_rift", "裂隙台地", "rift:portal"},
};

bool SplitTarget(const std::string& target, std::string& mapId, std::string& spawnId) {
    const std::size_t p = target.find(':');
    if (p == std::string::npos || p == 0 || p + 1 >= target.size()) return false;
    mapId = target.substr(0, p);
    spawnId = target.substr(p + 1);
    return true;
}

std::vector<std::string> WrapTextLines(Font font, std::string_view text, float fontSize, float spacing,
                                       float maxWidth) {
    std::vector<std::string> lines;
    std::string cur;
    std::size_t i = 0;
    while (i < text.size()) {
        const unsigned char c = static_cast<unsigned char>(text[i]);
        std::size_t len = 1;
        if ((c & 0x80) == 0) len = 1;
        else if ((c & 0xE0) == 0xC0) len = 2;
        else if ((c & 0xF0) == 0xE0) len = 3;
        else if ((c & 0xF8) == 0xF0) len = 4;
        len = std::min(len, text.size() - i);
        const std::string ch(text.substr(i, len));
        i += len;
        if (!cur.empty() && MeasureTextF(font, cur + ch, fontSize, spacing) > maxWidth) {
            lines.push_back(cur);
            cur.clear();
        }
        cur += ch;
    }
    if (!cur.empty() || lines.empty()) lines.push_back(cur);
    return lines;
}

void DrawDeerAt(Vector2 pos, float t) {
    const float bob = std::sin(t * 2.4f) * 1.5f;
    const float x = pos.x;
    const float y = pos.y + bob;
    DrawCircleV({x, y - 4.0f}, 24.0f, Alpha(Color{255, 200, 224, 255}, 0.10f));
    DrawEllipse(x, pos.y + 11.0f, 16.0f, 5.0f, Color{0, 0, 0, 90});
    DrawLineEx({x - 10.0f, y + 3.0f}, {x - 10.0f, y + 12.0f}, 2.5f, Color{214, 194, 178, 255});
    DrawLineEx({x + 8.0f, y + 3.0f}, {x + 8.0f, y + 12.0f}, 2.5f, Color{214, 194, 178, 255});
    DrawEllipse(x, y - 4.0f, 16.0f, 9.0f, Color{232, 214, 200, 255});
    DrawCircleV({x + 12.0f, y - 14.0f}, 7.0f, Color{240, 224, 210, 255});
    DrawLineEx({x + 9.0f, y - 20.0f}, {x + 7.0f, y - 28.0f}, 2.0f, Color{214, 190, 150, 255});
    DrawLineEx({x + 12.0f, y - 21.0f}, {x + 15.0f, y - 29.0f}, 2.0f, Color{214, 190, 150, 255});
    DrawCircleV({x + 15.0f, y - 15.0f}, 1.7f, Color{40, 36, 40, 255});
}

}  // namespace

// ---------------------------------------------------------------------------
// 会话初始化
// ---------------------------------------------------------------------------

void WorldScene::StartSession(Game& game) {
    const bool log = game.options().combatLog;

    // ---- 瞬时状态清零 ----
    debug_ = false;
    deathTriggered_ = false;
    t_ = 0.0f;
    frame_ = 0;
    hitStop_ = 0.0f;
    damageFlash_ = 0.0f;
    toastTimer_ = 0.0f;
    toastText_.clear();
    drops_.clear();
    effects_.Clear();
    npcScanTimer_ = 0.0f;
    rng_.seed(20261217u);
    teamCommand_ = TeamCommand::Follow;
    domainTickTimer_ = 0.0f;
    domainWasActive_ = false;
    kills_ = 0;
    spirit_ = 0;
    spawnIndex_ = 0;

    // ---- M5 状态清零 ----
    inv_.Clear();
    quests_.Reset();
    defeated_.clear();
    openedChests_.clear();
    claimedPickups_.clear();
    unlockedPortals_.clear();
    flags_.clear();
    notifiedPacks_.clear();
    teamFormed_ = false;
    bossActive_ = false;
    bossDefeated_ = false;
    bossFight_ = false;
    bossPhase_ = 1;
    bossSpecialTimer_ = 0.0f;
    bossDashTimer_ = 0.0f;
    bossSwordTimer_ = 0.0f;
    bossDashHit_ = false;
    bossBolts_.clear();
    swordDrops_.clear();
    trialActive_ = false;
    trialWave_ = 0;
    trialWaveDelay_ = 0.0f;
    cutscene_ = Cutscene::None;
    cutsceneTimer_ = 0.0f;
    endingTimer_ = 0.0f;
    interactTarget_ = nullptr;
    interactPrompt_.clear();
    pendingDialogue_ = PendingDialogue{};
    pendingShop_.reset();
    escortActive_ = false;
    escortPos_ = Vector2{0.0f, 0.0f};
    doorCooldown_ = 0.0f;
    tauntCooldown_ = 0.0f;
    allies_.clear();
    // M6：会话级状态清零
    activeSlot_ = -1;
    playSeconds_ = 0;
    playSecondTimer_ = 0.0f;
    tutorialActive_ = false;
    tutorialStep_ = 6;
    tutorialTimer_ = 0.0f;

    // ---- 起始地图 / 死亡继承 / 读档恢复 ----
    std::string startMap = game.options().startMap.empty() ? "town" : game.options().startMap;
    if (FindMapAsset(startMap) == nullptr) startMap = "town";
    legacyMode_ = (startMap == "m1_test_field");

    bool respawned = false;
    bool fromLoad = false;
    bool haveLoadPos = false;
    Vector2 loadPos{0.0f, 0.0f};
    WorldPersist p;
    Race startRace = Race::Demon;
    bool haveRace = false;
    if (legacyMode_) {
        world_respawn::Clear();
    } else if (world_respawn::Take(p)) {
        respawned = true;
        fromLoad = p.fromLoad;
        activeSlot_ = p.activeSlot;
        inv_ = p.inventory;
        quests_ = p.quests;
        quests_.TakeEvents();
        teamFormed_ = p.teamFormed;
        defeated_ = p.defeated;
        openedChests_ = p.openedChests;
        claimedPickups_ = p.claimedPickups;
        unlockedPortals_ = p.unlockedPortals;
        flags_ = p.flags;
        notifiedPacks_ = p.notifiedPacks;
        if (fromLoad) {
            // M6：读档恢复——保留等级 / 经验 / 灵石 / 击杀 / 位置 / 时长（不归零）
            spirit_ = p.spirit;
            kills_ = p.kills;
            playSeconds_ = std::max(0, p.playSeconds);
            if (!p.mapId.empty() && FindMapAsset(p.mapId) != nullptr) startMap = p.mapId;
            if (p.posX >= 0.0f && p.posY >= 0.0f) {
                haveLoadPos = true;
                loadPos = Vector2{p.posX, p.posY};
            }
        } else {
            // 死亡归零：等级 / 经验 / 灵石 / 消耗品与装备清空；关键道具、任务进度、击败记录保留
            inv_.ClearOnDeath();
            flags_.erase("ambush_done");  // 终局围剿可重新挑战
            startMap = "town";
        }
        if (!p.race.empty()) haveRace = RaceFromId(p.race, startRace);
    }
    // M6：--new-slot N 把新游戏绑定到指定存档槽位（0..2）
    if (!respawned && !legacyMode_ && game.options().newSlot >= 0 && game.options().newSlot < kSaveSlots) {
        activeSlot_ = game.options().newSlot;
    }
    if (!haveRace) {
        if (!RaceFromId(game.options().startRace, startRace)) startRace = Race::Demon;
    }

    // ---- 载入地图 ----
    if (!LoadMapOnly(startMap)) {
        std::fprintf(stderr, "[world] failed to load start map '%s'\n", startMap.c_str());
    }

    // ---- 出生点 / 玩家 / 队友 ----
    std::string spawnId;
    if (legacyMode_) {
        spawnId = "";
    } else if (respawned && !haveLoadPos) {
        spawnId = "portal";
        if (map_.FindSpawn(spawnId) == nullptr && !map_.spawns().empty()) spawnId = map_.spawns().front().id;
    } else if (!respawned) {
        spawnId = game.options().startSpawn.empty() ? "start" : game.options().startSpawn;
        if (map_.FindSpawn(spawnId) == nullptr) spawnId = "start";
        if (map_.FindSpawn(spawnId) == nullptr && !map_.spawns().empty()) spawnId = map_.spawns().front().id;
    }
    Vector2 startPos = map_.player_start();
    if (!spawnId.empty()) {
        if (const MapSpawn* sp = map_.FindSpawn(spawnId)) {
            startPos = Vector2{sp->x, sp->y};
            for (std::size_t i = 0; i < map_.spawns().size(); ++i) {
                if (map_.spawns()[i].id == spawnId) {
                    spawnIndex_ = i;
                    break;
                }
            }
        }
    }
    if (haveLoadPos) startPos = loadPos;
    startPos = FindFreeSpotNear(map_, startPos, 10.0f);
    player_.Reset(map_, startPos, startRace);
    if (fromLoad) player_.RestoreProgress(p.xpPool);  // M6：按存档经验池恢复等级与属性（满 HP / 灵力）
    SyncEquipment();

    if (legacyMode_) {
        // M4 旧行为：立即组队
        teamFormed_ = true;
        SpawnAlliesNear(startPos);
    } else if (respawned && teamFormed_) {
        SpawnAlliesNear(startPos);
    }

    // M6：新手引导——仅「新游戏 + 云栖镇 + 默认出生点」启用；读档 / 死亡继承 / 中途地图 / 旧测试场关闭
    StartTutorial(!legacyMode_ && !respawned && startMap == "town" && game.options().startSpawn.empty());

    // ---- 字体兜底：剧情 / 任务 / 道具 / 世界面板文本 / 传送阵名 ----
    std::vector<std::string_view> texts;
    for (std::string_view s : story::StoryUiTexts()) texts.push_back(s);
    for (std::string_view s : QuestUiTexts()) texts.push_back(s);
    for (std::string_view s : ItemUiTexts()) texts.push_back(s);
    for (std::string_view s : world_text::kUiTexts) texts.push_back(s);
    for (const PortalInfo& pi : kPortals) texts.push_back(pi.label);
    Fonts::Instance().EnsureUiTexts(texts);

    // ---- 镜头 ----
    cam_.Configure(map_.PixelSize(), Vector2{static_cast<float>(kScreenWidth), static_cast<float>(kScreenHeight)});
    cam_.SnapTo(startPos);

    // ---- 主线起点 / 事件 ----
    if (!legacyMode_) {
        if (!respawned && startMap == "town") {
            quests_.StartQuest("main_s0");
        } else {
            quests_.TakeEvents();  // 中途地图起步（冒烟测试）/ 死亡继承：丢弃历史事件
        }
        HandleQuestEvents(log);
    }

    if (log) {
        std::printf("[combat] f=%d session-start map=%s respawn=%d legacy=%d race=%s team=%d quest=%s load=%d slot=%d "
                    "lv=%d\n",
                    frame_, mapId_.c_str(), respawned ? 1 : 0, legacyMode_ ? 1 : 0, std::string(RaceId(startRace)).c_str(),
                    teamFormed_ ? 1 : 0, quests_.CurrentMain() ? quests_.CurrentMain()->id.c_str() : "none",
                    fromLoad ? 1 : 0, activeSlot_ + 1, player_.level());
    }
    UpdateBgm();
}

bool WorldScene::LoadMapOnly(const std::string& mapId) {
    const MapAssetInfo* info = FindMapAsset(mapId);
    if (info == nullptr) {
        std::fprintf(stderr, "[world] unknown map id '%s'\n", mapId.c_str());
        return false;
    }
    mapId_ = info->id;
    if (!map_.Load(info->assetId, info->relPath)) {
        std::fprintf(stderr, "[world] failed to load %s\n", info->relPath);
        return false;
    }

    // 地图中文文本（地图名 / 副标题 / 出生点 / 物件标签）并入正文字体
    std::vector<std::string_view> texts;
    texts.push_back(map_.name());
    texts.push_back(map_.subtitle());
    for (const MapSpawn& sp : map_.spawns()) texts.push_back(sp.name);
    for (const MapObject& ob : map_.objects()) texts.push_back(ob.label);
    Fonts::Instance().EnsureUiTexts(texts);

    SpawnEnemies();
    drops_.clear();
    bossBolts_.clear();
    swordDrops_.clear();
    trialActive_ = false;
    trialWave_ = 0;
    trialWaveDelay_ = 0.0f;
    bossDashTimer_ = 0.0f;
    bossDashHit_ = false;
    interactTarget_ = nullptr;
    interactPrompt_.clear();
    escortActive_ = false;  // 灵鹿只在灵森林，换图即结束护送
    doorCooldown_ = 0.6f;
    tauntCooldown_ = 1.0f;

    // 离开裂隙台地：终局 Boss 战视为放弃（可再回祭坛重新挑战）
    if (mapId_ != "rift") {
        bossFight_ = false;
        bossActive_ = false;
    }
    return true;
}

void WorldScene::EnterMap(const std::string& mapId, const std::string& spawnId, bool log) {
    const std::string prev = mapId_;
    if (!LoadMapOnly(mapId)) {
        ShowToast(std::string(world_text::kToastMapLoadFail), 1.6f);
        return;
    }
    Vector2 dest = map_.player_start();
    if (const MapSpawn* sp = spawnId.empty() ? nullptr : map_.FindSpawn(spawnId)) {
        dest = Vector2{sp->x, sp->y};
        for (std::size_t i = 0; i < map_.spawns().size(); ++i) {
            if (map_.spawns()[i].id == spawnId) {
                spawnIndex_ = i;
                break;
            }
        }
    }
    dest = FindFreeSpotNear(map_, dest, player_.radius());
    player_.TeleportTo(dest);
    // 队友随行
    for (int i = 0; i < static_cast<int>(allies_.size()); ++i) {
        if (allies_[i].IsAlive()) allies_[i].WarpTo(AllySlot(i));
    }
    cam_.Configure(map_.PixelSize(), Vector2{static_cast<float>(kScreenWidth), static_cast<float>(kScreenHeight)});
    cam_.SnapTo(player_.pos());
    ShowToast(map_.name(), 1.8f);
    if (log) {
        std::printf("[combat] f=%d map-enter from=%s map=%s spawn=%s enemies=%zu\n", frame_, prev.c_str(),
                    mapId_.c_str(), spawnId.c_str(), enemies_.size());
    }
}

void WorldScene::SpawnAlliesNear(Vector2 center) {
    allies_.clear();
    allies_.reserve(kCompanionCount);
    const CompanionKind kinds[kCompanionCount] = {CompanionKind::Xiaobai, CompanionKind::Agen,
                                                  CompanionKind::Shanxin};
    const Vector2 allyOffsets[kCompanionCount] = {{-46.0f, 28.0f}, {-46.0f, -28.0f}, {-64.0f, 0.0f}};
    for (int i = 0; i < kCompanionCount; ++i) {
        Companion c;
        c.Init(kinds[i], FindFreeSpotNear(map_, Vector2{center.x + allyOffsets[i].x, center.y + allyOffsets[i].y}, 10.0f));
        c.SyncLevel(player_.level());
        allies_.push_back(c);
    }
}

WorldPersist WorldScene::CapturePersist() const {
    WorldPersist p;
    p.spirit = spirit_;
    p.kills = kills_;
    p.teamFormed = teamFormed_;
    p.race = std::string(RaceId(player_.race()));
    // M6：读档字段（等级 / 经验池 / 地图 / 位置 / 槽位 / 游玩时长）
    p.level = player_.level();
    p.xpPool = player_.xp_pool();
    p.mapId = mapId_;
    p.posX = player_.pos().x;
    p.posY = player_.pos().y;
    p.activeSlot = activeSlot_;
    p.playSeconds = playSeconds_;
    p.fromLoad = false;
    p.inventory = inv_;
    p.quests = quests_;
    p.defeated = defeated_;
    p.openedChests = openedChests_;
    p.claimedPickups = claimedPickups_;
    p.unlockedPortals = unlockedPortals_;
    p.flags = flags_;
    p.notifiedPacks = notifiedPacks_;
    return p;
}

const MapObject* WorldScene::FindObjectById(const std::string& id) const {
    for (const MapObject& ob : map_.objects()) {
        if (ob.id == id) return &ob;
    }
    return nullptr;
}

// ---------------------------------------------------------------------------
// 覆盖层（对话 / 商店）
// ---------------------------------------------------------------------------

bool WorldScene::PollPendingOverlays(Game& game, bool log) {
    (void)game;
    if (pendingDialogue_.out && pendingDialogue_.out->done) {
        auto cb = std::move(pendingDialogue_.onDone);
        const int choice = pendingDialogue_.out->choice;
        pendingDialogue_ = PendingDialogue{};
        if (log) std::printf("[combat] f=%d dialogue-done choice=%d\n", frame_, choice);
        if (cb) cb(choice);
        return true;
    }
    if (pendingShop_ && pendingShop_->closed) {
        const int spent = pendingShop_->spent;
        const int purchases = pendingShop_->purchases;
        const std::string last = pendingShop_->lastName;
        pendingShop_.reset();
        SyncEquipment();
        if (log) std::printf("[combat] f=%d shop-close spent=%d purchases=%d\n", frame_, spent, purchases);
        if (purchases > 0) ShowToast("购买成功：" + last, 2.2f);
        return true;
    }
    return false;
}

void WorldScene::StartDialogue(Game& game, DialogueScript script, std::function<void(int)> onDone) {
    if (pendingDialogue_.out) return;
    auto out = std::make_shared<DialogueResult>();
    pendingDialogue_.out = out;
    pendingDialogue_.onDone = std::move(onDone);
    game.PushScene(std::make_unique<DialogueScene>(std::move(script), out));
}

void WorldScene::OpenShop(Game& game, bool log) {
    if (pendingShop_) return;
    auto out = std::make_shared<ShopResult>();
    pendingShop_ = out;
    game.PushScene(std::make_unique<ShopScene>(inv_, &spirit_, out));
    if (log) std::printf("[combat] f=%d shop-open spirit=%d\n", frame_, spirit_);
}

// ---------------------------------------------------------------------------
// 交互（E）
// ---------------------------------------------------------------------------

void WorldScene::UpdateInteractions(Game& game, float dt, bool log) {
    (void)dt;
    interactTarget_ = nullptr;
    interactPrompt_.clear();
    if (cutscene_ != Cutscene::None || !player_.IsAlive() || endingTimer_ > 0.0f || pendingDialogue_.out ||
        pendingShop_) {
        return;
    }
    const Vector2 pc = player_.pos();

    // 1) 门：走近自动切换地图
    if (doorCooldown_ <= 0.0f) {
        for (const MapObject& ob : map_.objects()) {
            if (ob.type != "door") continue;
            if (Dist(pc, Vector2{ob.x, ob.y}) > 22.0f) continue;
            std::string m;
            std::string s;
            if (SplitTarget(ob.target, m, s) && m != mapId_) {
                if (log) std::printf("[combat] f=%d door-enter id=%s target=%s\n", frame_, ob.id.c_str(), ob.target.c_str());
                EnterMap(m, s, log);
                return;
            }
        }
    }

    // 2) 最近的可交互物件（66px 内）
    auto interactable = [this](const MapObject& ob) {
        if (ob.type == "npc") {
            if (teamFormed_ && (ob.id == "npc_shanxin" || ob.id == "npc_xiaobai" || ob.id == "npc_agen")) return false;
            return true;
        }
        if (ob.type == "chest") return openedChests_.count(mapId_ + ":" + ob.id) == 0;
        if (ob.type == "pickup") return claimedPickups_.count(mapId_ + ":" + ob.id) == 0;
        if (ob.type == "deer") return !escortActive_ && flags_.count("deer_delivered") == 0;
        if (ob.type == "altar") {
            if (bossFight_ && !bossDefeated_) return false;
            return true;
        }
        if (ob.type == "shop" || ob.type == "noticeboard" || ob.type == "savepoint" || ob.type == "portal" ||
            ob.type == "trialgate") {
            return true;
        }
        return false;
    };
    // M6：交互提示 = 当前 Interact 绑定键名 + 文本
    const std::string interactKey = KeyDisplayName(InputMap::Instance().Key(Action::Interact)) + " ";
    auto prompt_for = [&interactKey](const MapObject& ob) -> std::string {
        std::string tail;
        if (ob.type == "shop") tail = std::string(world_text::kInteractShop);
        else if (ob.type == "noticeboard") tail = std::string(world_text::kInteractBoard);
        else if (ob.type == "savepoint") tail = std::string(world_text::kInteractSave);
        else if (ob.type == "portal") tail = std::string(world_text::kInteractPortal) + std::string(world_text::kQuestMidDot) + ob.label;
        else if (ob.type == "chest") tail = std::string(world_text::kInteractChest);
        else if (ob.type == "pickup") tail = std::string(world_text::kInteractPickup) + ob.label;
        else if (ob.type == "deer") tail = std::string(world_text::kInteractDeer);
        else if (ob.type == "trialgate") tail = std::string(world_text::kInteractTrial);
        else if (ob.type == "altar") tail = std::string(world_text::kInteractAltar);
        else tail = std::string(world_text::kInteractTalk) + ob.label;
        return interactKey + tail;
    };

    constexpr float kRange = 66.0f;
    const MapObject* best = nullptr;
    float bestD = 1.0e9f;
    for (const MapObject& ob : map_.objects()) {
        if (ob.type == "door" || ob.type == "area" || ob.type == "sign") continue;
        if (!interactable(ob)) continue;
        const float d = Dist(pc, Vector2{ob.x, ob.y});
        if (d > kRange || d >= bestD) continue;
        best = &ob;
        bestD = d;
    }
    if (best == nullptr) return;
    interactTarget_ = best;
    interactPrompt_ = prompt_for(*best);
    if (InputMap::Instance().Pressed(Action::Interact)) {
        HandleInteract(game, *best, log);
    }
}

void WorldScene::HandleInteract(Game& game, const MapObject& ob, bool log) {
    const std::string& id = ob.id;
    const Vector2 pc = player_.pos();

    if (ob.type == "npc") {
        if (id == "npc_shanxin") {
            if (quests_.Status("main_s0") == QuestStatus::InProgress) {
                StartDialogue(game, story::MakeShanxinIntro(), [this, log](int) {
                    quests_.NotifyTalk("shanxin");
                    if (log) std::printf("[combat] f=%d talk npc=shanxin\n", frame_);
                });
            } else {
                StartDialogue(game, story::MakeShanxinIntro(), nullptr);
            }
        } else if (id == "npc_xiaobai") {
            StartDialogue(game, story::MakeXiaobaiShort(), nullptr);
        } else if (id == "npc_agen") {
            StartDialogue(game, story::MakeAgenShort(), nullptr);
        } else if (id == "npc_mayor") {
            StartDialogue(game, story::MakeMayor(), nullptr);
        } else if (id == "npc_guard_1") {
            StartDialogue(game, story::MakeGuard(0), nullptr);
        } else if (id == "npc_guard_2") {
            StartDialogue(game, story::MakeGuard(1), nullptr);
        }
        if (log) std::printf("[combat] f=%d interact type=npc id=%s\n", frame_, ob.id.c_str());
        // M6 新手引导：与山新对话（对话结束后推进）
        if (id == "npc_shanxin") AdvanceTutorial(1, log);
    } else if (ob.type == "shop") {
        OpenShop(game, log);
    } else if (ob.type == "noticeboard") {
        HandleBoard(game, log);
    } else if (ob.type == "savepoint") {
        player_.Heal(1.0e6f);
        player_.RestoreMp(1.0e6f);
        effects_.AddRing(pc, 56.0f, kAccent, 0.5f);
        Assets::Instance().PlaySfx("sfx.heal", 0.7f);
        if (!bossFight_ && !bossActive_) {
            for (int i = 0; i < static_cast<int>(allies_.size()); ++i) {
                allies_[i].Heal(1.0e6f);
                if (allies_[i].IsAlive()) allies_[i].WarpTo(AllySlot(i));
            }
        }
        // M6-1：写入 3 槽位存档（优先已绑定槽位 / 第一个空槽 / 全满时覆盖最旧槽位）
        if (activeSlot_ < 0 || activeSlot_ >= kSaveSlots) activeSlot_ = FirstEmptySlot();
        if (activeSlot_ < 0) {
            int oldest = 0;
            std::string oldestAt = "9999";
            for (int i = 0; i < kSaveSlots; ++i) {
                const SaveMeta m = PeekSlot(i);
                if (m.valid && m.savedAt < oldestAt) {
                    oldestAt = m.savedAt;
                    oldest = i;
                }
            }
            activeSlot_ = oldest;
        }
        SaveMeta meta;
        meta.slot = activeSlot_;
        meta.dead = false;
        meta.savedAt = NowTimestamp();
        meta.mapId = mapId_;
        meta.mapName = map_.name();
        meta.race = std::string(RaceId(player_.race()));
        meta.mainQuest = quests_.CurrentMain() != nullptr ? quests_.CurrentMain()->id : std::string("done");
        meta.level = player_.level();
        meta.xpPool = player_.xp_pool();
        meta.spirit = spirit_;
        meta.playSeconds = playSeconds_;
        meta.sideDone = quests_.side_completed();
        std::string path;
        const bool ok = WriteSlot(activeSlot_, CapturePersist(), meta, &path);
        ShowToast(TextFormat(std::string(world_text::kToastSaveSlot).c_str(), activeSlot_ + 1), 2.2f);
        if (log) {
            std::printf("[combat] f=%d save-point ok=%d slot=%d path=%s\n", frame_, ok ? 1 : 0, activeSlot_ + 1,
                        path.c_str());
        }
    } else if (ob.type == "portal") {
        if (unlockedPortals_.count(ob.id) == 0) {
            unlockedPortals_.insert(ob.id);
            effects_.AddRing(pc, 60.0f, kAccent, 0.6f);
            Assets::Instance().PlaySfx("sfx.teleport", 0.7f);
            ShowToast(std::string(world_text::kToastPortalUnlocked) + ob.label, 2.0f);
            if (log) std::printf("[combat] f=%d portal-unlock id=%s\n", frame_, ob.id.c_str());
            return;
        }
        DialogueScript script = story::MakePortalTitle();
        std::vector<std::string> targets;
        int idx = 0;
        for (const PortalInfo& pi : kPortals) {
            if (unlockedPortals_.count(pi.id) == 0) continue;
            ++idx;
            script.options.push_back({std::string(pi.label) + "传送阵", idx});
            targets.push_back(pi.target);
        }
        script.options.push_back({"离开", 0});
        StartDialogue(game, std::move(script), [this, log, targets](int choice) {
            if (choice <= 0 || choice > static_cast<int>(targets.size())) return;
            std::string m;
            std::string s;
            if (!SplitTarget(targets[static_cast<std::size_t>(choice - 1)], m, s)) return;
            if (log) std::printf("[combat] f=%d portal-use to=%s:%s\n", frame_, m.c_str(), s.c_str());
            EnterMap(m, s, log);
        });
    } else if (ob.type == "chest") {
        const std::string key = mapId_ + ":" + ob.id;
        if (openedChests_.count(key) > 0) {
            ShowToast(std::string(world_text::kToastChestEmpty), 1.4f);
            return;
        }
        openedChests_.insert(key);
        effects_.AddRing(Vector2{ob.x, ob.y}, 34.0f, kCrit, 0.45f);
        Assets::Instance().PlaySfx("sfx.heal", 0.7f);
        std::string itemStr = "-";
        if (!ob.target.empty()) {
            ItemId item = ItemId::Count;
            if (ItemIdFromString(ob.target, item)) {
                itemStr = ob.target;
                GrantItem(item, 1, log);
            }
        }
        if (ob.spirit > 0) {
            spirit_ += ob.spirit;
            effects_.AddTextPopup(Vector2{ob.x, ob.y - 28.0f}, "+" + std::to_string(ob.spirit), kCrit);
        }
        if (log) {
            std::printf("[combat] f=%d chest-open id=%s item=%s spirit=%d\n", frame_, ob.id.c_str(), itemStr.c_str(),
                        ob.spirit);
        }
    } else if (ob.type == "pickup") {
        const std::string key = mapId_ + ":" + ob.id;
        if (claimedPickups_.count(key) > 0) return;
        claimedPickups_.insert(key);
        effects_.AddRing(Vector2{ob.x, ob.y}, 48.0f, kCrit, 0.55f);
        Assets::Instance().PlaySfx("sfx.heal", 0.75f);
        if (ob.id == "badge_shanxin") {
            GrantItem(ItemId::ShanxinBadge, 1, log);
            ShowToast(std::string(world_text::kToastBadgeTip), 2.6f);
        }
        if (log) std::printf("[combat] f=%d pickup id=%s\n", frame_, ob.id.c_str());
    } else if (ob.type == "deer") {
        if (escortActive_ || flags_.count("deer_delivered") > 0) return;
        escortActive_ = true;
        escortPos_ = Vector2{ob.x, ob.y};
        flags_.insert("deer_found");
        quests_.NotifyTalk("lost_deer");
        effects_.AddRing(Vector2{ob.x, ob.y}, 40.0f, Color{255, 190, 220, 255}, 0.5f);
        Assets::Instance().PlaySfx("sfx.heal", 0.65f);
        ShowToast(std::string(world_text::kToastDeerFound), 2.2f);
        if (log) std::printf("[combat] f=%d escort deer-found id=%s\n", frame_, ob.id.c_str());
        StartDialogue(game, story::MakeDeer(), nullptr);
    } else if (ob.type == "trialgate") {
        if (flags_.count("trial_cleared") > 0) {
            ShowToast(std::string(world_text::kToastTrialCleared), 1.6f);
            return;
        }
        if (trialActive_) {
            ShowToast(std::string(world_text::kToastTrialRunning), 1.6f);
            return;
        }
        if (!inv_.Has(ItemId::ThresholdKey)) {
            ShowToast(std::string(world_text::kToastNeedKey), 1.8f);
            if (log) std::printf("[combat] f=%d trial-denied reason=nokey\n", frame_);
            return;
        }
        StartTrial(game, log);
    } else if (ob.type == "altar") {
        if (bossFight_ && !bossDefeated_) return;
        const QuestStatus s7 = quests_.Status("main_s7");
        const QuestStatus s8 = quests_.Status("main_s8");
        if (s8 == QuestStatus::InProgress) {
            BeginAmbushCutscene(log);
        } else if (s7 == QuestStatus::InProgress) {
            if (inv_.has_eye() && inv_.has_key() && inv_.has_token()) {
                StartDialogue(game, story::MakeAltarSubmit(), [this, log](int) {
                    quests_.NotifyArea("altar_submit");
                    if (log) std::printf("[combat] f=%d altar-submit\n", frame_);
                });
            } else {
                std::string missing;
                auto add = [&missing](const char* n) {
                    if (!missing.empty()) missing += "、";
                    missing += n;
                };
                if (!inv_.has_eye()) add("等级之眼");
                if (!inv_.has_key()) add("门槛钥匙");
                if (!inv_.has_token()) add("妖王令");
                if (log) std::printf("[combat] f=%d altar-missing missing=%s\n", frame_, missing.c_str());
                StartDialogue(game, story::MakeAltarMissing(missing), nullptr);
            }
        } else {
            StartDialogue(game, story::MakeAltarIdle(), nullptr);
        }
    }
}

void WorldScene::HandleBoard(Game& game, bool log) {
    DialogueScript script;
    script.title = "告示牌 · 委托";
    script.lines = {DialogueLine{"系统", "告示牌上贴着两张委托，要处理哪一件？（选「离开」结束）", dialogue_tone::kSystem}};
    auto add_side = [this, &script](const char* qid, int base, const char* label) {
        const QuestStatus st = quests_.Status(qid);
        if (st == QuestStatus::NotStarted) {
            script.options.push_back({std::string("接取：") + label, base});
        } else if (st == QuestStatus::ReadyToTurnIn) {
            script.options.push_back({std::string("交付：") + label + "（领取奖励）", base + 1});
        } else if (st == QuestStatus::InProgress) {
            script.options.push_back({std::string(label) + "（进行中）", base + 2});
        }
    };
    add_side("side_deer", 10, "走失的灵鹿");
    add_side("side_chilian", 20, "悬赏：赤练");
    script.options.push_back({"离开", 0});

    StartDialogue(game, std::move(script), [this, log](int choice) {
        const auto accept = [this, log](const char* qid) {
            quests_.StartQuest(qid);
            if (log) std::printf("[combat] f=%d board-accept id=%s\n", frame_, qid);
        };
        const auto turn_in = [this, log](const char* qid) {
            if (quests_.CompleteQuest(qid)) {
                if (log) std::printf("[combat] f=%d board-turnin id=%s\n", frame_, qid);
            }
        };
        switch (choice) {
            case 10: accept("side_deer"); break;
            case 11: turn_in("side_deer"); break;
            case 20: accept("side_chilian"); break;
            case 21: turn_in("side_chilian"); break;
            case 12:
            case 22: ShowToast(std::string(world_text::kToastSideBusy), 1.6f); break;
            default: break;
        }
    });
}

// ---------------------------------------------------------------------------
// 任务 / 道具
// ---------------------------------------------------------------------------

void WorldScene::UpdateQuests(bool log) {
    quests_.Update(inv_, player_.level());
    HandleQuestEvents(log);
}

void WorldScene::HandleQuestEvents(bool log) {
    for (const QuestSystem::Event& ev : quests_.TakeEvents()) {
        const QuestDef* def = FindQuestDef(ev.id);
        const bool isMain = def != nullptr && def->isMain;
        if (ev.kind == QuestSystem::Event::Started) {
            if (log) std::printf("[combat] f=%d quest-start id=%s main=%d\n", frame_, ev.id.c_str(), isMain ? 1 : 0);
            if (def) ShowToast(std::string(world_text::kToastAcceptPrefix) + def->title, 1.8f);
        } else if (ev.kind == QuestSystem::Event::Ready) {
            if (log) std::printf("[combat] f=%d quest-ready id=%s\n", frame_, ev.id.c_str());
            if (def) {
                const std::string where = def->turnIn == "shanxin_spot" ? std::string(world_text::kToastTurnInShanxin)
                                                                        : std::string(world_text::kToastTurnInBoard);
                ShowToast(std::string(world_text::kToastReadyPrefix) + def->title + std::string(world_text::kQuestMidDot) +
                              where,
                          2.4f);
            }
        } else {
            if (log) std::printf("[combat] f=%d quest-complete id=%s main=%d\n", frame_, ev.id.c_str(), isMain ? 1 : 0);
            if (def && def->rewardSpirit > 0) {
                spirit_ += def->rewardSpirit;
                if (log) std::printf("[combat] f=%d spirit-gain +%d total=%d\n", frame_, def->rewardSpirit, spirit_);
            }
            if (def && def->rewardItem != ItemId::Count && def->rewardItemCount > 0) {
                GrantItem(def->rewardItem, def->rewardItemCount, log);
            }
            if (ev.id == "main_s0") {
                teamFormed_ = true;
                SpawnAlliesNear(player_.pos());
                ShowToast(std::string(world_text::kToastTeamFormed), 2.2f);
                if (log) std::printf("[combat] f=%d team-formed allies=%d\n", frame_, static_cast<int>(allies_.size()));
            } else if (ev.id == "main_s7") {
                BeginAmbushCutscene(log);
            } else if (ev.id == "main_s8") {
                bossDefeated_ = true;
                endingTimer_ = 2.2f;
                if (log) std::printf("[combat] f=%d boss-defeated ending-in=%.1f\n", frame_, endingTimer_);
            } else if (def && !isMain) {
                ShowToast(std::string(world_text::kToastCompletePrefix) + def->title, 2.2f);
            }
        }
    }
}

void WorldScene::GrantItem(ItemId id, int n, bool log) {
    if (n <= 0) return;
    inv_.Acquire(id, n);
    SyncEquipment();
    const ItemDef& d = ItemDefOf(id);
    if (log) std::printf("[combat] f=%d item-gain item=%s x%d total=%d\n", frame_, d.idStr, n, inv_.count(id));
    ShowToast(std::string(world_text::kToastItemPrefix) + std::string(d.name) + std::string(world_text::kToastGainMid) +
                  std::to_string(n),
              1.8f);
    effects_.AddRing(player_.pos(), 40.0f, Color{255, 214, 110, 255}, 0.45f);
}

void WorldScene::SyncEquipment() {
    player_.SetEquipBonus(inv_.bonusAttack(), inv_.bonusDefense(), inv_.bonusSpeed());
}

void WorldScene::UseConsumableItem(bool heal, bool log) {
    if (!player_.IsAlive()) return;
    const Vector2 pc = player_.pos();
    if (heal) {
        if (player_.hp() >= player_.max_hp() - 0.5f) {
            ShowToast(std::string(world_text::kToastHpFull), 1.2f);
            return;
        }
        if (!inv_.Has(ItemId::RevivePill)) {
            ShowToast(std::string(world_text::kToastNoHeal), 1.2f);
            return;
        }
        inv_.Remove(ItemId::RevivePill, 1);
        const float got = player_.Heal(player_.max_hp() * 0.40f);
        effects_.AddRing(pc, 36.0f, Color{150, 255, 190, 255}, 0.45f);
        effects_.AddTextPopup(Vector2{pc.x, pc.y - 34.0f}, "+" + std::to_string(static_cast<int>(got)),
                              Color{150, 255, 190, 255});
        Assets::Instance().PlaySfx("sfx.heal", 0.7f);
        ShowToast(std::string(world_text::kToastUseHeal), 1.4f);
        if (log) {
            std::printf("[combat] f=%d item-use item=revivepill +%.0f hp=%.0f/%.0f left=%d\n", frame_, got, player_.hp(),
                        player_.max_hp(), inv_.count(ItemId::RevivePill));
        }
    } else {
        if (player_.mp() >= player_.max_mp() - 0.5f) {
            ShowToast(std::string(world_text::kToastMpFull), 1.2f);
            return;
        }
        if (!inv_.Has(ItemId::SpiritPill)) {
            ShowToast(std::string(world_text::kToastNoMpPill), 1.2f);
            return;
        }
        inv_.Remove(ItemId::SpiritPill, 1);
        const float got = player_.RestoreMp(50.0f);
        effects_.AddRing(pc, 36.0f, Color{104, 196, 246, 255}, 0.45f);
        effects_.AddTextPopup(Vector2{pc.x, pc.y - 34.0f}, "+" + std::to_string(static_cast<int>(got)),
                              Color{104, 196, 246, 255});
        Assets::Instance().PlaySfx("sfx.heal", 0.6f);
        ShowToast(std::string(world_text::kToastUseMp), 1.4f);
        if (log) {
            std::printf("[combat] f=%d item-use item=spiritpill +%.0f mp=%.0f/%.0f left=%d\n", frame_, got, player_.mp(),
                        player_.max_mp(), inv_.count(ItemId::SpiritPill));
        }
    }
}

// ---------------------------------------------------------------------------
// 剧情触发（区域 / 护送 / 嘲讽）
// ---------------------------------------------------------------------------

void WorldScene::UpdateStory(Game& game, float dt, bool log) {
    if (doorCooldown_ > 0.0f) doorCooldown_ = std::max(0.0f, doorCooldown_ - dt);
    if (tauntCooldown_ > 0.0f) tauntCooldown_ = std::max(0.0f, tauntCooldown_ - dt);
    const bool busy = pendingDialogue_.out != nullptr || pendingShop_ != nullptr || cutscene_ != Cutscene::None;
    const Vector2 pc = player_.pos();
    constexpr float kAreaR = 58.0f;

    if (!busy) {
        // ---- 区域自动触发 ----
        for (const MapObject& ob : map_.objects()) {
            if (ob.type != "area") continue;
            if (Dist(pc, Vector2{ob.x, ob.y}) > kAreaR) continue;

            if (ob.id == "shanxin_spot") {
                const QuestStatus st = quests_.Status("side_badge");
                if (st == QuestStatus::NotStarted && flags_.count("shanxin_offer") == 0) {
                    flags_.insert("shanxin_offer");
                    if (log) std::printf("[combat] f=%d story shanxin-offer\n", frame_);
                    StartDialogue(game, story::MakeBadgeOffer(), [this, log](int) {
                        quests_.StartQuest("side_badge");
                        if (log) std::printf("[combat] f=%d side-accept id=side_badge\n", frame_);
                    });
                    return;
                }
                if (st == QuestStatus::ReadyToTurnIn) {
                    StartDialogue(game, story::MakeBadgeReturn(), [this, log](int) {
                        if (quests_.CompleteQuest("side_badge")) {
                            if (log) std::printf("[combat] f=%d side-turnin id=side_badge\n", frame_);
                        }
                    });
                    return;
                }
            } else if (ob.id == "wolf_alert") {
                if (flags_.count("wolf_alert_done") == 0) {
                    flags_.insert("wolf_alert_done");
                    if (log) std::printf("[combat] f=%d story wolf-alert\n", frame_);
                    StartDialogue(game, story::MakeWolfAlert(), nullptr);
                    return;
                }
            } else if (ob.id == "deer_exit") {
                if (escortActive_) {
                    escortActive_ = false;
                    flags_.insert("deer_delivered");
                    quests_.NotifyArea("deer_exit");
                    if (log) std::printf("[combat] f=%d escort deer-delivered\n", frame_);
                    ShowToast(std::string(world_text::kToastDeerDelivered), 1.8f);
                    StartDialogue(game, story::MakeDeerExit(), nullptr);
                    return;
                }
            }
        }

        // ---- 古遗迹：红名玩家靠近嘲讽（一次性） ----
        if (mapId_ == "ruins" && tauntCooldown_ <= 0.0f) {
            for (const Enemy& e : enemies_) {
                if (!e.IsAlive()) continue;
                const bool chilian = e.kind() == EnemyKind::RedChilian;
                const bool guizhen = e.kind() == EnemyKind::RedGuizhen;
                if (!chilian && !guizhen) continue;
                if (Dist(pc, e.pos()) > 170.0f || !HasLineOfSight(map_, pc, e.pos())) continue;
                const char* flag = chilian ? "taunt_chilian" : "taunt_guizhen";
                if (flags_.count(flag) > 0) continue;
                flags_.insert(flag);
                tauntCooldown_ = 3.0f;
                if (log) std::printf("[combat] f=%d story taunt npc=%s\n", frame_, e.id().c_str());
                StartDialogue(game, chilian ? story::MakeChilianTaunt() : story::MakeGuizhenTaunt(), nullptr);
                return;
            }
        }
    }

    // ---- 灵鹿跟随 ----
    if (escortActive_) {
        const float speed = 210.0f;
        const Vector2 f = NormalizeOr(player_.facing(), Vector2{1.0f, 0.0f});
        const Vector2 target = FindFreeSpotNear(map_, Vector2{pc.x - f.x * 46.0f, pc.y - f.y * 32.0f + 8.0f}, 9.0f);
        const Vector2 to{target.x - escortPos_.x, target.y - escortPos_.y};
        const float d = std::sqrt(to.x * to.x + to.y * to.y);
        if (d > 140.0f) {
            escortPos_ = target;  // 离得太远直接跟上，避免卡在树林里
        } else if (d > 4.0f) {
            const float step = std::min(d, speed * dt);
            bool blocked = false;
            escortPos_ = MoveCircle(map_, escortPos_, Vector2{to.x / d * step, to.y / d * step}, 9.0f, blocked);
        }
    }
}

// ---------------------------------------------------------------------------
// 门槛试炼（古遗迹西翼，四波）
// ---------------------------------------------------------------------------

Enemy* WorldScene::SpawnSpecialEnemy(EnemyKind kind, const std::string& id, Vector2 pos, float patrol, unsigned seed,
                                     bool frozen) {
    Enemy e;
    e.Init(kind, id, FindFreeSpotNear(map_, pos, 14.0f), patrol, seed);
    if (frozen) e.SetFrozen(true);
    enemies_.push_back(std::move(e));
    return &enemies_.back();
}

bool WorldScene::AnyTrialEnemyAlive() const {
    for (const Enemy& e : enemies_) {
        if (e.IsAlive() && e.id().rfind("trial_", 0) == 0) return true;
    }
    return false;
}

void WorldScene::StartTrial(Game& game, bool log) {
    if (trialActive_) return;
    trialActive_ = true;
    trialWave_ = 0;
    trialWaveDelay_ = 0.45f;
    if (log) std::printf("[combat] f=%d trial-start\n", frame_);
    StartDialogue(game, story::MakeTrialStart(), [this](int) { this->trialWaveDelay_ = 0.45f; });
}

void WorldScene::SpawnTrialWave(int wave, bool log) {
    struct WaveDef {
        int count;
        EnemyKind kinds[4];
    };
    static const WaveDef kWaves[4] = {
        {3, {EnemyKind::Imp, EnemyKind::Imp, EnemyKind::Imp, EnemyKind::Imp}},
        {3, {EnemyKind::Boar, EnemyKind::Boar, EnemyKind::Bandit, EnemyKind::Bandit}},
        {4, {EnemyKind::Imp, EnemyKind::Imp, EnemyKind::Bandit, EnemyKind::Bandit}},
        {1, {EnemyKind::RuinGuard, EnemyKind::Imp, EnemyKind::Imp, EnemyKind::Imp}},
    };
    if (wave < 1 || wave > 4) return;
    const WaveDef& wd = kWaves[wave - 1];
    Vector2 center = arenaCenter_;
    if (const MapSpawn* sp = map_.FindSpawn("trial_arena")) center = Vector2{sp->x, sp->y};
    const float baseAng = static_cast<float>(wave) * 0.9f;
    for (int i = 0; i < wd.count; ++i) {
        const float ang = baseAng + 6.2831853f * static_cast<float>(i) / static_cast<float>(wd.count);
        const float rad = 64.0f + 36.0f * static_cast<float>(i % 2);
        const Vector2 pos{center.x + std::cos(ang) * rad, center.y + std::sin(ang) * rad};
        const std::string id = "trial_w" + std::to_string(wave) + "_" + std::to_string(i + 1);
        Enemy* e = SpawnSpecialEnemy(wd.kinds[i], id, pos, 70.0f,
                                     9000u + static_cast<unsigned>(wave) * 131u + static_cast<unsigned>(i) * 17u, false);
        if (e != nullptr) e->ForceAggro();
    }
    if (log) std::printf("[combat] f=%d trial-wave wave=%d count=%d\n", frame_, wave, wd.count);
}

void WorldScene::UpdateTrial(Game& game, float dt, bool log) {
    (void)game;
    if (!trialActive_) return;
    if (trialWaveDelay_ > 0.0f) {
        trialWaveDelay_ -= dt;
        if (trialWaveDelay_ <= 0.0f && trialWave_ < 4) {
            trialWave_ += 1;
            SpawnTrialWave(trialWave_, log);
        }
        return;
    }
    if (trialWave_ == 0) return;
    if (AnyTrialEnemyAlive()) return;
    if (trialWave_ < 4) {
        if (log) std::printf("[combat] f=%d trial-wave-clear wave=%d\n", frame_, trialWave_);
        trialWaveDelay_ = 0.85f;
        return;
    }
    // 四波全部清空：通关，发放妖王令
    trialActive_ = false;
    flags_.insert("trial_cleared");
    if (log) std::printf("[combat] f=%d trial-clear\n", frame_);
    GrantItem(ItemId::DemonKingToken, 1, log);
    ShowToast(std::string(world_text::kToastTrialCleared), 2.4f);
}

// ---------------------------------------------------------------------------
// 终局：围剿演出 → 领域全开 → Boss 钧天（三阶段）
// ---------------------------------------------------------------------------

void WorldScene::BeginAmbushCutscene(bool log) {
    if (cutscene_ != Cutscene::None) return;
    bossBolts_.clear();
    swordDrops_.clear();
    bossDashTimer_ = 0.0f;
    bossDashHit_ = false;

    Vector2 center = player_.pos();
    if (mapId_ == "rift") {
        if (const MapSpawn* sp = map_.FindSpawn("arena")) center = Vector2{sp->x, sp->y};
    }
    arenaCenter_ = center;

    // 移除残留的围剿单位（防止重复进入）
    enemies_.erase(std::remove_if(enemies_.begin(), enemies_.end(),
                                  [](const Enemy& e) {
                                      const std::string& id = e.id();
                                      return id == "chixiao" || id == "mobai" || id == "qinglan" || id == "juntian";
                                  }),
                   enemies_.end());

    if (mapId_ == "rift") {
        const Vector2 dest = FindFreeSpotNear(map_, center, player_.radius());
        player_.TeleportTo(dest);
        for (int i = 0; i < static_cast<int>(allies_.size()); ++i) {
            if (allies_[i].IsAlive()) allies_[i].WarpTo(AllySlot(i));
        }
        cam_.SnapTo(player_.pos());
    }

    SpawnSpecialEnemy(EnemyKind::Chixiao, "chixiao", Vector2{center.x - 140.0f, center.y + 20.0f}, 28.0f, 7701u, true);
    SpawnSpecialEnemy(EnemyKind::Mobai, "mobai", Vector2{center.x + 140.0f, center.y + 20.0f}, 28.0f, 7702u, true);
    SpawnSpecialEnemy(EnemyKind::Qinglan, "qinglan", Vector2{center.x, center.y + 130.0f}, 28.0f, 7703u, true);
    SpawnSpecialEnemy(EnemyKind::Juntian, "juntian", Vector2{center.x, center.y - 150.0f}, 40.0f, 7704u, true);
    cutscene_ = Cutscene::Ambush;
    cutsceneTimer_ = 1.3f;
    if (log) {
        std::printf("[combat] f=%d ambush-start map=%s center=(%.0f, %.0f)\n", frame_, mapId_.c_str(), center.x,
                    center.y);
    }
}

void WorldScene::BeginDomainBurst(bool log) {
    bossFight_ = true;
    for (Companion& a : allies_) {
        if (a.IsAlive()) a.ForceDown();
    }
    const Vector2 pc = player_.pos();
    effects_.AddRing(pc, 260.0f, kAccent, 0.9f);
    effects_.AddRing(pc, 180.0f, Color{255, 214, 110, 255}, 0.7f);
    effects_.AddHitBurst(pc, Vector2{0.0f, -1.0f}, kAccent, 24);
    cam_.Shake(12.0f, 0.5f);
    Assets::Instance().PlaySfx("sfx.domain", 0.95f);
    ShowToast(std::string(world_text::kToastDomainFull), 2.0f);
    if (log) std::printf("[combat] f=%d ambush-burst killed=chixiao,mobai,qinglan\n", frame_);
    if (log) std::printf("[combat] f=%d domain-full-open\n", frame_);
    for (const char* id : {"chixiao", "mobai", "qinglan"}) {
        Enemy* e = FindEnemyById(id);
        if (e != nullptr && e->IsAlive()) {
            effects_.AddDeathBurst(e->pos(), Color{255, 150, 130, 255});
            effects_.AddDeathBurst(e->pos(), Color{190, 255, 228, 255});
            e->ForceDead();
        }
    }
    Enemy* boss = FindEnemyById("juntian");
    if (boss != nullptr) {
        boss->SetFrozen(false);
        boss->ForceAggro();
    }
    bossActive_ = true;
    bossPhase_ = 1;
    bossSpecialTimer_ = 3.2f;
    bossSwordTimer_ = 2.4f;
    bossDashTimer_ = 0.0f;
    bossDashHit_ = false;
    flags_.insert("ambush_done");
    cutscene_ = Cutscene::BossStart;
    cutsceneTimer_ = 1.0f;
}

void WorldScene::UpdateCutscene(Game& game, float dt, bool log) {
    if (cutscene_ == Cutscene::None) return;
    cutsceneTimer_ -= dt;
    if (cutsceneTimer_ > 0.0f) return;
    if (cutscene_ == Cutscene::Ambush) {
        cutscene_ = Cutscene::None;
        StartDialogue(game, story::MakeAmbushDown(), [this, log](int) { this->BeginDomainBurst(log); });
    } else if (cutscene_ == Cutscene::BossStart) {
        cutscene_ = Cutscene::None;
        StartDialogue(game, story::MakeBossStart(), nullptr);
    } else {
        cutscene_ = Cutscene::None;
    }
}

void WorldScene::ApplyBossRawHit(float atk, float mult, Vector2 srcPos, const char* tag, bool log) {
    if (!player_.IsAlive()) return;
    if (player_.IsInvulnerable()) {
        effects_.AddTextPopup(Vector2{player_.pos().x, player_.pos().y - 30.0f}, std::string(world_text::kDodgeText),
                              kAccent);
        if (log) std::printf("[combat] f=%d boss-hit tag=%s dodged\n", frame_, tag);
        return;
    }
    bool crit = false;
    int dmg = ComputeDamage(atk, mult, 0.0f, 1.5f, player_.stats().def, rng_, &crit);
    bool reduced = false;
    if (player_.domain_active()) {
        const int after = std::max(1, static_cast<int>(std::floor(static_cast<float>(dmg) * (1.0f - kDomainSelfReduce))));
        reduced = after != dmg;
        dmg = after;
    }
    const Vector2 dir = NormalizeOr(Vector2{player_.pos().x - srcPos.x, player_.pos().y - srcPos.y},
                                    Vector2{-player_.facing().x, -player_.facing().y});
    player_.TakeHit(dmg, dir, 34.0f);
    player_.NotifyCombatAction();
    damageFlash_ = 0.4f;
    effects_.AddDamageNumber(Vector2{player_.pos().x, player_.pos().y - 30.0f}, dmg, crit, true);
    effects_.AddHitBurst(player_.pos(), dir, kHurt, 9);
    hitStop_ = std::max(hitStop_, 0.03f);
    cam_.Shake(4.0f, 0.15f);
    Assets::Instance().PlaySfx(player_.IsAlive() ? "sfx.hurt" : "sfx.player_die", 0.92f);
    if (log) {
        std::printf("[combat] f=%d boss-hit tag=%s dmg=%d crit=%d hp=%.0f/%.0f%s", frame_, tag, dmg, crit ? 1 : 0,
                    player_.hp(), player_.max_hp(), player_.IsAlive() ? "" : " KILL");
        if (reduced) std::printf(" domain=1");
        std::printf("\n");
    }
}

void WorldScene::UpdateBoss(float dt, bool log) {
    if (!bossFight_) return;

    // 阶段推进：70% / 35%
    {
        Enemy* boss = FindEnemyById("juntian");
        if (boss != nullptr && boss->IsAlive()) {
            const float ratio = boss->max_hp() > 0.0f ? boss->hp() / boss->max_hp() : 0.0f;
            const int newPhase = ratio > 0.70f ? 1 : (ratio > 0.35f ? 2 : 3);
            if (newPhase > bossPhase_) {
                bossPhase_ = newPhase;
                if (bossPhase_ == 2) {
                    ShowToast(std::string(world_text::kToastBossPhase2), 2.0f);
                    effects_.AddRing(boss->pos(), 120.0f, kHurt, 0.5f);
                    cam_.Shake(6.0f, 0.25f);
                } else if (bossPhase_ == 3) {
                    ShowToast(std::string(world_text::kToastBossPhase3), 2.2f);
                    effects_.AddRing(boss->pos(), 160.0f, kCrit, 0.55f);
                    cam_.Shake(8.0f, 0.3f);
                    boss->SetCooldownScale(0.77f);  // 攻速 +30%
                }
                if (log) {
                    std::printf("[combat] f=%d boss-phase phase=%d hp=%.0f/%.0f\n", frame_, bossPhase_, boss->hp(),
                                boss->max_hp());
                }
            }
        } else {
            bossActive_ = false;
        }
    }

    Enemy* boss = FindEnemyById("juntian");
    const bool bossAlive = boss != nullptr && boss->IsAlive();
    const Vector2 pc = player_.pos();

    // ---- 冲锋斩 ----
    if (bossDashTimer_ > 0.0f) {
        bossDashTimer_ -= dt;
        if (bossAlive) {
            boss->Nudge(map_, Vector2{bossDashDir_.x * 520.0f * dt, bossDashDir_.y * 520.0f * dt});
            effects_.AddDust(boss->pos());
            if (!bossDashHit_ && player_.IsAlive() && Dist(pc, boss->pos()) <= 46.0f + player_.radius()) {
                bossDashHit_ = true;
                ApplyBossRawHit(boss->stats().atk, 1.3f, boss->pos(), "dash", log);
            }
        }
        if (bossDashTimer_ <= 0.0f) {
            bossDashTimer_ = 0.0f;
            if (log) std::printf("[combat] f=%d boss-dash-end\n", frame_);
        }
    } else if (bossAlive && bossPhase_ >= 2 && cutscene_ == Cutscene::None) {
        bossSpecialTimer_ -= dt;
        if (bossSpecialTimer_ <= 0.0f) {
            bossSpecialTimer_ = (bossPhase_ >= 3) ? 3.4f : 4.8f;
            const bool wantDash = (rng_() % 100u) < 55u;
            if (wantDash) {
                bossDashDir_ = NormalizeOr(Vector2{pc.x - boss->pos().x, pc.y - boss->pos().y}, boss->facing());
                bossDashTimer_ = 0.42f;
                bossDashHit_ = false;
                effects_.AddRing(boss->pos(), 30.0f, kHurt, 0.25f);
                Assets::Instance().PlaySfx("sfx.skill", 0.65f);
                if (log) {
                    std::printf("[combat] f=%d boss-dash-start dir=(%.2f, %.2f)\n", frame_, bossDashDir_.x,
                                bossDashDir_.y);
                }
            } else {
                const Vector2 aim = NormalizeOr(Vector2{pc.x - boss->pos().x, pc.y - boss->pos().y}, boss->facing());
                const int n = bossPhase_ >= 3 ? 3 : 1;
                for (int i = 0; i < n; ++i) {
                    const float ang = (n == 3) ? (static_cast<float>(i) - 1.0f) * 0.32f : 0.0f;
                    const float cs = std::cos(ang);
                    const float sn = std::sin(ang);
                    BossBolt b;
                    b.pos = boss->pos();
                    b.vel = Vector2{(aim.x * cs - aim.y * sn) * 360.0f, (aim.x * sn + aim.y * cs) * 360.0f};
                    b.radius = 18.0f;
                    b.life = 1.15f;
                    b.atk = boss->stats().atk;
                    b.mult = 0.8f;
                    bossBolts_.push_back(b);
                }
                Assets::Instance().PlaySfx("sfx.enemy_attack", 0.6f);
                if (log) {
                    std::printf("[combat] f=%d boss-bolt-spawn n=%d pos=(%.1f, %.1f)\n", frame_, n, boss->pos().x,
                                boss->pos().y);
                }
            }
        }
    }

    // ---- 第三阶段：落剑圈（玩家脚下 3 个） ----
    if (bossAlive && bossPhase_ >= 3 && cutscene_ == Cutscene::None) {
        bossSwordTimer_ -= dt;
        if (bossSwordTimer_ <= 0.0f) {
            bossSwordTimer_ = 4.2f;
            static const Vector2 kOffs[3] = {{0.0f, 0.0f}, {-84.0f, 46.0f}, {84.0f, 46.0f}};
            for (int i = 0; i < 3; ++i) {
                SwordDrop sd;
                sd.pos = FindFreeSpotNear(map_, Vector2{pc.x + kOffs[i].x, pc.y + kOffs[i].y}, 6.0f);
                sd.radius = 64.0f;
                sd.timer = 0.0f;
                sd.delay = 0.75f;
                sd.resolved = false;
                sd.fade = 0.28f;
                sd.atk = boss->stats().atk;
                sd.mult = 1.1f;
                swordDrops_.push_back(sd);
            }
            Assets::Instance().PlaySfx("sfx.enemy_attack", 0.7f);
            if (log) std::printf("[combat] f=%d boss-swords n=3\n", frame_);
        }
    }

    // ---- 剑气弹飞行与命中 ----
    for (std::size_t i = 0; i < bossBolts_.size();) {
        BossBolt& b = bossBolts_[i];
        b.life -= dt;
        b.pos.x += b.vel.x * dt;
        b.pos.y += b.vel.y * dt;
        bool remove = b.life <= 0.0f;
        if (!remove && map_.IsCircleBlocked(b.pos.x, b.pos.y, 8.0f)) {
            effects_.AddRing(b.pos, 22.0f, kCrit, 0.25f);
            remove = true;
        }
        if (!remove && player_.IsAlive() && Dist(pc, b.pos) <= b.radius + player_.radius()) {
            ApplyBossRawHit(b.atk, b.mult, b.pos, "bolt", log);
            effects_.AddHitBurst(b.pos, NormalizeOr(b.vel, Vector2{1.0f, 0.0f}), kCrit, 6);
            remove = true;
        }
        if (remove) {
            bossBolts_.erase(bossBolts_.begin() + static_cast<std::ptrdiff_t>(i));
        } else {
            ++i;
        }
    }

    // ---- 落剑圈结算 ----
    for (std::size_t i = 0; i < swordDrops_.size();) {
        SwordDrop& sd = swordDrops_[i];
        sd.timer += dt;
        if (!sd.resolved && sd.timer >= sd.delay) {
            sd.resolved = true;
            sd.fade = 0.28f;
            effects_.AddRing(sd.pos, sd.radius, kHurt, 0.3f);
            effects_.AddHitBurst(sd.pos, Vector2{0.0f, -1.0f}, kCrit, 12);
            cam_.Shake(4.0f, 0.14f);
            Assets::Instance().PlaySfx("sfx.hit", 0.7f);
            if (player_.IsAlive() && Dist(pc, sd.pos) <= sd.radius) {
                ApplyBossRawHit(sd.atk, sd.mult, sd.pos, "sword", log);
            } else if (log) {
                std::printf("[combat] f=%d boss-sword-miss\n", frame_);
            }
        }
        if (sd.resolved) {
            sd.fade -= dt;
            if (sd.fade <= 0.0f) {
                swordDrops_.erase(swordDrops_.begin() + static_cast<std::ptrdiff_t>(i));
                continue;
            }
        }
        ++i;
    }
}

// ---------------------------------------------------------------------------
// 击杀回调 / 总更新 / 调试
// ---------------------------------------------------------------------------

void WorldScene::OnEnemyKilledM5(const Enemy& victim, bool byPlayer, bool log, Enemy* killerNpc) {
    const bool credit = byPlayer || killerNpc == nullptr;  // 玩家或队友击杀计入任务进度
    const std::string& id = victim.id();
    const bool trialEnemy = id.rfind("trial_", 0) == 0;
    if (!trialEnemy) {
        defeated_.insert(mapId_ + ":" + id);
    }
    if (credit) {
        quests_.NotifyKill(victim.def().kindId);
        // 狼群共享血池清零：整群击倒 → 计入「击退狼群」进度（每群一次）
        if (victim.pack() != nullptr && victim.pack()->hp <= 0.0f) {
            const std::string key = mapId_ + ":" + victim.pack()->id;
            if (notifiedPacks_.insert(key).second) {
                quests_.NotifyPack(victim.pack()->id);
                if (log) std::printf("[combat] f=%d pack-cleared pack=%s\n", frame_, victim.pack()->id.c_str());
            }
        }
    }
    if (victim.kind() == EnemyKind::Juntian) {
        bossDefeated_ = true;
        bossActive_ = false;
        bossDashTimer_ = 0.0f;
        if (log) std::printf("[combat] f=%d boss-dead\n", frame_);
    }
}

void WorldScene::UpdateM5(Game& game, float dt, bool log) {
    if (legacyMode_) return;
    UpdateStory(game, dt, log);
    UpdateQuests(log);
    UpdateTrial(game, dt, log);
    UpdateBoss(dt, log);
    UpdateCutscene(game, dt, log);
    if (endingTimer_ > 0.0f) {
        endingTimer_ -= dt;
        if (endingTimer_ <= 0.0f) {
            endingTimer_ = 0.0f;
            if (log) std::printf("[combat] f=%d ending-start\n", frame_);
            game.ReplaceScene(std::make_unique<EndingScene>());
        }
    }
}

void WorldScene::DebugCycleMap(bool log) {
    static const char* kOrder[5] = {"town", "forest", "wolfplain", "ruins", "rift"};
    int cur = -1;
    for (int i = 0; i < 5; ++i) {
        if (mapId_ == kOrder[i]) {
            cur = i;
            break;
        }
    }
    const char* next = kOrder[(cur + 1) % 5];
    if (log) std::printf("[combat] f=%d debug-map from=%s to=%s\n", frame_, mapId_.c_str(), next);
    EnterMap(next, "", log);
}

void WorldScene::DebugAdvanceStory(bool log) {
    if (legacyMode_) return;
    const QuestDef* main = quests_.CurrentMain();
    const std::string stage = main != nullptr ? main->id : std::string("done");
    if (log) std::printf("[combat] f=%d debug-story stage=%s\n", frame_, stage.c_str());
    if (main == nullptr) return;

    if (main->id == "main_s0") {
        quests_.NotifyTalk("shanxin");
    } else if (main->id == "main_s1" || main->id == "main_s3") {
        const int targetLevel = (main->id == "main_s1") ? 3 : 8;
        for (int guard = 0; guard < 40 && player_.level() < targetLevel; ++guard) player_.AddXp(100);
    } else if (main->id == "main_s2") {
        quests_.NotifyPack("debug");
    } else if (main->id == "main_s4") {
        quests_.NotifyKill("chilian");
        quests_.NotifyKill("guizhen");
    } else if (main->id == "main_s5") {
        flags_.insert("trial_cleared");
        quests_.NotifyKill("ruinguard");
    } else if (main->id == "main_s6") {
        GrantItem(ItemId::DemonKingToken, 1, log);
    } else if (main->id == "main_s7") {
        if (!inv_.has_eye()) GrantItem(ItemId::EyeOfLevel, 1, log);
        if (!inv_.has_key()) GrantItem(ItemId::ThresholdKey, 1, log);
        if (!inv_.has_token()) GrantItem(ItemId::DemonKingToken, 1, log);
        if (mapId_ != "rift") EnterMap("rift", "altar_view", log);
        if (cutscene_ == Cutscene::None && !bossFight_) quests_.NotifyArea("altar_submit");
    } else if (main->id == "main_s8") {
        if (mapId_ != "rift") EnterMap("rift", "arena", log);
        if (!bossDefeated_) {
            Enemy* b = FindEnemyById("juntian");
            if (b == nullptr || !b->IsAlive()) {
                if (const MapSpawn* sp = map_.FindSpawn("arena")) arenaCenter_ = Vector2{sp->x, sp->y};
                const Vector2 bp{arenaCenter_.x, arenaCenter_.y - 150.0f};
                SpawnSpecialEnemy(EnemyKind::Juntian, "juntian", bp, 40.0f, 7704u, false);
                bossFight_ = true;
                bossActive_ = true;
                bossPhase_ = 1;
                bossSpecialTimer_ = 3.0f;
                bossSwordTimer_ = 2.4f;
                flags_.insert("ambush_done");
                b = FindEnemyById("juntian");
                if (b != nullptr) b->ForceAggro();
            }
            b = FindEnemyById("juntian");
            if (b != nullptr && b->IsAlive()) {
                bossFight_ = true;
                bossActive_ = true;
                const int dmg = std::max(1, static_cast<int>(b->max_hp() * 0.30f));
                b->TakeHit(dmg, Vector2{0.0f, -1.0f}, 0.0f);
                effects_.AddDamageNumber(Vector2{b->pos().x, b->pos().y - 30.0f}, dmg, false, false);
                if (log) {
                    std::printf("[combat] f=%d debug-story boss-hp=%.0f/%.0f phase=%d\n", frame_, b->hp(), b->max_hp(),
                                bossPhase_);
                }
                if (!b->IsAlive()) {
                    ++kills_;
                    HandleEnemyDeath(*b, true, log, nullptr);
                }
            }
        }
    }
}

// ---------------------------------------------------------------------------
// 绘制（世界坐标，BeginMode2D 内）
// ---------------------------------------------------------------------------

void WorldScene::DrawObjectsM5() const {
    const Font ui = Fonts::Instance().ui();
    const Vector2 pc = player_.pos();
    auto label = [&ui](const std::string& s, float cx, float y, float fs, Color c) {
        const float w = MeasureTextF(ui, s, fs, 0.8f);
        DrawTextF(ui, s, cx - w * 0.5f, y, fs, 0.8f, c);
    };

    for (const MapObject& ob : map_.objects()) {
        if (ob.type == "sign") continue;
        const float x = ob.x;
        const float y = ob.y;

        if (ob.type == "area") {
            if (debug_) {
                const float pulse = 0.5f + 0.5f * std::sin(t_ * 3.0f);
                DrawCircleLinesV(Vector2{x, y}, 58.0f, Alpha(kAccent, 0.35f + 0.25f * pulse));
                label(ob.label, x, y - 88.0f, 15.0f, Alpha(kAccent, 0.9f));
            }
        } else if (ob.type == "npc") {
            if (teamFormed_ && (ob.id == "npc_shanxin" || ob.id == "npc_xiaobai" || ob.id == "npc_agen")) continue;
            Color body = {206, 206, 194, 255};
            if (ob.id == "npc_shanxin") body = {255, 152, 104, 255};
            else if (ob.id == "npc_xiaobai") body = {255, 178, 206, 255};
            else if (ob.id == "npc_agen") body = {140, 220, 150, 255};
            else if (ob.id == "npc_mayor") body = {214, 190, 120, 255};
            else if (ob.id == "npc_guard_1" || ob.id == "npc_guard_2") body = {150, 170, 200, 255};
            DrawEllipse(x, y + 10.0f, 12.0f, 4.5f, Color{0, 0, 0, 90});
            DrawRectangleRounded(Rectangle{x - 9.0f, y - 6.0f, 18.0f, 20.0f}, 0.45f, 6, body);
            DrawCircleV(Vector2{x, y - 12.0f}, 7.0f, Color{246, 220, 196, 255});
            DrawCircleV(Vector2{x, y - 16.0f}, 7.0f, body);
            label(ob.label, x, y - 46.0f, 15.0f, Alpha(kIvory, 0.92f));
            if (ob.id == "npc_shanxin" && !teamFormed_ && quests_.Status("main_s0") == QuestStatus::InProgress) {
                const float bob = std::sin(t_ * 4.0f) * 3.0f;
                label("!", x, y - 76.0f + bob, 26.0f, kCrit);
            }
        } else if (ob.type == "shop") {
            DrawEllipse(x, y + 12.0f, 26.0f, 7.0f, Color{0, 0, 0, 90});
            DrawRectangleRec(Rectangle{x - 24.0f, y - 2.0f, 48.0f, 14.0f}, Color{124, 90, 58, 255});
            DrawRectangleRec(Rectangle{x - 28.0f, y - 16.0f, 56.0f, 10.0f}, Color{214, 86, 78, 255});
            for (int i = 0; i < 4; ++i) {
                DrawRectangleRec(Rectangle{x - 26.0f + static_cast<float>(i) * 14.0f, y - 16.0f, 6.0f, 10.0f},
                                 Color{250, 238, 214, 255});
            }
            label(ob.label, x, y - 42.0f, 15.0f, kCrit);
        } else if (ob.type == "noticeboard") {
            DrawEllipse(x, y + 10.0f, 14.0f, 4.0f, Color{0, 0, 0, 90});
            DrawRectangleRec(Rectangle{x - 3.0f, y - 4.0f, 6.0f, 16.0f}, Color{104, 78, 52, 255});
            DrawRectangleRounded(Rectangle{x - 20.0f, y - 28.0f, 40.0f, 26.0f}, 0.12f, 4, Color{148, 114, 78, 255});
            DrawRectangleRoundedLinesEx(Rectangle{x - 20.0f, y - 28.0f, 40.0f, 26.0f}, 0.12f, 4, 1.5f,
                                        Color{84, 60, 40, 255});
            DrawRectangleRec(Rectangle{x - 14.0f, y - 22.0f, 16.0f, 4.0f}, Color{244, 240, 223, 235});
            DrawRectangleRec(Rectangle{x - 14.0f, y - 14.0f, 22.0f, 4.0f}, Color{244, 240, 223, 200});
            DrawRectangleRec(Rectangle{x - 14.0f, y - 6.0f, 12.0f, 4.0f}, Color{244, 240, 223, 200});
            label(ob.label, x, y - 48.0f, 15.0f, Alpha(kIvory, 0.92f));
            const bool anyReady = quests_.Status("side_deer") == QuestStatus::ReadyToTurnIn ||
                                  quests_.Status("side_chilian") == QuestStatus::ReadyToTurnIn;
            if (anyReady) {
                const float bob = std::sin(t_ * 4.0f) * 3.0f;
                label("!", x, y - 80.0f + bob, 26.0f, kCrit);
            }
        } else if (ob.type == "savepoint") {
            const float pulse = 0.5f + 0.5f * std::sin(t_ * 3.2f);
            DrawCircleV(Vector2{x, y}, 14.0f, Alpha(kAccent, 0.16f + 0.10f * pulse));
            DrawRing(Vector2{x, y}, 11.0f, 14.0f, 0.0f, 360.0f, 28, Alpha(kAccent, 0.85f));
            DrawCircleV(Vector2{x, y}, 5.0f, Alpha(kIvory, 0.9f));
            for (int i = 0; i < 4; ++i) {
                const float a = t_ * 0.8f + static_cast<float>(i) * 1.5708f;
                DrawCircleV(Vector2{x + std::cos(a) * 19.0f, y + std::sin(a) * 19.0f}, 2.2f, Alpha(kAccent, 0.8f));
            }
            label(ob.label, x, y - 36.0f, 14.0f, Alpha(kAccent, 0.9f));
        } else if (ob.type == "portal") {
            const bool active = unlockedPortals_.count(ob.id) > 0;
            const Color c = active ? kAccent : Color{140, 160, 190, 255};
            const float pulse = 0.5f + 0.5f * std::sin(t_ * 2.6f);
            DrawCircleV(Vector2{x, y}, 26.0f, Alpha(c, active ? 0.12f + 0.06f * pulse : 0.08f));
            DrawRing(Vector2{x, y}, 20.0f, 24.0f, 0.0f, 360.0f, 36, Alpha(c, active ? 0.9f : 0.5f));
            DrawRing(Vector2{x, y}, 10.0f, 12.5f, 0.0f, 360.0f, 28, Alpha(c, active ? 0.7f : 0.4f));
            for (int i = 0; i < 6; ++i) {
                const float a = t_ * (active ? 1.2f : 0.3f) + static_cast<float>(i) * 1.0472f;
                DrawCircleV(Vector2{x + std::cos(a) * 16.5f, y + std::sin(a) * 16.5f}, 2.4f,
                            Alpha(kIvory, active ? 0.85f : 0.4f));
            }
            label(ob.label, x, y - 46.0f, 14.0f, Alpha(c, 0.92f));
        } else if (ob.type == "door") {
            const float pulse = 0.5f + 0.5f * std::sin(t_ * 3.0f);
            DrawRectangleRounded(Rectangle{x - 15.0f, y - 28.0f, 30.0f, 42.0f}, 0.25f, 6,
                                 Alpha(kAccent, 0.14f + 0.06f * pulse));
            DrawRectangleRoundedLinesEx(Rectangle{x - 15.0f, y - 28.0f, 30.0f, 42.0f}, 0.25f, 6, 2.0f,
                                        Alpha(kAccent, 0.85f));
            DrawCircleV(Vector2{x, y - 8.0f}, 4.0f, Alpha(kAccent, 0.9f));
            label(ob.label, x, y - 50.0f, 15.0f, Alpha(kIvory, 0.92f));
        } else if (ob.type == "chest") {
            const bool opened = openedChests_.count(mapId_ + ":" + ob.id) > 0;
            DrawEllipse(x, y + 9.0f, 14.0f, 4.0f, Color{0, 0, 0, 90});
            if (opened) {
                DrawRectangleRec(Rectangle{x - 12.0f, y - 4.0f, 24.0f, 12.0f}, Color{110, 82, 56, 255});
                DrawRectangleRounded(Rectangle{x - 12.0f, y - 17.0f, 24.0f, 9.0f}, 0.3f, 4, Color{138, 104, 70, 255});
                DrawRectangleRec(Rectangle{x - 9.0f, y - 4.0f, 18.0f, 3.0f}, Color{36, 26, 20, 255});
            } else {
                const float pulse = 0.5f + 0.5f * std::sin(t_ * 3.4f);
                DrawCircleV(Vector2{x, y - 4.0f}, 19.0f, Alpha(kCrit, 0.10f + 0.06f * pulse));
                DrawRectangleRounded(Rectangle{x - 13.0f, y - 2.0f, 26.0f, 12.0f}, 0.25f, 4, Color{150, 110, 62, 255});
                DrawRectangleRounded(Rectangle{x - 13.0f, y - 11.0f, 26.0f, 10.0f}, 0.4f, 4, Color{186, 140, 78, 255});
                DrawRectangleRec(Rectangle{x - 2.5f, y - 8.0f, 5.0f, 8.0f}, kCrit);
                DrawRectangleRec(Rectangle{x - 13.0f, y - 3.0f, 26.0f, 2.0f}, Color{98, 70, 44, 255});
            }
            if (Dist(pc, Vector2{x, y}) < 110.0f || debug_) label(ob.label, x, y - 34.0f, 14.0f, Alpha(kIvory, 0.9f));
        } else if (ob.type == "pickup") {
            if (claimedPickups_.count(mapId_ + ":" + ob.id) > 0) continue;
            const float bob = std::sin(t_ * 3.6f) * 4.0f;
            const Vector2 c{x, y - 12.0f + bob};
            DrawCircleV(c, 20.0f, Alpha(kCrit, 0.16f));
            DrawPoly(c, 4, 9.0f, 45.0f, kCrit);
            DrawPoly(c, 4, 4.2f, 45.0f, Color{255, 248, 220, 255});
            label(ob.label, x, y - 52.0f, 15.0f, kCrit);
        } else if (ob.type == "altar") {
            const bool s7 = quests_.Status("main_s7") == QuestStatus::InProgress;
            const bool s8 = quests_.Status("main_s8") == QuestStatus::InProgress;
            const bool lit = s7 || s8;
            const Color gc = lit ? Color{255, 150, 96, 255} : Color{150, 162, 182, 255};
            DrawEllipse(x, y + 14.0f, 46.0f, 16.0f, Color{52, 46, 60, 255});
            DrawEllipse(x, y + 6.0f, 36.0f, 12.0f, Color{86, 80, 100, 255});
            DrawEllipse(x, y, 26.0f, 9.0f, Color{120, 112, 134, 255});
            const float pulse = 0.5f + 0.5f * std::sin(t_ * 2.8f);
            DrawRing(Vector2{x, y - 2.0f}, 12.0f, 16.0f, 0.0f, 360.0f, 32, Alpha(gc, lit ? 0.75f + 0.2f * pulse : 0.45f));
            if (lit) {
                for (int i = 0; i < 3; ++i) {
                    const float a = t_ * 0.7f + static_cast<float>(i) * 2.094f;
                    DrawCircleV(Vector2{x + std::cos(a) * 20.0f, y - 8.0f + std::sin(a) * 6.0f}, 2.6f, Alpha(kCrit, 0.8f));
                }
            }
            label(ob.label, x, y - 46.0f, 16.0f, Alpha(kIvory, 0.95f));
            if (lit) {
                const float bob = std::sin(t_ * 4.0f) * 3.0f;
                label("!", x, y - 78.0f + bob, 26.0f, kCrit);
            }
        } else if (ob.type == "trialgate") {
            const bool cleared = flags_.count("trial_cleared") > 0;
            const Color gc = cleared ? Color{140, 230, 170, 255}
                                     : (inv_.Has(ItemId::ThresholdKey) ? kCrit : Color{150, 162, 182, 255});
            DrawRectangleRounded(Rectangle{x - 22.0f, y - 34.0f, 10.0f, 46.0f}, 0.2f, 4, Color{96, 90, 108, 255});
            DrawRectangleRounded(Rectangle{x + 12.0f, y - 34.0f, 10.0f, 46.0f}, 0.2f, 4, Color{96, 90, 108, 255});
            DrawRectangleRounded(Rectangle{x - 26.0f, y - 40.0f, 52.0f, 10.0f}, 0.25f, 4, Color{120, 112, 134, 255});
            DrawCircleV(Vector2{x, y - 16.0f}, 10.0f, Alpha(gc, 0.22f));
            DrawRing(Vector2{x, y - 16.0f}, 6.0f, 9.0f, 0.0f, 360.0f, 24, Alpha(gc, 0.9f));
            label(ob.label, x, y - 64.0f, 15.0f, Alpha(kIvory, 0.92f));
        } else if (ob.type == "deer") {
            if (flags_.count("deer_delivered") > 0 || escortActive_) continue;
            DrawDeerAt(Vector2{x, y}, t_);
            label(ob.label, x, y - 50.0f, 15.0f, Color{255, 200, 224, 255});
        }
    }

    // 护送中的灵鹿
    if (escortActive_) {
        DrawDeerAt(escortPos_, t_);
        label("灵鹿", escortPos_.x, escortPos_.y - 46.0f, 15.0f, Color{255, 200, 224, 255});
    }

    // Boss 落剑圈（预警 → 结算闪光）
    for (const SwordDrop& sd : swordDrops_) {
        if (!sd.resolved) {
            const float prog = std::clamp(sd.timer / std::max(0.05f, sd.delay), 0.0f, 1.0f);
            DrawCircleV(sd.pos, sd.radius, Alpha(kHurt, 0.10f + 0.12f * prog));
            DrawRing(sd.pos, sd.radius - 3.0f, sd.radius, 0.0f, 360.0f, 48, Alpha(kHurt, 0.55f + 0.35f * prog));
            if (prog > 0.06f) {
                DrawRing(sd.pos, sd.radius * prog - 2.0f, sd.radius * prog, 0.0f, 360.0f, 40, Alpha(kCrit, 0.5f));
            }
        } else {
            const float a = std::clamp(sd.fade / 0.28f, 0.0f, 1.0f);
            DrawCircleV(sd.pos, sd.radius, Alpha(kCrit, 0.35f * a));
            DrawRing(sd.pos, sd.radius - 4.0f, sd.radius, 0.0f, 360.0f, 48, Alpha(kCrit, 0.8f * a));
            DrawRectangleRounded(Rectangle{sd.pos.x - 4.0f, sd.pos.y - 70.0f, 8.0f, 120.0f}, 0.4f, 4,
                                 Alpha(kIvory, 0.85f * a));
        }
    }

    // Boss 剑气弹
    for (const BossBolt& b : bossBolts_) {
        const Vector2 back{b.pos.x - b.vel.x * 0.05f, b.pos.y - b.vel.y * 0.05f};
        DrawLineEx(back, b.pos, 8.0f, Alpha(kCrit, 0.45f));
        DrawCircleV(b.pos, b.radius, Alpha(kCrit, 0.35f));
        DrawCircleV(b.pos, b.radius * 0.55f, Color{255, 244, 214, 255});
    }
}

// ---------------------------------------------------------------------------
// 绘制 HUD（屏幕坐标）
// ---------------------------------------------------------------------------

void WorldScene::DrawHudM5(const Game& game) const {
    (void)game;
    if (legacyMode_) return;
    const Font ui = Fonts::Instance().ui();

    // ---- 右侧：任务追踪面板 ----
    struct Row {
        std::string text;
        Color color;
        float size;
    };
    std::vector<Row> rows;
    rows.push_back({std::string(world_text::kQuestPanelMain), kAccent, 17.0f});
    const QuestDef* main = quests_.CurrentMain();
    if (main != nullptr) {
        for (const std::string& ln :
             WrapTextLines(ui, quests_.ProgressLine(*main, inv_, player_.level()), 15.0f, 0.6f, 240.0f)) {
            rows.push_back({ln, kIvory, 15.0f});
        }
    } else {
        rows.push_back({std::string(world_text::kQuestPanelMainDone), kIvory, 15.0f});
    }
    const std::string relic = std::string(world_text::kQuestPanelRelics) + std::string(world_text::kRelicEye) +
                              std::string(world_text::kHudNameMid) +
                              std::string(inv_.has_eye() ? world_text::kRelicYes : world_text::kRelicNo) +
                              std::string(world_text::kRelicSep) + std::string(world_text::kRelicKey) +
                              std::string(world_text::kHudNameMid) +
                              std::string(inv_.has_key() ? world_text::kRelicYes : world_text::kRelicNo) +
                              std::string(world_text::kRelicSep) + std::string(world_text::kRelicToken) +
                              std::string(world_text::kHudNameMid) +
                              std::string(inv_.has_token() ? world_text::kRelicYes : world_text::kRelicNo);
    for (const std::string& ln : WrapTextLines(ui, relic, 15.0f, 0.5f, 240.0f)) {
        rows.push_back({ln, Color{214, 222, 232, 255}, 15.0f});
    }
    bool anySide = false;
    for (const QuestDef& def : AllQuestDefs()) {
        if (def.isMain) continue;
        const QuestStatus st = quests_.Status(def.id);
        if (st != QuestStatus::InProgress && st != QuestStatus::ReadyToTurnIn) continue;
        anySide = true;
        const bool ready = st == QuestStatus::ReadyToTurnIn;
        rows.push_back({std::string(world_text::kQuestPanelSide) + def.title +
                            (ready ? std::string(world_text::kQuestTagReady) : std::string(world_text::kQuestTagActive)),
                        ready ? kCrit : Color{222, 228, 236, 255}, 14.0f});
    }
    if (!anySide) {
        rows.push_back({std::string(world_text::kQuestPanelSide) + std::string(world_text::kQuestPanelSideNone),
                        Color{150, 160, 172, 255}, 14.0f});
    }
    const std::string itemsLine = std::string(world_text::kQuestPanelItems) +
                                  std::string(ItemDefOf(ItemId::RevivePill).name) + " ×" +
                                  std::to_string(inv_.count(ItemId::RevivePill)) +
                                  std::string(world_text::kQuestMidDot) +
                                  std::string(ItemDefOf(ItemId::SpiritPill).name) + " ×" +
                                  std::to_string(inv_.count(ItemId::SpiritPill));
    for (const std::string& ln : WrapTextLines(ui, itemsLine, 14.0f, 0.5f, 240.0f)) {
        rows.push_back({ln, Color{200, 208, 220, 255}, 14.0f});
    }

    const float px = 988.0f;
    const float py = 64.0f;
    const float pw = 268.0f;
    const float ph = 16.0f + static_cast<float>(rows.size()) * 22.0f + 8.0f;
    DrawPanel(Rectangle{px, py, pw, ph}, 0.07f, Color{6, 20, 17, 168}, Alpha(kAccent, 0.36f), 1.2f);
    float ly = py + 12.0f;
    for (const Row& r : rows) {
        DrawTextF(ui, r.text, px + 14.0f, ly, r.size, 0.6f, r.color);
        ly += 22.0f;
    }

    // ---- 底部中央：交互提示 ----
    if (!interactPrompt_.empty() && cutscene_ == Cutscene::None) {
        const float tw = MeasureTextF(ui, interactPrompt_, 20.0f, 1.0f);
        const float bw = tw + 56.0f;
        const float bh = 42.0f;
        const float bx = (static_cast<float>(kScreenWidth) - bw) * 0.5f;
        const float by = static_cast<float>(kScreenHeight) - 170.0f;
        const float pulse = 0.6f + 0.4f * std::sin(t_ * 5.0f);
        DrawPanel(Rectangle{bx, by, bw, bh}, 0.5f, Color{6, 20, 17, 205}, Alpha(kAccent, 0.45f + 0.4f * pulse), 1.6f);
        DrawTextF(ui, interactPrompt_, bx + 28.0f, by + 9.0f, 20.0f, 1.0f, kIvory);
    }

    // ---- 顶部中央：Boss 血条 ----
    const Enemy* boss = nullptr;
    for (const Enemy& e : enemies_) {
        if (e.id() == "juntian") {
            boss = &e;
            break;
        }
    }
    if (bossActive_ && boss != nullptr && boss->IsAlive()) {
        const float bw = 600.0f;
        const float bh = 13.0f;
        const float bx = (static_cast<float>(kScreenWidth) - bw) * 0.5f;
        const float by = 46.0f;
        const std::string phase = bossPhase_ >= 3 ? std::string(world_text::kBossPhase3)
                                                  : (bossPhase_ == 2 ? std::string(world_text::kBossPhase2)
                                                                     : std::string(world_text::kBossPhase1));
        const std::string title = std::string(world_text::kBossName) + std::string(world_text::kQuestMidDot) + phase;
        const float tw = MeasureTextF(ui, title, 20.0f, 1.2f);
        DrawTextF(ui, title, (static_cast<float>(kScreenWidth) - tw) * 0.5f, 14.0f, 20.0f, 1.2f,
                  Color{255, 206, 156, 255});
        DrawRectangleRec(Rectangle{bx - 3.0f, by - 3.0f, bw + 6.0f, bh + 6.0f}, Color{30, 10, 10, 220});
        DrawRectangleLinesEx(Rectangle{bx - 3.0f, by - 3.0f, bw + 6.0f, bh + 6.0f}, 1.5f, Alpha(kHurt, 0.85f));
        const float ratio = std::clamp(boss->hp() / std::max(1.0f, boss->max_hp()), 0.0f, 1.0f);
        if (ratio > 0.0f) DrawRectangleRec(Rectangle{bx, by, bw * ratio, bh}, bossPhase_ >= 3 ? kCrit : kHurt);
        // 阶段刻度：70% / 35%
        DrawRectangleRec(Rectangle{bx + bw * 0.70f - 1.0f, by - 2.0f, 2.0f, bh + 4.0f}, Alpha(kIvory, 0.75f));
        DrawRectangleRec(Rectangle{bx + bw * 0.35f - 1.0f, by - 2.0f, 2.0f, bh + 4.0f}, Alpha(kIvory, 0.75f));
        const std::string hp = TextFormat("%.0f / %.0f", boss->hp(), boss->max_hp());
        const float hw = MeasureTextF(ui, hp, 14.0f, 0.5f);
        DrawTextF(ui, hp, bx + bw - hw, by + bh + 4.0f, 14.0f, 0.5f, Alpha(kIvory, 0.85f));
    }

    // ---- 演出黑边 ----
    if (cutscene_ != Cutscene::None) {
        constexpr int kBar = 84;
        DrawRectangle(0, 0, kScreenWidth, kBar, Color{0, 0, 0, 235});
        DrawRectangle(0, kScreenHeight - kBar, kScreenWidth, kBar, Color{0, 0, 0, 235});
    }
}

}  // namespace zszm