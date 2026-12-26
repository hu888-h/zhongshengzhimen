#include "entity/Player.h"

#include <algorithm>
#include <cmath>

#include "combat/Combat.h"
#include "core/Assets.h"
#include "core/Fonts.h"
#include "entity/Entity.h"
#include "world/Collision.h"
#include "world/TileMap.h"

namespace zszm {

namespace {

constexpr float kPi = 3.14159265358979323846f;
constexpr Color kIvory = {244, 240, 223, 255};
constexpr Color kAccent = {124, 245, 196, 255};
constexpr Color kFur = {14, 22, 20, 255};
constexpr Color kFurHi = {30, 48, 42, 255};
constexpr Color kShadow = {0, 0, 0, 90};
constexpr Color kFlash = {255, 236, 228, 255};
constexpr float kClawRangePreview = 64.0f;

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

// M4 传送落点：先试正前方 160px（可穿障碍）；若落点被阻挡则沿反方向以 8px 步长回退，
// 找最接近原落点的可站立点（最近不低于 24px）；都不可用返回 false（传送失败，不扣灵力不进冷却）
bool FindTeleportLanding(const TileMap& map, Vector2 from, Vector2 facing, float radius, Vector2& out,
                         int& outBacktrack) {
    const Vector2 dir = NormalizeOr(facing, Vector2{1.0f, 0.0f});
    const Vector2 target{from.x + dir.x * kTeleportRange, from.y + dir.y * kTeleportRange};
    if (!map.IsCircleBlocked(target.x, target.y, radius)) {
        out = target;
        outBacktrack = 0;
        return true;
    }
    for (float d = kTeleportRange - kTeleportBackStep; d >= kTeleportMinBackstep - 1.0e-3f; d -= kTeleportBackStep) {
        const Vector2 cand{from.x + dir.x * d, from.y + dir.y * d};
        if (!map.IsCircleBlocked(cand.x, cand.y, radius)) {
            out = cand;
            outBacktrack = static_cast<int>(kTeleportRange - d + 0.5f);
            return true;
        }
    }
    return false;
}

}  // namespace

std::string_view PlayerStateName(PlayerState s) {
    switch (s) {
        case PlayerState::Idle: return actor_text::kStateIdle;
        case PlayerState::Run: return actor_text::kStateRun;
        case PlayerState::Attack: return actor_text::kStateAttack;
        case PlayerState::Dodge: return actor_text::kStateDodge;
        case PlayerState::Hurt: return actor_text::kStateHurt;
        case PlayerState::Dead: return actor_text::kStateDead;
    }
    return actor_text::kStateIdle;
}

std::string_view PlayerStateId(PlayerState s) {
    switch (s) {
        case PlayerState::Idle: return "Idle";
        case PlayerState::Run: return "Run";
        case PlayerState::Attack: return "Attack";
        case PlayerState::Dodge: return "Dodge";
        case PlayerState::Hurt: return "Hurt";
        case PlayerState::Dead: return "Dead";
    }
    return "Idle";
}

Player::Player() = default;

void Player::ApplyStats(int lvl) {
    stats_ = StatsForLevel(race_, lvl, &maxMp_);
    stats_.atk += equipAtk_;
    stats_.def += equipDef_;
    stats_.speed += equipSpeed_;
}

void Player::SetEquipBonus(float atk, float def, float speed) {
    equipAtk_ = std::max(0.0f, atk);
    equipDef_ = std::max(0.0f, def);
    equipSpeed_ = std::max(0.0f, speed);
    ApplyStats(level_);
    if (IsAlive()) hp_ = std::min(hp_, stats_.maxHp);
    mp_ = std::min(mp_, maxMp_);
}

void Player::Reset(const TileMap& map, Vector2 pos, Race race) {
    (void)map;
    race_ = race;
    xpPool_ = 0;
    redName_ = 0.0f;
    equipAtk_ = 0.0f;
    equipDef_ = 0.0f;
    equipSpeed_ = 0.0f;
    ApplyStats(1);
    mp_ = maxMp_;
    InitEntity("小黑", 1, stats_, 10.0f, pos);
    hp_ = stats_.maxHp;
    facing_ = Vector2{1.0f, 0.0f};
    state_ = PlayerState::Idle;
    stateTime_ = 0.0f;
    moving_ = false;
    moveBlocked_ = false;
    attackStage_ = 0;
    attackHitDone_ = false;
    attackHitPending_ = false;
    attackBuffered_ = false;
    comboStage_ = 0;
    comboWindow_ = 0.0f;
    dodgeCooldown_ = 0.0f;
    dodgeDir_ = Vector2{1.0f, 0.0f};
    hurtTimer_ = 0.0f;
    events_ = 0;
    // M4 技能状态
    teleportCooldown_ = 0.0f;
    domainCooldown_ = 0.0f;
    domainActive_ = false;
    domainTime_ = 0.0f;
    domainRadius_ = kDomainRadius;
    outOfCombat_ = 0.0f;
    teleportBacktrack_ = 0;
    teleportFrom_ = pos;
    teleportTo_ = pos;
    anim_.Play("idle", 1.6f, 4, true);
}

float Player::Heal(float amount) {
    if (!IsAlive() || amount <= 0.0f) return 0.0f;
    const float before = hp_;
    hp_ = std::min(stats_.maxHp, hp_ + amount);
    return hp_ - before;
}

float Player::RestoreMp(float amount) {
    if (!IsAlive() || amount <= 0.0f) return 0.0f;
    const float before = mp_;
    mp_ = std::min(maxMp_, mp_ + amount);
    return mp_ - before;
}

int Player::AddXp(int amount) {
    if (amount <= 0) return 0;
    const int oldLevel = level_;
    const float oldMaxHp = stats_.maxHp;
    const float oldMaxMp = maxMp_;
    const int cap = CumulativeXp(kMaxLevel);
    xpPool_ = std::min(cap, xpPool_ + amount);
    const int newLevel = LevelForXp(xpPool_);
    if (newLevel == oldLevel) return 0;
    level_ = newLevel;
    ApplyStats(newLevel);
    // 升级回复新增的 HP / 灵力上限部分
    if (IsAlive()) {
        hp_ = std::min(stats_.maxHp, hp_ + std::max(0.0f, stats_.maxHp - oldMaxHp));
        mp_ = std::min(maxMp_, mp_ + std::max(0.0f, maxMp_ - oldMaxMp));
    }
    return newLevel - oldLevel;
}

void Player::SetRace(Race race) {
    race_ = race;
    xpPool_ = 0;
    level_ = 1;
    ApplyStats(1);
    if (IsAlive()) hp_ = stats_.maxHp;
    mp_ = maxMp_;
    if (!race_def().canRedName) redName_ = 0.0f;
    // 打断当前动作，回到待机（属性变化后重新来）
    state_ = PlayerState::Idle;
    stateTime_ = 0.0f;
    attackStage_ = 0;
    attackHitDone_ = false;
    attackHitPending_ = false;
    attackBuffered_ = false;
    comboStage_ = 0;
    comboWindow_ = 0.0f;
    // M4 技能状态
    teleportCooldown_ = 0.0f;
    domainCooldown_ = 0.0f;
    domainActive_ = false;
    domainTime_ = 0.0f;
    domainRadius_ = kDomainRadius;
    outOfCombat_ = 0.0f;
    teleportBacktrack_ = 0;
    anim_.Play("idle", 1.6f, 4, true);
}

void Player::RestoreProgress(int xpPool) {
    xpPool_ = std::clamp(xpPool, 0, CumulativeXp(kMaxLevel));
    level_ = LevelForXp(xpPool_);
    redName_ = 0.0f;
    ApplyStats(level_);
    if (IsAlive()) hp_ = stats_.maxHp;
    mp_ = maxMp_;
    state_ = PlayerState::Idle;
    stateTime_ = 0.0f;
    attackStage_ = 0;
    attackHitDone_ = false;
    attackHitPending_ = false;
    attackBuffered_ = false;
    comboStage_ = 0;
    comboWindow_ = 0.0f;
    teleportCooldown_ = 0.0f;
    domainCooldown_ = 0.0f;
    domainActive_ = false;
    domainTime_ = 0.0f;
    domainRadius_ = kDomainRadius;
    outOfCombat_ = 0.0f;
    teleportBacktrack_ = 0;
    events_ = 0;
    anim_.Play("idle", 1.6f, 4, true);
}

bool Player::BecomeRedName() {
    if (!race_def().canRedName) return false;
    redName_ = kRedNameDuration;
    return true;
}

void Player::EnterState(PlayerState s) {
    state_ = s;
    stateTime_ = 0.0f;
}

bool Player::ConsumeAttackHit() {
    if (!attackHitPending_) return false;
    attackHitPending_ = false;
    return true;
}

bool Player::ConsumeEvent(PlayerEvent ev) {
    const unsigned bit = 1u << static_cast<unsigned>(ev);
    if ((events_ & bit) == 0u) return false;
    events_ &= ~bit;
    return true;
}

void Player::StartAttack(int stage, Vector2 axis) {
    attackStage_ = std::clamp(stage, 1, 3);
    attackHitDone_ = false;
    attackHitPending_ = false;
    attackBuffered_ = false;
    comboWindow_ = 0.0f;
    const Vector2 dir = NormalizeOr(axis, Vector2{0.0f, 0.0f});
    if (dir.x != 0.0f || dir.y != 0.0f) facing_ = dir;
    EnterState(PlayerState::Attack);
    const ClawStage& def = kClawStages[attackStage_ - 1];
    anim_.Play(attackStage_ == 1 ? "attack1" : (attackStage_ == 2 ? "attack2" : "attack3"), def.duration, 3, false);
    MarkEvent(PlayerEvent::AttackStart);
}

void Player::FinishAttack() {
    if (attackStage_ >= 3) {
        comboStage_ = 0;
        comboWindow_ = 0.0f;
    } else {
        comboStage_ = attackStage_;
        comboWindow_ = kComboWindow;
    }
    attackStage_ = 0;
}

void Player::StartDodge(Vector2 axis) {
    const Vector2 dir = NormalizeOr(axis, Vector2{0.0f, 0.0f});
    dodgeDir_ = (dir.x != 0.0f || dir.y != 0.0f) ? dir : facing_;
    facing_ = dodgeDir_;
    dodgeCooldown_ = kDodgeCooldown;
    GrantInvuln(kDodgeInvuln);
    comboStage_ = 0;
    comboWindow_ = 0.0f;
    attackStage_ = 0;
    attackBuffered_ = false;
    attackHitPending_ = false;
    attackHitDone_ = true;
    EnterState(PlayerState::Dodge);
    anim_.Play("dodge", kDodgeDuration, 2, false);
    MarkEvent(PlayerEvent::Dodge);
}

void Player::Update(const TileMap& map, const InputMap& input, float dt) {
    TickTimers(dt);
    stateTime_ += dt;
    anim_.Update(dt);
    if (dodgeCooldown_ > 0.0f) dodgeCooldown_ = std::max(0.0f, dodgeCooldown_ - dt);
    if (redName_ > 0.0f) {
        redName_ -= dt;
        if (redName_ <= 0.0f) {
            redName_ = 0.0f;
            MarkEvent(PlayerEvent::RedNameEnd);
        }
    }
    if (comboWindow_ > 0.0f) {
        comboWindow_ -= dt;
        if (comboWindow_ <= 0.0f) {
            comboWindow_ = 0.0f;
            comboStage_ = 0;
        }
    }

    // ---- M4 技能计时 / 灵力回复 / 领域持续 ----
    if (teleportCooldown_ > 0.0f) teleportCooldown_ = std::max(0.0f, teleportCooldown_ - dt);
    if (domainCooldown_ > 0.0f) domainCooldown_ = std::max(0.0f, domainCooldown_ - dt);
    if (outOfCombat_ > 0.0f) outOfCombat_ = std::max(0.0f, outOfCombat_ - dt);
    if (state_ != PlayerState::Dead) {
        const float rate = outOfCombat_ <= 0.0f ? kMpRegenOutOfCombat : kMpRegenIdle;
        mp_ = std::min(maxMp_, mp_ + rate * dt);
        // M7-2：脱战缓慢回复气血（3s 未造成 / 受到伤害后每秒回复最大生命 1.5%）
        if (outOfCombat_ <= 0.0f && hp_ < stats_.maxHp) {
            hp_ = std::min(stats_.maxHp, hp_ + stats_.maxHp * kHpRegenOutOfCombatPct * dt);
        }
    }
    if (domainActive_) {
        domainTime_ -= dt;
        if (domainTime_ <= 0.0f) {
            domainTime_ = 0.0f;
            domainActive_ = false;
            MarkEvent(PlayerEvent::DomainEnd);
        }
    }

    const Vector2 axis = input.MoveAxis();
    const bool attackPressed = input.Pressed(Action::Attack);
    const bool dodgePressed = input.Pressed(Action::Dodge);
    const bool teleportPressed = input.Pressed(Action::Teleport);
    const bool domainPressed = input.Pressed(Action::Domain);
    moving_ = false;
    bool blocked = false;

    // 领域（L）：任意存活状态可展开，不打断当前动作
    if (domainPressed && state_ != PlayerState::Dead && !domainActive_ && domainCooldown_ <= 0.0f) {
        const float cost = domain_cost();
        if (mp_ + 1.0e-4f < cost) {
            MarkEvent(PlayerEvent::DomainNoMp);
        } else {
            mp_ = std::max(0.0f, mp_ - cost);
            domainActive_ = true;
            domainTime_ = DomainDurationFor(level_);
            domainRadius_ = DomainRadiusFor(level_);
            domainCooldown_ = kDomainCooldown;
            MarkEvent(PlayerEvent::DomainStart);
        }
    }

    switch (state_) {
        case PlayerState::Idle:
        case PlayerState::Run: {
            // 传送（K）：面向方向瞬移 160px（可穿障碍）；受阻回退，失败不扣灵力不进冷却
            if (teleportPressed && teleportCooldown_ <= 0.0f) {
                const float cost = teleport_cost();
                if (mp_ + 1.0e-4f < cost) {
                    MarkEvent(PlayerEvent::TeleportNoMp);
                } else {
                    Vector2 land{};
                    int backtrack = 0;
                    if (FindTeleportLanding(map, pos_, facing_, radius_, land, backtrack)) {
                        teleportFrom_ = pos_;
                        teleportTo_ = land;
                        teleportBacktrack_ = backtrack;
                        pos_ = land;
                        knockVel_ = Vector2{0.0f, 0.0f};
                        mp_ = std::max(0.0f, mp_ - cost);
                        teleportCooldown_ = TeleportCooldownFor(level_);
                        GrantInvuln(kTeleportInvuln);
                        comboStage_ = 0;
                        comboWindow_ = 0.0f;
                        attackStage_ = 0;
                        attackBuffered_ = false;
                        attackHitPending_ = false;
                        attackHitDone_ = true;
                        moving_ = false;
                        EnterState(PlayerState::Idle);
                        anim_.Play("idle", 1.6f, 4, true);
                        MarkEvent(PlayerEvent::Teleport);
                        break;
                    }
                    MarkEvent(PlayerEvent::TeleportBlocked);
                }
            }
            if (dodgePressed && dodgeCooldown_ <= 0.0f) {
                StartDodge(axis);
                break;
            }
            if (attackPressed) {
                const bool chain = comboWindow_ > 0.0f && comboStage_ >= 1 && comboStage_ < 3;
                StartAttack(chain ? comboStage_ + 1 : 1, axis);
                break;
            }
            if (axis.x != 0.0f || axis.y != 0.0f) {
                facing_ = axis;
                const float step = stats_.speed * dt;
                pos_ = MoveCircle(map, pos_, Vector2{axis.x * step, axis.y * step}, radius_, blocked);
                moving_ = true;
                if (state_ != PlayerState::Run) {
                    EnterState(PlayerState::Run);
                    anim_.Play("run", 0.42f, 4, true);
                }
            } else if (state_ == PlayerState::Run) {
                EnterState(PlayerState::Idle);
                anim_.Play("idle", 1.6f, 4, true);
            }
            break;
        }
        case PlayerState::Attack: {
            const ClawStage& def = kClawStages[attackStage_ - 1];
            if (dodgePressed && dodgeCooldown_ <= 0.0f) {  // 闪避可取消攻击
                StartDodge(axis);
                break;
            }
            if (attackPressed && stateTime_ >= def.duration * 0.30f) attackBuffered_ = true;
            if (axis.x != 0.0f || axis.y != 0.0f) {
                const float step = stats_.speed * kAttackMoveScale * dt;
                pos_ = MoveCircle(map, pos_, Vector2{axis.x * step, axis.y * step}, radius_, blocked);
                moving_ = true;
            }
            if (!attackHitDone_ && stateTime_ >= def.hitTime) {
                attackHitDone_ = true;
                attackHitPending_ = true;
            }
            if (stateTime_ >= def.duration) {
                FinishAttack();
                if (attackBuffered_ && comboStage_ >= 1 && comboStage_ < 3) {
                    StartAttack(comboStage_ + 1, axis);
                } else {
                    EnterState(PlayerState::Idle);
                    anim_.Play("idle", 1.6f, 4, true);
                }
            }
            break;
        }
        case PlayerState::Dodge: {
            const float step = kDodgeSpeed * dt;
            pos_ = MoveCircle(map, pos_, Vector2{dodgeDir_.x * step, dodgeDir_.y * step}, radius_, blocked);
            if (blocked) MarkEvent(PlayerEvent::DodgeBlocked);
            if (blocked || stateTime_ >= kDodgeDuration) {  // 撞障碍即停
                EnterState(PlayerState::Idle);
                anim_.Play("idle", 1.6f, 4, true);
            }
            break;
        }
        case PlayerState::Hurt: {
            if (stateTime_ >= hurtTimer_) {
                EnterState(PlayerState::Idle);
                anim_.Play("idle", 1.6f, 4, true);
            }
            break;
        }
        case PlayerState::Dead:
            break;
    }

    moveBlocked_ = blocked;
    UpdateKnockback(map, dt);
}

bool Player::TakeHit(int damage, Vector2 fromDir, float knockbackPx) {
    if (!alive_ || state_ == PlayerState::Dead) return false;
    if (invuln_ > 0.0f) return false;

    ApplyRawDamage(damage);
    outOfCombat_ = kOutOfCombatDelay;  // M4：受击重置脱战计时（灵力回复降为平时速率）
    comboStage_ = 0;
    comboWindow_ = 0.0f;
    attackStage_ = 0;
    attackBuffered_ = false;
    attackHitPending_ = false;
    attackHitDone_ = true;
    moving_ = false;
    moveBlocked_ = false;

    if (!alive_) {
        hp_ = 0.0f;
        domainActive_ = false;  // 死亡时领域消散
        domainTime_ = 0.0f;
        EnterState(PlayerState::Dead);
        anim_.Play("dead", 1.0f, 1, false);
        MarkEvent(PlayerEvent::Dead);
    } else {
        hurtTimer_ = kHurtStun * race_def().hurtStunMult;  // 兽族「兽躯」硬直 −30%
        GrantInvuln(kHurtInvuln);
        EnterState(PlayerState::Hurt);
        anim_.Play("hurt", hurtTimer_, 1, false);
        MarkEvent(PlayerEvent::Hurt);
    }
    ApplyKnockback(fromDir, knockbackPx);
    return true;
}

void Player::Draw() const {
    // M6-4：优先绘制美术精灵帧（assets/art/hero_xiaohei.png：4 行朝向 × 9 列[待机0-1/行走2-5/攻击6-8]）
    if (const Texture2D atlas = Assets::Instance().FindTexture("art.hero_xiaohei"); atlas.id != 0) {
        float alpha = 1.0f;
        Vector2 dp = pos_;
        if (state_ == PlayerState::Hurt) {
            alpha = 0.62f + 0.38f * std::fabs(std::sin(stateTime_ * 38.0f));
            dp.x += std::sin(stateTime_ * 95.0f) * 2.2f;
            dp.y += std::cos(stateTime_ * 70.0f) * 1.4f;
        }
        if (state_ == PlayerState::Dodge) {
            for (int i = 1; i <= 3; ++i) {
                const float fi = static_cast<float>(i);
                const Vector2 gp{dp.x - dodgeDir_.x * (fi * 15.0f), dp.y - dodgeDir_.y * (fi * 15.0f) + 1.0f};
                DrawEllipse(gp.x, gp.y, 11.0f, 8.5f, Alpha(kFur, 0.20f * (1.0f - fi * 0.24f)));
            }
        }
        if (state_ == PlayerState::Dead) {
            alpha = stateTime_ < 0.55f ? 1.0f : std::clamp(1.0f - (stateTime_ - 0.55f) / 0.45f, 0.0f, 1.0f);
            if (alpha <= 0.01f) return;
        }
        int row = 0;  // 0 下 / 1 左 / 2 右 / 3 上
        if (std::fabs(facing_.x) >= std::fabs(facing_.y)) row = facing_.x < 0.0f ? 1 : 2;
        else row = facing_.y < 0.0f ? 3 : 0;
        int col = static_cast<int>(stateTime_ * 2.0f) % 2;
        if (state_ == PlayerState::Run) col = 2 + static_cast<int>(anim_.Normalized() * 4.0f) % 4;
        else if (state_ == PlayerState::Attack) col = 6 + std::clamp(attackStage_ - 1, 0, 2);
        else if (state_ == PlayerState::Dodge) col = 3;
        else if (state_ == PlayerState::Hurt || state_ == PlayerState::Dead) col = 1;

        const float flash = std::clamp(hit_flash() / 0.12f, 0.0f, 1.0f);
        const unsigned char tintR = 255;
        const unsigned char tintG = static_cast<unsigned char>(255.0f - 120.0f * flash);
        const Color tint{tintR, tintG, tintG, static_cast<unsigned char>(255.0f * alpha)};
        const float scale = 1.15f;
        const float cell = 48.0f * scale;
        const Rectangle src{static_cast<float>(col * 48), static_cast<float>(row * 48), 48.0f, 48.0f};
        const Rectangle dst{dp.x - 24.0f * scale, dp.y + 9.0f - 42.0f * scale, cell, cell};
        const float rot = state_ == PlayerState::Dead ? 75.0f : 0.0f;
        const float bob = state_ == PlayerState::Idle ? std::sin(stateTime_ * 2.6f) * 1.0f : 0.0f;
        DrawTexturePro(atlas, src, Rectangle{dst.x, dst.y + bob, dst.width, dst.height},
                       Vector2{cell * 0.5f, cell * 0.5f}, rot, tint);

        if (alpha > 0.05f) {
            const Font ui = Fonts::Instance().ui();
            const Color nameCol = red_name() ? Color{255, 108, 98, 255} : kAccent;
            const float nameW = MeasureTextF(ui, name_, 16.0f, 0.5f);
            DrawTextF(ui, name_, dp.x - nameW * 0.5f, dp.y - 38.0f, 16.0f, 0.5f, Alpha(nameCol, 0.92f * alpha));
            if (red_name()) {
                const std::string tag = TextFormat("红名 %.0fs", red_name_left());
                const float tagW = MeasureTextF(ui, tag, 13.0f, 0.5f);
                DrawTextF(ui, tag, dp.x - tagW * 0.5f, dp.y - 56.0f, 13.0f, 0.5f, Alpha(nameCol, 0.95f * alpha));
            }
        }
        return;
    }

    float alpha = 1.0f;
    Vector2 p = pos_;
    const Vector2 f = facing_;
    const Vector2 r{-f.y, f.x};
    float squashX = 1.0f;
    float squashY = 1.0f;
    float bob = 0.0f;

    // 受击：无敌闪烁 + 抖动
    if (state_ == PlayerState::Hurt) {
        alpha = 0.62f + 0.38f * std::fabs(std::sin(stateTime_ * 38.0f));
        p.x += std::sin(stateTime_ * 95.0f) * 2.2f;
        p.y += std::cos(stateTime_ * 70.0f) * 1.4f;
    }
    // 闪避：压扁 + 残影
    if (state_ == PlayerState::Dodge) {
        squashX = 1.18f;
        squashY = 0.82f;
        for (int i = 1; i <= 3; ++i) {
            const float fi = static_cast<float>(i);
            const Vector2 gp{p.x - dodgeDir_.x * (fi * 15.0f), p.y - dodgeDir_.y * (fi * 15.0f) + 1.0f};
            const float a = 0.20f * (1.0f - fi * 0.24f);
            DrawEllipse(gp.x, gp.y, 11.0f, 8.5f, Alpha(kFur, a));
            DrawEllipse(gp.x, gp.y, 11.0f, 8.5f, Alpha(kAccent, a * 0.55f));
        }
    }
    // 攻击：向面向方向前冲（视觉位移）
    if (state_ == PlayerState::Attack && attackStage_ >= 1) {
        const ClawStage& def = kClawStages[attackStage_ - 1];
        const float k = std::clamp(stateTime_ / def.duration, 0.0f, 1.0f);
        const float peak = 0.10f;
        const float lunge = (k < peak) ? (k / peak) : (1.0f - (k - peak) / (1.0f - peak));
        const float dist = lunge * (attackStage_ >= 3 ? 13.0f : 9.0f);
        p.x += f.x * dist;
        p.y += f.y * dist;
    }
    // 奔跑：身体轻微起伏
    if (state_ == PlayerState::Run) {
        bob = std::sin(anim_.Normalized() * 2.0f * kPi * 2.0f) * 1.2f;
    }
    // 死亡：倒地压扁 + 后半段淡出
    if (state_ == PlayerState::Dead) {
        squashY = 0.55f;
        squashX = 1.12f;
        alpha = stateTime_ < 0.55f ? 1.0f : std::clamp(1.0f - (stateTime_ - 0.55f) / 0.45f, 0.0f, 1.0f);
        if (alpha <= 0.01f) return;
    }
    p.y += bob;

    const float flash = std::clamp(hit_flash() / 0.12f, 0.0f, 1.0f);
    const Color fur = Mix(kFur, kFlash, flash);
    const Color furHi = Mix(kFurHi, kFlash, flash);

    // 影子
    DrawEllipse(p.x, p.y + 9.0f, 13.0f * squashX, 5.5f * squashY, Alpha(kShadow, alpha));

    // 尾巴：二次贝塞尔曲线，随状态摆动
    float sway = std::sin(stateTime_ * 2.3f) * 1.5f;
    float swaySpeed = 0.0f;
    float tailLift = 0.0f;
    if (state_ == PlayerState::Run) {
        sway = std::sin(anim_.Normalized() * 2.0f * kPi * 2.0f) * 5.0f;
        swaySpeed = 0.0f;
    } else if (state_ == PlayerState::Attack) {
        sway = 7.0f;
        tailLift = -4.0f;
    } else if (state_ == PlayerState::Dodge) {
        sway = 0.0f;
    }
    (void)swaySpeed;
    const Vector2 t0{p.x - f.x * 8.0f, p.y - f.y * 8.0f + 2.0f};
    const Vector2 t1{p.x - f.x * 21.0f + r.x * (2.0f + sway * 0.3f),
                     p.y - f.y * 21.0f + r.y * (2.0f + sway * 0.3f) + 1.0f + tailLift};
    const Vector2 t2{p.x - f.x * 21.0f + r.x * (8.0f + sway),
                     p.y - f.y * 21.0f + r.y * (8.0f + sway) + 4.0f + tailLift};
    for (int i = 0; i <= 10; ++i) {
        const float k = static_cast<float>(i) / 10.0f;
        const float a = (1.0f - k) * (1.0f - k);
        const float b = 2.0f * (1.0f - k) * k;
        const float c = k * k;
        DrawCircle(a * t0.x + b * t1.x + c * t2.x, a * t0.y + b * t1.y + c * t2.y,
                   (3.8f - 2.0f * k) * squashY, Alpha(fur, alpha));
    }

    // 身体
    DrawEllipse(p.x, p.y + 1.0f, 11.5f * squashX, 9.5f * squashY, Alpha(fur, alpha));
    DrawEllipse(p.x - f.x * 3.0f - r.x * 2.5f, p.y - f.y * 3.0f - r.y * 2.5f - 2.0f,
                5.0f * squashX, 3.8f * squashY, Alpha(furHi, alpha));

    // 头（朝面向方向偏移；死亡时压低）
    const Vector2 h{p.x + f.x * 7.0f, p.y + f.y * 7.0f - 1.5f + (state_ == PlayerState::Dead ? 2.0f : 0.0f)};
    // 耳朵
    for (int s = -1; s <= 1; s += 2) {
        const float fs = static_cast<float>(s);
        const Vector2 baseA{h.x + r.x * fs * 3.0f - f.x * 1.0f, h.y + r.y * fs * 3.0f - f.y * 1.0f};
        const Vector2 baseB{h.x + r.x * fs * 7.5f + f.x * 1.5f, h.y + r.y * fs * 7.5f + f.y * 1.5f};
        const Vector2 tip{h.x + r.x * fs * 10.5f - f.x * 4.0f, h.y + r.y * fs * 10.5f - f.y * 4.0f - 2.0f};
        DrawFilledTriangle(baseA, baseB, tip, Alpha(fur, alpha));
    }
    DrawCircle(h.x, h.y, 9.4f, Alpha(fur, alpha));

    // 眼睛
    const Vector2 eMid{h.x + f.x * 4.2f, h.y + f.y * 4.2f};
    for (int s = -1; s <= 1; s += 2) {
        const float fs = static_cast<float>(s);
        const Vector2 eye{eMid.x + r.x * fs * 4.1f, eMid.y + r.y * fs * 4.1f};
        if (state_ == PlayerState::Dead) {
            // 死亡：X 眼
            DrawLineEx(Vector2{eye.x - 3.0f, eye.y - 3.0f}, Vector2{eye.x + 3.0f, eye.y + 3.0f}, 1.8f, Alpha(kIvory, alpha));
            DrawLineEx(Vector2{eye.x - 3.0f, eye.y + 3.0f}, Vector2{eye.x + 3.0f, eye.y - 3.0f}, 1.8f, Alpha(kIvory, alpha));
            continue;
        }
        // 攻击时眯眼（半睁）
        const float open = (state_ == PlayerState::Attack) ? 0.62f : ((state_ == PlayerState::Hurt) ? 0.5f : 1.0f);
        DrawCircle(eye.x, eye.y, 3.4f, Alpha(kIvory, alpha));
        DrawCircle(eye.x, eye.y - 3.4f * (1.0f - open), 3.4f, Alpha(fur, alpha));
        DrawCircle(eye.x + f.x * 1.2f, eye.y + f.y * 1.2f, 1.6f, Alpha(fur, alpha));
        DrawCircle(eye.x + f.x * 1.2f - r.x * fs * 0.9f, eye.y + f.y * 1.2f - r.y * fs * 0.9f, 0.6f, Alpha(kIvory, alpha));
    }

    // 名字（红名为红色，并在下方标出剩余秒数）
    if (alpha > 0.05f) {
        const Font ui = Fonts::Instance().ui();
        const Color nameCol = red_name() ? Color{255, 108, 98, 255} : kAccent;
        const float nameW = MeasureTextF(ui, name_, 16.0f, 0.5f);
        DrawTextF(ui, name_, p.x - nameW * 0.5f, p.y - 38.0f, 16.0f, 0.5f, Alpha(nameCol, 0.92f * alpha));
        if (red_name()) {
            const std::string tag = TextFormat("红名 %.0fs", red_name_left());
            const float tagW = MeasureTextF(ui, tag, 13.0f, 0.5f);
            DrawTextF(ui, tag, p.x - tagW * 0.5f, p.y - 56.0f, 13.0f, 0.5f, Alpha(nameCol, 0.95f * alpha));
        }
    }
}

void Player::DrawDebug() const {
    DrawCircleLinesV(pos_, radius_, Alpha(kAccent, 0.95f));
    DrawCircleV(pos_, 1.5f, kIvory);
    // 爪击范围参考圆（64px）
    DrawCircleLinesV(pos_, kClawRangePreview, Alpha(kAccent, 0.22f));
    // 朝向线
    DrawLineEx(pos_, Vector2{pos_.x + facing_.x * 30.0f, pos_.y + facing_.y * 30.0f}, 1.5f, Alpha(kAccent, 0.7f));
    // M4：传送落点参考（面向 160px）与领域半径参考
    const Vector2 f = NormalizeOr(facing_, Vector2{1.0f, 0.0f});
    const Vector2 tp{pos_.x + f.x * kTeleportRange, pos_.y + f.y * kTeleportRange};
    DrawCircleLinesV(tp, 8.0f, Alpha(kAccent, 0.55f));
    DrawLineEx(pos_, tp, 1.0f, Alpha(kAccent, 0.22f));
    DrawCircleLinesV(pos_, DomainRadiusFor(level_), Alpha(kAccent, 0.18f));
}

}  // namespace zszm