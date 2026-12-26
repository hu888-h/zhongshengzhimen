#include "scene/EndingScene.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>

#include "app/Game.h"
#include "core/Assets.h"
#include "core/Fonts.h"
#include "core/Input.h"
#include "scene/TitleScene.h"
#include "system/WorldPersist.h"

namespace zszm {

namespace {

constexpr float kW = 1280.0f;
constexpr float kH = 720.0f;
constexpr float kBeatDuration = 2.9f;
constexpr float kCreditsSpeed = 62.0f;
constexpr float kCreditsLineH = 42.0f;

Color WithAlpha(Color c, float a) {
    return Color{c.r, c.g, c.b, static_cast<unsigned char>(std::clamp(a, 0.0f, 1.0f) * 255.0f)};
}

Color BeatColor(int tone) {
    switch (tone) {
        case 8: return {176, 214, 255, 255};   // 无限
        case 1: return {124, 245, 196, 255};   // 小黑
        default: return {236, 232, 220, 255};
    }
}

// 星点背景（确定性伪随机）
void DrawBackdrop(Font ui, float t) {
    DrawRectangleGradientV(0, 0, static_cast<int>(kW), static_cast<int>(kH), {8, 10, 18, 255},
                           {16, 20, 34, 255});
    for (int i = 0; i < 64; ++i) {
        const float fx = static_cast<float>((i * 197) % 1280);
        const float fy = static_cast<float>((i * 131) % 720);
        const float tw = 0.35f + 0.45f * std::sin(t * (0.6f + 0.08f * static_cast<float>(i % 7)) + i);
        DrawCircleV({fx, fy + std::sin(t * 0.4f + i) * 6.0f}, (i % 5 == 0) ? 2.2f : 1.3f,
                    WithAlpha({180, 206, 255, 255}, tw * 0.55f));
    }
    // 光门
    const Vector2 door{260.0f, 360.0f};
    const float pulse = 0.55f + 0.25f * std::sin(t * 1.6f);
    DrawRing(door, 96.0f, 104.0f, 0.0f, 360.0f, 64, WithAlpha({150, 220, 200, 255}, pulse));
    DrawRing(door, 60.0f, 76.0f, 0.0f, 360.0f, 48, WithAlpha({140, 200, 255, 255}, pulse * 0.6f));
    DrawCircleV(door, 44.0f, WithAlpha({60, 110, 120, 255}, 0.35f + 0.15f * pulse));
    (void)ui;
}

// 无限：长风衣 + 宽檐帽 + 手中绿光
void DrawWuxian(float t) {
    const float x = 720.0f;
    const float baseY = 548.0f;
    const Color coat{22, 26, 38, 255};
    const Color rim{176, 214, 255, 255};
    // 风衣（下摆微摆）
    const float sway = 4.0f * std::sin(t * 1.3f);
    const Vector2 p1{x - 38.0f, baseY - 150.0f};
    const Vector2 p2{x + 38.0f, baseY - 150.0f};
    const Vector2 p3{x + 74.0f + sway, baseY};
    const Vector2 p4{x - 74.0f - sway, baseY};
    DrawTriangle(p1, p2, p3, coat);
    DrawTriangle(p1, p3, p4, coat);
    DrawLineEx(p1, p4, 2.5f, WithAlpha(rim, 0.55f));
    DrawLineEx(p2, p3, 2.5f, WithAlpha(rim, 0.55f));
    // 头 + 帽
    DrawCircleV({x, baseY - 178.0f}, 24.0f, {236, 214, 196, 255});
    DrawRectangle(static_cast<int>(x - 46.0f), static_cast<int>(baseY - 222.0f), 92, 12, {28, 32, 46, 255});
    DrawRectangle(static_cast<int>(x - 24.0f), static_cast<int>(baseY - 244.0f), 48, 26, {28, 32, 46, 255});
    DrawLineEx({x - 46.0f, baseY - 210.0f}, {x + 46.0f, baseY - 210.0f}, 2.5f, WithAlpha(rim, 0.6f));
    // 眼睛（温和的弧线）
    DrawLineEx({x - 11.0f, baseY - 180.0f}, {x - 4.0f, baseY - 177.0f}, 2.0f, {40, 40, 50, 255});
    DrawLineEx({x + 11.0f, baseY - 180.0f}, {x + 4.0f, baseY - 177.0f}, 2.0f, {40, 40, 50, 255});
    // 手中绿光
    const Vector2 orb{x - 58.0f, baseY - 122.0f};
    const float orbPulse = 0.6f + 0.3f * std::sin(t * 2.8f);
    DrawCircleV(orb, 30.0f, WithAlpha({124, 245, 196, 255}, 0.14f * orbPulse));
    DrawCircleV(orb, 13.0f, WithAlpha({124, 245, 196, 255}, 0.85f * orbPulse + 0.15f));
    DrawCircleV(orb, 6.0f, {230, 255, 244, 255});
}

}  // namespace

void EndingScene::OnEnter(Game& game) {
    (void)game;
    stage_ = Stage::Beats;
    beatIndex_ = 0;
    beatT_ = 0.0f;
    t_ = 0.0f;
    creditsY_ = kH;
    std::vector<std::string_view> texts;
    for (std::string_view s : ending_text::kUiTexts) texts.push_back(s);
    texts.push_back("感谢游玩");
    Fonts::Instance().EnsureUiTexts(texts);
    // M6：尾声切回宁静的小镇 BGM
    Assets::Instance().PlayBgm("town", "bgm/town.wav");
}

void EndingScene::Update(Game& game, float dt) {
    t_ += dt;
    InputMap& input = InputMap::Instance();
    const int beatCount = static_cast<int>(sizeof(ending_text::kBeats) / sizeof(ending_text::kBeats[0]));

    if (stage_ == Stage::Beats) {
        beatT_ += dt;
        if (beatT_ >= kBeatDuration) {
            beatT_ = 0.0f;
            beatIndex_ += 1;
            if (beatIndex_ >= beatCount) {
                stage_ = Stage::Credits;
                creditsY_ = kH;
            }
        }
        if (input.Pressed(Action::Confirm) || input.Pressed(Action::Interact)) {
            beatT_ = 0.0f;
            beatIndex_ += 1;
            if (beatIndex_ >= beatCount) {
                stage_ = Stage::Credits;
                creditsY_ = kH;
            }
        } else if (input.Pressed(Action::Pause)) {
            stage_ = Stage::Done;
        }
        return;
    }

    if (stage_ == Stage::Credits) {
        creditsY_ -= kCreditsSpeed * dt;
        const int lines = static_cast<int>(sizeof(ending_text::kCredits) / sizeof(ending_text::kCredits[0]));
        const float endY = creditsY_ + static_cast<float>(lines) * kCreditsLineH;
        if (endY < 120.0f) stage_ = Stage::Done;
        if (input.Pressed(Action::Confirm) || input.Pressed(Action::Interact) ||
            input.Pressed(Action::Pause)) {
            stage_ = Stage::Done;
        }
        return;
    }

    // Done：返回标题画面
    if (input.Pressed(Action::Confirm) || input.Pressed(Action::Pause) ||
        input.Pressed(Action::Interact)) {
        world_respawn::Clear();
        game.ReplaceScene(std::make_unique<TitleScene>());
    }
}

void EndingScene::Draw(const Game& game) {
    (void)game;
    Font ui = Fonts::Instance().ui();
    DrawBackdrop(ui, t_);

    if (stage_ == Stage::Beats) {
        DrawWuxian(t_);
        const int beatCount = static_cast<int>(sizeof(ending_text::kBeats) / sizeof(ending_text::kBeats[0]));
        const int idx = std::clamp(beatIndex_, 0, beatCount - 1);
        const ending_text::EndingBeat& beat = ending_text::kBeats[idx];
        const float fadeIn = std::clamp(beatT_ / 0.35f, 0.0f, 1.0f);
        const float fadeOut = std::clamp((kBeatDuration - beatT_) / 0.35f, 0.0f, 1.0f);
        const float a = std::min(fadeIn, fadeOut);
        const Color col = BeatColor(beat.tone);
        const float slide = (1.0f - fadeIn) * 14.0f;

        const float spW = MeasureTextF(ui, beat.speaker, 22.0f, 3.0f);
        DrawTextF(ui, beat.speaker, (kW - spW) * 0.5f, 208.0f + slide, 22.0f, 3.0f, WithAlpha(col, 0.85f * a));
        const float tw = MeasureTextF(ui, beat.text, 36.0f, 2.0f);
        DrawTextF(ui, beat.text, (kW - tw) * 0.5f, 258.0f + slide, 36.0f, 2.0f, WithAlpha({244, 244, 238, 255}, 0.96f * a));

        const float hw = MeasureTextF(ui, ending_text::kBeatHeader, 16.0f, 4.0f);
        DrawTextF(ui, ending_text::kBeatHeader, (kW - hw) * 0.5f, 84.0f, 16.0f, 4.0f,
                  WithAlpha({190, 204, 226, 255}, 0.55f));
        // 进度点
        for (int i = 0; i < beatCount; ++i) {
            const float dx = kW * 0.5f + (static_cast<float>(i) - static_cast<float>(beatCount - 1) * 0.5f) * 22.0f;
            DrawCircleV({dx, 636.0f}, i == idx ? 4.5f : 3.0f,
                        WithAlpha(i <= idx ? col : Color{120, 130, 150, 255}, i == idx ? 0.95f : 0.45f));
        }
        const float sw = MeasureTextF(ui, ending_text::kSkipHint, 15.0f, 1.0f);
        DrawTextF(ui, ending_text::kSkipHint, (kW - sw) * 0.5f, 676.0f, 15.0f, 1.0f,
                  WithAlpha({200, 210, 225, 255}, 0.55f));
        return;
    }

    if (stage_ == Stage::Credits) {
        const int lines = static_cast<int>(sizeof(ending_text::kCredits) / sizeof(ending_text::kCredits[0]));
        for (int i = 0; i < lines; ++i) {
            const std::string_view line = ending_text::kCredits[i];
            if (line.empty()) continue;
            const float y = creditsY_ + static_cast<float>(i) * kCreditsLineH;
            if (y < -50.0f || y > kH + 10.0f) continue;
            const bool headline = (i == 0 || line == "感谢游玩" || line.rfind("——", 0) == 0);
            const float fs = headline ? 34.0f : 25.0f;
            const float sp = headline ? 5.0f : 2.0f;
            const float w = MeasureTextF(ui, line, fs, sp);
            const Color col = (i == 0) ? Color{124, 245, 196, 255}
                                       : (line.rfind("——", 0) == 0 ? Color{255, 214, 110, 255}
                                                                   : Color{236, 236, 228, 255});
            const float edgeFade = std::clamp((y - 20.0f) / 90.0f, 0.0f, 1.0f) *
                                   std::clamp((kH - 40.0f - y) / 90.0f, 0.0f, 1.0f);
            DrawTextF(ui, line, (kW - w) * 0.5f, y, fs, sp, WithAlpha(col, 0.92f * edgeFade));
        }
        const float sw = MeasureTextF(ui, ending_text::kSkipHint, 15.0f, 1.0f);
        DrawTextF(ui, ending_text::kSkipHint, (kW - sw) * 0.5f, 684.0f, 15.0f, 1.0f,
                  WithAlpha({200, 210, 225, 255}, 0.5f));
        return;
    }

    // Done
    const float appear = std::clamp(t_ * 0.0f + 1.0f, 0.0f, 1.0f);
    const float tw = MeasureTextF(ui, ending_text::kTitle, 64.0f, 10.0f);
    DrawTextF(ui, ending_text::kTitle, (kW - tw) * 0.5f, 236.0f, 64.0f, 10.0f, WithAlpha({244, 240, 223, 255}, appear));
    const float bw = MeasureTextF(ui, "感谢游玩", 30.0f, 6.0f);
    DrawTextF(ui, "感谢游玩", (kW - bw) * 0.5f, 356.0f, 30.0f, 6.0f, WithAlpha({124, 245, 196, 255}, 0.9f));
    const float cw = MeasureTextF(ui, "结局字幕已播放完毕 · 主线「执行者考核·第三项」完成", 19.0f, 1.0f);
    DrawTextF(ui, "结局字幕已播放完毕 · 主线「执行者考核·第三项」完成", (kW - cw) * 0.5f, 418.0f, 19.0f, 1.0f,
              WithAlpha({220, 224, 234, 255}, 0.72f));
    const float pulse = 0.6f + 0.4f * std::sin(t_ * 4.0f);
    const float pw = MeasureTextF(ui, ending_text::kPrompt, 24.0f, 2.0f);
    DrawTextF(ui, ending_text::kPrompt, (kW - pw) * 0.5f, 560.0f, 24.0f, 2.0f,
              WithAlpha({244, 240, 223, 255}, pulse));
}

void EndingScene::PrintDiagnostics() const {
    const int beatCount = static_cast<int>(sizeof(ending_text::kBeats) / sizeof(ending_text::kBeats[0]));
    const char* stage = stage_ == Stage::Beats ? "Beats" : (stage_ == Stage::Credits ? "Credits" : "Done");
    std::printf("[smoke] scene=Ending stage=%s beat=%d/%d beat_t=%.2f t=%.2f\n", stage,
                std::min(beatIndex_ + 1, beatCount), beatCount, beatT_, t_);
}

}  // namespace zszm