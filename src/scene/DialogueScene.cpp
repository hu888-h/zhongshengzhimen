#include "scene/DialogueScene.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "app/Game.h"
#include "core/Fonts.h"
#include "core/Input.h"
#include "core/Utf8.h"

namespace zszm {

namespace {

constexpr float kW = 1280.0f;
constexpr float kH = 720.0f;
constexpr float kBoxX = 140.0f;
constexpr float kBoxY = 486.0f;
constexpr float kBoxW = 1000.0f;
constexpr float kBoxH = 202.0f;
constexpr float kTextX = kBoxX + 140.0f;
constexpr float kTextY = kBoxY + 40.0f;
constexpr float kTextW = 816.0f;
constexpr float kFontSize = 22.0f;
constexpr float kSpacing = 1.2f;
constexpr float kLineH = 33.0f;
constexpr float kCharsPerSec = 42.0f;

Color WithAlpha(Color c, float a) {
    return Color{c.r, c.g, c.b, static_cast<unsigned char>(std::clamp(a, 0.0f, 1.0f) * 255.0f)};
}

Color ToneColor(int tone) {
    switch (tone) {
        case dialogue_tone::kXiaohei: return {124, 245, 196, 255};
        case dialogue_tone::kXiaobai: return {255, 178, 206, 255};
        case dialogue_tone::kAgen: return {255, 214, 110, 255};
        case dialogue_tone::kShanxin: return {255, 152, 104, 255};
        case dialogue_tone::kNpc: return {206, 206, 194, 255};
        case dialogue_tone::kRed: return {255, 104, 92, 255};
        case dialogue_tone::kBoss: return {255, 168, 96, 255};
        case dialogue_tone::kWuxian: return {172, 210, 255, 255};
        case dialogue_tone::kSystem:
        default: return {150, 162, 182, 255};
    }
}

int CountCps(std::string_view s) {
    int n = 0;
    for (unsigned char c : std::string(s)) {
        if ((c & 0xC0) != 0x80) ++n;
    }
    return n;
}

std::string PrefixCps(std::string_view s, int n) {
    if (n <= 0) return {};
    size_t i = 0;
    int count = 0;
    while (i < s.size() && count < n) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        size_t len = 1;
        if ((c & 0x80) == 0) len = 1;
        else if ((c & 0xE0) == 0xC0) len = 2;
        else if ((c & 0xF0) == 0xE0) len = 3;
        else if ((c & 0xF8) == 0xF0) len = 4;
        len = std::min(len, s.size() - i);
        i += len;
        ++count;
    }
    return std::string(s.substr(0, i));
}

std::vector<std::string> WrapByWidth(Font font, std::string_view text, float fontSize, float spacing,
                                     float maxWidth) {
    std::vector<std::string> lines;
    std::string cur;
    size_t i = 0;
    while (i < text.size()) {
        const unsigned char c = static_cast<unsigned char>(text[i]);
        size_t len = 1;
        if ((c & 0x80) == 0) len = 1;
        else if ((c & 0xE0) == 0xC0) len = 2;
        else if ((c & 0xF0) == 0xE0) len = 3;
        else if ((c & 0xF8) == 0xF0) len = 4;
        len = std::min(len, text.size() - i);
        const std::string_view ch = text.substr(i, len);
        i += len;
        if (ch == "\n") {
            lines.push_back(cur);
            cur.clear();
            continue;
        }
        const float w = MeasureTextF(font, ch, fontSize, spacing);
        const float curW = cur.empty() ? 0.0f : MeasureTextF(font, cur, fontSize, spacing);
        if (!cur.empty() && curW + w > maxWidth) {
            lines.push_back(cur);
            cur.clear();
        }
        cur += ch;
    }
    if (!cur.empty() || lines.empty()) lines.push_back(cur);
    return lines;
}

void DrawPortrait(Vector2 topLeft, float size, int tone, float t) {
    const Color tc = ToneColor(tone);
    const Rectangle r{topLeft.x, topLeft.y, size, size};
    DrawRectangleRounded(r, 0.16f, 8, Color{static_cast<unsigned char>(20 + tc.r / 7),
                                            static_cast<unsigned char>(22 + tc.g / 7),
                                            static_cast<unsigned char>(28 + tc.b / 7), 255});
    DrawRectangleRoundedLinesEx(r, 0.16f, 8, 2.0f, WithAlpha(tc, 0.85f));
    const Vector2 c{topLeft.x + size * 0.5f, topLeft.y + size * 0.5f};
    if (tone == dialogue_tone::kSystem) {
        const float pulse = 0.5f + 0.5f * std::sin(t * 2.4f);
        DrawRing(c, size * 0.18f, size * 0.20f + pulse * 3.0f, 0.0f, 360.0f, 36, WithAlpha(tc, 0.8f));
        DrawCircleV(c, size * 0.10f, WithAlpha(tc, 0.85f));
        return;
    }
    if (tone == dialogue_tone::kXiaohei) {
        // 小黑：猫耳 + 绿眼睛
        DrawCircleV({c.x - size * 0.13f, c.y - size * 0.24f}, size * 0.09f, tc);
        DrawCircleV({c.x + size * 0.13f, c.y - size * 0.24f}, size * 0.09f, tc);
        DrawCircleV({c.x, c.y + size * 0.04f}, size * 0.23f, {32, 36, 44, 255});
        DrawCircleV({c.x - size * 0.08f, c.y + size * 0.03f}, size * 0.038f, tc);
        DrawCircleV({c.x + size * 0.08f, c.y + size * 0.03f}, size * 0.038f, tc);
        return;
    }
    // 通用人形：脸 + 头发 + 眼睛
    const Color hair = tc;
    DrawCircleV({c.x, c.y + size * 0.05f}, size * 0.22f, {246, 220, 196, 255});
    DrawCircleV({c.x, c.y - size * 0.08f}, size * 0.23f, hair);
    DrawRectangle(static_cast<int>(c.x - size * 0.21f), static_cast<int>(c.y - size * 0.11f),
                  static_cast<int>(size * 0.42f), static_cast<int>(size * 0.10f), hair);
    DrawCircleV({c.x - size * 0.08f, c.y + size * 0.07f}, size * 0.032f, {24, 24, 30, 255});
    DrawCircleV({c.x + size * 0.08f, c.y + size * 0.07f}, size * 0.032f, {24, 24, 30, 255});
    if (tone == dialogue_tone::kBoss || tone == dialogue_tone::kRed) {
        DrawLineEx({c.x - size * 0.13f, c.y - size * 0.02f}, {c.x - size * 0.03f, c.y + size * 0.01f}, 2.5f,
                   {30, 20, 20, 255});
        DrawLineEx({c.x + size * 0.13f, c.y - size * 0.02f}, {c.x + size * 0.03f, c.y + size * 0.01f}, 2.5f,
                   {30, 20, 20, 255});
    }
}

}  // namespace

DialogueScene::DialogueScene(DialogueScript script, std::shared_ptr<DialogueResult> out)
    : script_(std::move(script)), out_(std::move(out)) {
    if (!out_) out_ = std::make_shared<DialogueResult>();
}

void DialogueScene::OnEnter(Game& game) {
    (void)game;
    t_ = 0.0f;
    lineIndex_ = 0;
    revealed_ = 0.0f;
    selected_ = 0;
    choosing_ = false;

    // 字体：收集本段对话全部文本（含标题 / 说话人 / 选项）
    std::vector<std::string_view> texts;
    if (!script_.title.empty()) texts.push_back(script_.title);
    for (const DialogueLine& l : script_.lines) {
        texts.push_back(l.speaker);
        texts.push_back(l.text);
    }
    for (const DialogueOption& o : script_.options) texts.push_back(o.text);
    texts.push_back("系统");
    texts.push_back("Enter 继续");
    texts.push_back("Enter 结束");
    texts.push_back("W/S 选择");
    texts.push_back("Enter 确认");
    Fonts::Instance().EnsureUiTexts(texts);

    if (script_.lines.empty() && script_.options.empty()) {
        script_.lines.push_back({"系统", "……", dialogue_tone::kSystem});
    }
    LayoutCurrentLine();
}

void DialogueScene::LayoutCurrentLine() {
    wrapped_.clear();
    lineCps_.clear();
    total_ = 0.0f;
    revealed_ = 0.0f;
    if (script_.lines.empty()) return;
    const int idx = std::clamp(lineIndex_, 0, static_cast<int>(script_.lines.size()) - 1);
    const DialogueLine& l = script_.lines[idx];
    lineCps_ = Utf8ToCodepoints(l.text);
    total_ = static_cast<float>(lineCps_.size());
    wrapped_ = WrapByWidth(Fonts::Instance().ui(), l.text, kFontSize, kSpacing, kTextW);
    // 最多显示 4 行，超出部分截断显示（设计台词均控制在此范围内）
    if (wrapped_.size() > 4) wrapped_.resize(4);
    totalLines_ = static_cast<int>(wrapped_.size());
}

void DialogueScene::Finish(Game& game, int choice) {
    out_->choice = choice;
    out_->done = true;
    game.PopScene();
}

void DialogueScene::Update(Game& game, float dt) {
    t_ += dt;
    InputMap& input = InputMap::Instance();

    if (choosing_) {
        const int n = static_cast<int>(script_.options.size());
        if (n > 0) {
            if (input.Pressed(Action::MoveUp)) selected_ = (selected_ + n - 1) % n;
            if (input.Pressed(Action::MoveDown)) selected_ = (selected_ + 1) % n;
            if (input.Pressed(Action::Confirm) || input.Pressed(Action::Interact)) {
                const int value = script_.options[selected_].value;
                Finish(game, value);
            }
        } else if (input.Pressed(Action::Confirm) || input.Pressed(Action::Interact)) {
            Finish(game, -1);
        }
        return;
    }

    if (revealed_ < total_) {
        revealed_ = std::min(total_, revealed_ + dt * kCharsPerSec);
        if (input.Pressed(Action::Confirm) || input.Pressed(Action::Interact)) revealed_ = total_;
        return;
    }

    const bool advance = input.Pressed(Action::Confirm) || input.Pressed(Action::Interact);
    if (!advance) return;

    if (lineIndex_ + 1 < static_cast<int>(script_.lines.size())) {
        lineIndex_ += 1;
        LayoutCurrentLine();
        return;
    }
    if (!script_.options.empty()) {
        choosing_ = true;
        selected_ = 0;
        return;
    }
    Finish(game, -1);
}

void DialogueScene::Draw(const Game& game) {
    (void)game;
    Font ui = Fonts::Instance().ui();
    DrawRectangle(0, 0, static_cast<int>(kW), static_cast<int>(kH), Color{0, 0, 0, 96});

    int tone = dialogue_tone::kSystem;
    std::string speaker = "系统";
    if (!script_.lines.empty() && !choosing_) {
        const int idx = std::clamp(lineIndex_, 0, static_cast<int>(script_.lines.size()) - 1);
        tone = script_.lines[idx].tone;
        speaker = script_.lines[idx].speaker;
        if (speaker.empty()) speaker = "系统";
    }
    const Color tc = ToneColor(tone);

    if (!script_.title.empty() && !choosing_) {
        DrawTextF(ui, script_.title, kBoxX + 12.0f, kBoxY - 30.0f, 16.0f, 1.0f, WithAlpha({214, 220, 232, 255}, 0.9f));
    }

    const Rectangle box{kBoxX, kBoxY, kBoxW, kBoxH};
    DrawRectangleRounded(box, 0.07f, 8, Color{14, 18, 26, 240});
    DrawRectangleRoundedLinesEx(box, 0.07f, 8, 2.0f, WithAlpha(tc, 0.85f));

    DrawPortrait({kBoxX + 22.0f, kBoxY + 26.0f}, 92.0f, tone, t_);

    if (!choosing_) {
        const float nw = MeasureTextF(ui, speaker, 22.0f, 1.5f) + 30.0f;
        const Rectangle plate{kBoxX + 136.0f, kBoxY - 18.0f, nw, 34.0f};
        DrawRectangleRounded(plate, 0.38f, 6, Color{18, 24, 34, 245});
        DrawRectangleRoundedLinesEx(plate, 0.38f, 6, 1.5f, WithAlpha(tc, 0.9f));
        DrawTextF(ui, speaker, kBoxX + 151.0f, kBoxY - 11.0f, 22.0f, 1.5f, tc);

        if (!script_.lines.empty()) {
            int left = static_cast<int>(revealed_);
            const Color textCol = tone == dialogue_tone::kSystem ? Color{206, 212, 226, 255} : Color{240, 242, 246, 255};
            for (size_t i = 0; i < wrapped_.size(); ++i) {
                if (left <= 0) break;
                const std::string part = PrefixCps(wrapped_[i], left);
                DrawTextF(ui, part, kTextX, kTextY + static_cast<float>(i) * kLineH, kFontSize, kSpacing, textCol);
                left -= CountCps(wrapped_[i]);
            }
            if (revealed_ >= total_) {
                const bool last = lineIndex_ + 1 >= static_cast<int>(script_.lines.size());
                const char* hint = (last && script_.options.empty()) ? "Enter 结束" : "Enter 继续";
                const float a = 0.55f + 0.45f * std::sin(t_ * 6.0f);
                const float hw = MeasureTextF(ui, hint, 16.0f, 1.0f);
                DrawTextF(ui, hint, kBoxX + kBoxW - hw - 26.0f, kBoxY + kBoxH - 32.0f, 16.0f, 1.0f,
                          WithAlpha({200, 210, 225, 255}, a));
            }
        }
    } else {
        const float ox = kBoxX + 36.0f;
        const float oy = kBoxY + 34.0f;
        DrawTextF(ui, "请选择", ox, oy, 18.0f, 1.0f, WithAlpha({190, 200, 216, 255}, 0.85f));
        for (size_t i = 0; i < script_.options.size(); ++i) {
            const float ry = oy + 32.0f + static_cast<float>(i) * 28.0f;
            const bool sel = static_cast<int>(i) == selected_;
            if (sel) {
                DrawRectangleRounded(Rectangle{kBoxX + 24.0f, ry - 2.0f, kBoxW - 48.0f, 27.0f}, 0.3f, 6,
                                     Color{46, 68, 64, 235});
                DrawTextF(ui, ">", ox - 18.0f, ry, 20.0f, 1.0f, tc);
            }
            DrawTextF(ui, script_.options[i].text, ox + 6.0f, ry, 20.0f, 1.0f,
                      sel ? Color{240, 246, 244, 255} : WithAlpha({214, 220, 232, 255}, 0.82f));
        }
        const char* hint = "W/S 选择 · Enter 确认";
        const float hw = MeasureTextF(ui, hint, 15.0f, 0.5f);
        DrawTextF(ui, hint, kBoxX + kBoxW - hw - 24.0f, kBoxY + kBoxH - 28.0f, 15.0f, 0.5f,
                  WithAlpha({200, 210, 225, 255}, 0.75f));
    }
}

void DialogueScene::PrintDiagnostics() const {
    std::printf("[smoke] scene=Dialogue line=%d/%zu choosing=%d revealed=%.0f/%.0f options=%zu\n",
                lineIndex_ + 1, script_.lines.size(), choosing_ ? 1 : 0, revealed_, total_, script_.options.size());
}

}  // namespace zszm