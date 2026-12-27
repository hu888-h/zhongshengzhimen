#pragma once

#include <array>
#include <string_view>
#include <vector>

#include "raylib.h"

namespace zszm {

// 全部可绑定动作（键位表；菜单 Confirm 与调试动作也纳入统一映射）
enum class Action : int {
    MoveUp = 0,
    MoveDown,
    MoveLeft,
    MoveRight,
    Attack,
    Teleport,
    Domain,
    Dodge,
    Interact,
    TeamCommand,
    QuestPanel,
    Confirm,
    Pause,
    ToggleFullscreen,
    DebugOverlay,
    DebugTeleport,
    DebugShake,
    DebugDeath,
    DebugEnding,
    DebugHurt,
    DebugXp,
    DebugRace,
    DebugRed,
    DebugAlly,
    UseHeal,     // M5：R 回春丹
    UseMp,       // M5：T 聚灵丹
    DebugMap,    // M5：F12 切换地图（调试面板开启时）
    DebugStory,  // M5：P 推进主线调试（调试面板开启时）
    Count,
};

// 鼠标按键编码为负值（避免与 raylib 的 KEY_* 冲突）
inline constexpr int kMouseKeyBase = -1000;
inline constexpr int MouseKey(int button) { return kMouseKeyBase - button; }
inline constexpr int kKeyNone = 0;  // 即 raylib KEY_NULL

struct InputScriptEvent {
    int frame = 0;
    Action action = Action::Count;
    enum class Mode { Down, Up, Press } mode = Mode::Press;
};

// 输入映射与动作查询：每个动作最多两个绑定槽（主 / 副），支持重绑定；
// 支持冒烟测试脚本模拟输入（与真实按键并行生效）。
class InputMap {
public:
    static InputMap& Instance();

    void LoadDefaults();
    void ResetToDefaults();

    // slot 0 = 主绑定，slot 1 = 副绑定；key 取 raylib 的 KEY_* 或 MouseKey(button)
    void Bind(Action action, int key, int slot = 0);
    void Unbind(Action action, int slot = 0);
    int Key(Action action, int slot = 0) const;

    bool Down(Action action) const;
    bool Pressed(Action action) const;
    bool Released(Action action) const;

    // 八方向移动轴（长度 ≤ 1）
    Vector2 MoveAxis() const;

    // ---- 冒烟测试脚本模拟 ----
    void SimulateHold(Action action, bool down);  // 持续按住 / 松开
    void SimulatePulse(Action action);            // 单帧按下
    void ClearSimulated();
    void EndFrame();  // 每帧末调用：推进模拟输入的边沿状态

    static std::string_view ActionName(Action action);
    static bool ActionFromName(std::string_view name, Action& out);

    static constexpr int kActionCount = static_cast<int>(Action::Count);
    static constexpr int kMaxBindings = 2;

private:
    InputMap() = default;
    bool RealDown(Action action) const;
    bool RealPressed(Action action) const;
    bool RealReleased(Action action) const;
    bool SimActive(int i) const { return simHold_[static_cast<size_t>(i)] || simPulse_[static_cast<size_t>(i)]; }

    std::array<std::array<int, kMaxBindings>, kActionCount> bindings_{};
    std::array<bool, kActionCount> simHold_{};
    std::array<bool, kActionCount> simPulse_{};
    std::array<bool, kActionCount> simPrev_{};
};

// 解析输入脚本："帧:动作:down|up|press;..."（动作名见 InputMap::ActionName）
bool ParseInputScript(std::string_view script, std::vector<InputScriptEvent>& out,
                      std::string* error = nullptr);

// 按键显示名（设置界面 / 提示用）："J" / "空格" / "Shift" / "鼠标左键" / "未知"
std::string KeyDisplayName(int key);

// ---- M8：手柄（Xbox 布局）默认映射 ----
// 左摇杆 / 十字键移动 · A 确认+交互 · X 攻击 · B 闪避 · Y 传送 · RB 领域 · LB 队友指令
// RT 回春丹 · LT 聚灵丹 · Select(Tab) 小地图开关 · Start 暂停
// 返回当前可用手柄数量（最多 4 个，取第一个已连接的手柄生效）
int ConnectedGamepads();
std::string GamepadDisplayName(int index);
// 按键名 → 键码（--rebind 命令行用）：支持单字母、数字、空格分隔的常见名；解析失败返回 kKeyNone
int KeyFromName(std::string_view name);

// 可重绑定动作清单（M6 设置 · 键位页；顺序即界面顺序）
inline constexpr Action kRebindableActions[] = {
    Action::MoveUp,  Action::MoveDown, Action::MoveLeft, Action::MoveRight,
    Action::Attack,  Action::Teleport, Action::Domain,   Action::Dodge,
    Action::Interact, Action::TeamCommand, Action::UseHeal, Action::UseMp,
};
inline constexpr int kRebindableCount = static_cast<int>(sizeof(kRebindableActions) / sizeof(kRebindableActions[0]));
std::string_view ActionDisplayName(Action action);  // 中文动作名（键位设置界面）

}  // namespace zszm