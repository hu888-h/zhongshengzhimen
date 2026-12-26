#include "entity/Animator.h"

#include <algorithm>
#include <cmath>

namespace zszm {

void Animator::Play(std::string_view clip, float duration, int frames, bool loop) {
    if (clip_ == clip && loop_ == loop && !loop && !finished_ && duration_ == duration) return;
    clip_.assign(clip);
    duration_ = std::max(duration, 0.001f);
    frames_ = std::max(frames, 1);
    loop_ = loop;
    time_ = 0.0f;
    finished_ = false;
}

void Animator::Update(float dt) {
    if (finished_) return;
    time_ += dt;
    if (time_ >= duration_) {
        if (loop_) {
            time_ = std::fmod(time_, duration_);
        } else {
            time_ = duration_;
            finished_ = true;
        }
    }
}

float Animator::Normalized() const {
    return duration_ > 1e-5f ? std::clamp(time_ / duration_, 0.0f, 1.0f) : 0.0f;
}

int Animator::Frame() const {
    const float k = Normalized();
    const int f = static_cast<int>(k * static_cast<float>(frames_));
    return std::clamp(f, 0, frames_ - 1);
}

}  // namespace zszm