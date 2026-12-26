#include "combat/Effects.h"

#include <algorithm>
#include <cmath>
#include <string>

#include "core/Fonts.h"

namespace zszm {

namespace {

constexpr float kPi = 3.14159265358979323846f;
constexpr Color kIvory = {244, 240, 223, 255};
constexpr Color kAccent = {124, 245, 196, 255};
constexpr Color kCrit = {255, 214, 110, 255};
constexpr Color kHurt = {255, 118, 104, 255};
constexpr Color kEnemySlash = {255, 128, 104, 255};

Color Alpha(Color c, float a) { return Fade(c, std::clamp(a, 0.0f, 1.0f)); }

void DrawArcStroke(Vector2 c, float r, float a0, float a1, float thickness, Color color) {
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

}  // namespace

void CombatEffects::Clear() {
    numbers_.clear();
    particles_.clear();
    slashes_.clear();
    bolts_.clear();
    rings_.clear();
}

void CombatEffects::AddDamageNumber(Vector2 pos, int amount, bool crit, bool toPlayer) {
    DamageNumber dn;
    dn.pos = pos;
    dn.text = std::to_string(amount) + (crit ? "!" : "");
    dn.crit = crit;
    dn.toPlayer = toPlayer;
    dn.life = crit ? 0.9f : 0.75f;
    // 确定性横向抖动，避免连续数字完全重叠
    const int slot = static_cast<int>(numbers_.size() % 3) - 1;
    dn.pos.x += static_cast<float>(slot) * 9.0f;
    numbers_.push_back(std::move(dn));
}

void CombatEffects::AddTextPopup(Vector2 pos, std::string text, Color color) {
    DamageNumber dn;
    dn.pos = pos;
    dn.text = std::move(text);
    dn.customColor = true;
    dn.color = color;
    dn.life = 0.7f;
    numbers_.push_back(std::move(dn));
}

void CombatEffects::AddSlash(Vector2 pos, Vector2 facing, float range, float arcDeg, int stage, bool enemy) {
    Slash s;
    s.pos = pos;
    s.angle = std::atan2(facing.y, facing.x);
    s.sweep = (stage == 2) ? -1.0f : 1.0f;
    s.range = range;
    s.arcDeg = arcDeg;
    s.stage = stage;
    s.enemy = enemy;
    s.life = (stage >= 3) ? 0.28f : 0.22f;
    slashes_.push_back(s);
}

void CombatEffects::AddHitBurst(Vector2 pos, Vector2 dir, Color color, int count) {
    const float base = std::atan2(dir.y, dir.x);
    const unsigned seed = static_cast<unsigned>(particles_.size() * 7 + 3);
    for (int i = 0; i < count; ++i) {
        const float f = static_cast<float>(i);
        const float spread = (count > 1) ? (f / static_cast<float>(count - 1) - 0.5f) * 1.9f : 0.0f;
        const float a = base + spread + std::sin(seed * 0.7f + f * 12.9898f) * 0.18f;
        const float sp = 95.0f + std::fmod(std::fabs(std::sin(f * 78.233f + seed)), 1.0f) * 130.0f;
        Particle p;
        p.pos = pos;
        p.vel = Vector2{std::cos(a) * sp, std::sin(a) * sp};
        p.maxLife = 0.18f + std::fmod(std::fabs(std::sin(f * 37.719f)), 1.0f) * 0.16f;
        p.life = p.maxLife;
        p.size = 1.8f + std::fmod(std::fabs(std::sin(f * 5.3f + 1.0f)), 1.0f) * 2.0f;
        p.drag = 7.0f;
        p.color = color;
        particles_.push_back(p);
    }
}

void CombatEffects::AddDeathBurst(Vector2 pos, Color color) {
    const unsigned seed = static_cast<unsigned>(particles_.size() * 5 + 11);
    for (int i = 0; i < 18; ++i) {
        const float f = static_cast<float>(i);
        const float a = f * (2.0f * kPi / 18.0f) + std::sin(seed + f) * 0.3f;
        const float sp = 55.0f + std::fmod(std::fabs(std::sin(f * 51.13f + seed * 0.3f)), 1.0f) * 120.0f;
        Particle p;
        p.pos = pos;
        p.vel = Vector2{std::cos(a) * sp, std::sin(a) * sp};
        p.maxLife = 0.34f + std::fmod(std::fabs(std::sin(f * 13.7f)), 1.0f) * 0.3f;
        p.life = p.maxLife;
        p.size = 2.2f + std::fmod(std::fabs(std::sin(f * 9.1f)), 1.0f) * 2.4f;
        p.drag = 3.5f;
        p.gravity = 60.0f;
        p.color = color;
        particles_.push_back(p);
    }
}

void CombatEffects::AddDust(Vector2 pos) {
    static const float kJitter[5] = {0.0f, -26.0f, 22.0f, -14.0f, 30.0f};
    const float j = kJitter[particles_.size() % 5];
    Particle p;
    p.pos = Vector2{pos.x + j * 0.4f, pos.y + 8.0f};
    p.vel = Vector2{j, -16.0f};
    p.maxLife = 0.34f;
    p.life = p.maxLife;
    p.size = 2.6f;
    p.drag = 5.0f;
    p.color = Color{214, 206, 178, 150};
    particles_.push_back(p);
}

void CombatEffects::AddBolt(Vector2 from, Vector2 to, Color color, float width, float life) {
    Bolt b;
    b.from = from;
    b.to = to;
    b.color = color;
    b.width = width;
    b.life = std::max(0.02f, life);
    bolts_.push_back(b);
}

void CombatEffects::AddRing(Vector2 pos, float radius, Color color, float life) {
    Ring r;
    r.pos = pos;
    r.radius = std::max(1.0f, radius);
    r.color = color;
    r.life = std::max(0.05f, life);
    rings_.push_back(r);
}

void CombatEffects::Update(float dt) {
    for (auto& dn : numbers_) dn.t += dt;
    numbers_.erase(std::remove_if(numbers_.begin(), numbers_.end(),
                                  [](const DamageNumber& n) { return n.t >= n.life; }),
                   numbers_.end());

    for (auto& p : particles_) {
        const float damp = std::exp(-p.drag * dt);
        p.vel.x *= damp;
        p.vel.y = p.vel.y * damp + p.gravity * dt;
        p.pos.x += p.vel.x * dt;
        p.pos.y += p.vel.y * dt;
        p.life -= dt;
    }
    particles_.erase(std::remove_if(particles_.begin(), particles_.end(),
                                    [](const Particle& p) { return p.life <= 0.0f; }),
                     particles_.end());

    for (auto& s : slashes_) s.t += dt;
    slashes_.erase(std::remove_if(slashes_.begin(), slashes_.end(),
                                  [](const Slash& s) { return s.t >= s.life; }),
                   slashes_.end());

    for (auto& b : bolts_) b.t += dt;
    bolts_.erase(std::remove_if(bolts_.begin(), bolts_.end(),
                                [](const Bolt& b) { return b.t >= b.life; }),
                 bolts_.end());

    for (auto& r : rings_) r.t += dt;
    rings_.erase(std::remove_if(rings_.begin(), rings_.end(),
                                [](const Ring& r) { return r.t >= r.life; }),
                 rings_.end());
}

void CombatEffects::Draw() const {
    // 0. 扩散光环（地面层：领域展开 / 爆炸 / 治愈）
    for (const Ring& r : rings_) {
        const float k = std::clamp(r.t / r.life, 0.0f, 1.0f);
        const float ease = 1.0f - (1.0f - k) * (1.0f - k);
        const float rad = r.radius * (0.28f + 0.72f * ease);
        const float fade = 1.0f - ease * 0.85f;
        DrawCircleV(r.pos, rad, Alpha(r.color, 0.10f * fade));
        DrawRing(r.pos, std::max(0.0f, rad - 3.0f - 4.0f * (1.0f - k)), rad, 0.0f, 360.0f, 48,
                 Alpha(r.color, 0.85f * fade));
    }

    // 0.5 光束（传送轨迹 / 火球 / 飞镖 / 藤鞭 / 治愈连线）
    for (const Bolt& b : bolts_) {
        const float k = std::clamp(b.t / b.life, 0.0f, 1.0f);
        const float fade = 1.0f - k * k;
        const float w = b.width * (1.0f - 0.35f * k);
        DrawLineEx(b.from, b.to, w * 3.2f, Alpha(b.color, 0.18f * fade));
        DrawLineEx(b.from, b.to, w, Alpha(b.color, 0.92f * fade));
        DrawCircleV(b.to, w * 1.3f, Alpha(b.color, 0.55f * fade));
    }

    // 1. 爪痕 / 挥砍弧光
    for (const Slash& s : slashes_) {
        const float k = std::clamp(s.t / s.life, 0.0f, 1.0f);
        const float p = 1.0f - (1.0f - std::clamp(k / 0.45f, 0.0f, 1.0f)) * (1.0f - std::clamp(k / 0.45f, 0.0f, 1.0f));
        const float fade = k < 0.55f ? 1.0f : 1.0f - (k - 0.55f) / 0.45f;
        const float half = s.arcDeg * 0.5f * (kPi / 180.0f);
        const float a0 = s.angle - s.sweep * half;
        const float a1 = a0 + s.sweep * (2.0f * half) * p;
        const float rr = s.range * (0.86f + 0.14f * k);

        Color main = s.enemy ? kEnemySlash : kAccent;
        if (!s.enemy && s.stage >= 3) main = Color{190, 255, 228, 255};
        const float thickMul = (s.stage >= 3) ? 1.45f : 1.0f;

        // 外层光晕 + 三条弧线（爪痕）
        DrawArcStroke(s.pos, rr, a0, a1, 12.0f * thickMul, Alpha(main, 0.16f * fade));
        DrawArcStroke(s.pos, rr * 0.98f, a0, a1, 4.6f * thickMul, Alpha(main, 0.92f * fade));
        DrawArcStroke(s.pos, rr * 0.74f, a0, a1, 3.4f * thickMul, Alpha(main, 0.75f * fade));
        DrawArcStroke(s.pos, rr * 0.50f, a0, a1, 2.4f * thickMul, Alpha(main, 0.55f * fade));
    }

    // 2. 粒子
    for (const Particle& p : particles_) {
        const float a = std::clamp(p.life / std::max(p.maxLife, 1e-4f), 0.0f, 1.0f);
        DrawCircleV(p.pos, p.size * (0.4f + 0.6f * a), Alpha(p.color, a));
    }

    // 3. 伤害数字 / 文字
    const Font ui = Fonts::Instance().ui();
    for (const DamageNumber& n : numbers_) {
        const float k = std::clamp(n.t / n.life, 0.0f, 1.0f);
        const float rise = 32.0f * (1.0f - (1.0f - k) * (1.0f - k));
        const float fade = n.t > n.life - 0.25f ? (n.life - n.t) / 0.25f : 1.0f;
        const float size = n.crit ? 27.0f : (n.toPlayer ? 22.0f : 21.0f);
        Color col = kIvory;
        if (n.customColor) col = n.color;
        else if (n.crit) col = kCrit;
        else if (n.toPlayer) col = kHurt;
        const float w = MeasureTextF(ui, n.text, size, 1.0f);
        const float x = n.pos.x - w * 0.5f;
        const float y = n.pos.y - rise;
        // 暴击在命中瞬间略微放大（弹出感）
        const float pop = n.crit ? (n.t < 0.09f ? 1.0f + (1.0f - n.t / 0.09f) * 0.35f : 1.0f) : 1.0f;
        const float sz = size * pop;
        const float pw = MeasureTextF(ui, n.text, sz, 1.0f);
        DrawTextF(ui, n.text, n.pos.x - pw * 0.5f + 2.0f, y + 2.0f, sz, 1.0f, Alpha(BLACK, 0.65f * fade));
        DrawTextF(ui, n.text, n.pos.x - pw * 0.5f, y, sz, 1.0f, Alpha(col, fade));
        (void)x;
    }
}

}  // namespace zszm