#include "combat/Combat.h"

#include <algorithm>
#include <cmath>

namespace zszm {

int ComputeDamage(float atk, float multiplier, float critChance, float critMult, float targetDef,
                  std::mt19937& rng, bool* outCrit) {
    const bool crit = std::uniform_real_distribution<float>(0.0f, 1.0f)(rng) < critChance;
    if (outCrit != nullptr) *outCrit = crit;
    const float critMul = crit ? critMult : 1.0f;
    const float def = std::max(0.0f, targetDef);
    const float mitigation = 1.0f - def / (def + kDefConstant);
    const float raw = atk * multiplier * critMul * mitigation;
    return std::max(1, static_cast<int>(std::floor(raw)));
}

bool InAttackArc(Vector2 origin, Vector2 facing, Vector2 target, float targetRadius, float range,
                 float arcDeg) {
    const Vector2 d{target.x - origin.x, target.y - origin.y};
    const float dist = std::sqrt(d.x * d.x + d.y * d.y);
    if (dist > range + targetRadius) return false;
    if (dist <= targetRadius) return true;  // 贴身必中

    const float flen = std::sqrt(facing.x * facing.x + facing.y * facing.y);
    if (flen < 1e-5f) return true;
    const float dot = (d.x * facing.x + d.y * facing.y) / (dist * flen);
    const float ang = std::acos(std::clamp(dot, -1.0f, 1.0f));
    const float halfArc = arcDeg * 0.5f * (3.14159265358979323846f / 180.0f);
    // 目标圆带来的角度宽容量：越近越容易落入扇形
    const float slack = std::asin(std::clamp(targetRadius / dist, 0.0f, 1.0f));
    return ang <= halfArc + slack;
}

Vector2 NormalizeOr(Vector2 v, Vector2 fallback) {
    const float len = std::sqrt(v.x * v.x + v.y * v.y);
    if (len < 1e-6f) return fallback;
    return Vector2{v.x / len, v.y / len};
}

float Dist(Vector2 a, Vector2 b) {
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    return std::sqrt(dx * dx + dy * dy);
}

}  // namespace zszm