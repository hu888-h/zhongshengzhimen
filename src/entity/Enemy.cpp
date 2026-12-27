#include "entity/Enemy.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "core/Assets.h"
#include "core/Fonts.h"
#include "entity/Player.h"
#include "world/Collision.h"
#include "world/TileMap.h"

namespace zszm {

namespace {

constexpr float kPi = 3.14159265358979323846f;
constexpr Color kFlash = {255, 236, 228, 255};
constexpr Color kIvory = {244, 240, 223, 255};
constexpr Color kRedName = {255, 108, 98, 255};

Color Alpha(Color c, float a) { return Fade(c, std::clamp(a, 0.0f, 1.0f)); }

Color Mix(Color a, Color b, float t) {
    const float k = std::clamp(t, 0.0f, 1.0f);
    return Color{static_cast<unsigned char>(a.r + (b.r - a.r) * k),
                 static_cast<unsigned char>(a.g + (b.g - a.g) * k),
                 static_cast<unsigned char>(a.b + (b.b - a.b) * k),
                 static_cast<unsigned char>(a.a + (b.a - a.a) * k)};
}

void DrawFilledTriangle(Vector2 a, Vector2 b, Vector2 c, Color color) {
    const float cross = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
    if (cross >= 0.0f) DrawTriangle(a, b, c, color);
    else DrawTriangle(a, c, b, color);
}

void DrawArcLine(Vector2 c, float r, float a0, float a1, float thickness, Color color) {
    const float span = std::fabs(a1 - a0);
    if (span < 1e-4f || r <= 0.0f) return;
    const int segs = std::max(4, static_cast<int>(span * r / 5.0f));
    Vector2 prev{c.x + std::cos(a0) * r, c.y + std::sin(a0) * r};
    for (int i = 1; i <= segs; ++i) {
        const float a = a0 + (a1 - a0) * static_cast<float>(i) / static_cast<float>(segs);
        const Vector2 cur{c.x + std::cos(a) * r, c.y + std::sin(a) * r};
        DrawLineEx(prev, cur, thickness, color);
        prev = cur;
    }
}

// 敌人 / 玩家 NPC 定义（数值取自 DESIGN §4.9；行为参数为 M2 / M3 调校值）
constexpr EnemyDef kDefs[] = {
    // Imp 小妖学徒：妖 Lv2 HP55 ATK8 DEF1 SPD150，经验池 110（30% = 33）
    {EnemyKind::Imp, "imp", actor_text::kEnemyImp, Race::Demon, Hostility::Always, false, false, 2,
     Stats{55.0f, 8.0f, 1.0f, 150.0f, 0.05f, 1.5f}, 12.0f,
     /*aggro*/ 150.0f, /*leash*/ 260.0f, /*trigger*/ 46.0f, /*range*/ 52.0f, /*arc*/ 100.0f, /*mult*/ 1.0f,
     /*hitTime*/ 0.36f, /*duration*/ 0.62f, /*cooldown*/ 1.15f, /*knock*/ 26.0f, /*patrolScale*/ 0.55f,
     /*xpPool*/ 110, /*spirit*/ 5, 8, /*perWolfHp*/ 0.0f, /*skittish*/ false},
    // Bandit 抢怪的玩家：人 Lv3 HP70 ATK10 DEF2 SPD160，经验池 230（30% = 69）
    {EnemyKind::Bandit, "bandit", actor_text::kEnemyBandit, Race::Human, Hostility::Always, false, true, 3,
     Stats{70.0f, 10.0f, 2.0f, 160.0f, 0.05f, 1.5f}, 12.0f,
     220.0f, 360.0f, 50.0f, 56.0f, 100.0f, 1.0f,
     0.30f, 0.58f, 1.0f, 34.0f, 0.50f,
     /*xpPool*/ 230, /*spirit*/ 8, 12, 0.0f, /*skittish*/ false},
    // Wolf 狼（狼群成员）：兽 Lv5，共享池 60/只，ATK14 DEF3 SPD190，经验池 420（30% = 126）
    {EnemyKind::Wolf, "wolf", actor_text::kEnemyWolf, Race::Beast, Hostility::Always, false, false, 5,
     Stats{60.0f, 14.0f, 3.0f, 190.0f, 0.05f, 1.5f}, 11.0f,
     200.0f, 420.0f, 48.0f, 54.0f, 100.0f, 1.0f,
     0.34f, 0.60f, 1.05f, 22.0f, 0.55f,
     /*xpPool*/ 420, /*spirit*/ 10, 15, 60.0f, /*skittish*/ false},
    // Guard 出生镇守卫：人 Lv5 HP180 ATK16 DEF6 SPD170，仅对红名敌对；不产出经验
    {EnemyKind::Guard, "guard", actor_text::kEnemyGuard, Race::Human, Hostility::OnlyRed, false, true, 5,
     Stats{180.0f, 16.0f, 6.0f, 170.0f, 0.05f, 1.5f}, 13.0f,
     170.0f, 220.0f, 52.0f, 58.0f, 100.0f, 1.0f,
     0.32f, 0.60f, 1.10f, 30.0f, 0.40f,
     /*xpPool*/ 0, /*spirit*/ 0, 0, 0.0f, /*skittish*/ false},
    // Wanderer 踏青玩家：人 Lv4 HP95 ATK13 DEF3 SPD165，中立游荡、受击反击；经验池 420（30% = 126）
    {EnemyKind::Wanderer, "wanderer", actor_text::kEnemyWanderer, Race::Human, Hostility::Neutral, false, true, 4,
     Stats{95.0f, 13.0f, 3.0f, 165.0f, 0.05f, 1.5f}, 12.0f,
     200.0f, 240.0f, 50.0f, 56.0f, 100.0f, 1.0f,
     0.32f, 0.58f, 1.0f, 28.0f, 0.50f,
     /*xpPool*/ 420, /*spirit*/ 8, 14, 0.0f, /*skittish*/ false},
    // 红名「赤练」：人 Lv7 HP220 ATK20 DEF6 SPD180，主动攻击；经验池 1090（30% = 327）
    {EnemyKind::RedChilian, "chilian", actor_text::kEnemyChilian, Race::Human, Hostility::Always, true, true, 7,
     Stats{220.0f, 20.0f, 6.0f, 180.0f, 0.05f, 1.5f}, 13.0f,
     260.0f, 420.0f, 54.0f, 62.0f, 110.0f, 1.0f,
     0.34f, 0.62f, 1.05f, 34.0f, 0.45f,
     /*xpPool*/ 1090, /*spirit*/ 15, 22, 0.0f, /*skittish*/ false},
    // 红名「鬼针」：人 Lv9 HP290 ATK26 DEF8 SPD190，主动攻击（远程飞针在 M5 接入，M3 为近战占位）；
    // 经验池 2280（30% = 684）
    {EnemyKind::RedGuizhen, "guizhen", actor_text::kEnemyGuizhen, Race::Human, Hostility::Always, true, true, 9,
     Stats{290.0f, 26.0f, 8.0f, 190.0f, 0.05f, 1.5f}, 13.0f,
     280.0f, 460.0f, 56.0f, 68.0f, 100.0f, 1.0f,
     0.30f, 0.58f, 0.95f, 36.0f, 0.45f,
     /*xpPool*/ 2280, /*spirit*/ 18, 26, 0.0f, /*skittish*/ false},

    // ================= M5 新增 =================
    // Rabbit 野兔：兽 Lv1 HP26 ATK5 DEF0 SPD170，不主动攻击，玩家靠近即逃跑；经验池 40（30% = 12）
    {EnemyKind::Rabbit, "rabbit", actor_text::kEnemyRabbit, Race::Beast, Hostility::Neutral, false, false, 1,
     Stats{26.0f, 5.0f, 0.0f, 170.0f, 0.05f, 1.5f}, 9.0f,
     /*aggro->flee trigger*/ 130.0f, 160.0f, 0.0f, 0.0f, 0.0f, 1.0f,
     0.30f, 0.50f, 1.0f, 0.0f, 0.60f,
     /*xpPool*/ 40, /*spirit*/ 2, 4, 0.0f, /*skittish*/ true},
    // Deer 林鹿：兽 Lv1 HP38 ATK6 DEF0 SPD185，受惊逃跑；经验池 40（30% = 12）
    {EnemyKind::Deer, "deer", actor_text::kEnemyDeer, Race::Beast, Hostility::Neutral, false, false, 1,
     Stats{38.0f, 6.0f, 0.0f, 185.0f, 0.05f, 1.5f}, 11.0f,
     /*aggro->flee trigger*/ 150.0f, 200.0f, 0.0f, 0.0f, 0.0f, 1.0f,
     0.30f, 0.50f, 1.0f, 0.0f, 0.55f,
     /*xpPool*/ 40, /*spirit*/ 2, 5, 0.0f, /*skittish*/ true},
    // Boar 野猪：兽 Lv3 HP95 ATK12 DEF3 SPD165，主动冲撞（高击退）；经验池 230（30% = 69）
    {EnemyKind::Boar, "boar", actor_text::kEnemyBoar, Race::Beast, Hostility::Always, false, false, 3,
     Stats{95.0f, 12.0f, 3.0f, 165.0f, 0.05f, 1.5f}, 13.5f,
     170.0f, 300.0f, 52.0f, 60.0f, 100.0f, 1.05f,
     0.36f, 0.64f, 1.15f, 44.0f, 0.50f,
     /*xpPool*/ 230, /*spirit*/ 8, 13, 0.0f, /*skittish*/ false},
    // RuinGuard 遗迹守卫：妖 Lv8 HP260 ATK24 DEF8 SPD170，门槛试炼最后一波；经验池 1610（30% = 483）
    {EnemyKind::RuinGuard, "ruinguard", actor_text::kEnemyRuinGuard, Race::Demon, Hostility::Always, false, false, 8,
     Stats{260.0f, 24.0f, 8.0f, 170.0f, 0.05f, 1.5f}, 15.0f,
     220.0f, 420.0f, 58.0f, 70.0f, 110.0f, 1.15f,
     0.42f, 0.74f, 1.25f, 40.0f, 0.40f,
     /*xpPool*/ 1610, /*spirit*/ 25, 40, 0.0f, /*skittish*/ false},
    // 围剿四人（终局演出 / Boss）：高等级玩家
    // Chixiao 赤霄：人 Lv12 HP420 ATK30 DEF12 SPD180
    {EnemyKind::Chixiao, "chixiao", actor_text::kEnemyChixiao, Race::Human, Hostility::Always, false, true, 12,
     Stats{420.0f, 30.0f, 12.0f, 180.0f, 0.07f, 1.5f}, 14.0f,
     240.0f, 520.0f, 58.0f, 68.0f, 110.0f, 1.10f,
     0.38f, 0.68f, 1.10f, 38.0f, 0.45f,
     /*xpPool*/ 5390, /*spirit*/ 0, 0, 0.0f, /*skittish*/ false},
    // Mobai 墨白：人 Lv12 HP340 ATK34 DEF10 SPD175
    {EnemyKind::Mobai, "mobai", actor_text::kEnemyMobai, Race::Human, Hostility::Always, false, true, 12,
     Stats{340.0f, 34.0f, 10.0f, 175.0f, 0.07f, 1.5f}, 13.0f,
     260.0f, 520.0f, 56.0f, 66.0f, 100.0f, 1.10f,
     0.36f, 0.64f, 1.05f, 30.0f, 0.45f,
     /*xpPool*/ 5390, /*spirit*/ 0, 0, 0.0f, /*skittish*/ false},
    // Qinglan 青岚：人 Lv13 HP400 ATK36 DEF11 SPD190
    {EnemyKind::Qinglan, "qinglan", actor_text::kEnemyQinglan, Race::Human, Hostility::Always, false, true, 13,
     Stats{400.0f, 36.0f, 11.0f, 190.0f, 0.08f, 1.5f}, 13.0f,
     280.0f, 520.0f, 54.0f, 62.0f, 100.0f, 1.05f,
     0.32f, 0.60f, 1.00f, 26.0f, 0.50f,
     /*xpPool*/ 6860, /*spirit*/ 0, 0, 0.0f, /*skittish*/ false},
    // Juntian 钧天（Boss）：人 Lv15 HP900 ATK42 DEF16 SPD185；经验池 10570
    {EnemyKind::Juntian, "juntian", actor_text::kEnemyJuntian, Race::Human, Hostility::Always, false, true, 15,
     Stats{900.0f, 42.0f, 16.0f, 185.0f, 0.10f, 1.6f}, 17.0f,
     340.0f, 900.0f, 62.0f, 76.0f, 110.0f, 1.35f,
     0.42f, 0.78f, 1.35f, 46.0f, 0.50f,
     /*xpPool*/ 10570, /*spirit*/ 0, 0, 0.0f, /*skittish*/ false},
    // RiftPatrol 历练玩家：人 Lv11 HP300 ATK26 DEF9 SPD175，中立巡逻（裂隙台地）
    {EnemyKind::RiftPatrol, "patrol", actor_text::kEnemyRiftPatrol, Race::Human, Hostility::Neutral, false, true, 11,
     Stats{300.0f, 26.0f, 9.0f, 175.0f, 0.06f, 1.5f}, 13.0f,
     200.0f, 300.0f, 54.0f, 62.0f, 100.0f, 1.00f,
     0.34f, 0.62f, 1.05f, 32.0f, 0.50f,
     /*xpPool*/ 4500, /*spirit*/ 20, 30, 0.0f, /*skittish*/ false},
};

// NPC 每升 1 级：HP+15 / 攻击+2.5 / 防御+1 / 移速+2（上限 260）
Stats GrowFromBase(Stats s, int levels) {
    if (levels <= 0) return s;
    const float t = static_cast<float>(levels);
    s.maxHp += 15.0f * t;
    s.atk += 2.5f * t;
    s.def += t;
    s.speed = std::min(260.0f, s.speed + 2.0f * t);
    return s;
}

struct HumanoidPalette {
    Color cloak, cloakHi, skin, accent, steel, hilt;
};

void DrawHumanoid(Vector2 p, Vector2 f, Vector2 r, float faceAng, float swing, bool dead, float alpha,
                  float flash, float squashY, bool hood, const HumanoidPalette& pal, int weapon, float hatScale) {
    const Color cloak = Mix(pal.cloak, kFlash, flash);
    const Color cloakHi = Mix(pal.cloakHi, kFlash, flash);
    const Color skin = Mix(pal.skin, kFlash, flash);
    const Color accent = Mix(pal.accent, kFlash, flash);
    const Color steel = Mix(pal.steel, kFlash, flash);
    const Color hilt = Mix(pal.hilt, kFlash, flash);

    DrawEllipse(p.x, p.y + 2.5f, 10.5f, 9.5f * squashY, Alpha(cloak, alpha));
    DrawEllipse(p.x - r.x * 2.6f, p.y - 0.5f, 4.4f, 6.6f * squashY, Alpha(cloakHi, alpha));

    const Vector2 h{p.x + f.x * 3.2f, p.y + f.y * 3.2f - 4.5f};
    DrawCircle(h.x, h.y, 8.0f, Alpha(hood ? cloak : hilt, alpha));  // 兜帽 / 头发
    DrawCircle(h.x + f.x * 2.0f, h.y + f.y * 2.0f, 5.4f, Alpha(skin, alpha));
    // 腰带 / 围巾
    DrawEllipse(h.x - f.x * 0.5f, h.y + 6.5f, 6.4f, 2.4f, Alpha(accent, alpha));
    if (hatScale > 0.0f) {  // 草帽（踏青玩家）
        DrawEllipse(h.x, h.y - 4.0f, 11.0f * hatScale, 3.6f * hatScale, Alpha(accent, alpha));
        DrawEllipse(h.x, h.y - 6.0f, 6.0f * hatScale, 3.2f * hatScale, Alpha(cloakHi, alpha));
    }
    for (int s = -1; s <= 1; s += 2) {
        const float fs = static_cast<float>(s);
        const Vector2 eye{h.x + f.x * 3.4f + r.x * fs * 2.3f, h.y + f.y * 3.4f + r.y * fs * 2.3f};
        if (dead) {
            DrawLineEx(Vector2{eye.x - 2.0f, eye.y - 2.0f}, Vector2{eye.x + 2.0f, eye.y + 2.0f}, 1.5f,
                       Alpha({60, 44, 34, 255}, alpha));
            DrawLineEx(Vector2{eye.x - 2.0f, eye.y + 2.0f}, Vector2{eye.x + 2.0f, eye.y - 2.0f}, 1.5f,
                       Alpha({60, 44, 34, 255}, alpha));
        } else {
            DrawCircle(eye.x, eye.y, 1.6f, Alpha({46, 34, 28, 255}, alpha));
        }
    }
    if (dead) return;

    const float ang = faceAng + 0.72f + swing * 0.95f;
    const Vector2 hand{p.x + r.x * 8.5f + f.x * 2.0f, p.y + r.y * 8.5f + f.y * 2.0f};
    const Vector2 dir{std::cos(ang), std::sin(ang)};
    if (weapon == 1) {  // 长剑
        const Vector2 guard{hand.x + dir.x * 4.0f, hand.y + dir.y * 4.0f};
        const Vector2 tip{hand.x + dir.x * 24.0f, hand.y + dir.y * 24.0f};
        DrawLineEx(hand, guard, 3.2f, Alpha(hilt, alpha));
        DrawLineEx(guard, tip, 2.6f, Alpha(steel, alpha));
    } else if (weapon == 2) {  // 长柄大刀（赤练）
        const Vector2 neck{hand.x + dir.x * 22.0f, hand.y + dir.y * 22.0f};
        const Vector2 tip{hand.x + dir.x * 32.0f, hand.y + dir.y * 32.0f};
        DrawLineEx(hand, neck, 3.0f, Alpha(hilt, alpha));
        const Vector2 perp{-dir.y, dir.x};
        const Vector2 bladeA{neck.x + perp.x * 2.0f, neck.y + perp.y * 2.0f};
        const Vector2 bladeB{neck.x + perp.x * 10.0f + dir.x * 5.0f, neck.y + perp.y * 10.0f + dir.y * 5.0f};
        const Vector2 bladeC{tip.x + dir.x * 2.0f, tip.y + dir.y * 2.0f};
        DrawFilledTriangle(bladeA, bladeB, bladeC, Alpha(steel, alpha));
        DrawFilledTriangle(bladeA, bladeC, Vector2{neck.x - perp.x * 3.0f, neck.y - perp.y * 3.0f},
                           Alpha(steel, alpha));
    } else if (weapon == 3) {  // 双针（鬼针）
        for (int s = -1; s <= 1; s += 2) {
            const float fs = static_cast<float>(s);
            const float a2 = ang + fs * 0.22f;
            const Vector2 d2{std::cos(a2), std::sin(a2)};
            const Vector2 tip{hand.x + d2.x * (22.0f + fs * 3.0f), hand.y + d2.y * (22.0f + fs * 3.0f)};
            DrawLineEx(hand, tip, 1.8f, Alpha(steel, alpha));
            DrawCircleV(tip, 1.8f, Alpha(accent, alpha));
        }
    } else {  // 木杖 / 短棒
        const Vector2 tip{hand.x + dir.x * 20.0f, hand.y + dir.y * 20.0f};
        DrawLineEx(hand, tip, 3.2f, Alpha(hilt, alpha));
        DrawCircleV(tip, 2.8f, Alpha(steel, alpha));
    }
}

}  // namespace

// ---- M8：敌人数值表 JSON 化（assets/data/enemies.json，失败回退内置 kDefs） ----
namespace {

struct DefStore {
    bool ready = false;
    bool fromJson = false;
    std::vector<EnemyDef> builtin;
    std::vector<EnemyDef> active;
    std::vector<std::unique_ptr<std::string>> owned;  // kindId / name 字符串保活（地址稳定）
};

bool KindFromKindId(std::string_view id, EnemyKind& out) {
    static constexpr std::pair<std::string_view, EnemyKind> kIds[] = {
        {"imp", EnemyKind::Imp},         {"bandit", EnemyKind::Bandit},       {"wolf", EnemyKind::Wolf},
        {"guard", EnemyKind::Guard},     {"wanderer", EnemyKind::Wanderer},   {"chilian", EnemyKind::RedChilian},
        {"guizhen", EnemyKind::RedGuizhen}, {"rabbit", EnemyKind::Rabbit},    {"deer", EnemyKind::Deer},
        {"boar", EnemyKind::Boar},       {"ruinguard", EnemyKind::RuinGuard}, {"chixiao", EnemyKind::Chixiao},
        {"mobai", EnemyKind::Mobai},     {"qinglan", EnemyKind::Qinglan},     {"juntian", EnemyKind::Juntian},
        {"patrol", EnemyKind::RiftPatrol},
    };
    for (const auto& [name, kind] : kIds) {
        if (name == id) {
            out = kind;
            return true;
        }
    }
    return false;
}

const nlohmann::json& Req(const nlohmann::json& o, const char* key) {
    if (!o.is_object()) throw std::runtime_error("enemy entry is not an object");
    const auto it = o.find(key);
    if (it == o.end()) throw std::runtime_error(std::string("missing field: ") + key);
    return *it;
}

float ReqF(const nlohmann::json& o, const char* key) {
    const nlohmann::json& v = Req(o, key);
    if (!v.is_number()) throw std::runtime_error(std::string("not a number: ") + key);
    return v.get<float>();
}

int ReqI(const nlohmann::json& o, const char* key) {
    const nlohmann::json& v = Req(o, key);
    if (!v.is_number()) throw std::runtime_error(std::string("not a number: ") + key);
    return v.get<int>();
}

bool ReqB(const nlohmann::json& o, const char* key) {
    const nlohmann::json& v = Req(o, key);
    if (!v.is_boolean()) throw std::runtime_error(std::string("not a bool: ") + key);
    return v.get<bool>();
}

// 尝试从 JSON 构建完整数值表；任何字段缺失 / 非法都抛异常，由调用方回退内置表
bool BuildFromJson(const nlohmann::json& doc, DefStore& store) {
    if (!doc.is_object()) return false;
    const auto it = doc.find("enemies");
    if (it == doc.end() || !it->is_array()) return false;
    std::vector<EnemyDef> defs;
    std::vector<std::unique_ptr<std::string>> owned;
    unsigned seenKinds = 0;
    for (const nlohmann::json& e : *it) {
        if (!e.is_object()) return false;
        const std::string& id = Req(e, "id").get_ref<const std::string&>();
        EnemyKind kind = EnemyKind::Imp;
        if (!KindFromKindId(id, kind)) return false;
        const std::string& name = Req(e, "name").get_ref<const std::string&>();
        const std::string& raceS = Req(e, "race").get_ref<const std::string&>();
        const std::string& hostS = Req(e, "hostility").get_ref<const std::string&>();
        Race race = Race::Demon;
        if (raceS == "demon") race = Race::Demon;
        else if (raceS == "human") race = Race::Human;
        else if (raceS == "beast") race = Race::Beast;
        else return false;
        Hostility host = Hostility::Always;
        if (hostS == "always") host = Hostility::Always;
        else if (hostS == "neutral") host = Hostility::Neutral;
        else if (hostS == "only_red") host = Hostility::OnlyRed;
        else return false;

        const nlohmann::json& st = Req(e, "stats");
        Stats stats{ReqF(st, "hp"),     ReqF(st, "atk"),     ReqF(st, "def"),
                    ReqF(st, "speed"),  ReqF(st, "crit"),    ReqF(st, "crit_mult")};

        owned.push_back(std::make_unique<std::string>(id));
        const char* kindIdPtr = owned.back()->c_str();
        owned.push_back(std::make_unique<std::string>(name));
        const std::string& nameRef = *owned.back();

        EnemyDef d{};
        d.kind = kind;
        d.kindId = kindIdPtr;
        d.name = nameRef;
        d.race = race;
        d.hostility = host;
        d.redName = ReqB(e, "red_name");
        d.playerLike = ReqB(e, "player_like");
        d.level = ReqI(e, "level");
        d.stats = stats;
        d.radius = ReqF(e, "radius");
        d.aggroRange = ReqF(e, "aggro");
        d.leashRange = ReqF(e, "leash");
        d.attackTrigger = ReqF(e, "trigger");
        d.attackRange = ReqF(e, "range");
        d.attackArcDeg = ReqF(e, "arc");
        d.attackMult = ReqF(e, "mult");
        d.attackHitTime = ReqF(e, "hit_time");
        d.attackDuration = ReqF(e, "duration");
        d.attackCooldown = ReqF(e, "cooldown");
        d.attackKnockback = ReqF(e, "knock");
        d.patrolSpeedScale = ReqF(e, "patrol_scale");
        d.xpPool = ReqI(e, "xp_pool");
        d.spiritMin = ReqI(e, "spirit_min");
        d.spiritMax = ReqI(e, "spirit_max");
        d.perWolfHp = ReqF(e, "per_wolf_hp");
        d.skittish = ReqB(e, "skittish");
        seenKinds |= 1u << static_cast<unsigned>(kind);
        defs.push_back(d);
    }
    // 必须覆盖全部 16 种（避免某条缺失时静默回落到 Imp）
    if (defs.size() < 16 || seenKinds != 0xFFFFu) return false;
    store.active = std::move(defs);
    store.owned = std::move(owned);
    return true;
}

DefStore& Defs() {
    static DefStore store;
    if (store.ready) return store;
    store.ready = true;
    store.builtin.assign(std::begin(kDefs), std::end(kDefs));
    store.active = store.builtin;
    const nlohmann::json* doc = Assets::Instance().LoadJson("data/enemies", "data/enemies.json");
    if (doc != nullptr) {
        try {
            DefStore tmp;
            if (BuildFromJson(*doc, tmp)) {
                store.active = std::move(tmp.active);
                store.owned = std::move(tmp.owned);
                store.fromJson = true;
                std::printf("[enemies] loaded %zu defs from data/enemies.json\n", store.active.size());
                return store;
            }
            std::fprintf(stderr, "[enemies] data/enemies.json invalid, using builtin table\n");
        } catch (const std::exception& e) {
            std::fprintf(stderr, "[enemies] data/enemies.json error (%s), using builtin table\n", e.what());
        }
    }
    return store;
}

}  // namespace

bool EnemyDefsFromJson() { return Defs().fromJson; }

const EnemyDef* EnemyDefByKind(EnemyKind kind) {
    const std::vector<EnemyDef>& defs = Defs().active;
    for (const EnemyDef& d : defs) {
        if (d.kind == kind) return &d;
    }
    return &defs[0];
}

bool EnemyKindFromId(std::string_view id, EnemyKind& out) {
    for (const EnemyDef& d : Defs().active) {
        if (id == d.kindId) {
            out = d.kind;
            return true;
        }
    }
    return false;
}

bool IsPlayerNpcKind(EnemyKind kind) {
    return kind == EnemyKind::Wanderer || kind == EnemyKind::RedChilian || kind == EnemyKind::RedGuizhen ||
           kind == EnemyKind::Chixiao || kind == EnemyKind::Mobai || kind == EnemyKind::Qinglan ||
           kind == EnemyKind::Juntian || kind == EnemyKind::RiftPatrol;
}

std::string_view EnemyStateName(EnemyState s) {
    switch (s) {
        case EnemyState::Patrol: return actor_text::kStatePatrol;
        case EnemyState::Chase: return actor_text::kStateChase;
        case EnemyState::Attack: return actor_text::kStateAttack;
        case EnemyState::Hurt: return actor_text::kStateHurt;
        case EnemyState::Return: return actor_text::kStateReturn;
        case EnemyState::Dead: return actor_text::kStateDead;
    }
    return actor_text::kStatePatrol;
}

std::string_view EnemyStateId(EnemyState s) {
    switch (s) {
        case EnemyState::Patrol: return "Patrol";
        case EnemyState::Chase: return "Chase";
        case EnemyState::Attack: return "Attack";
        case EnemyState::Hurt: return "Hurt";
        case EnemyState::Return: return "Return";
        case EnemyState::Dead: return "Dead";
    }
    return "Patrol";
}

float Enemy::Uniform() { return std::uniform_real_distribution<float>(0.0f, 1.0f)(rng_); }

void Enemy::Init(EnemyKind kind, std::string id, Vector2 spawn, float patrolRadius, unsigned seed) {
    def_ = EnemyDefByKind(kind);
    id_ = std::move(id);
    spawn_ = spawn;
    patrolRadius_ = std::max(0.0f, patrolRadius);
    baseStats_ = def_->stats;
    baseLevel_ = def_->level;
    npcXpInLevel_ = 0;
    InitEntity(std::string(def_->name), def_->level, def_->stats, def_->radius, spawn);
    rng_.seed(seed);
    aggro_ = false;
    provoked_ = false;
    attackHitDone_ = false;
    attackHitPending_ = false;
    attackCooldown_ = 0.0f;
    hurtTimer_ = 0.0f;
    waitTimer_ = 0.35f + 0.6f * Uniform();
    patrolTarget_ = spawn;
    aggroFlash_ = 0.0f;
    events_ = 0;
    facing_ = Vector2{1.0f, 0.0f};
    pack_.reset();
    aiTargetId_.clear();
    extActive_ = false;
    extAlive_ = false;
    slowTimer_ = 0.0f;
    slowFactor_ = 1.0f;
    stunTimer_ = 0.0f;
    cooldownScale_ = 1.0f;
    frozen_ = false;
    EnterState(EnemyState::Patrol);
}

void Enemy::EnterState(EnemyState s) {
    state_ = s;
    stateTime_ = 0.0f;
    switch (s) {
        case EnemyState::Patrol: anim_.Play("idle", 1.4f, 4, true); break;
        case EnemyState::Chase: anim_.Play("run", 0.5f, 4, true); break;
        case EnemyState::Return: anim_.Play("run", 0.5f, 4, true); break;
        case EnemyState::Attack: anim_.Play("attack", def_->attackDuration, 3, false); break;
        case EnemyState::Hurt: anim_.Play("hurt", kHurtStun, 1, false); break;
        case EnemyState::Dead: anim_.Play("dead", 0.9f, 1, false); break;
    }
}

bool Enemy::ConsumeAttackHit() {
    if (!attackHitPending_) return false;
    attackHitPending_ = false;
    return true;
}

bool Enemy::ConsumeEvent(EnemyEvent ev) {
    const unsigned bit = 1u << static_cast<unsigned>(ev);
    if ((events_ & bit) == 0u) return false;
    events_ &= ~bit;
    return true;
}

// ---- 狼群共享池 ----

void Enemy::SetPack(std::shared_ptr<WolfPackPool> pack) {
    pack_ = std::move(pack);
    if (pack_) hp_ = def_->perWolfHp;
}

bool Enemy::pack_linked() const { return is_wolf() && pack_ != nullptr && alive_; }

float Enemy::hp_bar_ratio() const {
    if (pack_linked() && pack_->maxHp > 0.0f) return std::clamp(pack_->hp / pack_->maxHp, 0.0f, 1.0f);
    return hp_ratio();
}

float Enemy::hp_bar_value() const { return pack_linked() ? std::max(0.0f, pack_->hp) : hp_; }

float Enemy::hp_bar_max() const { return pack_linked() ? pack_->maxHp : stats_.maxHp; }

void Enemy::PackBindHit(Vector2 fromDir, float knockbackPx) {
    if (!alive_) return;
    aggro_ = true;
    aggroFlash_ = 0.5f;
    hitFlash_ = 0.12f;
    attackHitPending_ = false;
    hurtTimer_ = kHurtStun;
    EnterState(EnemyState::Hurt);
    ApplyKnockback(fromDir, knockbackPx);
}

void Enemy::ForceDead() {
    if (!alive_) return;
    alive_ = false;
    hp_ = 0.0f;
    attackHitPending_ = false;
    aggro_ = false;
    EnterState(EnemyState::Dead);
}

void Enemy::DetachPack(float hpCarry) {
    pack_.reset();
    hp_ = std::clamp(hpCarry, 1.0f, def_->perWolfHp);
    alive_ = true;
}

void Enemy::ForceAggro() {
    if (!alive_) return;
    aggro_ = true;
    if (state_ == EnemyState::Patrol || state_ == EnemyState::Return) {
        aggroFlash_ = 0.6f;
        EnterState(EnemyState::Chase);
    }
}

void Enemy::AddNpcXp(int amount, int* outOldLevel, int* outNewLevel) {
    const int oldLevel = level_;
    if (amount > 0) {
        npcXpInLevel_ += amount;
        while (level_ < kMaxLevel && npcXpInLevel_ >= NeedXp(level_)) {
            npcXpInLevel_ -= NeedXp(level_);
            ++level_;
        }
        if (level_ != oldLevel) {
            const float oldMax = stats_.maxHp;
            stats_ = GrowFromBase(baseStats_, level_ - baseLevel_);
            if (alive_) hp_ = std::min(stats_.maxHp, hp_ + std::max(0.0f, stats_.maxHp - oldMax));
        }
    }
    if (outOldLevel != nullptr) *outOldLevel = oldLevel;
    if (outNewLevel != nullptr) *outNewLevel = level_;
}

// ---- 仇恨与目标 ----

bool Enemy::PlayerHostileNow(const Player& player) const {
    switch (def_->hostility) {
        case Hostility::Always: return true;
        case Hostility::Neutral: return player.red_name() || provoked_;
        case Hostility::OnlyRed: return player.red_name() || provoked_;
    }
    return true;
}

bool Enemy::CanSeePlayer(const TileMap& map, const Player& player) const {
    if (!player.IsAlive()) return false;
    if (!PlayerHostileNow(player)) return false;
    if (Dist(pos_, player.pos()) > def_->aggroRange) return false;
    return HasLineOfSight(map, pos_, player.pos());
}

void Enemy::PickPatrolTarget(const TileMap& map) {
    for (int attempt = 0; attempt < 5; ++attempt) {
        const float ang = Uniform() * 2.0f * kPi;
        const float dist = patrolRadius_ * std::sqrt(Uniform());
        const Vector2 cand{spawn_.x + std::cos(ang) * dist, spawn_.y + std::sin(ang) * dist};
        if (!map.IsCircleBlocked(cand.x, cand.y, radius_)) {
            patrolTarget_ = cand;
            return;
        }
    }
    patrolTarget_ = spawn_;
}

void Enemy::Update(const TileMap& map, const Player& player, float dt) {
    TickTimers(dt);
    stateTime_ += dt;
    anim_.Update(dt);
    if (attackCooldown_ > 0.0f) attackCooldown_ = std::max(0.0f, attackCooldown_ - dt);
    if (aggroFlash_ > 0.0f) aggroFlash_ = std::max(0.0f, aggroFlash_ - dt);
    if (slowTimer_ > 0.0f) {
        slowTimer_ -= dt;
        if (slowTimer_ <= 0.0f) {
            slowTimer_ = 0.0f;
            slowFactor_ = 1.0f;
        }
    }
    if (stunTimer_ > 0.0f) {
        // M4 定身（缚藤）：冻结 AI 与动作计时，仅保留击退位移
        stunTimer_ -= dt;
        if (stunTimer_ < 0.0f) stunTimer_ = 0.0f;
        stateTime_ = std::max(0.0f, stateTime_ - dt);
        UpdateKnockback(map, dt);
        return;
    }
    if (frozen_) {
        // M5 演出冻结（围剿入场期间不移动、不出手）
        UpdateKnockback(map, dt);
        return;
    }
    if (def_->skittish) {
        // M5 野兔 / 林鹿：不主动攻击，玩家靠近就逃
        UpdateSkittish(map, player, dt);
        return;
    }

    const bool extOn = extActive_;
    const Vector2 extPos = extPos_;
    const float extR = extRadius_;
    const bool extAlive = extAlive_;
    (void)extR;

    bool blocked = false;
    switch (state_) {
        case EnemyState::Patrol: {
            if (extOn) {
                if (extAlive) EnterState(EnemyState::Chase);  // 外部目标（NPC 打怪 / 互殴 / 怪物反击）
                break;
            }
            if (CanSeePlayer(map, player)) {
                aggro_ = true;
                aggroFlash_ = 0.7f;
                MarkEvent(EnemyEvent::Aggro);
                EnterState(EnemyState::Chase);
                break;
            }
            if (waitTimer_ > 0.0f) {
                waitTimer_ -= dt;
                break;
            }
            const Vector2 to{patrolTarget_.x - pos_.x, patrolTarget_.y - pos_.y};
            const float dist = std::sqrt(to.x * to.x + to.y * to.y);
            if (dist < 6.0f) {
                waitTimer_ = 0.7f + 1.1f * Uniform();
                PickPatrolTarget(map);
                break;
            }
            const Vector2 dir = NormalizeOr(to, facing_);
            facing_ = dir;
            const float step = stats_.speed * def_->patrolSpeedScale * slow_factor() * dt;
            pos_ = MoveCircle(map, pos_, Vector2{dir.x * step, dir.y * step}, radius_, blocked);
            if (blocked) waitTimer_ = 0.25f;  // 撞墙略停后重新选点
            break;
        }
        case EnemyState::Chase: {
            const float distToSpawn = Dist(pos_, spawn_);
            if (extOn) {
                if (!extAlive || distToSpawn > def_->leashRange) {
                    aggro_ = false;
                    MarkEvent(EnemyEvent::Leash);
                    EnterState(EnemyState::Return);
                    break;
                }
                const float distToTarget = Dist(pos_, extPos);
                if (distToTarget <= def_->attackTrigger && attackCooldown_ <= 0.0f) {
                    facing_ = NormalizeOr(Vector2{extPos.x - pos_.x, extPos.y - pos_.y}, facing_);
                    attackHitDone_ = false;
                    attackHitPending_ = false;
                    MarkEvent(EnemyEvent::AttackStart);
                    EnterState(EnemyState::Attack);
                    break;
                }
                facing_ = NormalizeOr(Vector2{extPos.x - pos_.x, extPos.y - pos_.y}, facing_);
                if (distToTarget <= def_->attackTrigger * 0.85f) break;
                const float step = stats_.speed * slow_factor() * dt;
                pos_ = MoveCircle(map, pos_, Vector2{facing_.x * step, facing_.y * step}, radius_, blocked);
                break;
            }
            if (!PlayerHostileNow(player)) {
                aggro_ = false;
                MarkEvent(EnemyEvent::Leash);
                EnterState(EnemyState::Return);
                break;
            }
            const float distToPlayer = Dist(pos_, player.pos());
            if (!player.IsAlive() || distToSpawn > def_->leashRange || distToPlayer > def_->leashRange * 1.4f) {
                aggro_ = false;
                MarkEvent(EnemyEvent::Leash);
                EnterState(EnemyState::Return);
                break;
            }
            if (distToPlayer <= def_->attackTrigger && attackCooldown_ <= 0.0f) {
                facing_ = NormalizeOr(Vector2{player.pos().x - pos_.x, player.pos().y - pos_.y}, facing_);
                attackHitDone_ = false;
                attackHitPending_ = false;
                MarkEvent(EnemyEvent::AttackStart);
                EnterState(EnemyState::Attack);
                break;
            }
            facing_ = NormalizeOr(Vector2{player.pos().x - pos_.x, player.pos().y - pos_.y}, facing_);
            // 已在攻击距离内但攻击冷却中：原地等待，不贴身推挤
            if (distToPlayer <= def_->attackTrigger * 0.85f) break;
            const float step = stats_.speed * slow_factor() * dt;
            pos_ = MoveCircle(map, pos_, Vector2{facing_.x * step, facing_.y * step}, radius_, blocked);
            break;
        }
        case EnemyState::Attack: {
            if (!attackHitDone_ && stateTime_ >= def_->attackHitTime) {
                attackHitDone_ = true;
                attackHitPending_ = true;
            }
            if (stateTime_ >= def_->attackDuration) {
                attackCooldown_ = def_->attackCooldown * cooldownScale_;
                EnterState(aggro_ ? EnemyState::Chase : EnemyState::Patrol);
            }
            break;
        }
        case EnemyState::Hurt: {
            if (stateTime_ >= hurtTimer_) {
                if (extOn && extAlive) EnterState(EnemyState::Chase);
                else EnterState(aggro_ ? EnemyState::Chase : EnemyState::Patrol);
            }
            break;
        }
        case EnemyState::Return: {
            if (extOn && extAlive) {
                EnterState(EnemyState::Chase);
                break;
            }
            // 返回途中不再因「看见玩家」重新仇恨：否则在脱战边界（距出生点 > leashRange 但玩家仍 < aggroRange）
            // 会陷入 Chase→Leash→Return→Aggro→Chase 的逐帧抖动；回到出生点进入 Patrol 后由常规索敌重新判定。
            const Vector2 to{spawn_.x - pos_.x, spawn_.y - pos_.y};
            const float dist = std::sqrt(to.x * to.x + to.y * to.y);
            if (dist < 8.0f) {
                if (!pack_linked()) hp_ = stats_.maxHp;  // 脱战回满（联群狼由共享池管理）
                patrolTarget_ = spawn_;
                waitTimer_ = 0.6f;
                EnterState(EnemyState::Patrol);
                break;
            }
            const Vector2 dir = NormalizeOr(to, facing_);
            facing_ = dir;
            const float step = stats_.speed * 0.9f * slow_factor() * dt;
            pos_ = MoveCircle(map, pos_, Vector2{dir.x * step, dir.y * step}, radius_, blocked);
            break;
        }
        case EnemyState::Dead:
            break;
    }
    UpdateKnockback(map, dt);
}

void Enemy::UpdateSkittish(const TileMap& map, const Player& player, float dt) {
    if (state_ == EnemyState::Dead) {
        UpdateKnockback(map, dt);
        return;
    }
    if (state_ == EnemyState::Hurt) {
        if (stateTime_ < hurtTimer_) {
            UpdateKnockback(map, dt);
            return;
        }
        aggro_ = false;
        provoked_ = false;
        EnterState(EnemyState::Patrol);
    }
    // def_->aggroRange 在此作为「受惊逃跑感知半径」
    Vector2 away{};
    bool flee = false;
    if (player.IsAlive()) {
        const float dx = pos_.x - player.pos().x;
        const float dy = pos_.y - player.pos().y;
        const float dist = std::sqrt(dx * dx + dy * dy);
        if (dist <= def_->aggroRange && dist > 0.01f) {
            away = Vector2{dx / dist, dy / dist};
            flee = true;
        }
    }
    if (flee) {
        if (state_ != EnemyState::Chase) EnterState(EnemyState::Chase);
        facing_ = away;
        bool blocked = false;
        const float step = stats_.speed * slow_factor() * dt;
        pos_ = MoveCircle(map, pos_, Vector2{away.x * step, away.y * step}, radius_, blocked);
        if (blocked) {
            const Vector2 perp{-away.y, away.x};
            const float sign = (Uniform() < 0.5f) ? 1.0f : -1.0f;
            pos_ = MoveCircle(map, pos_, Vector2{perp.x * sign * step, perp.y * sign * step}, radius_, blocked);
        }
    } else if (state_ != EnemyState::Patrol) {
        EnterState(EnemyState::Patrol);
        waitTimer_ = 0.5f + 0.6f * Uniform();
    }
    UpdateKnockback(map, dt);
}

void Enemy::TakeHit(int damage, Vector2 fromDir, float knockbackPx) {
    if (!alive_) return;
    ApplyRawDamage(damage);
    aggro_ = true;
    provoked_ = true;
    aggroFlash_ = 0.5f;
    attackHitPending_ = false;
    aiTargetId_.clear();
    extActive_ = false;
    extAlive_ = false;
    if (!alive_) {
        hp_ = 0.0f;
        EnterState(EnemyState::Dead);
    } else {
        hurtTimer_ = kHurtStun;
        EnterState(EnemyState::Hurt);
    }
    ApplyKnockback(fromDir, knockbackPx);
}

void Enemy::ApplySlow(float factor, float duration) {
    if (!alive_ || factor >= 1.0f || duration <= 0.0f) return;
    const float clamped = std::clamp(factor, 0.1f, 1.0f);
    if (slowTimer_ <= 0.0f) {
        slowFactor_ = clamped;
        slowTimer_ = duration;
    } else {
        // 不叠加：取更强（更小）的减速；同等或更弱时只续时长
        if (clamped < slowFactor_) slowFactor_ = clamped;
        slowTimer_ = std::max(slowTimer_, duration);
    }
}

void Enemy::ApplyStun(float duration) {
    if (!alive_ || duration <= 0.0f) return;
    stunTimer_ = std::max(stunTimer_, duration);
}

void Enemy::TakeDot(int damage) {
    if (!alive_) return;
    ApplyRawDamage(damage);
    aggro_ = true;
    provoked_ = true;
    if (!alive_) {
        hp_ = 0.0f;
        EnterState(EnemyState::Dead);
        return;
    }
    if (state_ == EnemyState::Patrol || state_ == EnemyState::Return) {
        aggroFlash_ = 0.5f;
        EnterState(EnemyState::Chase);
    }
}

void Enemy::Draw(bool showLevel) const {
    const float flash = std::clamp(hit_flash() / 0.12f, 0.0f, 1.0f);
    const bool dead = state_ == EnemyState::Dead;
    Vector2 p = pos_;
    float alpha = 1.0f;
    float squashY = 1.0f;
    if (dead) {
        const float k = std::clamp(stateTime_ / 0.9f, 0.0f, 1.0f);
        alpha = 1.0f - k * k;
        squashY = 0.6f;
        if (alpha <= 0.02f) return;
    } else if (state_ == EnemyState::Hurt) {
        p.x += std::sin(stateTime_ * 92.0f) * 2.2f;
    }
    const Vector2 f = NormalizeOr(facing_, Vector2{1.0f, 0.0f});
    const Vector2 r{-f.y, f.x};
    const float faceAng = std::atan2(f.y, f.x);

    // 攻击前摇预警扇形（起手阶段逐渐填满）
    if (state_ == EnemyState::Attack && stateTime_ < def_->attackHitTime) {
        const float k = std::clamp(stateTime_ / std::max(def_->attackHitTime, 0.001f), 0.0f, 1.0f);
        const float half = def_->attackArcDeg * 0.5f * (kPi / 180.0f);
        const Color warn = def_->redName ? Color{255, 90, 110, 255} : Color{255, 120, 100, 255};
        DrawArcLine(pos_, def_->attackRange, faceAng - half, faceAng + half, 2.0f, Alpha(warn, 0.22f + 0.35f * k));
        DrawArcLine(pos_, def_->attackRange - 4.0f, faceAng - half * k, faceAng + half * k, 6.0f,
                    Alpha(warn, 0.10f + 0.20f * k));
    }

    // 影子
    DrawEllipse(p.x, p.y + 9.0f, 12.0f, 5.0f * squashY, Alpha({0, 0, 0, 110}, alpha));

    // M4 控制状态：减速（脚底青色涟漪）/ 定身（头顶旋转光点）
    if (!dead) {
        if (slowed()) {
            const float k = 0.5f + 0.5f * std::sin(stateTime_ * 6.0f);
            DrawEllipse(p.x, p.y + 11.0f, 15.0f + 2.0f * k, 5.0f, Alpha({110, 210, 240, 255}, 0.30f));
            DrawEllipseLines(p.x, p.y + 11.0f, 15.0f + 2.0f * k, 5.0f, Alpha({150, 228, 250, 255}, 0.55f));
        }
        if (stunned()) {
            for (int i = 0; i < 3; ++i) {
                const float a = stateTime_ * 5.0f + static_cast<float>(i) * (2.0f * kPi / 3.0f);
                DrawCircle(p.x + std::cos(a) * 11.0f, p.y - 50.0f + std::sin(a) * 3.0f, 2.3f,
                           Alpha({255, 236, 140, 255}, 0.95f));
            }
        }
    }

    // 挥砍角度：起手抬起（负角）→ 命中后快速挥下（正角）
    float swing = 0.0f;
    if (state_ == EnemyState::Attack) {
        const float dur = std::max(def_->attackDuration, 0.001f);
        const float kh = def_->attackHitTime / dur;
        const float k = std::clamp(stateTime_ / dur, 0.0f, 1.0f);
        if (k < kh) swing = -1.25f * (k / std::max(kh, 0.001f));
        else swing = -1.25f + 2.75f * std::clamp((k - kh) / 0.30f, 0.0f, 1.0f);
    }

    if (def_->kind == EnemyKind::Imp) {
        // ---- 小妖学徒：墨紫小妖 + 尖耳 + 木棒 ----
        const Color body = Mix({80, 68, 108, 255}, kFlash, flash);
        const Color bodyHi = Mix({112, 98, 148, 255}, kFlash, flash);
        const Color wood = Mix({150, 114, 78, 255}, kFlash, flash);
        const Color woodTip = Mix({176, 138, 96, 255}, kFlash, flash);

        DrawEllipse(p.x, p.y + 2.0f, 9.5f, 8.5f * squashY, Alpha(body, alpha));
        DrawEllipse(p.x, p.y + 4.0f, 5.5f, 4.5f * squashY, Alpha(bodyHi, alpha));

        const Vector2 h{p.x + f.x * 3.0f, p.y + f.y * 3.0f - 4.0f};
        for (int s = -1; s <= 1; s += 2) {
            const float fs = static_cast<float>(s);
            const Vector2 baseA{h.x + r.x * fs * 3.0f, h.y + r.y * fs * 3.0f - 2.0f};
            const Vector2 baseB{h.x + r.x * fs * 8.0f, h.y + r.y * fs * 8.0f - 1.0f};
            const Vector2 tip{h.x + r.x * fs * 12.0f + f.x * 1.0f, h.y + r.y * fs * 12.0f + f.y * 1.0f - 9.0f};
            DrawFilledTriangle(baseA, baseB, tip, Alpha(body, alpha));
        }
        DrawCircle(h.x, h.y, 8.2f, Alpha(body, alpha));
        for (int s = -1; s <= 1; s += 2) {
            const float fs = static_cast<float>(s);
            const Vector2 eye{h.x + f.x * 2.8f + r.x * fs * 3.4f, h.y + f.y * 2.8f + r.y * fs * 3.4f};
            if (dead) {
                DrawLineEx(Vector2{eye.x - 2.4f, eye.y - 2.4f}, Vector2{eye.x + 2.4f, eye.y + 2.4f}, 1.6f,
                           Alpha({228, 220, 200, 255}, alpha));
                DrawLineEx(Vector2{eye.x - 2.4f, eye.y + 2.4f}, Vector2{eye.x + 2.4f, eye.y - 2.4f}, 1.6f,
                           Alpha({228, 220, 200, 255}, alpha));
            } else {
                DrawCircle(eye.x, eye.y, 2.7f, Alpha({255, 214, 110, 255}, alpha));
                DrawCircle(eye.x + f.x * 0.9f, eye.y + f.y * 0.9f, 1.15f, Alpha({46, 32, 22, 255}, alpha));
            }
        }
        if (!dead) {
            const float ang = faceAng + 0.55f + swing * 0.9f;
            const Vector2 hand{p.x + r.x * 8.0f + f.x * 2.0f, p.y + r.y * 8.0f + f.y * 2.0f};
            const Vector2 tip{hand.x + std::cos(ang) * 17.0f, hand.y + std::sin(ang) * 17.0f};
            DrawLineEx(hand, tip, 4.4f, Alpha(wood, alpha));
            DrawCircleV(tip, 4.4f, Alpha(woodTip, alpha));
        }
    } else if (def_->kind == EnemyKind::Wolf) {
        // ---- 狼：灰褐四足 + 尖耳 + 獠牙 ----
        const Color fur = Mix({98, 88, 78, 255}, kFlash, flash);
        const Color furHi = Mix({134, 122, 106, 255}, kFlash, flash);
        const Color eyeC = def_->redName ? kRedName : Color{255, 214, 110, 255};
        const Vector2 body{p.x - f.x * 3.0f, p.y + 1.0f};
        // 尾巴
        const Vector2 tail0{p.x - f.x * 12.0f, p.y + 2.0f};
        const Vector2 tail1{p.x - f.x * 21.0f + r.x * 4.0f, p.y - 3.0f + r.y * 4.0f};
        DrawLineEx(tail0, tail1, 3.6f, Alpha(fur, alpha));
        // 腿
        for (int s = -1; s <= 1; s += 2) {
            const float fs = static_cast<float>(s);
            DrawEllipse(p.x + f.x * 4.0f + r.x * fs * 5.0f, p.y + 7.0f * squashY, 2.6f, 3.6f * squashY,
                        Alpha(fur, alpha));
            DrawEllipse(p.x - f.x * 6.0f + r.x * fs * 5.0f, p.y + 7.0f * squashY, 2.6f, 3.6f * squashY,
                        Alpha(fur, alpha));
        }
        DrawEllipse(body.x, body.y, 13.0f, 8.6f * squashY, Alpha(fur, alpha));
        DrawEllipse(body.x - f.x * 2.0f, body.y - 2.0f, 8.0f, 4.6f * squashY, Alpha(furHi, alpha));
        const Vector2 h{p.x + f.x * 8.0f, p.y - 3.0f + f.y * 8.0f};
        for (int s = -1; s <= 1; s += 2) {
            const float fs = static_cast<float>(s);
            const Vector2 baseA{h.x + r.x * fs * 2.0f - f.x * 2.0f, h.y + r.y * fs * 2.0f - f.y * 2.0f - 2.0f};
            const Vector2 baseB{h.x + r.x * fs * 7.0f - f.x * 1.0f, h.y + r.y * fs * 7.0f - f.y * 1.0f - 1.0f};
            const Vector2 tip{h.x + r.x * fs * 6.0f - f.x * 4.0f, h.y + r.y * fs * 6.0f - f.y * 4.0f - 10.0f};
            DrawFilledTriangle(baseA, baseB, tip, Alpha(fur, alpha));
        }
        DrawCircle(h.x, h.y, 6.6f, Alpha(fur, alpha));
        // 吻部
        DrawCircle(h.x + f.x * 5.2f, h.y + f.y * 5.2f, 3.4f, Alpha(furHi, alpha));
        DrawCircle(h.x + f.x * 6.4f - f.x * 0.2f, h.y + f.y * 6.4f, 1.1f, Alpha({24, 20, 18, 255}, alpha));
        for (int s = -1; s <= 1; s += 2) {
            const float fs = static_cast<float>(s);
            const Vector2 eye{h.x + f.x * 2.2f + r.x * fs * 2.8f, h.y + f.y * 2.2f + r.y * fs * 2.8f};
            if (dead) {
                DrawLineEx(Vector2{eye.x - 2.0f, eye.y - 2.0f}, Vector2{eye.x + 2.0f, eye.y + 2.0f}, 1.4f,
                           Alpha({228, 220, 200, 255}, alpha));
                DrawLineEx(Vector2{eye.x - 2.0f, eye.y + 2.0f}, Vector2{eye.x + 2.0f, eye.y - 2.0f}, 1.4f,
                           Alpha({228, 220, 200, 255}, alpha));
            } else {
                DrawCircle(eye.x, eye.y, 1.6f, Alpha(eyeC, alpha));
                DrawCircle(eye.x + f.x * 0.6f, eye.y + f.y * 0.6f, 0.7f, Alpha({30, 22, 18, 255}, alpha));
            }
        }
        if (!dead && state_ == EnemyState::Attack && stateTime_ >= def_->attackHitTime) {
            // 咬合闪光
            DrawCircle(h.x + f.x * 9.0f, h.y + f.y * 9.0f, 3.2f, Alpha({255, 250, 230, 255}, 0.75f * alpha));
        }
    } else if (def_->kind == EnemyKind::Guard) {
        const HumanoidPalette pal{{48, 84, 128, 255}, {78, 118, 166, 255}, {236, 206, 172, 255},
                                  {86, 132, 178, 255}, {230, 236, 240, 255}, {120, 90, 56, 255}};
        DrawHumanoid(p, f, r, faceAng, swing, dead, alpha, flash, squashY, true, pal, 1, 0.0f);
    } else if (def_->kind == EnemyKind::Wanderer) {
        const HumanoidPalette pal{{70, 108, 82, 255}, {96, 138, 108, 255}, {236, 206, 172, 255},
                                  {198, 172, 110, 255}, {198, 190, 160, 255}, {128, 92, 56, 255}};
        DrawHumanoid(p, f, r, faceAng, swing, dead, alpha, flash, squashY, false, pal, 0, 1.0f);
    } else if (def_->kind == EnemyKind::RedChilian) {
        const HumanoidPalette pal{{112, 40, 46, 255}, {150, 62, 66, 255}, {236, 206, 172, 255},
                                  {230, 180, 70, 255}, {255, 230, 210, 255}, {60, 36, 32, 255}};
        DrawHumanoid(p, f, r, faceAng, swing, dead, alpha, flash, squashY, true, pal, 2, 0.0f);
    } else if (def_->kind == EnemyKind::RedGuizhen) {
        const HumanoidPalette pal{{78, 48, 92, 255}, {110, 72, 126, 255}, {236, 206, 172, 255},
                                  {190, 90, 230, 255}, {224, 214, 244, 255}, {48, 34, 54, 255}};
        DrawHumanoid(p, f, r, faceAng, swing, dead, alpha, flash, squashY, true, pal, 3, 0.0f);
    } else if (def_->kind == EnemyKind::Rabbit) {
        // ---- 野兔：奶油色小团 + 长耳 ----
        const Color fur = Mix({236, 226, 208, 255}, kFlash, flash);
        const Color furHi = Mix({255, 250, 240, 255}, kFlash, flash);
        const Color earIn = Mix({240, 170, 176, 255}, kFlash, flash);
        DrawEllipse(p.x - f.x * 1.0f, p.y + 1.0f, 8.5f, 6.8f * squashY, Alpha(fur, alpha));
        DrawCircleV({p.x - f.x * 9.5f, p.y - 1.0f}, 2.8f, Alpha(furHi, alpha));
        DrawCircleV({p.x + f.x * 5.5f, p.y - 3.5f + f.y * 5.5f}, 5.8f, Alpha(fur, alpha));
        for (int s = -1; s <= 1; s += 2) {
            const float fs = static_cast<float>(s);
            const Vector2 base{p.x + f.x * 5.0f + r.x * fs * 2.4f, p.y - 7.0f + f.y * 5.0f + r.y * fs * 2.4f};
            const Vector2 tip{p.x + f.x * 2.0f + r.x * fs * 4.6f, p.y - 18.0f + f.y * 2.0f + r.y * fs * 4.6f};
            DrawLineEx(base, tip, 3.6f, Alpha(fur, alpha));
            DrawLineEx(base, tip, 1.4f, Alpha(earIn, alpha));
        }
        const Vector2 eye{p.x + f.x * 7.4f + r.x * 2.6f, p.y - 5.0f + f.y * 7.4f + r.y * 2.6f};
        DrawCircleV(eye, 1.5f, Alpha(dead ? Color{120, 110, 100, 255} : Color{40, 32, 28, 255}, alpha));
        DrawCircleV({p.x + f.x * 10.4f, p.y - 2.6f + f.y * 10.4f}, 1.3f, Alpha(earIn, alpha));
    } else if (def_->kind == EnemyKind::Deer) {
        // ---- 林鹿：浅棕身体 + 鹿角 ----
        const Color fur = Mix({188, 148, 104, 255}, kFlash, flash);
        const Color furHi = Mix({224, 196, 152, 255}, kFlash, flash);
        const Color antler = Mix({244, 228, 190, 255}, kFlash, flash);
        for (int s = -1; s <= 1; s += 2) {
            const float fs = static_cast<float>(s);
            DrawLineEx({p.x + f.x * 5.0f + r.x * fs * 4.0f, p.y + 4.0f},
                       {p.x + f.x * 5.0f + r.x * fs * 4.0f, p.y + 11.0f * squashY}, 2.6f, Alpha(fur, alpha));
            DrawLineEx({p.x - f.x * 6.0f + r.x * fs * 4.0f, p.y + 4.0f},
                       {p.x - f.x * 6.0f + r.x * fs * 4.0f, p.y + 11.0f * squashY}, 2.6f, Alpha(fur, alpha));
        }
        DrawEllipse(p.x, p.y, 13.0f, 7.6f * squashY, Alpha(fur, alpha));
        DrawEllipse(p.x - f.x * 2.0f, p.y - 2.0f, 8.0f, 4.0f * squashY, Alpha(furHi, alpha));
        const Vector2 neck{p.x + f.x * 9.0f, p.y - 8.0f + f.y * 9.0f};
        const Vector2 head{p.x + f.x * 12.0f, p.y - 15.0f + f.y * 12.0f};
        DrawLineEx({p.x + f.x * 7.0f, p.y - 2.0f}, neck, 5.0f, Alpha(fur, alpha));
        DrawCircleV(head, 5.4f, Alpha(fur, alpha));
        DrawCircleV({head.x + f.x * 4.0f, head.y + f.y * 4.0f}, 2.4f, Alpha(furHi, alpha));
        for (int s = -1; s <= 1; s += 2) {
            const float fs = static_cast<float>(s);
            const Vector2 a0{head.x - f.x * 1.0f + r.x * fs * 2.0f, head.y - 4.0f + r.y * fs * 2.0f};
            const Vector2 a1{head.x - f.x * 3.0f + r.x * fs * 6.0f, head.y - 13.0f + r.y * fs * 6.0f};
            DrawLineEx(a0, a1, 1.8f, Alpha(antler, alpha));
            DrawLineEx(a1, Vector2{a1.x + f.x * 4.0f, a1.y - 3.0f}, 1.6f, Alpha(antler, alpha));
        }
        DrawCircleV({head.x + f.x * 1.2f + r.x * 2.2f, head.y + f.y * 1.2f + r.y * 2.2f}, 1.4f,
                    Alpha(dead ? Color{120, 104, 90, 255} : Color{36, 28, 24, 255}, alpha));
    } else if (def_->kind == EnemyKind::Boar) {
        // ---- 野猪：深棕壮实 + 獠牙 ----
        const Color fur = Mix({104, 78, 62, 255}, kFlash, flash);
        const Color furHi = Mix({146, 112, 86, 255}, kFlash, flash);
        const Color tusk = Mix({248, 240, 214, 255}, kFlash, flash);
        for (int s = -1; s <= 1; s += 2) {
            const float fs = static_cast<float>(s);
            DrawEllipse(p.x + f.x * 4.0f + r.x * fs * 6.0f, p.y + 8.0f * squashY, 3.2f, 4.0f * squashY,
                        Alpha(fur, alpha));
            DrawEllipse(p.x - f.x * 7.0f + r.x * fs * 6.0f, p.y + 8.0f * squashY, 3.2f, 4.0f * squashY,
                        Alpha(fur, alpha));
        }
        DrawLineEx({p.x - f.x * 14.0f, p.y}, {p.x - f.x * 19.0f + r.x * 3.0f, p.y - 2.0f}, 2.2f, Alpha(fur, alpha));
        DrawEllipse(p.x - f.x * 1.0f, p.y + 1.0f, 15.0f, 9.6f * squashY, Alpha(fur, alpha));
        DrawEllipse(p.x - f.x * 3.0f, p.y - 2.0f, 9.0f, 5.0f * squashY, Alpha(furHi, alpha));
        const Vector2 h{p.x + f.x * 11.0f, p.y - 3.0f + f.y * 11.0f};
        DrawCircleV(h, 7.2f, Alpha(fur, alpha));
        DrawEllipse(h.x + f.x * 6.0f, h.y + f.y * 6.0f, 4.2f, 3.6f, Alpha(furHi, alpha));
        DrawCircleV({h.x + f.x * 8.0f, h.y + f.y * 8.0f}, 1.2f, Alpha({30, 22, 18, 255}, alpha));
        for (int s = -1; s <= 1; s += 2) {
            const float fs = static_cast<float>(s);
            DrawLineEx({h.x + f.x * 4.0f + r.x * fs * 3.6f, h.y + f.y * 4.0f + r.y * fs * 3.6f},
                       {h.x + f.x * 9.0f + r.x * fs * 5.4f, h.y + f.y * 9.0f + r.y * fs * 5.4f - 2.0f}, 2.0f,
                       Alpha(tusk, alpha));
        }
        const Vector2 eye{h.x + f.x * 2.6f + r.x * 3.4f, h.y - 2.4f + f.y * 2.6f + r.y * 3.4f};
        DrawCircleV(eye, 1.7f, Alpha(dead ? Color{120, 100, 90, 255} : Color{255, 150, 90, 255}, alpha));
    } else if (def_->kind == EnemyKind::RuinGuard) {
        // ---- 遗迹守卫：青灰石甲 + 长柄大刀 ----
        const HumanoidPalette pal{{64, 92, 96, 255}, {92, 126, 128, 255}, {206, 214, 204, 255},
                                  {150, 230, 214, 255}, {198, 220, 216, 255}, {70, 92, 96, 255}};
        DrawHumanoid(p, f, r, faceAng, swing, dead, alpha, flash, squashY, true, pal, 2, 0.0f);
    } else if (def_->kind == EnemyKind::Chixiao) {
        // ---- 赤霄：暗红披风 + 长柄大刀 ----
        const HumanoidPalette pal{{122, 44, 40, 255}, {164, 66, 56, 255}, {236, 206, 172, 255},
                                  {255, 190, 90, 255}, {240, 232, 220, 255}, {64, 40, 32, 255}};
        DrawHumanoid(p, f, r, faceAng, swing, dead, alpha, flash, squashY, true, pal, 2, 0.0f);
    } else if (def_->kind == EnemyKind::Mobai) {
        // ---- 墨白：深紫披风 + 法杖 ----
        const HumanoidPalette pal{{52, 48, 96, 255}, {82, 76, 138, 255}, {236, 206, 172, 255},
                                  {170, 140, 255, 255}, {224, 220, 250, 255}, {44, 36, 64, 255}};
        DrawHumanoid(p, f, r, faceAng, swing, dead, alpha, flash, squashY, true, pal, 0, 0.0f);
    } else if (def_->kind == EnemyKind::Qinglan) {
        // ---- 青岚：青绿兜帽 + 双针 ----
        const HumanoidPalette pal{{44, 92, 70, 255}, {70, 130, 100, 255}, {236, 206, 172, 255},
                                  {198, 236, 150, 255}, {220, 236, 220, 255}, {50, 66, 52, 255}};
        DrawHumanoid(p, f, r, faceAng, swing, dead, alpha, flash, squashY, true, pal, 3, 0.0f);
    } else if (def_->kind == EnemyKind::Juntian) {
        // ---- 钧天（Boss）：金色灵光 + 白袍 + 长剑 ----
        if (!dead) {
            const float pulse = 0.5f + 0.5f * std::sin(stateTime_ * 4.0f + faceAng);
            DrawEllipse(p.x, p.y + 6.0f, 24.0f + 3.0f * pulse, 10.0f + 1.5f * pulse,
                        Alpha({255, 190, 90, 255}, 0.16f));
            DrawEllipseLines(p.x, p.y + 6.0f, 24.0f + 3.0f * pulse, 10.0f + 1.5f * pulse,
                             Alpha({255, 214, 130, 255}, 0.55f));
        }
        const HumanoidPalette pal{{214, 204, 188, 255}, {244, 236, 220, 255}, {236, 206, 172, 255},
                                  {255, 196, 96, 255}, {255, 240, 200, 255}, {128, 96, 52, 255}};
        DrawHumanoid(p, f, r, faceAng, swing, dead, alpha, flash, squashY, false, pal, 1, 0.0f);
    } else if (def_->kind == EnemyKind::RiftPatrol) {
        // ---- 历练玩家：灰紫披风 + 长剑 ----
        const HumanoidPalette pal{{72, 66, 92, 255}, {102, 94, 128, 255}, {236, 206, 172, 255},
                                  {150, 170, 220, 255}, {228, 230, 240, 255}, {70, 58, 48, 255}};
        DrawHumanoid(p, f, r, faceAng, swing, dead, alpha, flash, squashY, false, pal, 1, 0.0f);
    } else {
        // ---- 抢怪的玩家：深蓝披风 + 红围巾 + 铁剑 ----
        const HumanoidPalette pal{{52, 70, 92, 255}, {80, 102, 130, 255}, {236, 206, 172, 255},
                                  {202, 86, 72, 255}, {214, 220, 226, 255}, {92, 70, 52, 255}};
        DrawHumanoid(p, f, r, faceAng, swing, dead, alpha, flash, squashY, true, pal, 1, 0.0f);
    }

    // 血条（受伤或进入战斗后显示；联群狼显示共享池比例）
    if (!dead && (hp_ < stats_.maxHp - 0.01f || state_ != EnemyState::Patrol || pack_linked())) {
        const float bw = 34.0f;
        const float bh = 4.0f;
        const float bx = p.x - bw * 0.5f;
        const float by = p.y - 46.0f;
        DrawRectangleRec(Rectangle{bx - 1.0f, by - 1.0f, bw + 2.0f, bh + 2.0f}, Alpha({0, 0, 0, 170}, alpha));
        DrawRectangleRec(Rectangle{bx, by, bw * hp_bar_ratio(), bh}, Alpha({236, 96, 84, 255}, alpha));
    }

    // 名字 + 等级（M8：仅有「等级之眼」时可见等级；红名玩家名字为红色）+ 仇恨提示
    if (alpha > 0.05f) {
        const Font ui = Fonts::Instance().ui();
        const std::string label = showLevel ? (name_ + " Lv" + std::to_string(level_)) : name_;
        const float w = MeasureTextF(ui, label, 14.0f, 0.5f);
        const Color nameCol = def_->redName ? kRedName : kIvory;
        DrawTextF(ui, label, p.x - w * 0.5f, p.y - 35.0f, 14.0f, 0.5f, Alpha(nameCol, 0.80f * alpha));
        if (aggroFlash_ > 0.0f && !dead) {
            const float a = std::clamp(aggroFlash_ / 0.25f, 0.0f, 1.0f) * alpha;
            const float w2 = MeasureTextF(ui, "!", 24.0f, 1.0f);
            DrawTextF(ui, "!", p.x - w2 * 0.5f, p.y - 74.0f - (0.7f - aggroFlash_) * 14.0f, 24.0f, 1.0f,
                      Alpha({255, 196, 84, 255}, a));
        }
    }
}

void Enemy::DrawDebug() const {
    const Font ui = Fonts::Instance().ui();
    const Color orange{255, 176, 86, 255};
    const Color red{255, 110, 100, 255};

    DrawCircleLinesV(spawn_, patrolRadius_, Fade(orange, 0.22f));
    DrawCircleLinesV(spawn_, def_->leashRange, Fade(orange, 0.15f));
    if (state_ != EnemyState::Dead) {
        DrawCircleLinesV(pos_, def_->aggroRange, Fade(orange, 0.24f));
        DrawCircleLinesV(pos_, def_->attackTrigger, Fade(red, 0.32f));
    }
    DrawCircleLinesV(pos_, radius_, Fade(orange, 0.95f));
    DrawCircleV(pos_, 1.5f, {255, 226, 190, 255});

    std::string s = std::string(EnemyStateName(state_)) + TextFormat(" %.0f/%.0f", hp_bar_value(), hp_bar_max());
    if (stunned()) s += TextFormat(" 定身%.1fs", stunTimer_);
    else if (slowed()) s += TextFormat(" 减速%.0f%%", (1.0f - slowFactor_) * 100.0f);
    const float w = MeasureTextF(ui, s, 13.0f, 0.5f);
    DrawTextF(ui, s, pos_.x - w * 0.5f, pos_.y + 17.0f, 13.0f, 0.5f, Fade({255, 214, 150, 255}, 0.95f));
}

}  // namespace zszm