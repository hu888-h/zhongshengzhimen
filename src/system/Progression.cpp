#include "system/Progression.h"

#include <algorithm>
#include <cmath>

namespace zszm {

namespace {

// 种族表（DESIGN §4.6；三族共用同一每级成长，仅初始值与被动不同）
constexpr RaceDef kRaces[] = {
    {Race::Human, "human", "人族", "学习力", 100.0f, 60.0f, 12.0f, 3.0f, 210.0f, 1.10f, 1.0f, 1.0f, true},
    {Race::Demon, "demon", "妖族", "灵力亲和", 110.0f, 70.0f, 14.0f, 2.0f, 220.0f, 1.0f, 0.85f, 1.0f, false},
    {Race::Beast, "beast", "兽族", "兽躯", 130.0f, 45.0f, 13.0f, 4.0f, 235.0f, 1.0f, 1.0f, 0.70f, false},
};

constexpr float kPerLevelHp = 15.0f;
constexpr float kPerLevelMp = 8.0f;
constexpr float kPerLevelAtk = 2.5f;
constexpr float kPerLevelDef = 1.0f;
constexpr float kPerLevelSpeed = 2.0f;
constexpr float kSpeedCap = 260.0f;

}  // namespace

const RaceDef& RaceDefOf(Race race) {
    for (const RaceDef& r : kRaces) {
        if (r.race == race) return r;
    }
    return kRaces[1];
}

std::string_view RaceName(Race race) { return RaceDefOf(race).name; }
std::string_view RaceId(Race race) { return RaceDefOf(race).id; }

bool RaceFromId(std::string_view id, Race& out) {
    for (const RaceDef& r : kRaces) {
        if (id == r.id) {
            out = r.race;
            return true;
        }
    }
    return false;
}

Race NextRace(Race race) {
    switch (race) {
        case Race::Demon: return Race::Human;
        case Race::Human: return Race::Beast;
        case Race::Beast: return Race::Demon;
    }
    return Race::Demon;
}

int NeedXp(int level) {
    if (level < 1) level = 1;
    return 10 * level * level + 30;
}

int CumulativeXp(int level) {
    if (level <= 1) return 0;
    if (level > kMaxLevel) level = kMaxLevel;
    const int n = level - 1;
    return 10 * n * level * (2 * level - 1) / 6 + 30 * n;
}

int LevelForXp(int xpPool) {
    int lv = 1;
    for (int l = 2; l <= kMaxLevel; ++l) {
        if (xpPool >= CumulativeXp(l)) lv = l;
        else break;
    }
    return lv;
}

int XpIntoLevel(int xpPool, int level) {
    const int lv = std::clamp(level, 1, kMaxLevel);
    return std::max(0, xpPool - CumulativeXp(lv));
}

int XpForKill(int targetPool, Race killerRace, int* outBase) {
    if (targetPool <= 0) {
        if (outBase != nullptr) *outBase = 0;
        return 0;
    }
    // 30%：整数乘 3 除 10 即向下取整（110→33，230→69，1090→327）
    const int base = targetPool * 3 / 10;
    if (outBase != nullptr) *outBase = base;
    if (killerRace == Race::Human) return base * 11 / 10;
    return base;
}

float MaxMpFor(Race race, int level) {
    const RaceDef& d = RaceDefOf(race);
    const int t = std::clamp(level, 1, kMaxLevel) - 1;
    return d.baseMp + kPerLevelMp * static_cast<float>(t);
}

float CritChanceFor(Race race, int level) {
    (void)race;
    const int lv = std::clamp(level, 1, kMaxLevel);
    return lv >= 12 ? 0.10f : 0.05f;
}

Stats StatsForLevel(Race race, int level, float* outMaxMp) {
    const RaceDef& d = RaceDefOf(race);
    const int lv = std::clamp(level, 1, kMaxLevel);
    const float t = static_cast<float>(lv - 1);
    Stats s;
    s.maxHp = d.baseHp + kPerLevelHp * t;
    s.atk = d.baseAtk + kPerLevelAtk * t;
    s.def = d.baseDef + kPerLevelDef * t;
    s.speed = std::min(kSpeedCap, d.baseSpeed + kPerLevelSpeed * t);
    s.critChance = CritChanceFor(race, lv);
    s.critMult = 1.5f;
    if (outMaxMp != nullptr) *outMaxMp = MaxMpFor(race, lv);
    return s;
}

float TeleportCooldownFor(int level) { return level >= 5 ? 3.2f : 4.0f; }
float DomainDurationFor(int level) { return level >= 8 ? 6.0f : 5.0f; }
float DomainRadiusFor(int level) { return level >= 15 ? 216.0f : 180.0f; }

}  // namespace zszm