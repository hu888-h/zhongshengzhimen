#pragma once

#include <string_view>

#include "combat/Combat.h"

namespace zszm {

// 种族身份（DESIGN §4.6）：主线固定妖族·猫妖（小黑），自由模式可选；调试可切换
enum class Race { Human, Demon, Beast };  // 人族 / 妖族 / 兽族

struct RaceDef {
    Race race;
    const char* id;            // CLI / 日志 / JSON："human" "demon" "beast"
    std::string_view name;     // 中文名
    std::string_view passive;  // 被动名
    float baseHp;
    float baseMp;
    float baseAtk;
    float baseDef;
    float baseSpeed;
    float xpMult;         // 人族「学习力」1.10，其余 1.0
    float mpCostMult;     // 妖族「灵力亲和」0.85，其余 1.0
    float hurtStunMult;   // 兽族「兽躯」0.70，其余 1.0
    bool canRedName;      // 仅人族杀同族触发红名
};

const RaceDef& RaceDefOf(Race race);
std::string_view RaceName(Race race);
std::string_view RaceId(Race race);
bool RaceFromId(std::string_view id, Race& out);
Race NextRace(Race race);  // 调试切换顺序：妖族 → 人族 → 兽族 → 妖族

// ---- 经验曲线（DESIGN §4.3） ----
inline constexpr int kMaxLevel = 20;
inline constexpr float kKillXpFraction = 0.30f;   // 击杀玩家获得目标经验池 30%
inline constexpr float kHumanXpBonus = 1.10f;     // 人族学习力 +10%
inline constexpr float kRedNameDuration = 300.0f; // 红名持续 300 秒

// 升到下一级所需经验：need(L) = 10·L² + 30
int NeedXp(int level);
// 累计到达等级 L 所需经验池：C(L) = Σ need(k)（k = 1..L−1）
int CumulativeXp(int level);
// 由经验池推等级（1..20）
int LevelForXp(int xpPool);
// 当前等级内已积累经验 = pool − C(level)
int XpIntoLevel(int xpPool, int level);
// 击杀结算：floor(目标经验池 × 0.30)，人族再 ×1.1 向下取整；outBase 返回未乘种族加成的基础值
int XpForKill(int targetPool, Race killerRace, int* outBase = nullptr);

// 属性计算（DESIGN §4.2：HP+15 / 灵力+8 / 攻击+2.5 / 防御+1 / 移速+2 上限 260；Lv12 暴击 +5%）
Stats StatsForLevel(Race race, int level, float* outMaxMp = nullptr);
float MaxMpFor(Race race, int level);
float CritChanceFor(Race race, int level);

// 等级里程碑（M4 技能使用）：Lv5 传送冷却 −20%、Lv8 领域持续 +1s、Lv15 领域半径 +20%
float TeleportCooldownFor(int level);
float DomainDurationFor(int level);
float DomainRadiusFor(int level);

}  // namespace zszm