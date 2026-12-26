#include "entity/Companion.h"

#include <algorithm>
#include <cmath>
#include <string>

#include "combat/Combat.h"
#include "core/Assets.h"
#include "core/Fonts.h"
#include "entity/Player.h"
#include "world/Collision.h"
#include "world/TileMap.h"

namespace zszm {

namespace {

constexpr Color kIvory = {244, 240, 223, 255};
constexpr Color kHurt = {255, 104, 86, 255};
constexpr Color kFlash = {255, 240, 232, 255};
constexpr float kPiF = 3.14159265358979323846f;

Color Alpha(Color c, float a) { return Fade(c, std::clamp(a, 0.0f, 1.0f)); }

Color Mix(Color a, Color b, float t) {
    const float k = std::clamp(t, 0.0f, 1.0f);
    return Color{static_cast<unsigned char>(a.r + (b.r - a.r) * k),
                 static_cast<unsigned char>(a.g + (b.g - a.g) * k),
                 static_cast<unsigned char>(a.b + (b.b - a.b) * k),
                 static_cast<unsigned char>(a.a + (b.a - a.a) * k)};
}

// 队友定义表（DESIGN §4.8：小白 / 阿根 / 山新）
constexpr CompanionDef kDefs[kCompanionCount] = {
    // kind, id, name, role, baseHp, hpLv, baseAtk, atkLv, baseDef, defLv, speed, radius,
    // attackRange, atkCd, skillCd, skillRange, skillMult, skillArea, skillStun, healRatio, ranged
    {CompanionKind::Xiaobai, "xiaobai", "小白", "治疗", 70.0f, 10.0f, 9.0f, 1.5f, 3.0f, 1.0f, 212.0f, 10.0f,
     260.0f, 0.8f, 12.0f, 240.0f, 0.0f, 0.0f, 0.0f, 0.15f, true},
    {CompanionKind::Agen, "agen", "阿根", "控场", 100.0f, 14.0f, 11.0f, 2.0f, 4.0f, 1.0f, 202.0f, 10.0f,
     70.0f, 1.4f, 10.0f, 320.0f, 1.5f, 0.0f, 1.5f, 0.0f, false},
    {CompanionKind::Shanxin, "shanxin", "山新", "远程", 75.0f, 10.0f, 10.0f, 1.8f, 3.0f, 1.0f, 218.0f, 10.0f,
     300.0f, 0.7f, 8.0f, 260.0f, 1.8f, 120.0f, 0.0f, 0.0f, true},
};

Stats StatsFor(const CompanionDef& d, int level) {
    const float lv = static_cast<float>(std::max(1, level));
    Stats s;
    s.maxHp = d.baseHp + d.hpPerLevel * lv;    // 70 + 10×Lv 等
    s.atk = d.baseAtk + d.atkPerLevel * lv;    // 9 + 1.5×Lv 等
    s.def = d.baseDef + d.defPerLevel * (lv - 1.0f);
    s.speed = d.speed;
    s.critChance = 0.05f;
    s.critMult = 1.5f;
    return s;
}

struct AllyPalette {
    Color body;
    Color bodyHi;
    Color hair;
    Color skin;
    Color accent;
};

AllyPalette PaletteOf(CompanionKind kind) {
    switch (kind) {
        case CompanionKind::Xiaobai:
            return {{236, 226, 240, 255}, {255, 250, 255, 255}, {232, 240, 250, 255}, {252, 224, 204, 255},
                    {255, 150, 190, 255}};
        case CompanionKind::Agen:
            return {{74, 128, 92, 255}, {104, 160, 118, 255}, {44, 86, 64, 255}, {250, 224, 198, 255},
                    {168, 236, 150, 255}};
        case CompanionKind::Shanxin:
            return {{240, 174, 84, 255}, {255, 206, 120, 255}, {124, 84, 56, 255}, {252, 226, 204, 255},
                    {120, 190, 250, 255}};
    }
    return {{255, 255, 255, 255}, {255, 255, 255, 255}, {200, 200, 200, 255}, {250, 220, 200, 255},
            {255, 180, 120, 255}};
}

Color AllyColor(CompanionKind kind) {
    switch (kind) {
        case CompanionKind::Xiaobai: return Color{255, 170, 200, 255};
        case CompanionKind::Agen: return Color{140, 220, 150, 255};
        case CompanionKind::Shanxin: return Color{255, 184, 96, 255};
    }
    return kIvory;
}

}  // namespace

std::string_view TeamCommandName(TeamCommand c) {
    switch (c) {
        case TeamCommand::Follow: return "跟随";
        case TeamCommand::Attack: return "进攻";
        case TeamCommand::Hold: return "待命";
    }
    return "跟随";
}

std::string_view TeamCommandId(TeamCommand c) {
    switch (c) {
        case TeamCommand::Follow: return "follow";
        case TeamCommand::Attack: return "attack";
        case TeamCommand::Hold: return "hold";
    }
    return "follow";
}

TeamCommand NextTeamCommand(TeamCommand c) {
    switch (c) {
        case TeamCommand::Follow: return TeamCommand::Attack;
        case TeamCommand::Attack: return TeamCommand::Hold;
        case TeamCommand::Hold: return TeamCommand::Follow;
    }
    return TeamCommand::Follow;
}

const CompanionDef& CompanionDefOf(CompanionKind kind) {
    const int idx = std::clamp(static_cast<int>(kind), 0, kCompanionCount - 1);
    return kDefs[idx];
}

// ---- Companion ----

void Companion::Init(CompanionKind kind, Vector2 pos) {
    def_ = &CompanionDefOf(kind);
    state_ = CompanionState::Alive;
    downTimer_ = 0.0f;
    basicCd_ = 0.0f;
    skillCd_ = 0.0f;
    stats_ = StatsFor(*def_, 1);
    InitEntity(std::string(def_->name), 1, stats_, def_->radius, pos);
    hp_ = stats_.maxHp;
    facing_ = Vector2{1.0f, 0.0f};
    invuln_ = 0.0f;
}

void Companion::SyncLevel(int level) {
    const int lv = std::clamp(level, 1, kMaxLevel);
    if (lv == level_) return;
    const float oldMax = stats_.maxHp;
    level_ = lv;
    stats_ = StatsFor(*def_, lv);
    if (state_ == CompanionState::Alive) {
        hp_ = std::min(stats_.maxHp, hp_ + std::max(0.0f, stats_.maxHp - oldMax));
    }
}

void Companion::EnterDowned() {
    state_ = CompanionState::Downed;
    alive_ = false;
    hp_ = 0.0f;
    downTimer_ = kAllyDownReviveTime;
    invuln_ = 0.0f;
}

bool Companion::TakeHit(int damage, Vector2 fromDir, float knockbackPx) {
    if (state_ != CompanionState::Alive || !alive_) return false;
    if (invuln_ > 0.0f) return false;
    ApplyRawDamage(damage);
    if (!alive_) EnterDowned();
    ApplyKnockback(fromDir, knockbackPx);
    return true;
}

void Companion::ForceDown() {
    if (state_ != CompanionState::Alive) return;
    hitFlash_ = 0.12f;
    knockVel_ = Vector2{0.0f, 0.0f};
    EnterDowned();
}

void Companion::WarpTo(Vector2 pos) {
    pos_ = pos;
    knockVel_ = Vector2{0.0f, 0.0f};
}

void Companion::Heal(float amount) {
    if (state_ != CompanionState::Alive || !alive_ || amount <= 0.0f) return;
    hp_ = std::min(stats_.maxHp, hp_ + amount);
}

bool Companion::Update(const TileMap& map, const Player& player, Vector2 moveTarget, bool hasMoveTarget, float dt,
                       bool* outByPlayer) {
    TickTimers(dt);
    if (basicCd_ > 0.0f) basicCd_ = std::max(0.0f, basicCd_ - dt);
    if (skillCd_ > 0.0f) skillCd_ = std::max(0.0f, skillCd_ - dt);

    if (state_ == CompanionState::Downed) {
        moving_ = false;
        // 倒地：5s 自动起身（30% HP）；玩家在 56px 内靠近时倒计时 ×4（扶起）
        const bool assist = player.IsAlive() && Dist(pos_, player.pos()) <= kAllyReviveAssistRange;
        downTimer_ = std::max(0.0f, downTimer_ - dt * (assist ? kAllyReviveAssistSpeed : 1.0f));
        UpdateKnockback(map, dt);
        if (downTimer_ <= 0.0f) {
            state_ = CompanionState::Alive;
            alive_ = true;
            hp_ = std::max(1.0f, std::floor(stats_.maxHp * kAllyReviveHpRatio));
            GrantInvuln(1.0f);
            hitFlash_ = 0.12f;
            if (outByPlayer != nullptr) *outByPlayer = assist;
            return true;
        }
        return false;
    }

    animTime_ += dt;
    moving_ = false;
    if (hasMoveTarget) {
        // 直线可通行就直接朝目标走；被岩石 / 树木挡住时改走网格 BFS 的下一格路点绕行
        const Vector2 aim = NextPathWaypoint(map, pos_, moveTarget, radius_);
        const Vector2 to{aim.x - pos_.x, aim.y - pos_.y};
        const float d = std::sqrt(to.x * to.x + to.y * to.y);
        if (d > 2.0f) {
            moving_ = true;
            const Vector2 dir{to.x / d, to.y / d};
            facing_ = dir;
            float spd = stats_.speed;
            const float goalDist = Dist(pos_, moveTarget);
            if (goalDist > 150.0f) spd *= 1.35f;  // 距离拉开时加速追上
            const float step = std::min(d, spd * dt);
            bool blocked = false;
            pos_ = MoveCircle(map, pos_, Vector2{dir.x * step, dir.y * step}, radius_, blocked);
        }
    }
    UpdateKnockback(map, dt);
    return false;
}

void Companion::Draw() const {
    const bool down = state_ == CompanionState::Downed;
    const float flash = std::clamp(hit_flash() / 0.12f, 0.0f, 1.0f);
    const AllyPalette pal = PaletteOf(def_->kind);
    const Color allyCol = AllyColor(def_->kind);
    const Vector2 p = pos_;
    const Vector2 f = NormalizeOr(facing_, Vector2{1.0f, 0.0f});
    const Vector2 r{-f.y, f.x};
    const float alpha = down ? 0.78f : 1.0f;
    const float squashY = down ? 0.55f : 1.0f;

    // M6-4：优先绘制美术精灵帧（art.hero_<id>.png）；缺失时回退程序化绘制
    std::string_view artKey = "art.hero_xiaobai";
    if (def_->kind == CompanionKind::Agen) artKey = "art.hero_agen";
    else if (def_->kind == CompanionKind::Shanxin) artKey = "art.hero_shanxin";
    if (const Texture2D atlas = Assets::Instance().FindTexture(artKey); atlas.id != 0) {
        // 影子
        DrawEllipse(p.x, p.y + 9.0f, 12.0f, 5.0f * squashY, Alpha({0, 0, 0, 110}, 0.9f * alpha));
        if (down) {
            const float t = 5.0f - downTimer_;
            for (int i = 0; i < 3; ++i) {
                const float a = t * 4.0f + static_cast<float>(i) * (2.0f * kPiF / 3.0f);
                DrawCircle(p.x + std::cos(a) * 10.0f, p.y - 20.0f + std::sin(a) * 3.0f, 1.9f, Alpha(kHurt, 0.85f));
            }
        }
        int row = 0;
        if (std::fabs(f.x) >= std::fabs(f.y)) row = f.x < 0.0f ? 1 : 2;
        else row = f.y < 0.0f ? 3 : 0;
        int col;
        if (down) col = 1;
        else if (moving_) col = 2 + static_cast<int>(animTime_ * 7.0f) % 4;
        else col = static_cast<int>(animTime_ * 1.6f) % 2;
        const unsigned char tg = static_cast<unsigned char>(255.0f - 120.0f * flash);
        const Color tint{255, tg, tg, static_cast<unsigned char>(255.0f * alpha)};
        const float scale = 1.08f;
        const float cell = 48.0f * scale;
        const Rectangle src{static_cast<float>(col * 48), static_cast<float>(row * 48), 48.0f, 48.0f};
        const Rectangle dst{p.x - 24.0f * scale, p.y + 9.0f - 42.0f * scale, cell, cell};
        DrawTexturePro(atlas, src, dst, Vector2{cell * 0.5f, cell * 0.5f}, down ? 75.0f : 0.0f, tint);

        const Font ui = Fonts::Instance().ui();
        std::string label;
        if (down) {
            label = std::string(name_) + " 倒地 " + TextFormat("%.1fs", downTimer_);
        } else {
            label = std::string(name_) + " Lv" + std::to_string(level_);
        }
        const Color labelCol = down ? kHurt : kIvory;
        const float lw = MeasureTextF(ui, label, 13.0f, 0.5f);
        DrawTextF(ui, label, p.x - lw * 0.5f, p.y - 42.0f, 13.0f, 0.5f, Alpha(labelCol, 0.92f));
        const float bw = 34.0f;
        const float bh = 4.0f;
        const float bx = p.x - bw * 0.5f;
        const float by = p.y - 25.0f;
        DrawRectangleRec(Rectangle{bx - 1.0f, by - 1.0f, bw + 2.0f, bh + 2.0f}, Alpha({6, 20, 17, 200}, 0.85f));
        if (!down) {
            const float ratio = std::clamp(hp_ratio(), 0.0f, 1.0f);
            DrawRectangleRec(Rectangle{bx, by, bw * ratio, bh}, hp_ratio() < 0.3f ? kHurt : allyCol);
        }
        return;
    }

    auto mixFlash = [&](Color c) { return Mix(c, kFlash, flash); };
    auto fade = [&](Color c, float a) { return Alpha(c, a * alpha); };

    // 影子
    DrawEllipse(p.x, p.y + 9.0f, 12.0f, 5.0f * squashY, Alpha({0, 0, 0, 110}, 0.9f * alpha));
    // 倒地时头顶眩晕小圈
    if (down) {
        const float t = 5.0f - downTimer_;
        for (int i = 0; i < 3; ++i) {
            const float a = t * 4.0f + static_cast<float>(i) * (2.0f * kPiF / 3.0f);
            DrawCircle(p.x + std::cos(a) * 10.0f, p.y - 20.0f + std::sin(a) * 3.0f, 1.9f, Alpha(kHurt, 0.85f));
        }
    }

    // 身体（裙装 / 上衣）
    DrawEllipse(p.x, p.y + 1.5f * squashY, 9.6f, 8.4f * squashY, fade(mixFlash(pal.body), 1.0f));
    DrawEllipse(p.x - f.x * 2.6f, p.y - f.y * 2.6f - 2.2f * squashY, 5.0f, 4.0f * squashY,
                fade(mixFlash(pal.bodyHi), 1.0f));
    // 腰带 / 领巾
    DrawLineEx(Vector2{p.x - r.x * 7.2f - f.x * 1.0f, p.y - r.y * 7.2f - f.y * 1.0f + 3.0f},
               Vector2{p.x + r.x * 7.2f - f.x * 1.0f, p.y + r.y * 7.2f - f.y * 1.0f + 3.0f}, 2.0f,
               fade(mixFlash(pal.accent), 0.85f));

    // 头
    const Vector2 hd{p.x + f.x * 5.4f, p.y + f.y * 5.4f - 5.2f};
    DrawCircleV(hd, 8.2f, fade(mixFlash(pal.skin), 1.0f));
    // 头发（后脑）+ 脸
    DrawCircleV(Vector2{hd.x - f.x * 2.8f, hd.y - f.y * 2.8f}, 8.6f, fade(mixFlash(pal.hair), 1.0f));
    DrawCircleV(Vector2{hd.x + f.x * 3.0f, hd.y + f.y * 3.0f - 0.6f}, 5.5f, fade(mixFlash(pal.skin), 1.0f));

    // 发型特征
    if (def_->kind == CompanionKind::Xiaobai) {
        // 双马尾 + 粉色发带
        const float sway = down ? 0.0f : std::sin(level_ * 0.0f + p.x * 0.05f) * 1.2f;
        for (int s = -1; s <= 1; s += 2) {
            const float fs = static_cast<float>(s);
            const Vector2 tail{hd.x - f.x * 8.5f + r.x * fs * 7.8f, hd.y - f.y * 8.5f + r.y * fs * 7.8f + 1.0f};
            DrawCircleV(tail, 3.9f, fade(mixFlash(pal.hair), 1.0f));
            DrawCircleV(Vector2{tail.x - f.x * 3.0f + r.x * fs * 2.0f + sway, tail.y - f.y * 3.0f + r.y * fs * 2.0f + 2.6f},
                        2.8f, fade(mixFlash(pal.hair), 1.0f));
            DrawCircleV(Vector2{hd.x - f.x * 4.6f + r.x * fs * 6.6f, hd.y - f.y * 4.6f + r.y * fs * 6.6f}, 2.2f,
                        fade(mixFlash(pal.accent), 1.0f));
        }
    } else if (def_->kind == CompanionKind::Agen) {
        // 短发 + 头顶叶子
        DrawCircleV(Vector2{hd.x - f.x * 1.0f, hd.y - 8.2f}, 3.0f, fade(mixFlash(pal.accent), 1.0f));
        DrawLineEx(Vector2{hd.x - f.x * 1.0f, hd.y - 8.2f}, Vector2{hd.x - f.x * 1.0f + 4.0f, hd.y - 9.2f}, 1.4f,
                   fade(mixFlash(pal.hair), 0.9f));
    } else {
        // 山新：双丸子头 + 蓝色发绳
        for (int s = -1; s <= 1; s += 2) {
            const float fs = static_cast<float>(s);
            const Vector2 bun{hd.x + r.x * fs * 6.4f - f.x * 2.0f, hd.y + r.y * fs * 6.4f - f.y * 2.0f - 5.4f};
            DrawCircleV(bun, 3.9f, fade(mixFlash(pal.hair), 1.0f));
            DrawCircleV(Vector2{bun.x - f.x * 2.2f, bun.y - f.y * 2.2f - 2.4f}, 1.6f, fade(mixFlash(pal.accent), 1.0f));
        }
    }

    // 眼睛
    const Vector2 eMid{hd.x + f.x * 4.4f, hd.y + f.y * 4.4f};
    for (int s = -1; s <= 1; s += 2) {
        const float fs = static_cast<float>(s);
        const Vector2 eye{eMid.x + r.x * fs * 3.2f, eMid.y + r.y * fs * 3.2f};
        if (down) {
            DrawLineEx(Vector2{eye.x - 2.4f, eye.y - 2.4f}, Vector2{eye.x + 2.4f, eye.y + 2.4f}, 1.5f, fade(kIvory, 0.9f));
            DrawLineEx(Vector2{eye.x - 2.4f, eye.y + 2.4f}, Vector2{eye.x + 2.4f, eye.y - 2.4f}, 1.5f, fade(kIvory, 0.9f));
        } else {
            DrawCircleV(eye, 1.6f, fade(Color{30, 26, 24, 255}, 1.0f));
            DrawCircleV(Vector2{eye.x - 0.5f, eye.y - 0.5f}, 0.55f, fade(kIvory, 0.9f));
        }
    }

    // 名字 + 状态 / 血条（队伍常显）
    const Font ui = Fonts::Instance().ui();
    std::string label;
    if (down) {
        label = std::string(name_) + " 倒地 " + TextFormat("%.1fs", downTimer_);
    } else {
        label = std::string(name_) + " Lv" + std::to_string(level_);
    }
    const Color labelCol = down ? kHurt : kIvory;
    const float lw = MeasureTextF(ui, label, 13.0f, 0.5f);
    DrawTextF(ui, label, p.x - lw * 0.5f, p.y - 42.0f, 13.0f, 0.5f, Alpha(labelCol, 0.92f));

    const float bw = 34.0f;
    const float bh = 4.0f;
    const float bx = p.x - bw * 0.5f;
    const float by = p.y - 25.0f;
    DrawRectangleRec(Rectangle{bx - 1.0f, by - 1.0f, bw + 2.0f, bh + 2.0f}, Alpha({6, 20, 17, 200}, 0.85f));
    if (!down) {
        const float ratio = std::clamp(hp_ratio(), 0.0f, 1.0f);
        DrawRectangleRec(Rectangle{bx, by, bw * ratio, bh}, hp_ratio() < 0.3f ? kHurt : allyCol);
    }
}

void Companion::DrawDebug() const {
    const Color orange = {255, 170, 90, 255};
    const Color red = {255, 110, 100, 255};
    DrawCircleLinesV(pos_, radius_, Fade(orange, 0.95f));
    DrawCircleV(pos_, 1.5f, Fade(orange, 0.95f));
    if (state_ == CompanionState::Alive) {
        DrawCircleLinesV(pos_, def_->attackRange, Fade(orange, 0.18f));
        DrawCircleLinesV(pos_, def_->skillRange, Fade(orange, 0.12f));
        DrawLineEx(pos_, Vector2{pos_.x + facing_.x * 24.0f, pos_.y + facing_.y * 24.0f}, 1.5f, Fade(orange, 0.7f));
    }
    const Font ui = Fonts::Instance().ui();
    const std::string s = std::string(name_) + (state_ == CompanionState::Alive ? " 存活 " : " 倒地 ") +
                          TextFormat("%.0f/%.0f", hp_, max_hp());
    const float w = MeasureTextF(ui, s, 13.0f, 0.5f);
    DrawTextF(ui, s, pos_.x - w * 0.5f, pos_.y + 17.0f, 13.0f, 0.5f, Fade(red, 0.95f));
}

}  // namespace zszm