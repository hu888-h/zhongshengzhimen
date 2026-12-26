#pragma once

#include <algorithm>
#include <string_view>

#include "core/Input.h"
#include "entity/Animator.h"
#include "entity/Entity.h"
#include "system/Progression.h"

namespace zszm {

class TileMap;

// 玩家（小黑 · 妖族 · 猫妖 Lv1）状态机：待机 / 奔跑 / 攻击 / 闪避 / 受击 / 死亡（DESIGN §M2-2）
enum class PlayerState { Idle, Run, Attack, Dodge, Hurt, Dead };
enum class PlayerEvent {
    AttackStart, Dodge, Hurt, Dead, DodgeBlocked, RedNameEnd,
    Teleport, TeleportBlocked, TeleportNoMp,      // M4 传送（K）
    DomainStart, DomainEnd, DomainNoMp,           // M4 领域（L）
};

std::string_view PlayerStateName(PlayerState s);  // 中文状态名（调试面板）
std::string_view PlayerStateId(PlayerState s);    // ASCII 状态名（冒烟诊断）

class Player final : public Entity {
public:
    Player();
    // 回到出生点并重置全部状态（Lv1 出生属性由种族决定；默认妖族 小黑）
    void Reset(const TileMap& map, Vector2 pos, Race race = Race::Demon);
    void Update(const TileMap& map, const InputMap& input, float dt);
    // 受击入口：无敌（闪避 / 受击后）或已死亡时返回 false 且不生效
    bool TakeHit(int damage, Vector2 fromDir, float knockbackPx);

    // ---- M3 成长（DESIGN §4.2–4.4） ----
    // 增加经验池 → 自动升级（属性按曲线提升，升级时回复新增的 HP/灵力上限）；返回升级次数
    int AddXp(int amount);
    // 切换种族：等级回到 1、经验清零、HP/灵力回满，立即生效
    void SetRace(Race race);
    // M6 读档：按累计经验池恢复等级与属性，HP / 灵力回满、动作回到待机（保留种族与装备加成）
    void RestoreProgress(int xpPool);
    // 人族杀同族触发红名 300 秒（非人族返回 false 不生效）
    bool BecomeRedName();
    void ClearRedName() { redName_ = 0.0f; }
    Race race() const { return race_; }
    const RaceDef& race_def() const { return RaceDefOf(race_); }
    int xp_pool() const { return xpPool_; }
    int xp_into_level() const { return XpIntoLevel(xpPool_, level_); }
    int xp_need() const { return level_ >= kMaxLevel ? 0 : NeedXp(level_); }
    float mp() const { return mp_; }
    float max_mp() const { return maxMp_; }
    bool red_name() const { return redName_ > 0.0f; }
    float red_name_left() const { return redName_; }
    // 灵力消耗（妖族「灵力亲和」×0.85），M4 技能使用
    float MpCost(float base) const { return base * race_def().mpCostMult; }

    // ---- M4 灵力与技能（DESIGN §4.1 / §4.5） ----
    float Heal(float amount);                                    // 回复 HP（≤ 上限）；返回实际回复量
    float RestoreMp(float amount);                               // 回复灵力（≤ 上限）；返回实际回复量
    void NotifyCombatAction() { outOfCombat_ = kOutOfCombatDelay; }  // 造成 / 受到伤害 → 重置脱战计时
    float teleport_cost() const { return MpCost(kTeleportMpCost); }
    float domain_cost() const { return MpCost(kDomainMpCost); }
    float teleport_cooldown() const { return teleportCooldown_; }
    float domain_cooldown() const { return domainCooldown_; }
    bool domain_active() const { return domainActive_; }
    float domain_time_left() const { return std::max(0.0f, domainTime_); }
    float domain_radius() const { return domainRadius_; }
    float out_of_combat() const { return std::max(0.0f, outOfCombat_); }
    Vector2 last_teleport_from() const { return teleportFrom_; }
    Vector2 last_teleport_to() const { return teleportTo_; }
    int teleport_backtrack_px() const { return teleportBacktrack_; }  // 传送落点回退了多少 px（0 = 原落点）

    // 传送：立即改位置并清掉击退速度（调用方保证落点可用；死亡状态忽略）
    void TeleportTo(Vector2 pos) {
        if (!IsAlive()) return;
        pos_ = pos;
        knockVel_ = Vector2{0.0f, 0.0f};
    }

    // ---- M5 装备加成（铁爪 / 轻羽靴 / 护心镜；升级与换种族后自动重新叠加） ----
    void SetEquipBonus(float atk, float def, float speed);
    float equip_atk() const { return equipAtk_; }
    float equip_def() const { return equipDef_; }
    float equip_speed() const { return equipSpeed_; }

    PlayerState state() const { return state_; }
    float state_time() const { return stateTime_; }
    bool moving() const { return moving_; }
    bool move_blocked() const { return moveBlocked_; }
    int combo_stage() const { return comboStage_; }          // 最近完成的一段（0 无）
    bool ComboWindowActive() const { return comboWindow_ > 0.0f && comboStage_ > 0; }
    int attack_stage() const { return state_ == PlayerState::Attack ? attackStage_ : 0; }
    float dodge_cooldown() const { return dodgeCooldown_; }
    bool DeathFinished() const { return state_ == PlayerState::Dead && stateTime_ >= 1.0f; }

    // 攻击命中帧（每段一次）；WorldScene 消费后做扇形判定
    bool ConsumeAttackHit();
    bool ConsumeEvent(PlayerEvent ev);

    void Draw() const;       // 世界坐标（BeginMode2D 内）
    void DrawDebug() const;  // 调试覆盖层

private:
    void EnterState(PlayerState s);
    void StartAttack(int stage, Vector2 axis);
    void FinishAttack();
    void StartDodge(Vector2 axis);
    void MarkEvent(PlayerEvent ev) { events_ |= 1u << static_cast<unsigned>(ev); }
    void ApplyStats(int lvl);  // 按种族 / 等级重算基础属性并叠加装备加成

    PlayerState state_ = PlayerState::Idle;
    float stateTime_ = 0.0f;
    bool moving_ = false;
    bool moveBlocked_ = false;

    int attackStage_ = 0;
    bool attackHitDone_ = false;
    bool attackHitPending_ = false;
    bool attackBuffered_ = false;

    int comboStage_ = 0;      // 最近完成的段数（1..3）
    float comboWindow_ = 0.0f;

    float dodgeCooldown_ = 0.0f;
    Vector2 dodgeDir_{1.0f, 0.0f};

    float hurtTimer_ = 0.0f;
    unsigned events_ = 0;
    Animator anim_;

    // ---- M3 成长状态 ----
    Race race_ = Race::Demon;
    int xpPool_ = 0;        // 累计经验池（死亡清零）
    float mp_ = 70.0f;      // 当前灵力
    float maxMp_ = 70.0f;
    float redName_ = 0.0f;  // 红名剩余秒数（>0 即红名）

    // ---- M4 技能状态 ----
    float teleportCooldown_ = 0.0f;
    float domainCooldown_ = 0.0f;
    bool domainActive_ = false;
    float domainTime_ = 0.0f;
    float domainRadius_ = kDomainRadius;
    float outOfCombat_ = 0.0f;
    int teleportBacktrack_ = 0;
    Vector2 teleportFrom_{};
    Vector2 teleportTo_{};

    // ---- M5 装备加成 ----
    float equipAtk_ = 0.0f;
    float equipDef_ = 0.0f;
    float equipSpeed_ = 0.0f;
};

}  // namespace zszm