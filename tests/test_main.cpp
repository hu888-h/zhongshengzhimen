// 《众生之门》M7 单元测试（无第三方测试框架；由 CTest 调用，失败返回非 0）
// 覆盖：30% 经验规则与成长曲线 / 死亡归零 / 红名 / 狼群共享血池 / 存档读写与损坏恢复 / 脱战回血
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "combat/Combat.h"
#include "entity/Enemy.h"
#include "entity/Player.h"
#include "system/Inventory.h"
#include "system/Progression.h"
#include "system/SaveSystem.h"
#include "system/WorldPersist.h"
#include "world/TileMap.h"

namespace {

using namespace zszm;
namespace fs = std::filesystem;

int g_checks = 0;
int g_failed = 0;

void ReportFail(const char* file, int line, const std::string& msg) {
    ++g_failed;
    std::printf("  [FAIL] %s:%d  %s\n", file, line, msg.c_str());
}

#define CHECK(cond)                                                              \
    do {                                                                         \
        ++g_checks;                                                              \
        if (!(cond)) ReportFail(__FILE__, __LINE__, #cond);                      \
    } while (0)

#define CHECK_EQ(a, b)                                                           \
    do {                                                                         \
        ++g_checks;                                                              \
        const auto va = (a);                                                     \
        const auto vb = (b);                                                     \
        if (!(va == vb)) {                                                       \
            ReportFail(__FILE__, __LINE__, std::string(#a) + " == " + #b);       \
        }                                                                        \
    } while (0)

#define CHECK_NEAR(a, b, eps)                                                    \
    do {                                                                         \
        ++g_checks;                                                              \
        const double va = static_cast<double>(a);                                \
        const double vb = static_cast<double>(b);                                \
        if (std::fabs(va - vb) > (eps)) {                                        \
            char buf[160];                                                       \
            std::snprintf(buf, sizeof(buf), "%s ≈ %s (got %.4f vs %.4f)", #a, #b, va, vb); \
            ReportFail(__FILE__, __LINE__, buf);                                 \
        }                                                                        \
    } while (0)

// ---------- 30% 经验与成长曲线（M7-1 / DESIGN §4.2–4.4） ----------
void TestProgression() {
    std::printf("[test] progression / 30%% xp rule\n");

    // 种族被动
    CHECK(RaceDefOf(Race::Human).canRedName);
    CHECK_NEAR(RaceDefOf(Race::Human).xpMult, 1.10f, 1e-4);
    CHECK(!RaceDefOf(Race::Demon).canRedName);
    CHECK_NEAR(RaceDefOf(Race::Demon).mpCostMult, 0.85f, 1e-4);
    CHECK_NEAR(RaceDefOf(Race::Beast).hurtStunMult, 0.70f, 1e-4);
    Race r = Race::Demon;
    CHECK(RaceFromId("human", r) && r == Race::Human);
    CHECK(!RaceFromId("unknown", r));

    // 经验曲线 need(L) = 10L² + 30，C(L) = Σ need(k)
    CHECK_EQ(NeedXp(1), 40);
    CHECK_EQ(NeedXp(2), 70);
    CHECK_EQ(NeedXp(3), 120);
    CHECK_EQ(NeedXp(8), 670);
    CHECK_EQ(CumulativeXp(1), 0);
    CHECK_EQ(CumulativeXp(2), 40);
    CHECK_EQ(CumulativeXp(3), 110);
    CHECK_EQ(CumulativeXp(8), 1610);
    for (int lv = 2; lv <= kMaxLevel; ++lv) {
        CHECK_EQ(CumulativeXp(lv), CumulativeXp(lv - 1) + NeedXp(lv - 1));
    }
    CHECK_EQ(LevelForXp(0), 1);
    CHECK_EQ(LevelForXp(39), 1);
    CHECK_EQ(LevelForXp(40), 2);
    CHECK_EQ(LevelForXp(109), 2);
    CHECK_EQ(LevelForXp(110), 3);
    CHECK_EQ(LevelForXp(1609), 7);
    CHECK_EQ(LevelForXp(1610), 8);
    CHECK_EQ(LevelForXp(1 << 30), kMaxLevel);

    // 击杀任何「玩家」单位 = 其经验池的 30%（向下取整）
    CHECK_EQ(XpForKill(110, Race::Demon), 33);   // 小妖学徒
    CHECK_EQ(XpForKill(230, Race::Demon), 69);   // 抢怪的玩家
    CHECK_EQ(XpForKill(420, Race::Demon), 126);  // 踏青玩家 / 狼
    CHECK_EQ(XpForKill(1090, Race::Demon), 327); // 赤练
    CHECK_EQ(XpForKill(2280, Race::Demon), 684); // 鬼针
    CHECK_EQ(XpForKill(10570, Race::Demon), 3171); // 钧天
    int base = -1;
    CHECK_EQ(XpForKill(110, Race::Human, &base), 36);  // 人族学习力 ×1.10：33 → 36
    CHECK_EQ(base, 33);
    CHECK_EQ(XpForKill(230, Race::Human), 75);   // 69 → 75
    CHECK_EQ(XpForKill(2280, Race::Human), 752); // 684 → 752
    CHECK_EQ(XpForKill(7, Race::Demon), 2);      // 向下取整
    CHECK_EQ(XpForKill(3, Race::Demon), 0);
    CHECK_EQ(XpForKill(0, Race::Demon), 0);
    CHECK_EQ(XpForKill(-50, Race::Human, &base), 0);
    CHECK_EQ(base, 0);

    // 1 级属性与成长
    float mp = 0.0f;
    Stats d1 = StatsForLevel(Race::Demon, 1, &mp);
    CHECK_NEAR(d1.maxHp, 110.0f, 1e-4);
    CHECK_NEAR(mp, 70.0f, 1e-4);
    CHECK_NEAR(d1.atk, 14.0f, 1e-4);
    CHECK_NEAR(d1.def, 2.0f, 1e-4);
    CHECK_NEAR(d1.speed, 220.0f, 1e-4);
    Stats h1 = StatsForLevel(Race::Human, 1);
    CHECK_NEAR(h1.maxHp, 100.0f, 1e-4);
    CHECK_NEAR(h1.speed, 210.0f, 1e-4);
    Stats b1 = StatsForLevel(Race::Beast, 1);
    CHECK_NEAR(b1.maxHp, 130.0f, 1e-4);
    CHECK_NEAR(b1.speed, 235.0f, 1e-4);
    Stats d3 = StatsForLevel(Race::Demon, 3, &mp);
    CHECK_NEAR(d3.maxHp, 140.0f, 1e-4);
    CHECK_NEAR(mp, 86.0f, 1e-4);
    CHECK_NEAR(d3.atk, 19.0f, 1e-4);
    CHECK_NEAR(d3.def, 4.0f, 1e-4);
    CHECK_NEAR(d3.speed, 224.0f, 1e-4);
    CHECK_NEAR(StatsForLevel(Race::Beast, kMaxLevel).speed, 260.0f, 1e-4);  // 移速上限 260
    CHECK_NEAR(CritChanceFor(Race::Demon, 11), 0.05f, 1e-4);
    CHECK_NEAR(CritChanceFor(Race::Demon, 12), 0.10f, 1e-4);

    // 里程碑
    CHECK_NEAR(TeleportCooldownFor(4), 4.0f, 1e-4);
    CHECK_NEAR(TeleportCooldownFor(5), 3.2f, 1e-4);
    CHECK_NEAR(DomainDurationFor(7), 5.0f, 1e-4);
    CHECK_NEAR(DomainDurationFor(8), 6.0f, 1e-4);
    CHECK_NEAR(DomainRadiusFor(14), 180.0f, 1e-4);
    CHECK_NEAR(DomainRadiusFor(15), 216.0f, 1e-4);
}

// ---------- 战斗公式 ----------
void TestCombat() {
    std::printf("[test] combat formulas\n");
    std::mt19937 rng(12345);
    bool crit = true;
    CHECK_EQ(ComputeDamage(10.0f, 1.0f, 0.0f, 1.5f, 0.0f, rng, &crit), 10);
    CHECK(!crit);
    CHECK_EQ(ComputeDamage(10.0f, 1.0f, 0.0f, 1.5f, 50.0f, rng), 5);    // 减伤 50%
    CHECK_EQ(ComputeDamage(10.0f, 1.0f, 0.0f, 1.5f, 100.0f, rng), 3);   // floor(10 / 3)
    CHECK_EQ(ComputeDamage(10.0f, 1.5f, 1.0f, 1.5f, 0.0f, rng, &crit), 22);  // floor(22.5)
    CHECK(crit);
    CHECK_EQ(ComputeDamage(0.1f, 1.0f, 0.0f, 1.5f, 0.0f, rng), 1);      // 最低 1 点

    const Vector2 o{0.0f, 0.0f};
    const Vector2 f{1.0f, 0.0f};
    CHECK(InAttackArc(o, f, Vector2{50.0f, 0.0f}, 10.0f, 64.0f, 110.0f));
    CHECK(InAttackArc(o, f, Vector2{74.0f, 0.0f}, 10.0f, 64.0f, 110.0f));
    CHECK(!InAttackArc(o, f, Vector2{75.0f, 0.0f}, 10.0f, 64.0f, 110.0f));
    CHECK(!InAttackArc(o, f, Vector2{-50.0f, 0.0f}, 10.0f, 64.0f, 110.0f));
    CHECK(!InAttackArc(o, f, Vector2{0.0f, 50.0f}, 10.0f, 64.0f, 110.0f));
    CHECK(InAttackArc(o, f, Vector2{0.0f, 10.0f}, 10.0f, 64.0f, 110.0f));  // 贴身必中
}

// ---------- 死亡归零：背包 / 玩家重置 ----------
void TestDeathReset() {
    std::printf("[test] death zeroing (inventory + player reset)\n");
    Inventory inv;
    inv.Acquire(ItemId::RevivePill, 3);
    inv.Acquire(ItemId::SpiritPill, 2);
    inv.Acquire(ItemId::IronClaw, 1);
    inv.Acquire(ItemId::HeartMirror, 1);
    inv.Acquire(ItemId::EyeOfLevel, 1);
    inv.Acquire(ItemId::DemonKingToken, 1);
    inv.Acquire(ItemId::ShanxinBadge, 1);
    CHECK_EQ(ItemDefOf(inv.weapon()).idStr, std::string("ironclaw"));
    CHECK_EQ(ItemDefOf(inv.accessory()).idStr, std::string("heartmirror"));
    CHECK_NEAR(inv.bonusAttack(), 4.0f, 1e-4);
    CHECK_NEAR(inv.bonusDefense(), 3.0f, 1e-4);
    CHECK_EQ(inv.key_item_count(), 2);

    inv.ClearOnDeath();
    CHECK_EQ(inv.count(ItemId::RevivePill), 0);
    CHECK_EQ(inv.count(ItemId::SpiritPill), 0);
    CHECK_EQ(inv.count(ItemId::IronClaw), 0);
    CHECK_EQ(inv.count(ItemId::HeartMirror), 0);
    CHECK(inv.weapon() == ItemId::Count);
    CHECK(inv.accessory() == ItemId::Count);
    CHECK_NEAR(inv.bonusAttack(), 0.0f, 1e-4);
    CHECK_NEAR(inv.bonusDefense(), 0.0f, 1e-4);
    CHECK_NEAR(inv.bonusSpeed(), 0.0f, 1e-4);
    // 关键道具 / 任务道具死亡保留
    CHECK_EQ(inv.count(ItemId::EyeOfLevel), 1);
    CHECK_EQ(inv.count(ItemId::DemonKingToken), 1);
    CHECK_EQ(inv.count(ItemId::ShanxinBadge), 1);
    CHECK(inv.has_eye());
    CHECK(!inv.has_key());
    CHECK_EQ(inv.key_item_count(), 2);

    // 读档恢复：完整还原数量与装备槽
    int counts[kItemCount] = {0};
    counts[static_cast<int>(ItemId::RevivePill)] = 2;
    counts[static_cast<int>(ItemId::FeatherBoots)] = 1;
    counts[static_cast<int>(ItemId::ThresholdKey)] = 1;
    inv.Restore(counts, ItemId::Count, ItemId::FeatherBoots);
    CHECK_EQ(inv.count(ItemId::RevivePill), 2);
    CHECK_EQ(inv.count(ItemId::EyeOfLevel), 0);
    CHECK(inv.accessory() == ItemId::FeatherBoots);
    CHECK_NEAR(inv.bonusSpeed(), 15.0f, 1e-4);

    // 玩家死亡重登 = Reset：Lv1 / 0 经验 / 满血 / 清空装备加成
    TileMap emptyMap;
    Player p;
    p.Reset(emptyMap, Vector2{600.0f, 400.0f}, Race::Demon);
    p.SetEquipBonus(4.0f, 3.0f, 15.0f);
    const int ups = p.AddXp(500);
    CHECK(ups >= 1);
    CHECK(p.level() > 1);
    CHECK_EQ(p.xp_pool(), 500);
    p.Reset(emptyMap, Vector2{528.0f, 400.0f}, Race::Demon);
    CHECK_EQ(p.level(), 1);
    CHECK_EQ(p.xp_pool(), 0);
    CHECK_NEAR(p.hp(), 110.0f, 1e-4);
    CHECK_NEAR(p.mp(), 70.0f, 1e-4);
    CHECK_NEAR(p.equip_atk(), 0.0f, 1e-4);
    CHECK(!p.red_name());

    // 读档恢复进度：经验池 → 等级 / 属性（满 HP / 灵力）
    p.RestoreProgress(1610);
    CHECK_EQ(p.level(), 8);
    CHECK_EQ(p.xp_pool(), 1610);
    CHECK_NEAR(p.hp(), p.max_hp(), 1e-4);
    CHECK_NEAR(p.mp(), p.max_mp(), 1e-4);
    CHECK_NEAR(p.max_hp(), StatsForLevel(Race::Demon, 8).maxHp, 1e-4);

    // 世界快照：死亡继承的 Store / Take 一次性语义
    world_respawn::Clear();
    CHECK(!world_respawn::Has());
    WorldPersist wp;
    wp.spirit = 88;
    wp.flags.insert("ambush_done");
    world_respawn::Store(wp);
    CHECK(world_respawn::Has());
    WorldPersist taken;
    CHECK(world_respawn::Take(taken));
    CHECK_EQ(taken.spirit, 88);
    CHECK(taken.flags.count("ambush_done") == 1);
    CHECK(!world_respawn::Has());
    CHECK(!world_respawn::Take(taken));
}

// ---------- 红名：仅人族 / 300 秒 / 到期事件 ----------
void TestRedName() {
    std::printf("[test] red name rules\n");
    TileMap emptyMap;
    InputMap& input = InputMap::Instance();

    Player p;
    p.SetRace(Race::Demon);
    p.BecomeRedName();
    CHECK(!p.red_name());
    CHECK_NEAR(p.red_name_left(), 0.0f, 1e-4);
    p.SetRace(Race::Beast);
    CHECK(!p.BecomeRedName());
    CHECK(!p.red_name());

    p.SetRace(Race::Human);
    CHECK(p.BecomeRedName());
    CHECK(p.red_name());
    CHECK_NEAR(p.red_name_left(), kRedNameDuration, 1e-4);  // 300s
    CHECK_NEAR(p.red_name_left(), 300.0f, 1e-4);

    // 2 秒后：剩余 298s，尚未触发到期事件
    p.Update(emptyMap, input, 2.0f);
    CHECK_NEAR(p.red_name_left(), 298.0f, 1e-3);
    CHECK(!p.ConsumeEvent(PlayerEvent::RedNameEnd));

    // 再走 298 秒：红名到期并消费 RedNameEnd 事件
    p.Update(emptyMap, input, 298.0f);
    CHECK(!p.red_name());
    CHECK_NEAR(p.red_name_left(), 0.0f, 1e-4);
    CHECK(p.ConsumeEvent(PlayerEvent::RedNameEnd));
    CHECK(!p.ConsumeEvent(PlayerEvent::RedNameEnd));

    // 再次红名后手动清除 / 切到非人族自动清除
    CHECK(p.BecomeRedName());
    p.ClearRedName();
    CHECK(!p.red_name());
    CHECK(p.BecomeRedName());
    p.SetRace(Race::Demon);
    CHECK(!p.red_name());

    // 妖族 / 兽族在同样 300 秒内不会红名
    p.SetRace(Race::Beast);
    p.BecomeRedName();
    CHECK(!p.red_name());
}

// ---------- 手感触感：脱战缓慢回血（M7-2） ----------
void TestOutOfCombatRegen() {
    std::printf("[test] out-of-combat hp regen\n");
    TileMap emptyMap;
    InputMap& input = InputMap::Instance();
    Player p;
    p.SetRace(Race::Demon);
    CHECK(p.TakeHit(30, Vector2{1.0f, 0.0f}, 0.0f));
    const float hurtHp = p.hp();
    CHECK_NEAR(hurtHp, 80.0f, 1e-3);
    CHECK(p.out_of_combat() > 2.9f);

    // 脱战 3s 宽限期内不回血
    p.Update(emptyMap, input, 2.0f);
    CHECK_NEAR(p.hp(), hurtHp, 1e-3);
    // 宽限期结束（第 2 次 Update 内脱战计时归零）后开始回血：每秒 1.5% 最大生命
    p.Update(emptyMap, input, 2.0f);
    const float expected = hurtHp + 2.0f * p.max_hp() * kHpRegenOutOfCombatPct;
    CHECK_NEAR(p.hp(), expected, 0.5);
    // 长时间脱战回满但不超过上限
    for (int i = 0; i < 120; ++i) p.Update(emptyMap, input, 1.0f);
    CHECK_NEAR(p.hp(), p.max_hp(), 1e-3);
    // 再次受击重置脱战计时，宽限期内不再回血
    CHECK(p.TakeHit(20, Vector2{1.0f, 0.0f}, 0.0f));
    const float hp2 = p.hp();
    p.Update(emptyMap, input, 1.0f);
    CHECK_NEAR(p.hp(), hp2, 1e-3);
}

// ---------- 狼群共享血条（M3-7） ----------
void TestWolfPackPool() {
    std::printf("[test] wolf pack shared hp pool\n");
    constexpr int kMembers = 4;
    std::vector<Enemy> wolves(kMembers);
    auto pool = std::make_shared<WolfPackPool>();
    pool->id = "wolfpack_a";
    pool->memberCount = kMembers;
    pool->maxHp = 60.0f * kMembers;
    pool->hp = pool->maxHp;
    for (int i = 0; i < kMembers; ++i) {
        wolves[static_cast<size_t>(i)].Init(EnemyKind::Wolf, "wolfA_" + std::to_string(i + 1),
                                            Vector2{432.0f + 32.0f * i, 624.0f}, 48.0f, 1000u + i);
        wolves[static_cast<size_t>(i)].SetPack(pool);
    }
    for (const Enemy& w : wolves) {
        CHECK(w.IsAlive());
        CHECK(w.pack_linked());
        CHECK_NEAR(w.per_wolf_hp(), 60.0f, 1e-4);
        CHECK_NEAR(w.hp_bar_value(), 240.0f, 1e-4);
        CHECK_NEAR(w.hp_bar_max(), 240.0f, 1e-4);
        CHECK_NEAR(w.hp_bar_ratio(), 1.0f, 1e-4);
    }

    // 打掉共享池 60：全队血条同步下降，但没有任何一只死亡
    pool->hp -= 60.0f;
    for (const Enemy& w : wolves) {
        CHECK(w.IsAlive());
        CHECK(w.pack_linked());
        CHECK_NEAR(w.hp_bar_value(), 180.0f, 1e-4);
        CHECK_NEAR(w.hp_bar_ratio(), 0.75f, 1e-4);
    }

    // 命中其中一只：只做硬直 + 仇恨，不扣个体 hp、不改共享池
    wolves[0].PackBindHit(Vector2{1.0f, 0.0f}, 22.0f);
    CHECK(wolves[0].IsAlive());
    CHECK(wolves[0].aggro());
    CHECK(wolves[0].state() == EnemyState::Hurt);
    CHECK_NEAR(pool->hp, 180.0f, 1e-4);
    CHECK_NEAR(wolves[0].hp_bar_value(), 180.0f, 1e-4);

    // 共享池清零：全部同时死亡，血条归零
    pool->hp = 0.0f;
    for (Enemy& w : wolves) w.ForceDead();
    for (const Enemy& w : wolves) {
        CHECK(!w.IsAlive());
        CHECK(!w.pack_linked());
        CHECK_NEAR(w.hp_bar_value(), 0.0f, 1e-4);
        CHECK_NEAR(w.hp_bar_max(), 60.0f, 1e-4);
    }

    // 落单脱群：携带血量回到个体血条，夹在 [1, 60]
    Enemy lone;
    auto pool2 = std::make_shared<WolfPackPool>();
    pool2->id = "wolfpack_b";
    pool2->memberCount = 5;
    pool2->maxHp = 300.0f;
    pool2->hp = 300.0f;
    lone.Init(EnemyKind::Wolf, "wolfB_1", Vector2{1072.0f, 720.0f}, 48.0f, 7u);
    lone.SetPack(pool2);
    lone.DetachPack(250.0f);
    CHECK(lone.IsAlive());
    CHECK(!lone.pack_linked());
    CHECK_NEAR(lone.hp_bar_value(), 60.0f, 1e-4);
    CHECK_NEAR(lone.hp_bar_max(), 60.0f, 1e-4);
    lone.SetPack(pool2);
    lone.DetachPack(0.0f);
    CHECK_NEAR(lone.hp_bar_value(), 1.0f, 1e-4);

    // 非狼单位不会被挂接共享池
    Enemy imp;
    imp.Init(EnemyKind::Imp, "imp_test", Vector2{0.0f, 0.0f}, 48.0f, 9u);
    imp.SetPack(pool2);
    CHECK(!imp.pack_linked());
}

// ---------- 存档系统：3 槽位读写 / 死亡档 / 损坏恢复 / 原子写 ----------
WorldPersist MakeSamplePersist() {
    WorldPersist p;
    p.spirit = 321;
    p.kills = 17;
    p.teamFormed = true;
    p.race = "demon";
    p.level = 5;
    p.xpPool = 500;
    p.mapId = "forest";
    p.posX = 512.5f;
    p.posY = 384.25f;
    p.playSeconds = 754;
    p.inventory.Acquire(ItemId::RevivePill, 3);
    p.inventory.Acquire(ItemId::IronClaw, 1);
    p.inventory.Acquire(ItemId::ThresholdKey, 1);
    p.quests.StartQuest("side_deer");
    p.quests.StartQuest("main_s0");
    p.quests.NotifyTalk("shanxin");
    p.quests.Update(p.inventory, p.level);
    p.defeated = {"forest:imp_1", "forest:imp_2"};
    p.openedChests = {"ruins:chest_key"};
    p.claimedPickups = {"wolfplain:badge_shanxin"};
    p.unlockedPortals = {"portal_town", "portal_forest"};
    p.flags = {"ambush_done"};
    p.notifiedPacks = {"wolfpack_a"};
    return p;
}

void TestSaveSystem() {
    std::printf("[test] save system (slot 3 scratch)\n");
    constexpr int kSlot = 2;  // 用 slot3 做测试槽，避免覆盖 slot1 / slot2；结束后清理
    const fs::path slotPath = SlotPath(kSlot);
    const fs::path tmpPath = fs::path(slotPath.string() + ".tmp");
    std::error_code ec;
    // 测试不破坏玩家已有存档：先备份 slot3 原文，结束后原样还原
    std::string slotBackup;
    bool hadSlotFile = false;
    if (fs::exists(slotPath, ec)) {
        std::ifstream in(slotPath, std::ios::binary);
        slotBackup.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
        hadSlotFile = true;
    }
    auto restoreBackup = [&]() {
        std::error_code ec2;
        if (hadSlotFile) {
            fs::create_directories(SaveDir(), ec2);
            std::ofstream out(slotPath, std::ios::binary | std::ios::trunc);
            out.write(slotBackup.data(), static_cast<std::streamsize>(slotBackup.size()));
        } else {
            fs::remove(slotPath, ec2);
        }
        fs::remove(tmpPath, ec2);
    };
    fs::remove(slotPath, ec);
    fs::remove(tmpPath, ec);

    const bool hadS0 = fs::exists(SlotPath(0), ec);
    const bool hadS1 = fs::exists(SlotPath(1), ec);

    // 空槽
    SaveMeta empty = PeekSlot(kSlot);
    CHECK(!empty.valid);
    CHECK(!empty.corrupted);
    CHECK(!ReadSlot(kSlot).has_value());

    // 写入 → 预览 → 读取
    WorldPersist p = MakeSamplePersist();
    const std::string mainBefore = p.quests.CurrentMain() ? p.quests.CurrentMain()->id : "none";
    SaveMeta meta;
    meta.slot = kSlot;
    meta.savedAt = "2026-12-26 22:00";
    meta.mapName = "灵森林";
    meta.mainQuest = "main_s1";
    meta.sideDone = 0;
    meta.playSeconds = p.playSeconds;
    std::string outPath;
    CHECK(WriteSlot(kSlot, p, meta, &outPath));
    CHECK(!outPath.empty());
    CHECK(fs::exists(slotPath));
    CHECK(!fs::exists(tmpPath));  // 原子写：临时文件已被改名

    SaveMeta peek = PeekSlot(kSlot);
    CHECK(peek.valid);
    CHECK(!peek.corrupted);
    CHECK(!peek.dead);
    CHECK_EQ(peek.savedAt, std::string("2026-12-26 22:00"));
    CHECK_EQ(peek.mapId, std::string("forest"));
    CHECK_EQ(peek.mapName, std::string("灵森林"));
    CHECK_EQ(peek.level, 5);
    CHECK_EQ(peek.xpPool, 500);
    CHECK_EQ(peek.spirit, 321);
    CHECK_EQ(peek.playSeconds, 754);
    CHECK_EQ(peek.mainQuest, std::string("main_s1"));
    CHECK_EQ(peek.race, std::string("demon"));

    auto loaded = ReadSlot(kSlot);
    CHECK(loaded.has_value());
    if (loaded) {
        const WorldPersist& q = loaded->persist;
        CHECK_EQ(q.spirit, 321);
        CHECK_EQ(q.kills, 17);
        CHECK(q.teamFormed);
        CHECK_EQ(q.race, std::string("demon"));
        CHECK_EQ(q.level, 5);
        CHECK_EQ(q.xpPool, 500);
        CHECK_EQ(q.mapId, std::string("forest"));
        CHECK_NEAR(q.posX, 512.5f, 1e-3);
        CHECK_NEAR(q.posY, 384.25f, 1e-3);
        CHECK_EQ(q.playSeconds, 754);
        CHECK_EQ(q.inventory.count(ItemId::RevivePill), 3);
        CHECK_EQ(q.inventory.count(ItemId::IronClaw), 1);
        CHECK_EQ(q.inventory.count(ItemId::ThresholdKey), 1);
        CHECK(q.inventory.weapon() == ItemId::IronClaw);
        CHECK(q.inventory.accessory() == ItemId::Count);
        CHECK(q.quests.Status("side_deer") == QuestStatus::InProgress);
        const std::string mainAfter = q.quests.CurrentMain() ? q.quests.CurrentMain()->id : "none";
        CHECK_EQ(mainAfter, mainBefore);
        CHECK_EQ(q.quests.packs_cleared(), p.quests.packs_cleared());
        CHECK(q.defeated == p.defeated);
        CHECK(q.openedChests == p.openedChests);
        CHECK(q.claimedPickups == p.claimedPickups);
        CHECK(q.unlockedPortals == p.unlockedPortals);
        CHECK(q.flags == p.flags);
        CHECK(q.notifiedPacks == p.notifiedPacks);
        CHECK(!q.fromLoad);  // 读档标志由调用方（Game / LoadScene）设置
    }

    // 死亡归零档：dead=true、Lv1 / 0 经验 / 0 灵石 / 无坐标（读档后回云栖镇传送阵）
    WorldPersist dead = p;
    dead.level = 1;
    dead.xpPool = 0;
    dead.spirit = 0;
    dead.posX = -1.0f;
    dead.posY = -1.0f;
    dead.mapId = "town";
    dead.inventory.ClearOnDeath();
    SaveMeta deadMeta = meta;
    deadMeta.dead = true;
    deadMeta.mapId = "town";
    deadMeta.mapName = "云栖镇";
    deadMeta.mainQuest = "done";
    CHECK(WriteSlot(kSlot, dead, deadMeta));
    SaveMeta dpeek = PeekSlot(kSlot);
    CHECK(dpeek.valid && dpeek.dead);
    CHECK_EQ(dpeek.mapId, std::string("town"));
    CHECK_EQ(dpeek.level, 1);
    CHECK_EQ(dpeek.xpPool, 0);
    CHECK_EQ(dpeek.spirit, 0);
    auto dloaded = ReadSlot(kSlot);
    CHECK(dloaded.has_value());
    if (dloaded) {
        CHECK(dloaded->meta.dead);
        CHECK_EQ(dloaded->persist.level, 1);
        CHECK_EQ(dloaded->persist.xpPool, 0);
        CHECK_EQ(dloaded->persist.spirit, 0);
        CHECK(dloaded->persist.posX < 0.0f);
        CHECK_EQ(dloaded->persist.inventory.count(ItemId::RevivePill), 0);
        CHECK(dloaded->persist.inventory.weapon() == ItemId::Count);
        CHECK_EQ(dloaded->persist.inventory.count(ItemId::ThresholdKey), 1);  // 关键道具保留
        CHECK_EQ(dloaded->persist.defeated.size(), p.defeated.size());
    }

    // 损坏存档：非 JSON → 预览标记 corrupted、读取返回 nullopt、不崩溃
    {
        std::ofstream ofs(slotPath, std::ios::binary | std::ios::trunc);
        ofs << "{ this is not valid json !!";
    }
    SaveMeta bad = PeekSlot(kSlot);
    CHECK(!bad.valid);
    CHECK(bad.corrupted);
    CHECK_EQ(bad.slot, kSlot);
    CHECK(!ReadSlot(kSlot).has_value());

    // 截断的合法 JSON（模拟半截写入）
    {
        std::ofstream ofs(slotPath, std::ios::binary | std::ios::trunc);
        ofs << "{\"version\":\"0.8.0\",\"map\":\"forest\",\"level\":";
    }
    CHECK(PeekSlot(kSlot).corrupted);
    CHECK(!ReadSlot(kSlot).has_value());

    // 合法但缺字段的空对象：按默认值读取（Lv1 / town / 空背包），不崩溃
    {
        std::ofstream ofs(slotPath, std::ios::binary | std::ios::trunc);
        ofs << "{}";
    }
    SaveMeta sparse = PeekSlot(kSlot);
    CHECK(sparse.valid);
    CHECK(!sparse.corrupted);
    CHECK_EQ(sparse.level, 1);
    CHECK_EQ(sparse.mapId, std::string("town"));
    auto sloaded = ReadSlot(kSlot);
    CHECK(sloaded.has_value());
    if (sloaded) {
        CHECK_EQ(sloaded->persist.level, 1);
        CHECK_EQ(sloaded->persist.mapId, std::string("town"));
        CHECK(sloaded->persist.posX < 0.0f);
    }

    // 删除：文件与 tmp 一并清掉；空槽不再是损坏
    CHECK(DeleteSlot(kSlot));
    CHECK(!fs::exists(slotPath));
    SaveMeta gone = PeekSlot(kSlot);
    CHECK(!gone.valid);
    CHECK(!gone.corrupted);
    CHECK(DeleteSlot(kSlot));  // 幂等：不存在也返回 true
    fs::remove(tmpPath, ec);

    // 首空槽语义（不破坏已有槽位：只在 slot1、slot2 都存在时断言 slot3 为空）
    if (hadS0 && hadS1) CHECK_EQ(FirstEmptySlot(), kSlot);
    restoreBackup();

    // 工具函数
    CHECK_EQ(FormatPlayTime(0), std::string("00:00"));
    CHECK_EQ(FormatPlayTime(205), std::string("03:25"));
    CHECK_EQ(FormatPlayTime(3725), std::string("1:02:05"));
    CHECK_EQ(NowTimestamp().size(), static_cast<std::size_t>(16));
}

// M8：敌人数值表 JSON 化 —— 运行时从 assets/data/enemies.json 加载，字段与设计值一致
void TestEnemyDefsJson() {
    std::printf("[test] EnemyDefsJson\n");
    CHECK(EnemyDefsFromJson());
    EnemyKind k = EnemyKind::Imp;
    CHECK(EnemyKindFromId("boar", k));
    CHECK(k == EnemyKind::Boar);
    const EnemyDef& boar = *EnemyDefByKind(EnemyKind::Boar);
    CHECK_EQ(boar.kindId, std::string("boar"));
    CHECK_EQ(boar.name, std::string("野猪"));
    CHECK_EQ(boar.level, 3);
    CHECK(boar.stats.maxHp == 95.0f);
    CHECK(boar.stats.atk == 12.0f);
    CHECK_EQ(boar.xpPool, 230);
    CHECK(boar.race == Race::Beast);
    CHECK(boar.hostility == Hostility::Always);

    const EnemyDef& wolf = *EnemyDefByKind(EnemyKind::Wolf);
    CHECK(wolf.perWolfHp == 60.0f);
    CHECK(wolf.race == Race::Beast);
    const EnemyDef& guard = *EnemyDefByKind(EnemyKind::Guard);
    CHECK(guard.hostility == Hostility::OnlyRed);
    const EnemyDef& rabbit = *EnemyDefByKind(EnemyKind::Rabbit);
    CHECK(rabbit.skittish);
    CHECK(rabbit.hostility == Hostility::Neutral);
    const EnemyDef& chilian = *EnemyDefByKind(EnemyKind::RedChilian);
    CHECK(chilian.redName);
    CHECK(chilian.playerLike);
    CHECK(chilian.race == Race::Human);
    const EnemyDef& juntian = *EnemyDefByKind(EnemyKind::Juntian);
    CHECK_EQ(juntian.level, 15);
    CHECK(juntian.stats.maxHp == 900.0f);
    CHECK_EQ(juntian.xpPool, 10570);
    CHECK_EQ(EnemyKindFromId("patrol", k) && k == EnemyKind::RiftPatrol, true);
    CHECK(!EnemyKindFromId("not_a_kind", k));
}

}  // namespace

int main() {
    std::printf("=== zhongshengzhimen unit tests ===\n");
    TestProgression();
    TestCombat();
    TestDeathReset();
    TestRedName();
    TestOutOfCombatRegen();
    TestWolfPackPool();
    TestSaveSystem();
    TestEnemyDefsJson();
    std::printf("=== %d checks, %d failed ===\n", g_checks, g_failed);
    if (g_failed == 0) std::printf("ALL TESTS PASSED\n");
    return g_failed == 0 ? 0 : 1;
}