#include "scene/SettingsScene.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

#include "app/Game.h"
#include "core/Assets.h"
#include "core/Config.h"
#include "core/Fonts.h"
#include "core/Input.h"
#include "core/Settings.h"

namespace zszm {

namespace {

constexpr Color kIvory = {244, 240, 223, 255};
constexpr Color kAccent = {124, 245, 196, 255};
constexpr Color kCrit = {255, 214, 110, 255};

Color Alpha(Color c, float a) { return Fade(c, std::clamp(a, 0.0f, 1.0f)); }

void DrawPanel(Rectangle r, float roundness, Color fill, Color border, float borderWidth) {
    DrawRectangleRounded(r, roundness, 8, fill);
    DrawRectangleRoundedLinesEx(r, roundness, 8, borderWidth, border);
}

int Pct(float v) { return static_cast<int>(std::lround(std::clamp(v, 0.0f, 1.0f) * 100.0f)); }

}  // namespace

void SettingsScene::OnEnter(Game& game) {
    (void)game;
    page_ = 0;
    selected_ = 0;
    capturing_ = false;
    captureAction_ = 0;
    noticeTimer_ = 0.0f;
    t_ = 0.0f;
}

void SettingsScene::LogState(bool log, const char* what) const {
    if (!log) return;
    const Settings& st = Settings::Instance();
    std::printf("[settings] %s page=%s master=%d sfx=%d music=%d fullscreen=%d minimap=%d\n", what,
                page_ == 0 ? "main" : "keys", Pct(st.master()), Pct(st.sfx()), Pct(st.music()),
                st.fullscreen() ? 1 : 0, st.minimap() ? 1 : 0);
}

void SettingsScene::AdjustRow(int row, int dir, bool log) {
    Settings& st = Settings::Instance();
    constexpr float kStep = 0.1f;
    switch (row) {
        case 0: st.SetMaster(st.master() + static_cast<float>(dir) * kStep); break;
        case 1: st.SetSfx(st.sfx() + static_cast<float>(dir) * kStep); break;
        case 2: st.SetMusic(st.music() + static_cast<float>(dir) * kStep); break;
        case 3: st.SetFullscreen(!st.fullscreen()); break;
        case 4: st.SetMinimap(!st.minimap()); break;
        default: return;
    }
    Assets::Instance().PlaySfx("sfx.dodge", 0.25f);
    LogState(log, "adjust");
}

void SettingsScene::ConfirmRow(Game& game, bool log) {
    (void)game;
    if (page_ == 0) {
        if (selected_ == 5) {
            page_ = 1;
            selected_ = 0;
            capturing_ = false;
        } else if (selected_ == 6) {
            LogState(log, "close");
            game.PopScene();
            return;
        } else {
            AdjustRow(selected_, 1, log);
        }
        Assets::Instance().PlaySfx("sfx.heal", 0.3f);
        return;
    }
    // 键位页
    if (selected_ < kRebindableCount) {
        capturing_ = true;
        captureAction_ = selected_;
        Assets::Instance().PlaySfx("sfx.heal", 0.3f);
        LogState(log, "capture");
    } else if (selected_ == kRebindableCount) {
        Settings::Instance().ResetBindings();
        noticeTimer_ = 1.6f;
        Assets::Instance().PlaySfx("sfx.heal", 0.4f);
        LogState(log, "reset-bindings");
    } else {
        page_ = 0;
        selected_ = 5;
        Assets::Instance().PlaySfx("sfx.dodge", 0.25f);
        LogState(log, "back");
    }
}

void SettingsScene::Update(Game& game, float dt) {
    t_ += dt;
    if (noticeTimer_ > 0.0f) noticeTimer_ -= dt;
    InputMap& input = InputMap::Instance();
    const bool log = game.options().combatLog;
    const Settings& st = Settings::Instance();

    // ---- 键位捕获：读取真实按键（非脚本模拟动作） ----
    if (capturing_) {
        int key = kKeyNone;
        int pressed = GetKeyPressed();
        while (pressed != 0) {  // 取走队列里全部按键，取最后一个非 Esc 的
            if (pressed != KEY_ESCAPE) key = pressed;
            pressed = GetKeyPressed();
        }
        if (key == kKeyNone && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) key = MouseKey(MOUSE_BUTTON_LEFT);
        if (input.Pressed(Action::Pause) || IsKeyPressed(KEY_ESCAPE)) {
            capturing_ = false;
            LogState(log, "capture-cancel");
            return;
        }
        if (key != kKeyNone) {
            const Action action = kRebindableActions[captureAction_];
            Settings::Instance().Rebind(action, key);
            capturing_ = false;
            if (log) {
                std::printf("[settings] rebind action=%s key=%s code=%d\n",
                            std::string(InputMap::ActionName(action)).c_str(),
                            KeyDisplayName(key).c_str(), key);
            }
            Assets::Instance().PlaySfx("sfx.heal", 0.4f);
        }
        return;
    }

    const int rows = page_ == 0 ? kMainRows : kKeyRows;
    if (input.Pressed(Action::MoveUp)) {
        selected_ = (selected_ + rows - 1) % rows;
        Assets::Instance().PlaySfx("sfx.dodge", 0.2f);
    }
    if (input.Pressed(Action::MoveDown)) {
        selected_ = (selected_ + 1) % rows;
        Assets::Instance().PlaySfx("sfx.dodge", 0.2f);
    }

    if (page_ == 0) {
        if (input.Pressed(Action::MoveLeft)) AdjustRow(selected_, -1, log);
        if (input.Pressed(Action::MoveRight)) AdjustRow(selected_, 1, log);
        if (input.Pressed(Action::Confirm)) ConfirmRow(game, log);
        if (input.Pressed(Action::Pause)) {
            LogState(log, "close");
            game.PopScene();
            return;
        }
    } else {
        if (input.Pressed(Action::UseHeal)) {
            Settings::Instance().ResetBindings();
            noticeTimer_ = 1.6f;
            Assets::Instance().PlaySfx("sfx.heal", 0.4f);
            LogState(log, "reset-bindings");
        }
        if (input.Pressed(Action::Confirm)) ConfirmRow(game, log);
        if (input.Pressed(Action::Pause)) {
            page_ = 0;
            selected_ = 5;
            LogState(log, "back");
        }
    }
    (void)st;
}

void SettingsScene::Draw(const Game& game) {
    (void)game;
    const Font ui = Fonts::Instance().ui();
    const Settings& st = Settings::Instance();
    const float W = static_cast<float>(kScreenWidth);
    const float H = static_cast<float>(kScreenHeight);
    const float appear = std::clamp(t_ / 0.15f, 0.0f, 1.0f);

    DrawRectangle(0, 0, kScreenWidth, kScreenHeight, Color{0, 0, 0, 165});

    const float pw = 780.0f;
    const float ph = 590.0f;
    const float px = (W - pw) * 0.5f;
    const float py = (H - ph) * 0.5f;
    DrawPanel(Rectangle{px, py, pw, ph}, 0.045f, Color{8, 24, 20, static_cast<unsigned char>(240.0f * appear)},
              Alpha(kAccent, 0.5f * appear), 1.6f);

    auto shadowText = [&](std::string_view s, float x, float y, float size, float spacing, Color c) {
        DrawTextF(ui, s, x + 2.0f, y + 2.0f, size, spacing, Alpha({0, 0, 0, 255}, 0.55f * appear));
        DrawTextF(ui, s, x, y, size, spacing, c);
    };

    const std::string_view title = page_ == 0 ? settings_text::kTitle : settings_text::kKeysTitle;
    shadowText(title, px + 44.0f, py + 26.0f, 34.0f, 3.0f, Alpha(kIvory, appear));
    const float subW = MeasureTextF(ui, settings_text::kSubtitle, 15.0f, 1.0f);
    DrawTextF(ui, settings_text::kSubtitle, px + pw - 44.0f - subW, py + 40.0f, 15.0f, 1.0f,
              Alpha(kAccent, 0.72f * appear));
    DrawRectangle(static_cast<int>(px + 36.0f), static_cast<int>(py + 84.0f), static_cast<int>(pw - 72.0f), 2,
                  Alpha(kAccent, 0.32f * appear));

    if (page_ == 0) {
        std::string labels[kMainRows] = {
            std::string(settings_text::kRowMaster), std::string(settings_text::kRowSfx),
            std::string(settings_text::kRowMusic),  std::string(settings_text::kRowDisplay),
            std::string(settings_text::kRowMinimap), std::string(settings_text::kRowKeys),
            std::string(settings_text::kRowBack),
        };
        const float rowH = 54.0f;
        for (int i = 0; i < kMainRows; ++i) {
            const float ry = py + 102.0f + static_cast<float>(i) * rowH;
            const bool sel = i == selected_;
            const Rectangle row{px + 40.0f, ry, pw - 80.0f, rowH - 8.0f};
            if (sel) {
                DrawPanel(row, 0.28f, Alpha(kAccent, 0.13f * appear), Alpha(kAccent, 0.6f * appear), 1.3f);
                const float ax = row.x + 18.0f + std::sin(t_ * 5.0f) * 2.0f;
                const float ay = ry + (rowH - 8.0f) * 0.5f;
                DrawRectangleRec(Rectangle{ax, ay - 2.0f, 10.0f, 4.0f}, Alpha(kAccent, appear));
            }
            DrawTextF(ui, labels[i], px + 100.0f, ry + 9.0f, 23.0f, 1.2f, sel ? Alpha(kIvory, appear) : Alpha(kIvory, 0.62f * appear));

            // 右侧值
            const float vx = px + pw - 72.0f;  // 右对齐基准
            if (i <= 2) {
                const float v = i == 0 ? st.master() : (i == 1 ? st.sfx() : st.music());
                const std::string pct = std::to_string(Pct(v)) + "%";
                const float pctW = MeasureTextF(ui, pct, 20.0f, 1.0f);
                DrawTextF(ui, pct, vx - pctW, ry + 11.0f, 20.0f, 1.0f, sel ? kCrit : Alpha(kCrit, 0.85f * appear));
                // 滑条
                const float barW = 230.0f;
                const float barX = vx - pctW - 20.0f - barW;
                const float barY = ry + 20.0f;
                DrawRectangleRec(Rectangle{barX, barY, barW, 8.0f}, Color{10, 30, 25, 220});
                DrawRectangleLinesEx(Rectangle{barX - 1.0f, barY - 1.0f, barW + 2.0f, 10.0f}, 1.0f, Alpha(kAccent, 0.45f));
                DrawRectangleRec(Rectangle{barX, barY, barW * std::clamp(v, 0.0f, 1.0f), 8.0f}, Alpha(kAccent, 0.9f));
                DrawCircleV(Vector2{barX + barW * std::clamp(v, 0.0f, 1.0f), barY + 4.0f}, 6.0f, kIvory);
            } else if (i == 3) {
                const std::string_view val = st.fullscreen() ? settings_text::kValFullscreen : settings_text::kValWindow;
                const float vw = MeasureTextF(ui, val, 20.0f, 1.0f);
                DrawTextF(ui, val, vx - vw, ry + 11.0f, 20.0f, 1.0f, sel ? kCrit : Alpha(kIvory, 0.82f * appear));
            } else if (i == 4) {
                const std::string_view val = st.minimap() ? settings_text::kValOn : settings_text::kValOff;
                const float vw = MeasureTextF(ui, val, 20.0f, 1.0f);
                DrawTextF(ui, val, vx - vw, ry + 11.0f, 20.0f, 1.0f, sel ? kCrit : Alpha(kIvory, 0.82f * appear));
            }
        }
        const float hw = MeasureTextF(ui, settings_text::kMainHint, 16.0f, 1.0f);
        DrawTextF(ui, settings_text::kMainHint, px + (pw - hw) * 0.5f, py + ph - 42.0f, 16.0f, 1.0f,
                  Alpha(kIvory, 0.5f * appear));
    } else {
        const float rowH = 27.0f;
        for (int i = 0; i < kKeyRows; ++i) {
            const float ry = py + 94.0f + static_cast<float>(i) * rowH;
            const bool sel = i == selected_;
            const Rectangle row{px + 40.0f, ry - 1.0f, pw - 80.0f, rowH - 2.0f};
            if (sel) DrawPanel(row, 0.3f, Alpha(kAccent, 0.14f * appear), Alpha(kAccent, 0.6f * appear), 1.2f);
            std::string label;
            std::string value;
            if (i < kRebindableCount) {
                const Action a = kRebindableActions[i];
                label = std::string(ActionDisplayName(a));
                value = KeyDisplayName(InputMap::Instance().Key(a, 0));
            } else if (i == kRebindableCount) {
                label = std::string(settings_text::kKeysReset);
            } else {
                label = std::string(settings_text::kKeysBack);
            }
            DrawTextF(ui, label, px + 102.0f, ry + 2.0f, 18.0f, 0.8f, sel ? Alpha(kIvory, appear) : Alpha(kIvory, 0.66f * appear));
            if (!value.empty()) {
                const bool cap = capturing_ && captureAction_ == i;
                const std::string shown = cap ? std::string("…") : value;
                const float vw = MeasureTextF(ui, shown, 18.0f, 0.8f);
                const float boxW = 148.0f;
                DrawPanel(Rectangle{px + pw - 72.0f - boxW, ry - 1.0f, boxW, rowH - 3.0f}, 0.3f,
                          Color{10, 30, 25, 200}, cap ? Alpha(kCrit, 0.85f * appear) : Alpha(kAccent, 0.35f * appear), 1.1f);
                DrawTextF(ui, shown, px + pw - 72.0f - boxW + (boxW - vw) * 0.5f, ry + 2.0f, 18.0f, 0.8f,
                          cap ? kCrit : Alpha(kIvory, 0.9f * appear));
            }
        }
        if (capturing_) {
            const float pulse = 0.65f + 0.35f * std::sin(t_ * 6.0f);
            const float cw = MeasureTextF(ui, settings_text::kCapturing, 19.0f, 1.0f);
            DrawTextF(ui, settings_text::kCapturing, px + (pw - cw) * 0.5f, py + ph - 72.0f, 19.0f, 1.0f,
                      Alpha(kCrit, pulse * appear));
        } else if (noticeTimer_ > 0.0f) {
            const float nw = MeasureTextF(ui, settings_text::kResetDone, 18.0f, 1.0f);
            DrawTextF(ui, settings_text::kResetDone, px + (pw - nw) * 0.5f, py + ph - 72.0f, 18.0f, 1.0f,
                      Alpha(kCrit, std::clamp(noticeTimer_ / 0.5f, 0.0f, 1.0f) * appear));
        }
        const float hw = MeasureTextF(ui, settings_text::kKeysHint, 16.0f, 1.0f);
        DrawTextF(ui, settings_text::kKeysHint, px + (pw - hw) * 0.5f, py + ph - 42.0f, 16.0f, 1.0f,
                  Alpha(kIvory, 0.5f * appear));
    }
}

void SettingsScene::PrintDiagnostics() const {
    const Settings& st = Settings::Instance();
    std::string binds;
    for (int i = 0; i < kRebindableCount; ++i) {
        const Action a = kRebindableActions[i];
        if (!binds.empty()) binds += ",";
        binds += std::string(InputMap::ActionName(a)) + ":" + KeyDisplayName(InputMap::Instance().Key(a, 0));
    }
    std::printf("[smoke] scene=Settings page=%s row=%d master=%d sfx=%d music=%d fullscreen=%d minimap=%d "
                "capturing=%d keys=%s\n",
                page_ == 0 ? "main" : "keys", selected_, Pct(st.master()), Pct(st.sfx()), Pct(st.music()),
                st.fullscreen() ? 1 : 0, st.minimap() ? 1 : 0, capturing_ ? 1 : 0, binds.c_str());
}

}  // namespace zszm