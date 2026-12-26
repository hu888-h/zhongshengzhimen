#pragma once

#include <string>
#include <string_view>

#include "combat/Combat.h"
#include "raylib.h"

namespace zszm {

class TileMap;

// 状态名 / 敌人名文本（调试面板显示用，同时并入正文字体码点表）
namespace actor_text {
inline constexpr std::string_view kStateIdle = "待机";
inline constexpr std::string_view kStateRun = "奔跑";
inline constexpr std::string_view kStateAttack = "攻击";
inline constexpr std::string_view kStateDodge = "闪避";
inline constexpr std::string_view kStateHurt = "受击";
inline constexpr std::string_view kStateDead = "死亡";
inline constexpr std::string_view kStatePatrol = "巡逻";
inline constexpr std::string_view kStateChase = "追击";
inline constexpr std::string_view kStateReturn = "返回";
inline constexpr std::string_view kEnemyImp = "小妖学徒";
inline constexpr std::string_view kEnemyBandit = "抢怪的玩家";
inline constexpr std::string_view kEnemyWolf = "狼";
inline constexpr std::string_view kEnemyGuard = "出生镇守卫";
inline constexpr std::string_view kEnemyWanderer = "踏青玩家";
inline constexpr std::string_view kEnemyChilian = "红名「赤练」";
inline constexpr std::string_view kEnemyGuizhen = "红名「鬼针」";
inline constexpr std::string_view kEnemyRabbit = "野兔";
inline constexpr std::string_view kEnemyDeer = "林鹿";
inline constexpr std::string_view kEnemyBoar = "野猪";
inline constexpr std::string_view kEnemyRuinGuard = "遗迹守卫";
inline constexpr std::string_view kEnemyChixiao = "围剿·赤霄";
inline constexpr std::string_view kEnemyMobai = "围剿·墨白";
inline constexpr std::string_view kEnemyQinglan = "围剿·青岚";
inline constexpr std::string_view kEnemyJuntian = "钧天";
inline constexpr std::string_view kEnemyRiftPatrol = "历练玩家";
inline constexpr std::string_view kRedNameTag = "红名";
}  // namespace actor_text

// 战斗实体基类：位置 / 朝向 / 圆形碰撞体 / 属性 / 生命 / 受击闪烁 / 无敌 / 击退
class Entity {
public:
    virtual ~Entity() = default;

    const std::string& name() const { return name_; }
    int level() const { return level_; }
    Vector2 pos() const { return pos_; }
    Vector2 facing() const { return facing_; }
    float radius() const { return radius_; }
    float hp() const { return hp_; }
    float max_hp() const { return stats_.maxHp; }
    float hp_ratio() const { return stats_.maxHp > 0.0f ? hp_ / stats_.maxHp : 0.0f; }
    bool IsAlive() const { return alive_; }
    bool IsInvulnerable() const { return invuln_ > 0.0f; }
    float hit_flash() const { return hitFlash_; }
    float invuln_left() const { return invuln_; }
    const Stats& stats() const { return stats_; }
    Vector2 knock_vel() const { return knockVel_; }

    // 外部（推挤等）位移：分轴碰撞，不改变朝向
    void Nudge(const TileMap& map, Vector2 delta);

protected:
    void InitEntity(std::string name, int level, const Stats& stats, float radius, Vector2 pos);
    // 击退：方向 × 距离（px），指数衰减速度，τ = 0.08s
    void ApplyKnockback(Vector2 dir, float distancePx);
    // 应用击退速度并衰减（分轴碰撞）
    void UpdateKnockback(const TileMap& map, float dt);
    // 计时器衰减：无敌 / 受击闪白
    void TickTimers(float dt);
    // 直接扣血并刷新受击闪白；alive_ = hp_ > 0
    int ApplyRawDamage(int damage);
    void GrantInvuln(float seconds) { invuln_ = std::max(invuln_, seconds); }

    std::string name_;
    int level_ = 1;
    Stats stats_{};
    Vector2 pos_{};
    Vector2 facing_{1.0f, 0.0f};
    float radius_ = 10.0f;
    float hp_ = 100.0f;
    bool alive_ = true;
    float invuln_ = 0.0f;
    float hitFlash_ = 0.0f;
    Vector2 knockVel_{};
};

}  // namespace zszm