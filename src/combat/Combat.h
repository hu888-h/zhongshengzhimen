#pragma once

#include <random>

#include "raylib.h"

namespace zszm {

// 基础战斗属性（DESIGN §4.1）
struct Stats {
    float maxHp = 100.0f;
    float atk = 10.0f;
    float def = 0.0f;
    float speed = 200.0f;
    float critChance = 0.05f;
    float critMult = 1.5f;
};

// 通用战斗常量（DESIGN §4.1）
inline constexpr float kHurtStun = 0.18f;      // 受击硬直
inline constexpr float kHurtInvuln = 0.30f;    // 受击后无敌
inline constexpr float kHitStopHit = 0.04f;    // 顿帧：命中
inline constexpr float kHitStopKill = 0.08f;   // 顿帧：击杀
inline constexpr float kShakeHit = 2.0f;       // 震屏：命中
inline constexpr float kShakeKill = 5.0f;      // 震屏：击杀
inline constexpr float kDefConstant = 50.0f;   // 减伤率 = DEF / (DEF + 50)

// 爪击三段（DESIGN §4.5；knockback 为击退距离 px，一段/二段做小幅推开）
struct ClawStage {
    float mult;
    float range;
    float arcDeg;
    float hitTime;    // 起手 → 命中帧
    float duration;   // 整段动作时长（= 冷却）
    float knockback;  // 击退距离（px）
};
inline constexpr ClawStage kClawStages[3] = {
    {1.0f, 64.0f, 110.0f, 0.06f, 0.30f, 18.0f},  // 一段
    {1.0f, 64.0f, 110.0f, 0.06f, 0.28f, 24.0f},  // 二段
    {1.5f, 64.0f, 110.0f, 0.08f, 0.45f, 90.0f},  // 三段：1.5 倍 + 击退 90px
};
inline constexpr float kComboWindow = 1.0f;      // 两段之间 1.0s 内按 J 续接
inline constexpr float kAttackMoveScale = 0.3f;  // 攻击动作期间移速 ×0.3

// 闪避（DESIGN §4.5）
inline constexpr float kDodgeDuration = 0.22f;
inline constexpr float kDodgeSpeed = 520.0f;
inline constexpr float kDodgeInvuln = 0.25f;
inline constexpr float kDodgeCooldown = 0.9f;
inline constexpr float kDodgeMoveScale = 1.0f;

// ---- M4 灵力与技能（DESIGN §4.1 / §4.5） ----
inline constexpr float kMpRegenIdle = 4.0f;         // 平时灵力回复 /s
inline constexpr float kMpRegenOutOfCombat = 8.0f;  // 脱战（3s 未受击 / 未造成伤害）灵力回复 /s
inline constexpr float kOutOfCombatDelay = 3.0f;    // 脱战判定时间
inline constexpr float kMpKillRestore = 10.0f;      // 击杀回复灵力
inline constexpr float kHpRegenOutOfCombatPct = 0.015f;  // M7：脱战后每秒回复最大生命 1.5%（Boss 战持续接敌时不触发）

inline constexpr float kTeleportMpCost = 18.0f;      // 传送灵力（妖族「灵力亲和」×0.85 = 15.3）
inline constexpr float kTeleportCooldown = 4.0f;     // 传送冷却（Lv5 起 3.2s，见 Progression）
inline constexpr float kTeleportRange = 160.0f;      // 瞬移距离
inline constexpr float kTeleportInvuln = 0.20f;      // 落地无敌
inline constexpr float kTeleportBackStep = 8.0f;     // 落点受阻时的回退搜索步长
inline constexpr float kTeleportMinBackstep = 24.0f; // 回退搜索的最小距离（小于此距离视为无有效落点）

inline constexpr float kDomainMpCost = 40.0f;        // 领域灵力（妖族 ×0.85 = 34）
inline constexpr float kDomainCooldown = 18.0f;      // 领域冷却
inline constexpr float kDomainRadius = 180.0f;       // 基础半径（Lv15 起 216，见 Progression）
inline constexpr float kDomainDuration = 5.0f;       // 基础持续（Lv8 起 6s，见 Progression）
inline constexpr float kDomainTickInterval = 0.5f;   // 伤害间隔
inline constexpr float kDomainTickMult = 0.3f;       // 每跳 0.3×ATK（0.6×ATK/s）
inline constexpr float kDomainSlow = 0.6f;           // 领域内敌人移速 ×0.6（−40%）
inline constexpr float kDomainSelfReduce = 0.30f;    // 领域内小黑减伤 30%

// 伤害公式：最终伤害 = max(1, floor(基础伤害 × 倍率 × 暴击倍率 × (1 − DEF/(DEF+50))))
// 暴击判定消耗一次 rng（固定种子保证冒烟可复现）；outCrit 可为空
int ComputeDamage(float atk, float multiplier, float critChance, float critMult, float targetDef,
                  std::mt19937& rng, bool* outCrit = nullptr);

// 扇形攻击判定：目标圆（圆心 target、半径 targetRadius）是否与
// 以 origin 为顶点、facing 为中线的 range 半径 / arcDeg 度扇形相交（目标贴身必中）
bool InAttackArc(Vector2 origin, Vector2 facing, Vector2 target, float targetRadius, float range,
                 float arcDeg);

// 单位向量（零向量返回 fallback）
Vector2 NormalizeOr(Vector2 v, Vector2 fallback = Vector2{1.0f, 0.0f});

// 两点距离
float Dist(Vector2 a, Vector2 b);

}  // namespace zszm