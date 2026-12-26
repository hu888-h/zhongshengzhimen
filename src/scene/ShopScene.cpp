#include "scene/ShopScene.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "app/Game.h"
#include "core/Assets.h"
#include "core/Fonts.h"
#include "core/Input.h"

namespace zszm {

namespace {

constexpr float kW = 1280.0f;
constexpr float kH = 720.0f;
constexpr float kPanelX = 240.0f;
constexpr float kPanelY = 108.0f;
constexpr float kPanelW = 800.0f;
constexpr float kPanelH = 520.0f;
constexpr float kRowY = 214.0f;
constexpr float kRowH = 62.0f;

constexpr std::string_view kShopTexts[] = {
    "云栖杂货铺", "W/S 选择 · Enter 购买 · Esc 离开", "灵石", "已装备", "已拥有", "价格",
    "灵石不足", "购买成功：", "已装备该物品", "已拥有该物品", "按 Enter 购买", "Esc 离开",
};

Color WithAlpha(Color c, float a) {
    return Color{c.r, c.g, c.b, static_cast<unsigned char>(std::clamp(a, 0.0f, 1.0f) * 255.0f)};
}

}  // namespace

ShopScene::ShopScene(Inventory& inv, int* spirit, std::shared_ptr<ShopResult> out)
    : inv_(inv), spirit_(spirit), out_(std::move(out)) {
    if (!out_) out_ = std::make_shared<ShopResult>();
    if (!spirit_) spirit_ = &out_->spent;  // 理论上不会发生（始终传入 WorldScene::spirit_）
    goods_ = {ItemId::RevivePill, ItemId::SpiritPill, ItemId::IronClaw, ItemId::FeatherBoots,
              ItemId::HeartMirror};
}

void ShopScene::OnEnter(Game& game) {
    (void)game;
    t_ = 0.0f;
    selected_ = 0;
    message_.clear();
    messageTimer_ = 0.0f;
    std::vector<std::string_view> texts;
    for (std::string_view s : kShopTexts) texts.push_back(s);
    for (ItemId id : goods_) {
        const ItemDef& d = ItemDefOf(id);
        texts.push_back(d.name);
        texts.push_back(d.desc);
        texts.push_back(ItemTypeName(d.type));
    }
    Fonts::Instance().EnsureUiTexts(texts);
}

void ShopScene::Say(std::string msg) {
    message_ = std::move(msg);
    messageTimer_ = 2.2f;
}

void ShopScene::TryBuy() {
    const ItemDef& d = ItemDefOf(goods_[static_cast<size_t>(selected_)]);
    if (d.price <= 0) return;
    if (IsEquipment(d.type) && inv_.equipped(d.id)) {
        Say("已装备该物品");
        return;
    }
    if (*spirit_ < d.price) {
        Say("灵石不足");
        return;
    }
    *spirit_ -= d.price;
    inv_.Acquire(d.id, 1);
    out_->spent += d.price;
    out_->purchases += 1;
    out_->lastItem = d.idStr;
    out_->lastName = std::string(d.name);
    Say("购买成功：" + std::string(d.name));
}

void ShopScene::Update(Game& game, float dt) {
    t_ += dt;
    if (messageTimer_ > 0.0f) {
        messageTimer_ -= dt;
        if (messageTimer_ <= 0.0f) message_.clear();
    }
    InputMap& input = InputMap::Instance();
    const int n = static_cast<int>(goods_.size());
    if (input.Pressed(Action::MoveUp)) selected_ = (selected_ + n - 1) % n;
    if (input.Pressed(Action::MoveDown)) selected_ = (selected_ + 1) % n;
    if (input.Pressed(Action::Confirm)) TryBuy();
    if (input.Pressed(Action::Pause) || input.Pressed(Action::Interact)) {
        out_->closed = true;
        game.PopScene();
    }
}

void ShopScene::Draw(const Game& game) {
    (void)game;
    Font ui = Fonts::Instance().ui();
    DrawRectangle(0, 0, static_cast<int>(kW), static_cast<int>(kH), Color{0, 0, 0, 120});

    const Rectangle panel{kPanelX, kPanelY, kPanelW, kPanelH};
    DrawRectangleRounded(panel, 0.04f, 8, Color{16, 20, 28, 244});
    DrawRectangleRoundedLinesEx(panel, 0.04f, 8, 2.0f, WithAlpha({255, 214, 110, 255}, 0.72f));

    DrawTextF(ui, "云栖杂货铺", kPanelX + 32.0f, kPanelY + 22.0f, 34.0f, 2.0f, {255, 224, 150, 255});
    char buf[96];
    std::snprintf(buf, sizeof(buf), "灵石 %d", *spirit_);
    const float sw = MeasureTextF(ui, buf, 24.0f, 1.2f);
    DrawTextF(ui, buf, kPanelX + kPanelW - sw - 34.0f, kPanelY + 28.0f, 24.0f, 1.2f, {124, 245, 196, 255});
    DrawRectangle(static_cast<int>(kPanelX + 28.0f), static_cast<int>(kPanelY + 76.0f),
                  static_cast<int>(kPanelW - 56.0f), 2, WithAlpha({255, 224, 150, 255}, 0.28f));

    for (size_t i = 0; i < goods_.size(); ++i) {
        const ItemDef& d = ItemDefOf(goods_[i]);
        const float ry = kRowY + static_cast<float>(i) * kRowH;
        const bool sel = static_cast<int>(i) == selected_;
        const Rectangle row{kPanelX + 24.0f, ry, kPanelW - 48.0f, kRowH - 6.0f};
        DrawRectangleRounded(row, 0.18f, 6, sel ? Color{44, 68, 62, 235} : Color{24, 30, 42, 200});
        if (sel) DrawRectangleRoundedLinesEx(row, 0.18f, 6, 1.5f, WithAlpha({124, 245, 196, 255}, 0.8f));

        // M6-4：优先使用道具图标（icons.png 6 列 × 2 行，0..8 = ItemId 顺序），缺失时回退色块圆点
        const Texture2D icons = Assets::Instance().FindTexture("art.icons");
        if (icons.id != 0) {
            const int idx = std::clamp(static_cast<int>(d.id), 0, 8);
            const Rectangle isrc{static_cast<float>((idx % 6) * 32), static_cast<float>((idx / 6) * 32), 32.0f, 32.0f};
            const Rectangle idst{kPanelX + 36.0f, ry + 8.0f, 40.0f, 40.0f};
            DrawTexturePro(icons, isrc, idst, Vector2{0.0f, 0.0f}, 0.0f, WHITE);
        } else {
            DrawCircleV({kPanelX + 52.0f, ry + 28.0f}, 11.0f, d.color);
        }
        DrawTextF(ui, d.name, kPanelX + 74.0f, ry + 6.0f, 23.0f, 1.0f, {242, 240, 230, 255});
        const float nameW = MeasureTextF(ui, d.name, 23.0f, 1.0f);
        DrawTextF(ui, ItemTypeName(d.type), kPanelX + 74.0f + nameW + 14.0f, ry + 14.0f, 14.0f, 0.5f,
                  WithAlpha({190, 198, 212, 255}, 0.72f));
        DrawTextF(ui, d.desc, kPanelX + 74.0f, ry + 36.0f, 15.0f, 0.6f, WithAlpha({206, 212, 224, 255}, 0.78f));

        char pb[48];
        std::snprintf(pb, sizeof(pb), "%d", d.price);
        const float pw = MeasureTextF(ui, pb, 21.0f, 1.0f);
        const float px = kPanelX + kPanelW - 34.0f - pw;
        DrawTextF(ui, pb, px, ry + 8.0f, 21.0f, 1.0f, {255, 222, 140, 255});
        DrawTextF(ui, "灵石", px - 46.0f, ry + 14.0f, 14.0f, 0.5f, WithAlpha({240, 224, 170, 255}, 0.7f));

        const int owned = inv_.count(d.id);
        const char* tag = nullptr;
        Color tagCol = {200, 206, 216, 220};
        if (IsEquipment(d.type) && inv_.equipped(d.id)) {
            tag = "已装备";
            tagCol = {124, 245, 196, 235};
        } else if (owned > 0) {
            tag = "已拥有";
        }
        if (tag) {
            const float tw = MeasureTextF(ui, tag, 14.0f, 0.5f);
            DrawTextF(ui, tag, kPanelX + kPanelW - 34.0f - tw, ry + 36.0f, 14.0f, 0.5f, tagCol);
        }
    }

    if (!message_.empty()) {
        const float mw = MeasureTextF(ui, message_, 19.0f, 0.8f);
        DrawTextF(ui, message_, kPanelX + (kPanelW - mw) * 0.5f, kPanelY + kPanelH - 72.0f, 19.0f, 0.8f,
                  {255, 224, 150, 255});
    }
    const char* hint = "W/S 选择 · Enter 购买 · Esc 离开";
    const float hw = MeasureTextF(ui, hint, 16.0f, 0.8f);
    DrawTextF(ui, hint, kPanelX + (kPanelW - hw) * 0.5f, kPanelY + kPanelH - 36.0f, 16.0f, 0.8f,
              WithAlpha({214, 220, 232, 255}, 0.72f + 0.08f * static_cast<float>(std::sin(t_ * 3.0f))));
}

void ShopScene::PrintDiagnostics() const {
    std::printf("[smoke] scene=Shop selected=%d spirit=%d spent=%d purchases=%d\n", selected_, *spirit_,
                out_->spent, out_->purchases);
}

}  // namespace zszm