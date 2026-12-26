#pragma once

#include <random>

#include "raylib.h"

namespace zszm {

// 摄像机：平滑跟随 + 地图边界钳制 + 震屏
class CameraController {
public:
    CameraController();

    // 设置地图像素尺寸与视口尺寸（窗口分辨率）
    void Configure(Vector2 mapPixelSize, Vector2 viewSize);
    // 立即定位（切图 / 传送时使用）
    void SnapTo(Vector2 worldPos);
    // 设定跟随目标（通常为玩家位置），实际镜头平滑逼近并钳制在地图内
    void SetTarget(Vector2 worldPos) { rawTarget_ = worldPos; }
    // 触发震屏（与剩余震屏叠加时取更强的一次）
    void Shake(float amplitude, float duration);
    void Update(float dt);

    Camera2D Camera() const;
    Vector2 target() const { return target_; }        // 平滑并钳制后的镜头中心（世界坐标）
    Vector2 raw_target() const { return rawTarget_; }  // 跟随目标（玩家位置）
    Vector2 offset() const { return offset_; }        // 震屏偏移（屏幕像素）
    float follow_speed() const { return follow_; }
    void set_follow_speed(float v) { follow_ = v; }

private:
    Vector2 ClampTarget(Vector2 p) const;

    Vector2 mapSize_{};
    Vector2 viewSize_{};
    Vector2 rawTarget_{};
    Vector2 target_{};
    Vector2 offset_{};
    float follow_ = 8.0f;
    float shakeTime_ = 0.0f;
    float shakeDuration_ = 0.0f;
    float shakeAmp_ = 0.0f;
    std::mt19937 rng_{20261217u};
};

}  // namespace zszm