#include "scene/DeathScene.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

#include "app/Game.h"
#include "core/Config.h"
#include "core/Fonts.h"
#include "core/Input.h"
#include "scene/TitleScene.h"
#include "scene/WorldScene.h"

namespace zszm {

namespace {

constexpr Color kIvory = {244, 240, 223, 255};
constexpr Color kDanger = {236, 120, 108, 255};
constexpr Color kAccent = {124, 245, 196, 255};

Color Alpha(Color c, float a) { return Fade(c, std::clamp(a, 0.0f, 1.0f)); }

}  // namespace

DeathScene::DeathScene(DeathSummary summary) : summary_(summary) {}

void DeathScene::OnEnter(Game& game) {
    (void)game;
    t_ = 0.0f;
}

void DeathScene::Update(Game& game, float dt) {
    t_ += dt;
    InputMap& input = InputMap::Instance();
    if (input.Pressed(Action::Confirm)) {
        game.ResetScene(std::make_unique<WorldScene>());
    } else if (input.Pressed(Action::Pause)) {
        game.ResetScene(std::make_unique<TitleScene>());
    }
}

void DeathScene::Draw(const Game& game) {
    (void)game;
    const Font ui = Fonts::Instance().ui();
    const float W = static_cast<float>(kScreenWidth);
    const float H = static_cast<float>(kScreenHeight);
    const float appear = std::clamp(t_ / 0.4f, 0.0f, 1.0f);

    // 暗红渐变夜幕
    DrawRectangleGradientV(0, 0, kScreenWidth, 380, Color{28, 8, 10, 255}, Color{14, 5, 6, 255});
    DrawRectangleGradientV(0, 380, kScreenWidth, kScreenHeight - 380, Color{14, 5, 6, 255}, Color{6, 3, 4, 255});
    DrawCircleGradient(static_cast<int>(W * 0.5f), static_cast<int>(H * 0.36f), 300.0f,
                       Alpha(kDanger, 0.10f * appear), Alpha(kDanger, 0.0f));

    // 标题
    const float titleW = MeasureTextF(ui, death_text::kTitle, 78.0f, 10.0f);
    DrawTextF(ui, death_text::kTitle, (W - titleW) * 0.5f, 214.0f, 78.0f, 10.0f, Alpha(kIvory, appear));
    DrawRectangleGradientH(static_cast<int>(W * 0.5f - 210.0f), 322, 420, 2,
                           Alpha(kDanger, 0.0f), Alpha(kDanger, 0.9f * appear));
    DrawRectangleGradientH(static_cast<int>(W * 0.5f - 210.0f), 322, 420, 2,
                           Alpha(kDanger, 0.9f * appear), Alpha(kDanger, 0.0f));

    const float subW = MeasureTextF(ui, death_text::kSubtitle, 26.0f, 2.0f);
    DrawTextF(ui, death_text::kSubtitle, (W - subW) * 0.5f, 352.0f, 26.0f, 2.0f, Alpha(kDanger, 0.92f * appear));

    // 死亡归零：归零前后数据（等级 / 经验池 / 灵石）
    const std::string lossText = TextFormat(std::string(death_text::kLossLine).c_str(), summary_.level,
                                            summary_.xpPool, summary_.spirit);
    const float lossW = MeasureTextF(ui, lossText, 22.0f, 1.2f);
    DrawTextF(ui, lossText, (W - lossW) * 0.5f, 404.0f, 22.0f, 1.2f, Alpha(kIvory, 0.92f * appear));

    const float bodyW = MeasureTextF(ui, death_text::kKeptLine, 17.0f, 1.0f);
    DrawTextF(ui, death_text::kKeptLine, (W - bodyW) * 0.5f, 446.0f, 17.0f, 1.0f, Alpha(kIvory, 0.52f * appear));

    // M6：死亡写档反馈
    if (summary_.savedSlot >= 0) {
        const std::string savedText = TextFormat(std::string(death_text::kSavedLine).c_str(), summary_.savedSlot + 1);
        const float savedW = MeasureTextF(ui, savedText, 18.0f, 1.0f);
        DrawTextF(ui, savedText, (W - savedW) * 0.5f, 484.0f, 18.0f, 1.0f, Alpha(kAccent, 0.85f * appear));
    } else {
        const float noSaveW = MeasureTextF(ui, death_text::kNoSaveLine, 17.0f, 1.0f);
        DrawTextF(ui, death_text::kNoSaveLine, (W - noSaveW) * 0.5f, 484.0f, 17.0f, 1.0f,
                  Alpha(kIvory, 0.42f * appear));
    }

    const float pulse = 0.6f + 0.4f * std::sin(t_ * 3.2f);
    const float promptW = MeasureTextF(ui, death_text::kPrompt, 22.0f, 1.5f);
    DrawTextF(ui, death_text::kPrompt, (W - promptW) * 0.5f, 566.0f, 22.0f, 1.5f,
              Alpha(kAccent, (0.55f + 0.4f * pulse) * appear));
}

void DeathScene::PrintDiagnostics() const {
    std::printf("[smoke] scene=Death from-level=%d from-xp=%d from-spirit=%d kills=%d saved-slot=%d\n", summary_.level,
                summary_.xpPool, summary_.spirit, summary_.kills, summary_.savedSlot);
}

}  // namespace zszm