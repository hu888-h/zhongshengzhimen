#include "world/TileMap.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <exception>
#include <utility>

#include <nlohmann/json.hpp>

#include "core/Assets.h"
#include "world/Tileset.h"

namespace zszm {

namespace {

float Hash2(int a, int b) {
    const float v = std::sin(static_cast<float>(a) * 12.9898f + static_cast<float>(b) * 78.233f) * 43758.5453f;
    return v - std::floor(v);
}

bool CircleHitsRect(float cx, float cy, float r2, Rectangle rect) {
    const float qx = std::clamp(cx, rect.x, rect.x + rect.width);
    const float qy = std::clamp(cy, rect.y, rect.y + rect.height);
    const float dx = cx - qx;
    const float dy = cy - qy;
    return dx * dx + dy * dy < r2;
}

// 装饰层（程序化小物件）：1 草丛 / 2 碎石 / 3 小白花 / 4 蘑菇
void DrawDecor(int id, float x, float y, int tx, int ty) {
    const float r1 = Hash2(tx * 3 + 1, ty * 5 + 2);
    const float r2 = Hash2(tx * 7 + 3, ty * 11 + 4);
    const float px = x + 6.0f + r1 * 20.0f;
    const float py = y + 6.0f + r2 * 20.0f;
    switch (id) {
        case 1: {  // 草丛
            DrawLine(static_cast<int>(px), static_cast<int>(py), static_cast<int>(px - 2), static_cast<int>(py - 5),
                     Color{56, 98, 68, 255});
            DrawLine(static_cast<int>(px), static_cast<int>(py), static_cast<int>(px + 1), static_cast<int>(py - 6),
                     Color{56, 98, 68, 255});
            DrawLine(static_cast<int>(px + 3), static_cast<int>(py), static_cast<int>(px + 4), static_cast<int>(py - 4),
                     Color{96, 142, 96, 255});
            break;
        }
        case 2:  // 碎石
            DrawEllipse(px, py, 3.0f, 2.0f, Color{120, 118, 108, 150});
            DrawEllipse(px + 5.0f, py + 3.0f, 2.0f, 1.4f, Color{96, 96, 88, 130});
            break;
        case 3:  // 小白花
            DrawCircle(px, py, 2.2f, Color{240, 236, 220, 225});
            DrawCircle(px + 0.6f, py, 1.0f, Color{240, 208, 96, 255});
            DrawCircle(px + 6.0f, py - 4.0f, 1.8f, Color{240, 236, 220, 190});
            break;
        case 4:  // 蘑菇
            DrawRectangle(static_cast<int>(px) - 1, static_cast<int>(py) - 1, 2, 4, Color{232, 222, 200, 255});
            DrawEllipse(px, py - 3.0f, 4.0f, 2.6f, Color{206, 92, 78, 255});
            DrawCircle(px - 1.0f, py - 3.5f, 0.9f, Color{244, 240, 223, 255});
            break;
        default:
            break;
    }
}

}  // namespace

TileMap::~TileMap() { ReleaseLayerCache(); }

void TileMap::ReleaseLayerCache() const {
    if (layerTex_.id != 0) {
        UnloadRenderTexture(layerTex_);
        layerTex_ = RenderTexture2D{};
    }
    layerTexTilesetId_ = 0;
    layerTexW_ = 0;
    layerTexH_ = 0;
}

void TileMap::EnsureLayerCache(Texture2D tileset) const {
    if (!IsLoaded() || tileset.id == 0) return;
    const int w = width_ * tile_size_;
    const int h = height_ * tile_size_;
    if (layerTex_.id != 0 && layerTexTilesetId_ == tileset.id && layerTexW_ == w && layerTexH_ == h) return;
    ReleaseLayerCache();
    if (w <= 0 || h <= 0) return;

    RenderTexture2D rt = LoadRenderTexture(w, h);
    if (rt.id == 0) return;  // 无 GPU 上下文 / 显存不足：回退逐格绘制
    BeginTextureMode(rt);
    ClearBackground(BLANK);
    const float ts = static_cast<float>(tile_size_);
    const float srcTs = static_cast<float>(kTileSize);
    const int tileCount = static_cast<int>(TileId::Count);
    for (int ty = 0; ty < height_; ++ty) {
        for (int tx = 0; tx < width_; ++tx) {
            const int g = GroundAt(tx, ty);
            if (g < 0 || g >= tileCount) continue;
            const Rectangle src{static_cast<float>(g % kTilesetColumns) * srcTs,
                                static_cast<float>(g / kTilesetColumns) * srcTs, srcTs, srcTs};
            DrawTextureRec(tileset, src, Vector2{static_cast<float>(tx) * ts, static_cast<float>(ty) * ts}, WHITE);
        }
    }
    for (int ty = 0; ty < height_; ++ty) {
        for (int tx = 0; tx < width_; ++tx) {
            const int d = DecorAt(tx, ty);
            if (d > 0) DrawDecor(d, static_cast<float>(tx) * ts, static_cast<float>(ty) * ts, tx, ty);
        }
    }
    EndTextureMode();
    SetTextureFilter(rt.texture, TEXTURE_FILTER_POINT);
    layerTex_ = rt;
    layerTexTilesetId_ = tileset.id;
    layerTexW_ = w;
    layerTexH_ = h;
}

bool TileMap::Load(std::string_view assetId, std::string_view relPath) {
    ReleaseLayerCache();
    const nlohmann::json* doc = Assets::Instance().LoadJson(std::string(assetId), std::string(relPath));
    if (doc == nullptr || !doc->is_object()) return false;

    try {
        width_ = doc->at("width").get<int>();
        height_ = doc->at("height").get<int>();
        tile_size_ = doc->value("tile_size", kTileSize);
        name_ = doc->value("name", std::string("未命名地图"));
        subtitle_ = doc->value("subtitle", std::string());
        if (width_ <= 0 || height_ <= 0 || tile_size_ <= 0) return false;
        const std::size_t cellCount = static_cast<std::size_t>(width_) * static_cast<std::size_t>(height_);

        auto readGrid = [&](const nlohmann::json& node, std::vector<int>& out) -> bool {
            out.clear();
            out.reserve(cellCount);
            if (!node.is_array()) return false;
            if (!node.empty() && node[0].is_number()) {  // 一维数组
                for (const auto& v : node) out.push_back(v.get<int>());
                return out.size() == cellCount;
            }
            for (const auto& row : node) {  // 行数组 [[...], ...]
                if (!row.is_array()) return false;
                for (const auto& v : row) out.push_back(v.get<int>());
            }
            return out.size() == cellCount;
        };

        const nlohmann::json& layers = doc->at("layers");
        if (!readGrid(layers.at("ground"), ground_)) return false;

        if (layers.contains("decor")) {
            if (!readGrid(layers.at("decor"), decor_)) return false;
        } else {
            decor_.assign(cellCount, 0);
        }

        std::vector<int> coll;
        if (layers.contains("collision")) {
            if (!readGrid(layers.at("collision"), coll)) return false;
        } else {
            coll.assign(cellCount, 0);
        }
        collision_.assign(cellCount, 0);
        for (std::size_t i = 0; i < cellCount; ++i) collision_[i] = coll[i] != 0 ? 1 : 0;

        spawns_.clear();
        if (doc->contains("spawns")) {
            for (const auto& s : doc->at("spawns")) {
                MapSpawn sp;
                sp.id = s.value("id", std::string());
                sp.name = s.value("name", sp.id);
                sp.x = s.value("x", 0.0f);
                sp.y = s.value("y", 0.0f);
                spawns_.push_back(std::move(sp));
            }
        }

        objects_.clear();
        if (doc->contains("objects")) {
            for (const auto& o : doc->at("objects")) {
                MapObject ob;
                ob.id = o.value("id", std::string());
                ob.type = o.value("type", std::string());
                ob.label = o.value("label", std::string());
                ob.x = o.value("x", 0.0f);
                ob.y = o.value("y", 0.0f);
                ob.w = o.value("w", 0.0f);
                ob.h = o.value("h", 0.0f);
                ob.solid = o.value("solid", false);
                ob.target = o.value("target", std::string());
                ob.spirit = o.value("spirit", 0);
                objects_.push_back(std::move(ob));
            }
        }

        enemies_.clear();
        if (doc->contains("enemies")) {
            for (const auto& e : doc->at("enemies")) {
                MapEnemy me;
                me.id = e.value("id", std::string());
                me.kind = e.value("kind", std::string());
                me.x = e.value("x", 0.0f);
                me.y = e.value("y", 0.0f);
                me.patrol_radius = e.value("patrol_radius", 48.0f);
                me.pack = e.value("pack", std::string());
                enemies_.push_back(std::move(me));
            }
        }

        playerStart_ = Vector2{static_cast<float>(width_ * tile_size_) * 0.5f,
                               static_cast<float>(height_ * tile_size_) * 0.5f};
        if (!spawns_.empty()) playerStart_ = Vector2{spawns_.front().x, spawns_.front().y};
        for (const MapSpawn& sp : spawns_) {
            if (sp.id == "start") {
                playerStart_ = Vector2{sp.x, sp.y};
                break;
            }
        }
        return true;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "[tilemap] invalid map %s: %s\n", std::string(relPath).c_str(), e.what());
        width_ = 0;
        height_ = 0;
        return false;
    }
}

int TileMap::GroundAt(int tx, int ty) const {
    if (tx < 0 || ty < 0 || tx >= width_ || ty >= height_) return -1;
    return ground_[static_cast<std::size_t>(ty) * static_cast<std::size_t>(width_) + static_cast<std::size_t>(tx)];
}

int TileMap::DecorAt(int tx, int ty) const {
    if (tx < 0 || ty < 0 || tx >= width_ || ty >= height_) return 0;
    return decor_[static_cast<std::size_t>(ty) * static_cast<std::size_t>(width_) + static_cast<std::size_t>(tx)];
}

bool TileMap::IsBlockedTile(int tx, int ty) const {
    if (tx < 0 || ty < 0 || tx >= width_ || ty >= height_) return true;
    return collision_[static_cast<std::size_t>(ty) * static_cast<std::size_t>(width_) + static_cast<std::size_t>(tx)] != 0;
}

bool TileMap::IsBlockedPoint(float px, float py) const {
    const int tx = static_cast<int>(std::floor(px / static_cast<float>(tile_size_)));
    const int ty = static_cast<int>(std::floor(py / static_cast<float>(tile_size_)));
    return IsBlockedTile(tx, ty);
}

bool TileMap::IsCircleBlocked(float cx, float cy, float radius) const {
    if (!IsLoaded()) return true;
    const float mapW = static_cast<float>(width_ * tile_size_);
    const float mapH = static_cast<float>(height_ * tile_size_);
    if (cx - radius < 0.0f || cy - radius < 0.0f || cx + radius > mapW || cy + radius > mapH) return true;

    const float ts = static_cast<float>(tile_size_);
    const float r2 = radius * radius;
    const int tx0 = std::max(0, static_cast<int>(std::floor((cx - radius) / ts)));
    const int tx1 = std::min(width_ - 1, static_cast<int>(std::floor((cx + radius) / ts)));
    const int ty0 = std::max(0, static_cast<int>(std::floor((cy - radius) / ts)));
    const int ty1 = std::min(height_ - 1, static_cast<int>(std::floor((cy + radius) / ts)));

    for (int ty = ty0; ty <= ty1; ++ty) {
        for (int tx = tx0; tx <= tx1; ++tx) {
            if (!IsBlockedTile(tx, ty)) continue;
            const Rectangle rect{static_cast<float>(tx) * ts, static_cast<float>(ty) * ts, ts, ts};
            if (CircleHitsRect(cx, cy, r2, rect)) return true;
        }
    }
    for (const MapObject& ob : objects_) {
        if (!ob.solid) continue;
        const Rectangle rect{ob.x - ob.w * 0.5f, ob.y - ob.h * 0.5f, ob.w, ob.h};
        if (CircleHitsRect(cx, cy, r2, rect)) return true;
    }
    return false;
}

const MapSpawn* TileMap::FindSpawn(std::string_view id) const {
    for (const MapSpawn& sp : spawns_) {
        if (sp.id == id) return &sp;
    }
    return nullptr;
}

void TileMap::VisibleRange(const Camera2D& camera, Vector2 viewSize, int& tx0, int& ty0,
                           int& tx1, int& ty1) const {
    const float margin = static_cast<float>(tile_size_);
    const float left = camera.target.x - camera.offset.x / camera.zoom - margin;
    const float right = camera.target.x + (viewSize.x - camera.offset.x) / camera.zoom + margin;
    const float top = camera.target.y - camera.offset.y / camera.zoom - margin;
    const float bottom = camera.target.y + (viewSize.y - camera.offset.y) / camera.zoom + margin;
    const float ts = static_cast<float>(tile_size_);
    tx0 = std::clamp(static_cast<int>(std::floor(left / ts)), 0, width_ - 1);
    tx1 = std::clamp(static_cast<int>(std::floor(right / ts)), 0, width_ - 1);
    ty0 = std::clamp(static_cast<int>(std::floor(top / ts)), 0, height_ - 1);
    ty1 = std::clamp(static_cast<int>(std::floor(bottom / ts)), 0, height_ - 1);
}

void TileMap::Draw(Texture2D tileset, const Camera2D& camera, Vector2 viewSize) const {
    if (!IsLoaded() || tileset.id == 0) return;
    // M8：预渲染缓存可用时整图 1 次贴图（GPU 裁剪到视口），避免每帧上千次 DrawTextureRec + decor 打断合批
    if (layerTex_.id != 0 && layerTexTilesetId_ == tileset.id && layerTexW_ > 0 && layerTexH_ > 0) {
        const Rectangle src{0.0f, 0.0f, static_cast<float>(layerTexW_), -static_cast<float>(layerTexH_)};
        DrawTextureRec(layerTex_.texture, src, Vector2{0.0f, 0.0f}, WHITE);
        return;
    }
    int tx0 = 0;
    int ty0 = 0;
    int tx1 = 0;
    int ty1 = 0;
    VisibleRange(camera, viewSize, tx0, ty0, tx1, ty1);

    const float ts = static_cast<float>(tile_size_);
    const float srcTs = static_cast<float>(kTileSize);
    const int tileCount = static_cast<int>(TileId::Count);

    for (int ty = ty0; ty <= ty1; ++ty) {
        for (int tx = tx0; tx <= tx1; ++tx) {
            const int g = GroundAt(tx, ty);
            if (g < 0 || g >= tileCount) continue;
            const Rectangle src{static_cast<float>(g % kTilesetColumns) * srcTs,
                                static_cast<float>(g / kTilesetColumns) * srcTs, srcTs, srcTs};
            DrawTextureRec(tileset, src, Vector2{static_cast<float>(tx) * ts, static_cast<float>(ty) * ts}, WHITE);
        }
    }
    for (int ty = ty0; ty <= ty1; ++ty) {
        for (int tx = tx0; tx <= tx1; ++tx) {
            const int d = DecorAt(tx, ty);
            if (d > 0) DrawDecor(d, static_cast<float>(tx) * ts, static_cast<float>(ty) * ts, tx, ty);
        }
    }
}

void TileMap::DrawCollisionOverlay(const Camera2D& camera, Vector2 viewSize) const {
    if (!IsLoaded()) return;
    int tx0 = 0;
    int ty0 = 0;
    int tx1 = 0;
    int ty1 = 0;
    VisibleRange(camera, viewSize, tx0, ty0, tx1, ty1);

    for (int ty = ty0; ty <= ty1; ++ty) {
        for (int tx = tx0; tx <= tx1; ++tx) {
            const int x = tx * tile_size_;
            const int y = ty * tile_size_;
            if (IsBlockedTile(tx, ty)) {
                DrawRectangle(x, y, tile_size_, tile_size_, Color{255, 76, 76, 70});
                DrawRectangleLines(x, y, tile_size_, tile_size_, Color{255, 110, 110, 160});
            } else {
                DrawRectangleLines(x, y, tile_size_, tile_size_, Color{255, 255, 255, 16});
            }
        }
    }
    for (const MapObject& ob : objects_) {
        if (!ob.solid) continue;
        const Rectangle r{ob.x - ob.w * 0.5f, ob.y - ob.h * 0.5f, ob.w, ob.h};
        DrawRectangleRec(r, Color{255, 166, 60, 80});
        DrawRectangleLinesEx(r, 1.0f, Color{255, 186, 90, 210});
    }
}

}  // namespace zszm