#pragma once

#include <string_view>

#include "app/Scene.h"

namespace zszm {

namespace ending_text {
inline constexpr std::string_view kTitle = "众生之门 · 尾声";
inline constexpr std::string_view kBeatHeader = "尾声";
inline constexpr std::string_view kPrompt = "Enter 返回标题";
inline constexpr std::string_view kSkipHint = "Enter 继续 · Esc 跳过";

struct EndingBeat {
    std::string_view speaker;
    std::string_view text;
    int tone = 0;
};

// 结局对话：无限登场 → 宣告任务失败 → 小黑回答（DESIGN §2.3 尾声 / §6.3）
inline constexpr EndingBeat kBeats[] = {
    {"无限", "任务失败了。", 8},
    {"无限", "不过……你想过没有，你真正想要的是什么？", 8},
    {"小黑", "……我想和小白一起读书。", 1},
    {"无限", "那就回去吧。", 8},
};

// 结局字幕
inline constexpr std::string_view kCredits[] = {
    "众生之门 · 完",
    "",
    "—— 制作 ——",
    "同人 2D 俯视角动作游戏",
    "C++20 · raylib 5.5",
    "",
    "—— 登场角色 ——",
    "小黑　小白　阿根　山新",
    "云栖镇长　杂货商人　守卫",
    "赤练　鬼针　赤霄　墨白　青岚　钧天",
    "无限",
    "",
    "—— 原作 ——",
    "《罗小黑战记》 木头 / 寒木春华",
    "本作仅为同人练习作品，非商业用途",
    "",
    "感谢游玩",
    "",
};

inline constexpr std::string_view kUiTexts[] = {
    kTitle, kBeatHeader, kPrompt, kSkipHint,
    "无限", "小黑", "任务失败了。", "不过……你想过没有，你真正想要的是什么？", "……我想和小白一起读书。",
    "那就回去吧。", "众生之门 · 完", "—— 制作 ——", "同人 2D 俯视角动作游戏", "C++20 · raylib 5.5",
    "—— 登场角色 ——", "小黑　小白　阿根　山新", "云栖镇长　杂货商人　守卫",
    "赤练　鬼针　赤霄　墨白　青岚　钧天", "—— 原作 ——", "《罗小黑战记》 木头 / 寒木春华",
    "本作仅为同人练习作品，非商业用途", "感谢游玩", "结局字幕已播放完毕 · 主线「执行者考核·第三项」完成",
};
}  // namespace ending_text

// 结局画面（M5-9）：无限登场 → 对话 → 字幕 → 返回标题
class EndingScene final : public Scene {
public:
    EndingScene() = default;

    void OnEnter(Game& game) override;
    void Update(Game& game, float dt) override;
    void Draw(const Game& game) override;
    void PrintDiagnostics() const override;

private:
    enum class Stage { Beats = 0, Credits, Done };
    Stage stage_ = Stage::Beats;
    int beatIndex_ = 0;
    float beatT_ = 0.0f;
    float t_ = 0.0f;
    float creditsY_ = 0.0f;
};

}  // namespace zszm