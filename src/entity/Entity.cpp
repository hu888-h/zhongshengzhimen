#include "entity/Entity.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "world/Collision.h"
#include "world/TileMap.h"

namespace zszm {

namespace {
constexpr float kKnockbackTau = 0.08f;  // 击退速度衰减时间常数（总位移 ≈ 初速度 × τ）
}

void Entity::InitEntity(std::string name, int level, const Stats& stats, float radius, Vector2 pos) {
    name_ = std::move(name);
    level_ = level;
    stats_ = stats;
    radius_ = radius;
    pos_ = pos;
    hp_ = stats.maxHp;
    alive_ = true;
    invuln_ = 0.0f;
    hitFlash_ = 0.0f;
    knockVel_ = Vector2{0.0f, 0.0f};
}

void Entity::Nudge(const TileMap& map, Vector2 delta) {
    bool blocked = false;
    pos_ = MoveCircle(map, pos_, delta, radius_, blocked);
}

void Entity::ApplyKnockback(Vector2 dir, float distancePx) {
    if (distancePx <= 0.0f) return;
    const float len = std::sqrt(dir.x * dir.x + dir.y * dir.y);
    if (len < 1e-5f) return;
    knockVel_ = Vector2{dir.x / len * (distancePx / kKnockbackTau), dir.y / len * (distancePx / kKnockbackTau)};
}

void Entity::UpdateKnockback(const TileMap& map, float dt) {
    const float speed = std::sqrt(knockVel_.x * knockVel_.x + knockVel_.y * knockVel_.y);
    if (speed < 1.0f) {
        knockVel_ = Vector2{0.0f, 0.0f};
        return;
    }
    bool blocked = false;
    pos_ = MoveCircle(map, pos_, Vector2{knockVel_.x * dt, knockVel_.y * dt}, radius_, blocked);
    const float damp = std::exp(-dt / kKnockbackTau);
    knockVel_.x *= damp;
    knockVel_.y *= damp;
}

void Entity::TickTimers(float dt) {
    if (invuln_ > 0.0f) invuln_ = std::max(0.0f, invuln_ - dt);
    if (hitFlash_ > 0.0f) hitFlash_ = std::max(0.0f, hitFlash_ - dt);
}

int Entity::ApplyRawDamage(int damage) {
    const int dmg = std::max(0, damage);
    hp_ = std::max(0.0f, hp_ - static_cast<float>(dmg));
    alive_ = hp_ > 0.0f;
    hitFlash_ = 0.12f;
    return dmg;
}

}  // namespace zszm