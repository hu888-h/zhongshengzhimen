#include "world/Collision.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "world/TileMap.h"

namespace zszm {

float SweepCircleAxis(const TileMap& map, Vector2 pos, float delta, bool horizontal, float radius,
                      bool& blocked) {
    const float start = horizontal ? pos.x : pos.y;
    if (delta == 0.0f) return start;
    auto hits = [&](float v) {
        return horizontal ? map.IsCircleBlocked(v, pos.y, radius) : map.IsCircleBlocked(pos.x, v, radius);
    };
    const float end = start + delta;
    if (!hits(end)) return end;

    blocked = true;
    float lo = 0.0f;
    float hi = 1.0f;
    for (int i = 0; i < 8; ++i) {
        const float mid = (lo + hi) * 0.5f;
        if (hits(start + delta * mid)) hi = mid;
        else lo = mid;
    }
    return start + delta * lo;
}

Vector2 MoveCircle(const TileMap& map, Vector2 pos, Vector2 delta, float radius, bool& blocked) {
    blocked = false;
    pos.x = SweepCircleAxis(map, pos, delta.x, true, radius, blocked);
    pos.y = SweepCircleAxis(map, pos, delta.y, false, radius, blocked);
    return pos;
}

Vector2 FindFreeSpotNear(const TileMap& map, Vector2 pos, float radius) {
    if (!map.IsCircleBlocked(pos.x, pos.y, radius)) return pos;
    for (int ring = 1; ring <= 16; ++ring) {
        const float d = static_cast<float>(ring) * 16.0f;
        for (int i = -ring; i <= ring; ++i) {
            const float off = static_cast<float>(i) * 16.0f;
            const Vector2 cands[] = {
                Vector2{pos.x + off, pos.y - d},
                Vector2{pos.x + off, pos.y + d},
                Vector2{pos.x - d, pos.y + off},
                Vector2{pos.x + d, pos.y + off},
            };
            for (const Vector2& c : cands) {
                if (!map.IsCircleBlocked(c.x, c.y, radius)) return c;
            }
        }
    }
    return pos;
}

bool HasLineOfSight(const TileMap& map, Vector2 a, Vector2 b) {
    const Vector2 d{b.x - a.x, b.y - a.y};
    const float dist = std::sqrt(d.x * d.x + d.y * d.y);
    if (dist < 1.0f) return true;
    const int steps = static_cast<int>(dist / 16.0f);
    for (int i = 1; i < steps; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(steps);
        if (map.IsBlockedPoint(a.x + d.x * t, a.y + d.y * t)) return false;
    }
    return true;
}

bool ClearPathCircle(const TileMap& map, Vector2 a, Vector2 b, float radius) {
    const Vector2 d{b.x - a.x, b.y - a.y};
    const float dist = std::sqrt(d.x * d.x + d.y * d.y);
    if (dist < 1.0f) return true;
    const int steps = std::max(1, static_cast<int>(std::ceil(dist / 8.0f)));
    for (int i = 1; i <= steps; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(steps);
        if (map.IsCircleBlocked(a.x + d.x * t, a.y + d.y * t, radius)) return false;
    }
    return true;
}

Vector2 NextPathWaypoint(const TileMap& map, Vector2 from, Vector2 to, float radius) {
    if (ClearPathCircle(map, from, to, radius)) return to;
    const int ts = map.tile_size();
    const int w = map.width();
    const int h = map.height();
    if (ts <= 0 || w <= 0 || h <= 0) return to;

    auto cellOf = [&](float v, int n) {
        return std::clamp(static_cast<int>(std::floor(v / static_cast<float>(ts))), 0, n - 1);
    };
    const int sx = cellOf(from.x, w);
    const int sy = cellOf(from.y, h);
    int gx = cellOf(to.x, w);
    int gy = cellOf(to.y, h);
    const float probe = radius * 0.85f;  // 略小于实体半径，避免窄道被误判不可走
    auto walkable = [&](int x, int y) {
        return !map.IsCircleBlocked((static_cast<float>(x) + 0.5f) * static_cast<float>(ts),
                                    (static_cast<float>(y) + 0.5f) * static_cast<float>(ts), probe);
    };
    if (gx == sx && gy == sy) return to;

    // 终点格不可走（目标贴墙 / 站在格边）→ 就近找可走的邻格作为寻路终点
    if (!walkable(gx, gy)) {
        bool found = false;
        for (int r = 1; r <= 3 && !found; ++r) {
            float bestD = 1.0e9f;
            int bx = gx;
            int by = gy;
            for (int dy = -r; dy <= r; ++dy) {
                for (int dx = -r; dx <= r; ++dx) {
                    const int nx = gx + dx;
                    const int ny = gy + dy;
                    if (nx < 0 || ny < 0 || nx >= w || ny >= h || !walkable(nx, ny)) continue;
                    const float dd = static_cast<float>(dx * dx + dy * dy);
                    if (dd < bestD) {
                        bestD = dd;
                        bx = nx;
                        by = ny;
                        found = true;
                    }
                }
            }
            if (found) {
                gx = bx;
                gy = by;
            }
        }
        if (!found || (gx == sx && gy == sy)) return to;
    }

    const int total = w * h;
    const int start = sy * w + sx;
    const int goal = gy * w + gx;
    std::vector<int> prev(static_cast<std::size_t>(total), -1);
    std::vector<int> queue;
    queue.reserve(static_cast<std::size_t>(total));
    prev[start] = start;
    queue.push_back(start);
    static const int kDx[4] = {1, -1, 0, 0};
    static const int kDy[4] = {0, 0, 1, -1};
    for (std::size_t qi = 0; qi < queue.size() && prev[goal] == -1; ++qi) {
        const int cur = queue[qi];
        const int cx = cur % w;
        const int cy = cur / w;
        for (int k = 0; k < 4; ++k) {
            const int nx = cx + kDx[k];
            const int ny = cy + kDy[k];
            if (nx < 0 || ny < 0 || nx >= w || ny >= h) continue;
            const int ni = ny * w + nx;
            if (prev[ni] != -1) continue;
            if (ni != goal && ni != start && !walkable(nx, ny)) continue;
            prev[ni] = cur;
            queue.push_back(ni);
        }
    }
    if (prev[goal] == -1) return to;  // 无路可走：退回直线目标

    // 回溯到「起点后的第一格」，返回其格心作为本帧绕行路点
    int cur = goal;
    while (prev[cur] != start) cur = prev[cur];
    return Vector2{(static_cast<float>(cur % w) + 0.5f) * static_cast<float>(ts),
                   (static_cast<float>(cur / w) + 0.5f) * static_cast<float>(ts)};
}

}  // namespace zszm