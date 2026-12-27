#pragma once

#include <memory>
#include <random>
#include <string>
#include <string_view>

#include "entity/Animator.h"
#include "entity/Entity.h"
#include "system/Progression.h"

namespace zszm {

class TileMap;
class Player;

// 敌人 / 世界中「玩家」单位种类（M2：Imp、Bandit；M3 增 Wolf、Guard 与玩家 NPC；M5 增野外生物 / 遗迹 / 围剿 / Boss）
enum class EnemyKind {
    Imp, Bandit, Wolf, Guard, Wanderer, RedChilian, RedGuizhen,
    Rabbit, Deer, Boar, RuinGuard, Chixiao, Mobai, Qinglan, Juntian, RiftPatrol
};
// 敌人 AI 状态机：巡逻 → 索敌 → 追击 → 攻击 → 脱战返回（另有受击 / 死亡）
enum class EnemyState { Patrol, Chase, Attack, Hurt, Return, Dead };
enum class EnemyEvent { Aggro, Leash, AttackStart };
// 对玩家的敌意策略：Always 主动敌对 / Neutral 中立（受击或玩家红名才敌对）/ OnlyRed 仅对红名敌对（守卫）
enum class Hostility { Always, Neutral, OnlyRed };

std::string_view EnemyStateName(EnemyState s);  // 中文状态名（调试面板）
std::string_view EnemyStateId(EnemyState s);    // ASCII 状态名（冒烟诊断）

// 狼群共享血池（M3-7）：每只 60 HP，pool = 60 × 成员数；pool ≤ 0 瞬间全队同时死亡
struct WolfPackPool {
    std::string id;
    float hp = 0.0f;
    float maxHp = 0.0f;
    int memberCount = 0;
};

// 外部目标（M3：玩家 NPC 打怪 / 怪物反击 NPC / NPC 互殴时，覆盖默认目标「玩家」）
struct AiTarget {
    Vector2 pos{};
    float radius = 12.0f;
    bool alive = false;
};

// 敌人定义（数值取自 DESIGN §4.9 / §4.6）
struct EnemyDef {
    EnemyKind kind;
    const char* kindId;       // 地图 JSON 的 enemies[].kind / 日志 id
    std::string_view name;
    Race race;                // 种族（人族杀同族 → 红名）
    Hostility hostility;
    bool redName;             // NPC 自身为红名（赤练 / 鬼针）
    bool playerLike;          // 视为「玩家」单位（人族玩家 NPC / 抢怪玩家 / 守卫）
    int level;
    Stats stats;
    float radius;
    float aggroRange;         // 索敌半径（需视线）
    float leashRange;         // 脱战半径（离出生点）
    float attackTrigger;      // 中心距离 ≤ 此值进入攻击
    float attackRange;        // 攻击扇形半径
    float attackArcDeg;       // 攻击扇形角度
    float attackMult;         // 攻击倍率
    float attackHitTime;      // 起手 → 命中帧
    float attackDuration;     // 攻击动作时长
    float attackCooldown;     // 攻击后冷却
    float attackKnockback;    // 命中玩家后的击退距离（px）
    float patrolSpeedScale;   // 巡逻速度比例
    int xpPool;               // 目标经验池（DESIGN §4.9；守卫 0）
    int spiritMin;            // 击杀掉落灵石下限（0 = 不掉落）
    int spiritMax;            // 击杀掉落灵石上限
    float perWolfHp;          // 狼：共享池中每只贡献的 HP（60）
    bool skittish = false;    // M5：野兔 / 林鹿——不主动攻击，玩家靠近即逃跑
};

const EnemyDef* EnemyDefByKind(EnemyKind kind);
bool EnemyKindFromId(std::string_view id, EnemyKind& out);
bool EnemyDefsFromJson();  // M8：是否成功从 assets/data/enemies.json 加载数值表（失败回退内置 kDefs）
bool IsPlayerNpcKind(EnemyKind kind);  // 踏青玩家 / 红名赤练 / 红名鬼针

class Enemy final : public Entity {
public:
    void Init(EnemyKind kind, std::string id, Vector2 spawn, float patrolRadius, unsigned seed);
    void Update(const TileMap& map, const Player& player, float dt);
    // 受击入口（敌人无受击无敌；受击会打断起手、激起对玩家的仇恨并清除外部目标）
    void TakeHit(int damage, Vector2 fromDir, float knockbackPx);

    // ---- M4 控制效果（领域减速 / 藤鞭减速 / 缚藤定身）与持续伤害 ----
    void ApplySlow(float factor, float duration);  // factor < 1 减速（取更强效果，不叠加）
    void ApplyStun(float duration);                // 定身：冻结 AI 与动作计时（仍受击退）
    void TakeDot(int damage);                      // 领域持续伤害：不打断动作、不硬直，致死走正常死亡
    bool stunned() const { return stunTimer_ > 0.0f; }
    bool slowed() const { return slowTimer_ > 0.0f; }
    float slow_factor() const { return slowTimer_ > 0.0f ? slowFactor_ : 1.0f; }
    float stun_left() const { return stunTimer_; }

    // ---- M5：Boss 攻速倍率（狂暴 0.77）与演出冻结 ----
    void SetCooldownScale(float s) { cooldownScale_ = s > 0.05f ? s : 1.0f; }
    float cooldown_scale() const { return cooldownScale_; }
    void SetFrozen(bool f) { frozen_ = f; }
    bool frozen() const { return frozen_; }
    bool skittish() const { return def_->skittish; }

    // ---- M3-7 狼群共享血池 ----
    void SetPack(std::shared_ptr<WolfPackPool> pack);
    const std::shared_ptr<WolfPackPool>& pack() const { return pack_; }
    bool pack_linked() const;
    float per_wolf_hp() const { return def_->perWolfHp; }
    // 受共享池伤害：硬直 + 击退 + 仇恨（不掉个体 hp_）
    void PackBindHit(Vector2 fromDir, float knockbackPx);
    // 共享池清零：全队同时死亡
    void ForceDead();
    // 脱离共享池：携带 hpCarry 作为个体血量（≤ perWolfHp）
    void DetachPack(float hpCarry);
    float hp_bar_ratio() const;   // 血条比例（联群狼显示共享池比例）
    float hp_bar_value() const;   // 血条数值（联群狼显示共享池当前值）
    float hp_bar_max() const;
    void ForceAggro();            // 狼群传播仇恨 / NPC 被惹怒

    // ---- M3-6 交叉战斗（外部目标） ----
    void SetExternalTarget(const AiTarget& t) {
        extActive_ = true;
        extPos_ = t.pos;
        extRadius_ = t.radius;
        extAlive_ = t.alive;
    }
    void ClearExternalTarget() { extActive_ = false; extAlive_ = false; }
    bool external_target() const { return extActive_; }
    void SetAiTarget(std::string targetId) { aiTargetId_ = std::move(targetId); }
    void ClearAiTarget() { aiTargetId_.clear(); }
    const std::string& ai_target_id() const { return aiTargetId_; }

    // ---- M3-6 玩家 NPC 经验与升级（打怪 / 互殴获得 30% 经验） ----
    void AddNpcXp(int amount, int* outOldLevel, int* outNewLevel);

    bool ConsumeAttackHit();
    bool ConsumeEvent(EnemyEvent ev);

    const EnemyDef& def() const { return *def_; }
    EnemyKind kind() const { return def_->kind; }
    bool is_player_npc() const { return IsPlayerNpcKind(def_->kind); }
    bool is_wolf() const { return def_->kind == EnemyKind::Wolf; }
    Race race() const { return def_->race; }
    bool red_name_npc() const { return def_->redName; }
    int xp_pool() const { return def_->xpPool; }
    EnemyState state() const { return state_; }
    float state_time() const { return stateTime_; }
    const std::string& id() const { return id_; }
    Vector2 spawn_pos() const { return spawn_; }
    float aggro_range() const { return def_->aggroRange; }
    float leash_range() const { return def_->leashRange; }
    float attack_trigger() const { return def_->attackTrigger; }
    float attack_radius() const { return def_->attackRange; }
    float attack_arc() const { return def_->attackArcDeg; }
    float attack_mult() const { return def_->attackMult; }
    float attack_knockback() const { return def_->attackKnockback; }
    bool aggro() const { return aggro_; }
    bool provoked() const { return provoked_; }
    bool Removable() const { return state_ == EnemyState::Dead && stateTime_ >= 0.9f; }

    void Draw(bool showLevel = false) const;  // 世界坐标（BeginMode2D 内）；M8：showLevel=持有「等级之眼」时名牌追加 Lv
    void DrawDebug() const;  // 调试覆盖层

private:
    void EnterState(EnemyState s);  // 同时切换动画片段
    bool CanSeePlayer(const TileMap& map, const Player& player) const;
    bool PlayerHostileNow(const Player& player) const;  // 敌意策略是否允许对玩家起仇恨
    void PickPatrolTarget(const TileMap& map);
    void UpdateSkittish(const TileMap& map, const Player& player, float dt);  // 野兔 / 林鹿：受惊逃跑
    float Uniform();
    void MarkEvent(EnemyEvent ev) { events_ |= 1u << static_cast<unsigned>(ev); }

    const EnemyDef* def_ = nullptr;
    std::string id_;
    Vector2 spawn_{};
    float patrolRadius_ = 48.0f;
    EnemyState state_ = EnemyState::Patrol;
    float stateTime_ = 0.0f;
    bool aggro_ = false;       // 对玩家仇恨
    bool provoked_ = false;    // 被攻击过（中立 / 守卫受击反击）
    bool attackHitDone_ = false;
    bool attackHitPending_ = false;
    float attackCooldown_ = 0.0f;
    float hurtTimer_ = 0.0f;
    Vector2 patrolTarget_{};
    float waitTimer_ = 0.0f;
    float aggroFlash_ = 0.0f;
    unsigned events_ = 0;
    std::mt19937 rng_;
    Animator anim_;

    // 狼群共享池
    std::shared_ptr<WolfPackPool> pack_;

    // 外部目标（交叉战斗）
    std::string aiTargetId_;
    bool extActive_ = false;
    Vector2 extPos_{};
    float extRadius_ = 12.0f;
    bool extAlive_ = false;

    // 玩家 NPC 升级
    Stats baseStats_{};
    int baseLevel_ = 1;
    int npcXpInLevel_ = 0;

    // M4 控制效果
    float slowTimer_ = 0.0f;
    float slowFactor_ = 1.0f;
    float stunTimer_ = 0.0f;

    // M5
    float cooldownScale_ = 1.0f;
    bool frozen_ = false;
};

}  // namespace zszm