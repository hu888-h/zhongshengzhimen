#include "scene/LoadScene.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

#include "app/Game.h"
#include "core/Assets.h"
#include "core/Config.h"
#include "core/Fonts.h"
#include "core/Input.h"
#include "scene/WorldScene.h"

namespace zszm {

namespace {

constexpr Color kIvory = {244, 240, 223, 255};
constexpr Color kAccent = {124, 245, 196, 255};
constexpr Color kCrit = {255, 214, 110, 255};
constexpr Color kHurt = {255, 118, 104, 255};

Color Alpha(Color c, float a) { return Fade(c, std::clamp(a, 0.0f, 1.0f)); }

void DrawPanel(Rectangle r, float roundness, Color fill, Color border, float borderWidth) {
    DrawRectangleRounded(r, roundness, 8, fill);
    DrawRectangleRoundedLinesEx(r, roundness, 8, borderWidth, border);
}

std::string MainQuestLabel(const std::string& id) {
    if (id == "none" || id.empty()) return std::string(load_text::kMainNone);
    if (id == "done") return std::string(load_text::kMainDone);
    return id;
}

}  // namespace

void LoadScene::Refresh() {
    for (int i = 0; i < 3; ++i) slots_[i] = PeekSlot(i);
}

void LoadScene::OnEnter(Game& game) {
    (void)game;
    selected_ = 0;
    deleteArmed_ = false;
    notice_.clear();
    noticeTimer_ = 0.0f;
    t_ = 0.0f;
    Refresh();
}

void LoadScene::TryLoad(Game& game, bool log) {
    const SaveMeta& m = slots_[selected_];
    if (!m.valid) {
        if (m.corrupted) {
            notice_ = std::string(load_text::kLoadFail);
            noticeTimer_ = 1.8f;
        }
        return;
    }
    auto data = ReadSlot(selected_);
    if (!data) {
        notice_ = std::string(load_text::kLoadFail);
        noticeTimer_ = 1.8f;
        return;
    }
    data->persist.fromLoad = true;
    data->persist.activeSlot = selected_;
    if (log) {
        std::printf("[load] slot=%d ok=1 map=%s lv=%d xp=%d spirit=%d play=%d main=%s\n", selected_ + 1,
                    data->persist.mapId.c_str(), data->meta.level, data->meta.xpPool, data->meta.spirit,
                    data->meta.playSeconds, data->meta.mainQuest.c_str());
    }
    world_respawn::Store(data->persist);
    game.ResetScene(std::make_unique<WorldScene>());
}

void LoadScene::TryDelete(bool log) {
    if (!deleteArmed_) {
        if (slots_[selected_].valid || slots_[selected_].corrupted) {
            deleteArmed_ = true;
            return;
        }
        return;
    }
    deleteArmed_ = false;
    DeleteSlot(selected_);
    if (log) std::printf("[load] delete slot=%d\n", selected_ + 1);
    notice_ = std::string(load_text::kDeleted) + std::to_string(selected_ + 1);
    noticeTimer_ = 1.8f;
    Refresh();
}

void LoadScene::Update(Game& game, float dt) {
    t_ += dt;
    if (noticeTimer_ > 0.0f) noticeTimer_ -= dt;
    InputMap& input = InputMap::Instance();
    const bool log = game.options().combatLog;

    if (input.Pressed(Action::Pause)) {
        game.PopScene();
        return;
    }
    if (input.Pressed(Action::MoveUp)) {
        selected_ = (selected_ + 2) % 3;
        deleteArmed_ = false;
        Assets::Instance().PlaySfx("sfx.dodge", 0.2f);
    }
    if (input.Pressed(Action::MoveDown)) {
        selected_ = (selected_ + 1) % 3;
        deleteArmed_ = false;
        Assets::Instance().PlaySfx("sfx.dodge", 0.2f);
    }
    if (input.Pressed(Action::UseHeal)) TryDelete(log);
    if (input.Pressed(Action::Confirm)) {
        if (deleteArmed_) deleteArmed_ = false;
        TryLoad(game, log);
    }
}

void LoadScene::Draw(const Game& game) {
    (void)game;
    const Font ui = Fonts::Instance().ui();
    const float W = static_cast<float>(kScreenWidth);
    const float H = static_cast<float>(kScreenHeight);
    const float appear = std::clamp(t_ / 0.15f, 0.0f, 1.0f);

    DrawRectangle(0, 0, kScreenWidth, kScreenHeight, Color{0, 0, 0, 165});

    const float pw = 860.0f;
    const float ph = 560.0f;
    const float px = (W - pw) * 0.5f;
    const float py = (H - ph) * 0.5f;
    DrawPanel(Rectangle{px, py, pw, ph}, 0.045f, Color{8, 24, 20, static_cast<unsigned char>(240.0f * appear)},
              Alpha(kAccent, 0.5f * appear), 1.6f);

    DrawTextF(ui, load_text::kTitle, px + 46.0f, py + 26.0f, 34.0f, 3.0f, Alpha(kIvory, appear));
    const float subW = MeasureTextF(ui, load_text::kSubtitle, 15.0f, 1.0f);
    DrawTextF(ui, load_text::kSubtitle, px + pw - 46.0f - subW, py + 40.0f, 15.0f, 1.0f, Alpha(kAccent, 0.72f * appear));
    DrawRectangle(static_cast<int>(px + 38.0f), static_cast<int>(py + 84.0f), static_cast<int>(pw - 76.0f), 2,
                  Alpha(kAccent, 0.32f * appear));

    const float rowH = 118.0f;
    for (int i = 0; i < 3; ++i) {
        const SaveMeta& m = slots_[i];
        const float ry = py + 102.0f + static_cast<float>(i) * (rowH + 10.0f);
        const bool sel = i == selected_;
        const Rectangle row{px + 42.0f, ry, pw - 84.0f, rowH};
        DrawPanel(row, 0.12f, sel ? Color{30, 62, 52, 230} : Color{16, 34, 30, 190},
                  sel ? Alpha(kAccent, 0.75f * appear) : Alpha(kAccent, 0.22f * appear), sel ? 1.6f : 1.0f);
        if (sel) {
            const float ax = row.x + 16.0f + std::sin(t_ * 5.0f) * 2.0f;
            DrawRectangleRec(Rectangle{ax, ry + rowH * 0.5f - 2.0f, 10.0f, 4.0f}, Alpha(kAccent, appear));
        }
        const std::string head = std::string(load_text::kSlot) + std::to_string(i + 1);
        DrawTextF(ui, head, px + 90.0f, ry + 12.0f, 24.0f, 1.2f, sel ? kCrit : Alpha(kCrit, 0.88f * appear));

        if (!m.valid) {
            const std::string_view txt = m.corrupted ? load_text::kCorrupt : load_text::kEmpty;
            DrawTextF(ui, txt, px + 90.0f, ry + 54.0f, 21.0f, 1.0f, m.corrupted ? Alpha(kHurt, 0.9f) : Alpha(kIvory, 0.42f));
            continue;
        }
        const std::string_view mapName = m.mapName.empty() ? std::string_view(m.mapId) : std::string_view(m.mapName);
        DrawTextF(ui, mapName, px + 220.0f, ry + 14.0f, 21.0f, 1.0f, Alpha(kIvory, 0.92f * appear));

        const std::string line1 = std::string(load_text::kLv) + std::to_string(m.level) + std::string(load_text::kMid) +
                                  std::string(load_text::kSpirit) + std::to_string(m.spirit) +
                                  std::string(load_text::kMid) + std::string(load_text::kMain) +
                                  MainQuestLabel(m.mainQuest) + std::string(load_text::kMid) +
                                  std::string(load_text::kSide) + std::to_string(m.sideDone) +
                                  std::string(load_text::kMid) + std::string(load_text::kPlay) +
                                  FormatPlayTime(m.playSeconds);
        DrawTextF(ui, line1, px + 90.0f, ry + 52.0f, 18.0f, 0.8f, Alpha(kIvory, 0.86f * appear));

        const std::string line2 = std::string(load_text::kSavedAt) + m.savedAt + std::string(load_text::kMid) +
                                  std::string(load_text::kStateLabel) +
                                  std::string(m.dead ? load_text::kDeadTag : load_text::kNormalTag);
        DrawTextF(ui, line2, px + 90.0f, ry + 82.0f, 15.0f, 0.6f,
                  m.dead ? Alpha(kHurt, 0.85f * appear) : Alpha(kIvory, 0.55f * appear));
    }

    if (noticeTimer_ > 0.0f) {
        const float nw = MeasureTextF(ui, notice_, 18.0f, 1.0f);
        DrawTextF(ui, notice_, px + (pw - nw) * 0.5f, py + ph - 74.0f, 18.0f, 1.0f, Alpha(kCrit, appear));
    } else if (deleteArmed_) {
        const float dw = MeasureTextF(ui, load_text::kDeleteArm, 17.0f, 1.0f);
        DrawTextF(ui, load_text::kDeleteArm, px + (pw - dw) * 0.5f, py + ph - 74.0f, 17.0f, 1.0f,
                  Alpha(kHurt, 0.92f * appear));
    }
    const float hw = MeasureTextF(ui, load_text::kHint, 16.0f, 1.0f);
    DrawTextF(ui, load_text::kHint, px + (pw - hw) * 0.5f, py + ph - 42.0f, 16.0f, 1.0f, Alpha(kIvory, 0.5f * appear));
}

void LoadScene::PrintDiagnostics() const {
    auto tag = [](const SaveMeta& m) {
        return m.valid ? (m.dead ? "dead" : "valid") : (m.corrupted ? "corrupt" : "empty");
    };
    std::printf("[smoke] scene=Load selected=%d s0=%s s1=%s s2=%s\n", selected_, tag(slots_[0]), tag(slots_[1]),
                tag(slots_[2]));
}

}  // namespace zszm