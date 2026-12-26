#include "world/CameraController.h"

#include <algorithm>
#include <cmath>

namespace zszm {

CameraController::CameraController() = default;

void CameraController::Configure(Vector2 mapPixelSize, Vector2 viewSize) {
    mapSize_ = mapPixelSize;
    viewSize_ = viewSize;
    target_ = ClampTarget(target_);
}

Vector2 CameraController::ClampTarget(Vector2 p) const {
    auto clampAxis = [](float v, float view, float map) {
        if (map <= view) return map * 0.5f;
        const float half = view * 0.5f;
        return std::clamp(v, half, map - half);
    };
    return Vector2{clampAxis(p.x, viewSize_.x, mapSize_.x), clampAxis(p.y, viewSize_.y, mapSize_.y)};
}

void CameraController::SnapTo(Vector2 worldPos) {
    rawTarget_ = worldPos;
    target_ = ClampTarget(worldPos);
    offset_ = Vector2{0.0f, 0.0f};
    shakeTime_ = 0.0f;
    shakeDuration_ = 0.0f;
    shakeAmp_ = 0.0f;
}

void CameraController::Shake(float amplitude, float duration) {
    if (duration <= 0.0f || amplitude <= 0.0f) return;
    const float remainingRatio = shakeDuration_ > 0.0f ? shakeTime_ / shakeDuration_ : 0.0f;
    if (duration >= shakeTime_ || amplitude >= shakeAmp_ * remainingRatio) {
        shakeAmp_ = amplitude;
        shakeDuration_ = duration;
        shakeTime_ = duration;
    }
}

void CameraController::Update(float dt) {
    // 指数平滑跟随（与帧率无关）
    const Vector2 desired = ClampTarget(rawTarget_);
    const float k = 1.0f - std::exp(-follow_ * dt);
    target_.x += (desired.x - target_.x) * k;
    target_.y += (desired.y - target_.y) * k;
    target_ = ClampTarget(target_);

    // 震屏：线性衰减的随机偏移
    if (shakeTime_ > 0.0f) {
        shakeTime_ -= dt;
        if (shakeTime_ <= 0.0f) {
            shakeTime_ = 0.0f;
            shakeDuration_ = 0.0f;
            shakeAmp_ = 0.0f;
            offset_ = Vector2{0.0f, 0.0f};
        } else {
            const float falloff = shakeTime_ / shakeDuration_;
            const float amp = shakeAmp_ * falloff;
            std::uniform_real_distribution<float> dist(-1.0f, 1.0f);
            offset_ = Vector2{dist(rng_) * amp, dist(rng_) * amp};
        }
    }
}

Camera2D CameraController::Camera() const {
    Camera2D cam{};
    cam.target = Vector2{std::round(target_.x), std::round(target_.y)};
    cam.offset = Vector2{viewSize_.x * 0.5f + std::round(offset_.x),
                         viewSize_.y * 0.5f + std::round(offset_.y)};
    cam.rotation = 0.0f;
    cam.zoom = 1.0f;
    return cam;
}

}  // namespace zszm