#pragma once

#include <string_view>

#include "app/Scene.h"
#include "system/SaveSystem.h"

namespace zszm {

namespace load_text {
inline constexpr std::string_view kTitle = "读取存档";
inline constexpr std::string_view kSubtitle = "众生之门 · 读取存档";
inline constexpr std::string_view kSlot = "槽位 ";
inline constexpr std::string_view kEmpty = "空存档";
inline constexpr std::string_view kCorrupt = "存档损坏，无法读取";
inline constexpr std::string_view kDeadTag = "死亡归零后";
inline constexpr std::string_view kNormalTag = "正常";
inline constexpr std::string_view kStateLabel = "状态 ";
inline constexpr std::string_view kLv = "Lv";
inline constexpr std::string_view kSpirit = "灵石 ";
inline constexpr std::string_view kMain = "主线 ";
inline constexpr std::string_view kSide = "支线 ";
inline constexpr std::string_view kPlay = "时长 ";
inline constexpr std::string_view kSavedAt = "存档时间 ";
inline constexpr std::string_view kMainNone = "暂无主线";
inline constexpr std::string_view kMainDone = "主线已通关";
inline constexpr std::string_view kHint = "W/S 选择 · Enter 读取 · R 删除 · Esc 返回";
inline constexpr std::string_view kDeleteArm = "再按一次 R 确认删除该槽位（移动取消）";
inline constexpr std::string_view kDeleted = "已删除存档 · 槽位 ";
inline constexpr std::string_view kLoadFail = "读取失败：存档损坏";
inline constexpr std::string_view kMid = " · ";

inline constexpr std::string_view kUiTexts[] = {
    kTitle, kSubtitle, kSlot, kEmpty, kCorrupt, kDeadTag, kNormalTag, kStateLabel, kLv, kSpirit, kMain, kSide,
    kPlay, kSavedAt, kMainNone, kMainDone, kHint, kDeleteArm, kDeleted, kLoadFail, kMid,
};
}  // namespace load_text

// M6 读档菜单（覆盖层，可从标题或暂停打开）：3 槽位列表，Enter 读档并重置进入世界，R 两次确认删除
class LoadScene final : public Scene {
public:
    bool IsOverlay() const override { return true; }

    void OnEnter(Game& game) override;
    void Update(Game& game, float dt) override;
    void Draw(const Game& game) override;
    void PrintDiagnostics() const override;

private:
    void Refresh();
    void TryLoad(Game& game, bool log);
    void TryDelete(bool log);

    SaveMeta slots_[3];
    int selected_ = 0;
    bool deleteArmed_ = false;
    std::string notice_;
    float noticeTimer_ = 0.0f;
    float t_ = 0.0f;
};

}  // namespace zszm