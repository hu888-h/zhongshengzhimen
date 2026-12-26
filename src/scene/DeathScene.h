#pragma once

#include <string_view>

#include "app/Scene.h"

namespace zszm {

// 死亡归零结算数据（M3-3）：死亡时的等级 / 经验池 / 灵石，供结算界面展示「归零前后」
struct DeathSummary {
    int level = 1;
    int xpPool = 0;
    int spirit = 0;
    int kills = 0;
    // M6：死亡归零已写入的存档槽位（0..2；无绑定槽位为 -1）
    int savedSlot = -1;
};

namespace death_text {
inline constexpr std::string_view kTitle = "死亡归零";
inline constexpr std::string_view kSubtitle = "等级、经验、装备清零 —— 在出生镇重新登录";
// 动态文本模板（TextFormat 填充数字；同时供字体扫描码点）
inline constexpr std::string_view kLossLine = "死亡归零：Lv%d · 经验 %d · 灵石 %d  →  等级 1 · 经验 0 · 灵石 0";
inline constexpr std::string_view kKeptLine = "任务进度与关键道具保留 · 已在出生点重新登录";
inline constexpr std::string_view kSavedLine = "归零已写入存档 · 槽位 %d";
inline constexpr std::string_view kNoSaveLine = "尚未绑定存档槽位 · 本次归零不会落盘";
inline constexpr std::string_view kPrompt = "Enter 重新登录 · Esc 返回标题";

inline constexpr std::string_view kUiTexts[] = {kTitle, kSubtitle, kLossLine, kKeptLine, kSavedLine, kNoSaveLine,
                                                 kPrompt};
}  // namespace death_text

// 死亡结算场景（M3-3）：展示死亡归零前后数据；
// Enter 重新登录 → 重置世界（Lv1 / 0 经验 / 0 灵石 / 出生点）；Esc 返回标题
class DeathScene final : public Scene {
public:
    explicit DeathScene(DeathSummary summary = DeathSummary{});

    void OnEnter(Game& game) override;
    void Update(Game& game, float dt) override;
    void Draw(const Game& game) override;
    void PrintDiagnostics() const override;

private:
    DeathSummary summary_{};
    float t_ = 0.0f;
};

}  // namespace zszm