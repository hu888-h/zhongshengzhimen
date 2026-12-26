#pragma once

#include <memory>
#include <string>
#include <vector>

#include "app/Scene.h"

namespace zszm {

// 对话语气（决定姓名牌 / 头像配色）
namespace dialogue_tone {
inline constexpr int kSystem = 0;
inline constexpr int kXiaohei = 1;
inline constexpr int kXiaobai = 2;
inline constexpr int kAgen = 3;
inline constexpr int kShanxin = 4;
inline constexpr int kNpc = 5;
inline constexpr int kRed = 6;
inline constexpr int kBoss = 7;
inline constexpr int kWuxian = 8;
}  // namespace dialogue_tone

struct DialogueLine {
    std::string speaker;
    std::string text;
    int tone = dialogue_tone::kSystem;
};

struct DialogueOption {
    std::string text;
    int value = 0;
};

struct DialogueScript {
    std::string title;  // 可选：对话框左上角小标题
    std::vector<DialogueLine> lines;
    std::vector<DialogueOption> options;  // 可选：最后一行之后出现
};

struct DialogueResult {
    bool done = false;
    int choice = -1;
};

// 对话覆盖层（M5-4）：打字机文本、说话人配色头像、可选项（W/S + Enter）
class DialogueScene final : public Scene {
public:
    DialogueScene(DialogueScript script, std::shared_ptr<DialogueResult> out);

    bool IsOverlay() const override { return true; }
    void OnEnter(Game& game) override;
    void Update(Game& game, float dt) override;
    void Draw(const Game& game) override;
    void PrintDiagnostics() const override;

private:
    void LayoutCurrentLine();
    void Finish(Game& game, int choice);

    DialogueScript script_;
    std::shared_ptr<DialogueResult> out_;
    int lineIndex_ = 0;
    float revealed_ = 0.0f;  // 已显示码点数
    float total_ = 0.0f;     // 当前行总码点数
    float t_ = 0.0f;
    int selected_ = 0;
    bool choosing_ = false;
    std::vector<int> lineCps_;
    std::vector<std::string> wrapped_;
    int totalLines_ = 1;
};

}  // namespace zszm