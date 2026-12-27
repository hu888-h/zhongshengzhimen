#pragma once

#include <string_view>

#include "app/Scene.h"

namespace zszm {

namespace pause_text {
inline constexpr std::string_view kTitle = "暂停";
inline constexpr std::string_view kSubtitle = "众生之门 · M8 优化与扩展";
inline constexpr std::string_view kItemResume = "继续游戏";
inline constexpr std::string_view kItemSettings = "设置";
inline constexpr std::string_view kItemTitle = "返回标题";
inline constexpr std::string_view kItemQuit = "退出游戏";
inline constexpr std::string_view kHint = "W/S 选择 · Enter 确认 · Esc 继续";

inline constexpr std::string_view kUiTexts[] = {kTitle, kSubtitle, kItemResume, kItemSettings, kItemTitle, kItemQuit,
                                                 kHint};
}  // namespace pause_text

// 暂停菜单（覆盖层）：继续游戏 / 设置 / 返回标题 / 退出游戏
class PauseScene final : public Scene {
public:
    bool IsOverlay() const override { return true; }

    void OnEnter(Game& game) override;
    void Update(Game& game, float dt) override;
    void Draw(const Game& game) override;
    void PrintDiagnostics() const override;

private:
    static constexpr int kItemCount = 4;
    int selected_ = 0;
    float t_ = 0.0f;
};

}  // namespace zszm