#pragma once

#include <string>
#include <string_view>

namespace zszm {

// 轻量动画播放器：按命名片段（idle / run / attack1 / dodge / hurt / dead …）推进时间与帧号。
// M2 的占位美术由程序按片段 + 归一化进度绘制（不依赖外部图集）；M6 换成 spritesheet 帧时接口不变。
class Animator {
public:
    // 播放片段：duration 秒、frames 帧；loop=false 时播完 finished()=true
    void Play(std::string_view clip, float duration, int frames, bool loop);
    void Update(float dt);

    bool Is(std::string_view clip) const { return clip_ == clip; }
    const std::string& clip() const { return clip_; }
    float time() const { return time_; }
    float duration() const { return duration_; }
    float Normalized() const;  // 0..1 进度
    int Frame() const;         // 0..frames-1
    int frame_count() const { return frames_; }
    bool loop() const { return loop_; }
    bool Finished() const { return finished_; }

private:
    std::string clip_ = "idle";
    float time_ = 0.0f;
    float duration_ = 1.0f;
    int frames_ = 1;
    bool loop_ = true;
    bool finished_ = false;
};

}  // namespace zszm