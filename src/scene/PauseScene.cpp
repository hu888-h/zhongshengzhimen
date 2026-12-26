#include "scene/PauseScene.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string_view>

#include "app/Game.h"
#include "core/Config.h"
#include "core/Fonts.h"
#include "core/Input.h"
#include "scene/SettingsScene.h"
#include "scene/TitleScene.h"

namespace zszm {

namespace {

constexpr Color kIvory = {244, 240, 223, 255};
constexpr Color kAccent = {124, 245, 196, 255};

Color Alpha(Color c, float a) { return Fade(c, std::clamp(a, 0.0f, 1.0f)); }

void DrawFilledTriangle(Vector2 a, Vector2 b, Vector2 c, Color color) {
    const float cross = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
    if (cross >= 0.0f) DrawTriangle(a, b, c, color);
    else DrawTriangle(a, c, b, color);
}

}  // namespace

void PauseScene::OnEnter(Game& game) {
    (void)game;
    selected_ = 0;
    t_ = 0.0f;
}

void PauseScene::Update(Game& game, float dt) {
    t_ += dt;
    InputMap& input = InputMap::Instance();

    if (input.Pressed(Action::Pause)) {
        game.PopScene();
        return;
    }
    if (input.Pressed(Action::MoveUp)) selected_ = (selected_ + kItemCount - 1) % kItemCount;
    if (input.Pressed(Action::MoveDown)) selected_ = (selected_ + 1) % kItemCount;
    if (input.Pressed(Action::Confirm)) {
        switch (selected_) {
            case 0: game.PopScene(); break;
            case 1: game.PushScene(std::make_unique<SettingsScene>()); break;
            case 2: game.ResetScene(std::make_unique<TitleScene>()); break;
            default: game.RequestQuit(); break;
        }
    }
}

void PauseScene::Draw(const Game& game) {
    (void)game;
    const Font ui = Fonts::Instance().ui();
    const float W = static_cast<float>(kScreenWidth);
    const float H = static_cast<float>(kScreenHeight);
    const float appear = std::clamp(t_ / 0.15f, 0.0f, 1.0f);

    // 压暗下层世界画面
    DrawRectangle(0, 0, kScreenWidth, kScreenHeight, Color{0, 0, 0, 150});

    const float panelW = 460.0f;
    const float panelH = 448.0f;
    const Rectangle panel{(W - panelW) * 0.5f, (H - panelH) * 0.5f, panelW, panelH};

    DrawRectangleRounded(panel, 0.05f, 8, Color{8, 24, 20, static_cast<unsigned char>(238.0f * appear)});
    DrawRectangleRoundedLinesEx(panel, 0.05f, 8, 1.5f, Alpha(kAccent, 0.45f * appear));
    DrawRectangle(static_cast<int>(panel.x) + 40, static_cast<int>(panel.y) + 114,
                  static_cast<int>(panelW) - 80, 2, Alpha(kAccent, 0.35f * appear));

    const float titleW = MeasureTextF(ui, pause_text::kTitle, 46.0f, 6.0f);
    DrawTextF(ui, pause_text::kTitle, panel.x + (panelW - titleW) * 0.5f, panel.y + 32.0f, 46.0f, 6.0f,
              Alpha(kIvory, appear));
    const float subW = MeasureTextF(ui, pause_text::kSubtitle, 16.0f, 1.5f);
    DrawTextF(ui, pause_text::kSubtitle, panel.x + (panelW - subW) * 0.5f, panel.y + 90.0f, 16.0f, 1.5f,
              Alpha(kAccent, 0.72f * appear));

    const std::string_view items[kItemCount] = {pause_text::kItemResume, pause_text::kItemSettings,
                                                pause_text::kItemTitle, pause_text::kItemQuit};
    for (int i = 0; i < kItemCount; ++i) {
        const float iy = panel.y + 140.0f + static_cast<float>(i) * 58.0f;
        const bool sel = i == selected_;
        if (sel) {
            const Rectangle hl{panel.x + 48.0f, iy - 7.0f, panelW - 96.0f, 50.0f};
            DrawRectangleRounded(hl, 0.35f, 8, Alpha(kAccent, 0.14f * appear));
            DrawRectangleRoundedLinesEx(hl, 0.35f, 8, 1.2f, Alpha(kAccent, 0.55f * appear));
            const float ay = iy + 18.0f + std::sin(t_ * 5.0f) * 1.5f;
            DrawFilledTriangle(Vector2{panel.x + 66.0f, ay - 7.0f}, Vector2{panel.x + 66.0f, ay + 7.0f},
                               Vector2{panel.x + 78.0f, ay}, kAccent);
        }
        const float tw = MeasureTextF(ui, items[i], 28.0f, 2.0f);
        DrawTextF(ui, items[i], panel.x + (panelW - tw) * 0.5f, iy, 28.0f, 2.0f,
                  sel ? Alpha(kIvory, appear) : Alpha(kIvory, 0.58f * appear));
    }

    const float hintW = MeasureTextF(ui, pause_text::kHint, 16.0f, 1.0f);
    DrawTextF(ui, pause_text::kHint, panel.x + (panelW - hintW) * 0.5f, panel.y + panelH - 46.0f, 16.0f, 1.0f,
              Alpha(kIvory, 0.5f * appear));
}

void PauseScene::PrintDiagnostics() const {
    std::printf("[smoke] scene=Pause selected=%d\n", selected_);
}

}  // namespace zszm