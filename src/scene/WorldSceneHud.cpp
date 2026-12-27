// M8：WorldScene 的 HUD 绘制、小地图 / 地图层渲染缓存（从 WorldScene.cpp 拆出，职责：界面与缓存）
#include "scene/WorldScene.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

#include "app/Game.h"
#include "core/Assets.h"
#include "core/Config.h"
#include "core/Fonts.h"
#include "core/Input.h"
#include "core/Settings.h"

namespace zszm {

namespace {

// 调色板（与标题画面一致：墨绿夜色 + 灵力青绿 #7CF5C4）
constexpr Color kIvory = {244, 240, 223, 255};
constexpr Color kAccent = {124, 245, 196, 255};
constexpr Color kCrit = {255, 214, 110, 255};
constexpr Color kHurt = {255, 118, 104, 255};

Color Alpha(Color c, float a) { return Fade(c, std::clamp(a, 0.0f, 1.0f)); }

void DrawPanel(Rectangle r, float roundness, Color fill, Color border, float borderWidth) {
    DrawRectangleRounded(r, roundness, 8, fill);
    DrawRectangleRoundedLinesEx(r, roundness, 8, borderWidth, border);
}

// 当前绑定键的显示名（键位重绑定后 HUD 提示自动跟随）
std::string KeyLabel(Action action) { return KeyDisplayName(InputMap::Instance().Key(action)); }

// 把模板里的第一个 "%s" 替换成动态键名
std::string FormatKey(std::string_view tpl, const std::string& key) {
    std::string s(tpl);
    const std::size_t pos = s.find("%s");
    if (pos != std::string::npos) s.replace(pos, 2, key);
    return s;
}

// 按宽度折行（UTF-8 码点逐字累加；新手引导气泡用）
std::vector<std::string> WrapTextLocal(const Font& font, const std::string& text, float fontSize, float spacing,
                                       float maxWidth) {
    std::vector<std::string> out;
    std::string line;
    for (std::size_t i = 0; i < text.size();) {
        const unsigned char c = static_cast<unsigned char>(text[i]);
        std::size_t len = 1;
        if ((c & 0xE0) == 0xC0) len = 2;
        else if ((c & 0xF0) == 0xE0) len = 3;
        else if ((c & 0xF8) == 0xF0) len = 4;
        if (i + len > text.size()) len = 1;
        const std::string ch = text.substr(i, len);
        if (!line.empty() && MeasureTextF(font, line + ch, fontSize, spacing) > maxWidth) {
            out.push_back(line);
            line = ch;
        } else {
            line += ch;
        }
        i += len;
    }
    if (!line.empty()) out.push_back(line);
    return out;
}

// 小地图：瓦片 ID → 缩略图颜色（与 gen_art.py 的瓦片主色调一致）
Color MinimapTileColor(int id) {
    switch (id) {
        case 0: return Color{86, 140, 84, 255};    // Grass
        case 1: return Color{64, 114, 70, 255};    // GrassDark
        case 2: return Color{168, 138, 96, 255};   // Dirt
        case 3: return Color{150, 148, 136, 255};  // Cobble
        case 4: return Color{62, 124, 168, 255};   // Water
        case 5: return Color{36, 82, 56, 255};     // Tree
        case 6: return Color{120, 120, 124, 255};  // Rock
        case 7: return Color{52, 104, 62, 255};    // Bush
        case 8: return Color{140, 108, 72, 255};   // Fence
        case 9: return Color{104, 102, 110, 255};  // Wall
        case 10: return Color{122, 166, 110, 255}; // Flowers
        case 11: return Color{156, 122, 80, 255};  // Bridge
        case 12: return Color{196, 180, 126, 255}; // Sand
        case 13: return Color{116, 112, 120, 255}; // RuinFloor
        case 14: return Color{136, 130, 124, 255}; // StoneStep
        case 15: return Color{24, 60, 44, 255};    // DeepForest
        default: return Color{20, 36, 32, 255};
    }
}

constexpr float kMinimapMaxW = 198.0f;
constexpr float kMinimapMaxH = 104.0f;

float MinimapCellSize(int mw, int mh) {
    return std::clamp(std::min(kMinimapMaxW / static_cast<float>(mw), kMinimapMaxH / static_cast<float>(mh)), 1.2f, 8.0f);
}

}  // namespace

// ---------------------------------------------------------------------------
// M8：渲染缓存生命周期
// ---------------------------------------------------------------------------

WorldScene::~WorldScene() {
    if (minimapTex_.id != 0) {
        UnloadRenderTexture(minimapTex_);
        minimapTex_ = RenderTexture2D{};
    }
}

void WorldScene::EnsureRenderCaches() {
    if (!map_.IsLoaded()) return;
    map_.EnsureLayerCache(tileset_);  // 地图层（ground + decor）整图预渲染
    EnsureMinimapCache();             // 小地图底图
}

void WorldScene::EnsureMinimapCache() {
    const int mw = map_.width();
    const int mh = map_.height();
    if (mw <= 0 || mh <= 0) return;
    const float cell = MinimapCellSize(mw, mh);
    const int texW = std::max(1, static_cast<int>(std::ceil(static_cast<float>(mw) * cell)));
    const int texH = std::max(1, static_cast<int>(std::ceil(static_cast<float>(mh) * cell)));
    if (minimapTex_.id != 0 &&
        (minimapTexKey_ != mapId_ || minimapTexW_ != texW || minimapTexH_ != texH)) {
        UnloadRenderTexture(minimapTex_);
        minimapTex_ = RenderTexture2D{};
        minimapTexKey_.clear();
    }
    if (minimapTex_.id != 0) return;

    RenderTexture2D rt = LoadRenderTexture(texW, texH);
    if (rt.id == 0) return;  // 无 GPU 上下文：DrawMinimap 回退逐格绘制
    BeginTextureMode(rt);
    ClearBackground(Color{4, 14, 12, 255});
    for (int ty = 0; ty < mh; ++ty) {
        for (int tx = 0; tx < mw; ++tx) {
            const int decor = map_.DecorAt(tx, ty);
            const int g = decor > 0 ? decor : map_.GroundAt(tx, ty);
            if (g < 0) continue;
            DrawRectangleRec(Rectangle{static_cast<float>(tx) * cell, static_cast<float>(ty) * cell, cell + 0.4f,
                                       cell + 0.4f},
                             MinimapTileColor(g));
        }
    }
    EndTextureMode();
    SetTextureFilter(rt.texture, TEXTURE_FILTER_POINT);
    minimapTex_ = rt;
    minimapTexKey_ = mapId_;
    minimapTexW_ = texW;
    minimapTexH_ = texH;
}

// ---------------------------------------------------------------------------
// HUD
// ---------------------------------------------------------------------------

void WorldScene::DrawWolfPoolHud() const {
    // 有联群狼存活时，顶部中央显示狼群共享血池
    const WolfPackPool* show = nullptr;
    for (const std::shared_ptr<WolfPackPool>& pool : packs_) {
        if (!pool || pool->hp <= 0.0f) continue;
        bool anyLinked = false;
        for (const Enemy& e : enemies_) {
            if (e.IsAlive() && e.pack_linked() && e.pack() == pool) {
                anyLinked = true;
                break;
            }
        }
        if (anyLinked) {
            show = pool.get();
            break;
        }
    }
    if (show == nullptr) return;

    const Font ui = Fonts::Instance().ui();
    const std::string text =
        std::string(world_text::kWolfPoolLabel) + TextFormat("%.0f / %.0f", show->hp, show->maxHp);
    const float tw = MeasureTextF(ui, text, 18.0f, 1.0f);
    const float cx = static_cast<float>(kScreenWidth) * 0.5f;
    const float bw = 240.0f;
    const float bx = cx - bw * 0.5f;
    const float by = 18.0f;
    DrawPanel(Rectangle{bx - 18.0f, by - 6.0f, bw + 36.0f, 64.0f}, 0.25f, Color{20, 8, 10, 175}, Alpha(kHurt, 0.55f),
              1.2f);
    DrawTextF(ui, text, cx - tw * 0.5f, by, 18.0f, 1.0f, Color{255, 224, 214, 255});
    const float ratio = show->maxHp > 0.0f ? std::clamp(show->hp / show->maxHp, 0.0f, 1.0f) : 0.0f;
    DrawRectangleRec(Rectangle{bx, by + 32.0f, bw, 8.0f}, Color{50, 20, 22, 220});
    if (ratio > 0.0f) DrawRectangleRec(Rectangle{bx, by + 32.0f, bw * ratio, 8.0f}, Color{232, 86, 78, 255});
    DrawRectangleLinesEx(Rectangle{bx, by + 32.0f, bw, 8.0f}, 1.0f, Alpha(kHurt, 0.7f));
}

void WorldScene::DrawHud(const Game& game) const {
    (void)game;
    const Font ui = Fonts::Instance().ui();

    // 左上：区域名
    DrawRectangle(24, 24, 4, 44, kAccent);
    DrawTextF(ui, map_.name(), 40.0f, 18.0f, 30.0f, 2.0f, kIvory);
    DrawTextF(ui, map_.subtitle(), 40.0f, 54.0f, 16.0f, 1.0f, Alpha(kAccent, 0.85f));

    // 左上：玩家状态（等级 / 种族 / HP / 灵力 / 经验 / 灵石 / 连段）
    DrawPlayerStatus();

    // 左上：队伍面板（M4-4/5：指令 + 三队友血条 / 倒地倒计时）
    DrawAllyPanel();

    // M6：左下小地图（Tab 开关）与新手引导气泡
    if (!legacyMode_ && Settings::Instance().minimap()) DrawMinimap();
    DrawTutorial();

    // 右下：技能条（M4-1/2：K 传送 / L 领域 冷却与生效）
    DrawSkillBar();

    // 顶部中央：狼群共享血池（M3-7）
    DrawWolfPoolHud();

    // 右上：操作提示（键名随当前绑定动态生成；Boss 血条显示时让位给顶部中央的 Boss 标题）
    if (!bossActive_) {
        const std::string hint = KeyLabel(Action::MoveUp) + KeyLabel(Action::MoveLeft) +
                                 KeyLabel(Action::MoveDown) + KeyLabel(Action::MoveRight) +
                                 std::string(world_text::kHintMove) + KeyLabel(Action::Attack) +
                                 std::string(world_text::kHintAttack) + KeyLabel(Action::Teleport) +
                                 std::string(world_text::kHintTeleport) + KeyLabel(Action::Domain) +
                                 std::string(world_text::kHintDomain) + KeyLabel(Action::Dodge) +
                                 std::string(world_text::kHintDodge) + KeyLabel(Action::TeamCommand) +
                                 std::string(world_text::kHintCommand) + KeyLabel(Action::Interact) +
                                 std::string(world_text::kHintInteract) + KeyLabel(Action::QuestPanel) +
                                 std::string(world_text::kHintMinimap) + KeyLabel(Action::Pause) +
                                 std::string(world_text::kHintPause) + "F1" + std::string(world_text::kHintDebug);
        const float hintW = MeasureTextF(ui, hint, 17.0f, 1.0f);
        DrawTextF(ui, hint, static_cast<float>(kScreenWidth) - 24.0f - hintW, 24.0f, 17.0f, 1.0f,
                  Alpha(kIvory, 0.66f));
    }

    // 右下：版本 / 阶段
    const float stageW = MeasureTextF(ui, world_text::kStage, 15.0f, 1.0f);
    DrawTextF(ui, world_text::kStage, static_cast<float>(kScreenWidth) - 24.0f - stageW,
              static_cast<float>(kScreenHeight) - 32.0f, 15.0f, 1.0f, Alpha(kIvory, 0.38f));

    // M5：任务追踪面板 / 交互提示 / Boss 血条 / 演出黑边
    DrawHudM5(game);
}

void WorldScene::DrawPlayerStatus() const {
    const Font ui = Fonts::Instance().ui();
    const float x = 24.0f;
    const float y = 84.0f;
    const float bw = 190.0f;

    // 等级 + 名字 + 种族（红名时名字变红并显示剩余秒数）
    const bool red = player_.red_name();
    std::string title = std::string(world_text::kHudLvPrefix) + std::to_string(player_.level()) +
                        std::string(world_text::kHudNameMid) + std::string(world_text::kPlayerName) +
                        std::string(world_text::kHudRaceMid) + std::string(RaceName(player_.race()));
    if (red) {
        title += std::string(world_text::kHudRaceMid) + std::string(world_text::kHudRedPrefix) +
                 std::string(TextFormat("%.0f", std::ceil(player_.red_name_left()))) + std::string(world_text::kTimeSuffix);
    }
    DrawTextF(ui, title, x, y, 18.0f, 0.8f, red ? kHurt : kIvory);

    // HP 条
    const float hpY = y + 26.0f;
    const float hpH = 11.0f;
    DrawRectangleRec(Rectangle{x - 2.0f, hpY - 2.0f, bw + 4.0f, hpH + 4.0f}, Color{6, 20, 17, 190});
    DrawRectangleLinesEx(Rectangle{x - 2.0f, hpY - 2.0f, bw + 4.0f, hpH + 4.0f}, 1.0f, Alpha(kAccent, 0.45f));
    const float hpRatio = std::clamp(player_.hp_ratio(), 0.0f, 1.0f);
    if (hpRatio > 0.0f) DrawRectangleRec(Rectangle{x, hpY, bw * hpRatio, hpH}, hpRatio < 0.3f ? kHurt : kAccent);
    const std::string hpText =
        std::string(world_text::kHudHpPrefix) + TextFormat("%.0f / %.0f", player_.hp(), player_.max_hp());
    const float hpW = MeasureTextF(ui, hpText, 14.0f, 0.5f);
    DrawTextF(ui, hpText, x + bw + 10.0f, hpY - 3.0f, 14.0f, 0.5f, Alpha(kIvory, 0.85f));
    if (player_.ComboWindowActive()) {
        const std::string combo = std::string(world_text::kComboPrefix) + std::to_string(player_.combo_stage());
        DrawTextF(ui, combo, x + bw + 10.0f + hpW + 12.0f, hpY - 3.0f, 14.0f, 0.5f, Alpha(kCrit, 0.9f));
    }

    // 灵力条
    const float mpY = y + 45.0f;
    const float mpH = 6.0f;
    const Color mpCol{104, 196, 246, 255};
    DrawRectangleRec(Rectangle{x - 2.0f, mpY - 2.0f, bw + 4.0f, mpH + 4.0f}, Color{6, 20, 17, 190});
    DrawRectangleLinesEx(Rectangle{x - 2.0f, mpY - 2.0f, bw + 4.0f, mpH + 4.0f}, 1.0f, Alpha(mpCol, 0.45f));
    const float mpRatio = player_.max_mp() > 0.0f ? std::clamp(player_.mp() / player_.max_mp(), 0.0f, 1.0f) : 0.0f;
    if (mpRatio > 0.0f) DrawRectangleRec(Rectangle{x, mpY, bw * mpRatio, mpH}, mpCol);
    const std::string mpText =
        std::string(world_text::kHudMpPrefix) + TextFormat("%.0f / %.0f", player_.mp(), player_.max_mp());
    DrawTextF(ui, mpText, x + bw + 10.0f, mpY - 4.0f, 13.0f, 0.5f, Alpha(kIvory, 0.78f));

    // 经验条（当前等级内进度；满级填满）
    const float xpY = y + 60.0f;
    const float xpH = 4.0f;
    const int need = player_.xp_need();
    const float xpRatio = need > 0 ? std::clamp(static_cast<float>(player_.xp_into_level()) / static_cast<float>(need),
                                                0.0f, 1.0f)
                                   : 1.0f;
    DrawRectangleRec(Rectangle{x, xpY, bw, xpH}, Color{6, 20, 17, 200});
    if (xpRatio > 0.0f) DrawRectangleRec(Rectangle{x, xpY, bw * xpRatio, xpH}, kCrit);
    const std::string xpText =
        need > 0 ? std::string(world_text::kHudXpPrefix) + TextFormat("%d / %d", player_.xp_into_level(), need)
                 : std::string(world_text::kHudXpPrefix) + TextFormat("%d", player_.xp_pool());
    DrawTextF(ui, xpText, x + bw + 10.0f, xpY - 5.0f, 13.0f, 0.5f, Alpha(kCrit, 0.85f));

    // 灵石 + 击杀
    const std::string res = std::string(world_text::kHudSpiritPrefix) + std::to_string(spirit_) +
                            std::string(world_text::kHudKillsMid) + std::string(world_text::kHudKillsPrefix) +
                            std::to_string(kills_);
    DrawTextF(ui, res, x, xpY + xpH + 8.0f, 14.0f, 0.5f, Alpha(kIvory, 0.72f));
}

void WorldScene::DrawAllyPanel() const {
    // M4-4/5：队伍面板 —— 指令行 + 三队友（名字 · 定位 · Lv / 血条 / 血量或倒地倒计时）
    const Font ui = Fonts::Instance().ui();
    const float x = 24.0f;
    float y = 196.0f;
    const std::string head = std::string(world_text::kTeamPanelPrefix) + std::string(TeamCommandName(teamCommand_)) +
                             std::string(world_text::kTeamPanelHint);
    DrawPanel(Rectangle{x - 8.0f, y - 4.0f, 214.0f, 96.0f}, 0.14f, Color{6, 20, 17, 140}, Alpha(kAccent, 0.28f), 1.0f);
    DrawTextF(ui, head, x, y, 14.0f, 0.5f, Alpha(kAccent, 0.92f));
    y += 22.0f;
    static const Color kAllyCols[kCompanionCount] = {{255, 170, 200, 255}, {140, 220, 150, 255}, {255, 184, 96, 255}};
    for (int i = 0; i < static_cast<int>(allies_.size()); ++i) {
        const Companion& a = allies_[i];
        const Color col = kAllyCols[i % kCompanionCount];
        const bool down = a.Downed();
        const std::string name =
            std::string(a.def().name) + std::string(world_text::kHudRaceMid) + std::string(a.def().role) +
            std::string(world_text::kHudNameMid) + std::string(world_text::kHudLvPrefix) + std::to_string(a.level());
        DrawTextF(ui, name, x, y, 13.0f, 0.5f, down ? kHurt : Alpha(kIvory, 0.88f));
        DrawRectangleRec(Rectangle{x, y + 17.0f, 120.0f, 5.0f}, Color{6, 20, 17, 200});
        if (!down) {
            const float r = std::clamp(a.hp_ratio(), 0.0f, 1.0f);
            if (r > 0.0f) DrawRectangleRec(Rectangle{x, y + 17.0f, 120.0f * r, 5.0f}, a.hp_ratio() < 0.3f ? kHurt : col);
        }
        const std::string st = down ? (std::string(world_text::kAllyDownTag) + TextFormat("%.1fs", a.down_timer()))
                                    : TextFormat("%.0f / %.0f", a.hp(), a.max_hp());
        DrawTextF(ui, st, x + 128.0f, y + 11.0f, 13.0f, 0.5f, down ? kHurt : Alpha(kIvory, 0.72f));
        y += 26.0f;
    }
}

void WorldScene::DrawMinimap() const {
    // M6-3：左下小地图面板（区域缩略图 + 目标 / 敌人 / 队友 / 玩家点位）
    // M8：底图在 Update 中预烘焙成 RenderTexture，每帧只画 1 次贴图 + 动态点位；缓存未就绪时回退逐格绘制
    if (!map_.IsLoaded()) return;
    const Font ui = Fonts::Instance().ui();
    const int mw = map_.width();
    const int mh = map_.height();
    const float x = 16.0f;
    const float y = 300.0f;
    const float w = 222.0f;
    const float cell = MinimapCellSize(mw, mh);
    const float tw = static_cast<float>(mw) * cell;
    const float th = static_cast<float>(mh) * cell;
    const float ph = 30.0f + th + 10.0f;
    DrawPanel(Rectangle{x, y, w, ph}, 0.12f, Color{6, 20, 17, 172}, Alpha(kAccent, 0.30f), 1.0f);
    DrawTextF(ui, world_text::kMinimapTitle, x + 12.0f, y + 6.0f, 14.0f, 0.5f, Alpha(kAccent, 0.92f));
    const std::string tab = KeyLabel(Action::QuestPanel);
    const float tabW = MeasureTextF(ui, tab, 12.0f, 0.4f);
    DrawTextF(ui, tab, x + w - 12.0f - tabW, y + 8.0f, 12.0f, 0.4f, Alpha(kIvory, 0.45f));

    const float ox = x + (w - tw) * 0.5f;
    const float oy = y + 28.0f;
    const float ts = static_cast<float>(std::max(1, map_.tile_size()));
    DrawRectangleRec(Rectangle{x + 8.0f, oy - 2.0f, w - 16.0f, th + 4.0f}, Color{4, 14, 12, 210});
    if (minimapTex_.id != 0 && minimapTexKey_ == mapId_) {
        const Rectangle src{0.0f, 0.0f, static_cast<float>(minimapTexW_), -static_cast<float>(minimapTexH_)};
        DrawTextureRec(minimapTex_.texture, src, Vector2{ox, oy}, WHITE);
    } else {
        for (int ty = 0; ty < mh; ++ty) {
            for (int tx = 0; tx < mw; ++tx) {
                const int decor = map_.DecorAt(tx, ty);
                const int g = decor > 0 ? decor : map_.GroundAt(tx, ty);
                if (g < 0) continue;
                DrawRectangleRec(Rectangle{ox + static_cast<float>(tx) * cell, oy + static_cast<float>(ty) * cell,
                                           cell + 0.4f, cell + 0.4f},
                                 MinimapTileColor(g));
            }
        }
    }
    auto dot = [&](float px, float py, float r, Color c) {
        const float mx = ox + px / ts * cell;
        const float my = oy + py / ts * cell;
        DrawCircleV(Vector2{mx, my}, r, c);
    };
    // 物件点位
    for (const MapObject& ob : map_.objects()) {
        if (ob.type == "area" || ob.type == "door") continue;
        if (ob.type == "chest" && openedChests_.count(mapId_ + ":" + ob.id) > 0) continue;
        if (ob.type == "pickup" && claimedPickups_.count(mapId_ + ":" + ob.id) > 0) continue;
        Color c{244, 240, 223, 200};
        float r = 1.8f;
        if (ob.type == "savepoint") { c = kAccent; r = 2.2f; }
        else if (ob.type == "portal") { c = Color{104, 196, 246, 255}; r = 2.2f; }
        else if (ob.type == "chest" || ob.type == "pickup") { c = kCrit; r = 2.0f; }
        else if (ob.type == "shop") c = Color{255, 170, 120, 255};
        else if (ob.type == "npc") c = Color{244, 240, 223, 190};
        else if (ob.type == "trialgate" || ob.type == "altar") { c = Color{236, 120, 108, 255}; r = 2.2f; }
        else if (ob.type == "deer") c = Color{255, 170, 200, 255};
        else if (ob.type == "noticeboard") c = Color{200, 180, 120, 255};
        dot(ob.x, ob.y, r, c);
    }
    // 敌人（仇恨中的红点；精英 / Boss 略大）
    for (const Enemy& e : enemies_) {
        if (!e.IsAlive() || !e.aggro()) continue;
        dot(e.pos().x, e.pos().y, e.id() == "juntian" ? 3.0f : 2.0f, e.id() == "juntian" ? kCrit : kHurt);
    }
    // 队友
    for (const Companion& a : allies_) {
        Color c{255, 170, 200, 255};
        if (a.kind() == CompanionKind::Agen) c = Color{140, 220, 150, 255};
        else if (a.kind() == CompanionKind::Shanxin) c = Color{255, 184, 96, 255};
        dot(a.pos().x, a.pos().y, 2.0f, a.Downed() ? Alpha(c, 0.45f) : c);
    }
    // 玩家（带外圈，便于定位）
    const float px = ox + player_.pos().x / ts * cell;
    const float py = oy + player_.pos().y / ts * cell;
    DrawCircleV(Vector2{px, py}, 4.2f, Alpha(kAccent, 0.35f));
    DrawCircleV(Vector2{px, py}, 2.4f, kIvory);
}

void WorldScene::DrawTutorial() const {
    // M6-3：新手引导气泡（新游戏云栖镇 6 步；完成后隐藏）
    if (!tutorialActive_ || tutorialStep_ < 0 || tutorialStep_ >= 6) return;
    const Font ui = Fonts::Instance().ui();
    static const std::string_view kTpl[6] = {world_text::kTutorialMove,     world_text::kTutorialTalk,
                                             world_text::kTutorialAttack,   world_text::kTutorialDodge,
                                             world_text::kTutorialTeleport, world_text::kTutorialDomain};
    std::string key;
    switch (tutorialStep_) {
        case 0:
            key = KeyLabel(Action::MoveUp) + KeyLabel(Action::MoveLeft) + KeyLabel(Action::MoveDown) +
                  KeyLabel(Action::MoveRight);
            break;
        case 1: key = KeyLabel(Action::Interact); break;
        case 2: key = KeyLabel(Action::Attack); break;
        case 3: key = KeyLabel(Action::Dodge); break;
        case 4: key = KeyLabel(Action::Teleport); break;
        default: key = KeyLabel(Action::Domain); break;
    }
    const std::string body = FormatKey(kTpl[tutorialStep_], key);
    const float x = 16.0f;
    const float y = 460.0f;
    const float w = 222.0f;
    const std::vector<std::string> lines = WrapTextLocal(ui, body, 15.0f, 0.6f, w - 28.0f);
    const float ph = 32.0f + static_cast<float>(lines.size()) * 21.0f + 10.0f;
    const float pulse = 0.5f + 0.5f * std::sin(tutorialTimer_ * 4.0f);
    DrawPanel(Rectangle{x, y, w, ph}, 0.10f, Color{6, 20, 17, 190}, Alpha(kCrit, 0.42f + 0.30f * pulse), 1.3f);
    DrawTextF(ui, TextFormat(std::string(world_text::kTutorialTitle).c_str(), tutorialStep_ + 1, 6), x + 12.0f,
              y + 6.0f, 14.0f, 0.5f, kCrit);
    float ly = y + 28.0f;
    for (const std::string& ln : lines) {
        DrawTextF(ui, ln, x + 12.0f, ly, 15.0f, 0.6f, Alpha(kIvory, 0.92f));
        ly += 21.0f;
    }
}

void WorldScene::DrawSkillBar() const {
    // M4-1/2：右下角、版本号上方两个技能块（K 传送 / L 领域）
    const Font ui = Fonts::Instance().ui();
    struct Chip {
        std::string key;
        std::string_view name;
        std::string state;
        float ratio = 1.0f;
        int mode = 1;  // 0 冷却中 / 1 就绪 / 2 生效中
        int icon = -1; // M6：icons.png 单元格下标（-1 = 无图标）
    };
    Chip chips[2];
    chips[0].key = KeyLabel(Action::Teleport) + " ";
    chips[0].name = world_text::kSkillTeleport;
    chips[0].icon = 9;
    if (player_.teleport_cooldown() > 0.0f) {
        const float full = std::max(0.1f, TeleportCooldownFor(player_.level()));
        chips[0].state = std::string(world_text::kSkillCooldownPrefix) + TextFormat("%.1fs", player_.teleport_cooldown());
        chips[0].ratio = player_.teleport_cooldown() / full;
        chips[0].mode = 0;
    } else {
        chips[0].state = std::string(world_text::kSkillReady);
        chips[0].mode = 1;
    }
    chips[1].key = KeyLabel(Action::Domain) + " ";
    chips[1].name = world_text::kSkillDomain;
    chips[1].icon = 10;
    if (player_.domain_active()) {
        chips[1].state = std::string(world_text::kSkillActivePrefix) + TextFormat("%.1fs", player_.domain_time_left());
        chips[1].ratio = std::clamp(player_.domain_time_left() / std::max(0.1f, DomainDurationFor(player_.level())),
                                    0.0f, 1.0f);
        chips[1].mode = 2;
    } else if (player_.domain_cooldown() > 0.0f) {
        chips[1].state = std::string(world_text::kSkillCooldownPrefix) + TextFormat("%.1fs", player_.domain_cooldown());
        chips[1].ratio = player_.domain_cooldown() / kDomainCooldown;
        chips[1].mode = 0;
    } else {
        chips[1].state = std::string(world_text::kSkillReady);
        chips[1].mode = 1;
    }

    const float cw = 158.0f;
    const float ch = 42.0f;
    const float gap = 10.0f;
    const float y = static_cast<float>(kScreenHeight) - 32.0f - 10.0f - ch;
    const float x2 = static_cast<float>(kScreenWidth) - 24.0f - cw;
    const float x1 = x2 - gap - cw;
    for (int i = 0; i < 2; ++i) {
        const float x = i == 0 ? x1 : x2;
        const Color base = chips[i].mode == 1 ? kAccent : (chips[i].mode == 2 ? kCrit : Color{160, 180, 170, 255});
        DrawPanel(Rectangle{x, y, cw, ch}, 0.22f, Color{6, 20, 17, 190}, Alpha(base, chips[i].mode == 0 ? 0.40f : 0.62f),
                  1.2f);
        if (chips[i].mode == 0) {
            DrawRectangleRec(Rectangle{x + 6.0f, y + ch - 7.0f, (cw - 12.0f) * std::clamp(chips[i].ratio, 0.0f, 1.0f), 3.0f},
                             Alpha(base, 0.55f));
        } else if (chips[i].mode == 2) {
            DrawRectangleRec(Rectangle{x + 6.0f, y + ch - 7.0f, (cw - 12.0f) * chips[i].ratio, 3.0f}, Alpha(kCrit, 0.85f));
        }
        const std::string keyName = chips[i].key + std::string(chips[i].name);
        float textX = x + 10.0f;
        if (icons_.id != 0 && chips[i].icon >= 0) {
            // M6-4：技能图标（icons.png 6 列 × 2 行，32px 单元）
            const int col = chips[i].icon % 6;
            const int row = chips[i].icon / 6;
            const Rectangle src{static_cast<float>(col * 32), static_cast<float>(row * 32), 32.0f, 32.0f};
            const Rectangle dst{x + 6.0f, y + 6.0f, 30.0f, 30.0f};
            DrawTexturePro(icons_, src, dst, Vector2{0.0f, 0.0f}, 0.0f,
                           chips[i].mode == 0 ? Alpha(WHITE, 0.45f) : WHITE);
            textX = x + 40.0f;
        }
        DrawTextF(ui, keyName, textX, y + 8.0f, 16.0f, 0.8f, chips[i].mode == 0 ? Alpha(kIvory, 0.62f) : kIvory);
        const float sw = MeasureTextF(ui, chips[i].state, 13.0f, 0.5f);
        DrawTextF(ui, chips[i].state, x + cw - 10.0f - sw, y + 11.0f, 13.0f, 0.5f,
                  Alpha(base, chips[i].mode == 0 ? 0.85f : 0.96f));
    }
}

void WorldScene::DrawDebugPanel(const Game& game) const {
    const Font ui = Fonts::Instance().ui();
    const Assets& assets = Assets::Instance();

    // 左下角（避开玩家出生位置与左上 HUD）
    const float x = 20.0f;
    const float w = 620.0f;
    const float lineH = 25.0f;
    const float h = 96.0f + lineH * 15.0f;  // M5：增 F12/P 快捷键行与剧情行（共 15 行）
    const float y = static_cast<float>(kScreenHeight) - h - 18.0f;

    DrawPanel(Rectangle{x, y, w, h}, 0.05f, Color{6, 20, 17, 226}, Alpha(kAccent, 0.50f), 1.5f);
    DrawTextF(ui, world_text::kDebugHeader, x + 16.0f, y + 10.0f, 20.0f, 1.5f, kAccent);
    const float closeW = MeasureTextF(ui, world_text::kDebugClose, 15.0f, 0.5f);
    DrawTextF(ui, world_text::kDebugClose, x + w - 16.0f - closeW, y + 14.0f, 15.0f, 0.5f, Alpha(kIvory, 0.55f));

    float ly = y + 44.0f;
    auto line = [&](const std::string& s, Color c) {
        DrawTextF(ui, s, x + 16.0f, ly, 16.0f, 0.6f, c);
        ly += lineH;
    };

    // 1. FPS / 帧时间
    line(std::string(world_text::kDebugFps) + TextFormat("%.0f", game.fps()) + std::string(world_text::kDebugFrameMs) +
             TextFormat("%.1f", 1000.0f / std::max(game.fps(), 1.0f)) + std::string(world_text::kDebugMs),
         kIvory);

    // 2. 地图
    line(std::string(world_text::kDebugMapPrefix) + map_.name() + std::string(world_text::kDebugGridMiddle) +
             TextFormat("%d×%d", map_.width(), map_.height()) + std::string(world_text::kDebugGridSuffix),
         kIvory);

    // 3. 玩家位置 / 所在格 / 状态 / 生命
    const float ts = static_cast<float>(map_.tile_size());
    const Vector2 p = player_.pos();
    const int tx = static_cast<int>(std::floor(p.x / ts));
    const int ty = static_cast<int>(std::floor(p.y / ts));
    line(std::string(world_text::kDebugPlayerPrefix) + TextFormat("(%.1f, %.1f)", p.x, p.y) +
             std::string(world_text::kDebugTilePrefix) + TextFormat("(%d, %d)", tx, ty) +
             std::string(world_text::kDebugStatusPrefix) + std::string(PlayerStateName(player_.state())) +
             std::string(world_text::kDebugHpPrefix) + TextFormat("%.0f/%.0f", player_.hp(), player_.max_hp()),
         kIvory);

    // 4. 镜头 / 震屏
    const Vector2 ct = cam_.target();
    const Vector2 off = cam_.offset();
    line(std::string(world_text::kDebugCameraPrefix) + TextFormat("(%.1f, %.1f)", ct.x, ct.y) +
             std::string(world_text::kDebugShakePrefix) + TextFormat("(%.1f, %.1f)", off.x, off.y),
         kIvory);

    // 5. 敌人统计
    int alive = 0;
    int aggro = 0;
    for (const Enemy& e : enemies_) {
        if (!e.IsAlive()) continue;
        ++alive;
        if (e.aggro()) ++aggro;
    }
    line(std::string(world_text::kDebugEnemiesPrefix) + TextFormat("%d", alive) +
             std::string(world_text::kDebugEnemiesMid) + TextFormat("%d", totalEnemies_) +
             std::string(world_text::kDebugAggroMid) + TextFormat("%d", aggro) +
             std::string(world_text::kDebugKillsMid) + TextFormat("%d", kills_),
         kIvory);

    // 6. 成长（M3）：等级 / 种族 / 经验 / 灵力 / 灵石 / 红名
    const std::string redPart =
        player_.red_name() ? (std::string(TextFormat("%.0f", player_.red_name_left())) + std::string(world_text::kTimeSuffix))
                           : std::string(world_text::kDebugRedNone);
    line(std::string(world_text::kDebugGrowthPrefix) + std::to_string(player_.level()) +
             std::string(world_text::kDebugRaceMid) + std::string(RaceName(player_.race())) +
             std::string(world_text::kDebugXpMid) + TextFormat("%d/%d", player_.xp_into_level(), player_.xp_need()) +
             std::string(world_text::kDebugPoolPrefix) + std::to_string(player_.xp_pool()) +
             std::string(world_text::kDebugMpMid) + TextFormat("%.0f/%.0f", player_.mp(), player_.max_mp()) +
             std::string(world_text::kDebugSpiritMid) + std::to_string(spirit_) +
             std::string(world_text::kDebugRedMid) + redPart,
         kIvory);

    // 7. 技能（M4）：传送 / 领域 / 脱战计时
    std::string tpState;
    if (player_.teleport_cooldown() > 0.0f) {
        tpState = std::string(world_text::kSkillCooldownPrefix) + TextFormat("%.1fs", player_.teleport_cooldown());
    } else {
        tpState = std::string(world_text::kSkillReady);
    }
    std::string dmState;
    if (player_.domain_active()) {
        dmState = std::string(world_text::kSkillActivePrefix) + TextFormat("%.1fs", player_.domain_time_left());
    } else if (player_.domain_cooldown() > 0.0f) {
        dmState = std::string(world_text::kSkillCooldownPrefix) + TextFormat("%.1fs", player_.domain_cooldown());
    } else {
        dmState = std::string(world_text::kSkillReady);
    }
    line(std::string(world_text::kDebugSkillsPrefix) + tpState + std::string(world_text::kDebugDomainMid) + dmState +
             std::string(world_text::kDebugOutCombatMid) + TextFormat("%.1fs", player_.out_of_combat()),
         kIvory);

    // 8. 队友（M4）：血量 / 倒地 / 当前指令
    std::string teamLine = std::string(world_text::kDebugTeamPrefix);
    for (std::size_t i = 0; i < allies_.size(); ++i) {
        const Companion& a = allies_[i];
        if (i > 0) teamLine += std::string(world_text::kDebugAllySep);
        if (a.IsAlive()) {
            teamLine += std::string(a.def().name) + TextFormat(" %.0f/%.0f", a.hp(), a.max_hp());
        } else {
            teamLine += std::string(a.def().name) + std::string(world_text::kHudNameMid) +
                        std::string(world_text::kDebugAllyDown);
        }
    }
    teamLine += std::string(world_text::kDebugTeamMid) + std::string(TeamCommandName(teamCommand_));
    line(teamLine, kIvory);

    // 9. 资源缓存统计
    line(std::string(world_text::kDebugCachePrefix) + TextFormat("%zu", assets.texture_count()) +
             std::string(world_text::kDebugCacheJson) + TextFormat("%zu", assets.json_count()) +
             std::string(world_text::kDebugCacheSound) + TextFormat("%zu", assets.sound_count()),
         kIvory);

    // 10-12. 调试快捷键（三行）
    line(std::string(world_text::kDebugKeys1), Alpha(kIvory, 0.72f));
    line(std::string(world_text::kDebugKeys2), Alpha(kIvory, 0.72f));
    line(std::string(world_text::kDebugKeys3), Alpha(kIvory, 0.72f));

    // 13. 当前传送点
    std::string spawnLine = std::string(world_text::kDebugSpawnPrefix) + TextFormat("%d ", static_cast<int>(spawnIndex_));
    if (spawnIndex_ < map_.spawns().size()) spawnLine += map_.spawns()[spawnIndex_].name;
    line(spawnLine, Alpha(kAccent, 0.90f));

    // 14. M5 调试快捷键
    line(std::string(world_text::kDebugKeys4), Alpha(kIvory, 0.72f));

    // 15. M5 剧情进度
    const QuestDef* curMain = quests_.CurrentMain();
    const std::string storyLine = std::string(world_text::kDebugStoryPrefix) +
                                  (curMain != nullptr ? curMain->id
                                                      : (legacyMode_ ? std::string(world_text::kDebugStoryNone)
                                                                     : std::string(world_text::kQuestPanelMainDone)));
    line(storyLine, Alpha(kCrit, 0.90f));
}

void WorldScene::DrawDamageVignette() const {
    if (damageFlash_ <= 0.0f) return;
    const float a = std::clamp(damageFlash_ / 0.4f, 0.0f, 1.0f);
    const int band = 48;
    const Color edge{190, 36, 28, static_cast<unsigned char>(105.0f * a)};
    const Color clear{190, 36, 28, 0};
    DrawRectangleGradientH(0, 0, band, kScreenHeight, edge, clear);
    DrawRectangleGradientH(kScreenWidth - band, 0, band, kScreenHeight, clear, edge);
    DrawRectangleGradientV(0, 0, kScreenWidth, band, edge, clear);
    DrawRectangleGradientV(0, kScreenHeight - band, kScreenWidth, band, clear, edge);
}

void WorldScene::DrawToast() const {
    if (toastTimer_ <= 0.0f || toastText_.empty()) return;
    const Font ui = Fonts::Instance().ui();
    const float a = std::clamp(toastTimer_ / 0.35f, 0.0f, 1.0f);
    const float w = MeasureTextF(ui, toastText_, 21.0f, 1.2f) + 64.0f;
    const float h = 46.0f;
    const Rectangle box{(static_cast<float>(kScreenWidth) - w) * 0.5f,
                        static_cast<float>(kScreenHeight) - 104.0f, w, h};
    DrawPanel(box, 0.5f, Color{6, 20, 17, static_cast<unsigned char>(215.0f * a)}, Alpha(kAccent, 0.55f * a), 1.5f);
    DrawTextF(ui, toastText_, box.x + 32.0f, box.y + 10.0f, 21.0f, 1.2f, Alpha(kIvory, 0.95f * a));
}

}  // namespace zszm