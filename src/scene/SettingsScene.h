#pragma once

#include <string_view>

#include "app/Scene.h"
#include "core/Input.h"

namespace zszm {

namespace settings_text {
inline constexpr std::string_view kTitle = "设置";
inline constexpr std::string_view kSubtitle = "众生之门 · M6 设置";
inline constexpr std::string_view kRowMaster = "主音量";
inline constexpr std::string_view kRowSfx = "音效音量";
inline constexpr std::string_view kRowMusic = "音乐音量";
inline constexpr std::string_view kRowDisplay = "显示模式";
inline constexpr std::string_view kRowMinimap = "小地图";
inline constexpr std::string_view kRowKeys = "键位设置…";
inline constexpr std::string_view kRowBack = "返回";
inline constexpr std::string_view kValWindow = "窗口 1280×720";
inline constexpr std::string_view kValFullscreen = "全屏";
inline constexpr std::string_view kValOn = "显示";
inline constexpr std::string_view kValOff = "隐藏";
inline constexpr std::string_view kKeysTitle = "键位设置 · 主键位";
inline constexpr std::string_view kKeysReset = "恢复默认键位";
inline constexpr std::string_view kKeysBack = "返回";
inline constexpr std::string_view kMainHint = "W/S 选择 · A/D 调整 · Enter 切换 · Esc 返回";
inline constexpr std::string_view kKeysHint = "W/S 选择 · Enter 重新绑定 · R 恢复默认 · Esc 返回";
inline constexpr std::string_view kCapturing = "请按下新的按键…（Esc 取消）";
inline constexpr std::string_view kResetDone = "已恢复默认键位";
inline constexpr std::string_view kUnbound = "未绑定";
inline constexpr std::string_view kMouseLeft = "鼠标左键";
inline constexpr std::string_view kMouseRight = "鼠标右键";
inline constexpr std::string_view kMouseMid = "鼠标中键";
inline constexpr std::string_view kKeySpace = "空格";
inline constexpr std::string_view kKeyShift = "Shift";
inline constexpr std::string_view kKeyRShift = "右Shift";
inline constexpr std::string_view kKeyCtrl = "Ctrl";
inline constexpr std::string_view kKeyRCtrl = "右Ctrl";
inline constexpr std::string_view kKeyAlt = "Alt";
inline constexpr std::string_view kKeyTab = "Tab";
inline constexpr std::string_view kKeyEnter = "Enter";
inline constexpr std::string_view kKeyEsc = "Esc";
inline constexpr std::string_view kKeyUp = "↑";
inline constexpr std::string_view kKeyDown = "↓";
inline constexpr std::string_view kKeyLeft = "←";
inline constexpr std::string_view kKeyRight = "→";
inline constexpr std::string_view kActMoveUp = "向上移动";
inline constexpr std::string_view kActMoveDown = "向下移动";
inline constexpr std::string_view kActMoveLeft = "向左移动";
inline constexpr std::string_view kActMoveRight = "向右移动";
inline constexpr std::string_view kActAttack = "攻击（爪击）";
inline constexpr std::string_view kActTeleport = "传送";
inline constexpr std::string_view kActDomain = "灵质领域";
inline constexpr std::string_view kActDodge = "闪避";
inline constexpr std::string_view kActInteract = "交互（对话 / 调查）";
inline constexpr std::string_view kActTeam = "队友指令";
inline constexpr std::string_view kActHeal = "使用回春丹";
inline constexpr std::string_view kActMp = "使用聚灵丹";

inline constexpr std::string_view kUiTexts[] = {
    kTitle, kSubtitle, kRowMaster, kRowSfx, kRowMusic, kRowDisplay, kRowMinimap, kRowKeys, kRowBack,
    kValWindow, kValFullscreen, kValOn, kValOff, kKeysTitle, kKeysReset, kKeysBack, kMainHint, kKeysHint,
    kCapturing, kResetDone, kUnbound, kMouseLeft, kMouseRight, kMouseMid, kKeySpace, kKeyShift, kKeyRShift,
    kKeyCtrl, kKeyRCtrl, kKeyAlt, kKeyTab, kKeyEnter, kKeyEsc, kKeyUp, kKeyDown, kKeyLeft, kKeyRight,
    kActMoveUp, kActMoveDown, kActMoveLeft, kActMoveRight, kActAttack, kActTeleport, kActDomain, kActDodge,
    kActInteract, kActTeam, kActHeal, kActMp, "按键",
};
}  // namespace settings_text

// M6 设置覆盖层：音量（主 / 音效 / 音乐）、显示模式、小地图开关、键位重绑定（捕获新按键 / 冲突清除 / 恢复默认）
class SettingsScene final : public Scene {
public:
    bool IsOverlay() const override { return true; }

    void OnEnter(Game& game) override;
    void Update(Game& game, float dt) override;
    void Draw(const Game& game) override;
    void PrintDiagnostics() const override;

private:
    static constexpr int kMainRows = 7;
    static constexpr int kKeyRows = kRebindableCount + 2;  // 12 个动作 + 恢复默认 + 返回

    void AdjustRow(int row, int dir, bool log);
    void ConfirmRow(Game& game, bool log);
    void LogState(bool log, const char* what) const;

    int page_ = 0;  // 0 主设置页 / 1 键位页
    int selected_ = 0;
    bool capturing_ = false;   // 键位页：正在等待新按键
    int captureAction_ = 0;    // 等待中的动作下标（kRebindableActions）
    float noticeTimer_ = 0.0f; // 「已恢复默认键位」提示
    float t_ = 0.0f;
};

}  // namespace zszm