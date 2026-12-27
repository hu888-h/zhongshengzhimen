#include "scene/TitleScene.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <random>

#include "app/Game.h"
#include "core/Assets.h"
#include "core/Config.h"
#include "core/Fonts.h"
#include "core/Input.h"
#include "scene/LoadScene.h"
#include "scene/SettingsScene.h"
#include "scene/WorldScene.h"
#include "system/WorldPersist.h"

namespace zszm {

namespace {

// ---------- 调色板 ----------
constexpr Color kIvory = {244, 240, 223, 255};       // 暖白
constexpr Color kAccent = {124, 245, 196, 255};      // 灵力青绿
constexpr Color kSkyTop = {4, 15, 13, 255};
constexpr Color kSkyMid = {9, 35, 29, 255};
constexpr Color kSkyBottom = {12, 46, 37, 255};
constexpr Color kRidgeFar = {13, 46, 38, 255};
constexpr Color kRidgeMid = {10, 36, 30, 255};
constexpr Color kRidgeNear = {6, 23, 19, 255};
constexpr Color kFur = {4, 10, 9, 255};
constexpr Color kFrameDark = {15, 50, 42, 255};

float Clamp01(float v) { return std::clamp(v, 0.0f, 1.0f); }
float Lerp(float a, float b, float t) { return a + (b - a) * t; }
Color Alpha(Color c, float a) { return Fade(c, Clamp01(a)); }

// 稳定伪随机（背景星点用）
float Hash01(int i) {
    const float v = std::sin(static_cast<float>(i) * 12.9898f + 4.1414f) * 43758.5453f;
    return v - std::floor(v);
}

// 拱形填充：上半圆 + 下半矩形
void DrawArch(float cx, float top, float w, float h, Color color) {
    const float r = w * 0.5f;
    DrawRectangle(static_cast<int>(std::lround(cx - r)), static_cast<int>(std::lround(top + r)),
                  static_cast<int>(std::lround(w)), static_cast<int>(std::lround(h - r)), color);
    DrawCircle(static_cast<int>(std::lround(cx)), static_cast<int>(std::lround(top + r)),
               r, color);
}

// 山脊剪影：顶部正弦起伏、底部平齐的三角带
void DrawRidge(float baseY, float amp, float freq, float phase, float bottomY, Color color) {
    constexpr int kSeg = 64;
    Vector2 pts[(kSeg + 1) * 2];
    for (int i = 0; i <= kSeg; ++i) {
        const float x = static_cast<float>(kScreenWidth) * static_cast<float>(i) / kSeg;
        const float y = baseY
                      + std::sin(x * freq + phase) * amp
                      + std::sin(x * freq * 2.6f + phase * 1.7f) * amp * 0.32f;
        pts[i * 2] = Vector2{x, y};
        pts[i * 2 + 1] = Vector2{x, bottomY};
    }
    DrawTriangleStrip(pts, (kSeg + 1) * 2, color);
}

// 光门外的大范围柔光（画在山脊之前，让山脊形成剪影）
void DrawGateGlow(float cx, float cy, float t) {
    const float breath = 0.5f + 0.5f * std::sin(t * 1.6f);
    DrawCircleGradient(static_cast<int>(cx), static_cast<int>(cy), 340.0f,
                       Alpha(kAccent, 0.10f + 0.03f * breath), Alpha(kAccent, 0.0f));
    DrawCircleGradient(static_cast<int>(cx), static_cast<int>(cy), 200.0f,
                       Alpha(kAccent, 0.14f + 0.04f * breath), Alpha(kAccent, 0.0f));
}

// 光门：台座 + 嵌套拱形 + 流光 + 环绕光点
void DrawGate(float cx, float baseY, float t) {
    const float w = 232.0f;
    const float h = 398.0f;
    const float top = baseY - h;

    // 台座
    DrawEllipse(static_cast<int>(cx), static_cast<int>(baseY + 6.0f), 156.0f, 24.0f, Color{9, 32, 27, 255});
    DrawEllipseLines(static_cast<int>(cx), static_cast<int>(baseY + 6.0f), 156.0f, 24.0f, Alpha(kAccent, 0.35f));
    DrawEllipse(static_cast<int>(cx), static_cast<int>(baseY + 4.0f), 120.0f, 15.0f, Alpha(kAccent, 0.10f));

    // 外圈光晕拱
    DrawArch(cx, top - 18.0f, w + 36.0f, h + 36.0f, Alpha(kAccent, 0.10f));
    DrawArch(cx, top - 7.0f, w + 14.0f, h + 14.0f, Alpha(kAccent, 0.18f));

    // 门框
    DrawArch(cx, top, w, h, kFrameDark);
    DrawArch(cx, top + 7.0f, w - 14.0f, h - 14.0f, Alpha(kAccent, 0.72f));

    // 门内：嵌套拱形模拟径向渐变
    const float innerTop = top + 15.0f;
    const float innerH = h - 30.0f;
    DrawArch(cx, innerTop, w - 30.0f, innerH, Color{46, 140, 112, 255});
    DrawArch(cx, innerTop + 18.0f, w - 58.0f, innerH - 36.0f, Color{96, 214, 174, 255});
    DrawArch(cx, innerTop + 48.0f, w - 92.0f, innerH - 96.0f, Color{160, 244, 214, 255});
    DrawArch(cx, innerTop + 84.0f, 96.0f, 250.0f, Color{226, 255, 243, 255});

    // 门内流光：竖向光带
    for (int i = 0; i < 5; ++i) {
        const float fx = -70.0f + static_cast<float>(i) * 35.0f;
        const float shimmer = 0.5f + 0.5f * std::sin(t * (0.7f + static_cast<float>(i) * 0.23f) + static_cast<float>(i) * 1.9f);
        const float sh = 46.0f + 94.0f * shimmer;
        DrawRectangle(static_cast<int>(cx + fx - 3.0f), static_cast<int>(baseY - 24.0f - sh), 6,
                      static_cast<int>(sh),
                      Color{244, 255, 250, static_cast<unsigned char>(10.0f + 22.0f * shimmer)});
    }

    // 环绕光点
    for (int i = 0; i < 22; ++i) {
        const float k = static_cast<float>(i) / 22.0f;
        const float dir = (i % 2 == 0) ? 1.0f : -1.0f;
        const float ang = t * (0.35f + 0.25f * Hash01(i + 100)) * dir + k * 6.2831853f;
        const float rx = 52.0f + 62.0f * Hash01(i + 7);
        const float ry = 60.0f + 150.0f * Hash01(i + 31);
        const float px = cx + std::cos(ang) * rx;
        const float py = baseY - 150.0f - 20.0f * Hash01(i + 53) + std::sin(ang) * ry;
        const float tw = 0.55f + 0.45f * std::sin(t * 2.2f + static_cast<float>(i) * 1.3f);
        DrawCircle(px, py, 1.4f + 1.6f * Hash01(i + 71),
                   Alpha(i % 3 == 0 ? kIvory : kAccent, 0.25f + 0.5f * tw));
    }

    // 门内上升的光点
    for (int i = 0; i < 12; ++i) {
        const float speed = 24.0f + 22.0f * Hash01(i + 201);
        const float prog = std::fmod(t * speed + static_cast<float>(i) * 43.0f, 260.0f);
        const float px = cx + std::sin(t * 1.3f + static_cast<float>(i) * 2.1f) * (14.0f + 22.0f * Hash01(i + 13));
        const float py = baseY - 28.0f - prog;
        const float fade = 1.0f - prog / 260.0f;
        DrawCircle(px, py, 1.8f + 1.4f * Hash01(i + 5), Alpha(kIvory, 0.15f + 0.55f * fade));
    }
}

// 小黑剪影：坐在前景山脊上，望向右侧的光门
void DrawCat(float cx, float groundY, float s, float t) {
    auto X = [cx, s](float v) { return cx + v * s; };
    auto Y = [groundY, s](float v) { return groundY + v * s; };

    // 地面阴影
    DrawEllipse(X(0.0f), Y(3.0f), 64.0f * s, 11.0f * s, Color{0, 0, 0, 90});

    // 尾巴：二次贝塞尔曲线，尾尖轻摆
    {
        const Vector2 p0{X(40.0f), Y(-14.0f)};
        const Vector2 p1{X(106.0f), Y(-18.0f)};
        const Vector2 p2{X(82.0f) + std::sin(t * 1.7f) * 7.0f * s, Y(-92.0f)};
        constexpr int kSteps = 26;
        for (int i = 0; i <= kSteps; ++i) {
            const float k = static_cast<float>(i) / static_cast<float>(kSteps);
            const float a = (1.0f - k) * (1.0f - k);
            const float b = 2.0f * (1.0f - k) * k;
            const float c = k * k;
            const float px = a * p0.x + b * p1.x + c * p2.x;
            const float py = a * p0.y + b * p1.y + c * p2.y;
            DrawCircle(px, py, Lerp(8.6f, 3.6f, k) * s, kFur);
        }
    }

    // 身体与前爪
    DrawEllipse(X(0.0f), Y(-34.0f), 46.0f * s, 36.0f * s, kFur);
    DrawEllipse(X(0.0f), Y(-74.0f), 37.0f * s, 37.0f * s, kFur);
    DrawEllipse(X(-20.0f), Y(-5.0f), 14.0f * s, 8.0f * s, kFur);
    DrawEllipse(X(20.0f), Y(-5.0f), 14.0f * s, 8.0f * s, kFur);

    // 耳朵
    DrawTriangle(Vector2{X(-43.0f), Y(-136.0f)}, Vector2{X(-36.0f), Y(-192.0f)},
                 Vector2{X(-5.0f), Y(-152.0f)}, kFur);
    DrawTriangle(Vector2{X(43.0f), Y(-136.0f)}, Vector2{X(36.0f), Y(-192.0f)},
                 Vector2{X(5.0f), Y(-152.0f)}, kFur);

    // 头
    const float headX = X(0.0f);
    const float headY = Y(-116.0f);
    DrawCircle(headX, headY, 44.0f * s, kFur);

    // 眼睛（看向右侧的门）
    DrawEllipse(X(-18.0f), Y(-118.0f), 12.5f * s, 15.5f * s, kIvory);
    DrawEllipse(X(18.0f), Y(-118.0f), 12.5f * s, 15.5f * s, kIvory);
    DrawCircle(X(-13.0f), Y(-117.0f), 6.4f * s, kFur);
    DrawCircle(X(23.0f), Y(-117.0f), 6.4f * s, kFur);
    DrawCircle(X(-15.0f), Y(-121.0f), 2.2f * s, kIvory);
    DrawCircle(X(21.0f), Y(-121.0f), 2.2f * s, kIvory);

    // 右侧轮廓光（来自光门）
    for (int i = 0; i < 9; ++i) {
        const float a = (-62.0f + static_cast<float>(i) * 15.5f) * 3.14159265f / 180.0f;
        DrawCircle(headX + std::cos(a) * 43.5f * s, headY + std::sin(a) * 43.5f * s,
                   1.9f * s, Alpha(kAccent, 0.42f));
    }
    for (int i = 0; i < 6; ++i) {
        const float a = (-46.0f + static_cast<float>(i) * 17.0f) * 3.14159265f / 180.0f;
        DrawCircle(cx + std::cos(a) * 45.0f * s, Y(-34.0f) + std::sin(a) * 35.0f * s,
                   1.7f * s, Alpha(kAccent, 0.30f));
    }
}

// M8：标题小黑立绘（assets/art/title_xiaohei.png 透明底 640×640；缺失时回退程序化 DrawCat 剪影）
// 立绘含角色 + 右上灵力光球；脚底对齐 groundY，随呼吸上下轻浮并叠加落地投影与背光
void DrawXiaoheiArt(const Texture2D& tex, float cx, float groundY, float t, float alpha) {
    if (alpha <= 0.01f || tex.id == 0) return;
    const float s = 400.0f;
    const float bob = std::sin(t * 1.55f) * 3.2f;
    const Vector2 pos{cx, groundY + bob};
    // 落地投影（不随呼吸移动）
    DrawEllipse(cx, groundY + 4.0f, 80.0f, 13.0f, Color{0, 0, 0, static_cast<unsigned char>(100.0f * alpha)});
    // 背后柔光：光门反射的灵力青绿，让黑色剪影从夜景中分离出来
    DrawCircleGradient(static_cast<int>(cx + 14.0f), static_cast<int>(groundY - 132.0f), 200.0f,
                       Alpha(kAccent, 0.085f * alpha), Alpha(kAccent, 0.0f));
    const Rectangle src{0.0f, 0.0f, static_cast<float>(tex.width), static_cast<float>(tex.height)};
    DrawTexturePro(tex, src, Rectangle{pos.x, pos.y, s, s}, Vector2{s * 0.5f, s * 0.9f}, 0.0f,
                   Alpha(WHITE, alpha));
}

// 左侧文字区：标签、主标题、副标题、引言
void DrawTitleBlock(float alpha) {
    if (alpha <= 0.0f) return;

    const Font ui = Fonts::Instance().ui();
    const Font titleFont = Fonts::Instance().title();
    const float slide = (1.0f - alpha) * 14.0f;

    // 标签行
    DrawCircle(94.0f, 108.0f + slide, 4.0f, Alpha(kAccent, 0.90f * alpha));
    DrawTextF(ui, title_text::kTag, 108.0f, 94.0f + slide, 24.0f, 1.0f, Alpha(kAccent, 0.92f * alpha));
    const float tagW = MeasureTextF(ui, title_text::kTag, 24.0f, 1.0f);
    DrawRectangle(static_cast<int>(108.0f + tagW + 16.0f), static_cast<int>(108.0f + slide), 176, 2,
                  Alpha(kAccent, 0.30f * alpha));

    // 主标题
    const float titleX = 82.0f;
    const float titleY = 126.0f + slide;
    constexpr float kTitleSize = 160.0f;
    constexpr float kTitleSpacing = 8.0f;
    DrawTextF(titleFont, title_text::kTitle, titleX, titleY - 3.0f, kTitleSize, kTitleSpacing,
              Alpha(kAccent, 0.10f * alpha));
    DrawTextF(titleFont, title_text::kTitle, titleX + 3.0f, titleY, kTitleSize, kTitleSpacing,
              Alpha(kAccent, 0.08f * alpha));
    DrawTextF(titleFont, title_text::kTitle, titleX + 5.0f, titleY + 6.0f, kTitleSize, kTitleSpacing,
              Color{0, 0, 0, static_cast<unsigned char>(150.0f * alpha)});
    DrawTextF(titleFont, title_text::kTitle, titleX, titleY, kTitleSize, kTitleSpacing,
              Alpha(kIvory, alpha));

    // 标题下的渐变细线
    DrawRectangleGradientH(92, 318, 540, 2, Alpha(kAccent, 0.85f * alpha), Alpha(kAccent, 0.0f));

    // 英文副标题
    DrawTextF(ui, title_text::kEnglish, 92.0f, 332.0f + slide, 20.0f, 8.0f, Alpha(kAccent, 0.70f * alpha));

    // 原作台词 + 规则提示
    DrawTextF(ui, title_text::kQuote, 90.0f, 390.0f + slide, 28.0f, 1.5f, Alpha(kIvory, 0.92f * alpha));
    DrawTextF(ui, title_text::kRule, 90.0f, 434.0f + slide, 21.0f, 1.5f, Alpha(kAccent, 0.78f * alpha));
}

}  // namespace

// ---------------------------------------------------------------------------
// TitleScene
// ---------------------------------------------------------------------------

void TitleScene::OnEnter(Game& game) {
    (void)game;
    t_ = 0.0f;
    selected_ = 0;
    // 回到标题 = 放弃死亡继承，下一次进入世界为新游戏
    world_respawn::Clear();
    // M6：标题 BGM（与云栖镇同曲；读取失败时静默跳过）
    Assets::Instance().PlayBgm("town", "bgm/town.ogg");

    motes_.clear();
    std::mt19937 rng(20211217u);
    auto randf = [&rng](float lo, float hi) {
        std::uniform_real_distribution<float> dist(lo, hi);
        return dist(rng);
    };

    constexpr int kMoteCount = 56;
    motes_.reserve(kMoteCount);
    for (int i = 0; i < kMoteCount; ++i) {
        Mote m;
        m.baseX = randf(0.0f, static_cast<float>(kScreenWidth));
        m.y = randf(20.0f, 720.0f);
        m.radius = randf(0.9f, 2.6f);
        m.vy = -randf(6.0f, 22.0f);
        m.swayAmp = randf(6.0f, 30.0f);
        m.swayFreq = randf(0.25f, 0.9f);
        m.phase = randf(0.0f, 6.2831853f);
        m.alpha = randf(0.22f, 0.75f);
        m.twinkleFreq = randf(0.8f, 2.6f);
        m.kind = (rng() % 10 < 7) ? 0 : 1;
        motes_.push_back(m);
    }
}

void TitleScene::Update(Game& game, float dt) {
    t_ += dt;

    for (Mote& m : motes_) {
        m.y += m.vy * dt;
        if (m.y < 20.0f) m.y += 720.0f;
    }

    InputMap& input = InputMap::Instance();
    if (input.Pressed(Action::MoveUp)) {
        selected_ = (selected_ + kMenuCount - 1) % kMenuCount;
        Assets::Instance().PlaySfx("sfx.dodge", 0.2f);
    }
    if (input.Pressed(Action::MoveDown)) {
        selected_ = (selected_ + 1) % kMenuCount;
        Assets::Instance().PlaySfx("sfx.dodge", 0.2f);
    }
    if (input.Pressed(Action::Confirm)) {
        Assets::Instance().PlaySfx("sfx.heal", 0.4f);
        switch (selected_) {
            case 0: game.ReplaceScene(std::make_unique<WorldScene>()); break;
            case 1: game.PushScene(std::make_unique<LoadScene>()); break;
            case 2: game.PushScene(std::make_unique<SettingsScene>()); break;
            default: game.RequestQuit(); break;
        }
        return;
    }
    if (input.Pressed(Action::Pause)) game.RequestQuit();
}

void TitleScene::Draw(const Game& game) {
    (void)game;

    constexpr float kGateX = 968.0f;
    constexpr float kGateBaseY = 566.0f;

    DrawBackdrop();
    DrawStars();
    DrawGateGlow(kGateX, 352.0f, t_);

    DrawRidge(468.0f, 26.0f, 0.0042f, 1.4f, 720.0f, kRidgeFar);
    DrawRidge(540.0f, 30.0f, 0.0058f, 0.3f, 720.0f, kRidgeMid);
    DrawGate(kGateX, kGateBaseY, t_);
    DrawRidge(648.0f, 16.0f, 0.0048f, 2.2f, 720.0f, kRidgeNear);
    const float intro = Clamp01(t_ / 0.9f);
    const float eased = 1.0f - std::pow(1.0f - intro, 3.0f);
    // M8：优先使用小黑立绘，缺失时回退程序化剪影
    const Texture2D xiaohei = Assets::Instance().LoadTexture("art.title_xiaohei", "art/title_xiaohei.png");
    if (xiaohei.id != 0) {
        DrawXiaoheiArt(xiaohei, 766.0f, 650.0f, t_, eased);
    } else {
        DrawCat(766.0f, 646.0f, 1.0f, t_);
    }
    DrawMotes();

    DrawTitleBlock(eased);
    DrawMenu(eased);
}

void TitleScene::DrawBackdrop() const {
    DrawRectangleGradientV(0, 0, kScreenWidth, 380, kSkyTop, kSkyMid);
    DrawRectangleGradientV(0, 380, kScreenWidth, kScreenHeight - 380, kSkyMid, kSkyBottom);
}

void TitleScene::DrawStars() const {
    for (int i = 0; i < 80; ++i) {
        const float x = Hash01(i * 2 + 1) * static_cast<float>(kScreenWidth);
        const float y = Hash01(i * 2 + 2) * 430.0f + 20.0f;
        const float tw = 0.5f + 0.5f * std::sin(t_ * (0.6f + 0.5f * Hash01(i + 300)) + static_cast<float>(i) * 1.7f);
        const float r = 0.7f + 1.1f * Hash01(i + 400);
        DrawCircle(x, y, r, Alpha(kIvory, 0.10f + 0.32f * tw));
    }
}

void TitleScene::DrawMotes() const {
    for (const Mote& m : motes_) {
        const float x = m.baseX + std::sin(t_ * m.swayFreq + m.phase) * m.swayAmp;
        const float tw = 0.55f + 0.45f * std::sin(t_ * m.twinkleFreq + m.phase * 2.0f);
        DrawCircle(x, m.y, m.radius, Alpha(m.kind == 0 ? kAccent : kIvory, m.alpha * tw));
    }
}

void TitleScene::DrawMenu(float alpha) const {
    if (alpha <= 0.0f) return;
    const Font ui = Fonts::Instance().ui();
    const float pulse = 0.5f + 0.5f * std::sin(t_ * 2.8f);

    const std::string_view items[kMenuCount] = {title_text::kMenuStart, title_text::kMenuLoad,
                                                title_text::kMenuSettings, title_text::kMenuQuit};
    const float baseY = 494.0f;
    constexpr float kStep = 46.0f;
    for (int i = 0; i < kMenuCount; ++i) {
        const float iy = baseY + static_cast<float>(i) * kStep;
        const bool sel = i == selected_;
        if (sel) {
            // 选中行：淡色横条 + 跳动三角光标
            DrawRectangleGradientH(104, static_cast<int>(iy + 3.0f), 300, 34, Alpha(kAccent, 0.16f * alpha),
                                   Alpha(kAccent, 0.0f));
            DrawRectangle(104, static_cast<int>(iy + 37.0f), 300, 1, Alpha(kAccent, 0.30f * alpha));
            const float ax = 112.0f + std::sin(t_ * 5.0f) * 2.5f;
            const float ay = iy + 20.0f;
            DrawTriangle(Vector2{ax, ay - 8.0f}, Vector2{ax, ay + 8.0f}, Vector2{ax + 13.0f, ay},
                         Alpha(kAccent, (0.6f + 0.4f * pulse) * alpha));
        }
        DrawTextF(ui, items[i], sel ? 146.0f : 140.0f, iy + 2.0f, 27.0f, 2.0f,
                  sel ? Alpha(kIvory, alpha) : Alpha(kIvory, 0.56f * alpha));
    }

    DrawTextF(ui, title_text::kMenuHint, 124.0f, 678.0f, 16.0f, 1.2f, Alpha(kIvory, 0.45f * alpha));

    // 版本信息（右下）
    const float footerW = MeasureTextF(ui, title_text::kFooter, 18.0f, 1.0f);
    DrawTextF(ui, title_text::kFooter, static_cast<float>(kScreenWidth) - 56.0f - footerW,
              static_cast<float>(kScreenHeight) - 44.0f, 18.0f, 1.0f, Alpha(kIvory, 0.38f));
}

void TitleScene::PrintDiagnostics() const {
    std::printf("[smoke] scene=Title selected=%d\n", selected_);
}

}  // namespace zszm