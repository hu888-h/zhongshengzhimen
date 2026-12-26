#pragma once

#include "raylib.h"

namespace zszm {

inline constexpr int kTileSize = 32;
inline constexpr int kTilesetColumns = 8;
inline constexpr int kTilesetRows = 2;

// 占位瓦片 ID（与 tools/gen_m1_map.py 保持一致）
enum class TileId : int {
    Grass = 0,        // 草地（浅）
    GrassDark = 1,    // 草地（深）
    Dirt = 2,         // 土路
    Cobble = 3,       // 石板路
    Water = 4,        // 水面（阻挡）
    Tree = 5,         // 树木（阻挡）
    Rock = 6,         // 岩石（阻挡）
    Bush = 7,         // 灌木（阻挡）
    Fence = 8,        // 木栅栏（阻挡）
    Wall = 9,         // 石墙（阻挡）
    Flowers = 10,     // 花草地
    Bridge = 11,      // 木桥
    Sand = 12,        // 沙地
    RuinFloor = 13,   // 遗迹石砖
    StoneStep = 14,   // 石阶
    DeepForest = 15,  // 密林（阻挡）
    Count = 16,
};

// 程序化生成占位瓦片图集：256×64（8 列 × 2 行，每格 32×32），调用方负责用 Assets 接管
Texture2D BuildPlaceholderTileset();

}  // namespace zszm