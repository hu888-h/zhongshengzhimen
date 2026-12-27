// M8：WorldScene M5 的世界物件绘制 + 任务/Boss/演出 HUD（从 WorldSceneM5.cpp 拆出，职责：M5 绘制）
#include "scene/WorldScene.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>
#include <vector>

#include "app/Game.h"
#include "core/Config.h"
#include "core/Fonts.h"
#include "system/Story.h"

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

std::vector<std::string> WrapTextLines(Font font, std::string_view text, float fontSize, float spacing,
                                       float maxWidth) {
    std::vector<std::string> lines;
    std::string cur;
    std::size_t i = 0;
    while (i < text.size()) {
        const unsigned char c = static_cast<unsigned char>(text[i]);
        std::size_t len = 1;
        if ((c & 0x80) == 0) len = 1;
        else if ((c & 0xE0) == 0xC0) len = 2;
        else if ((c & 0xF0) == 0xE0) len = 3;
        else if ((c & 0xF8) == 0xF0) len = 4;
        len = std::min(len, text.size() - i);
        const std::string ch(text.substr(i, len));
        i += len;
        if (!cur.empty() && MeasureTextF(font, cur + ch, fontSize, spacing) > maxWidth) {
            lines.push_back(cur);
            cur.clear();
        }
        cur += ch;
    }
    if (!cur.empty() || lines.empty()) lines.push_back(cur);
    return lines;
}

void DrawDeerAt(Vector2 pos, float t) {
    const float bob = std::sin(t * 2.4f) * 1.5f;
    const float x = pos.x;
    const float y = pos.y + bob;
    DrawCircleV({x, y - 4.0f}, 24.0f, Alpha(Color{255, 200, 224, 255}, 0.10f));
    DrawEllipse(x, pos.y + 11.0f, 16.0f, 5.0f, Color{0, 0, 0, 90});
    DrawLineEx({x - 10.0f, y + 3.0f}, {x - 10.0f, y + 12.0f}, 2.5f, Color{214, 194, 178, 255});
    DrawLineEx({x + 8.0f, y + 3.0f}, {x + 8.0f, y + 12.0f}, 2.5f, Color{214, 194, 178, 255});
    DrawEllipse(x, y - 4.0f, 16.0f, 9.0f, Color{232, 214, 200, 255});
    DrawCircleV({x + 12.0f, y - 14.0f}, 7.0f, Color{240, 224, 210, 255});
    DrawLineEx({x + 9.0f, y - 20.0f}, {x + 7.0f, y - 28.0f}, 2.0f, Color{214, 190, 150, 255});
    DrawLineEx({x + 12.0f, y - 21.0f}, {x + 15.0f, y - 29.0f}, 2.0f, Color{214, 190, 150, 255});
    DrawCircleV({x + 15.0f, y - 15.0f}, 1.7f, Color{40, 36, 40, 255});
}

}  // namespace

// ---------------------------------------------------------------------------
// 绘制（世界坐标，BeginMode2D 内）
// ---------------------------------------------------------------------------

void WorldScene::DrawObjectsM5() const {
    const Font ui = Fonts::Instance().ui();
    const Vector2 pc = player_.pos();
    auto label = [&ui](const std::string& s, float cx, float y, float fs, Color c) {
        const float w = MeasureTextF(ui, s, fs, 0.8f);
        DrawTextF(ui, s, cx - w * 0.5f, y, fs, 0.8f, c);
    };

    for (const MapObject& ob : map_.objects()) {
        if (ob.type == "sign") continue;
        const float x = ob.x;
        const float y = ob.y;

        if (ob.type == "area") {
            if (debug_) {
                const float pulse = 0.5f + 0.5f * std::sin(t_ * 3.0f);
                DrawCircleLinesV(Vector2{x, y}, 58.0f, Alpha(kAccent, 0.35f + 0.25f * pulse));
                label(ob.label, x, y - 88.0f, 15.0f, Alpha(kAccent, 0.9f));
            }
        } else if (ob.type == "npc") {
            if (teamFormed_ && (ob.id == "npc_shanxin" || ob.id == "npc_xiaobai" || ob.id == "npc_agen")) continue;
            Color body = {206, 206, 194, 255};
            if (ob.id == "npc_shanxin") body = {255, 152, 104, 255};
            else if (ob.id == "npc_xiaobai") body = {255, 178, 206, 255};
            else if (ob.id == "npc_agen") body = {140, 220, 150, 255};
            else if (ob.id == "npc_mayor") body = {214, 190, 120, 255};
            else if (ob.id == "npc_guard_1" || ob.id == "npc_guard_2") body = {150, 170, 200, 255};
            DrawEllipse(x, y + 10.0f, 12.0f, 4.5f, Color{0, 0, 0, 90});
            DrawRectangleRounded(Rectangle{x - 9.0f, y - 6.0f, 18.0f, 20.0f}, 0.45f, 6, body);
            DrawCircleV(Vector2{x, y - 12.0f}, 7.0f, Color{246, 220, 196, 255});
            DrawCircleV(Vector2{x, y - 16.0f}, 7.0f, body);
            label(ob.label, x, y - 46.0f, 15.0f, Alpha(kIvory, 0.92f));
            if (ob.id == "npc_shanxin" && !teamFormed_ && quests_.Status("main_s0") == QuestStatus::InProgress) {
                const float bob = std::sin(t_ * 4.0f) * 3.0f;
                label("!", x, y - 76.0f + bob, 26.0f, kCrit);
            }
        } else if (ob.type == "shop") {
            DrawEllipse(x, y + 12.0f, 26.0f, 7.0f, Color{0, 0, 0, 90});
            DrawRectangleRec(Rectangle{x - 24.0f, y - 2.0f, 48.0f, 14.0f}, Color{124, 90, 58, 255});
            DrawRectangleRec(Rectangle{x - 28.0f, y - 16.0f, 56.0f, 10.0f}, Color{214, 86, 78, 255});
            for (int i = 0; i < 4; ++i) {
                DrawRectangleRec(Rectangle{x - 26.0f + static_cast<float>(i) * 14.0f, y - 16.0f, 6.0f, 10.0f},
                                 Color{250, 238, 214, 255});
            }
            label(ob.label, x, y - 42.0f, 15.0f, kCrit);
        } else if (ob.type == "noticeboard") {
            DrawEllipse(x, y + 10.0f, 14.0f, 4.0f, Color{0, 0, 0, 90});
            DrawRectangleRec(Rectangle{x - 3.0f, y - 4.0f, 6.0f, 16.0f}, Color{104, 78, 52, 255});
            DrawRectangleRounded(Rectangle{x - 20.0f, y - 28.0f, 40.0f, 26.0f}, 0.12f, 4, Color{148, 114, 78, 255});
            DrawRectangleRoundedLinesEx(Rectangle{x - 20.0f, y - 28.0f, 40.0f, 26.0f}, 0.12f, 4, 1.5f,
                                        Color{84, 60, 40, 255});
            DrawRectangleRec(Rectangle{x - 14.0f, y - 22.0f, 16.0f, 4.0f}, Color{244, 240, 223, 235});
            DrawRectangleRec(Rectangle{x - 14.0f, y - 14.0f, 22.0f, 4.0f}, Color{244, 240, 223, 200});
            DrawRectangleRec(Rectangle{x - 14.0f, y - 6.0f, 12.0f, 4.0f}, Color{244, 240, 223, 200});
            label(ob.label, x, y - 48.0f, 15.0f, Alpha(kIvory, 0.92f));
            const bool anyReady = quests_.Status("side_deer") == QuestStatus::ReadyToTurnIn ||
                                  quests_.Status("side_chilian") == QuestStatus::ReadyToTurnIn;
            if (anyReady) {
                const float bob = std::sin(t_ * 4.0f) * 3.0f;
                label("!", x, y - 80.0f + bob, 26.0f, kCrit);
            }
        } else if (ob.type == "savepoint") {
            const float pulse = 0.5f + 0.5f * std::sin(t_ * 3.2f);
            DrawCircleV(Vector2{x, y}, 14.0f, Alpha(kAccent, 0.16f + 0.10f * pulse));
            DrawRing(Vector2{x, y}, 11.0f, 14.0f, 0.0f, 360.0f, 28, Alpha(kAccent, 0.85f));
            DrawCircleV(Vector2{x, y}, 5.0f, Alpha(kIvory, 0.9f));
            for (int i = 0; i < 4; ++i) {
                const float a = t_ * 0.8f + static_cast<float>(i) * 1.5708f;
                DrawCircleV(Vector2{x + std::cos(a) * 19.0f, y + std::sin(a) * 19.0f}, 2.2f, Alpha(kAccent, 0.8f));
            }
            label(ob.label, x, y - 36.0f, 14.0f, Alpha(kAccent, 0.9f));
        } else if (ob.type == "portal") {
            const bool active = unlockedPortals_.count(ob.id) > 0;
            const Color c = active ? kAccent : Color{140, 160, 190, 255};
            const float pulse = 0.5f + 0.5f * std::sin(t_ * 2.6f);
            DrawCircleV(Vector2{x, y}, 26.0f, Alpha(c, active ? 0.12f + 0.06f * pulse : 0.08f));
            DrawRing(Vector2{x, y}, 20.0f, 24.0f, 0.0f, 360.0f, 36, Alpha(c, active ? 0.9f : 0.5f));
            DrawRing(Vector2{x, y}, 10.0f, 12.5f, 0.0f, 360.0f, 28, Alpha(c, active ? 0.7f : 0.4f));
            for (int i = 0; i < 6; ++i) {
                const float a = t_ * (active ? 1.2f : 0.3f) + static_cast<float>(i) * 1.0472f;
                DrawCircleV(Vector2{x + std::cos(a) * 16.5f, y + std::sin(a) * 16.5f}, 2.4f,
                            Alpha(kIvory, active ? 0.85f : 0.4f));
            }
            label(ob.label, x, y - 46.0f, 14.0f, Alpha(c, 0.92f));
        } else if (ob.type == "door") {
            const float pulse = 0.5f + 0.5f * std::sin(t_ * 3.0f);
            DrawRectangleRounded(Rectangle{x - 15.0f, y - 28.0f, 30.0f, 42.0f}, 0.25f, 6,
                                 Alpha(kAccent, 0.14f + 0.06f * pulse));
            DrawRectangleRoundedLinesEx(Rectangle{x - 15.0f, y - 28.0f, 30.0f, 42.0f}, 0.25f, 6, 2.0f,
                                        Alpha(kAccent, 0.85f));
            DrawCircleV(Vector2{x, y - 8.0f}, 4.0f, Alpha(kAccent, 0.9f));
            label(ob.label, x, y - 50.0f, 15.0f, Alpha(kIvory, 0.92f));
        } else if (ob.type == "chest") {
            const bool opened = openedChests_.count(mapId_ + ":" + ob.id) > 0;
            DrawEllipse(x, y + 9.0f, 14.0f, 4.0f, Color{0, 0, 0, 90});
            if (opened) {
                DrawRectangleRec(Rectangle{x - 12.0f, y - 4.0f, 24.0f, 12.0f}, Color{110, 82, 56, 255});
                DrawRectangleRounded(Rectangle{x - 12.0f, y - 17.0f, 24.0f, 9.0f}, 0.3f, 4, Color{138, 104, 70, 255});
                DrawRectangleRec(Rectangle{x - 9.0f, y - 4.0f, 18.0f, 3.0f}, Color{36, 26, 20, 255});
            } else {
                const float pulse = 0.5f + 0.5f * std::sin(t_ * 3.4f);
                DrawCircleV(Vector2{x, y - 4.0f}, 19.0f, Alpha(kCrit, 0.10f + 0.06f * pulse));
                DrawRectangleRounded(Rectangle{x - 13.0f, y - 2.0f, 26.0f, 12.0f}, 0.25f, 4, Color{150, 110, 62, 255});
                DrawRectangleRounded(Rectangle{x - 13.0f, y - 11.0f, 26.0f, 10.0f}, 0.4f, 4, Color{186, 140, 78, 255});
                DrawRectangleRec(Rectangle{x - 2.5f, y - 8.0f, 5.0f, 8.0f}, kCrit);
                DrawRectangleRec(Rectangle{x - 13.0f, y - 3.0f, 26.0f, 2.0f}, Color{98, 70, 44, 255});
            }
            if (Dist(pc, Vector2{x, y}) < 110.0f || debug_) label(ob.label, x, y - 34.0f, 14.0f, Alpha(kIvory, 0.9f));
        } else if (ob.type == "pickup") {
            if (claimedPickups_.count(mapId_ + ":" + ob.id) > 0) continue;
            const float bob = std::sin(t_ * 3.6f) * 4.0f;
            const Vector2 c{x, y - 12.0f + bob};
            DrawCircleV(c, 20.0f, Alpha(kCrit, 0.16f));
            DrawPoly(c, 4, 9.0f, 45.0f, kCrit);
            DrawPoly(c, 4, 4.2f, 45.0f, Color{255, 248, 220, 255});
            label(ob.label, x, y - 52.0f, 15.0f, kCrit);
        } else if (ob.type == "altar") {
            const bool s7 = quests_.Status("main_s7") == QuestStatus::InProgress;
            const bool s8 = quests_.Status("main_s8") == QuestStatus::InProgress;
            const bool lit = s7 || s8;
            const Color gc = lit ? Color{255, 150, 96, 255} : Color{150, 162, 182, 255};
            DrawEllipse(x, y + 14.0f, 46.0f, 16.0f, Color{52, 46, 60, 255});
            DrawEllipse(x, y + 6.0f, 36.0f, 12.0f, Color{86, 80, 100, 255});
            DrawEllipse(x, y, 26.0f, 9.0f, Color{120, 112, 134, 255});
            const float pulse = 0.5f + 0.5f * std::sin(t_ * 2.8f);
            DrawRing(Vector2{x, y - 2.0f}, 12.0f, 16.0f, 0.0f, 360.0f, 32, Alpha(gc, lit ? 0.75f + 0.2f * pulse : 0.45f));
            if (lit) {
                for (int i = 0; i < 3; ++i) {
                    const float a = t_ * 0.7f + static_cast<float>(i) * 2.094f;
                    DrawCircleV(Vector2{x + std::cos(a) * 20.0f, y - 8.0f + std::sin(a) * 6.0f}, 2.6f, Alpha(kCrit, 0.8f));
                }
            }
            label(ob.label, x, y - 46.0f, 16.0f, Alpha(kIvory, 0.95f));
            if (lit) {
                const float bob = std::sin(t_ * 4.0f) * 3.0f;
                label("!", x, y - 78.0f + bob, 26.0f, kCrit);
            }
        } else if (ob.type == "trialgate") {
            const bool cleared = flags_.count("trial_cleared") > 0;
            const Color gc = cleared ? Color{140, 230, 170, 255}
                                     : (inv_.Has(ItemId::ThresholdKey) ? kCrit : Color{150, 162, 182, 255});
            DrawRectangleRounded(Rectangle{x - 22.0f, y - 34.0f, 10.0f, 46.0f}, 0.2f, 4, Color{96, 90, 108, 255});
            DrawRectangleRounded(Rectangle{x + 12.0f, y - 34.0f, 10.0f, 46.0f}, 0.2f, 4, Color{96, 90, 108, 255});
            DrawRectangleRounded(Rectangle{x - 26.0f, y - 40.0f, 52.0f, 10.0f}, 0.25f, 4, Color{120, 112, 134, 255});
            DrawCircleV(Vector2{x, y - 16.0f}, 10.0f, Alpha(gc, 0.22f));
            DrawRing(Vector2{x, y - 16.0f}, 6.0f, 9.0f, 0.0f, 360.0f, 24, Alpha(gc, 0.9f));
            label(ob.label, x, y - 64.0f, 15.0f, Alpha(kIvory, 0.92f));
        } else if (ob.type == "deer") {
            if (flags_.count("deer_delivered") > 0 || escortActive_) continue;
            DrawDeerAt(Vector2{x, y}, t_);
            label(ob.label, x, y - 50.0f, 15.0f, Color{255, 200, 224, 255});
        }
    }

    // 护送中的灵鹿
    if (escortActive_) {
        DrawDeerAt(escortPos_, t_);
        label("灵鹿", escortPos_.x, escortPos_.y - 46.0f, 15.0f, Color{255, 200, 224, 255});
    }

    // Boss 落剑圈（预警 → 结算闪光）
    for (const SwordDrop& sd : swordDrops_) {
        if (!sd.resolved) {
            const float prog = std::clamp(sd.timer / std::max(0.05f, sd.delay), 0.0f, 1.0f);
            DrawCircleV(sd.pos, sd.radius, Alpha(kHurt, 0.10f + 0.12f * prog));
            DrawRing(sd.pos, sd.radius - 3.0f, sd.radius, 0.0f, 360.0f, 48, Alpha(kHurt, 0.55f + 0.35f * prog));
            if (prog > 0.06f) {
                DrawRing(sd.pos, sd.radius * prog - 2.0f, sd.radius * prog, 0.0f, 360.0f, 40, Alpha(kCrit, 0.5f));
            }
        } else {
            const float a = std::clamp(sd.fade / 0.28f, 0.0f, 1.0f);
            DrawCircleV(sd.pos, sd.radius, Alpha(kCrit, 0.35f * a));
            DrawRing(sd.pos, sd.radius - 4.0f, sd.radius, 0.0f, 360.0f, 48, Alpha(kCrit, 0.8f * a));
            DrawRectangleRounded(Rectangle{sd.pos.x - 4.0f, sd.pos.y - 70.0f, 8.0f, 120.0f}, 0.4f, 4,
                                 Alpha(kIvory, 0.85f * a));
        }
    }

    // Boss 剑气弹
    for (const BossBolt& b : bossBolts_) {
        const Vector2 back{b.pos.x - b.vel.x * 0.05f, b.pos.y - b.vel.y * 0.05f};
        DrawLineEx(back, b.pos, 8.0f, Alpha(kCrit, 0.45f));
        DrawCircleV(b.pos, b.radius, Alpha(kCrit, 0.35f));
        DrawCircleV(b.pos, b.radius * 0.55f, Color{255, 244, 214, 255});
    }
}

// ---------------------------------------------------------------------------
// 绘制 HUD（屏幕坐标）
// ---------------------------------------------------------------------------

void WorldScene::DrawHudM5(const Game& game) const {
    (void)game;
    if (legacyMode_) return;
    const Font ui = Fonts::Instance().ui();

    // ---- 右侧：任务追踪面板 ----
    struct Row {
        std::string text;
        Color color;
        float size;
    };
    std::vector<Row> rows;
    rows.push_back({std::string(world_text::kQuestPanelMain), kAccent, 17.0f});
    const QuestDef* main = quests_.CurrentMain();
    if (main != nullptr) {
        for (const std::string& ln :
             WrapTextLines(ui, quests_.ProgressLine(*main, inv_, player_.level()), 15.0f, 0.6f, 240.0f)) {
            rows.push_back({ln, kIvory, 15.0f});
        }
    } else {
        rows.push_back({std::string(world_text::kQuestPanelMainDone), kIvory, 15.0f});
    }
    const std::string relic = std::string(world_text::kQuestPanelRelics) + std::string(world_text::kRelicEye) +
                              std::string(world_text::kHudNameMid) +
                              std::string(inv_.has_eye() ? world_text::kRelicYes : world_text::kRelicNo) +
                              std::string(world_text::kRelicSep) + std::string(world_text::kRelicKey) +
                              std::string(world_text::kHudNameMid) +
                              std::string(inv_.has_key() ? world_text::kRelicYes : world_text::kRelicNo) +
                              std::string(world_text::kRelicSep) + std::string(world_text::kRelicToken) +
                              std::string(world_text::kHudNameMid) +
                              std::string(inv_.has_token() ? world_text::kRelicYes : world_text::kRelicNo);
    for (const std::string& ln : WrapTextLines(ui, relic, 15.0f, 0.5f, 240.0f)) {
        rows.push_back({ln, Color{214, 222, 232, 255}, 15.0f});
    }
    bool anySide = false;
    for (const QuestDef& def : AllQuestDefs()) {
        if (def.isMain) continue;
        const QuestStatus st = quests_.Status(def.id);
        if (st != QuestStatus::InProgress && st != QuestStatus::ReadyToTurnIn) continue;
        anySide = true;
        const bool ready = st == QuestStatus::ReadyToTurnIn;
        rows.push_back({std::string(world_text::kQuestPanelSide) + def.title +
                            (ready ? std::string(world_text::kQuestTagReady) : std::string(world_text::kQuestTagActive)),
                        ready ? kCrit : Color{222, 228, 236, 255}, 14.0f});
    }
    if (!anySide) {
        rows.push_back({std::string(world_text::kQuestPanelSide) + std::string(world_text::kQuestPanelSideNone),
                        Color{150, 160, 172, 255}, 14.0f});
    }
    const std::string itemsLine = std::string(world_text::kQuestPanelItems) +
                                  std::string(ItemDefOf(ItemId::RevivePill).name) + " ×" +
                                  std::to_string(inv_.count(ItemId::RevivePill)) +
                                  std::string(world_text::kQuestMidDot) +
                                  std::string(ItemDefOf(ItemId::SpiritPill).name) + " ×" +
                                  std::to_string(inv_.count(ItemId::SpiritPill));
    for (const std::string& ln : WrapTextLines(ui, itemsLine, 14.0f, 0.5f, 240.0f)) {
        rows.push_back({ln, Color{200, 208, 220, 255}, 14.0f});
    }

    const float px = 988.0f;
    const float py = 64.0f;
    const float pw = 268.0f;
    const float ph = 16.0f + static_cast<float>(rows.size()) * 22.0f + 8.0f;
    DrawPanel(Rectangle{px, py, pw, ph}, 0.07f, Color{6, 20, 17, 168}, Alpha(kAccent, 0.36f), 1.2f);
    float ly = py + 12.0f;
    for (const Row& r : rows) {
        DrawTextF(ui, r.text, px + 14.0f, ly, r.size, 0.6f, r.color);
        ly += 22.0f;
    }

    // ---- 底部中央：交互提示 ----
    if (!interactPrompt_.empty() && cutscene_ == Cutscene::None) {
        const float tw = MeasureTextF(ui, interactPrompt_, 20.0f, 1.0f);
        const float bw = tw + 56.0f;
        const float bh = 42.0f;
        const float bx = (static_cast<float>(kScreenWidth) - bw) * 0.5f;
        const float by = static_cast<float>(kScreenHeight) - 170.0f;
        const float pulse = 0.6f + 0.4f * std::sin(t_ * 5.0f);
        DrawPanel(Rectangle{bx, by, bw, bh}, 0.5f, Color{6, 20, 17, 205}, Alpha(kAccent, 0.45f + 0.4f * pulse), 1.6f);
        DrawTextF(ui, interactPrompt_, bx + 28.0f, by + 9.0f, 20.0f, 1.0f, kIvory);
    }

    // ---- 顶部中央：Boss 血条 ----
    const Enemy* boss = nullptr;
    for (const Enemy& e : enemies_) {
        if (e.id() == "juntian") {
            boss = &e;
            break;
        }
    }
    if (bossActive_ && boss != nullptr && boss->IsAlive()) {
        const float bw = 600.0f;
        const float bh = 13.0f;
        const float bx = (static_cast<float>(kScreenWidth) - bw) * 0.5f;
        const float by = 46.0f;
        const std::string phase = bossPhase_ >= 3 ? std::string(world_text::kBossPhase3)
                                                  : (bossPhase_ == 2 ? std::string(world_text::kBossPhase2)
                                                                     : std::string(world_text::kBossPhase1));
        const std::string title = std::string(world_text::kBossName) + std::string(world_text::kQuestMidDot) + phase;
        const float tw = MeasureTextF(ui, title, 20.0f, 1.2f);
        DrawTextF(ui, title, (static_cast<float>(kScreenWidth) - tw) * 0.5f, 14.0f, 20.0f, 1.2f,
                  Color{255, 206, 156, 255});
        DrawRectangleRec(Rectangle{bx - 3.0f, by - 3.0f, bw + 6.0f, bh + 6.0f}, Color{30, 10, 10, 220});
        DrawRectangleLinesEx(Rectangle{bx - 3.0f, by - 3.0f, bw + 6.0f, bh + 6.0f}, 1.5f, Alpha(kHurt, 0.85f));
        const float ratio = std::clamp(boss->hp() / std::max(1.0f, boss->max_hp()), 0.0f, 1.0f);
        if (ratio > 0.0f) DrawRectangleRec(Rectangle{bx, by, bw * ratio, bh}, bossPhase_ >= 3 ? kCrit : kHurt);
        // 阶段刻度：70% / 35%
        DrawRectangleRec(Rectangle{bx + bw * 0.70f - 1.0f, by - 2.0f, 2.0f, bh + 4.0f}, Alpha(kIvory, 0.75f));
        DrawRectangleRec(Rectangle{bx + bw * 0.35f - 1.0f, by - 2.0f, 2.0f, bh + 4.0f}, Alpha(kIvory, 0.75f));
        const std::string hp = TextFormat("%.0f / %.0f", boss->hp(), boss->max_hp());
        const float hw = MeasureTextF(ui, hp, 14.0f, 0.5f);
        DrawTextF(ui, hp, bx + bw - hw, by + bh + 4.0f, 14.0f, 0.5f, Alpha(kIvory, 0.85f));
    }

    // ---- 演出黑边 ----
    if (cutscene_ != Cutscene::None) {
        constexpr int kBar = 84;
        DrawRectangle(0, 0, kScreenWidth, kBar, Color{0, 0, 0, 235});
        DrawRectangle(0, kScreenHeight - kBar, kScreenWidth, kBar, Color{0, 0, 0, 235});
    }
}

}  // namespace zszm
