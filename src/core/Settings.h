#pragma once

#include <array>
#include <string>

#include "core/Input.h"

namespace zszm {

// M6 设置：音量（主 / 音效 / 音乐）、显示模式（窗口 / 全屏）、小地图开关、键位重绑定
// 持久化到 <exe>/settings.json；启动时在 InputMap::LoadDefaults() 之后调用 ApplyBindings()
class Settings {
public:
    static Settings& Instance();

    void Load();  // 读取 settings.json（不存在 / 损坏则使用默认值）
    bool Save() const;
    bool Exists() const;

    // 启动流程：Load() → InputMap::LoadDefaults() → ApplyBindings() → ApplyAudio() → ApplyDisplay()
    void ApplyBindings() const;  // 把自定义键位写回 InputMap
    void ApplyAudio() const;     // Assets：音效主音量 = master×sfx，BGM 音量 = master×music
    void ApplyDisplay() const;   // 窗口全屏状态与 fullscreen 对齐

    float master() const { return master_; }
    float sfx() const { return sfx_; }
    float music() const { return music_; }
    bool fullscreen() const { return fullscreen_; }
    bool minimap() const { return minimap_; }
    bool custom_bindings() const { return hasBindings_; }

    void SetMaster(float v);  // 0..1（自动 clamp、应用音频并写盘）
    void SetSfx(float v);
    void SetMusic(float v);
    void SetFullscreen(bool on);
    void SetMinimap(bool on);

    // 把 action 的主键位改为 key（从其余可重绑定动作的槽位中清除同键冲突），并写盘
    void Rebind(Action action, int key);
    void ResetBindings();  // 恢复默认键位并写盘

    std::string PathString() const;

private:
    Settings() = default;
    Settings(const Settings&) = delete;
    Settings& operator=(const Settings&) = delete;

    float master_ = 0.8f;
    float sfx_ = 0.85f;
    float music_ = 0.6f;
    bool fullscreen_ = false;
    bool minimap_ = true;
    bool hasBindings_ = false;
    std::array<std::array<int, 2>, kRebindableCount> customBindings_{};
};

}  // namespace zszm