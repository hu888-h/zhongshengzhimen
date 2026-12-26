#include "world/Tileset.h"

#include <algorithm>
#include <cmath>

namespace zszm {

namespace {

float Hash(int x, int y, int seed) {
    const float v = std::sin(static_cast<float>(x) * 12.9898f + static_cast<float>(y) * 78.233f +
                             static_cast<float>(seed) * 37.719f) *
                    43758.5453f;
    return v - std::floor(v);
}

void FillTile(Image& img, int ox, int oy, Color c) {
    ImageDrawRectangle(&img, ox, oy, kTileSize, kTileSize, c);
}

// 实心椭圆（raylib 5.5 没有 ImageDrawEllipse，逐行画横条）
void FillOval(Image& img, int ox, int oy, int cx, int cy, int rx, int ry, Color c) {
    for (int y = -ry; y <= ry; ++y) {
        const float t = static_cast<float>(y) / static_cast<float>(ry + 1);
        const float half = static_cast<float>(rx) * std::sqrt(std::max(0.0f, 1.0f - t * t));
        const int w = static_cast<int>(std::ceil(half));
        if (w > 0) ImageDrawRectangle(&img, ox + cx - w, oy + cy + y, w * 2 + 1, 1, c);
    }
}

void Speckle(Image& img, int ox, int oy, Color c, float density, int seed) {
    for (int y = 0; y < kTileSize; ++y) {
        for (int x = 0; x < kTileSize; ++x) {
            if (Hash(x + ox * 7, y + oy * 13, seed) < density) {
                ImageDrawPixel(&img, ox + x, oy + y, c);
            }
        }
    }
}

void DrawGrassBase(Image& img, int ox, int oy, Color base, Color lo, Color hi, int seed) {
    FillTile(img, ox, oy, base);
    for (int y = 0; y < kTileSize; ++y) {
        for (int x = 0; x < kTileSize; ++x) {
            const float r = Hash(x + ox, y + oy, seed);
            if (r < 0.10f) ImageDrawPixel(&img, ox + x, oy + y, lo);
            else if (r > 0.93f) ImageDrawPixel(&img, ox + x, oy + y, hi);
        }
    }
    // 草叶：几根小竖线
    for (int i = 0; i < 6; ++i) {
        const int bx = static_cast<int>(Hash(i, ox, seed + 1) * 28.0f) + 2;
        const int by = static_cast<int>(Hash(i, oy, seed + 2) * 26.0f) + 2;
        ImageDrawLine(&img, ox + bx, oy + by, ox + bx, oy + by + 3, lo);
        ImageDrawPixel(&img, ox + bx + 1, oy + by + 1, hi);
    }
}

void DrawGrass(Image& img, int ox, int oy, bool dark) {
    if (dark) {
        DrawGrassBase(img, ox, oy, Color{68, 110, 78, 255}, Color{54, 92, 66, 255},
                      Color{86, 126, 94, 255}, 23);
    } else {
        DrawGrassBase(img, ox, oy, Color{86, 132, 90, 255}, Color{72, 114, 80, 255},
                      Color{104, 150, 102, 255}, 11);
    }
}

void DrawDirt(Image& img, int ox, int oy) {
    FillTile(img, ox, oy, Color{142, 118, 86, 255});
    Speckle(img, ox, oy, Color{124, 100, 72, 255}, 0.12f, 31);
    Speckle(img, ox, oy, Color{158, 134, 100, 255}, 0.06f, 32);
    FillOval(img, ox, oy, 9, 21, 3, 2, Color{106, 92, 74, 255});
    FillOval(img, ox, oy, 23, 9, 2, 1, Color{110, 94, 74, 255});
}

void DrawCobble(Image& img, int ox, int oy) {
    FillTile(img, ox, oy, Color{84, 84, 76, 255});
    for (int gy = 0; gy < 2; ++gy) {
        for (int gx = 0; gx < 2; ++gx) {
            const int x = gx * 16 + 1;
            const int y = gy * 16 + 1;
            ImageDrawRectangle(&img, ox + x, oy + y, 14, 14, Color{122, 120, 110, 255});
            ImageDrawRectangle(&img, ox + x, oy + y, 14, 2, Color{140, 138, 126, 255});
            ImageDrawRectangle(&img, ox + x, oy + y + 12, 14, 2, Color{98, 96, 88, 255});
            ImageDrawPixel(&img, ox + x + 4 + gx * 3, oy + y + 6 + gy * 2, Color{104, 102, 94, 255});
            ImageDrawPixel(&img, ox + x + 9 - gy * 2, oy + y + 9, Color{110, 108, 99, 255});
        }
    }
}

void DrawWater(Image& img, int ox, int oy) {
    FillTile(img, ox, oy, Color{40, 98, 120, 255});
    Speckle(img, ox, oy, Color{34, 86, 108, 255}, 0.10f, 41);
    Speckle(img, ox, oy, Color{52, 116, 138, 255}, 0.05f, 42);
    // 波纹
    for (int i = 0; i < 3; ++i) {
        const int y = 5 + i * 9 + static_cast<int>(Hash(i, 3, 43) * 3.0f);
        const int x0 = 3 + static_cast<int>(Hash(i, 5, 44) * 8.0f);
        const int w = 11 + static_cast<int>(Hash(i, 7, 45) * 8.0f);
        ImageDrawRectangle(&img, ox + x0, oy + y, w, 2, Color{84, 156, 172, 255});
        ImageDrawRectangle(&img, ox + x0 + 3, oy + y - 1, w - 6, 1, Color{122, 190, 200, 255});
    }
}

void DrawTree(Image& img, int ox, int oy) {
    DrawGrass(img, ox, oy, true);
    // 树干
    ImageDrawRectangle(&img, ox + 14, oy + 23, 5, 8, Color{82, 62, 46, 255});
    ImageDrawRectangle(&img, ox + 14, oy + 23, 2, 8, Color{98, 76, 56, 255});
    // 树冠：多层圆
    ImageDrawCircle(&img, ox + 16, oy + 5, 5, Color{32, 70, 52, 255});
    ImageDrawCircle(&img, ox + 16, oy + 15, 13, Color{28, 62, 46, 255});
    ImageDrawCircle(&img, ox + 10, oy + 12, 7, Color{38, 82, 58, 255});
    ImageDrawCircle(&img, ox + 22, oy + 16, 6, Color{34, 74, 54, 255});
    ImageDrawCircle(&img, ox + 12, oy + 11, 3, Color{58, 110, 76, 255});
    ImageDrawCircle(&img, ox + 20, oy + 8, 2, Color{50, 100, 70, 255});
}

void DrawRock(Image& img, int ox, int oy) {
    DrawGrass(img, ox, oy, false);
    FillOval(img, ox, oy, 16, 25, 12, 4, Color{58, 96, 68, 255});  // 草地阴影
    ImageDrawCircle(&img, ox + 16, oy + 17, 10, Color{92, 94, 88, 255});
    ImageDrawCircle(&img, ox + 14, oy + 14, 8, Color{128, 128, 118, 255});
    ImageDrawCircle(&img, ox + 11, oy + 11, 4, Color{158, 158, 146, 255});
    ImageDrawCircle(&img, ox + 21, oy + 19, 4, Color{112, 112, 104, 255});
    ImageDrawRectangle(&img, ox + 8, oy + 25, 16, 2, Color{74, 78, 72, 255});
}

void DrawBush(Image& img, int ox, int oy) {
    DrawGrass(img, ox, oy, false);
    ImageDrawCircle(&img, ox + 11, oy + 20, 7, Color{40, 80, 54, 255});
    ImageDrawCircle(&img, ox + 21, oy + 20, 7, Color{36, 74, 50, 255});
    ImageDrawCircle(&img, ox + 16, oy + 15, 8, Color{50, 96, 64, 255});
    ImageDrawCircle(&img, ox + 13, oy + 12, 3, Color{76, 126, 86, 255});
    ImageDrawCircle(&img, ox + 20, oy + 17, 2, Color{68, 116, 80, 255});
}

void DrawFence(Image& img, int ox, int oy) {
    DrawGrass(img, ox, oy, false);
    // 立柱
    const int posts[2] = {6, 23};
    for (int i = 0; i < 2; ++i) {
        const int px = posts[i];
        ImageDrawRectangle(&img, ox + px, oy + 7, 4, 20, Color{112, 82, 54, 255});
        ImageDrawRectangle(&img, ox + px, oy + 7, 1, 20, Color{148, 112, 78, 255});
    }
    // 横栏
    ImageDrawRectangle(&img, ox + 1, oy + 12, 30, 3, Color{126, 94, 62, 255});
    ImageDrawRectangle(&img, ox + 1, oy + 12, 30, 1, Color{152, 116, 80, 255});
    ImageDrawRectangle(&img, ox + 1, oy + 20, 30, 3, Color{126, 94, 62, 255});
    ImageDrawRectangle(&img, ox + 1, oy + 20, 30, 1, Color{152, 116, 80, 255});
}

void DrawBrick(Image& img, int ox, int oy, int x, int y, int w) {
    ImageDrawRectangle(&img, ox + x, oy + y, w, 9, Color{112, 110, 100, 255});
    ImageDrawRectangle(&img, ox + x, oy + y, w, 1, Color{136, 134, 122, 255});
    ImageDrawRectangle(&img, ox + x, oy + y + 8, w, 1, Color{92, 90, 82, 255});
}

void DrawWall(Image& img, int ox, int oy) {
    FillTile(img, ox, oy, Color{70, 70, 62, 255});
    for (int row = 0; row < 3; ++row) {
        const int y = 1 + row * 11;
        if (row % 2 == 0) {
            DrawBrick(img, ox, oy, 1, y, 14);
            DrawBrick(img, ox, oy, 17, y, 14);
        } else {
            DrawBrick(img, ox, oy, 1, y, 5);
            DrawBrick(img, ox, oy, 8, y, 14);
            DrawBrick(img, ox, oy, 24, y, 7);
        }
    }
    // 底部苔藓
    for (int i = 0; i < 8; ++i) {
        const int mx = static_cast<int>(Hash(i, ox, 91) * 28.0f) + 2;
        ImageDrawPixel(&img, ox + mx, oy + 30, Color{78, 108, 80, 255});
        ImageDrawPixel(&img, ox + mx, oy + 29, Color{70, 98, 74, 255});
    }
}

void DrawSmallFlower(Image& img, int ox, int oy, int x, int y, Color petal) {
    // 花茎
    ImageDrawRectangle(&img, ox + x, oy + y + 2, 1, 3, Color{54, 96, 68, 255});
    // 花心 + 四片花瓣（2×2 像素块）
    ImageDrawRectangle(&img, ox + x - 1, oy + y - 1, 2, 2, Color{240, 208, 96, 255});
    ImageDrawPixel(&img, ox + x - 2, oy + y - 1, petal);
    ImageDrawPixel(&img, ox + x + 2, oy + y - 1, petal);
    ImageDrawPixel(&img, ox + x, oy + y - 3, petal);
    ImageDrawPixel(&img, ox + x, oy + y + 1, petal);
}

void DrawFlowers(Image& img, int ox, int oy) {
    DrawGrass(img, ox, oy, false);
    DrawSmallFlower(img, ox, oy, 8, 9, Color{240, 236, 220, 255});
    DrawSmallFlower(img, ox, oy, 21, 13, Color{240, 236, 220, 255});
    DrawSmallFlower(img, ox, oy, 11, 23, Color{236, 168, 182, 255});
    DrawSmallFlower(img, ox, oy, 25, 25, Color{240, 236, 220, 255});
}

void DrawBridge(Image& img, int ox, int oy) {
    FillTile(img, ox, oy, Color{40, 98, 120, 255});
    // 横向桥板
    for (int i = 0; i < 8; ++i) {
        const Color plank = (i % 2 == 0) ? Color{132, 98, 64, 255} : Color{120, 88, 58, 255};
        ImageDrawRectangle(&img, ox + 4, oy + i * 4, 24, 3, plank);
        ImageDrawPixel(&img, ox + 8 + (i * 5) % 14, oy + i * 4 + 1, Color{104, 76, 50, 255});
    }
    // 两侧纵梁
    ImageDrawRectangle(&img, ox, oy, 4, 32, Color{92, 68, 46, 255});
    ImageDrawRectangle(&img, ox + 1, oy, 1, 32, Color{128, 96, 64, 255});
    ImageDrawRectangle(&img, ox + 28, oy, 4, 32, Color{92, 68, 46, 255});
    ImageDrawRectangle(&img, ox + 29, oy, 1, 32, Color{128, 96, 64, 255});
}

void DrawSand(Image& img, int ox, int oy) {
    FillTile(img, ox, oy, Color{180, 162, 118, 255});
    Speckle(img, ox, oy, Color{160, 142, 100, 255}, 0.12f, 51);
    Speckle(img, ox, oy, Color{198, 180, 136, 255}, 0.06f, 52);
    ImageDrawPixel(&img, ox + 7, oy + 22, Color{148, 132, 94, 255});
    ImageDrawPixel(&img, ox + 22, oy + 8, Color{148, 132, 94, 255});
}

void DrawRuinFloor(Image& img, int ox, int oy) {
    FillTile(img, ox, oy, Color{80, 80, 72, 255});
    for (int gy = 0; gy < 2; ++gy) {
        for (int gx = 0; gx < 2; ++gx) {
            const int x = gx * 16 + 1;
            const int y = gy * 16 + 1;
            ImageDrawRectangle(&img, ox + x, oy + y, 14, 14, Color{116, 114, 102, 255});
            ImageDrawRectangle(&img, ox + x, oy + y, 14, 1, Color{136, 134, 120, 255});
            ImageDrawRectangle(&img, ox + x + 13, oy + y, 1, 14, Color{98, 96, 86, 255});
            ImageDrawRectangle(&img, ox + x, oy + y + 13, 14, 1, Color{98, 96, 86, 255});
        }
    }
    // 裂纹与苔藓
    ImageDrawLine(&img, ox + 8, oy + 6, ox + 12, oy + 11, Color{88, 88, 80, 255});
    ImageDrawLine(&img, ox + 21, oy + 20, ox + 25, oy + 24, Color{88, 88, 80, 255});
    Speckle(img, ox, oy, Color{84, 114, 84, 255}, 0.025f, 61);
}

void DrawStoneStep(Image& img, int ox, int oy) {
    FillTile(img, ox, oy, Color{74, 72, 66, 255});
    for (int i = 0; i < 4; ++i) {
        const int y = i * 8;
        ImageDrawRectangle(&img, ox, oy + y, 32, 5, Color{116, 114, 104, 255});
        ImageDrawRectangle(&img, ox, oy + y, 32, 1, Color{142, 140, 128, 255});
        ImageDrawRectangle(&img, ox, oy + y + 5, 32, 3, Color{74, 72, 66, 255});
        ImageDrawPixel(&img, ox + 9 + i * 6, oy + y + 3, Color{102, 100, 92, 255});
    }
}

void DrawDeepForest(Image& img, int ox, int oy) {
    FillTile(img, ox, oy, Color{20, 42, 32, 255});
    for (int i = 0; i < 6; ++i) {
        const int cx = static_cast<int>(Hash(i, 1, 71) * 28.0f) + 2;
        const int cy = static_cast<int>(Hash(i, 2, 72) * 28.0f) + 2;
        const int r = 5 + static_cast<int>(Hash(i, 3, 73) * 4.0f);
        ImageDrawCircle(&img, ox + cx, oy + cy, r, Color{14, 32, 24, 255});
        ImageDrawCircle(&img, ox + cx - 1, oy + cy - 1, r - 3, Color{26, 50, 38, 255});
    }
    ImageDrawRectangle(&img, ox + 5, oy, 3, 32, Color{30, 56, 42, 255});
    ImageDrawRectangle(&img, ox + 22, oy, 3, 32, Color{26, 50, 38, 255});
}

void DrawTile(Image& img, int ox, int oy, TileId id) {
    switch (id) {
        case TileId::Grass: DrawGrass(img, ox, oy, false); break;
        case TileId::GrassDark: DrawGrass(img, ox, oy, true); break;
        case TileId::Dirt: DrawDirt(img, ox, oy); break;
        case TileId::Cobble: DrawCobble(img, ox, oy); break;
        case TileId::Water: DrawWater(img, ox, oy); break;
        case TileId::Tree: DrawTree(img, ox, oy); break;
        case TileId::Rock: DrawRock(img, ox, oy); break;
        case TileId::Bush: DrawBush(img, ox, oy); break;
        case TileId::Fence: DrawFence(img, ox, oy); break;
        case TileId::Wall: DrawWall(img, ox, oy); break;
        case TileId::Flowers: DrawFlowers(img, ox, oy); break;
        case TileId::Bridge: DrawBridge(img, ox, oy); break;
        case TileId::Sand: DrawSand(img, ox, oy); break;
        case TileId::RuinFloor: DrawRuinFloor(img, ox, oy); break;
        case TileId::StoneStep: DrawStoneStep(img, ox, oy); break;
        case TileId::DeepForest: DrawDeepForest(img, ox, oy); break;
        default: FillTile(img, ox, oy, BLANK); break;
    }
}

}  // namespace

Texture2D BuildPlaceholderTileset() {
    Image img = GenImageColor(kTileSize * kTilesetColumns, kTileSize * kTilesetRows, BLANK);
    for (int id = 0; id < static_cast<int>(TileId::Count); ++id) {
        const int ox = (id % kTilesetColumns) * kTileSize;
        const int oy = (id / kTilesetColumns) * kTileSize;
        DrawTile(img, ox, oy, static_cast<TileId>(id));
    }
    Texture2D tex = LoadTextureFromImage(img);
    UnloadImage(img);
    if (tex.id != 0) SetTextureFilter(tex, TEXTURE_FILTER_POINT);
    return tex;
}

}  // namespace zszm