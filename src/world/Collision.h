#pragma once

#include "raylib.h"

namespace zszm {

class TileMap;

// 分轴扫描移动：沿单轴（horizontal = true 为 X 轴，false 为 Y 轴）移动 delta 像素，
// 返回不撞障碍的最大位移终点；被挡时 blocked 置 true（8 次二分 ≈ 0.5px 精度）。
float SweepCircleAxis(const TileMap& map, Vector2 pos, float delta, bool horizontal, float radius,
                      bool& blocked);

// 整段位移（先 X 后 Y 分轴），可贴墙滑行；blocked 记录任一轴是否受阻。
Vector2 MoveCircle(const TileMap& map, Vector2 pos, Vector2 delta, float radius, bool& blocked);

// 若 pos 被障碍占据，以 16px 为步长按环向外搜索最近空位（最多 16 环）。
Vector2 FindFreeSpotNear(const TileMap& map, Vector2 pos, float radius);

// 两点之间是否无阻挡格（每 16px 采样一次，用于敌人索敌视线）。
bool HasLineOfSight(const TileMap& map, Vector2 a, Vector2 b);

// 带半径的通行检测：半径 radius 的圆从 a 直线移动到 b 是否全程无阻挡（每 8px 采样）。
bool ClearPathCircle(const TileMap& map, Vector2 a, Vector2 b, float radius);

// 网格 BFS 寻路（M4 队友跟随 / 追击用）：a→b 直线可通行时直接返回 b；
// 否则在瓦片网格上做 4 邻域 BFS，返回从 a 所在格出发的下一格格心作为绕行路点；无路可走返回 b。
Vector2 NextPathWaypoint(const TileMap& map, Vector2 from, Vector2 to, float radius);

}  // namespace zszm