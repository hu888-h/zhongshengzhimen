#pragma once

#include <string_view>
#include <vector>

#include "app/Scene.h"

namespace zszm {

// 标题画面用到的全部文本（同时供字体加载扫描码点）
namespace title_text {

inline constexpr std::string_view kTitle = "众生之门";
inline constexpr std::string_view kTag = "罗小黑战记 · 同人游戏";
inline constexpr std::string_view kEnglish = "GATE OF ALL BEINGS";
inline constexpr std::string_view kQuote = "本游戏所有有意识的生物，均由玩家扮演。";
inline constexpr std::string_view kRule = "击杀玩家获得其 30% 经验 · 死亡即归零";
inline constexpr std::string_view kMenuStart = "开始游戏";
inline constexpr std::string_view kMenuLoad = "读取存档";
inline constexpr std::string_view kMenuSettings = "设置";
inline constexpr std::string_view kMenuQuit = "退出游戏";
inline constexpr std::string_view kPromptEnter = "按 Enter 或 空格 开始";
inline constexpr std::string_view kPromptEsc = "Esc 退出";
inline constexpr std::string_view kMenuHint = "W/S 选择 · Enter 确认 · Esc 退出";
inline constexpr std::string_view kFooter = "v0.8.0 · M7 测试与发布";

inline constexpr std::string_view kTitleTexts[] = {kTitle};

inline constexpr std::string_view kUiTexts[] = {
    kTitle, kTag, kEnglish, kQuote, kRule, kMenuStart, kMenuLoad, kMenuSettings, kMenuQuit,
    kPromptEnter, kPromptEsc, kMenuHint, kFooter,
};

}  // namespace title_text

// 标题画面（M0 夜景光门 + M6 主菜单：开始游戏 / 读取存档 / 设置 / 退出游戏）
class TitleScene final : public Scene {
public:
    void OnEnter(Game& game) override;
    void Update(Game& game, float dt) override;
    void Draw(const Game& game) override;
    void PrintDiagnostics() const override;

private:
    struct Mote {
        float baseX = 0.0f;
        float y = 0.0f;
        float radius = 1.0f;
        float vy = 0.0f;
        float swayAmp = 0.0f;
        float swayFreq = 0.0f;
        float phase = 0.0f;
        float alpha = 0.5f;
        float twinkleFreq = 1.0f;
        int kind = 0;  // 0 = 青绿，1 = 暖白
    };

    void DrawBackdrop() const;
    void DrawStars() const;
    void DrawMotes() const;
    void DrawMenu(float alpha) const;

    static constexpr int kMenuCount = 4;
    std::vector<Mote> motes_;
    int selected_ = 0;
    float t_ = 0.0f;
};

}  // namespace zszm