#pragma once

#include <string_view>

#include "entity/Entity.h"

namespace zszm {

class TileMap;
class Player;

// 队友：小白（治疗）/ 阿根（控场）/ 山新（远程）（DESIGN §4.8，M4-4）
enum class CompanionKind { Xiaobai, Agen, Shanxin };
// 队友指令（Q 循环）：跟随 → 进攻 → 待命（M4-5）
enum class TeamCommand { Follow, Attack, Hold };
enum class CompanionState { Alive, Downed };

std::string_view TeamCommandName(TeamCommand c);  // 跟随 / 进攻 / 待命（界面文本）
std::string_view TeamCommandId(TeamCommand c);    // follow / attack / hold（日志 / 诊断）
TeamCommand NextTeamCommand(TeamCommand c);       // 跟随 → 进攻 → 待命 → 跟随

// 队友定义（数值取自 DESIGN §4.8）
struct CompanionDef {
    CompanionKind kind;
    const char* id;         // "xiaobai" / "agen" / "shanxin"
    std::string_view name;  // 小白 / 阿根 / 山新
    std::string_view role;  // 治疗 / 控场 / 远程
    float baseHp;           // maxHp = baseHp + hpPerLevel × Lv
    float hpPerLevel;
    float baseAtk;          // atk   = baseAtk + atkPerLevel × Lv
    float atkPerLevel;
    float baseDef;          // def   = baseDef + defPerLevel × (Lv − 1)
    float defPerLevel;
    float speed;
    float radius;
    float attackRange;      // 普攻距离（小白 260 / 阿根 70 / 山新 300）
    float attackCooldown;   // 普攻间隔（0.8 / 1.4 / 0.7）
    float skillCooldown;    // 技能冷却（12 / 10 / 8）
    float skillRange;       // 治愈半径 240 / 缚藤 320 / 投掷 260
    float skillMult;        // 治愈 0 / 缚藤 1.5×ATK / 投掷 1.8×ATK
    float skillArea;        // 投掷爆炸半径 120
    float skillStun;        // 缚藤定身 1.5s
    float skillHealRatio;   // 治愈 15% 目标最大 HP
    bool ranged;
};

const CompanionDef& CompanionDefOf(CompanionKind kind);
inline constexpr int kCompanionCount = 3;

inline constexpr float kAllyFollowBack = 48.0f;         // 跟随：玩家身后 48px
inline constexpr float kAllySeekRange = 320.0f;         // 进攻：索敌半径 320px
inline constexpr float kAllyLeashFromPlayer = 560.0f;   // 进攻：离玩家过远放弃目标回去跟随
inline constexpr float kAllyDownReviveTime = 5.0f;      // 倒地 5s 后自动起身
inline constexpr float kAllyReviveHpRatio = 0.30f;      // 起身血量 30% 最大 HP
inline constexpr float kAllyReviveAssistRange = 56.0f;  // 玩家靠近到 56px 内可扶起
inline constexpr float kAllyReviveAssistSpeed = 4.0f;   // 扶起：倒地倒计时 ×4 速

// 队友实体：等级跟随玩家；可被敌人挥击波及而倒地；倒地后自动 / 被玩家靠近扶起
class Companion final : public Entity {
public:
    void Init(CompanionKind kind, Vector2 pos);
    void SyncLevel(int level);  // 队友等级跟随玩家等级（升级回复新增 HP 上限；不降级回复）
    // 移动与计时：有移动目标则朝其行走（带碰撞与追赶加速）；倒地时倒计时并起身。
    // 返回 true 表示本帧起身；*outByPlayer 标记是否因玩家靠近（56px 内）扶起。
    bool Update(const TileMap& map, const Player& player, Vector2 moveTarget, bool hasMoveTarget, float dt,
                bool* outByPlayer = nullptr);
    bool TakeHit(int damage, Vector2 fromDir, float knockbackPx);  // 倒地 / 无敌时返回 false
    void ForceDown();                                              // 调试：直接倒地
    void WarpTo(Vector2 pos);                                      // 随玩家传送（调试 F2 传送点切换）
    void Heal(float amount);                                       // 回复 HP（≤ 上限）
    void FaceToward(Vector2 target) {
        facing_ = NormalizeOr(Vector2{target.x - pos_.x, target.y - pos_.y}, facing_);
    }
    void StartBasicCooldown() { basicCd_ = def_->attackCooldown; }
    void StartSkillCooldown() { skillCd_ = def_->skillCooldown; }
    bool BasicReady() const { return basicCd_ <= 0.0f; }
    bool SkillReady() const { return skillCd_ <= 0.0f; }
    float basic_cooldown() const { return basicCd_; }
    float skill_cooldown() const { return skillCd_; }
    float down_timer() const { return downTimer_; }
    bool Downed() const { return state_ == CompanionState::Downed; }
    const CompanionDef& def() const { return *def_; }
    CompanionKind kind() const { return def_->kind; }

    void Draw() const;       // 世界坐标（BeginMode2D 内）
    void DrawDebug() const;  // 调试覆盖层

private:
    void EnterDowned();

    const CompanionDef* def_ = nullptr;
    CompanionState state_ = CompanionState::Alive;
    float downTimer_ = 0.0f;
    bool moving_ = false;    // M6：本帧是否在行走（精灵帧选择用）
    float animTime_ = 0.0f;  // M6：行走动画累计时间
    float basicCd_ = 0.0f;
    float skillCd_ = 0.0f;
};

}  // namespace zszm