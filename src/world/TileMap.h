#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "raylib.h"

namespace zszm {

struct MapObject {
    std::string id;
    std::string type;
    std::string label;
    float x = 0.0f;  // 碰撞盒 / 视觉锚点中心（像素）
    float y = 0.0f;
    float w = 0.0f;
    float h = 0.0f;
    bool solid = false;
    // ---- M5 交互物扩展 ----
    std::string target;  // door: "map:spawn"；portal: "map:portal"；chest: 道具 idStr；area: 区域 id
    int spirit = 0;      // chest: 附带灵石
};

struct MapSpawn {
    std::string id;
    std::string name;
    float x = 0.0f;
    float y = 0.0f;
};

// 地图上的敌人出生配置（enemies 数组；kind 见 entity/Enemy.h 的 EnemyDef::kindId）
struct MapEnemy {
    std::string id;
    std::string kind;
    float x = 0.0f;
    float y = 0.0f;
    float patrol_radius = 48.0f;
    std::string pack;  // 狼群共享血池 id（M3-7；空 = 独立）
};

// 瓦片地图：JSON 加载（经 Assets 缓存）、碰撞查询、分层绘制（地面层 + 装饰层）
class TileMap {
public:
    // 通过资源缓存加载：assetId → assets/<relPath>
    // JSON 结构：width / height / tile_size / layers{ground, decor, collision} / objects / spawns
    // 网格既支持行数组 [[...], ...] 也支持一维数组
    TileMap() = default;
    ~TileMap();
    TileMap(const TileMap&) = delete;
    TileMap& operator=(const TileMap&) = delete;
    bool Load(std::string_view assetId, std::string_view relPath);

    bool IsLoaded() const { return width_ > 0 && height_ > 0; }
    int width() const { return width_; }
    int height() const { return height_; }
    int tile_size() const { return tile_size_; }
    Vector2 PixelSize() const {
        return Vector2{static_cast<float>(width_ * tile_size_), static_cast<float>(height_ * tile_size_)};
    }
    const std::string& name() const { return name_; }
    const std::string& subtitle() const { return subtitle_; }

    int GroundAt(int tx, int ty) const;  // 越界返回 -1
    int DecorAt(int tx, int ty) const;   // 越界返回 0
    bool IsBlockedTile(int tx, int ty) const;  // 越界视为阻挡
    bool IsBlockedPoint(float px, float py) const;
    bool IsCircleBlocked(float cx, float cy, float radius) const;  // 圆 vs 阻挡格 + 实心对象

    const std::vector<MapSpawn>& spawns() const { return spawns_; }
    const MapSpawn* FindSpawn(std::string_view id) const;
    Vector2 player_start() const { return playerStart_; }
    const std::vector<MapObject>& objects() const { return objects_; }
    const std::vector<MapEnemy>& enemies() const { return enemies_; }

    // M8：把地面层 + 装饰层预渲染到地图级 RenderTexture（整图 1 次贴图）。
    // 必须在 BeginMode2D / BeginTextureMode 之外调用（例如 Update 开头）；失败时静默回退逐格绘制。
    void EnsureLayerCache(Texture2D tileset) const;
    void ReleaseLayerCache() const;
    bool layer_cache_ready() const { return layerTex_.id != 0; }

    // 绘制地面层 + 装饰层（世界坐标：在 BeginMode2D 内调用；优先使用预渲染缓存 1 次 DrawTextureRec）
    void Draw(Texture2D tileset, const Camera2D& camera, Vector2 viewSize) const;
    // 调试：碰撞格高亮 + 网格 + 实心对象
    void DrawCollisionOverlay(const Camera2D& camera, Vector2 viewSize) const;

private:
    void VisibleRange(const Camera2D& camera, Vector2 viewSize, int& tx0, int& ty0,
                      int& tx1, int& ty1) const;

    int width_ = 0;
    int height_ = 0;
    int tile_size_ = 32;
    std::string name_;
    std::string subtitle_;
    std::vector<int> ground_;
    std::vector<int> decor_;
    std::vector<uint8_t> collision_;
    std::vector<MapSpawn> spawns_;
    std::vector<MapObject> objects_;
    std::vector<MapEnemy> enemies_;
    Vector2 playerStart_{0.0f, 0.0f};

    // M8：地图层预渲染缓存（ground + decor）
    mutable RenderTexture2D layerTex_{};
    mutable int layerTexTilesetId_ = 0;
    mutable int layerTexW_ = 0;
    mutable int layerTexH_ = 0;
};

}  // namespace zszm